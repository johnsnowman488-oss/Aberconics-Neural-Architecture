#pragma once

#include "ana_curriculum.hpp"
#include "ana_experience_integration.hpp"
#include "ana_learning.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace ana::learning {

struct EncounterExperienceBinding {
    std::uint32_t schema_version = 1;
    std::string binding_id;
    std::string curriculum_manifest_id;
    std::string curriculum_manifest_fingerprint;
    std::size_t encounter_order_index = 0;
    std::string encounter_id;
    std::string task_id;
    std::string world_id;
    std::string world_fingerprint;
    std::string task_fingerprint;
    std::string evidence_fingerprint;
    ana::task::Split split = ana::task::Split::Development;
    std::string adapter_fingerprint;
    std::string prediction_adapter_id;
    std::string prediction_adapter_version;
    std::string decoder_schema_version;
    std::string configuration_digest;
    std::string source_revision;
    std::string stream_id;
    std::string experience_id;
    std::uint64_t encounter_sequence = 0;
    std::string prediction_id;
    std::string base_parameter_version;
    std::string readout_parameter_digest;
    std::string representation_digest;
    std::string received_event_id;
    std::string received_event_digest;
    std::string evidence_sealed_event_id;
    std::string evidence_sealed_event_digest;
    std::string prediction_event_id;
    std::string prediction_event_digest;
    std::string experience_commit_event_id;
    std::string experience_commit_digest_sha256;
    std::string eligibility_event_id;
    std::string eligibility_event_digest;

    std::string reference_bundle_id;
    std::string reference_bundle_event_id;
    std::string reference_bundle_event_digest;
    std::string reference_review_event_id;
    std::string reference_review_event_digest;

    bool no_references_required = false;
    std::string no_references_reason;
    std::string no_references_policy_id;
    std::uint32_t no_references_policy_version = 0;

    void validate() const;
    std::string canonical_json() const;
    std::string digest() const;
};

struct LearningSelectorPolicy {
    std::string policy_id = "ANA-07-WP19B-SELECTOR";
    std::uint32_t policy_version = 1;
    std::vector<std::string> authorised_feedback_policy_ids;
    std::vector<std::string> accepted_feedback_verification_statuses;
    std::size_t maximum_batch_examples = TaskOutputReadout::MaximumBatchExamples;
    void validate() const;
    std::string canonical_json() const;
    std::string digest() const;
};

enum class SelectionDisposition {
    CandidateEligible, Deferred, Redundant, Ambiguous, Contradictory, Invalid, Excluded
};
const char* selection_disposition_name(SelectionDisposition value) noexcept;

struct CapturedLearningUnit {
    EncounterExperienceBinding binding;
    std::string dataset_manifest_id;
    std::string dataset_manifest_fingerprint;
    std::string base_parameter_version;
    std::string binding_digest;
    std::string experience_commit_digest;
    std::string feedback_event_id;
    std::string feedback_event_digest;
    std::string feedback_digest;
    std::string duplicate_key;
    std::string target_canonical;
    ReadoutLabel target;
    std::vector<double> representation;
    std::uint64_t encounter_sequence = 0;
    SelectionDisposition disposition = SelectionDisposition::Deferred;
    std::string reason;
};

struct SelectionDispositionRecord {
    std::string experience_id;
    std::string experience_commit_digest;
    std::string duplicate_key;
    std::string binding_digest;
    std::string binding_json;
    std::string feedback_event_id;
    std::string feedback_event_digest;
    std::string feedback_payload_digest;
    SelectionDisposition disposition = SelectionDisposition::Deferred;
    std::string reason;
};

struct DevelopmentLearningBatch {
    std::string selector_policy_id;
    std::uint32_t selector_policy_version = 1;
    std::string selector_policy_digest;
    std::string selector_policy_json;
    std::string curriculum_manifest_id;
    std::string curriculum_manifest_fingerprint;
    std::string dataset_manifest_id;
    std::string dataset_manifest_fingerprint;
    std::string base_parameter_version;
    std::vector<std::string> selected_experience_ids;
    std::vector<ReadoutLabel> label_vocabulary;
    std::vector<ReadoutTrainingExample> examples;
    std::vector<SelectionDispositionRecord> dispositions;
    std::string batch_digest;

    std::string canonical_json() const;
    void validate() const;
};

class DevelopmentBatchSelector {
public:
    // Capture the just-closed live encounter before ExperienceLedger::begin advances the stream.
    // Only the learner projection, verified journals, host-side curriculum binding and exact
    // pre-feedback NeuralOutput are consumed; evaluator truth is never an input.
    static CapturedLearningUnit capture(
        const ana::experience::ExperienceLedger& experience,
        const ana::experience::ExperienceIntegrationLedger& integration,
        const ana::task::DatasetManifest& dataset_manifest,
        const ana::curriculum::Manifest& curriculum_manifest,
        const ana::curriculum::Encounter& curriculum_encounter,
        const EncounterExperienceBinding& binding,
        const TaskOutputReadout& readout,
        const ana::neural::NeuralOutput& pre_feedback_representation,
        const LearningSelectorPolicy& policy);

    // Deterministically removes exact duplicates, records every disposition and builds
    // a Development-only batch. Fewer than two distinct examples yields a deferred batch.
    static DevelopmentLearningBatch select(
        const std::vector<CapturedLearningUnit>& captured,
        const LearningSelectorPolicy& policy);
    static ReadoutParameters initialize_readout(
        const DevelopmentLearningBatch& batch,
        const std::string& base_parameter_version,
        const std::string& readout_version);
    static ReadoutUpdateReceipt train_once(
        TaskOutputReadout& readout,const DevelopmentLearningBatch& batch);
};

} // namespace ana::learning
