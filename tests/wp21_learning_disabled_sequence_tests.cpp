#include "ana_checkpoint.hpp"
#include "ana_curriculum.hpp"
#include "ana_orchestrator.hpp"
#include "ana_task_generators.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

std::string json_quote(const std::string& value) {
    std::ostringstream out;
    out << '"';
    for (const unsigned char ch : value) {
        switch (ch) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\b': out << "\\b"; break;
        case '\f': out << "\\f"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (ch < 0x20u) {
                out << "\\u00" << std::hex << std::setfill('0') << std::setw(2)
                    << static_cast<unsigned>(ch) << std::dec;
            } else out << static_cast<char>(ch);
        }
    }
    out << '"';
    return out.str();
}

ana::neural::SemanticAwareResidualMlp make_processor() {
    ana::neural::SemanticAwareResidualMlpParameters p;
    p.numeric.input_dim = 4;
    p.numeric.hidden_dim = 3;
    p.numeric.output_dim = 2;
    p.numeric.version = "semantic-runtime-fixed-v1";
    p.numeric.w1.assign(12, 0.0);
    p.numeric.b1.assign(3, 0.0);
    p.numeric.w2 = {0.7, -0.2, 0.3, -0.4, 0.8, 0.1};
    p.numeric.b2 = {0.0, 0.0};
    p.numeric.residual_projection.assign(8, 0.0);
    p.semantic_dim = 128;
    p.semantic_version = "runtime-sine-weights-v1";
    p.semantic_w1.resize(3 * p.semantic_dim);
    for (std::size_t h = 0; h < 3; ++h)
        for (std::size_t i = 0; i < p.semantic_dim; ++i)
            p.semantic_w1[h * p.semantic_dim + i] =
                std::sin(static_cast<double>((h + 1) * (i + 1)) * 0.017);
    p.semantic_residual_projection.assign(2 * p.semantic_dim, 0.0);
    return ana::neural::SemanticAwareResidualMlp(std::move(p));
}

ana::neural::ResidualMlp make_numeric_control() {
    ana::neural::ResidualMlpParameters p;
    p.input_dim = 4;
    p.hidden_dim = 3;
    p.output_dim = 2;
    p.version = "numeric-residual-fixed-v1";
    p.w1.assign(12, 0.0);
    p.b1.assign(3, 0.0);
    p.w2 = {0.7, -0.2, 0.3, -0.4, 0.8, 0.1};
    p.b2 = {0.0, 0.0};
    p.residual_projection.assign(8, 0.0);
    return ana::neural::ResidualMlp(std::move(p));
}

ana::relational::StoreSnapshot permitted_store_snapshot(
    const ana::task::TaskInstance& task) {
    ana::relational::Store staged;
    for (const auto& fact : task.permitted_input.facts) {
        const auto object = std::visit([](const auto& value) -> std::string {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, ana::world::EntityReference>)
                return value.entity_id;
            else
                return value.lexical_value;
        }, fact.object);
        std::optional<double> valid_until;
        if (fact.validity && fact.validity->valid_until)
            valid_until = static_cast<double>(*fact.validity->valid_until);
        staged.insert({fact.id, fact.subject_id, fact.predicate, object,
                       fact.evidence_id, static_cast<double>(fact.event_time),
                       static_cast<double>(fact.observed_time), valid_until,
                       fact.supersedes});
    }
    return staged.snapshot();
}

ana::curriculum::Encounter make_encounter(
    const std::string& id, ana::curriculum::Phase phase,
    const ana::task::generators::GeneratedTask& task,
    ana::task::Split split, std::uint64_t seed) {
    ana::curriculum::Encounter result;
    result.encounter_id = id;
    result.phase = phase;
    result.task_id = task.instance.id;
    result.world_id = task.source_world.id();
    result.world_fingerprint = task.source_world.fingerprint();
    result.family = task.instance.spec.family;
    result.split = split;
    result.seed = seed;
    result.task_fingerprint = task.instance.fingerprint();
    result.evidence_fingerprint = task.instance.permitted_input.fingerprint();
    result.evaluator_fingerprint = task.ground_truth.fingerprint();
    result.difficulty.max_reasoning_depth = task.instance.spec.max_reasoning_depth;
    result.difficulty.permitted_fact_count =
        static_cast<std::uint32_t>(task.instance.permitted_input.facts.size());
    result.difficulty.temporal_fact_count = static_cast<std::uint32_t>(std::count_if(
        task.instance.permitted_input.facts.begin(), task.instance.permitted_input.facts.end(),
        [](const auto& fact) { return fact.validity.has_value(); }));
    result.difficulty.revision_count =
        static_cast<std::uint32_t>(task.instance.permitted_input.revisions.size());
    result.difficulty.permitted_evidence_count =
        static_cast<std::uint32_t>(task.instance.permitted_input.evidence.size());
    return result;
}

