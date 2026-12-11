#include "ana_curriculum.hpp"

#include <algorithm>

#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>
#include <tuple>
#include <unordered_map>

namespace ana::curriculum {
namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::invalid_argument(message);
}
std::string reproducibility_hash(const std::string& value) {
    std::uint64_t hash = 14695981039346656037ull;
    for (const unsigned char byte : value) {
        hash ^= byte;
        hash *= 1099511628211ull;
    }
    std::ostringstream out;
    out << std::hex << std::setfill('0') << std::setw(16) << hash;
    return out.str();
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
double mean_count(std::size_t count, std::size_t total) {
    return total == 0 ? 0.0 : static_cast<double>(count) / static_cast<double>(total);
}
}

const char* phase_name(Phase phase) noexcept {
    switch (phase) {
    case Phase::EntryBaseline: return "entry_baseline";
    case Phase::FamilyAcquisition: return "family_acquisition";
    case Phase::Interleaved: return "interleaved";
    case Phase::DelayedRevisit: return "delayed_revisit";
    case Phase::Correction: return "correction";
    case Phase::CompositionTransfer: return "composition_transfer";
    case Phase::PostSequenceRetention: return "post_sequence_retention";
    }
    return "unknown";
}

void Manifest::validate() const {
    require(!id.empty(), "curriculum manifest ID is empty");
    require(schema_version == 1, "unsupported curriculum manifest schema");
    require(!protocol_id.empty() && !protocol_version.empty(),
            "curriculum protocol identity is incomplete");
    require(!condition_id.empty() && !adapter_fingerprint.empty(),
            "curriculum condition/adapter identity is incomplete");
    require(!source_revision.empty() && !generator_version.empty(),
            "curriculum source/generator provenance is incomplete");
    require(difficulty_schema_id == "ANA-07-WP21-DIFFICULTY-01",
            "unsupported curriculum difficulty-vector schema");
    require(!dataset_manifest_fingerprint.empty(),
            "curriculum dataset manifest fingerprint is empty");
    dataset_manifest.validate();
    require(dataset_manifest.fingerprint() == dataset_manifest_fingerprint,
            "curriculum dataset manifest fingerprint does not match its canonical manifest");
    require(!ordered_encounters.empty(), "curriculum has no ordered encounters");

    std::unordered_map<std::string, std::size_t> encounter_positions;
    std::map<std::string, std::pair<ana::task::Split, std::string>> world_splits;
    std::map<std::string, ana::task::Split> fingerprint_splits;
    std::map<std::string, std::tuple<std::string, std::string, std::string, DifficultyVector>> task_identities;
    const auto register_partition_fingerprints = [&](const std::vector<ana::task::WorldPartition>& records,
                                                      ana::task::Split split) {
        for (const auto& record : records) {
            const auto inserted = fingerprint_splits.emplace(record.world_fingerprint, split);
            require(inserted.second || inserted.first->second == split,
                    "one canonical world fingerprint appears in multiple dataset splits");
        }
    };
    register_partition_fingerprints(dataset_manifest.development, ana::task::Split::Development);
    register_partition_fingerprints(dataset_manifest.validation, ana::task::Split::Validation);
    register_partition_fingerprints(dataset_manifest.held_out, ana::task::Split::HeldOut);
    int previous_phase = -1;
    for (std::size_t i = 0; i < ordered_encounters.size(); ++i) {
        const auto& entry = ordered_encounters[i];
        const auto current_phase = static_cast<int>(entry.phase);
        require(std::string(phase_name(entry.phase)) != "unknown",
                "curriculum encounter has an unknown phase");
        require(std::string(ana::task::task_family_name(entry.family)) != "unknown" &&
                std::string(ana::task::split_name(entry.split)) != "unknown",
                "curriculum encounter has an unknown task family or split");
        require(current_phase >= previous_phase, "curriculum phases are not in declared order");
        previous_phase = current_phase;
        require(!entry.encounter_id.empty() && !entry.task_id.empty() &&
                !entry.world_id.empty(), "curriculum encounter identity is incomplete");
        require(!entry.world_fingerprint.empty() && !entry.task_fingerprint.empty() &&
                !entry.evidence_fingerprint.empty() && !entry.evaluator_fingerprint.empty(),
                "curriculum encounter fingerprints are incomplete");
        require(entry.difficulty.max_reasoning_depth > 0 &&
                entry.difficulty.permitted_fact_count > 0 &&
                entry.difficulty.permitted_evidence_count > 0,
                "curriculum difficulty vector is incomplete");
        const auto partition_matches = [&](const std::vector<ana::task::WorldPartition>& partition) {
            for (const auto& world : partition) {
                if (world.world_id == entry.world_id) {
                    require(world.world_fingerprint == entry.world_fingerprint,
                            "curriculum world fingerprint differs from frozen dataset partition");
                    return true;
                }
            }
            return false;
        };
        const bool in_development = partition_matches(dataset_manifest.development);
        const bool in_validation = partition_matches(dataset_manifest.validation);
        const bool in_held_out = partition_matches(dataset_manifest.held_out);
        require(static_cast<unsigned>(in_development) + static_cast<unsigned>(in_validation) +
                static_cast<unsigned>(in_held_out) == 1u,
                "curriculum world is absent from or duplicated in dataset split manifest");
        const auto expected_split = in_development ? ana::task::Split::Development :
            (in_validation ? ana::task::Split::Validation : ana::task::Split::HeldOut);
        require(entry.split == expected_split,
                "curriculum encounter split disagrees with frozen dataset manifest");
        require(encounter_positions.emplace(entry.encounter_id, i).second,
                "duplicate curriculum encounter ID");

        const auto split = world_splits.emplace(entry.world_id,
            std::make_pair(entry.split, entry.world_fingerprint));
        require(split.second || (split.first->second.first == entry.split &&
                split.first->second.second == entry.world_fingerprint),
                "one canonical world ID changed split or world fingerprint");
        const auto fingerprint_split = fingerprint_splits.emplace(entry.world_fingerprint, entry.split);
        require(fingerprint_split.second || fingerprint_split.first->second == entry.split,
                "one canonical world fingerprint appears in multiple splits");
        const auto task_identity = task_identities.emplace(entry.task_id,
            std::make_tuple(entry.world_id, entry.task_fingerprint, entry.evaluator_fingerprint,
                            entry.difficulty));
        require(task_identity.second || (std::get<0>(task_identity.first->second) == entry.world_id &&
                std::get<1>(task_identity.first->second) == entry.task_fingerprint &&
                std::get<2>(task_identity.first->second) == entry.evaluator_fingerprint &&
                std::get<3>(task_identity.first->second) == entry.difficulty),
                "one task ID changed world or task fingerprint");

        if (entry.revisit_of) {
            require(entry.phase == Phase::DelayedRevisit ||
                    entry.phase == Phase::PostSequenceRetention,
                    "only delayed-revisit or post-sequence-retention entries may reference an earlier encounter");
            const auto prior = encounter_positions.find(*entry.revisit_of);
            require(prior != encounter_positions.end() && prior->second < i,
                    "delayed revisit must reference an earlier encounter");
            const auto& original = ordered_encounters[prior->second];
            require(entry.task_id == original.task_id &&
                    entry.world_id == original.world_id &&
                    entry.world_fingerprint == original.world_fingerprint &&
                    entry.family == original.family &&
                    entry.split == original.split &&
                    entry.seed == original.seed &&
                    entry.task_fingerprint == original.task_fingerprint &&
                    entry.evidence_fingerprint == original.evidence_fingerprint &&
                    entry.evaluator_fingerprint == original.evaluator_fingerprint &&
                    entry.difficulty == original.difficulty,
                    "delayed revisit changed its original task/evidence/evaluator/difficulty identity");
            require(entry.intervening_encounters == i - prior->second - 1,
                    "delayed revisit intervening-encounter count is incorrect");
        } else {
            require(entry.intervening_encounters == 0,
                    "non-revisit encounter declares an intervening-encounter count");
            require(entry.phase != Phase::DelayedRevisit &&
                    entry.phase != Phase::PostSequenceRetention,
                    "revisit/retention encounter has no original encounter reference");
        }
    }
}

