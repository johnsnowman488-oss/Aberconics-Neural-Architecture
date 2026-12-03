#include "ana_experiment.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

class FixtureTasks final : public ana::experiment::TaskProvider {
public:
    explicit FixtureTasks(std::size_t declared = 2) : declared_(declared) {
        items_ = {{"opaque-01", "{\\"question\\":\\"first\\"}"},
                  {"opaque-02", "{\\"question\\":\\"second\\"}"}};
    }
    std::size_t expected_examples() const noexcept override { return declared_; }
    bool next(ana::experiment::TaskInput& input) override {
        if (cursor_ >= items_.size()) return false;
        input = items_[cursor_++];
        return true;
    }
private:
    std::size_t declared_;
    std::size_t cursor_ = 0;
    std::vector<ana::experiment::TaskInput> items_;
};

class EchoArchitecture final : public ana::experiment::ArchitectureAdapter {
public:
    ana::experiment::Prediction execute(const ana::experiment::TaskInput& input) override {
        return {input.instance_id, "ok", input.payload};
    }
};

class FixtureEvaluator final : public ana::experiment::Evaluator {
public:
    ana::experiment::Evaluation evaluate(const std::string& id,
                                          const ana::experiment::Prediction& prediction) override {
        return {id, prediction.payload.find("question") != std::string::npos
                        ? "{\\"fixture_pass\\":true}" : "{\\"fixture_pass\\":false}"};
    }
};

std::string read_all(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream out;
    out << in.rdbuf();
    return out.str();
}

ana::experiment::ExperimentConfig make_config(const std::filesystem::path& path) {
    ana::experiment::ExperimentConfig config;
    config.run_id = "wp09-smoke-001";
    config.output_directory = path.string();
    config.task_provider_id = "hand-authored-fixture-v1";
    config.architecture_condition_id = "semantic-aware-full-ana-fixed-v1";
    config.evaluator_id = "independent-fixture-evaluator-v1";
    config.seed = 17;
    config.expected_examples = 2;
    return config;
}

ana::experiment::RunContext make_context() {
    ana::experiment::RunContext context;
    context.source_revision = "test-source-sha";
    context.compiler_id = "test-compiler";
    context.compiler_version = "test-version";
    context.build_type = "test";
    context.platform = "test-platform";
    context.config_fingerprint = "test-config-fingerprint";
    context.dataset_fingerprint = "test-dataset-fingerprint";
    context.seed = 17;
    return context;
}
}

int main(int argc, char** argv) {
    try {
        const std::filesystem::path root = argc > 1 ? argv[1] : "experiment-runner-test";
        std::filesystem::remove_all(root);
        FixtureTasks tasks_a;
        EchoArchitecture architecture_a;
        FixtureEvaluator evaluator_a;
        const auto first = ana::experiment::ExperimentRunner{}.run(
            make_config(root / "first"), make_context(), tasks_a, architecture_a, evaluator_a);
        require(first.status == ana::experiment::RunStatus::Completed, "tiny fixture run did not complete");
        require(first.examples_completed == 2, "tiny fixture output count mismatch");
        require(ana::experiment::run_status_name(first.status) == std::string("completed"),
                "completed lifecycle label mismatch");

        FixtureTasks tasks_b;
        EchoArchitecture architecture_b;
        FixtureEvaluator evaluator_b;
        const auto second = ana::experiment::ExperimentRunner{}.run(
            make_config(root / "second"), make_context(), tasks_b, architecture_b, evaluator_b);
        require(second.status == ana::experiment::RunStatus::Completed, "repeat fixture run failed");
        require(read_all(root / "first" / "predictions.jsonl") ==
                read_all(root / "second" / "predictions.jsonl"),
                "fixed fixture did not reproduce prediction records");
        require(read_all(root / "first" / "evaluations.jsonl") ==
                read_all(root / "second" / "evaluations.jsonl"),
                "fixed fixture did not reproduce evaluation records");

        FixtureTasks incomplete(3);
        EchoArchitecture architecture_c;
        FixtureEvaluator evaluator_c;
        const auto failed = ana::experiment::ExperimentRunner{}.run(
            make_config(root / "incomplete"), make_context(), incomplete, architecture_c, evaluator_c);
        require(failed.status == ana::experiment::RunStatus::Failed,
                "incomplete task provider was not marked failed");
        require(failed.examples_completed == 2, "partial output was not retained");
        require(read_all(root / "incomplete" / "run_manifest.json").find("\\"status\\": \\"failed\\"") != std::string::npos,
                "incomplete run manifest did not retain failed status");

        auto invalid = make_config(root / "invalid");
        invalid.expected_examples = 0;
        FixtureTasks tasks_d;
        EchoArchitecture architecture_d;
        FixtureEvaluator evaluator_d;
        const auto rejected = ana::experiment::ExperimentRunner{}.run(
            invalid, make_context(), tasks_d, architecture_d, evaluator_d);
        require(rejected.status == ana::experiment::RunStatus::Failed,
                "invalid config was not rejected");

        std::cout << "WP-09 experiment runner smoke tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
