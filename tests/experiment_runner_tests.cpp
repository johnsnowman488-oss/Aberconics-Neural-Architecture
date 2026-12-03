#include "ana_experiment.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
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
    explicit FixtureTasks(std::size_t declared = 2, std::size_t available = 2) : declared_(declared), available_(available) {
        items_ = {{"opaque-01", "{\"question\":\"first\"}"},
                  {"opaque-02", "{\"question\":\"second\"}"},
                  {"opaque-03", "{\"question\":\"third\"}"}};
    }
    std::size_t expected_examples() const noexcept override { return declared_; }
    bool next(ana::experiment::TaskInput& input) override {
        if (cursor_ >= available_ || cursor_ >= items_.size()) return false;
        input = items_[cursor_++];
        return true;
    }
private:
    std::size_t declared_;
    std::size_t available_;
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
                        ? "{\"fixture_pass\":true}" : "{\"fixture_pass\":false}"};
    }
};

class FailingEvaluator final : public ana::experiment::Evaluator {
public:
    ana::experiment::Evaluation evaluate(const std::string&,
                                          const ana::experiment::Prediction&) override {
        throw std::runtime_error("fixture evaluator failure");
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

ana::experiment::RunResult execute(const std::filesystem::path& path,
                                   ana::experiment::TaskProvider& tasks) {
    EchoArchitecture architecture;
    FixtureEvaluator evaluator;
    ana::experiment::JsonlArtifactSink sink(path);
    return ana::experiment::ExperimentRunner{}.run(
        make_config(path), make_context(), tasks, architecture, evaluator, sink);
}
}

int main(int argc, char** argv) {
    try {
        const std::filesystem::path root = argc > 1 ? argv[1] : "experiment-runner-test";
        std::filesystem::remove_all(root);
        FixtureTasks tasks_a;
        const auto first = execute(root / "first", tasks_a);
        require(first.status == ana::experiment::RunStatus::Completed, "tiny fixture run did not complete");
        require(first.examples_completed == 2, "tiny fixture output count mismatch");
        require(ana::experiment::run_status_name(first.status) == std::string("completed"),
                "completed lifecycle label mismatch");

        FixtureTasks tasks_b;
        const auto second = execute(root / "second", tasks_b);
        require(second.status == ana::experiment::RunStatus::Completed, "repeat fixture run failed");
        require(read_all(root / "first" / "predictions.jsonl") ==
                read_all(root / "second" / "predictions.jsonl"),
                "fixed fixture did not reproduce prediction records");
        require(read_all(root / "first" / "evaluations.jsonl") ==
                read_all(root / "second" / "evaluations.jsonl"),
                "fixed fixture did not reproduce evaluation records");

        FixtureTasks incomplete(2, 1);
        const auto failed = execute(root / "incomplete", incomplete);
        require(failed.status == ana::experiment::RunStatus::Failed,
                "incomplete task provider was not marked failed");
        require(failed.examples_completed == 1, "partial output was not retained");
        require(read_all(root / "incomplete" / "run_manifest.json").find("\"status\": \"failed\"") != std::string::npos,
                "incomplete run manifest did not retain failed status");

        FixtureTasks extra(2, 3);
        const auto extra_failed = execute(root / "extra", extra);
        require(extra_failed.status == ana::experiment::RunStatus::Failed,
                "unexpected extra task was not rejected");
        require(extra_failed.examples_completed == 2,
                "declared examples were not preserved before extra-task rejection");

        FixtureTasks evaluation_failure_tasks;
        EchoArchitecture evaluation_failure_architecture;
        FailingEvaluator failing_evaluator;
        ana::experiment::JsonlArtifactSink evaluation_failure_sink(root / "evaluation-failure");
        const auto evaluation_failure = ana::experiment::ExperimentRunner{}.run(
            make_config(root / "evaluation-failure"), make_context(), evaluation_failure_tasks,
            evaluation_failure_architecture, failing_evaluator, evaluation_failure_sink);
        require(evaluation_failure.status == ana::experiment::RunStatus::Failed,
                "evaluator exception was not marked failed");
        require(evaluation_failure.predictions_written == 1 &&
                evaluation_failure.evaluations_written == 0 &&
                evaluation_failure.examples_completed == 0,
                "prediction/evaluation partial counts are inconsistent");
        require(read_all(root / "evaluation-failure" / "predictions.jsonl").find("opaque-01") != std::string::npos,
                "prediction was lost after evaluator failure");
        require(read_all(root / "evaluation-failure" / "evaluations.jsonl").empty(),
                "failed evaluator unexpectedly emitted a score");

        FixtureTasks invalid_tasks;
        auto invalid_config = make_config(root / "invalid");
        invalid_config.expected_examples = 0;
        EchoArchitecture invalid_architecture;
        FixtureEvaluator invalid_evaluator;
        ana::experiment::JsonlArtifactSink invalid_sink(root / "invalid");
        const auto rejected = ana::experiment::ExperimentRunner{}.run(
            invalid_config, make_context(), invalid_tasks, invalid_architecture,
            invalid_evaluator, invalid_sink);
        require(rejected.status == ana::experiment::RunStatus::Failed,
                "invalid config was not rejected");

        std::cout << "WP-09 experiment runner smoke tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
