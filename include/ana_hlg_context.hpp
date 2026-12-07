#pragma once

#include "ana_world.hpp"

#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace ana::hlg {

enum class AssertionKind { Fact, Event };

struct WorldIdentity {
    std::string world_id;
    std::uint32_t schema_version = 0;
    std::string fingerprint;
};

struct SourceEvidenceRef {
    WorldIdentity world;
    std::string evidence_id;
    std::string content_digest;
    std::string availability_policy_id;
    std::string access_class;
};

struct AssertionRef {
    WorldIdentity world;
    AssertionKind kind = AssertionKind::Fact;
    std::string record_id;
    std::string subject_id;
    std::string semantic_key;
    std::string value_fingerprint;
    SourceEvidenceRef evidence;
    std::string content_digest;
    ana::world::LogicalTime event_time = 0;
    ana::world::LogicalTime observed_time = 0;
    std::uint64_t observation_sequence = 0;
};

struct RevisionRef {
    WorldIdentity world;
    std::string revision_id;
    AssertionKind target_kind = AssertionKind::Fact;
    std::string target_id;
    ana::world::RevisionOperation operation = ana::world::RevisionOperation::Correct;
    SourceEvidenceRef evidence;
    ana::world::LogicalTime observed_time = 0;
    ana::world::LogicalTime effective_time = 0;
    std::string replacement_id;
    std::string content_digest;
    std::uint64_t observation_sequence = 0;
};

struct LineageNode {
    std::string id;
    bool revision = false;
    bool operator==(const LineageNode& other) const noexcept {
        return id == other.id && revision == other.revision;
    }
    bool operator<(const LineageNode& other) const noexcept {
        return revision == other.revision ? id < other.id : revision < other.revision;
    }
};

struct TemporalSelection {
    std::uint64_t as_of_sequence = 0;
    ana::world::LogicalTime world_time = 0;
};

class EvidenceGraph {
public:
    // observation_sequences is supplied by the trusted host; this adapter never
    // infers encounter order from event/observation timestamps or record IDs.
    EvidenceGraph(const ana::world::SyntheticWorld& world,
                  std::unordered_map<std::string, std::string> trusted_evidence_access_classes,
                  std::unordered_map<std::string, std::uint64_t> observation_sequences);

    const WorldIdentity& identity() const noexcept { return identity_; }
    const std::vector<SourceEvidenceRef>& evidence_refs() const noexcept { return evidence_refs_; }
    const std::vector<AssertionRef>& assertion_refs() const noexcept { return assertion_refs_; }
    const std::vector<RevisionRef>& revision_refs() const noexcept { return revision_refs_; }

    std::vector<AssertionRef> select(const TemporalSelection& request) const;
    std::vector<RevisionRef> revisions_as_of(std::uint64_t as_of_sequence) const;
    std::vector<LineageNode> forward_lineage(const std::string& assertion_or_revision_id) const;
    std::vector<LineageNode> reverse_lineage(const std::string& assertion_or_revision_id) const;

    // Checks that the deterministic forward and reverse indexes remain symmetric.
    bool verify_lineage_index() const;

private:
    static std::string digest_text(const std::string& value);
    void add_edge(const LineageNode& from, const LineageNode& to);

    WorldIdentity identity_;
    std::map<std::string, std::optional<ana::world::ValidityInterval>> fact_validity_;
    std::vector<SourceEvidenceRef> evidence_refs_;
    std::vector<AssertionRef> assertion_refs_;
    std::vector<RevisionRef> revision_refs_;
    std::map<std::string, SourceEvidenceRef> evidence_by_id_;
    std::map<std::string, AssertionRef> assertions_by_id_;
    std::map<std::string, RevisionRef> revisions_by_id_;
    std::map<LineageNode, std::vector<LineageNode>> forward_;
    std::map<LineageNode, std::vector<LineageNode>> reverse_;
};

} // namespace ana::hlg
