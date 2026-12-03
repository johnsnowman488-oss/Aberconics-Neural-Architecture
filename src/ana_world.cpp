#include "ana_world.hpp"

#include <algorithm>
#include <iomanip>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace ana::world {
namespace {

void require_text(const std::string& value, const char* field) {
    if (value.empty()) throw std::invalid_argument(std::string(field) + " must not be empty");
}

class Fingerprinter {
public:
    void add_byte(std::uint8_t value) {
        hash_ ^= value;
        hash_ *= 1099511628211ull;
    }

    void add_u64(std::uint64_t value) {
        for (unsigned i = 0; i < 8; ++i) {
            add_byte(static_cast<std::uint8_t>(value & 0xffu));
            value >>= 8u;
        }
    }

    void add_i64(std::int64_t value) {
        add_u64(static_cast<std::uint64_t>(value));
    }

    void add_bool(bool value) { add_byte(value ? 1u : 0u); }

    void add_string(const std::string& value) {
        add_u64(static_cast<std::uint64_t>(value.size()));
        for (const unsigned char ch : value) add_byte(ch);
    }

    void add_optional_string(const std::optional<std::string>& value) {
        add_bool(value.has_value());
        if (value) add_string(*value);
    }

    void add_object(const ObjectValue& value) {
        if (const auto* entity = std::get_if<EntityReference>(&value)) {
            add_byte(0u);
            add_string(entity->entity_id);
        } else {
            const auto& literal = std::get<TypedLiteral>(value);
            add_byte(1u);
            add_string(literal.datatype);
            add_string(literal.lexical_value);
        }
    }

    std::string finish() const {
        static const char digits[] = "0123456789abcdef";
        std::string output(16, '0');
        std::uint64_t value = hash_;
        for (std::size_t i = 0; i < output.size(); ++i) {
            output[output.size() - 1 - i] = digits[value & 0x0fu];
            value >>= 4u;
        }
        return output;
    }

private:
    std::uint64_t hash_ = 14695981039346656037ull;
};

template <typename Record>
std::vector<const Record*> sorted_records(const std::vector<Record>& records) {
    std::vector<const Record*> result;
    result.reserve(records.size());
    for (const auto& record : records) result.push_back(&record);
    std::sort(result.begin(), result.end(), [](const Record* left, const Record* right) {
        return left->id < right->id;
    });
    return result;
}

bool valid_revision_operation(RevisionOperation operation) {
    switch (operation) {
    case RevisionOperation::Replace:
    case RevisionOperation::Correct:
    case RevisionOperation::Retract:
    case RevisionOperation::Reinstate:
        return true;
    }
    return false;
}

bool valid_target_kind(RevisionTargetKind kind) {
    return kind == RevisionTargetKind::Fact || kind == RevisionTargetKind::Event;
}

} // namespace

bool ValidityInterval::contains(LogicalTime time) const noexcept {
    return time >= valid_from && (!valid_until || time < *valid_until);
}

const char* revision_target_name(RevisionTargetKind kind) noexcept {
    switch (kind) {
    case RevisionTargetKind::Fact: return "fact";
    case RevisionTargetKind::Event: return "event";
    }
    return "unknown";
}

const char* revision_operation_name(RevisionOperation operation) noexcept {
    switch (operation) {
    case RevisionOperation::Replace: return "replace";
    case RevisionOperation::Correct: return "correct";
    case RevisionOperation::Retract: return "retract";
    case RevisionOperation::Reinstate: return "reinstate";
    }
    return "unknown";
}

SyntheticWorld::SyntheticWorld(std::string world_id,
                               std::uint64_t root_seed,
                               std::string generator_version,
                               std::uint32_t schema_version)
    : world_id_(std::move(world_id)),
      root_seed_(root_seed),
      generator_version_(std::move(generator_version)),
      schema_version_(schema_version) {
    require_text(world_id_, "world id");
    require_text(generator_version_, "generator version");
    if (schema_version_ != SchemaVersion)
        throw std::invalid_argument("unsupported synthetic world schema version");
}

void SyntheticWorld::require_new_id(const std::string& id) const {
    require_text(id, "record id");
    if (all_ids_.count(id) != 0) throw std::invalid_argument("duplicate world record id: " + id);
}

void SyntheticWorld::validate_object(const ObjectValue& object) const {
    if (const auto* entity = std::get_if<EntityReference>(&object)) {
        require_text(entity->entity_id, "object entity id");
        if (entity_index_.count(entity->entity_id) == 0)
            throw std::invalid_argument("fact object references an unknown entity: " + entity->entity_id);
    } else {
        const auto& literal = std::get<TypedLiteral>(object);
        require_text(literal.datatype, "literal datatype");
        require_text(literal.lexical_value, "literal lexical value");
    }
}