std::string Manifest::canonical_json() const {
    validate();
    std::ostringstream out;
    const auto append_partitions = [&](const char* name,
                                       const std::vector<ana::task::WorldPartition>& source) {
        auto records = source;
        std::sort(records.begin(), records.end(), [](const auto& a, const auto& b) {
            return a.world_id < b.world_id;
        });
        out << json_quote(name) << ":[";
        for (std::size_t i = 0; i < records.size(); ++i) {
            if (i) out << ',';
            out << "{\"world_id\":" << json_quote(records[i].world_id)
                << ",\"world_fingerprint\":" << json_quote(records[i].world_fingerprint) << '}';
        }
        out << ']';
    };
    out << "{\"id\":" << json_quote(id)
        << ",\"schema_version\":" << schema_version
        << ",\"protocol_id\":" << json_quote(protocol_id)
        << ",\"protocol_version\":" << json_quote(protocol_version)
        << ",\"condition_id\":" << json_quote(condition_id)
        << ",\"adapter_fingerprint\":" << json_quote(adapter_fingerprint)
        << ",\"source_revision\":" << json_quote(source_revision)
        << ",\"generator_version\":" << json_quote(generator_version)
        << ",\"difficulty_schema_id\":" << json_quote(difficulty_schema_id)
        << ",\"dataset_manifest_fingerprint\":" << json_quote(dataset_manifest_fingerprint)
        << ",\"dataset_manifest\":{\"id\":" << json_quote(dataset_manifest.id)
        << ",\"schema_version\":" << dataset_manifest.schema_version
        << ",\"dataset_version\":" << json_quote(dataset_manifest.dataset_version) << ',';
    append_partitions("development", dataset_manifest.development);
    out << ',';
    append_partitions("validation", dataset_manifest.validation);
    out << ',';
    append_partitions("held_out", dataset_manifest.held_out);
    out << "},\"ordered_encounters\":[";
    for (std::size_t i = 0; i < ordered_encounters.size(); ++i) {
        if (i) out << ',';
        const auto& entry = ordered_encounters[i];
        out << "{\"encounter_id\":" << json_quote(entry.encounter_id)
            << ",\"phase\":" << json_quote(phase_name(entry.phase))
            << ",\"task_id\":" << json_quote(entry.task_id)
            << ",\"world_id\":" << json_quote(entry.world_id)
            << ",\"world_fingerprint\":" << json_quote(entry.world_fingerprint)
            << ",\"family\":" << json_quote(ana::task::task_family_name(entry.family))
            << ",\"split\":" << json_quote(ana::task::split_name(entry.split))
            << ",\"seed\":" << entry.seed
            << ",\"task_fingerprint\":" << json_quote(entry.task_fingerprint)
            << ",\"evidence_fingerprint\":" << json_quote(entry.evidence_fingerprint)
            << ",\"evaluator_fingerprint\":" << json_quote(entry.evaluator_fingerprint)
            << ",\"revisit_of\":";
        if (entry.revisit_of) out << json_quote(*entry.revisit_of);
        else out << "null";
        out << ",\"intervening_encounters\":" << entry.intervening_encounters
            << ",\"difficulty\":{\"max_reasoning_depth\":" << entry.difficulty.max_reasoning_depth
            << ",\"permitted_fact_count\":" << entry.difficulty.permitted_fact_count
            << ",\"temporal_fact_count\":" << entry.difficulty.temporal_fact_count
            << ",\"revision_count\":" << entry.difficulty.revision_count
            << ",\"permitted_evidence_count\":" << entry.difficulty.permitted_evidence_count << "}}";
    }
    out << "]}";
    return out.str();
}

