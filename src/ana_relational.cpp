#include "ana_relational.hpp"
#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>

namespace ana::relational {
namespace {
void require_text(const std::string& value, const char* name) {
    if (value.empty()) throw std::invalid_argument(std::string(name) + " must not be empty");
}
void require_time(double value, const char* name) {
    if (!std::isfinite(value) || value < 0.0)
        throw std::invalid_argument(std::string(name) + " must be finite and non-negative");
}
}

Store::Store(RelationSchema schema) : schema_(std::move(schema)) {}

void Store::insert(const RelationFact& fact) {
    require_text(fact.id, "fact id");
    require_text(fact.subject, "subject");
    require_text(fact.predicate, "predicate");
    require_text(fact.object, "object");
    require_text(fact.source_evidence_id, "source evidence id");
    require_time(fact.event_time, "event_time");
    require_time(fact.observed_time, "observed_time");
    if (fact.valid_until && (!std::isfinite(*fact.valid_until) ||
                             *fact.valid_until <= fact.event_time))
        throw std::invalid_argument("valid_until must be finite and greater than event_time");
    if (index_.count(fact.id)) throw std::invalid_argument("duplicate fact id");
    if (fact.supersedes && !index_.count(*fact.supersedes))
        throw std::invalid_argument("superseded fact does not exist");
    if (fact.supersedes) {
        const auto& prior = facts_[index_.at(*fact.supersedes)];
        if (prior.subject != fact.subject || prior.predicate != fact.predicate)
            throw std::invalid_argument("revision must preserve subject and predicate");
        if (fact.event_time <= prior.event_time)
            throw std::invalid_argument("revision event_time must follow original event_time");
    }
    index_[fact.id] = facts_.size();
    activation_[fact.id] = true;
    facts_.push_back(fact);
}

bool Store::Resolve(const std::string& entity_id) const {
    if (entity_id.empty()) return false;
    return std::any_of(facts_.begin(), facts_.end(), [&](const RelationFact& f) {
        return f.subject == entity_id || f.object == entity_id;
    });
}

const RelationFact& Store::require_fact(const std::string& id) const {
    const auto it = index_.find(id);
    if (it == index_.end()) throw std::out_of_range("unknown fact id: " + id);
    return facts_[it->second];
}

bool Store::valid_at(const RelationFact& fact, double time) const {
    return time >= fact.event_time && (!fact.valid_until || time < *fact.valid_until);
}

std::optional<CompositionResult> Store::Compose(const std::string& left_id,
                                                 const std::string& right_id) const {
    const auto& left = require_fact(left_id);
    const auto& right = require_fact(right_id);
    const auto rule = schema_.compositions.find({left.predicate, right.predicate});
    if (rule == schema_.compositions.end() || left.object != right.subject ||
        !activation_.at(left.id) || !activation_.at(right.id)) return std::nullopt;
    return CompositionResult{left.subject, rule->second, right.object, left.id, right.id};
}

std::vector<RelationFact> Store::Retrieve(const RetrievalQuery& q) const {
    if (q.as_of) require_time(*q.as_of, "query as_of");
    std::vector<RelationFact> out;
    for (const auto& f : facts_) {
        if (!activation_.at(f.id)) continue;
        if (q.subject && f.subject != *q.subject) continue;
        if (q.predicate && f.predicate != *q.predicate) continue;
        if (q.object && f.object != *q.object) continue;
        if (q.source_evidence_id && f.source_evidence_id != *q.source_evidence_id) continue;
        if (q.as_of && !valid_at(f, *q.as_of)) continue;
        if (q.as_of) {
            const bool superseded = std::any_of(facts_.begin(), facts_.end(), [&](const RelationFact& later) {
                return later.supersedes && *later.supersedes == f.id &&
                       valid_at(later, *q.as_of);
            });
            if (superseded) continue;
        }
        out.push_back(f);
    }
    return out;
}

RelationFact Store::Revise(const std::string& id, const std::string& new_object,
                           double event_time, double observed_time,
                           const std::string& new_id) {
    const auto& prior = require_fact(id);
    RelationFact replacement{new_id, prior.subject, prior.predicate, new_object,
                             prior.source_evidence_id, event_time, observed_time,
                             prior.valid_until, id};
    insert(replacement);
    return replacement;
}

RetrievalResult Store::Query(const RetrievalQuery& query) const {
    RetrievalResult result;
    result.facts = Retrieve(query);
    if (result.facts.empty()) {
        result.status = RetrievalStatus::NoResult;
        return result;
    }
    if (query.as_of) {
        const auto conflicts = FindContradictions(*query.as_of);
        for (const auto& pair : conflicts) {
            const bool left = std::any_of(result.facts.begin(), result.facts.end(),
                [&](const RelationFact& fact) { return fact.id == pair.first; });
            const bool right = std::any_of(result.facts.begin(), result.facts.end(),
                [&](const RelationFact& fact) { return fact.id == pair.second; });
            if (left && right) result.conflicts.push_back(pair);
        }
    }
    if (!result.conflicts.empty()) result.status = RetrievalStatus::Conflict;
    else if (result.facts.size() == 1) result.status = RetrievalStatus::Unique;
    else result.status = RetrievalStatus::Ambiguous;
    return result;
}

std::vector<std::pair<std::string, std::string>> Store::FindContradictions(double time) const {
    require_time(time, "contradiction query time");
    RetrievalQuery query;
    query.as_of = time;
    const auto active = Retrieve(query);
    std::vector<std::pair<std::string, std::string>> conflicts;
    for (std::size_t i = 0; i < active.size(); ++i) {
        if (std::find(schema_.functional_predicates.begin(), schema_.functional_predicates.end(),
                      active[i].predicate) == schema_.functional_predicates.end()) continue;
        for (std::size_t j = i + 1; j < active.size(); ++j) {
            if (active[i].subject == active[j].subject &&
                active[i].predicate == active[j].predicate &&
                active[i].object != active[j].object) {
                conflicts.emplace_back(active[i].id, active[j].id);
            }
        }
    }
    return conflicts;
}

LineageTrace Store::Trace(const std::string& id) const {
    (void)require_fact(id);
    LineageTrace trace;
    std::string cursor = id;
    while (true) {
        const auto& current = require_fact(cursor);
        if (!current.supersedes) break;
        trace.ancestors.push_back(*current.supersedes);
        cursor = *current.supersedes;
    }
    cursor = id;
    std::set<std::string> visited{cursor};
    while (true) {
        auto it = std::find_if(facts_.begin(), facts_.end(), [&](const RelationFact& f) {
            return f.supersedes && *f.supersedes == cursor && !visited.count(f.id);
        });
        if (it == facts_.end()) break;
        trace.descendants.push_back(it->id);
        cursor = it->id;
        visited.insert(cursor);
    }
    return trace;
}

void Store::Activate(const std::string& id, bool active) {
    (void)require_fact(id);
    activation_[id] = active;
}

StoreSnapshot Store::snapshot() const { return StoreSnapshot{schema_, facts_, activation_}; }

void Store::restore(const StoreSnapshot& s) {
    Store candidate(s.schema);
    for (const auto& fact : s.facts) candidate.insert(fact);
    if (s.activation.size() != candidate.facts_.size()) throw std::invalid_argument("snapshot activation map is incomplete");
    for (const auto& entry : candidate.index_) {
        const auto it = s.activation.find(entry.first);
        if (it == s.activation.end()) throw std::invalid_argument("snapshot activation id is missing");
        candidate.activation_[entry.first] = it->second;
    }
    *this = std::move(candidate);
}

StoreStats Store::Inspect() const {
    StoreStats stats;
    stats.fact_count = facts_.size();
    std::set<std::string> entities;
    for (const auto& f : facts_) {
        entities.insert(f.subject);
        entities.insert(f.object);
        if (activation_.at(f.id)) ++stats.active_count;
        if (f.supersedes) ++stats.revision_count;
    }
    stats.entity_count = entities.size();
    return stats;
}

} // namespace ana::relational
