#pragma once

#include "ana_checkpoint.hpp"
#include "ana_experience.hpp"
#include "ana_neural.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace ana::learning {

struct ReadoutLabel {
    ana::task::AnswerStatus status = ana::task::AnswerStatus::InsufficientEvidence;
    std::string slot;
    std::string value;
    void validate() const;
};

struct ReadoutParameters {
    std::size_t input_dim = 0;
    std::string base_parameter_version;
    std::vector<ReadoutLabel> labels;
    std::vector<double> weights; // row-major [label][representation feature]
    std::vector<double> biases;
    std::string version;
    std::size_t update_steps_applied = 0;
    void validate() const;
    std::string canonical_json() const;
    std::string digest() const;
    static ReadoutParameters parse(const std::string& json);
};

struct ReadoutTrainingExample {
    std::vector<double> representation;
    std::size_t target_label = 0;
    std::string experience_id;
    std::string feedback_event_id;
    std::string feedback_digest_sha256; // SHA-256 of the exact FeedbackRecorded event envelope.
    void validate(std::size_t input_dim, std::size_t label_count) const;
};

struct ReadoutUpdateReceipt {
    std::size_t examples = 0;
    std::size_t update_steps = 0;
    double gradient_l2_before_clip = 0.0;
    double gradient_l2_after_clip = 0.0;
    double parameter_delta_l2 = 0.0;
    double learning_rate = 0.001;
    double gradient_l2_cap = 1.0;
    double parameter_delta_l2_cap = 0.001;
    std::string training_batch_digest;
    std::string training_examples_digest_sha256;
    std::string training_batch_manifest_json;
    std::vector<std::string> feedback_event_digests_sha256;
    std::string before_digest;
    std::string after_digest;
    std::vector<std::string> experience_ids;
    std::vector<std::string> feedback_event_ids;
    void validate() const;
    std::string canonical_json() const;
};

struct DevelopmentLearningBatch;

struct FrozenValidationProbe {
    std::string probe_id, world_id, world_fingerprint, task_id, task_fingerprint, evidence_fingerprint;
    std::vector<double> representation;
    ReadoutLabel evaluator_target; // evaluator-only; never passed to TaskOutputReadout
};
struct FrozenValidationManifest {
    std::string manifest_id, protocol_id, protocol_version;
    std::string dataset_manifest_id, dataset_manifest_fingerprint;
    std::vector<FrozenValidationProbe> probes;
    void validate(const ana::task::DatasetManifest& dataset, std::size_t input_dim) const;
    std::string canonical_json() const;
    std::string digest() const;
};
struct ReadoutValidationProbeResult {
    std::string probe_id, prediction_id;
    ReadoutLabel evaluator_target, prediction;
    bool correct = false;
};
struct ReadoutValidationReceipt {
    std::string protocol_id, protocol_version;
    std::string parent_checkpoint_id, parent_manifest_digest, candidate_checkpoint_id;
    std::string readout_parameter_digest, training_batch_digest;
    std::string dataset_manifest_id, dataset_manifest_fingerprint;
    std::string validation_manifest_id, validation_manifest_digest;
    std::size_t probe_count = 0, correct_count = 0;
    std::vector<ReadoutValidationProbeResult> results;
    void validate() const;
    std::string canonical_json() const;
    std::string digest() const;
    static ReadoutValidationReceipt parse(const std::string& json);
};

class TaskOutputReadout {
public:
    static constexpr std::size_t MaximumBatchExamples = 8;
    static constexpr double LearningRate = 0.001;
    static constexpr double MaximumGradientL2 = 1.0;
    static constexpr double MaximumParameterDeltaL2 = 0.001;

    explicit TaskOutputReadout(ReadoutParameters parameters);
    static TaskOutputReadout abstention_only(std::size_t input_dim,
        const std::string& base_parameter_version,const std::string& readout_version);
    ana::experience::PredictionData predict(
        const ana::neural::NeuralOutput& representation,
        const std::string& prediction_id) const;
    ReadoutUpdateReceipt train_once(const std::vector<ReadoutTrainingExample>& examples,
                                    const std::string& exact_batch_digest = {},
                                    const std::string& exact_batch_manifest_json = {});
    const ReadoutParameters& parameters() const noexcept { return parameters_; }
    std::string parameter_digest() const { return parameters_.digest(); }
    std::size_t update_steps_applied() const noexcept { return parameters_.update_steps_applied; }
    std::size_t validation_passes_applied() const noexcept { return validation_passes_applied_; }
private:
    friend class ReadoutCandidateCheckpoint;
    friend class ReadoutValidationEvaluator;
    ReadoutParameters parameters_;
    std::size_t validation_passes_applied_ = 0;
};

class ReadoutValidationEvaluator {
public:
    static ReadoutValidationReceipt evaluate_once(
        const ana::runtime::DevelopmentalCheckpointStore& store,
        TaskOutputReadout& readout, const ana::task::DatasetManifest& dataset,
        const FrozenValidationManifest& manifest, const std::string& parent_checkpoint_id,
        const std::string& parent_manifest_digest, const std::string& candidate_checkpoint_id,
        const DevelopmentLearningBatch& batch, const ReadoutUpdateReceipt& update);
};

struct CandidateCheckpointReceipt {
    std::string parent_checkpoint_id;
    std::string candidate_checkpoint_id;
    std::string parent_manifest_digest;
    std::string candidate_manifest_digest;
    std::string frozen_neural_payload_digest;
    std::string readout_parameter_digest;
    std::string validation_receipt_digest;
    std::size_t update_steps = 0;
    void validate() const;
};

class ReadoutCandidateCheckpoint {
public:
    static CandidateCheckpointReceipt commit(
        const ana::runtime::DevelopmentalCheckpointStore& store,
        const std::string& parent_checkpoint_id,
        const std::string& candidate_checkpoint_id,
        const std::string& child_source_revision,
        const TaskOutputReadout& readout,
        const ReadoutUpdateReceipt& update,
        const DevelopmentLearningBatch& batch,
        const ReadoutValidationReceipt& validation);
    static TaskOutputReadout restore(
        const ana::runtime::DevelopmentalCheckpointStore& store,
        const std::string& parent_checkpoint_id,
        const std::string& candidate_checkpoint_id,
        CandidateCheckpointReceipt* receipt = nullptr,
        ReadoutValidationReceipt* validation = nullptr);
    // A rejected candidate remains immutable and inspectable; rollback selects the verified parent
    // for continued execution without changing the store's active-checkpoint pointer.
    static std::string rollback_to_parent(
        const ana::runtime::DevelopmentalCheckpointStore& store,
        const std::string& parent_checkpoint_id,
        const std::string& candidate_checkpoint_id);
};

} // namespace ana::learning
