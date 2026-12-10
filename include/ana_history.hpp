#pragma once

#include "ana_temporal.hpp"
#include "ana_orchestrator.hpp"
#include "ana_task.hpp"

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>
#include <tuple>

namespace ana::runtime { struct CycleTrace; }
namespace ana::experience { struct LifecycleEvent; }

namespace ana::history {

class HistoryIndex;
enum class RecordKind : std::uint8_t;
struct HistoryIndexResourceStats {
    std::uint64_t record_count=0;
    std::uint64_t tombstone_count=0;
    std::uint64_t journal_bytes=0;
    std::uint64_t estimated_index_bytes=0;
    std::uint64_t checkpoint_pin_count=0;
    std::uint64_t checkpoint_pinned_payload_bytes=0;
    std::map<RecordKind,std::uint64_t> records_by_kind;
    std::map<std::string,std::uint64_t> records_by_retention_class;
    std::map<std::string,std::uint64_t> indexed_payload_bytes_by_retention_class;
    std::map<std::string,std::uint64_t> live_payload_bytes_by_retention_class;
};



struct HistoryOperationMetrics {
    std::uint64_t elapsed_nanoseconds=0;
    std::uint64_t bytes_processed=0;
    std::uint64_t work_units=0;
    std::uint64_t working_set_bytes_estimate=0;
    // Process-lifetime OS high-water sample at operation completion, not an operation-local peak.
    std::uint64_t process_peak_resident_bytes=0;
};


enum class CapturePoint : std::uint8_t { BeforeCycle=1, AfterCycle=2 };

struct SnapshotIdentity {
    std::string snapshot_id;
    std::string stream_id;
    std::string experience_id;
    std::uint64_t encounter_sequence=0;
    std::string cycle_id;
    CapturePoint capture_point=CapturePoint::AfterCycle;
    std::string source_commit;
    std::string config_fingerprint;
    std::string access_policy_id="ANA_WP16_DEFAULT";
    void validate() const;
};

struct SnapshotReference {
    std::uint32_t schema_version=2;
    std::string reference_kind="SOE_STATE_SNAPSHOT";
    std::string snapshot_id;
    std::string stream_id;
    std::string experience_id;
    std::uint64_t encounter_sequence=0;
    std::string cycle_id;
    CapturePoint capture_point=CapturePoint::AfterCycle;
    std::string source_commit;
    std::string config_fingerprint;
    std::string access_policy_id="ANA_WP16_DEFAULT";
    std::string digest_sha256;
    std::uint64_t payload_bytes=0;
    void validate() const;
};

class SnapshotStore {
public:
    explicit SnapshotStore(std::filesystem::path root);
    SnapshotReference put(const SnapshotIdentity& identity,
                          const temporal::Snapshot& snapshot,
                          HistoryOperationMetrics* metrics=nullptr);
    temporal::Snapshot read(const SnapshotReference& reference,
                            HistoryOperationMetrics* metrics=nullptr) const;
    void verify(const SnapshotReference& reference) const;
    std::uint64_t stored_payload_bytes() const;
    std::uint64_t collect_garbage(const HistoryIndex& index,
                                  HistoryOperationMetrics* metrics=nullptr);
    const std::filesystem::path& root() const noexcept { return root_; }
private:
    std::filesystem::path object_path(const std::string& digest) const;
    std::filesystem::path identity_path(const std::string& stream_id,
                                        const std::string& snapshot_id) const;
    std::filesystem::path root_;
};

std::string capture_point_name(CapturePoint point);
std::string serialize_cycle_trace(const runtime::CycleTrace& trace);

enum class RecordKind : std::uint8_t { SoeStateSnapshot=1, SoeCycleTrace=2, ExperienceEvent=3 };

struct HistoryAccessPolicy {
    std::string policy_id;
    std::uint32_t version=1;
    std::vector<std::string> allowed_reference_access_classes;
    std::vector<RecordKind> allowed_kinds;
    void validate() const;
    bool allows(const std::string& reference_access_class,RecordKind kind) const;
};
class HistoryAccessPolicyRegistry {
public:
    void add(HistoryAccessPolicy policy);
    const HistoryAccessPolicy& at(const std::string& policy_id,std::uint32_t version=1) const;
    static HistoryAccessPolicyRegistry ana07_defaults();
private:
    std::map<std::string,HistoryAccessPolicy> policies_;
};
std::string history_record_access_class_for_split(ana::task::Split split);
std::string history_record_access_class_for_task(const ana::task::DatasetManifest& manifest,
                                                 const ana::task::TaskInstance& task);
enum class RecordAvailability : std::uint8_t { Available=1, Tombstoned=2 };

struct HistoricalReference {
    std::uint32_t schema_version=1;
    RecordKind kind=RecordKind::SoeStateSnapshot;
    std::string record_id;
    std::string stream_id;
    std::string experience_id;
    std::uint64_t encounter_sequence=0;
    std::uint64_t item_sequence=0;
    std::string cycle_id;
    std::string capture_point;
    std::string source_commit;
    std::string config_fingerprint;
    std::string digest_sha256;
    std::uint64_t payload_bytes=0;
    std::string access_policy_id;
    std::string retention_class;
    void validate() const;
    std::string canonical_json() const;
};

struct SequenceGap {
    std::uint64_t first_sequence=0;
    std::uint64_t last_sequence=0;
    std::string reason="NO_RECORDED_ENCOUNTER";
};

struct SelectionDecision {
    std::string record_id;
    std::string reason;
    std::string tie_break;
};

struct ExcludedReference {
    std::string record_id;
    std::string reason;
};

struct RetrievalRequest {
    std::string request_id;
    std::string stream_id;
    std::string current_experience_id;
    std::uint64_t current_sequence=0;
    std::uint64_t first_sequence=0;
    std::uint64_t last_sequence=0;
    std::string query_identity;
    std::vector<RecordKind> allowed_kinds;
    std::string access_policy_id;
    std::uint32_t access_policy_version=1;
    std::string retrieval_policy_id;
    std::uint32_t retrieval_policy_version=1;
    std::uint64_t max_candidates=0;
    std::uint64_t max_reference_bytes=0;
    std::uint64_t max_work_units=0;
    void validate() const;
};

struct RetrievalReceipt {
    std::string request_id;
    std::string stream_id;
    std::string current_experience_id;
    std::uint64_t current_sequence=0;
    std::uint64_t first_sequence=0;
    std::uint64_t last_sequence=0;
    std::string query_identity;
    std::string access_policy_id;
    std::uint32_t access_policy_version=1;
    std::uint64_t max_candidates=0;
    std::uint64_t max_reference_bytes=0;
    std::uint64_t max_work_units=0;
    std::string retrieval_policy_id;
    std::uint32_t retrieval_policy_version=1;
    std::string candidate_manifest_sha256;
    std::vector<HistoricalReference> selected;
    std::vector<SelectionDecision> selection_decisions;
    std::vector<ExcludedReference> excluded;
    std::vector<SequenceGap> gaps;
    std::uint64_t candidate_count=0;
    std::uint64_t future_excluded_count=0;
    std::uint64_t candidates_inspected=0;
    std::uint64_t uninspected_candidates=0;
    bool candidate_manifest_complete=true;
    bool gaps_complete=true;
    std::uint64_t bytes_inspected=0;
    std::uint64_t reference_bytes_returned=0;
    std::uint64_t payload_bytes_referenced=0;
    std::uint64_t work_units=0;
    bool truncated=false;
    std::string digest_sha256;
    std::string canonical_json(bool include_digest=true) const;
    void seal();
    void verify() const;
    void persist(const std::filesystem::path& path) const;
    void verify_persisted(const std::filesystem::path& path) const;
};

struct TombstoneReference {
    HistoricalReference reference;
    std::string reason;
    std::string retention_policy_id;
    std::uint32_t retention_policy_version=0;
};

struct ExactTailManifest {
    std::string tail_id;
    std::string stream_id;
    std::uint64_t first_sequence=0;
    std::uint64_t last_sequence=0;
    std::vector<HistoricalReference> members;
    std::vector<TombstoneReference> tombstones;
    std::vector<SequenceGap> gaps;
    std::string source_receipt_digest;
    std::string digest_sha256;
    std::string canonical_json(bool include_digest=true) const;
    void seal();
    void verify() const;
    void persist(const std::filesystem::path& path) const;
    void verify_persisted(const std::filesystem::path& path) const;
};

HistoricalReference reference_for_snapshot(const SnapshotReference& reference);

class HistoryPayloadStore {
public:
    explicit HistoryPayloadStore(std::filesystem::path root);
    HistoricalReference put(RecordKind kind,
                            const std::string& record_id,
                            const std::string& stream_id,
                            const std::string& experience_id,
                            std::uint64_t encounter_sequence,
                            std::uint64_t item_sequence,
                            const std::string& cycle_id,
                            const std::string& access_policy_id,
                            const std::string& exact_payload,
                            HistoryOperationMetrics* metrics=nullptr);
    std::string read(const HistoricalReference& reference,
                     HistoryOperationMetrics* metrics=nullptr) const;
    HistoricalReference put_experience_event(const experience::LifecycleEvent& event,
                                               const std::string& access_policy_id,
                                               HistoryOperationMetrics* metrics=nullptr);
    HistoricalReference put_cycle_trace(const std::string& record_id,
                                         const std::string& stream_id,
                                         const std::string& experience_id,
                                         std::uint64_t encounter_sequence,
                                         std::uint64_t item_sequence,
                                         const runtime::CycleTrace& trace,
                                         HistoryOperationMetrics* metrics=nullptr);
    void verify(const HistoricalReference& reference) const;
    std::uint64_t stored_payload_bytes() const;
    std::uint64_t collect_garbage(const HistoryIndex& index,
                                  HistoryOperationMetrics* metrics=nullptr);
private:
    std::filesystem::path object_path(const std::string& digest) const;
    std::filesystem::path identity_path(const std::string& stream_id,
                                        const std::string& record_id) const;
    std::filesystem::path root_;
};

struct HistoryOrderKey {
    std::uint64_t encounter_sequence=0;
    std::uint64_t item_sequence=0;
    std::uint8_t record_kind=0;
    std::string record_id;
    bool operator<(const HistoryOrderKey& other) const {
        return std::tie(encounter_sequence,item_sequence,record_kind,record_id) <
               std::tie(other.encounter_sequence,other.item_sequence,other.record_kind,other.record_id);
    }
    bool operator==(const HistoryOrderKey& other) const {
        return std::tie(encounter_sequence,item_sequence,record_kind,record_id) ==
               std::tie(other.encounter_sequence,other.item_sequence,other.record_kind,other.record_id);
    }
};

class HistoryIndex {
public:
    HistoryIndex() = default;
    explicit HistoryIndex(std::filesystem::path journal_path);
    void add(const HistoricalReference& reference);
    void tombstone(const std::string& record_id, const std::string& reason,
                   const std::string& retention_policy_id, std::uint32_t retention_policy_version);
    // A committed checkpoint pins exact WP-16 records until an explicit, audited release.
    void pin_checkpoint(const std::string& checkpoint_id,
                        const std::vector<std::string>& record_ids);
    void release_checkpoint(const std::string& checkpoint_id, const std::string& decision_record_id,
                            const std::string& retention_policy_id, std::uint32_t retention_policy_version);
    bool is_checkpoint_pinned(const std::string& checkpoint_id, const std::string& record_id) const;
    std::map<std::string,std::vector<std::string>> checkpoint_pins() const;
    RetrievalReceipt retrieve(const RetrievalRequest& request,
                              HistoryOperationMetrics* metrics=nullptr) const;
    RetrievalReceipt retrieve(const RetrievalRequest& request,
                              const HistoryAccessPolicyRegistry& policies,
                              HistoryOperationMetrics* metrics=nullptr) const;
    ExactTailManifest make_tail_manifest(const std::string& tail_id,
                                         const RetrievalRequest& request,
                                         const RetrievalReceipt& receipt) const;
    void require_available(const HistoricalReference& reference) const;
    std::string read_payload(const HistoricalReference& reference,
                             const HistoryPayloadStore& store,
                             const std::string& access_policy_id) const;
    std::string read_payload(const HistoricalReference& reference,
                             const HistoryPayloadStore& store,
                             const std::string& access_policy_id,
                             const HistoryAccessPolicyRegistry& policies) const;
    temporal::Snapshot read_snapshot(const SnapshotReference& reference,
                                     const SnapshotStore& store,
                                     const std::string& access_policy_id) const;
    temporal::Snapshot read_snapshot(const SnapshotReference& reference,
                                     const SnapshotStore& store,
                                     const std::string& access_policy_id,
                                     const HistoryAccessPolicyRegistry& policies) const;
    bool is_payload_live(const std::string& digest_sha256) const;
    HistoryIndexResourceStats resource_stats() const;
    void verify_journal() const;
    static void verify_journal_file(const std::filesystem::path& journal_path);
    std::size_t size() const noexcept { return records_.size(); }
private:
    void load_journal();
    RetrievalReceipt retrieve_impl(const RetrievalRequest& request,
                                   const HistoryAccessPolicyRegistry* policies,
                                   HistoryOperationMetrics* metrics) const;
    void append_journal_event(std::uint8_t operation,
                              const HistoricalReference* reference,
                              const std::string& record_id,
                              const std::string& reason,
                              const std::string& policy_id,
                              std::uint32_t policy_version,
                              const std::vector<std::string>& checkpoint_record_ids = {});
    bool record_is_checkpoint_pinned(const std::string& record_id) const;
    std::filesystem::path journal_path_;
    std::uint64_t next_journal_sequence_=1;
    std::uint64_t journal_size_bytes_=0;
    std::string previous_journal_digest_;
    bool poisoned_=false;
    std::map<std::string,HistoricalReference> records_;
    std::map<std::string,std::uint64_t> live_digest_counts_;
    std::map<std::string,std::vector<std::pair<HistoryOrderKey,std::string>>> stream_order_;
    struct TombstoneRecord { std::string reason; std::string policy_id; std::uint32_t policy_version=1; };
    std::map<std::string,TombstoneRecord> tombstones_;
    std::map<std::string,std::vector<std::string>> checkpoint_pins_;
    std::map<std::string,std::uint64_t> checkpoint_pinned_digest_counts_;
};

class HistoryCycleCaptureHook final : public runtime::CycleCaptureHook {
public:
    HistoryCycleCaptureHook(SnapshotStore& snapshots,HistoryPayloadStore& payloads,HistoryIndex& index);
    void before_cycle(const runtime::CycleCaptureIdentity& identity,
                      const temporal::Snapshot& snapshot) override;
    void after_cycle(const runtime::CycleCaptureIdentity& identity,
                     const temporal::Snapshot& snapshot,
                     const runtime::CycleTrace& trace) override;
    void failed_cycle(const runtime::CycleCaptureIdentity& identity,
                      const runtime::CycleTrace& trace) override;
private:
    SnapshotStore& snapshots_;
    HistoryPayloadStore& payloads_;
    HistoryIndex& index_;
};

} // namespace ana::history