std::string Manifest::fingerprint() const {
    return reproducibility_hash(canonical_json());
}

void validate_matched_pair(const Manifest& reference, const Manifest& comparator) {
    reference.validate();
    comparator.validate();
    require(reference.condition_id != comparator.condition_id,
            "matched curriculum conditions must have distinct condition IDs");
    require(reference.adapter_fingerprint != comparator.adapter_fingerprint,
            "matched curriculum conditions must record distinct adapter fingerprints");
    auto normalized_reference = reference;
    auto normalized_comparator = comparator;
    normalized_reference.condition_id = normalized_comparator.condition_id = "matched-condition";
    normalized_reference.adapter_fingerprint = normalized_comparator.adapter_fingerprint =
        "matched-adapter";
    require(normalized_reference.canonical_json() == normalized_comparator.canonical_json(),
            "matched conditions do not share exact task order, permitted evidence, splits and difficulty vectors");
}

void ScoreObservation::validate() const {
    require(false_witness_count <= returned_witness_count,
            "false witness count exceeds returned witness count");
}

ScoreSummary summarize(const std::vector<ScoreObservation>& observations) {
    require(!observations.empty(), "cannot summarize an empty score set");
    ScoreSummary result;
    result.examples = observations.size();
    std::size_t answer = 0, witness = 0, status = 0, abstention = 0;
    for (const auto& observation : observations) {
        observation.validate();
        answer += observation.answer_correct ? 1u : 0u;
        witness += observation.witness_correct ? 1u : 0u;
        status += observation.status_correct ? 1u : 0u;
        abstention += observation.abstention_correct ? 1u : 0u;
        result.false_witnesses += observation.false_witness_count;
        result.returned_witnesses += observation.returned_witness_count;
    }
    result.answer_accuracy = mean_count(answer, result.examples);
    result.witness_accuracy = mean_count(witness, result.examples);
    result.status_accuracy = mean_count(status, result.examples);
    result.abstention_accuracy = mean_count(abstention, result.examples);
    result.false_witness_rate = mean_count(result.false_witnesses, result.returned_witnesses);
    return result;
}

RetentionDelta retention_delta(const ScoreObservation& entry,
                               const ScoreObservation& post) {
    entry.validate();
    post.validate();
    return {
        static_cast<double>(post.answer_correct) - static_cast<double>(entry.answer_correct),
        static_cast<double>(post.witness_correct) - static_cast<double>(entry.witness_correct),
        static_cast<double>(post.status_correct) - static_cast<double>(entry.status_correct),
        static_cast<double>(post.abstention_correct) - static_cast<double>(entry.abstention_correct)
    };
}

} // namespace ana::curriculum
