#pragma once

// SPDX-License-Identifier: GPL-3.0-only
// C++ port of HLG relation-event semantics from
// relational-grassmannian-research/src/rgm/relations/{schema,operations,temporal,graph}.py
// Source snapshot: 2e484b162e00ca2d99a9352093c69ddcd136f5f3

#include "ana_runtime.hpp"

#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ana::hlg {

struct RelationEvent {
    std::string subject;
    std::string predicate;
    std::string object;
    double timestamp = 0.0;
    std::optional<double> valid_until;
    std::optional<std::string> event_id;
    std::optional<std::string> supersedes;
    std::vector<std::string> evidence_ids;
};

struct RelationSchema {
    std::map<std::string, std::string> inverses;
    std::map<std::pair<std::string, std::string>, std::string> compositions;
    std::set<std::string> functional_predicates;

    void validate() const;
    std::string inverse_of(const std::string& predicate) const;
    std::string composition_of(const std::string& left, const std::string& right) const;
};

bool is_valid_at(const RelationEvent& event, double time);
RelationEvent reverse_relation(const RelationEvent& event, const RelationSchema& schema);
RelationEvent compose_relations(const RelationEvent& first,
                                const RelationEvent& second,
                                const RelationSchema& schema,
                                std::optional<double> timestamp = std::nullopt);

class RelationEventView final : public runtime::RelationalReadView {
public:
    explicit RelationEventView(std::vector<RelationEvent> events);
    const std::vector<RelationEvent>& events() const noexcept;

private:
    std::vector<RelationEvent> events_;
};

class RelationalGraph {
public:
    explicit RelationalGraph(RelationSchema schema = {});

    RelationEvent insert(RelationEvent event);
    RelationEvent add(std::string subject, std::string predicate, std::string object,
                      double timestamp, std::optional<double> valid_until = std::nullopt,
                      std::optional<std::string> event_id = std::nullopt,
                      std::vector<std::string> evidence_ids = {});
    RelationEvent revise(const std::string& event_id, std::string new_object,
                         double timestamp, std::optional<std::string> new_event_id = std::nullopt,
                         std::vector<std::string> evidence_ids = {});

    std::vector<RelationEvent> active_at(double time) const;
    std::vector<RelationEvent> by_subject(const std::string& subject,
                                          std::optional<double> at_time = std::nullopt) const;
    std::vector<std::pair<RelationEvent, RelationEvent>>
    find_contradictions(double time) const;

    const RelationSchema& schema() const noexcept;
    const std::vector<RelationEvent>& events() const noexcept;
    RelationEventView read_view(std::optional<double> at_time = std::nullopt) const;

private:
    RelationSchema schema_;
    std::vector<RelationEvent> events_;
    std::set<std::string> event_ids_;
};

} // namespace ana::hlg
