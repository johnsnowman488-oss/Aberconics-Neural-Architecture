#include "ana_hlg_relations.hpp"

#include <cassert>
#include <stdexcept>

int main() {
    using namespace ana::hlg;

    RelationSchema schema;
    schema.inverses = {{"parent_of", "child_of"}, {"child_of", "parent_of"}};
    schema.compositions = {{{"parent_of", "parent_of"}, "grandparent_of"}};
    schema.functional_predicates = {"lives_in"};

    RelationalGraph graph(schema);

    RelationSchema invalid_schema;
    invalid_schema.functional_predicates.insert("");
    bool invalid_schema_rejected = false;
    try { RelationalGraph invalid_graph(invalid_schema); }
    catch (const std::invalid_argument&) { invalid_schema_rejected = true; }
    assert(invalid_schema_rejected);
    const auto parent = graph.add("alice", "parent_of", "bob", 1.0,
                                  std::nullopt, "r1", {"evidence-1"});
    const auto child = graph.add("bob", "parent_of", "cara", 2.0,
                                 10.0, "r2", {"evidence-2"});
    assert(parent.event_id && *parent.event_id == "r1");
    assert(is_valid_at(child, 2.0));
    assert(!is_valid_at(child, 10.0));

    const auto composed = compose_relations(parent, child, schema);
    assert(composed.subject == "alice");
    assert(composed.predicate == "grandparent_of");
    assert(composed.object == "cara");
    assert(composed.evidence_ids.size() == 2);

    const auto inverse = reverse_relation(parent, schema);
    assert(inverse.subject == "bob" && inverse.object == "alice");
    assert(inverse.predicate == "child_of");

    graph.add("alice", "lives_in", "accra", 3.0, std::nullopt, "r3");
    graph.add("alice", "lives_in", "kumasi", 4.0, std::nullopt, "r4");
    assert(graph.find_contradictions(4.0).size() == 1);

    const auto revision = graph.revise("r3", "tema", 5.0, "r5", {"evidence-revision"});
    assert(revision.supersedes && *revision.supersedes == "r3");
    assert(graph.events().size() == 5);
    assert(graph.active_at(4.5).size() == 4);
    const auto after_revision = graph.active_at(5.5);
    assert(after_revision.size() == 4);
    assert(graph.find_contradictions(5.5).size() == 1);

    const auto view = graph.read_view(5.5);
    assert(view.events().size() == after_revision.size());

    bool duplicate_rejected = false;
    try { graph.add("x", "r", "y", 1.0, std::nullopt, "r1"); }
    catch (const std::invalid_argument&) { duplicate_rejected = true; }
    assert(duplicate_rejected);

    bool undeclared_composition_rejected = false;
    try { (void)compose_relations(parent, parent, RelationSchema{}); }
    catch (const std::invalid_argument&) { undeclared_composition_rejected = true; }
    assert(undeclared_composition_rejected);

    return 0;
}
