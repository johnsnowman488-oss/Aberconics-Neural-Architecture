#include "ana_semantic.hpp"
#include <algorithm>
#include <cmath>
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

        neural::SemanticFeatureProjector projector(128);
        const auto projection_a = projector.project(a);
        const auto projection_b = projector.project(b);
        require(projection_a.values.size() == 128 && projection_b.values.size() == 128,
                "semantic projection dimension mismatch");
        require(projection_a.values != projection_b.values,
                "semantic projection failed to distinguish equal-count relation graphs");
        // Isolate direction from predicate identity: same predicate, same record
        // count, same timestamps/provenance, but subject and object roles reversed.
        auto direction_variant = a;
        std::swap(direction_variant.records[0].subject, direction_variant.records[0].object);
        const auto direction_projection = projector.project(direction_variant);
        require(direction_projection.values != projection_a.values,
                "semantic projection lost subject/object direction");
        auto predicate_variant = a;
        predicate_variant.records[0].predicate += "_changed";
        const auto predicate_projection = projector.project(predicate_variant);
        require(predicate_projection.values != projection_a.values,
                "semantic projection ignored a predicate-only change");
        auto input_order_reversed = input_a;
        std::reverse(input_order_reversed.semantic_relations.records.begin(),
                     input_order_reversed.semantic_relations.records.end());
        const auto projection_reordered = projector.project(input_order_reversed.semantic_relations);
        require(projection_a.values == projection_reordered.values,
                "semantic projection depends on record ordering");
        auto temporal_variant = a;
        temporal_variant.records[0].event_time += 0.5;
        require(projector.project(temporal_variant).values != projection_a.values,
                "semantic projection ignored event-time changes");
        auto large_time_a = a;
        auto large_time_b = a;
        large_time_a.records[0].event_time = 1.0e12;
        large_time_b.records[0].event_time = 1.0e12 + 1.0;
        require(projector.project(large_time_a).values != projector.project(large_time_b).values,
                "semantic projection lost exact time distinction at large timestamps");

        neural::SemanticAwareResidualMlpParameters semantic_parameters;
        semantic_parameters.numeric = p;
        semantic_parameters.numeric.version = "fixed-semantic-ab-v1";
        semantic_parameters.numeric.w2 = {1.0};
        semantic_parameters.semantic_dim = 128;
        semantic_parameters.semantic_version = "fixture-sine-weights-v1";
        semantic_parameters.semantic_w1.resize(128);
        for (std::size_t i = 0; i < 128; ++i)
            semantic_parameters.semantic_w1[i] = std::sin(static_cast<double>(i + 1) * 0.31);
        semantic_parameters.semantic_residual_projection.assign(128, 0.0);
        neural::SemanticAwareResidualMlp semantic_mlp(semantic_parameters);
        input_a.semantic_projection = projection_a;
        input_b.semantic_projection = projection_b;
        const auto semantic_output_a = semantic_mlp.process(input_a);
        const auto semantic_output_b = semantic_mlp.process(input_b);
        require(semantic_output_a.representation != semantic_output_b.representation,
                "semantic-aware MLP output did not respond to changed relation semantics");
        auto direction_input = input_a;
        direction_input.semantic_relations = direction_variant;
        direction_input.semantic_projection = direction_projection;
        require(semantic_mlp.process(direction_input).representation != semantic_output_a.representation,
                "semantic-aware MLP output did not respond to subject/object reversal");
        auto predicate_input = input_a;
        predicate_input.semantic_relations = predicate_variant;
        predicate_input.semantic_projection = predicate_projection;
        require(semantic_mlp.process(predicate_input).representation != semantic_output_a.representation,
                "semantic-aware MLP output did not respond to predicate-only change");
        require(semantic_output_a.parameter_version.find("semantic-aware-fixed-projection-v1") != std::string::npos,
                "semantic-aware parameter version does not identify the projection");
        require(semantic_output_a.parameter_version.find("fixture-sine-weights-v1") != std::string::npos,
                "semantic-aware parameter version does not identify fixed semantic weights");
        bool missing_projection_rejected = false;
        try { semantic_mlp.process(count_only); }
        catch (const std::invalid_argument&) { missing_projection_rejected = true; }
        require(missing_projection_rejected, "semantic-aware MLP accepted a missing projection");

        double projection_distance_squared = 0.0;
        for (std::size_t i = 0; i < projection_a.values.size(); ++i) {
            const double d = projection_a.values[i] - projection_b.values[i];
            projection_distance_squared += d * d;
        }
        std::ofstream report("ana_semantic_encoding_ab.csv");
        require(bool(report), "cannot open semantic A/B report");
        report << "variant,retrieved_count,encoded_count,overflow,projection_tokens,projection_collisions,projection_distance_from_A,first_subject,first_predicate,first_object,mlp_output\n";
        report << "A_count_summary,2,0,0,0,0,0,,,," << frozen.process(count_only).representation[0] << "\n";
        report << "B_semantic_sidecar_count_only,2," << a.records.size() << "," << a.overflow << ","
               << projection_a.token_count << "," << projection_a.collision_count << ",0,"
               << a.records[0].subject << "," << a.records[0].predicate << ","
               << a.records[0].object << "," << frozen.process(input_a).representation[0] << "\n";
        report << "B_semantic_sidecar_alternative_graph,2," << b.records.size() << "," << b.overflow << ","
               << projection_b.token_count << "," << projection_b.collision_count << ","
               << std::sqrt(projection_distance_squared) << ","
               << b.records[0].subject << "," << b.records[0].predicate << ","
               << b.records[0].object << "," << frozen.process(input_b).representation[0] << "\n";
        report << "C_semantic_aware_projection,2," << a.records.size() << "," << a.overflow << ","
               << projection_a.token_count << "," << projection_a.collision_count << ",0,"
               << a.records[0].subject << "," << a.records[0].predicate << ","
               << a.records[0].object << "," << semantic_output_a.representation[0] << "\n";
        report << "C_semantic_aware_alternative_graph,2," << b.records.size() << "," << b.overflow << ","
               << projection_b.token_count << "," << projection_b.collision_count << ","
               << std::sqrt(projection_distance_squared) << ","
               << b.records[0].subject << "," << b.records[0].predicate << ","
               << b.records[0].object << "," << semantic_output_b.representation[0] << "\n";
        report.flush();
        require(bool(report), "semantic A/B report write failed");
        std::cout << "Semantic relational encoding contracts passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
