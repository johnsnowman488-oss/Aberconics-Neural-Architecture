#include "ana_checkpoint.hpp"
#include "ana_orchestrator.hpp"
#include "ana_task_generators.hpp"

#include <cmath>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

ana::neural::SemanticAwareResidualMlp make_processor() {
    ana::neural::SemanticAwareResidualMlpParameters p;
    p.numeric.input_dim = 4;
    p.numeric.hidden_dim = 3;
    p.numeric.output_dim = 2;
    p.numeric.version = "wp21-learning-disabled-fixed-v1";
    p.numeric.w1.assign(12, 0.0);
    p.numeric.b1.assign(3, 0.0);
    p.numeric.w2 = {0.7, -0.2, 0.3, -0.4, 0.8, 0.1};
    p.numeric.b2 = {0.0, 0.0};
    p.numeric.residual_projection.assign(8, 0.0);
    p.semantic_dim = 128;
    p.semantic_version = "wp21-fixed-semantic-weights-v1";
    p.semantic_w1.resize(3 * p.semantic_dim);
    for (std::size_t h = 0; h < 3; ++h)
        for (std::size_t i = 0; i < p.semantic_dim; ++i)
            p.semantic_w1[h * p.semantic_dim + i] =
                std::sin(static_cast<double>((h + 1) * (i + 1)) * 0.017);
    p.semantic_residual_projection.assign(2 * p.semantic_dim, 0.0);
    return ana::neural::SemanticAwareResidualMlp(std::move(p));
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

struct SequenceResult {
    std::vector<std::vector<double>> outputs;
    std::string final_checkpoint;
    std::string fixed_parameter_payload;
};

SequenceResult run_sequence(const std::vector<const ana::task::generators::GeneratedTask*>& tasks) {
    ana::Config config{1, 1, 0.01, 0.2, ana::Mode::InputDriven};
    ana::Kernel kernel{{2.0}, {0.5}};
    ana::State state{{0.0}, {0.0}, 0.0};
    ana::temporal::SoeTemporalAdapter memory(config, kernel, state);
    ana::relational::Store relations;
    auto processor = make_processor();
    const auto parameter_payload = processor.checkpoint_payload_json();
    const auto parameter_version = processor.parameter_version();
    ana::runtime::LearningDisabledOrchestrator runtime(memory, relations, processor, 1);

    SequenceResult result;
    result.fixed_parameter_payload = parameter_payload;
    for (std::size_t i = 0; i < tasks.size(); ++i) {
        const auto& task = tasks[i]->instance;
        task.validate_against(tasks[i]->source_world);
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
    }
    result.final_checkpoint = ana::runtime::canonical_checkpoint(runtime.checkpoint());
    require(processor.checkpoint_payload_json() == result.fixed_parameter_payload,
            "fixed neural parameter payload changed after the complete sequence");
    return result;
}
}

int main() {
    try {
        using namespace ana::task::generators;
        auto f1 = make_f1_relational(11, "wp21-runtime-f1");
        auto f2 = make_f2_temporal(12, "wp21-runtime-f2");
        auto f3 = make_f3_revision(13, "wp21-runtime-f3");
        auto f4 = make_f4_combined(14, "wp21-runtime-f4");
        auto correction = make_f3_revision(15, "wp21-runtime-correction",
                                           ana::world::RevisionOperation::Retract);
        std::vector<const GeneratedTask*> sequence{
            &f1, &f2, &f3, &f4, &correction, &f1, &f2
        };

        const auto first = run_sequence(sequence);
        const auto replay = run_sequence(sequence);
        require(first.outputs == replay.outputs,
                "fixed-weight sequential baseline is not deterministic");
        require(first.final_checkpoint == replay.final_checkpoint,
                "fixed-weight sequential baseline checkpoint is not reproducible");
        require(first.fixed_parameter_payload == replay.fixed_parameter_payload,
                "fixed-weight baseline parameter snapshot is not stable");
        std::cout << "ANA-0.7 WP-21 learning-disabled fixed-weight sequence passed ("
                  << sequence.size() << " encounters)\\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\\n';
        return 1;
    }
}
