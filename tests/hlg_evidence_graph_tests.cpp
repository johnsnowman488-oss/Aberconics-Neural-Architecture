#include "ana_hlg_context.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>

using namespace ana::world;
using namespace ana::hlg;

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
template <typename F>
void require_invalid(F&& fn, const char* message) {
    bool rejected = false;
    try { fn(); } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, message);
}

SyntheticWorld fixture() {
    SyntheticWorld world("hlg-world-01", 91, "wp17a-fixture-v1");
    world.add_entity({"person-1", "person", "Person"});
    world.add_entity({"org-1", "organisation", "Org"});
    world.add_evidence({"ev-1", "source-1", "fixture", "assertion one", "development-v1"});
    world.add_evidence({"ev-2", "source-2", "late fixture", "corrected assertion", "development-v1"});
    world.add_evidence({"ev-3", "source-3", "event fixture", "late event", "development-v1"});
    world.add_fact({"fact-1", "person-1", "works_at", EntityReference{"org-1"},
                    "ev-1", 2, 3, ValidityInterval{0, 5}, std::nullopt});
    world.add_fact({"fact-2", "person-1", "works_at", EntityReference{"org-1"},
                    "ev-2", 2, 12, ValidityInterval{5, 10}, std::string("fact-1")});
    world.add_event({"event-1", "joined", {{"person", EntityReference{"person-1"}}},
                     1, 9, "ev-3", std::nullopt});
    world.add_revision({"revision-1", RevisionTargetKind::Fact, "fact-1",
                        RevisionOperation::Correct, 13, 5, "ev-2", "fact-2"});
    world.validate();
    return world;
}
}

int main() {
    try {
        const auto world = fixture();
        const std::unordered_map<std::string, std::uint64_t> sequences{
            {"fact-1", 1}, {"fact-2", 4}, {"event-1", 5}, {"revision-1", 4}};
        EvidenceGraph graph(world, {{"ev-1", "development"}, {"ev-2", "development"}, {"ev-3", "audit"}}, sequences);

        require(graph.identity().world_id == "hlg-world-01" &&
                graph.identity().schema_version == SyntheticWorld::SchemaVersion &&
                graph.identity().fingerprint == world.fingerprint(),
                "world identity did not preserve canonical world fingerprint");
        require(graph.evidence_refs().size() == 3 &&
                graph.assertion_refs().size() == 3 &&
                graph.revision_refs().size() == 1,
                "canonical evidence/assertion/revision references missing");
        for (const auto& ref : graph.assertion_refs()) {
            require(ref.world.fingerprint == world.fingerprint(),
                    "assertion reference lost world fingerprint");
            require(!ref.evidence.access_class.empty(),
                    "trusted host access class was not carried through");
            require(!ref.content_digest.empty() && !ref.evidence.content_digest.empty(),
                    "deterministic record digest missing");
        }

        const auto early = graph.select({3, 4});
        require(early.size() == 1 && early.front().record_id == "fact-1",
                "as-of selection included late evidence or violated half-open validity");
        const auto corrected = graph.select({4, 6});
        require(corrected.size() == 1 && corrected.front().record_id == "fact-2",
                "half-open validity or late-arriving assertion selection is incorrect");
        const auto before_event = graph.select({4, 6});
        for (const auto& ref : before_event)
            require(ref.record_id != "event-1",
                    "future-observed event leaked into an earlier encounter view");

        require(graph.revisions_as_of(3).empty() && graph.revisions_as_of(4).size() == 1,
                "revision observation sequence was not applied independently");
        const auto visible_revision = graph.revisions_as_of(4).front();
        require(visible_revision.evidence.evidence_id == "ev-2" &&
                visible_revision.evidence.access_class == "development" &&
                !visible_revision.content_digest.empty(),
                "revision did not retain exact evidence identity, access class and digest");
        const auto audit_event = std::find_if(graph.assertion_refs().begin(), graph.assertion_refs().end(),
            [](const auto& ref) { return ref.record_id == "event-1"; });
        require(audit_event != graph.assertion_refs().end() && audit_event->evidence.access_class == "audit",
                "evidence-specific trusted access class was not preserved");

        const auto forward = graph.forward_lineage("fact-1");
        require(forward.size() == 2 &&
                forward[0] == LineageNode{"fact-2", false} &&
                forward[1] == LineageNode{"revision-1", true},
                "forward lineage is incomplete or non-deterministic");
        const auto reverse = graph.reverse_lineage("fact-2");
        require(reverse.size() == 2 &&
                reverse[0] == LineageNode{"fact-1", false} &&
                reverse[1] == LineageNode{"revision-1", true},
                "reverse lineage is incomplete or non-deterministic");
        require(graph.verify_lineage_index(), "forward/reverse lineage index is inconsistent");
        require_invalid([&] { (void)graph.forward_lineage("missing"); },
                        "unknown lineage node was accepted");

        require_invalid([&] {
            EvidenceGraph invalid(world, {{"ev-1", "development"}, {"ev-2", "development"}}, sequences);
        }, "missing trusted evidence access class was accepted");

        auto incomplete = sequences;
        incomplete.erase("event-1");
        require_invalid([&] { EvidenceGraph invalid(world, {{"ev-1", "development"}, {"ev-2", "development"}, {"ev-3", "audit"}}, incomplete); },
                        "missing trusted observation sequence was inferred");

        std::cout << "WP-17A evidence graph tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "WP-17A evidence graph test failure: " << error.what() << '\n';
        return 1;
    }
}
