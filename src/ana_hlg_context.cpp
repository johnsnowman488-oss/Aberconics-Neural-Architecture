#include "ana_hlg_context.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace ana::hlg {
namespace {

void require_text(const std::string& value, const char* field) {
    if (value.empty()) throw std::invalid_argument(std::string(field) + " must not be empty");
}

std::string fact_signature(const ana::world::FactRecord& fact) {
    std::ostringstream out;
    out << "fact|" << fact.id << '|' << fact.subject_id << '|' << fact.predicate << '|'
        << fact.evidence_id << '|' << fact.event_time << '|' << fact.observed_time << '|';
    if (const auto* entity = std::get_if<ana::world::EntityReference>(&fact.object))
        out << "entity:" << entity->entity_id.size() << ":" << entity->entity_id;
    else {
        const auto& literal = std::get<ana::world::TypedLiteral>(fact.object);
        out << "literal:" << literal.datatype.size() << ":" << literal.datatype << ":"
            << literal.lexical_value.size() << ":" << literal.lexical_value;
    }
    if (fact.validity) {
        out << "|valid|" << fact.validity->valid_from << '|';
        if (fact.validity->valid_until) out << *fact.validity->valid_until;
        else out << "open";
    }
    if (fact.supersedes) out << "|supersedes|" << *fact.supersedes;
    return out.str();
}

std::string object_signature(const ana::world::ObjectValue& value) {
    std::ostringstream out;
    if (const auto* entity = std::get_if<ana::world::EntityReference>(&value))
        out << "entity|" << entity->entity_id;
    else {
        const auto& literal = std::get<ana::world::TypedLiteral>(value);
        out << "literal|" << literal.datatype << '|' << literal.lexical_value;
    }
    return out.str();
}

std::string event_signature(const ana::world::EventRecord& event) {
    std::ostringstream out;
    out << "event|" << event.id << '|' << event.event_type << '|'
        << event.evidence_id << '|' << event.event_time << '|' << event.observed_time;
    auto attributes = event.attributes;
    std::sort(attributes.begin(), attributes.end(),
              [](const auto& a, const auto& b) { return a.name < b.name; });
    for (const auto& attribute : attributes) {
        out << "|attr|" << attribute.name << '|';
        if (const auto* entity = std::get_if<ana::world::EntityReference>(&attribute.value))
            out << "entity|" << entity->entity_id;
        else {
            const auto& literal = std::get<ana::world::TypedLiteral>(attribute.value);
            out << "literal|" << literal.datatype << '|' << literal.lexical_value;
        }
    }
    if (event.supersedes) out << "|supersedes|" << *event.supersedes;
    return out.str();
}


} // namespace

std::string EvidenceGraph::digest_text(const std::string& value) {
    // Stable FNV-1a reproducibility digest, deliberately not a cryptographic hash.
    std::uint64_t hash = 14695981039346656037ull;
    for (const unsigned char byte : value) {
        hash ^= byte;
        hash *= 1099511628211ull;
    }
    std::ostringstream out;
    out << std::hex << std::setfill('0') << std::setw(16) << hash;
    return out.str();
}

