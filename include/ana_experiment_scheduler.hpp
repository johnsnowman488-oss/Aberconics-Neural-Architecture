#pragma once

#include "ana_experiment.hpp"
#include "ana_task_generators.hpp"

#include <optional>
#include <string>
#include <vector>

namespace ana::experiment {

struct GeneratedTaskScheduleEntry {
    ana::task::TaskFamily family = ana::task::TaskFamily::F1Relational;
    std::string world_id;
    ana::world::RevisionOperation revision_scenario = ana::world::RevisionOperation::Correct;
};

// Production deterministic task provider. Its schedule is fixed by the versioned
// DatasetManifest, selected split and ordered request list. Ground truth is discarded
// at the provider boundary; only the portable TaskInstance enters TaskInput.
class GeneratedTaskProvider final : public CheckpointableTaskProvider {
public:
    static std::uint64_t derive_encounter_seed(std::uint64_t master_seed,
        std::uint64_t encounter_sequence,ana::task::TaskFamily family,
        const std::string& world_id,ana::world::RevisionOperation revision_scenario);
    GeneratedTaskProvider(std::string stream_id,
                          std::string source_revision,
                          std::uint64_t master_seed,
                          ana::task::DatasetManifest dataset_manifest,
                          ana::task::Split split,
                          std::vector<GeneratedTaskScheduleEntry> schedule,
                          std::string provider_id = "ana-generated-task-provider-v1");

    std::size_t expected_examples() const noexcept override { return schedule_.size(); }
    bool next(TaskInput& input) override;
    std::string stream_id() const override { return stream_id_; }
    std::string provider_id() const override { return provider_id_; }
    std::string generator_version() const override { return ana::task::generators::GeneratorVersion; }
    std::string dataset_manifest_digest() const override { return dataset_manifest_digest_; }
    std::string split_manifest_digest() const override { return split_manifest_digest_; }
    std::string source_revision() const override { return source_revision_; }
    std::uint64_t next_dispatch_index() const noexcept override { return cursor_; }
    std::vector<ana::runtime::CheckpointEncounterSeed> completed_encounter_seeds() const override {
        return encounter_seeds_;
    }
    std::string scheduler_state_payload() const override;
    void restore_scheduler_state(
        const std::string& payload,
        const std::vector<ana::runtime::CheckpointEncounterSeed>& encounter_seeds) override;
    void acknowledge_completed(const TaskInput& input) override;

private:
    std::uint64_t derive_seed(std::size_t index) const;
    std::string schedule_fingerprint() const;
    ana::task::generators::GeneratedTask materialize(std::size_t index) const;
    void validate_schedule_entry(std::size_t index,
                                 const ana::task::generators::GeneratedTask& generated) const;

    std::string stream_id_;
    std::string source_revision_;
    std::string provider_id_;
    std::uint64_t master_seed_ = 0;
    ana::task::DatasetManifest dataset_manifest_;
    ana::task::Split split_ = ana::task::Split::Development;
    std::vector<GeneratedTaskScheduleEntry> schedule_;
    std::string dataset_manifest_digest_;
    std::string split_manifest_digest_;
    std::string schedule_digest_;
    std::uint64_t cursor_ = 0;
    std::vector<ana::runtime::CheckpointEncounterSeed> encounter_seeds_;
    std::optional<TaskInput> pending_;
};

} // namespace ana::experiment
