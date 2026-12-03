#include "ana_world.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace ana::world;

namespace {

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template <typename Function>
void require_invalid(Function&& function, const char* message) {
    bool rejected = false;
    try { function(); }
    catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, message);
}

EvidenceRecord evidence(std::string id, std::string source = "source-a") {
    return {std::move(id), std::move(source), "generated fixture provenance",
            "observed assertion content", "task-visible-v1"};
}

SyntheticWorld make_world(bool reverse_order) {
    SyntheticWorld world("world-01", 17, "hand-authored-v1");
    const std::vector<EntityRecord> entities = {
        {"ent-kora", "person", "Kora"},
        {"ent-meridian", "organisation", "Meridian Labs"},
        {"ent-accra", "city", "Accra"}
    };
    if (reverse_order) {
        for (auto it = entities.rbegin(); it != entities.rend(); ++it) world.add_entity(*it);
    } else {
        for (const auto& entity : entities) world.add_entity(entity);
    }

    const std::vector<EvidenceRecord> sources = {
        evidence("ev-01", "source-a"),
        evidence("ev-02", "source-b"),
        evidence("ev-03", "source-c")
    };
    if (reverse_order) {
        for (auto it = sources.rbegin(); it != sources.rend(); ++it) world.add_evidence(*it);
    } else {
        for (const auto& item : sources) world.add_evidence(item);
    }

    const std::vector<FactRecord> facts = {
        {"fact-01", "ent-kora", "works_at", EntityReference{"ent-meridian"},
         "ev-01", 2, 10, ValidityInterval{2, 5}, std::nullopt},
        {"fact-02", "ent-kora", "birth_year", TypedLiteral{"integer", "1994"},
         "ev-02", -1, 11, std::nullopt, std::nullopt},
        {"fact-03", "ent-meridian", "located_in", EntityReference{"ent-accra"},
         "ev-03", 0, 2, ValidityInterval{0, std::nullopt}, std::nullopt}
    };
    if (reverse_order) {
        for (auto it = facts.rbegin(); it != facts.rend(); ++it) world.add_fact(*it);
    } else {
        for (const auto& fact : facts) world.add_fact(fact);
    }

    EventRecord event{
        "event-01", "employment_started",
        {{"person", EntityReference{"ent-kora"}},
         {"year", TypedLiteral{"integer", "2020"}}},
        3, 12, "ev-01", std::nullopt
    };
    if (reverse_order) std::reverse(event.attributes.begin(), event.attributes.end());
    world.add_event(event);
    world.validate();
    return world;
}

} // namespace