const FactRecord& SyntheticWorld::require_fact(const std::string& id) const {
    const auto it = fact_index_.find(id);
    if (it == fact_index_.end()) throw std::invalid_argument("unknown fact id: " + id);
    return facts_[it->second];
}

const EventRecord& SyntheticWorld::require_event(const std::string& id) const {
    const auto it = event_index_.find(id);
    if (it == event_index_.end()) throw std::invalid_argument("unknown event id: " + id);
    return events_[it->second];
}

const EvidenceRecord& SyntheticWorld::require_evidence(const std::string& id) const {
    const auto it = evidence_index_.find(id);
    if (it == evidence_index_.end()) throw std::invalid_argument("unknown evidence id: " + id);
    return evidence_[it->second];
}

void SyntheticWorld::add_entity(const EntityRecord& entity) {
    require_new_id(entity.id);
    require_text(entity.type, "entity type");
    if (entity.display_label) require_text(*entity.display_label, "entity display label");
    entity_index_.emplace(entity.id, entities_.size());
    all_ids_.insert(entity.id);
    entities_.push_back(entity);
}

void SyntheticWorld::add_evidence(const EvidenceRecord& evidence) {
    require_new_id(evidence.id);
    require_text(evidence.source_id, "evidence source id");
    require_text(evidence.provenance, "evidence provenance");
    require_text(evidence.observed_content, "evidence observed content");
    require_text(evidence.availability_policy_id, "evidence availability policy id");
    evidence_index_.emplace(evidence.id, evidence_.size());
    all_ids_.insert(evidence.id);
    evidence_.push_back(evidence);
}

void SyntheticWorld::add_fact(const FactRecord& fact) {
    require_new_id(fact.id);
    require_text(fact.subject_id, "fact subject id");
    require_text(fact.predicate, "fact predicate");
    if (entity_index_.count(fact.subject_id) == 0)
        throw std::invalid_argument("fact subject references an unknown entity: " + fact.subject_id);
    validate_object(fact.object);
    (void)require_evidence(fact.evidence_id);
    if (fact.validity && fact.validity->valid_until &&
        *fact.validity->valid_until <= fact.validity->valid_from)
        throw std::invalid_argument("fact validity end must be greater than validity start");
    if (fact.supersedes) {
        const auto& parent = require_fact(*fact.supersedes);
        if (parent.subject_id != fact.subject_id || parent.predicate != fact.predicate)
            throw std::invalid_argument("superseding fact must preserve subject and predicate");
    }
    fact_index_.emplace(fact.id, facts_.size());
    all_ids_.insert(fact.id);
    facts_.push_back(fact);
}

void SyntheticWorld::add_event(const EventRecord& event) {
    require_new_id(event.id);
    require_text(event.event_type, "event type");
    (void)require_evidence(event.evidence_id);
    std::set<std::string> attribute_names;
    for (const auto& attribute : event.attributes) {
        require_text(attribute.name, "event attribute name");
        if (!attribute_names.insert(attribute.name).second)
            throw std::invalid_argument("duplicate event attribute name: " + attribute.name);
        if (const auto* entity = std::get_if<EntityReference>(&attribute.value)) {
            require_text(entity->entity_id, "event attribute entity id");
            if (entity_index_.count(entity->entity_id) == 0)
                throw std::invalid_argument("event attribute references an unknown entity: " + entity->entity_id);
        } else {
            const auto& literal = std::get<TypedLiteral>(attribute.value);
            require_text(literal.datatype, "event attribute literal datatype");
            require_text(literal.lexical_value, "event attribute literal value");
        }
    }
    if (event.supersedes) {
        const auto& parent = require_event(*event.supersedes);
        if (parent.event_type != event.event_type)
            throw std::invalid_argument("superseding event must preserve event type");
    }
    event_index_.emplace(event.id, events_.size());
    all_ids_.insert(event.id);
    events_.push_back(event);
}

