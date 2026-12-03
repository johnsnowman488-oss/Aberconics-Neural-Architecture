#include "ana_task.hpp"

#include <algorithm>
#include <cstdint>
#include <set>
#include <stdexcept>

namespace ana::task {
namespace {

void require_text(const std::string& value, const char* field) {
    if (value.empty()) throw std::invalid_argument(std::string(field) + " must not be empty");
}

class Hash {
public:
    void byte(std::uint8_t value) { value_ ^= value; value_ *= 1099511628211ull; }
    void u64(std::uint64_t value) {
        for (unsigned i = 0; i < 8; ++i) { byte(static_cast<std::uint8_t>(value)); value >>= 8u; }
    }
    void boolean(bool value) { byte(value ? 1u : 0u); }
    void string(const std::string& value) {
        u64(static_cast<std::uint64_t>(value.size()));
        for (unsigned char c : value) byte(c);
    }
    void optional_time(const std::optional<world::LogicalTime>& value) {
        boolean(value.has_value()); if (value) u64(static_cast<std::uint64_t>(*value));
    }
    std::string finish() const {
        static const char digits[] = "0123456789abcdef";
        std::string out(16, '0'); auto v = value_;
        for (std::size_t i = 0; i < out.size(); ++i) { out[out.size()-1-i] = digits[v & 15u]; v >>= 4u; }
        return out;
    }
private:
    std::uint64_t value_ = 14695981039346656037ull;
};

template <typename T, typename Fn>
void add_sorted(Hash& hash, const std::vector<T>& values, Fn add) {
    std::vector<const T*> ordered;
    for (const auto& value : values) ordered.push_back(&value);
    std::sort(ordered.begin(), ordered.end(), [](const T* a, const T* b) { return a->id < b->id; });
    hash.u64(ordered.size());
    for (const auto* value : ordered) add(hash, *value);
}

void add_object(Hash& h, const world::ObjectValue& object) {
    if (const auto* entity = std::get_if<world::EntityReference>(&object)) {
        h.byte(0); h.string(entity->entity_id);
    } else {
        const auto& literal = std::get<world::TypedLiteral>(object);
        h.byte(1); h.string(literal.datatype); h.string(literal.lexical_value);
    }
}

} // namespace

const char* task_family_name(TaskFamily value) noexcept {
    switch (value) {
    case TaskFamily::F1Relational: return "F1";
    case TaskFamily::F2Temporal: return "F2";
    case TaskFamily::F3Revision: return "F3";
    case TaskFamily::F4Combined: return "F4";
    }
    return "unknown";
}
const char* answer_policy_name(AnswerPolicy value) noexcept {
    switch (value) { case AnswerPolicy::OpenWorld: return "open_world"; case AnswerPolicy::ClosedWorld: return "closed_world"; }
    return "unknown";
}
const char* answer_status_name(AnswerStatus value) noexcept {
    switch (value) {
    case AnswerStatus::Resolved: return "resolved";
    case AnswerStatus::Ambiguous: return "ambiguous";
    case AnswerStatus::Conflict: return "conflict";
    case AnswerStatus::InsufficientEvidence: return "insufficient_evidence";
    case AnswerStatus::NoMatch: return "no_match";
    }
    return "unknown";
}
const char* split_name(Split value) noexcept {
    switch (value) { case Split::Development: return "development"; case Split::Validation: return "validation"; case Split::HeldOut: return "held_out"; }
    return "unknown";
}

void TaskSpec::validate() const {
    require_text(id, "task spec id"); require_text(query_type, "query type");
    require_text(query_text, "query text"); require_text(evidence_policy_id, "evidence policy id");
    if (schema_version != 1) throw std::invalid_argument("unsupported task spec schema version");
    if (!max_reasoning_depth) throw std::invalid_argument("reasoning depth must be positive");
    if (std::string(task_family_name(family)) == "unknown" ||
        std::string(answer_policy_name(answer_policy)) == "unknown")
        throw std::invalid_argument("invalid task family or answer policy");
}

std::string TaskSpec::fingerprint() const {
    validate(); Hash h; h.string(id); h.u64(schema_version); h.string(task_family_name(family));
    h.string(answer_policy_name(answer_policy)); h.string(query_type); h.string(query_text);
    h.optional_time(query_time); h.u64(max_reasoning_depth); h.string(evidence_policy_id);
    return h.finish();
}

std::string EvidencePacket::fingerprint() const {
    Hash h; h.string(world_id);
    add_sorted(h, entities, [](Hash& x, const world::EntityRecord& r) {
        x.string(r.id); x.string(r.type); x.boolean(r.display_label.has_value()); if (r.display_label) x.string(*r.display_label);
    });
    add_sorted(h, facts, [](Hash& x, const world::FactRecord& r) {
        x.string(r.id); x.string(r.subject_id); x.string(r.predicate); add_object(x, r.object);
        x.string(r.evidence_id); x.u64(static_cast<std::uint64_t>(r.event_time)); x.u64(static_cast<std::uint64_t>(r.observed_time));
        x.boolean(r.validity.has_value());
        if (r.validity) { x.u64(static_cast<std::uint64_t>(r.validity->valid_from)); x.boolean(r.validity->valid_until.has_value()); if (r.validity->valid_until) x.u64(static_cast<std::uint64_t>(*r.validity->valid_until)); }
        x.boolean(r.supersedes.has_value()); if (r.supersedes) x.string(*r.supersedes);
    });
    add_sorted(h, events, [](Hash& x, const world::EventRecord& r) {
        x.string(r.id); x.string(r.event_type); x.u64(static_cast<std::uint64_t>(r.event_time));
        x.u64(static_cast<std::uint64_t>(r.observed_time)); x.string(r.evidence_id);
        x.boolean(r.supersedes.has_value()); if (r.supersedes) x.string(*r.supersedes);
        auto attrs = r.attributes;
        std::sort(attrs.begin(), attrs.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
        x.u64(attrs.size()); for (const auto& a : attrs) { x.string(a.name); add_object(x, a.value); }
    });
    add_sorted(h, revisions, [](Hash& x, const world::RevisionRecord& r) {
        x.string(r.id); x.string(world::revision_target_name(r.target_kind));
        x.string(r.target_id); x.string(world::revision_operation_name(r.operation));
        x.u64(static_cast<std::uint64_t>(r.observed_time));
        x.u64(static_cast<std::uint64_t>(r.effective_time)); x.string(r.evidence_id);
        x.boolean(r.replacement_id.has_value());
        if (r.replacement_id) x.string(*r.replacement_id);
    });
    add_sorted(h, evidence, [](Hash& x, const world::EvidenceRecord& r) {
        x.string(r.id); x.string(r.source_id); x.string(r.provenance); x.string(r.observed_content); x.string(r.availability_policy_id);
    });
    return h.finish();
}

EvidencePacket make_evidence_packet(const world::SyntheticWorld& source_world,
                                    const std::vector<std::string>& permitted_evidence_ids) {
    source_world.validate();
    if (permitted_evidence_ids.empty()) throw std::invalid_argument("permitted evidence set must not be empty");
    std::set<std::string> allowed;
    for (const auto& id : permitted_evidence_ids) {
        require_text(id, "permitted evidence id");
        if (!allowed.insert(id).second) throw std::invalid_argument("duplicate permitted evidence id");
    }
    EvidencePacket packet; packet.world_id = source_world.id();
    for (const auto& evidence : source_world.evidence())
        if (allowed.count(evidence.id)) packet.evidence.push_back(evidence);
    if (packet.evidence.size() != allowed.size()) throw std::invalid_argument("permitted evidence references unknown evidence");
    std::set<std::string> entity_ids;
    for (const auto& fact : source_world.facts()) {
        if (!allowed.count(fact.evidence_id)) continue;
        packet.facts.push_back(fact); entity_ids.insert(fact.subject_id);
        if (const auto* ref = std::get_if<world::EntityReference>(&fact.object)) entity_ids.insert(ref->entity_id);
    }
    for (const auto& event : source_world.events()) {
        if (!allowed.count(event.evidence_id)) continue;
        packet.events.push_back(event);
        for (const auto& attr : event.attributes)
            if (const auto* ref = std::get_if<world::EntityReference>(&attr.value)) entity_ids.insert(ref->entity_id);
    }
    // A supersession edge is visible only when both endpoints are visible. Otherwise
    // redact the pointer rather than leaking the hidden predecessor's opaque ID.
    for (auto& fact : packet.facts)
        if (fact.supersedes && !std::any_of(packet.facts.begin(), packet.facts.end(),
                [&](const auto& candidate) { return candidate.id == *fact.supersedes; }))
            fact.supersedes.reset();
    for (auto& event : packet.events)
        if (event.supersedes && !std::any_of(packet.events.begin(), packet.events.end(),
                [&](const auto& candidate) { return candidate.id == *event.supersedes; }))
            event.supersedes.reset();

    // Revisions are included only when their own evidence and all referenced records
    // are visible in this packet. This avoids disclosing hidden record IDs or lineage.
    for (const auto& revision : source_world.revisions()) {
        if (!allowed.count(revision.evidence_id)) continue;
        const bool target_visible = revision.target_kind == world::RevisionTargetKind::Fact
            ? std::any_of(packet.facts.begin(), packet.facts.end(), [&](const auto& r) { return r.id == revision.target_id; })
            : std::any_of(packet.events.begin(), packet.events.end(), [&](const auto& r) { return r.id == revision.target_id; });
        const bool replacement_visible = !revision.replacement_id ||
            (revision.target_kind == world::RevisionTargetKind::Fact
                ? std::any_of(packet.facts.begin(), packet.facts.end(), [&](const auto& r) { return r.id == *revision.replacement_id; })
                : std::any_of(packet.events.begin(), packet.events.end(), [&](const auto& r) { return r.id == *revision.replacement_id; }));
        if (target_visible && replacement_visible) packet.revisions.push_back(revision);
    }

    for (const auto& entity : source_world.entities())
        if (entity_ids.count(entity.id)) packet.entities.push_back(entity);
    return packet;
}

void TaskInstance::validate_against(const world::SyntheticWorld& source_world) const {
    source_world.validate(); spec.validate();
    require_text(id, "task instance id"); require_text(world_id, "task instance world id");
    if (world_id != source_world.id() || permitted_input.world_id != world_id)
        throw std::invalid_argument("task instance/world identity mismatch");
    if (permitted_evidence_ids.empty()) throw std::invalid_argument("task instance has no permitted evidence");
    std::set<std::string> ids(permitted_evidence_ids.begin(), permitted_evidence_ids.end());
    if (ids.size() != permitted_evidence_ids.size()) throw std::invalid_argument("duplicate permitted evidence id");
    std::set<std::string> packet_ids;
    for (const auto& item : permitted_input.evidence) packet_ids.insert(item.id);
    if (ids != packet_ids) throw std::invalid_argument("runtime evidence packet differs from declared allow-list");
    const auto expected = make_evidence_packet(source_world, permitted_evidence_ids);
    if (expected.fingerprint() != permitted_input.fingerprint())
        throw std::invalid_argument("runtime packet contains omitted, altered or hidden world records");
    for (const auto& item : permitted_input.evidence)
        if (item.availability_policy_id != spec.evidence_policy_id)
            throw std::invalid_argument("evidence availability policy does not match task specification");
}

std::string TaskInstance::fingerprint() const {
    require_text(id, "task instance id"); require_text(world_id, "task instance world id");
    spec.validate(); Hash h; h.string(id); h.string(world_id); h.string(spec.fingerprint());
    h.string(permitted_input.fingerprint());
    auto ids = permitted_evidence_ids; std::sort(ids.begin(), ids.end());
    h.u64(ids.size()); for (const auto& value : ids) h.string(value);
    return h.finish();
}

void GroundTruth::validate_against(const TaskInstance& instance,
                                   const world::SyntheticWorld& source_world) const {
    instance.validate_against(source_world);
    if (task_instance_id != instance.id) throw std::invalid_argument("ground truth/task instance ID mismatch");
    if (std::string(answer_status_name(status)) == "unknown") throw std::invalid_argument("invalid answer status");
    std::set<std::string> answer_slots;
    for (const auto& answer : required_answers) {
        require_text(answer.slot, "answer slot"); require_text(answer.value, "answer value");
        if (!answer_slots.insert(answer.slot).second) throw std::invalid_argument("duplicate required answer slot");
    }
    const bool answer_bearing = status == AnswerStatus::Resolved ||
                                status == AnswerStatus::Ambiguous ||
                                status == AnswerStatus::Conflict;
    if (answer_bearing && (required_answers.empty() || acceptable_witness_sets.empty()))
        throw std::invalid_argument("resolved/ambiguous/conflict ground truth requires answers and witnesses");
    if (!answer_bearing && (!required_answers.empty() || !acceptable_witness_sets.empty()))
        throw std::invalid_argument("no-match/insufficient ground truth cannot declare answers or witnesses");
    if (status == AnswerStatus::NoMatch && instance.spec.answer_policy != AnswerPolicy::ClosedWorld)
        throw std::invalid_argument("no_match requires a declared closed-world evidence policy");
    std::set<std::string> permitted;
    for (const auto& item : instance.permitted_input.evidence) permitted.insert(item.id);
    for (const auto& witnesses : acceptable_witness_sets) {
        if (witnesses.empty()) throw std::invalid_argument("witness alternative cannot be empty");
        std::set<std::string> unique;
        for (const auto& witness : witnesses) {
            if (!permitted.count(witness))
                throw std::invalid_argument("ground-truth witness is not in permitted evidence");
            if (!unique.insert(witness).second) throw std::invalid_argument("duplicate witness ID");
        }
    }
    require_text(evaluator_rationale, "evaluator rationale");
}

std::string GroundTruth::fingerprint() const {
    require_text(task_instance_id, "ground truth task instance id");
    Hash h; h.string(task_instance_id); h.string(answer_status_name(status));
    h.u64(required_answers.size());
    for (const auto& answer : required_answers) { h.string(answer.slot); h.string(answer.value); }
    h.u64(acceptable_witness_sets.size());
    for (const auto& witnesses : acceptable_witness_sets) {
        auto sorted = witnesses; std::sort(sorted.begin(), sorted.end());
        h.u64(sorted.size()); for (const auto& id : sorted) h.string(id);
    }
    h.string(evaluator_rationale); return h.finish();
}

void DatasetManifest::validate() const {
    require_text(id, "dataset manifest id"); require_text(dataset_version, "dataset version");
    if (schema_version != 1) throw std::invalid_argument("unsupported dataset manifest schema version");
    std::set<std::string> world_ids;
    const auto add = [&world_ids](const std::vector<WorldPartition>& records) {
        for (const auto& record : records) {
            require_text(record.world_id, "partition world id"); require_text(record.world_fingerprint, "partition world fingerprint");
            if (!world_ids.insert(record.world_id).second) throw std::invalid_argument("world appears in more than one dataset partition");
        }
    };
    add(development); add(validation); add(held_out);
    if (world_ids.empty()) throw std::invalid_argument("dataset manifest must contain at least one world");
}

Split DatasetManifest::split_for_world(const std::string& world_id) const {
    validate();
    const auto has = [&world_id](const std::vector<WorldPartition>& values) {
        return std::any_of(values.begin(), values.end(), [&world_id](const WorldPartition& p) { return p.world_id == world_id; });
    };
    if (has(development)) return Split::Development;
    if (has(validation)) return Split::Validation;
    if (has(held_out)) return Split::HeldOut;
    throw std::invalid_argument("world is not registered in dataset manifest");
}

void DatasetManifest::validate_task(const TaskInstance& instance,
                                    const world::SyntheticWorld& source_world) const {
    validate();
    instance.validate_against(source_world);
    const auto check = [&source_world](const std::vector<WorldPartition>& values) {
        for (const auto& item : values)
            if (item.world_id == source_world.id()) {
                if (item.world_fingerprint != source_world.fingerprint())
                    throw std::invalid_argument("source world differs from frozen dataset manifest");
                return true;
            }
        return false;
    };
    if (!check(development) && !check(validation) && !check(held_out))
        throw std::invalid_argument("task world is absent from dataset manifest");
}

std::string DatasetManifest::fingerprint() const {
    validate(); Hash h; h.string(id); h.u64(schema_version); h.string(dataset_version);
    const auto add = [&h](const char* label, const std::vector<WorldPartition>& values) {
        h.string(label); auto sorted = values;
        std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.world_id < b.world_id; });
        h.u64(sorted.size()); for (const auto& p : sorted) { h.string(p.world_id); h.string(p.world_fingerprint); }
    };
    add("development", development); add("validation", validation); add("held_out", held_out);
    return h.finish();
}

} // namespace ana::task