struct SequenceResult {
    std::string condition_id;
    std::string adapter_fingerprint;
    std::vector<std::vector<double>> outputs;
    std::vector<std::string> encounter_records;
    std::string final_checkpoint;
    std::string fixed_parameter_payload;
    std::string manifest_fingerprint;
};

template <typename Processor>
SequenceResult run_sequence(
    const ana::curriculum::Manifest& manifest,
    const std::map<std::string, const ana::task::generators::GeneratedTask*>& tasks,
    Processor processor) {
    manifest.validate();
    ana::Config config{1, 1, 0.01, 0.2, ana::Mode::InputDriven};
    ana::Kernel kernel{{2.0}, {0.5}};
    ana::State state{{0.0}, {0.0}, 0.0};
    ana::temporal::SoeTemporalAdapter memory(config, kernel, state);
    ana::relational::Store relations;
    const auto parameter_payload = processor.checkpoint_payload_json();
    const auto parameter_version = processor.parameter_version();
    ana::runtime::LearningDisabledOrchestrator runtime(memory, relations, processor, 1);

    SequenceResult result;
    result.condition_id = manifest.condition_id;
    result.adapter_fingerprint = manifest.adapter_fingerprint;
    result.fixed_parameter_payload = parameter_payload;
    result.manifest_fingerprint = manifest.fingerprint();
    for (std::size_t i = 0; i < manifest.ordered_encounters.size(); ++i) {
        const auto& encounter = manifest.ordered_encounters[i];
        const auto found = tasks.find(encounter.encounter_id);
        require(found != tasks.end(), "curriculum manifest encounter has no task provider entry");
        const auto& generated = *found->second;
        const auto& task = generated.instance;
        task.validate_against(generated.source_world);
        require(task.id == encounter.task_id &&
                generated.source_world.id() == encounter.world_id &&
                generated.source_world.fingerprint() == encounter.world_fingerprint &&
                task.fingerprint() == encounter.task_fingerprint &&
                task.permitted_input.fingerprint() == encounter.evidence_fingerprint &&
                generated.ground_truth.fingerprint() == encounter.evaluator_fingerprint,
                "task provider entry differs from exact curriculum manifest identity");
        relations.restore(permitted_store_snapshot(task));

        require(!task.permitted_input.facts.empty(),
                "WP-21 baseline fixture has no permitted facts");
        const auto& query_fact = task.permitted_input.facts.front();
        ana::relational::RetrievalQuery query;
        query.subject = query_fact.subject_id;
        query.predicate = query_fact.predicate;
        query.as_of = task.spec.query_time
            ? std::optional<double>(static_cast<double>(*task.spec.query_time))
            : std::optional<double>(static_cast<double>(query_fact.event_time));

        const double clock = static_cast<double>(i + 1);
        const auto cycle_id = "wp21-sequence-cycle-" + std::to_string(i);
        ana::runtime::ExecutionContext context{
            cycle_id, {std::nullopt, clock, clock}, "wp21-fixed-config-v1", i + 1};
        ana::runtime::Observation observation{
            "wp21-observation-" + std::to_string(i),
            task.world_id,
            {std::nullopt, clock, clock},
            {static_cast<double>(task.permitted_input.facts.size())}};

        const auto cycle = runtime.process(context, observation, query);
        require(cycle.neural_output.parameter_version == parameter_version,
                "fixed-weight parameter version changed during curriculum");
        require(!cycle.neural_output.representation.empty(),
                "learning-disabled runtime produced no neural output");
        require(cycle.trace.semantic_projection.size() == processor.semantic_input_dimension(),
                "semantic-aware fixed-weight pathway was not exercised");
        require(processor.checkpoint_payload_json() == parameter_payload,
                "neural parameter payload changed during learning-disabled curriculum");
        const auto checkpoint = runtime.checkpoint();
        require(checkpoint.neural_parameter_version == parameter_version,
                "runtime checkpoint lost fixed neural parameter identity");
        result.outputs.push_back(cycle.neural_output.representation);

        std::ostringstream record;
        record << "{\"condition_id\":" << json_quote(manifest.condition_id)
               << ",\"adapter_fingerprint\":" << json_quote(manifest.adapter_fingerprint)
               << ",\"encounter_id\":" << json_quote(encounter.encounter_id)
               << ",\"task_id\":" << json_quote(encounter.task_id)
               << ",\"task_fingerprint\":" << json_quote(encounter.task_fingerprint)
               << ",\"evidence_fingerprint\":" << json_quote(encounter.evidence_fingerprint)
               << ",\"evaluator_fingerprint\":" << json_quote(encounter.evaluator_fingerprint)
               << ",\"cycle_id\":" << json_quote(cycle.trace.cycle_id)
               << ",\"retrieval_status_code\":" << static_cast<unsigned>(cycle.retrieval_status)
               << ",\"neural_parameter_version\":" << json_quote(cycle.neural_output.parameter_version)
               << ",\"checkpoint_fingerprint_noncryptographic\":"
               << json_quote(ana::runtime::checkpoint_hash(checkpoint))
               << ",\"neural_diagnostic_output\":[";
        for (std::size_t k = 0; k < cycle.neural_output.representation.size(); ++k) {
            if (k) record << ',';
            record << std::setprecision(17) << cycle.neural_output.representation[k];
        }
        record << "]}";
        result.encounter_records.push_back(record.str());
    }
    result.final_checkpoint = ana::runtime::canonical_checkpoint(runtime.checkpoint());
    require(processor.checkpoint_payload_json() == result.fixed_parameter_payload,
            "fixed neural parameter payload changed after the complete sequence");
    return result;
}

