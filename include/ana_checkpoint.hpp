#pragma once
#include "ana_orchestrator.hpp"
#include "ana_history.hpp"
#include <string>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <vector>
namespace ana::runtime {
std::string canonical_checkpoint(const LearningDisabledOrchestrator::Checkpoint& checkpoint);
std::string checkpoint_hash(const LearningDisabledOrchestrator::Checkpoint& checkpoint);
LearningDisabledOrchestrator::Checkpoint parse_checkpoint_json(const std::string& json);
void restore_checkpoint_json(const std::string& json, LearningDisabledOrchestrator& orchestrator);
std::unique_ptr<ana::neural::NeuralProcessor> parse_neural_processor_checkpoint_json(const std::string& json);

enum class CheckpointSectionAvailability { Available, NotApplicable, Unavailable };
struct DevelopmentalCheckpointSection {
    std::string name;
    CheckpointSectionAvailability availability = CheckpointSectionAvailability::Available;
    std::string digest_sha256;
    std::uint64_t payload_bytes = 0;
};
struct DevelopmentalCheckpointManifest {
    std::uint32_t schema_version = 1;
    std::string checkpoint_id;
    std::string parent_checkpoint_id;
    std::string source_revision;
    std::string architecture_version;
    std::string parameter_version;
    std::string config_fingerprint;
    std::string condition_id;
    std::string experience_ledger_digest;
    std::string integration_ledger_digest;
    std::string history_index_digest;
    std::string hlg_source_revision;
    std::vector<DevelopmentalCheckpointSection> sections;
    std::string integrity_sha256;
    std::string canonical_json(bool include_digest = true) const;
    void seal();
    void verify() const;
    bool restorable() const noexcept;
};
struct CheckpointEncounterSeed {
    std::uint64_t encounter_sequence = 0;
    std::string task_id;
    std::uint64_t seed = 0;
    bool operator==(const CheckpointEncounterSeed& other) const noexcept {
        return encounter_sequence == other.encounter_sequence && task_id == other.task_id && seed == other.seed;
    }
};
struct CheckpointContinuationMetadata {
    std::uint32_t schema_version = 1;
    std::string experiment_id;
    std::string stream_id;
    std::uint64_t next_encounter_sequence = 0;
    std::string task_provider_id;
    std::string generator_version;
    std::string dataset_manifest_digest;
    std::string split_manifest_digest;
    std::string source_revision;
    std::string config_fingerprint;
    std::string condition_id;
    bool global_rng_state_available = false;
    std::string global_rng_algorithm;
    std::string global_rng_state;
    std::string global_rng_state_digest;
    std::string global_rng_not_applicable_reason;
    std::vector<CheckpointEncounterSeed> encounter_seeds;
    std::string scheduler_state_payload;
    std::string scheduler_state_digest;
    void validate() const;
    std::string canonical_json() const;
};
CheckpointContinuationMetadata parse_checkpoint_continuation_json(const std::string& json);
struct DevelopmentalCheckpointCompatibility {
    std::string architecture_version;
    std::string config_fingerprint;
    std::string condition_id;
};
struct DevelopmentalCheckpointSectionInput {
    CheckpointSectionAvailability availability = CheckpointSectionAvailability::Available;
    std::string payload;
};
struct CheckpointTemporaryFileRecord {
    std::string relative_path;
    std::uint64_t payload_bytes = 0;
    std::string content_sha256;
};
struct DevelopmentalCheckpointResourceStats {
    std::uint64_t section_count = 0;
    std::uint64_t logical_payload_bytes = 0;
    std::uint64_t unique_payload_object_count = 0;
    std::uint64_t unique_payload_bytes = 0;
    std::uint64_t manifest_bytes = 0;
};
class DevelopmentalCheckpointStore {
public:
    explicit DevelopmentalCheckpointStore(std::filesystem::path root);
    DevelopmentalCheckpointManifest commit(
        DevelopmentalCheckpointManifest manifest,
        const std::map<std::string, DevelopmentalCheckpointSectionInput>& sections) const;
    DevelopmentalCheckpointManifest load_manifest(const std::string& checkpoint_id) const;
    std::string read_payload(const DevelopmentalCheckpointManifest& manifest,
                             const std::string& section_name) const;
    std::map<std::string, std::string> restore_payloads(
        const DevelopmentalCheckpointManifest& manifest) const;
    DevelopmentalCheckpointManifest fork(
        const std::string& parent_checkpoint_id,
        const std::string& child_checkpoint_id,
        const std::string& child_source_revision) const;
    void verify(const DevelopmentalCheckpointManifest& manifest) const;
    DevelopmentalCheckpointResourceStats resource_stats(const DevelopmentalCheckpointManifest& manifest) const;
    std::vector<std::string> checkpoint_ids() const;
    std::vector<std::string> orphan_payload_object_digests() const;
    std::vector<CheckpointTemporaryFileRecord> temporary_checkpoint_files() const;
    void activate(const std::string& checkpoint_id, const std::string& approval_record_id,
                  const std::string& validation_receipt_sha256) const;
    void rollback_to(const std::string& checkpoint_id, const std::string& rollback_record_id,
                     const std::string& validation_receipt_sha256) const;
    std::string active_checkpoint_id() const;
    void verify_history_pins(const DevelopmentalCheckpointManifest& manifest,
                              const ana::history::HistoryIndex& history_index) const;
    void restore_learning_disabled(const DevelopmentalCheckpointManifest& manifest,
                                   LearningDisabledOrchestrator& orchestrator,
                                   const ana::neural::NeuralProcessor& processor,
                                   const ana::history::HistoryIndex& history_index,
                                   const DevelopmentalCheckpointCompatibility& compatibility) const;
    const std::filesystem::path& root() const noexcept { return root_; }
    static const std::vector<std::string>& required_sections();
private:
    std::filesystem::path object_path(const std::string& digest) const;
    std::filesystem::path manifest_path(const std::string& checkpoint_id) const;
    std::filesystem::path root_;
};
struct CheckpointHistoryPinSetMismatch {
    std::string checkpoint_id;
    std::vector<std::string> tail_record_ids_without_pins;
    std::vector<std::string> pinned_record_ids_not_in_tail;
};
struct CheckpointHistoryPinReconciliation {
    std::vector<std::string> orphan_pin_checkpoint_ids;
    std::vector<std::string> manifests_without_history_pins;
    std::vector<CheckpointHistoryPinSetMismatch> record_set_mismatches;
};
CheckpointHistoryPinReconciliation inspect_checkpoint_history_pins(
    const DevelopmentalCheckpointStore& checkpoints,
    const ana::history::HistoryIndex& history_index);
std::map<std::string, DevelopmentalCheckpointSectionInput> capture_learning_disabled_sections(
    const LearningDisabledOrchestrator::Checkpoint& runtime_checkpoint,
    const ana::neural::NeuralProcessor& processor,
    const std::map<std::string, DevelopmentalCheckpointSectionInput>& auxiliary_sections);
}