EvidenceGraph::EvidenceGraph(
    const ana::world::SyntheticWorld& world,
    std::unordered_map<std::string, std::string> trusted_evidence_access_classes,
    std::unordered_map<std::string, std::uint64_t> observation_sequences) {
    world.validate();
    identity_ = {world.id(), world.schema_version(), world.fingerprint()};
    if (trusted_evidence_access_classes.size() != world.evidence().size())
        throw std::invalid_argument("trusted access-class map must match the world evidence set");
    const auto expected_sequence_count = world.facts().size() + world.events().size() + world.revisions().size();
    if (observation_sequences.size() != expected_sequence_count)
        throw std::invalid_argument("trusted observation-sequence map must match assertions and revisions");

    const auto sequence_for = [&observation_sequences](const std::string& id) {
        const auto found = observation_sequences.find(id);
        if (found == observation_sequences.end())
            throw std::invalid_argument("trusted observation sequence missing for record: " + id);
        return found->second;
    };

    for (const auto& evidence : world.evidence()) {
        const auto access = trusted_evidence_access_classes.find(evidence.id);
        if (access == trusted_evidence_access_classes.end())
            throw std::invalid_argument("trusted access class missing for evidence: " + evidence.id);
        require_text(access->second, "trusted evidence access class");
        SourceEvidenceRef ref{identity_, evidence.id,
            digest_text("evidence|" + evidence.id + "|" + evidence.source_id + "|" + evidence.provenance + "|" +
                        evidence.observed_content + "|" + evidence.availability_policy_id),
            evidence.availability_policy_id, access->second};
        evidence_by_id_.emplace(ref.evidence_id, ref);
        evidence_refs_.push_back(std::move(ref));
    }

    for (const auto& fact : world.facts()) {
        const auto evidence = evidence_by_id_.find(fact.evidence_id);
        if (evidence == evidence_by_id_.end())
            throw std::invalid_argument("fact evidence reference is unresolved: " + fact.id);
        AssertionRef ref{identity_, AssertionKind::Fact, fact.id, fact.subject_id, fact.predicate,
            object_signature(fact.object), evidence->second,
            digest_text(fact_signature(fact)),
            fact.event_time, fact.observed_time, sequence_for(fact.id)};
        assertions_by_id_.emplace(ref.record_id, ref);
        fact_validity_.emplace(fact.id, fact.validity);
        assertion_refs_.push_back(std::move(ref));
        if (fact.supersedes)
            add_edge({*fact.supersedes, false}, {fact.id, false});
    }

    for (const auto& event : world.events()) {
        const auto evidence = evidence_by_id_.find(event.evidence_id);
        if (evidence == evidence_by_id_.end())
            throw std::invalid_argument("event evidence reference is unresolved: " + event.id);
        AssertionRef ref{identity_, AssertionKind::Event, event.id, "", event.event_type,
            digest_text(event_signature(event)), evidence->second,
            digest_text(event_signature(event)),
            event.event_time, event.observed_time, sequence_for(event.id)};
        assertions_by_id_.emplace(ref.record_id, ref);
        assertion_refs_.push_back(std::move(ref));
        if (event.supersedes)
            add_edge({*event.supersedes, false}, {event.id, false});
    }

    for (const auto& revision : world.revisions()) {
        const auto evidence = evidence_by_id_.find(revision.evidence_id);
        if (evidence == evidence_by_id_.end())
            throw std::invalid_argument("revision evidence reference is unresolved: " + revision.id);
        RevisionRef ref{identity_, revision.id,
            revision.target_kind == ana::world::RevisionTargetKind::Fact
                ? AssertionKind::Fact : AssertionKind::Event,
            revision.target_id, revision.operation, evidence->second,
            revision.observed_time, revision.effective_time,
            revision.replacement_id.value_or(""), digest_text(
                "revision|" + revision.id + "|" + revision.target_id + "|" +
                ana::world::revision_target_name(revision.target_kind) + "|" +
                ana::world::revision_operation_name(revision.operation) + "|" +
                std::to_string(revision.observed_time) + "|" +
                std::to_string(revision.effective_time) + "|" + revision.evidence_id + "|" +
                revision.replacement_id.value_or("")),
            sequence_for(revision.id)};
        revisions_by_id_.emplace(ref.revision_id, ref);
        revision_refs_.push_back(std::move(ref));
        add_edge({revision.target_id, false}, {revision.id, true});
        if (revision.replacement_id)
            add_edge({revision.id, true}, {*revision.replacement_id, false});
    }

    const auto sort_unique = [](auto& index) {
        for (auto& item : index) {
            auto& values = item.second;
            std::sort(values.begin(), values.end());
            values.erase(std::unique(values.begin(), values.end()), values.end());
        }
    };
    sort_unique(forward_);
    sort_unique(reverse_);
    const auto by_id = [](const auto& a, const auto& b) { return a.record_id < b.record_id; };
    std::sort(evidence_refs_.begin(), evidence_refs_.end(),
              [](const auto& a, const auto& b) { return a.evidence_id < b.evidence_id; });
    std::sort(assertion_refs_.begin(), assertion_refs_.end(), by_id);
    std::sort(revision_refs_.begin(), revision_refs_.end(),
              [](const auto& a, const auto& b) { return a.revision_id < b.revision_id; });
}