void write_sequence_artifact(const SequenceResult& result, const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    require(static_cast<bool>(out), "cannot create WP-21 runtime sequence artifact");
    out << "{\"scope\":\"matched fixed-weight runtime diagnostic only; not task-answer scoring\""
        << ",\"condition_id\":" << json_quote(result.condition_id)
        << ",\"adapter_fingerprint\":" << json_quote(result.adapter_fingerprint)
        << ",\"curriculum_manifest_fingerprint\":" << json_quote(result.manifest_fingerprint)
        << ",\"fixed_parameter_payload\":" << json_quote(result.fixed_parameter_payload)
        << ",\"final_runtime_checkpoint\":" << json_quote(result.final_checkpoint)
        << ",\"encounters\":[";
    for (std::size_t i = 0; i < result.encounter_records.size(); ++i) {
        if (i) out << ',';
        out << result.encounter_records[i];
    }
    out << "]}\n";
    out.flush();
    require(static_cast<bool>(out), "WP-21 runtime sequence artifact write failed");
}
}

int main() {
    try {
        using namespace ana::task::generators;
        using ana::curriculum::Phase;
        using ana::task::Split;

        auto f1 = make_f1_relational(11, "wp21-runtime-f1");
        auto f2 = make_f2_temporal(12, "wp21-runtime-f2");
        auto f3 = make_f3_revision(13, "wp21-runtime-f3");
        auto f4 = make_f4_combined(14, "wp21-runtime-f4");
        auto f1_acquire = make_f1_relational(16, "wp21-runtime-f1-acquire");
        auto f2_interleave = make_f2_temporal(17, "wp21-runtime-f2-interleave");
        auto correction = make_f3_revision(15, "wp21-runtime-correction",
                                           ana::world::RevisionOperation::Retract);

        ana::curriculum::Manifest manifest;
        manifest.id = "ana-07-wp21-learning-disabled-sequence-v2";
        manifest.protocol_id = "ANA-07-WP21-CURRICULUM-01";
        manifest.protocol_version = "0.2";
        manifest.condition_id = "ana06-learning-disabled-semantic-fixed";
        manifest.adapter_fingerprint = "semantic-aware-fixed-v1";
        const char* source = std::getenv("ANA_GIT_SHA");
        manifest.source_revision = source && *source ? source : "local-fixture-source";
        manifest.generator_version = GeneratorVersion;
        manifest.dataset_manifest.id = "wp21-learning-disabled-dataset-v2";
        manifest.dataset_manifest.dataset_version = "wp21-runtime-fixture-0.2";
        manifest.dataset_manifest.development = {
            {f1.source_world.id(), f1.source_world.fingerprint()},
            {f2.source_world.id(), f2.source_world.fingerprint()},
            {f3.source_world.id(), f3.source_world.fingerprint()},
            {f4.source_world.id(), f4.source_world.fingerprint()},
            {f1_acquire.source_world.id(), f1_acquire.source_world.fingerprint()},
            {f2_interleave.source_world.id(), f2_interleave.source_world.fingerprint()},
            {correction.source_world.id(), correction.source_world.fingerprint()}
        };
        manifest.dataset_manifest_fingerprint = manifest.dataset_manifest.fingerprint();
        manifest.ordered_encounters = {
            make_encounter("entry-f1", Phase::EntryBaseline, f1, Split::Development, 11),
            make_encounter("entry-f2", Phase::EntryBaseline, f2, Split::Development, 12),
            make_encounter("entry-f3", Phase::EntryBaseline, f3, Split::Development, 13),
            make_encounter("acquire-f1", Phase::FamilyAcquisition, f1_acquire, Split::Development, 16),
            make_encounter("interleave-f2", Phase::Interleaved, f2_interleave, Split::Development, 17)
        };
        auto delayed = manifest.ordered_encounters.front();
        delayed.encounter_id = "delayed-f1";
        delayed.phase = Phase::DelayedRevisit;
        delayed.revisit_of = "entry-f1";
        delayed.intervening_encounters = 4;
        manifest.ordered_encounters.push_back(delayed);
        manifest.ordered_encounters.push_back(
            make_encounter("correction-f3", Phase::Correction, correction, Split::Development, 15));
        manifest.ordered_encounters.push_back(
            make_encounter("compose-f4", Phase::CompositionTransfer, f4, Split::Development, 14));
        auto post = manifest.ordered_encounters[1];
        post.encounter_id = "post-retention-f2";
        post.phase = Phase::PostSequenceRetention;
        post.revisit_of = "entry-f2";
        post.intervening_encounters = 6;
        manifest.ordered_encounters.push_back(post);
        manifest.validate();

        const std::map<std::string, const GeneratedTask*> tasks{
            {"entry-f1", &f1}, {"entry-f2", &f2}, {"entry-f3", &f3},
            {"acquire-f1", &f1_acquire}, {"interleave-f2", &f2_interleave},
            {"delayed-f1", &f1}, {"correction-f3", &correction},
            {"compose-f4", &f4}, {"post-retention-f2", &f2}
        };
        const auto first = run_sequence(manifest, tasks, make_processor());
        const auto replay = run_sequence(manifest, tasks, make_processor());
        require(first.outputs == replay.outputs,
                "fixed-weight sequential baseline is not deterministic");
        require(first.encounter_records == replay.encounter_records,
                "per-encounter runtime diagnostic artifacts are not reproducible");
        require(first.final_checkpoint == replay.final_checkpoint,
                "fixed-weight sequential baseline checkpoint is not reproducible");
        require(first.fixed_parameter_payload == replay.fixed_parameter_payload,
                "fixed-weight baseline parameter snapshot is not stable");

        auto control_manifest = manifest;
        control_manifest.condition_id = "ana06-numeric-fixed-control";
        control_manifest.adapter_fingerprint = "numeric-residual-fixed-v1";
        ana::curriculum::validate_matched_pair(manifest, control_manifest);
        const auto control = run_sequence(control_manifest, tasks, make_numeric_control());
        const auto control_replay = run_sequence(control_manifest, tasks, make_numeric_control());
        require(control.outputs == control_replay.outputs &&
                control.encounter_records == control_replay.encounter_records &&
                control.final_checkpoint == control_replay.final_checkpoint &&
                control.fixed_parameter_payload == control_replay.fixed_parameter_payload,
                "numeric fixed-weight matched control is not deterministic");
        require(first.outputs.size() == control.outputs.size(),
                "matched fixed-weight conditions produced different encounter counts");
        bool adapter_influence_observed = false;
        for (std::size_t i = 0; i < first.outputs.size(); ++i)
            adapter_influence_observed = adapter_influence_observed || first.outputs[i] != control.outputs[i];
        require(adapter_influence_observed,
                "semantic-aware and numeric-only fixed-weight adapters produced identical outputs");
        write_sequence_artifact(first, "wp21_learning_disabled_sequence.json");
        write_sequence_artifact(control, "wp21_numeric_fixed_control_sequence.json");
        std::cout << "ANA-0.7 WP-21 matched learning-disabled/fixed-weight sequences passed ("
                  << manifest.ordered_encounters.size() << " encounters)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
