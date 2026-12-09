#pragma once

#include "ana_hlg_context.hpp"

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <string>
#include <vector>

namespace ana::hlg {

enum class ContextDecisionKind {
    Accept, Abstain, Novel, Ambiguous, Conflict, CapacityExceeded
};

const char* context_decision_name(ContextDecisionKind decision) noexcept;

struct ResourceLimits {
    std::uint64_t candidate_limit = 0;
    std::uint64_t byte_limit = 0;
    std::uint64_t work_limit = 0;
};

struct ContextDecision {
    ContextDecisionKind kind = ContextDecisionKind::Abstain;
    std::string reason;
    std::string policy_id;
    std::string policy_version;
    std::vector<std::string> candidate_refs;
    std::vector<std::string> diagnostics;
};

struct ExcludedContextMember {
    std::string record_id;
    std::string reason;
};

struct ContextRequest {
    std::string request_id;
    std::string query_id;
    std::string stream_id;
    std::string schema_id;
    std::string derivation_policy_id;
    std::string policy_version;
    std::string producer_id;
    std::string source_revision;
    std::string hlg_source_pin;
    std::uint64_t as_of_sequence = 0;
    ana::world::LogicalTime world_time = 0;
    std::vector<std::string> candidate_assertion_ids;
    std::vector<std::string> candidate_revision_ids;
    std::vector<std::string> allowed_access_classes;
    std::vector<AssertionKind> allowed_kinds;
    std::vector<std::string> required_predicates;
    std::vector<std::string> functional_predicates;
    std::vector<std::string> singular_predicates;
    std::string novelty_policy_id;
    ResourceLimits limits;
};

struct ContextRecord {
    std::uint32_t schema_version = 1;
    std::string id;
    WorldIdentity world;
    std::string request_id;
    std::string query_id;
    std::string stream_id;
    std::string schema_id;
    std::string derivation_policy_id;
    std::string policy_version;
    std::string producer_id;
    std::string source_revision;
    std::string hlg_source_pin;
    std::uint64_t as_of_sequence = 0;
    ana::world::LogicalTime world_time = 0;
    std::string candidate_set_digest;
    std::vector<AssertionRef> assertions;
    std::vector<AssertionRef> lineage_assertions;
    std::vector<RevisionRef> revisions;
    std::vector<SourceEvidenceRef> source_evidence;
    std::vector<std::string> lineage_assertion_ids;
    std::vector<std::string> lineage_revision_ids;
    std::vector<ExcludedContextMember> excluded;
    ContextDecision decision;
    std::uint64_t candidates_examined = 0;
    std::uint64_t bytes_accounted = 0;
    std::uint64_t work_units = 0;
    std::string content_digest;
};

struct TrajectoryPathInput {
    std::string path_id;
    std::vector<std::string> assertion_ids;
    std::vector<std::string> edge_labels;
};

struct TrajectoryPath {
    std::string path_id;
    std::vector<AssertionRef> assertions;
    std::vector<std::string> edge_labels;
    std::vector<SourceEvidenceRef> source_evidence;
};

struct TrajectoryRequest {
    std::string request_id;
    std::string context_id;
    std::string derivation_policy_id;
    std::string policy_version;
    std::string producer_id;
    std::string source_revision;
    std::string hlg_source_pin;
    std::vector<TrajectoryPathInput> paths;
    ResourceLimits limits;
};

struct TrajectoryRecord {
    std::uint32_t schema_version = 1;
    std::string id;
    WorldIdentity world;
    std::string request_id;
    std::string context_id;
    std::string stream_id;
    std::string schema_id;
    std::string derivation_policy_id;
    std::string policy_version;
    std::string producer_id;
    std::string source_revision;
    std::string hlg_source_pin;
    std::uint64_t as_of_sequence = 0;
    ana::world::LogicalTime world_time = 0;
    std::vector<TrajectoryPath> paths;
    std::vector<ExcludedContextMember> excluded;
    std::vector<SourceEvidenceRef> source_evidence;
    std::vector<AssertionRef> lineage_assertions;
    std::vector<RevisionRef> lineage_revisions;
    std::vector<std::string> lineage_assertion_ids;
    std::vector<std::string> lineage_revision_ids;
    ContextDecision decision;
    std::uint64_t candidates_examined = 0;
    std::uint64_t bytes_accounted = 0;
    std::uint64_t work_units = 0;
    std::string content_digest;
};

enum class DerivedRecordKind { Context, Trajectory };

struct DerivedInvalidation {
    std::string id;
    DerivedRecordKind target_kind = DerivedRecordKind::Context;
    std::string derived_record_id;
    std::string affected_assertion_id;
    std::string revision_id;
    std::uint64_t observation_sequence = 0;
    std::string reason;
    std::string content_digest;
};

class ContextLedger {
public:
    explicit ContextLedger(const EvidenceGraph& graph) : graph_(graph) {}

