#include "ana_checkpoint.hpp"
#include "ana_orchestrator.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
ana::neural::SemanticAwareResidualMlp make_processor() {
    ana::neural::SemanticAwareResidualMlpParameters p;
    p.numeric.input_dim = 4;
    p.numeric.hidden_dim = 3;
    p.numeric.output_dim = 2;
    p.numeric.version = "semantic-runtime-fixed-v1";
    p.numeric.w1.assign(12, 0.0);
    p.numeric.b1.assign(3, 0.0);
    p.numeric.w2 = {0.7, -0.2, 0.3, -0.4, 0.8, 0.1};
    p.numeric.b2 = {0.0, 0.0};
    p.numeric.residual_projection.assign(8, 0.0);
    p.semantic_dim = 128;
    p.semantic_version = "runtime-sine-weights-v1";
    p.semantic_w1.resize(3 * p.semantic_dim);
    for (std::size_t h = 0; h < 3; ++h)
        for (std::size_t i = 0; i < p.semantic_dim; ++i)
            p.semantic_w1[h * p.semantic_dim + i] =
                std::sin(static_cast<double>((h + 1) * (i + 1)) * 0.017);
    p.semantic_residual_projection.assign(2 * p.semantic_dim, 0.0);
    return ana::neural::SemanticAwareResidualMlp(std::move(p));
}
}
int main() {
    try {
        ana::Config config{1, 1, 0.01, 0.2, ana::Mode::InputDriven};
        ana::Kernel kernel{{2.0}, {0.5}};
        ana::State state{{0.0}, {0.0}, 0.0};
        ana::temporal::SoeTemporalAdapter memory(config, kernel, state);
        ana::relational::RelationSchema schema;
        schema.inverses["parent_of"] = "child_of";
        ana::relational::Store store(schema);
        store.insert({"f-1", "alice", "parent_of", "bob", "ev-1", 0.5, 0.6, 10.0, std::nullopt});
        auto processor = make_processor();
        ana::runtime::LearningDisabledOrchestrator runtime(memory, store, processor, 1);
        const auto initial = runtime.checkpoint();
        ana::runtime::ExecutionContext context{"semantic-cycle", {{0.0}, 1.0, 1.0}, "semantic-cfg-v1", 13};
        ana::runtime::Observation observation{"semantic-observation", "semantic-source", {{0.0}, 1.0, 1.0}, {0.25}};
        ana::relational::RetrievalQuery query;
        query.subject = "alice";
        const auto first = runtime.process(context, observation, query);
        require(first.trace.semantic_projection.size() == 128,
                "orchestrator did not attach semantic projection");
        require(first.trace.semantic_projection_token_count > 0,
                "orchestrator omitted projection token diagnostics");
        require(first.trace.semantic_projection_collision_count <= first.trace.semantic_projection_token_count,
                "projection collision diagnostics are invalid");
        require(first.neural_output.representation.size() == 2,
                "semantic-aware runtime output dimension mismatch");
        const auto checkpoint = runtime.checkpoint();
        const auto serialized = ana::runtime::canonical_checkpoint(checkpoint);
        require(ana::runtime::canonical_checkpoint(ana::runtime::parse_checkpoint_json(serialized)) == serialized,
                "semantic-aware checkpoint typed import changed its trace/projection");
        require(serialized.find("runtime-sine-weights-v1") != std::string::npos,
                "checkpoint omitted semantic neural parameter version");
        require(serialized.find("\"semantic_projection\":[") != std::string::npos,
                "checkpoint omitted semantic projection vector");
        require(serialized.find("\"semantic_projection_token_count\":") != std::string::npos,
                "checkpoint omitted semantic projection diagnostics");
        require(serialized.find("\"semantic_projection_version\":\"ana-semantic-feature-hash-v1\"") != std::string::npos,
                "checkpoint omitted semantic projection algorithm version");
        runtime.restore(initial);
        const auto replay = runtime.process(context, observation, query);
        require(replay.neural_output.representation == first.neural_output.representation,
                "semantic-aware runtime replay output mismatch");
        require(ana::runtime::canonical_checkpoint(runtime.checkpoint()) == serialized,
                "semantic-aware runtime replay checkpoint mismatch");
        std::cout << "Semantic-aware runtime projection and replay passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