void SyntheticWorld::add_revision(const RevisionRecord& revision) {
    require_new_id(revision.id);
    require_text(revision.target_id, "revision target id");
    (void)require_evidence(revision.evidence_id);
    if (!valid_target_kind(revision.target_kind))
        throw std::invalid_argument("invalid revision target kind");
    if (!valid_revision_operation(revision.operation))
        throw std::invalid_argument("invalid revision operation");

    if (revision.target_kind == RevisionTargetKind::Fact) (void)require_fact(revision.target_id);
    else (void)require_event(revision.target_id);

    const bool needs_replacement =
        revision.operation == RevisionOperation::Replace ||
        revision.operation == RevisionOperation::Correct;
    if (needs_replacement != revision.replacement_id.has_value())
        throw std::invalid_argument("revision replacement id does not match operation");

    if (revision.replacement_id) {
        if (revision.target_kind == RevisionTargetKind::Fact) {
            const auto& replacement = require_fact(*revision.replacement_id);
            if (!replacement.supersedes || *replacement.supersedes != revision.target_id)
                throw std::invalid_argument("replacement fact must directly supersede revision target");
        } else {
            const auto& replacement = require_event(*revision.replacement_id);
            if (!replacement.supersedes || *replacement.supersedes != revision.target_id)
                throw std::invalid_argument("replacement event must directly supersede revision target");
        }
    }

    if (!revisions_.empty() && revision.observed_time < revisions_.back().observed_time)
        throw std::invalid_argument("revision observation time cannot move backwards in append order");

    all_ids_.insert(revision.id);
    revisions_.push_back(revision);
}

void SyntheticWorld::validate() const {
    require_text(world_id_, "world id");
    require_text(generator_version_, "generator version");
    if (schema_version_ != SchemaVersion)
        throw std::invalid_argument("unsupported synthetic world schema version");

    std::unordered_set<std::string> ids;
    const auto add_id = [&ids](const std::string& id) {
        require_text(id, "record id");
        if (!ids.insert(id).second) throw std::invalid_argument("duplicate world record id: " + id);
    };

    for (const auto& entity : entities_) {
        add_id(entity.id);
        require_text(entity.type, "entity type");
        if (entity.display_label) require_text(*entity.display_label, "entity display label");
    }
    for (const auto& item : evidence_) {
        add_id(item.id);
        require_text(item.source_id, "evidence source id");
        require_text(item.provenance, "evidence provenance");
        require_text(item.observed_content, "evidence observed content");
        require_text(item.availability_policy_id, "evidence availability policy id");
    }
    for (const auto& fact : facts_) {
        add_id(fact.id);
        require_text(fact.subject_id, "fact subject id");
        require_text(fact.predicate, "fact predicate");
        if (entity_index_.count(fact.subject_id) == 0)
            throw std::invalid_argument("fact subject references an unknown entity");
        validate_object(fact.object);
        (void)require_evidence(fact.evidence_id);
        if (fact.validity && fact.validity->valid_until &&
            *fact.validity->valid_until <= fact.validity->valid_from)
            throw std::invalid_argument("fact validity end must be greater than validity start");
        if (fact.supersedes) {
            const auto& parent = require_fact(*fact.supersedes);
            if (parent.subject_id != fact.subject_id || parent.predicate != fact.predicate)
                throw std::invalid_argument("invalid fact supersession lineage");
        }
    }
    for (const auto& event : events_) {
        add_id(event.id);
        require_text(event.event_type, "event type");
        (void)require_evidence(event.evidence_id);
        std::set<std::string> names;
        for (const auto& attribute : event.attributes) {
            require_text(attribute.name, "event attribute name");
            if (!names.insert(attribute.name).second)
                throw std::invalid_argument("duplicate event attribute name");
            if (const auto* entity = std::get_if<EntityReference>(&attribute.value)) {
                if (entity_index_.count(entity->entity_id) == 0)
                    throw std::invalid_argument("event attribute references an unknown entity");
            } else {
                const auto& literal = std::get<TypedLiteral>(attribute.value);
                require_text(literal.datatype, "event attribute literal datatype");
                require_text(literal.lexical_value, "event attribute literal value");
            }
        }
        if (event.supersedes && require_event(*event.supersedes).event_type != event.event_type)
            throw std::invalid_argument("invalid event supersession lineage");
    }
    for (const auto& revision : revisions_) {
        add_id(revision.id);
        require_text(revision.target_id, "revision target id");
        (void)require_evidence(revision.evidence_id);
        if (!valid_target_kind(revision.target_kind) || !valid_revision_operation(revision.operation))
            throw std::invalid_argument("invalid revision kind or operation");
        if (revision.target_kind == RevisionTargetKind::Fact) (void)require_fact(revision.target_id);
        else (void)require_event(revision.target_id);
        const bool needs_replacement =
            revision.operation == RevisionOperation::Replace ||
            revision.operation == RevisionOperation::Correct;
        if (needs_replacement != revision.replacement_id.has_value())
            throw std::invalid_argument("revision replacement id does not match operation");
        if (revision.replacement_id) {
            if (revision.target_kind == RevisionTargetKind::Fact) {
                const auto& replacement = require_fact(*revision.replacement_id);
                if (!replacement.supersedes || *replacement.supersedes != revision.target_id)
                    throw std::invalid_argument("invalid replacement fact lineage");
            } else {
                const auto& replacement = require_event(*revision.replacement_id);
                if (!replacement.supersedes || *replacement.supersedes != revision.target_id)
                    throw std::invalid_argument("invalid replacement event lineage");
            }
        }
    }
    for (std::size_t i = 1; i < revisions_.size(); ++i) {
        if (revisions_[i].observed_time < revisions_[i - 1].observed_time)
            throw std::invalid_argument("revision observation time cannot move backwards in append order");
    }

    const auto validate_fact_chain = [this](const FactRecord& start) {
        std::unordered_set<std::string> visited;
        const FactRecord* cursor = &start;
        while (cursor->supersedes) {
            if (!visited.insert(cursor->id).second)
                throw std::invalid_argument("fact supersession cycle detected");
            cursor = &require_fact(*cursor->supersedes);
        }
        if (!visited.insert(cursor->id).second)
            throw std::invalid_argument("fact supersession cycle detected");
    };
    for (const auto& fact : facts_) validate_fact_chain(fact);

    const auto validate_event_chain = [this](const EventRecord& start) {
        std::unordered_set<std::string> visited;
        const EventRecord* cursor = &start;
        while (cursor->supersedes) {
            if (!visited.insert(cursor->id).second)
                throw std::invalid_argument("event supersession cycle detected");
            cursor = &require_event(*cursor->supersedes);
        }
        if (!visited.insert(cursor->id).second)
            throw std::invalid_argument("event supersession cycle detected");
    };
    for (const auto& event : events_) validate_event_chain(event);
}

