#include "ana_semantic.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
using namespace ana;
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

double distance(const std::vector<double>& a, const std::vector<double>& b) {
    require(a.size() == b.size(), "distance dimension mismatch");
    long double sum = 0.0L;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const long double d = static_cast<long double>(a[i]) - b[i];
        sum += d * d;
    }
    return std::sqrt(static_cast<double>(sum));
}

std::uint64_t mix64(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

double signed_weight(std::uint64_t key) {
    const std::uint64_t bits = mix64(key) >> 11;
    const double unit = static_cast<double>(bits) / 9007199254740992.0;
    return 2.0 * unit - 1.0;
}

neural::SemanticAwareResidualMlp make_processor(std::size_t dimension, std::uint32_t seed) {
    neural::SemanticAwareResidualMlpParameters p;
    constexpr std::size_t hidden = 16;
    p.numeric.input_dim = 2;
    p.numeric.hidden_dim = hidden;
    p.numeric.output_dim = 1;
    p.numeric.version = "srp01-fixed-numeric-v1";
    p.numeric.w1.assign(hidden * 2, 0.0);
    p.numeric.b1.assign(hidden, 0.0);
    p.numeric.w2.resize(hidden);
    p.numeric.b2 = {0.0};
    p.numeric.residual_projection.assign(2, 0.0);
    p.semantic_dim = dimension;
    p.semantic_version = "srp01-deterministic-probe-seed-" + std::to_string(seed);
    p.semantic_w1.resize(hidden * dimension);
    // Seeded splitmix-style fixed weights provide independent deterministic
    // projections across hidden units without a platform-specific RNG.
    for (std::size_t h = 0; h < hidden; ++h) {
        p.numeric.w2[h] = signed_weight(static_cast<std::uint64_t>(seed) * 0x100000001b3ULL + h + 17ULL)
                          / std::sqrt(static_cast<double>(hidden));
        for (std::size_t i = 0; i < dimension; ++i) {
            const std::uint64_t key = static_cast<std::uint64_t>(seed) * 0x9e3779b97f4a7c15ULL +
                static_cast<std::uint64_t>(h) * 0xbf58476d1ce4e5b9ULL + i;
            p.semantic_w1[h * dimension + i] = 0.08 * signed_weight(key);
        }
    }
    p.semantic_residual_projection.assign(dimension, 0.0);
    return neural::SemanticAwareResidualMlp(std::move(p));
}

neural::NeuralInput make_input(const neural::SemanticRelationBatch& batch,
                               const neural::SemanticProjection& projection) {
    neural::NeuralInput input;
    input.values = {0.25, 2.0}; // identical observation/count-summary control
    input.available = {1, 1};
    input.semantic_relations = batch;
    input.semantic_projection = projection;
    return input;
}

std::size_t batch_payload_bytes(const neural::SemanticRelationBatch& b) {
    std::size_t bytes = sizeof(neural::SemanticRelationBatch) +
        b.records.capacity() * sizeof(neural::SemanticRelationRecord) +
        b.inverse_rules.capacity() * sizeof(std::pair<std::string, std::string>) +
        b.composition_rules.capacity() * sizeof(neural::SemanticRelationBatch::CompositionRule) +
        b.functional_predicates.capacity() * sizeof(std::string) +
        b.conflicts.capacity() * sizeof(std::pair<std::string, std::string>);
    auto add = [&bytes](const std::string& s) { bytes += s.capacity() + 1; };
    add(b.retrieval_status);
    for (const auto& r : b.records) {
        add(r.fact_id); add(r.subject); add(r.predicate); add(r.object);
        add(r.evidence_id); add(r.supersedes);
    }
    for (const auto& r : b.inverse_rules) { add(r.first); add(r.second); }
    for (const auto& r : b.composition_rules) {
        add(r.left_predicate); add(r.right_predicate); add(r.result_predicate);
    }
    for (const auto& s : b.functional_predicates) add(s);
    for (const auto& c : b.conflicts) { add(c.first); add(c.second); }
    return bytes;
}

neural::SemanticRelationBatch perturb(const neural::SemanticRelationBatch& source,
                                      const std::string& kind) {
    auto changed = source;
    require(!changed.records.empty(), "perturbation fixture has no relation");
    auto& r = changed.records.front();
    if (kind == "direction_only") std::swap(r.subject, r.object);
    else if (kind == "predicate_only") r.predicate += "_variant";
    else if (kind == "subject_only") r.subject += "_variant";
    else if (kind == "object_only") r.object += "_variant";
    else if (kind == "temporal_only") r.event_time += 0.375;
    else throw std::invalid_argument("unknown semantic perturbation");
    return changed;
}

void write_row(std::ofstream& out, const std::string& type, std::size_t dimension,
               std::uint32_t seed, const std::string& perturbation,
               std::size_t tokens, std::size_t collisions, double projection_distance,
               double output_delta, double baseline_ns, double projection_ns,
               double semantic_total_ns, std::size_t baseline_bytes,
               std::size_t semantic_bytes) {
    out << type << ',' << dimension << ',' << seed << ',' << perturbation << ','
        << tokens << ',' << collisions << ',' << projection_distance << ','
        << output_delta << ',' << baseline_ns << ',' << projection_ns << ','
        << semantic_total_ns << ',' << baseline_bytes << ',' << semantic_bytes << '\n';
}
}

