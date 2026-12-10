#pragma once

#include "ana_task.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ana::curriculum {

enum class Phase {
    EntryBaseline,
    FamilyAcquisition,
    Interleaved,
    DelayedRevisit,
    Correction,
    CompositionTransfer,
    PostSequenceRetention
};

const char* phase_name(Phase phase) noexcept;

// Evaluator-side manifest entry. This structure is never passed to the architecture adapter.
struct Encounter {
    std::string encounter_id;
    Phase phase = Phase::EntryBaseline;
    std::string task_id;
    std::string world_id;
    std::string world_fingerprint;
    ana::task::TaskFamily family = ana::task::TaskFamily::F1Relational;
    ana::task::Split split = ana::task::Split::Development;
    std::uint64_t seed = 0;
    std::string task_fingerprint;
    std::string evidence_fingerprint;
    std::string evaluator_fingerprint;
    std::optional<std::string> revisit_of;
    std::uint64_t intervening_encounters = 0;
};

struct Manifest {
    std::string id;
    std::uint32_t schema_version = 1;
    std::string protocol_id;
    std::string protocol_version;
    std::string source_revision;
    std::string generator_version;
    std::string dataset_manifest_fingerprint;
    ana::task::DatasetManifest dataset_manifest;
    std::vector<Encounter> ordered_encounters;

    void validate() const;
    std::string canonical_json() const;
    std::string fingerprint() const; // Reproducibility fingerprint, not a cryptographic digest.
};

struct ScoreObservation {
    bool answer_correct = false;
    bool witness_correct = false;
    bool status_correct = false;
    bool abstention_correct = false;
    std::size_t false_witness_count = 0;
    std::size_t returned_witness_count = 0;
    void validate() const;
};

struct ScoreSummary {
    std::size_t examples = 0;
    std::size_t returned_witnesses = 0;
    std::size_t false_witnesses = 0;
    double answer_accuracy = 0.0;
    double witness_accuracy = 0.0;
    double status_accuracy = 0.0;
    double abstention_accuracy = 0.0;
    double false_witness_rate = 0.0;
};

ScoreSummary summarize(const std::vector<ScoreObservation>& observations);

struct RetentionDelta {
    double answer_delta = 0.0;
    double witness_delta = 0.0;
    double status_delta = 0.0;
    double abstention_delta = 0.0;
};

// Scores must refer to the same predeclared probe, condition, adapter and evidence contract.
RetentionDelta retention_delta(const ScoreObservation& entry,
                               const ScoreObservation& post);

} // namespace ana::curriculum