std::string SyntheticWorld::fingerprint() const {
    validate();
    Fingerprinter hash;
    hash.add_u64(schema_version_);
    hash.add_string(world_id_);
    hash.add_u64(root_seed_);
    hash.add_string(generator_version_);

    const auto ordered_entities = sorted_records(entities_);
    hash.add_u64(ordered_entities.size());
    for (const auto* entity : ordered_entities) {
        hash.add_string(entity->id);
        hash.add_string(entity->type);
        hash.add_optional_string(entity->display_label);
    }

    const auto ordered_evidence = sorted_records(evidence_);
    hash.add_u64(ordered_evidence.size());
    for (const auto* item : ordered_evidence) {
        hash.add_string(item->id);
        hash.add_string(item->source_id);
        hash.add_string(item->provenance);
        hash.add_string(item->observed_content);
        hash.add_string(item->availability_policy_id);
    }

    const auto ordered_facts = sorted_records(facts_);
    hash.add_u64(ordered_facts.size());
    for (const auto* fact : ordered_facts) {
        hash.add_string(fact->id);
        hash.add_string(fact->subject_id);
        hash.add_string(fact->predicate);
        hash.add_object(fact->object);
        hash.add_string(fact->evidence_id);
        hash.add_i64(fact->event_time);
        hash.add_i64(fact->observed_time);
        hash.add_bool(fact->validity.has_value());
        if (fact->validity) {
            hash.add_i64(fact->validity->valid_from);
            hash.add_bool(fact->validity->valid_until.has_value());
            if (fact->validity->valid_until) hash.add_i64(*fact->validity->valid_until);
        }
        hash.add_optional_string(fact->supersedes);
    }

    const auto ordered_events = sorted_records(events_);
    hash.add_u64(ordered_events.size());
    for (const auto* event : ordered_events) {
        hash.add_string(event->id);
        hash.add_string(event->event_type);
        auto attributes = event->attributes;
        std::sort(attributes.begin(), attributes.end(), [](const EventAttribute& a, const EventAttribute& b) {
            return a.name < b.name;
        });
        hash.add_u64(attributes.size());
        for (const auto& attribute : attributes) {
            hash.add_string(attribute.name);
            hash.add_object(attribute.value);
        }
        hash.add_i64(event->event_time);
        hash.add_i64(event->observed_time);
        hash.add_string(event->evidence_id);
        hash.add_optional_string(event->supersedes);
    }

    hash.add_u64(revisions_.size());
    for (const auto& revision : revisions_) {
        hash.add_string(revision.id);
        hash.add_string(revision_target_name(revision.target_kind));
        hash.add_string(revision.target_id);
        hash.add_string(revision_operation_name(revision.operation));
        hash.add_i64(revision.observed_time);
        hash.add_i64(revision.effective_time);
        hash.add_string(revision.evidence_id);
        hash.add_optional_string(revision.replacement_id);
    }
    return hash.finish();
}

} // namespace ana::world