void EvidenceGraph::add_edge(const LineageNode& from, const LineageNode& to) {
    if (from.id.empty() || to.id.empty() || from == to)
        throw std::invalid_argument("invalid self or empty lineage edge");
    forward_[from].push_back(to);
    reverse_[to].push_back(from);
}

std::vector<AssertionRef> EvidenceGraph::select(const TemporalSelection& request) const {
    std::vector<AssertionRef> selected;
    for (const auto& ref : assertion_refs_) {
        // Encounter sequence and world validity time are independent coordinates.
        // Never compare event_time to world_time without a declared clock mapping.
        if (ref.observation_sequence > request.as_of_sequence) continue;
        if (ref.kind == AssertionKind::Fact) {
            // Resolve the canonical fact validity from its immutable world-backed digest index.
            // Validity is represented by the assertion's source world; the graph stores the
            // canonical half-open result below through a stable per-ID lookup built at creation.
            // Assertions without a validity interval remain temporally eligible.
            // The exact interval check is applied by the stored validity map.
            const auto validity = fact_validity_.find(ref.record_id);
            if (validity != fact_validity_.end() && validity->second &&
                !validity->second->contains(request.world_time)) continue;
        }
        selected.push_back(ref);
    }
    return selected;
}

std::vector<RevisionRef> EvidenceGraph::revisions_as_of(std::uint64_t as_of_sequence) const {
    std::vector<RevisionRef> visible;
    for (const auto& ref : revision_refs_)
        if (ref.observation_sequence <= as_of_sequence) visible.push_back(ref);
    return visible;
}

std::vector<LineageNode> EvidenceGraph::forward_lineage(
    const std::string& assertion_or_revision_id) const {
    const LineageNode start{assertion_or_revision_id, revisions_by_id_.count(assertion_or_revision_id) != 0};
    if (assertions_by_id_.count(assertion_or_revision_id) == 0 &&
        revisions_by_id_.count(assertion_or_revision_id) == 0)
        throw std::invalid_argument("unknown lineage node: " + assertion_or_revision_id);
    std::vector<LineageNode> result;
    std::vector<LineageNode> pending{start};
    std::map<LineageNode, bool> visited;
    visited[start] = true;
    while (!pending.empty()) {
        const auto current = pending.back();
        pending.pop_back();
        const auto found = forward_.find(current);
        if (found == forward_.end()) continue;
        for (const auto& next : found->second) {
            if (visited.emplace(next, true).second) {
                result.push_back(next);
                pending.push_back(next);
            }
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<LineageNode> EvidenceGraph::reverse_lineage(
    const std::string& assertion_or_revision_id) const {
    const LineageNode start{assertion_or_revision_id, revisions_by_id_.count(assertion_or_revision_id) != 0};
    if (assertions_by_id_.count(assertion_or_revision_id) == 0 &&
        revisions_by_id_.count(assertion_or_revision_id) == 0)
        throw std::invalid_argument("unknown lineage node: " + assertion_or_revision_id);
    std::vector<LineageNode> result;
    std::vector<LineageNode> pending{start};
    std::map<LineageNode, bool> visited;
    visited[start] = true;
    while (!pending.empty()) {
        const auto current = pending.back();
        pending.pop_back();
        const auto found = reverse_.find(current);
        if (found == reverse_.end()) continue;
        for (const auto& previous : found->second) {
            if (visited.emplace(previous, true).second) {
                result.push_back(previous);
                pending.push_back(previous);
            }
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

bool EvidenceGraph::verify_lineage_index() const {
    for (const auto& item : forward_) {
        for (const auto& child : item.second) {
            const auto reverse = reverse_.find(child);
            if (reverse == reverse_.end() ||
                std::find(reverse->second.begin(), reverse->second.end(), item.first) == reverse->second.end())
                return false;
        }
    }
    for (const auto& item : reverse_) {
        for (const auto& parent : item.second) {
            const auto forward = forward_.find(parent);
            if (forward == forward_.end() ||
                std::find(forward->second.begin(), forward->second.end(), item.first) == forward->second.end())
                return false;
        }
    }
    return true;
}

} // namespace ana::hlg
