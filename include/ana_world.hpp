#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

namespace ana::world {

using LogicalTime = std::int64_t;

struct EntityReference {
    std::string entity_id;
};

struct TypedLiteral {
    std::string datatype;
    std::string lexical_value;
};

using ObjectValue = std::variant<EntityReference, TypedLiteral>;

struct ValidityInterval {
    LogicalTime valid_from = 0;
    std::optional<LogicalTime> valid_until;

    bool contains(LogicalTime time) const noexcept;
};

struct EntityRecord {
    std::string id;
    std::string type;
    std::optional<std::string> display_label;
};

struct EvidenceRecord {
    std::string id;
    std::string source_id;
    std::string provenance;
    std::string observed_content;
    std::string availability_policy_id;
};

struct FactRecord {
    std::string id;
    std::string subject_id;
    std::string predicate;
    ObjectValue object;
    std::string evidence_id;
    LogicalTime event_time = 0;
    LogicalTime observed_time = 0;
    std::optional<ValidityInterval> validity;
    std::optional<std::string> supersedes;
};

struct EventAttribute {
    std::string name;
    ObjectValue value;
};

struct EventRecord {
    std::string id;
    std::string event_type;
    std::vector<EventAttribute> attributes;
    LogicalTime event_time = 0;
    LogicalTime observed_time = 0;
    std::string evidence_id;
    std::optional<std::string> supersedes;
};

enum class RevisionTargetKind { Fact, Event };
enum class RevisionOperation { Replace, Correct, Retract, Reinstate };

struct RevisionRecord {
    std::string id;
    RevisionTargetKind target_kind = RevisionTargetKind::Fact;
    std::string target_id;
    RevisionOperation operation = RevisionOperation::Correct;
    LogicalTime observed_time = 0;
    LogicalTime effective_time = 0;
    std::string evidence_id;
    std::optional<std::string> replacement_id;
};

const char* revision_target_name(RevisionTargetKind kind) noexcept;
const char* revision_operation_name(RevisionOperation operation) noexcept;

class SyntheticWorld {
public:
    static constexpr std::uint32_t SchemaVersion = 1;

    SyntheticWorld(std::string world_id,
                   std::uint64_t root_seed,
                   std::string generator_version,
                   std::uint32_t schema_version = SchemaVersion);

    void add_entity(const EntityRecord& entity);
    void add_evidence(const EvidenceRecord& evidence);
    void add_fact(const FactRecord& fact);
    void add_event(const EventRecord& event);
    void add_revision(const RevisionRecord& revision);

    const std::string& id() const noexcept { return world_id_; }
    std::uint64_t root_seed() const noexcept { return root_seed_; }
    const std::string& generator_version() const noexcept { return generator_version_; }
    std::uint32_t schema_version() const noexcept { return schema_version_; }

    const std::vector<EntityRecord>& entities() const noexcept { return entities_; }
    const std::vector<EvidenceRecord>& evidence() const noexcept { return evidence_; }
    const std::vector<FactRecord>& facts() const noexcept { return facts_; }
    const std::vector<EventRecord>& events() const noexcept { return events_; }
    const std::vector<RevisionRecord>& revisions() const noexcept { return revisions_; }

    void validate() const;
    std::string fingerprint() const;

private:
    void require_new_id(const std::string& id) const;
    void validate_object(const ObjectValue& object) const;
    const FactRecord& require_fact(const std::string& id) const;
    const EventRecord& require_event(const std::string& id) const;
    const EvidenceRecord& require_evidence(const std::string& id) const;

    std::string world_id_;
    std::uint64_t root_seed_;
    std::string generator_version_;
    std::uint32_t schema_version_;
    std::vector<EntityRecord> entities_;
    std::vector<EvidenceRecord> evidence_;
    std::vector<FactRecord> facts_;
    std::vector<EventRecord> events_;
    std::vector<RevisionRecord> revisions_;
    std::unordered_set<std::string> all_ids_;
    std::unordered_map<std::string, std::size_t> entity_index_;
    std::unordered_map<std::string, std::size_t> evidence_index_;
    std::unordered_map<std::string, std::size_t> fact_index_;
    std::unordered_map<std::string, std::size_t> event_index_;
};

} // namespace ana::world