int main() {
    try {
        SyntheticWorld empty("empty-world", 0, "empty-v1");
        empty.validate();
        require(empty.fingerprint() == empty.fingerprint(), "empty world fingerprint is unstable");

        const auto ordered = make_world(false);
        const auto reordered = make_world(true);
        require(ordered.fingerprint() == reordered.fingerprint(),
                "canonical world fingerprint depends on record insertion or attribute order");
        require(ordered.entities().size() == 3 && ordered.facts().size() == 3 &&
                ordered.events().size() == 1 && ordered.evidence().size() == 3,
                "canonical record collections have unexpected sizes");

        const auto& interval = ordered.facts().front().validity;
        require(interval && interval->contains(2) && interval->contains(4) && !interval->contains(5),
                "half-open validity interval boundary is incorrect");
        require(ValidityInterval{-3, 0}.contains(-3) &&
                !ValidityInterval{-3, 0}.contains(0) &&
                ValidityInterval{4, std::nullopt}.contains(100),
                "negative or open-ended logical time interval is incorrect");

        auto changed = make_world(false);
        changed.add_evidence(evidence("ev-04"));
        changed.add_fact({"fact-04", "ent-kora", "height_cm", TypedLiteral{"integer", "172"},
                          "ev-04", 1, 13, std::nullopt, std::nullopt});
        require(changed.fingerprint() != ordered.fingerprint(),
                "world fingerprint ignored a semantically relevant fact");

        SyntheticWorld duplicate("duplicate-world", 1, "manual-v1");
        duplicate.add_entity({"same-id", "person", std::nullopt});
        require_invalid([&] { duplicate.add_evidence(evidence("same-id")); },
                        "global cross-kind duplicate record ID was accepted");

        SyntheticWorld dangling("dangling-world", 1, "manual-v1");
        dangling.add_entity({"person-1", "person", std::nullopt});
        dangling.add_evidence(evidence("evidence-1"));
        require_invalid([&] {
            dangling.add_fact({"fact-1", "missing-person", "knows", EntityReference{"person-1"},
                               "evidence-1", 0, 0, std::nullopt, std::nullopt});
        }, "fact with dangling subject was accepted");
        require_invalid([&] {
            dangling.add_fact({"fact-2", "person-1", "knows", EntityReference{"missing-person"},
                               "evidence-1", 0, 0, std::nullopt, std::nullopt});
        }, "fact with dangling entity object was accepted");
        require_invalid([&] {
            dangling.add_fact({"fact-3", "person-1", "knows", TypedLiteral{"", "x"},
                               "evidence-1", 0, 0, std::nullopt, std::nullopt});
        }, "typed literal with empty datatype was accepted");
        require_invalid([&] {
            dangling.add_fact({"fact-4", "person-1", "knows", TypedLiteral{"string", ""},
                               "evidence-1", 0, 0, std::nullopt, std::nullopt});
        }, "typed literal with empty lexical value was accepted");
        require_invalid([&] {
            dangling.add_fact({"fact-5", "person-1", "knows", EntityReference{"person-1"},
                               "missing-evidence", 0, 0, std::nullopt, std::nullopt});
        }, "fact with missing evidence was accepted");
        require_invalid([&] {
            dangling.add_fact({"fact-6", "person-1", "knows", EntityReference{"person-1"},
                               "evidence-1", 0, 0, ValidityInterval{4, 4}, std::nullopt});
        }, "zero-width validity interval was accepted");
        require_invalid([&] {
            dangling.add_fact({"fact-7", "person-1", "knows", EntityReference{"person-1"},
                               "evidence-1", 0, 0, ValidityInterval{5, 4}, std::nullopt});
        }, "negative-width validity interval was accepted");

        SyntheticWorld duplicate_attributes("duplicate-attributes", 1, "manual-v1");
        duplicate_attributes.add_entity({"person-1", "person", std::nullopt});
        duplicate_attributes.add_evidence(evidence("evidence-1"));
        require_invalid([&] {
            duplicate_attributes.add_event({"event-1", "meeting",
                {{"attendee", EntityReference{"person-1"}},
                 {"attendee", TypedLiteral{"string", "another"}}},
                1, 2, "evidence-1", std::nullopt});
        }, "duplicate event attribute names were accepted");

        SyntheticWorld revisions("revision-world", 9, "revision-fixture-v1");
        revisions.add_entity({"entity-1", "person", std::nullopt});
        revisions.add_entity({"entity-2", "organisation", std::nullopt});
        revisions.add_entity({"entity-3", "organisation", std::nullopt});
        revisions.add_evidence(evidence("evidence-1"));
        revisions.add_evidence(evidence("evidence-2", "source-b"));
        revisions.add_evidence(evidence("evidence-3", "source-c"));
        revisions.add_fact({"fact-original", "entity-1", "works_at", EntityReference{"entity-2"},
                            "evidence-1", 1, 2, std::nullopt, std::nullopt});
        revisions.add_fact({"fact-replacement", "entity-1", "works_at", EntityReference{"entity-3"},
                            "evidence-2", 3, 4, std::nullopt, std::string("fact-original")});
        revisions.add_revision({"revision-replace", RevisionTargetKind::Fact, "fact-original",
                                RevisionOperation::Replace, 5, 3, "evidence-2",
                                std::string("fact-replacement")});
        revisions.add_revision({"revision-retract", RevisionTargetKind::Fact, "fact-replacement",
                                RevisionOperation::Retract, 6, 6, "evidence-3", std::nullopt});
        revisions.add_revision({"revision-reinstate", RevisionTargetKind::Fact, "fact-replacement",
                                RevisionOperation::Reinstate, 7, 7, "evidence-2", std::nullopt});
        revisions.validate();
        require(revisions.facts().size() == 2 && revisions.revisions().size() == 3,
                "append-only revision history mutated or lost original facts");

        require_invalid([&] {
            revisions.add_revision({"revision-bad-replace", RevisionTargetKind::Fact, "fact-original",
                                    RevisionOperation::Replace, 8, 8, "evidence-2", std::nullopt});
        }, "replace revision without replacement record was accepted");
        require_invalid([&] {
            revisions.add_revision({"revision-bad-retract", RevisionTargetKind::Fact, "fact-original",
                                    RevisionOperation::Retract, 8, 8, "evidence-2",
                                    std::string("fact-replacement")});
        }, "retract revision with replacement record was accepted");
        require_invalid([&] {
            revisions.add_revision({"revision-time-reversal", RevisionTargetKind::Fact, "fact-original",
                                    RevisionOperation::Reinstate, 4, 4, "evidence-2", std::nullopt});
        }, "revision observation time reversal was accepted");

        SyntheticWorld event_revisions("event-revision-world", 4, "event-v1");
        event_revisions.add_entity({"entity-1", "person", std::nullopt});
        event_revisions.add_evidence(evidence("evidence-1"));
        event_revisions.add_evidence(evidence("evidence-2"));
        event_revisions.add_event({"event-old", "role_changed", {}, 1, 2, "evidence-1", std::nullopt});
        event_revisions.add_event({"event-new", "role_changed", {}, 1, 3, "evidence-2", std::string("event-old")});
        event_revisions.add_revision({"event-revision", RevisionTargetKind::Event, "event-old",
                                      RevisionOperation::Correct, 4, 1, "evidence-2",
                                      std::string("event-new")});
        event_revisions.validate();

        require_invalid([&] {
            SyntheticWorld unsupported("bad-schema", 1, "manual-v1", 99);
            (void)unsupported;
        }, "unsupported world schema version was accepted");

        std::cout << "ANA-0.6 shared world model contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
