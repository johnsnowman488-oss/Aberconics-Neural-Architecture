#include "ana_experiment.hpp"

#include <iostream>
#include <string>
#include <vector>

namespace {
class TinyTasks final : public ana::experiment::TaskProvider {
public:
    std::size_t expected_examples() const noexcept override { return 1; }
    bool next(ana::experiment::TaskInput& input) override {
        if (emitted_) return false;
        emitted_ = true;
        input = {"fixture-0001", "{\\"query\\":\\"demonstrate runner lifecycle\\"}"};
        return true;
    }
private:
    bool emitted_ = false;
};
class SemanticAwareFixture final : public ana::experiment::ArchitectureAdapter {
public:
    ana::experiment::Prediction execute(const ana::experiment::TaskInput& input) override {
        // The fixture represents the accepted semantic-aware condition; WP-10
        // will replace this opaque payload with typed task/world adapters.
        return {input.instance_id, "ok", "{\\"fixed_weights\\":true,\\"semantic_projection_available\\":true}"};
    }
};
class FixtureEvaluator final : public ana::experiment::Evaluator {
public:
    ana::experiment::Evaluation evaluate(const std::string& id,
                                          const ana::experiment::Prediction&) override {
        return {id, "{\\"fixture_valid\\":true}"};
    }
};
}

int main(int argc, char** argv) {
    ana::experiment::ExperimentConfig config;
    config.run_id = "ana-06-wp09-smoke";
    config.output_directory = argc > 1 ? argv[1] : "ana-06-wp09-smoke";
    config.task_provider_id = "hand-authored-tiny-fixture-v1";
    config.architecture_condition_id = "semantic-aware-fixed-neural-v1";
    config.evaluator_id = "independent-fixture-evaluator-v1";
    config.seed = 1;
    config.expected_examples = 1;

    ana::experiment::RunContext context;
    context.source_revision = "working-tree";
    context.compiler_id = "C++17";
    context.compiler_version = "configured-toolchain";
    context.build_type = "configured-build";
    context.platform = "configured-platform";
    context.config_fingerprint = "wp09-smoke-config-v1";
    context.dataset_fingerprint = "wp09-hand-fixture-v1";
    context.seed = config.seed;

    TinyTasks tasks;
    SemanticAwareFixture architecture;
    FixtureEvaluator evaluator;
    const auto result = ana::experiment::ExperimentRunner{}.run(
        config, context, tasks, architecture, evaluator);
    std::cout << "run_status=" << ana::experiment::run_status_name(result.status)
              << " examples=" << result.examples_completed;
    if (!result.error.empty()) std::cout << " error=" << result.error;
    std::cout << '\n';
    return result.status == ana::experiment::RunStatus::Completed ? 0 : 1;
}
