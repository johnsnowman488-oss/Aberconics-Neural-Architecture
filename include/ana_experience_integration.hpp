#pragma once

#include "ana_experience.hpp"
#include "ana_history.hpp"
#include "ana_hlg_context.hpp"
#include "ana_hlg_derivation.hpp"

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace ana::experience {


struct EncounterSequenceMapping {
    std::string mapping_id;
    std::uint32_t version = 1;
    std::string experience_stream_id;
    std::uint64_t experience_sequence = 0;
    std::string hlg_stream_id;
    std::uint64_t hlg_as_of_sequence = 0;
    void validate() const;
    std::string canonical_json() const;
};

struct HlgContextReference {
    std::string context_id;
    std::string hlg_stream_id;
    std::string world_id;
    std::uint32_t world_schema_version = 0;
    std::string world_fingerprint;
    std::uint64_t as_of_sequence = 0;
    std::string content_digest;
    std::string decision;
    std::string policy_id;
    std::string policy_version;
    std::string source_revision;
    std::string hlg_source_pin;
    std::string sequence_mapping_id;
    std::vector<std::string> assertion_lineage_ids;
    std::vector<std::string> revision_lineage_ids;
    std::vector<std::string> evidence_ids;
    void validate() const;
    std::string canonical_json() const;
};

struct HlgTrajectoryReference {
    std::string trajectory_id;
    std::string hlg_stream_id;
    std::string world_id;
    std::uint32_t world_schema_version = 0;
    std::string world_fingerprint;
    std::uint64_t as_of_sequence = 0;
    std::string content_digest;
    std::string decision;
    std::string policy_id;
    std::string policy_version;
    std::string source_revision;
    std::string hlg_source_pin;
    std::string sequence_mapping_id;
    std::vector<std::string> assertion_lineage_ids;
    std::vector<std::string> revision_lineage_ids;
    std::vector<std::string> evidence_ids;
    void validate() const;
    std::string canonical_json() const;
};

struct ExperienceReferenceBundle {
    std::uint32_t schema_version = 1;
    std::string bundle_id;
    std::string experience_id;
    std::string stream_id;
    std::uint64_t encounter_sequence = 0;
    std::string experience_commit_event_id;
    std::string experience_commit_digest_sha256;
    std::string producer_id;
    std::string source_revision;
    std::string bundle_policy_id;
    std::uint32_t bundle_policy_version = 1;
    std::string absence_reason;
    std::vector<ana::history::HistoricalReference> soe_references;
    std::vector<EncounterSequenceMapping> sequence_mappings;
    std::vector<HlgContextReference> hlg_contexts;
    std::vector<HlgTrajectoryReference> hlg_trajectories;

    void validate(const LifecycleEvent& committed_event) const;
    std::string canonical_json() const;
};

HlgContextReference make_hlg_context_reference(
    const ana::hlg::ContextRecord& context,
    const EncounterSequenceMapping& mapping);
HlgTrajectoryReference make_hlg_trajectory_reference(
    const ana::hlg::TrajectoryRecord& trajectory,
    const EncounterSequenceMapping& mapping);

enum class ReferenceIntegrity { Valid, Incomplete };
const char* reference_integrity_name(ReferenceIntegrity value) noexcept;

struct ReferenceEligibilityReview {
    std::string review_id;
    std::string bundle_id;
    ReferenceIntegrity integrity = ReferenceIntegrity::Incomplete;
    AccessEligibility retrieval = AccessEligibility::Deferred;
    AccessEligibility learning = AccessEligibility::Deferred;
    std::string reason;
    std::string policy_id;
    std::uint32_t policy_version = 1;
    void validate(const ExperienceReferenceBundle& bundle) const;
    std::string canonical_json() const;
};

struct IntegrationEvent {
    std::string event_id;
    std::string event_type;
    std::uint64_t event_sequence = 0;
    std::string bundle_id;
    std::string experience_id;
    std::string stream_id;
    std::uint64_t encounter_sequence = 0;
    std::string experience_commit_event_id;
    std::string experience_commit_digest_sha256;
    std::string policy_id;
    std::string payload_json;
    std::string actor_id;
    std::string previous_event_id;
    std::string digest_sha256;
    std::string canonical_json(bool include_digest = true) const;
    void seal();
    void verify() const;
};

class ExperienceIntegrationLedger {
public:
    ExperienceIntegrationLedger(std::filesystem::path journal_path,
                                const ExperienceLedger& experience,
                                const ana::history::HistoryIndex& history_index,
                                const std::vector<ana::hlg::ContextRecord>& hlg_contexts,
                                const std::vector<ana::hlg::TrajectoryRecord>& hlg_trajectories,
                                JournalOpenMode mode = JournalOpenMode::CreateNew);
    ~ExperienceIntegrationLedger();
    ExperienceIntegrationLedger(const ExperienceIntegrationLedger&) = delete;
    ExperienceIntegrationLedger& operator=(const ExperienceIntegrationLedger&) = delete;
    IntegrationEvent commit_references(const ExperienceReferenceBundle& bundle,
                                       const std::string& event_id,
                                       const std::string& actor_id);
    IntegrationEvent review_references(const ReferenceEligibilityReview& review,
                                       const std::string& event_id,
                                       const std::string& actor_id);
    void verify_journal() const;
    static void verify_journal_file(const std::filesystem::path& journal_path);
    static std::vector<IntegrationEvent> read_verified_journal(const std::filesystem::path& journal_path);
    const std::vector<IntegrationEvent>& events() const noexcept { return events_; }
    std::optional<ExperienceReferenceBundle> bundle_for_experience(const std::string& experience_id) const;
    std::optional<ReferenceEligibilityReview> review_for_bundle(const std::string& bundle_id) const;
private:
    IntegrationEvent append(const std::string& event_id,
                            const std::string& event_type,
                            const ExperienceReferenceBundle& bundle,
                            const std::string& policy_id,
                            const std::string& payload_json,
                            const std::string& actor_id);
    const LifecycleEvent& find_experience_commit(const ExperienceReferenceBundle& bundle) const;
    void validate_source_references(const ExperienceReferenceBundle& bundle) const;
    void restore_from_events(const std::vector<IntegrationEvent>& events);
    std::filesystem::path path_;
    std::filesystem::path writer_lock_path_;
    const ExperienceLedger& experience_;
    const ana::history::HistoryIndex& history_index_;
    const std::vector<ana::hlg::ContextRecord>& hlg_contexts_;
    const std::vector<ana::hlg::TrajectoryRecord>& hlg_trajectories_;
    std::vector<IntegrationEvent> events_;
    std::map<std::string, ExperienceReferenceBundle> bundles_;
    std::map<std::string, ReferenceEligibilityReview> reviews_;
    std::map<std::string, std::string> event_ids_;
};

} // namespace ana::experience
