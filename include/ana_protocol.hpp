#pragma once

#include "ana_task.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace ana::protocol {

// Cryptographic digest utility shared by versioned ANA record contracts.
std::string sha256_hex(const std::string& value);

enum class Component : std::uint32_t { Relational=1u, Temporal=2u, Neural=4u };
inline std::uint32_t bit(Component c) { return static_cast<std::uint32_t>(c); }

struct ConditionSpec {
    std::string id;
    std::uint32_t schema_version=1;
    std::uint32_t components=0;
    std::string implementation_version;
    std::string input_representation;
    std::string information_access_policy;
    std::uint64_t query_budget=0;
    std::uint64_t memory_budget_bytes=0;
    std::uint64_t compute_budget=0;
    bool learning_enabled=false;
    std::string baseline_source;
    std::string parameter_count="not_applicable";
    std::string tuning_budget="zero_learning";
    std::map<std::string,std::string> applicability;
    void validate() const;
};

class ConditionRegistry {
public:
    void add(ConditionSpec condition);
    const ConditionSpec& at(const std::string& id) const;
    const std::map<std::string,ConditionSpec>& all() const noexcept { return conditions_; }
    std::string fingerprint() const;
    bool matches(const ConditionSpec& candidate) const;
    static ConditionRegistry ana06_defaults();
private:
    std::map<std::string,ConditionSpec> conditions_;
};

struct MatchedInput {
    std::string world_fingerprint;
    std::string task_fingerprint;
    std::string query_fingerprint;
    std::string permitted_evidence_fingerprint;
    std::string split;
    std::uint64_t seed=0;
    std::uint64_t query_budget=0;
    std::uint64_t memory_budget_bytes=0;
    std::uint64_t compute_budget=0;
    void validate() const;
};

class MatchedConditionSet {
public:
    MatchedConditionSet();
    explicit MatchedConditionSet(ConditionRegistry registry);
    void add(const ConditionSpec& condition, const MatchedInput& input);
    void validate_complete(const std::vector<std::string>& required_conditions) const;
    std::size_t size() const noexcept { return entries_.size(); }
private:
    ConditionRegistry registry_;
    std::map<std::string,MatchedInput> entries_;
};

struct PredictionRecord {
    std::string run_id, condition_id, instance_id, world_id;
    std::uint64_t seed=0;
    ana::task::AnswerStatus status=ana::task::AnswerStatus::InsufficientEvidence;
    std::vector<ana::task::AnswerElement> answers;
    std::vector<std::string> witness_ids;
    std::uint64_t latency_nanoseconds=0;
    std::uint64_t peak_memory_bytes=0;
    std::string error;
    bool output_present=true;
    bool timed_out=false;
    bool temporal_executed=false, relational_executed=false, neural_executed=false;
};

struct FamilyMetric {
    bool applicable=false;
    std::size_t examples=0;
    std::size_t exact_examples=0, expected=0, true_positive=0, false_positive=0, false_negative=0;
    double precision=0.0, recall=0.0, exact_rate=0.0;
    bool exact=false;
};

struct EvaluationRecord {
    std::string run_id, condition_id, instance_id, world_id;
    std::uint64_t seed=0;
    ana::task::AnswerStatus expected_status=ana::task::AnswerStatus::InsufficientEvidence;
    ana::task::AnswerStatus predicted_status=ana::task::AnswerStatus::InsufficientEvidence;
    bool exact_match=false;
    bool status_matches=false;
    double answer_coverage=0.0;
    double witness_recall=0.0;
    std::size_t false_witness_count=0;
    std::size_t predicted_witness_count=0;
    std::size_t required_answer_count=0, covered_answer_count=0;
    std::size_t required_witness_count=0, recalled_witness_count=0;
    bool witness_metric_applicable=false;
    FamilyMetric path_metric, temporal_metric, revision_metric;
    FamilyMetric ambiguity_metric, conflict_metric;
    bool missing_output=false, timed_out=false;
    bool temporal_executed=false, relational_executed=false, neural_executed=false;
    std::string error;
};

struct MetricSummary {
    std::size_t examples=0, exact_matches=0, answer_elements=0, answer_elements_covered=0;
    std::size_t witness_examples=0, witness_expected=0, witness_recalled=0, false_witnesses=0, witness_predictions=0;
    std::size_t missing_outputs=0, status_matches=0, timeouts=0;
    double exact_match_rate=0.0, answer_coverage=0.0, witness_recall=0.0;
    double false_witness_rate=0.0, status_accuracy=0.0, timeout_rate=0.0;
    FamilyMetric path_metric, temporal_metric, revision_metric;
    FamilyMetric ambiguity_metric, conflict_metric;
    std::size_t temporal_executions=0, relational_executions=0, neural_executions=0;
    std::array<std::array<std::size_t,5>,5> status_confusion{};
};

struct PairedMetricSummary {
    std::size_t paired_worlds=0;
    double mean_exact_match_difference=0.0;
    double standard_error=0.0;
};

class IndependentEvaluator {
public:
    static constexpr std::uint32_t MetricVersion=2;
    EvaluationRecord evaluate(const PredictionRecord& prediction,
                              const ana::task::GroundTruth& truth) const;
    EvaluationRecord evaluate(const PredictionRecord& prediction,
                              const ana::task::TaskInstance& instance,
                              const ana::task::GroundTruth& truth) const;
    MetricSummary summarize(const std::vector<EvaluationRecord>& records) const;
    PairedMetricSummary summarize_paired(const std::vector<EvaluationRecord>& left,
                                         const std::vector<EvaluationRecord>& right) const;
};

struct ReplayIdentity {
    std::string source_revision, config_fingerprint, dataset_fingerprint, condition_id, evaluator_version;
};

struct PortableRunArtifact {
    std::uint32_t schema_version=2;
    std::string run_id, source_revision, config_fingerprint, dataset_fingerprint;
    std::string condition_id, evaluator_version;
    std::string predictions_jsonl, evaluations_jsonl, traces_jsonl, checkpoint_json;
    // Typed, evaluator-side portable payloads. These are never copied into runtime inputs.
    std::string dataset_manifest_json, task_instances_jsonl, evidence_packets_jsonl, ground_truth_jsonl;
    std::string integrity_sha256;
    void validate() const;
    std::string canonical_json(bool include_digest=true) const;
    void seal();
    void verify() const;
    void require_replay_identity(const ReplayIdentity& expected) const;
    void write(const std::filesystem::path& path) const;
    static PortableRunArtifact parse(const std::string& json);
    static PortableRunArtifact read(const std::filesystem::path& path);
};

} // namespace ana::protocol