    ContextRecord assemble(const ContextRequest& request);
    TrajectoryRecord derive_trajectory(const TrajectoryRequest& request);
    std::vector<DerivedInvalidation> invalidate_dependents(
        const std::string& affected_assertion_id,
        const std::string& revision_id,
        std::uint64_t observation_sequence,
        const std::string& reason);

    bool is_invalidated(const std::string& derived_record_id,
                        std::uint64_t as_of_sequence) const;

    const std::vector<ContextRecord>& contexts() const noexcept { return contexts_; }
    const std::vector<TrajectoryRecord>& trajectories() const noexcept { return trajectories_; }
    const std::vector<DerivedInvalidation>& invalidations() const noexcept { return invalidations_; }
    // Rehydrate immutable derived records into a fresh ledger bound to the same verified world graph.
    void restore_checkpoint(std::vector<ContextRecord> contexts,
                            std::vector<TrajectoryRecord> trajectories,
                            std::vector<DerivedInvalidation> invalidations);

private:
    static std::string digest_text(const std::string& value);
    const AssertionRef* find_assertion(const std::string& id) const;
    const RevisionRef* find_revision(const std::string& id) const;

    const EvidenceGraph& graph_;
    std::vector<ContextRecord> contexts_;
    std::vector<TrajectoryRecord> trajectories_;
    std::vector<DerivedInvalidation> invalidations_;
};

std::string serialize_context_checkpoint(const std::vector<ContextRecord>& contexts,
                                         const std::vector<DerivedInvalidation>& invalidations);
std::pair<std::vector<ContextRecord>, std::vector<DerivedInvalidation>> parse_context_checkpoint(
    const std::string& payload);
std::string serialize_trajectory_checkpoint(const std::vector<TrajectoryRecord>& trajectories);
std::vector<TrajectoryRecord> parse_trajectory_checkpoint(const std::string& payload);
struct RestoredEvidenceGraphCheckpoint {
    std::unique_ptr<ana::world::SyntheticWorld> world;
    std::unique_ptr<EvidenceGraph> graph;
};
std::string serialize_evidence_graph_checkpoint(
    const ana::world::SyntheticWorld& world,
    const std::unordered_map<std::string, std::string>& trusted_evidence_access_classes,
    const std::unordered_map<std::string, std::uint64_t>& observation_sequences);
RestoredEvidenceGraphCheckpoint parse_evidence_graph_checkpoint(const std::string& payload);
struct RestoredHlgContextCheckpoint {
    RestoredEvidenceGraphCheckpoint evidence_graph;
    std::vector<ContextRecord> contexts;
    std::vector<TrajectoryRecord> trajectories;
    std::vector<DerivedInvalidation> invalidations;
};
std::string serialize_hlg_context_checkpoint(
    const ana::world::SyntheticWorld& world,
    const std::unordered_map<std::string, std::string>& trusted_evidence_access_classes,
    const std::unordered_map<std::string, std::uint64_t>& observation_sequences,
    const std::vector<ContextRecord>& contexts,
    const std::vector<TrajectoryRecord>& trajectories,
    const std::vector<DerivedInvalidation>& invalidations);
RestoredHlgContextCheckpoint parse_hlg_context_checkpoint(const std::string& payload);

} // namespace ana::hlg
