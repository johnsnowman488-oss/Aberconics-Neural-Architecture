#include "ana_semantic.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace ana;
namespace { void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); } }

int main() {
    try {
        relational::RelationSchema schema;
        schema.inverses["parent_of"] = "child_of";
        schema.compositions[{"parent_of", "located_in"}] = "ancestor_location";
        schema.functional_predicates = {"born_in"};
        relational::Store left(schema), right(schema);
        left.insert({"r1", "alice", "parent_of", "bob", "ev-a", 1.0, 1.1, 8.0, std::nullopt});
        left.insert({"r2", "bob", "located_in", "accra", "ev-b", 2.0, 2.1, std::nullopt, std::nullopt});
        right.insert({"r1", "bob", "child_of", "alice", "ev-a", 1.0, 1.1, 8.0, std::nullopt});
        right.insert({"r2", "bob", "located_in", "accra", "ev-b", 2.0, 2.1, std::nullopt, std::nullopt});

        neural::SemanticRelationEncoder encoder(8);
        const auto a = encoder.encode(left.snapshot(), left.Retrieve(), "Ambiguous");
        const auto b = encoder.encode(right.snapshot(), right.Retrieve(), "Ambiguous");
        require(a.records.size() == 2 && b.records.size() == 2, "record count mismatch");
        require(a.records[0].subject != b.records[0].subject ||
                a.records[0].object != b.records[0].object, "direction/role change was lost");
        require(a.records[0].predicate != b.records[0].predicate, "predicate change was not encoded");
        require(a.records[0].evidence_id == "ev-a", "provenance was not encoded");
        require(a.records[0].valid_until_available && a.records[0].valid_until == 8.0,
                "validity endpoint was not encoded");
        require(!a.records[0].context_available, "missing context was falsely marked available");
        require(a.composition_rules.size() == 1 && a.inverse_rules.size() == 1,
                "schema operators were not represented");

        auto reordered = left.Retrieve();
        std::reverse(reordered.begin(), reordered.end());
        const auto canonical = encoder.encode(left.snapshot(), reordered, "Ambiguous");
        require(canonical.records[0].fact_id == a.records[0].fact_id &&
                canonical.records[1].fact_id == a.records[1].fact_id,
                "input ordering changed canonical record order");

        relational::Store revised;
        revised.insert({"old", "alice", "works_at", "lab-a", "source-1", 1, 1, std::nullopt, std::nullopt});
        revised.Revise("old", "lab-b", 2, 2.1, "new");
        const auto rev = encoder.encode(revised.snapshot(), revised.Retrieve(), "Unique");
        require(rev.records.size() == 2, "revision history not represented");
        const auto newer = std::find_if(rev.records.begin(), rev.records.end(),
            [](const auto& x) { return x.fact_id == "new"; });
        require(newer != rev.records.end() && newer->supersedes_available &&
                newer->supersedes == "old", "supersession lineage missing");

        neural::SemanticRelationEncoder bounded(1);
        const auto limited = bounded.encode(left.snapshot(), left.Retrieve(), "Ambiguous");
        require(limited.records.size() == 1 && limited.overflow && limited.overflow_count == 1 &&
                limited.total_count == 2, "bounded overflow was silent or incorrect");

        // Controlled A/B: the numerical count-summary is identical; the typed semantic
        // sidecar differs. The frozen reference MLP intentionally does not interpret it.
        neural::ResidualMlpParameters p;
        p.input_dim = 2; p.hidden_dim = 1; p.output_dim = 1; p.version = "fixed-ab-v1";
        p.w1 = {0, 0}; p.b1 = {0}; p.w2 = {0}; p.b2 = {0}; p.residual_projection = {1, 0};
        neural::ResidualMlp frozen(p);
        neural::NeuralInput input_a{{2.0, 2.0}, {1, 1}, a};
        neural::NeuralInput input_b{{2.0, 2.0}, {1, 1}, b};
        require(input_a.values == input_b.values, "A/B numeric summaries should be matched");
        require(input_a.semantic_relations.records[0].subject !=
                input_b.semantic_relations.records[0].subject,
                "semantic input failed to distinguish equal-count graphs");
        const neural::NeuralInput count_only{{2.0, 2.0}, {1, 1}, {}};
        require(frozen.process(count_only).representation == frozen.process(input_a).representation,
                "matched count-summary and semantic-sidecar outputs should remain equal for the count-only MLP");
        require(frozen.process(input_a).representation == frozen.process(input_b).representation,
                "frozen count-only MLP unexpectedly consumed typed semantic sidecar");

        std::ofstream report("ana_semantic_encoding_ab.csv");
        require(bool(report), "cannot open semantic A/B report");
        report << "variant,retrieved_count,encoded_count,overflow,first_subject,first_predicate,first_object,mlp_output\n";
        report << "A_count_summary,2,0,0,,,," << frozen.process(neural::NeuralInput{{2.0,2.0},{1,1},{}}).representation[0] << "\n";
        report << "B_semantic_sidecar,2," << a.records.size() << "," << a.overflow << ","
               << a.records[0].subject << "," << a.records[0].predicate << ","
               << a.records[0].object << "," << frozen.process(input_a).representation[0] << "\n";
        report.flush();
        require(bool(report), "semantic A/B report write failed");
        std::cout << "Semantic relational encoding contracts passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