int main(int argc, char** argv) {
    try {
        const std::string output_path = argc > 1 ? argv[1] : "ana_semantic_projection_experiment.csv";
        relational::RelationSchema schema;
        schema.inverses["parent_of"] = "child_of";
        schema.compositions[{"parent_of", "located_in"}] = "ancestor_location";
        schema.functional_predicates = {"born_in"};
        relational::Store store(schema);
        store.insert({"r1", "alice", "parent_of", "bob", "ev-a", 1.0, 1.1, 8.0, std::nullopt});
        store.insert({"r2", "bob", "located_in", "accra", "ev-b", 2.0, 2.1, std::nullopt, std::nullopt});
        neural::SemanticRelationEncoder encoder(16);
        const auto base = encoder.encode(store.snapshot(), store.Retrieve(), "Unique");
        require(base.records.size() == 2 && base.composition_rules.size() == 1,
                "multi-relation path fixture was not encoded");

        std::ofstream report(output_path);
        require(bool(report), "cannot open semantic projection experiment report");
        report << "experiment,dimension,seed,perturbation,token_count,collision_count,projection_l2,neural_output_abs_delta,baseline_ns_per_cycle,projection_ns_per_cycle,semantic_total_ns_per_cycle,baseline_payload_bytes,semantic_payload_bytes\n";

        const std::vector<std::size_t> dimensions{128, 256, 512};
        const std::vector<std::string> perturbations{
            "direction_only", "predicate_only", "subject_only", "object_only", "temporal_only"
        };
        const std::vector<std::uint32_t> seeds{1, 7, 19, 41, 97};

        // Identical count-only reference across all paired comparisons.
        neural::ResidualMlpParameters numeric;
        numeric.input_dim = 2; numeric.hidden_dim = 1; numeric.output_dim = 1;
        numeric.version = "srp01-count-only-control-v1";
        numeric.w1 = {0.0, 0.0}; numeric.b1 = {0.0}; numeric.w2 = {1.0};
        numeric.b2 = {0.0}; numeric.residual_projection = {0.0, 0.0};
        neural::ResidualMlp count_only(numeric);
        neural::NeuralInput count_input;
        count_input.values = {0.25, 2.0};
        count_input.available = {1, 1};
        volatile double checksum = 0.0;
        constexpr std::size_t iterations = 2500;
        for (int i = 0; i < 100; ++i) checksum += count_only.process(count_input).representation[0];
        const auto baseline_start = std::chrono::steady_clock::now();
        for (std::size_t i = 0; i < iterations; ++i)
            checksum += count_only.process(count_input).representation[0];
        const auto baseline_end = std::chrono::steady_clock::now();
        const double baseline_ns = std::chrono::duration<double, std::nano>(
            baseline_end - baseline_start).count() / static_cast<double>(iterations);
        const std::size_t baseline_bytes = sizeof(neural::NeuralInput) +
            count_input.values.capacity() * sizeof(double) +
            count_input.available.capacity() * sizeof(unsigned char);

        for (const auto dimension : dimensions) {
            neural::SemanticFeatureProjector projector(dimension);
            const auto reference_projection = projector.project(base);
            for (const auto seed : seeds) {
                auto processor = make_processor(dimension, seed);
                const auto reference_input = make_input(base, reference_projection);
                const auto reference_output = processor.process(reference_input).representation;
                for (const auto& kind : perturbations) {
                    const auto changed = perturb(base, kind);
                    const auto projected = projector.project(changed);
                    const auto changed_input = make_input(changed, projected);
                    const auto changed_output = processor.process(changed_input).representation;
                    const double projection_l2 = distance(reference_projection.values, projected.values);
                    const double output_delta = distance(reference_output, changed_output);
                    require(projection_l2 > 0.0, "semantic perturbation did not change projection");
                    require(output_delta > 1.0e-12, "fixed-weight seed was insensitive to a controlled perturbation");
                    write_row(report, "perturbation", dimension, seed, kind,
                              projected.token_count, projected.collision_count,
                              projection_l2, output_delta, baseline_ns, 0.0, 0.0,
                              baseline_bytes, 0);
                }
            }

            // Composition probe: a supplied two-edge path and a same-size broken
            // chain are both passed as explicit records. No fact is inferred or
            // written back to the authoritative relational Store.
            auto broken_path = base;
            broken_path.records[1].subject = "carol";
            require(base.records.size() == broken_path.records.size() &&
                    base.composition_rules.size() == broken_path.composition_rules.size(),
                    "composition control changed record or rule count");
            const auto path_projection = projector.project(base);
            const auto broken_projection = projector.project(broken_path);
            const double path_distance = distance(path_projection.values, broken_projection.values);
            require(path_distance > 0.0, "connected and disconnected path projections collapsed");
            for (const auto seed : seeds) {
                auto processor = make_processor(dimension, seed);
                const auto path_output = processor.process(make_input(base, path_projection)).representation;
                const auto broken_output = processor.process(make_input(broken_path, broken_projection)).representation;
                const double output_delta = distance(path_output, broken_output);
                require(output_delta > 1.0e-12, "composition/path probe did not influence neural representation");
                write_row(report, "composition_path", dimension, seed, "connected_vs_broken",
                          path_projection.token_count, path_projection.collision_count,
                          path_distance, output_delta, baseline_ns, 0.0, 0.0,
                          baseline_bytes, 0);
            }

            // Resource probe: baseline MLP vs projector + semantic-aware MLP.
            // Payload bytes are owned-capacity estimates, not process RSS.
            auto resource_processor = make_processor(dimension, 19);
            auto semantic_input = make_input(base, reference_projection);
            for (int i = 0; i < 100; ++i) {
                const auto projection = projector.project(base);
                semantic_input.semantic_projection = projection;
                checksum += resource_processor.process(semantic_input).representation[0];
            }
            const auto projection_start = std::chrono::steady_clock::now();
            for (std::size_t i = 0; i < iterations; ++i) {
                const auto projection = projector.project(base);
                checksum += projection.values[0];
            }
            const auto projection_end = std::chrono::steady_clock::now();
            const double projection_ns = std::chrono::duration<double, std::nano>(
                projection_end - projection_start).count() / static_cast<double>(iterations);

            const auto semantic_start = std::chrono::steady_clock::now();
            for (std::size_t i = 0; i < iterations; ++i) {
                semantic_input.semantic_projection = projector.project(base);
                checksum += resource_processor.process(semantic_input).representation[0];
            }
            const auto semantic_end = std::chrono::steady_clock::now();
            const double semantic_total_ns = std::chrono::duration<double, std::nano>(
                semantic_end - semantic_start).count() / static_cast<double>(iterations);
            const std::size_t semantic_bytes = sizeof(neural::NeuralInput) +
                semantic_input.values.capacity() * sizeof(double) +
                semantic_input.available.capacity() * sizeof(unsigned char) +
                batch_payload_bytes(base) +
                semantic_input.semantic_projection.values.capacity() * sizeof(double);
            write_row(report, "resource", dimension, 19, "count_only_vs_semantic",
                      reference_projection.token_count, reference_projection.collision_count,
                      0.0, 0.0, baseline_ns, projection_ns, semantic_total_ns,
                      baseline_bytes, semantic_bytes);
        }

        report.flush();
        require(bool(report), "semantic projection experiment report write failed");
        std::cout << "Semantic projection experiment passed; checksum="
                  << static_cast<double>(checksum) << '\n';
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
