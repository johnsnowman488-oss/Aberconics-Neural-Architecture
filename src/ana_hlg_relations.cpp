// SPDX-License-Identifier: GPL-3.0-only
// C++ port of HLG relation-event semantics; see include/ana_hlg_relations.hpp.
#include "ana_hlg_relations.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace ana::hlg {
namespace {
void require_name(const std::string& value, const char* name) {
    if (value.empty()) throw std::invalid_argument(std::string(name) + " must be non-empty");
}
void validate_event(const RelationEvent& event) {
    require_name(event.subject, "subject");
    require_name(event.predicate, "predicate");
    require_name(event.object, "object");
    if (!std::isfinite(event.timestamp) || event.timestamp < 0.0)
        throw std::invalid_argument("timestamp must be finite and non-negative");
    if (event.valid_until &&
        (!std::isfinite(*event.valid_until) || *event.valid_until <= event.timestamp))
        throw std::invalid_argument("valid_until must be finite and greater than timestamp");
    if (event.event_id) require_name(*event.event_id, "event_id");
    if (event.supersedes) require_name(*event.supersedes, "supersedes");
    for (const auto& evidence : event.evidence_ids) require_name(evidence, "evidence_id");
}
}

void RelationSchema::validate() const {
    for (const auto& item : inverses) {
        require_name(item.first, "inverse predicate");
        require_name(item.second, "inverse target predicate");
    }
    for (const auto& item : compositions) {
        require_name(item.first.first, "left composition predicate");
        require_name(item.first.second, "right composition predicate");
        require_name(item.second, "composition result predicate");
    }
    for (const auto& item : functional_predicates) require_name(item, "functional predicate");
}

std::string RelationSchema::inverse_of(const std::string& predicate) const {
    const auto found = inverses.find(predicate);
    if (found == inverses.end()) throw std::invalid_argument("no inverse semantics declared for predicate");
    return found->second;
}

std::string RelationSchema::composition_of(const std::string& left,
                                           const std::string& right) const {
    const auto found = compositions.find({left, right});
    if (found == compositions.end())
        throw std::invalid_argument("no composition rule declared for predicate pair");
    return found->second;
}

bool is_valid_at(const RelationEvent& event, double time) {
    if (!std::isfinite(time)) throw std::invalid_argument("time must be finite");
    if (time < event.timestamp) return false;
    return !event.valid_until || time < *event.valid_until;
}

RelationEvent reverse_relation(const RelationEvent& event, const RelationSchema& schema) {
    RelationEvent reversed = event;
    reversed.subject = event.object;
    reversed.object = event.subject;
    reversed.predicate = schema.inverse_of(event.predicate);
    if (event.event_id) reversed.event_id = *event.event_id + ":inverse";
    return reversed;
}

RelationEvent compose_relations(const RelationEvent& first, const RelationEvent& second,
                                const RelationSchema& schema,
                                std::optional<double> timestamp) {
    if (first.object != second.subject)
        throw std::invalid_argument("relations are not composable: first object must equal second subject");
    const double at = timestamp.value_or(std::max(first.timestamp, second.timestamp));
    if (!std::isfinite(at) || at < std::max(first.timestamp, second.timestamp))
        throw std::invalid_argument("composition time cannot precede either input event");
    const auto predicate = schema.composition_of(first.predicate, second.predicate);
    std::optional<double> expiry;
    if (first.valid_until && second.valid_until) expiry = std::min(*first.valid_until, *second.valid_until);
    else if (first.valid_until) expiry = first.valid_until;
    else if (second.valid_until) expiry = second.valid_until;
    if (expiry && at >= *expiry)
        throw std::invalid_argument("composed relation is not temporally valid at requested time");
    RelationEvent result;
    result.subject = first.subject;
    result.predicate = predicate;
    result.object = second.object;
    result.timestamp = at;
    result.valid_until = expiry;
    result.evidence_ids = first.evidence_ids;
    for (const auto& id : second.evidence_ids)
        if (std::find(result.evidence_ids.begin(), result.evidence_ids.end(), id) == result.evidence_ids.end())
            result.evidence_ids.push_back(id);
    return result;
}

