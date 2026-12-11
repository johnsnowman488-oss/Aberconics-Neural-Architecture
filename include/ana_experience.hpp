#pragma once

#include "ana_task.hpp"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace ana::experience {

enum class JournalOpenMode { CreateNew, Resume };

enum class EventType {
    Received, EvidenceSealed, PredictionCommitted, FeedbackRecorded,
    ExecutionFailed, ExperienceCommitted, EligibilityReview, CorrectionRecorded
};
enum class ExecutionStatus {
    Pending, PredictionCommitted, Completed, FailedBeforePrediction,
    FailedAfterPrediction, InterruptedBeforePrediction,
    InterruptedAfterPrediction, Invalid
};
enum class IntegrityEligibility { Valid, Invalid, Incomplete };
enum class AccessEligibility { Eligible, Deferred, Excluded };

const char* event_type_name(EventType value) noexcept;
const char* execution_status_name(ExecutionStatus value) noexcept;

struct ExecutionProvenance {
    std::string run_id;
    std::string condition_id;
    std::string source_commit;
    std::string compiler_id;
    std::string compiler_version;
    std::string cmake_version;
    std::string build_type;
    std::string platform;
    std::string task_provider_id;
    std::string evaluator_id;
    std::string config_fingerprint;
    std::string dataset_fingerprint;
    std::string architecture_version;
    std::string parameter_version;
    std::optional<std::string> checkpoint_ref;
    void validate() const;
};

struct FeedbackItem {
    std::string feedback_id;
    std::string source_id;
    std::string content_json;
    std::uint64_t available_sequence = 0;
    std::string verification_status;
    std::string policy_id;
    void validate() const;
};

struct EligibilityDecision {
    IntegrityEligibility integrity = IntegrityEligibility::Incomplete;
    AccessEligibility retrieval = AccessEligibility::Deferred;
    AccessEligibility learning = AccessEligibility::Deferred;
    std::string reason;
    std::string policy_id;
    void validate() const;
};

struct CorrectionItem {
    std::string correction_id;
    std::string target_event_id;
    std::string operation;
    std::string source_id;
    std::string reason;
    std::string content_json;
    std::string policy_id;
    void validate() const;
};

struct PredictionData {
    std::string prediction_id;
    ana::task::AnswerStatus answer_status = ana::task::AnswerStatus::InsufficientEvidence;
    std::vector<ana::task::AnswerElement> answers;
    std::vector<std::string> cited_witness_ids;
    void validate() const;
};

struct LifecycleEvent {
    std::string event_id;
    std::string experience_id;
    std::string stream_id;
    std::uint64_t encounter_sequence = 0;
    std::uint64_t event_sequence = 0;
    EventType type = EventType::Received;
    std::string payload_json;
    std::string actor_id;
    std::string policy_id;
    std::string previous_event_id;
    std::string digest_sha256;

    std::string canonical_json(bool include_digest = true) const;
    void seal();
    void verify() const;
};

// Deliberately contains no GroundTruth, split membership, generator seed,
// oracle result or evaluator metric. TaskInstance contains only permitted input.
struct LearnerProjection {
    std::string experience_id;
    std::string stream_id;
    std::uint64_t encounter_sequence = 0;
    std::string task_instance_json;
    ExecutionProvenance execution;
    std::string evidence_fingerprint;
    std::string evidence_policy_id;
    std::optional<PredictionData> prediction;
    std::vector<FeedbackItem> authorised_feedback;
    ExecutionStatus execution_status = ExecutionStatus::Pending;
    std::string canonical_json() const;
};

class ExperienceLedger {
public:
    ExperienceLedger(std::filesystem::path jsonl_path, std::string stream_id,
                    JournalOpenMode mode = JournalOpenMode::CreateNew);
    ~ExperienceLedger();
    ExperienceLedger(const ExperienceLedger&) = delete;
    ExperienceLedger& operator=(const ExperienceLedger&) = delete;

    // CreateNew remains the default and rejects non-empty journals. Resume is explicit:
    // it verifies and losslessly reconstructs a schema-v2 projection under a single-writer lock.
    // Legacy RECEIVED schema-v1 journals remain read-only because provenance is incomplete.
    std::uint64_t begin(const std::string& experience_id,
                       const std::string& received_event_id,
                       const ana::task::TaskInstance& task,
                       const ExecutionProvenance& execution,
                       const std::string& actor_id);
    void seal_evidence(const std::string& event_id, const std::string& actor_id);
    void commit_prediction(const std::string& event_id,
                           const PredictionData& prediction,
                           const std::string& actor_id);
    // Calls the evaluator only after the prediction event has been flushed and sealed.
    // The evaluator may close over audit-only truth; that data is never passed to the adapter.
    PredictionData execute_prediction_barrier(
        const std::string& event_id,
        const std::string& actor_id,
        const std::function<PredictionData(const ana::task::TaskInstance&)>& architecture,
        const std::function<void(const PredictionData&)>& evaluator);
    void append_feedback(const std::string& event_id,
                         const FeedbackItem& feedback,
                         bool explicitly_authorised,
                         const std::string& actor_id);
    void record_failure(const std::string& event_id,
                        ExecutionStatus status,
                        const std::string& reason,
                        const std::string& actor_id);
    void commit_experience(const std::string& event_id, const std::string& actor_id);
    void review_eligibility(const std::string& event_id,
                            const EligibilityDecision& decision,
                            const std::string& actor_id);
    // Corrections are append-only and may target a previously committed encounter.
    void append_correction(const std::string& event_id,
                           const CorrectionItem& correction,
                           const std::string& actor_id);

    LearnerProjection learner_projection() const;
    // Read-only snapshot of the just-completed encounter after eligibility review, before begin() advances the ledger.
    LearnerProjection committed_projection() const;
    const std::vector<LifecycleEvent>& events() const noexcept { return events_; }
    void verify_journal() const;
    // Read-only integrity/sequence verification for a sealed journal after process restart.
    static void verify_journal_file(const std::filesystem::path& jsonl_path);
    static std::vector<LifecycleEvent> read_verified_journal(const std::filesystem::path& jsonl_path);

private:
    LifecycleEvent append(const std::string& event_id, EventType type,
                          const std::string& payload_json,
                          const std::string& actor_id,
                          const std::string& policy_id = {});
    void require_active() const;
    void restore_from_events(const std::vector<LifecycleEvent>& events);

    std::filesystem::path path_;
    std::filesystem::path writer_lock_path_;
    std::string stream_id_;
    std::string experience_id_;
    std::uint64_t encounter_sequence_ = 0;
    std::uint64_t next_event_sequence_ = 1;
    ana::task::TaskInstance task_;
    ExecutionProvenance execution_;
    std::string evidence_fingerprint_;
    std::string evidence_policy_id_;
    std::optional<PredictionData> prediction_;
    std::vector<FeedbackItem> feedback_;
    ExecutionStatus execution_status_ = ExecutionStatus::Pending;
    bool active_ = false;
    bool evidence_sealed_ = false;
    bool experience_committed_ = false;
    std::vector<LifecycleEvent> events_;
    std::map<std::string,std::string> event_id_content_;
    std::map<std::string,std::string> experience_id_content_;
    std::map<std::string,std::uint64_t> experience_sequence_;
    std::map<std::string,std::string> event_owner_;
    std::map<std::string,std::string> prediction_id_content_;
    std::map<std::string,std::string> feedback_id_content_;
    std::map<std::string,std::string> correction_id_content_;
};

} // namespace ana::experience