RelationEventView::RelationEventView(std::vector<RelationEvent> events)
    : events_(std::move(events)) {}
const std::vector<RelationEvent>& RelationEventView::events() const noexcept { return events_; }

RelationalGraph::RelationalGraph(RelationSchema schema) : schema_(std::move(schema)) {
    schema_.validate();
}

RelationEvent RelationalGraph::insert(RelationEvent event) {
    validate_event(event);
    if (event.event_id && event_ids_.count(*event.event_id))
        throw std::invalid_argument("duplicate event_id");
    if (event.supersedes && !event_ids_.count(*event.supersedes))
        throw std::invalid_argument("superseded event not found");
    events_.push_back(event);
    if (event.event_id) event_ids_.insert(*event.event_id);
    return event;
}

RelationEvent RelationalGraph::add(std::string subject, std::string predicate, std::string object,
                                   double timestamp, std::optional<double> valid_until,
                                   std::optional<std::string> event_id,
                                   std::vector<std::string> evidence_ids) {
    return insert(RelationEvent{std::move(subject), std::move(predicate), std::move(object),
                                timestamp, valid_until, event_id, std::nullopt,
                                std::move(evidence_ids)});
}

RelationEvent RelationalGraph::revise(const std::string& event_id, std::string new_object,
                                      double timestamp, std::optional<std::string> new_event_id,
                                      std::vector<std::string> evidence_ids) {
    const auto found = std::find_if(events_.begin(), events_.end(), [&](const RelationEvent& event) {
        return event.event_id && *event.event_id == event_id;
    });
    if (found == events_.end()) throw std::out_of_range("unknown event_id");
    if (!std::isfinite(timestamp) || timestamp <= found->timestamp)
        throw std::invalid_argument("revision timestamp must be later than original event");
    if (!new_event_id)
        new_event_id = event_id + ":revision:" + std::to_string(events_.size() + 1);
    if (evidence_ids.empty()) evidence_ids = found->evidence_ids;
    return insert(RelationEvent{found->subject, found->predicate, std::move(new_object),
                                timestamp, std::nullopt, new_event_id, event_id,
                                std::move(evidence_ids)});
}

std::vector<RelationEvent> RelationalGraph::active_at(double time) const {
    if (!std::isfinite(time) || time < 0.0)
        throw std::invalid_argument("time must be finite and non-negative");
    std::vector<RelationEvent> valid;
    for (const auto& event : events_) if (is_valid_at(event, time)) valid.push_back(event);
    std::set<std::string> superseded;
    for (const auto& event : valid) if (event.supersedes) superseded.insert(*event.supersedes);
    valid.erase(std::remove_if(valid.begin(), valid.end(), [&](const RelationEvent& event) {
        return event.event_id && superseded.count(*event.event_id) != 0;
    }), valid.end());
    return valid;
}

std::vector<RelationEvent> RelationalGraph::by_subject(const std::string& subject,
                                                       std::optional<double> at_time) const {
    const auto source = at_time ? active_at(*at_time) : events_;
    std::vector<RelationEvent> result;
    for (const auto& event : source) if (event.subject == subject) result.push_back(event);
    return result;
}

std::vector<std::pair<RelationEvent, RelationEvent>>
RelationalGraph::find_contradictions(double time) const {
    const auto active = active_at(time);
    std::vector<std::pair<RelationEvent, RelationEvent>> conflicts;
    for (std::size_t i = 0; i < active.size(); ++i) {
        if (!schema_.functional_predicates.count(active[i].predicate)) continue;
        for (std::size_t j = i + 1; j < active.size(); ++j) {
            if (active[i].subject == active[j].subject &&
                active[i].predicate == active[j].predicate &&
                active[i].object != active[j].object) {
                conflicts.emplace_back(active[i], active[j]);
            }
        }
    }
    return conflicts;
}

const RelationSchema& RelationalGraph::schema() const noexcept { return schema_; }
const std::vector<RelationEvent>& RelationalGraph::events() const noexcept { return events_; }
RelationEventView RelationalGraph::read_view(std::optional<double> at_time) const {
    return RelationEventView(at_time ? active_at(*at_time) : events_);
}

} // namespace ana::hlg
