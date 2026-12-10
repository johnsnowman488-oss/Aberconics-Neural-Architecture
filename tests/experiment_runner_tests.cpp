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

class FailingArchitecture final : public ana::experiment::ArchitectureAdapter {
public:
    ana::experiment::Prediction execute(const ana::experiment::TaskInput&) override {
        throw std::runtime_error("fixture architecture failure");
    }
};

class FailingPredictionSink final : public ana::experiment::ArtifactSink {
public:
    explicit FailingPredictionSink(const std::filesystem::path& path) : sink_(path) {}
    void begin(const ana::experiment::ExperimentConfig& c, const ana::experiment::RunContext& x) override {
        sink_.begin(c, x);
    }
    void write_prediction(const ana::experiment::Prediction&) override {
        throw std::runtime_error("fixture artifact sink failure");
    }
    void write_evaluation(const ana::experiment::Evaluation& e) override { sink_.write_evaluation(e); }
    void write_continuation(const std::string& metadata) override { sink_.write_continuation(metadata); }
    void finish(const ana::experiment::ExperimentConfig& c, const ana::experiment::RunContext& x,
                const ana::experiment::RunResult& r) override { sink_.finish(c, x, r); }
private:
    ana::experiment::JsonlArtifactSink sink_;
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

ana::experiment::RunContext make_context(const ana::experiment::ExperimentConfig& config) {
    ana::experiment::RunContext context;
    context.source_revision = "test-source-sha";
    context.compiler_id = "test-compiler";
    context.compiler_version = "test-version";
    context.cmake_version = "test-cmake";
    context.build_type = "test";
    context.platform = "test-platform";
    context.config_fingerprint = config.fingerprint();
    context.dataset_fingerprint = "test-dataset-fingerprint";
    context.seed = 17;
    return context;
}

ana::experiment::RunResult execute(const std::filesystem::path& path,
                                   ana::experiment::TaskProvider& tasks) {
    EchoArchitecture architecture;
    FixtureEvaluator evaluator;
    const auto config = make_config(path);
    ana::experiment::JsonlArtifactSink sink(path);
    return ana::experiment::ExperimentRunner{}.run(
        config, make_context(config), tasks, architecture, evaluator, sink);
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
        const auto evaluation_failure_config = make_config(root / "evaluation-failure");
        const auto evaluation_failure = ana::experiment::ExperimentRunner{}.run(
            evaluation_failure_config, make_context(evaluation_failure_config), evaluation_failure_tasks,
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
            invalid_config, make_context(make_config(root / "invalid")), invalid_tasks, invalid_architecture,
            invalid_evaluator, invalid_sink);
        require(rejected.status == ana::experiment::RunStatus::Failed,
                "invalid config was not rejected");

        const auto mismatch_config = make_config(root / "fingerprint-mismatch");
        auto mismatch_context = make_context(mismatch_config);
        mismatch_context.config_fingerprint = "deliberately-wrong";
        FixtureTasks mismatch_tasks;
        EchoArchitecture mismatch_architecture;
        FixtureEvaluator mismatch_evaluator;
        ana::experiment::JsonlArtifactSink mismatch_sink(root / "fingerprint-mismatch");
        const auto mismatch = ana::experiment::ExperimentRunner{}.run(
            mismatch_config, mismatch_context, mismatch_tasks, mismatch_architecture,
            mismatch_evaluator, mismatch_sink);
        require(mismatch.status == ana::experiment::RunStatus::Failed &&
                mismatch.error.find("fingerprint") != std::string::npos,
                "mismatched run/config fingerprint was not rejected");
        const auto provenance_config = make_config(root / "unknown-provenance");
        auto unknown_provenance = make_context(provenance_config);
        unknown_provenance.compiler_id = "unknown";
        FixtureTasks provenance_tasks;
        EchoArchitecture provenance_architecture;
        FixtureEvaluator provenance_evaluator;
        ana::experiment::JsonlArtifactSink provenance_sink(root / "unknown-provenance");
        const auto provenance_failure = ana::experiment::ExperimentRunner{}.run(
            provenance_config, unknown_provenance, provenance_tasks, provenance_architecture,
            provenance_evaluator, provenance_sink);
        require(provenance_failure.status == ana::experiment::RunStatus::Failed &&
                provenance_failure.error.find("provenance") != std::string::npos,
                "unknown build provenance was accepted");

        require(first.wall_nanoseconds > 0 &&
                read_all(root / "first" / "run_manifest.json").find("\"process_peak_rss_bytes\"") != std::string::npos,
                "full-cycle wall and peak-memory measurements were not captured");

        FixtureTasks architecture_failure_tasks;
        FailingArchitecture failing_architecture;
        FixtureEvaluator architecture_failure_evaluator;
        ana::experiment::JsonlArtifactSink architecture_failure_sink(root / "architecture-failure");
        const auto architecture_failure_config = make_config(root / "architecture-failure");
        const auto architecture_failure = ana::experiment::ExperimentRunner{}.run(
            architecture_failure_config, make_context(architecture_failure_config), architecture_failure_tasks,
            failing_architecture, architecture_failure_evaluator, architecture_failure_sink);
        require(architecture_failure.status == ana::experiment::RunStatus::Failed &&
                architecture_failure.predictions_written == 0,
                "architecture exception was not recorded as failed");

        FixtureTasks sink_failure_tasks;
        EchoArchitecture sink_failure_architecture;
        FixtureEvaluator sink_failure_evaluator;
        FailingPredictionSink sink_failure_sink(root / "sink-failure");
        const auto sink_failure_config = make_config(root / "sink-failure");
        const auto sink_failure = ana::experiment::ExperimentRunner{}.run(
            sink_failure_config, make_context(sink_failure_config), sink_failure_tasks,
            sink_failure_architecture, sink_failure_evaluator, sink_failure_sink);
        require(sink_failure.status == ana::experiment::RunStatus::Failed &&
                sink_failure.predictions_written == 0,
                "artifact sink exception was not recorded as failed");

        // Strict versioned JSON config rejects unknown, duplicate and missing fields.
        const auto config_file = root / "runner.json";
        const auto write_config = [&](bool include_unknown, bool duplicate_seed) {
            std::ofstream out(config_file, std::ios::trunc);
            out << R"({"schema_version":1,"run_id":"config-loaded","output_directory":")"
                << (root / "from-config").string()
                << R"(","task_provider_id":"fixture","architecture_condition_id":"semantic-aware-fixed","evaluator_id":"fixture-evaluator","seed":17,"expected_examples":2)";
            if (duplicate_seed) out << R"(,"seed":18)";
            if (include_unknown) out << R"(,"unexpected_field":true)";
            out << "}";
        };
        write_config(false, false);
        const auto loaded = ana::experiment::load_config_file(config_file);
        require(loaded.run_id == "config-loaded" && loaded.expected_examples == 2,
                "external JSON config values were not loaded");
        {
            std::ofstream out(config_file, std::ios::trunc);
            out << R"({"schema_version":1,"run_id":"ana-\uD83D\uDE80","output_directory":")"
                << (root / "unicode").string()
                << R"(","task_provider_id":"fixture","architecture_condition_id":"semantic-aware-fixed","evaluator_id":"fixture-evaluator","seed":17,"expected_examples":2})";
        }
        const auto unicode_loaded = ana::experiment::load_config_file(config_file);
        require(unicode_loaded.run_id == std::string("ana-") + "\xF0\x9F\x9A\x80",
                "JSON supplementary Unicode escape was not decoded correctly");
        {
            std::ofstream out(config_file, std::ios::trunc);
            out << R"({"schema_version":1,"run_id":"bad-\uD800","output_directory":")"
                << (root / "bad-unicode").string()
                << R"(","task_provider_id":"fixture","architecture_condition_id":"semantic-aware-fixed","evaluator_id":"fixture-evaluator","seed":17,"expected_examples":2})";
        }
        bool invalid_unicode_rejected = false;
        try { (void)ana::experiment::load_config_file(config_file); }
        catch (const std::invalid_argument&) { invalid_unicode_rejected = true; }
        require(invalid_unicode_rejected, "unpaired JSON Unicode surrogate was not rejected");
        {
            std::ofstream out(config_file, std::ios::binary | std::ios::trunc);
            out << R"({"schema_version":1,"run_id":"bad-)";
            out.put(static_cast<char>(0xc0));
            out.put(static_cast<char>(0xaf));
            out << R"(","output_directory":")" << (root / "bad-utf8").string()
                << R"(","task_provider_id":"fixture","architecture_condition_id":"semantic-aware-fixed","evaluator_id":"fixture-evaluator","seed":17,"expected_examples":2})";
        }
        bool invalid_utf8_rejected = false;
        try { (void)ana::experiment::load_config_file(config_file); }
        catch (const std::invalid_argument&) { invalid_utf8_rejected = true; }
        require(invalid_utf8_rejected, "invalid UTF-8 JSON string was not rejected");
        write_config(true, false);
        bool unknown_rejected = false;
        try { (void)ana::experiment::load_config_file(config_file); }
        catch (const std::invalid_argument&) { unknown_rejected = true; }
        require(unknown_rejected, "unknown JSON config field was not rejected");
        write_config(false, true);
        bool duplicate_rejected = false;
        try { (void)ana::experiment::load_config_file(config_file); }
        catch (const std::invalid_argument&) { duplicate_rejected = true; }
        require(duplicate_rejected, "duplicate JSON config field was not rejected");
        const auto incomplete_config = root / "incomplete-runner.json";
        { std::ofstream out(incomplete_config); out << R"({"schema_version":1})"; }
        bool missing_rejected = false;
        try { (void)ana::experiment::load_config_file(incomplete_config); }
        catch (const std::invalid_argument&) { missing_rejected = true; }
        require(missing_rejected, "missing JSON config fields were not rejected");

        FixtureTasks interrupted_tasks;
        EchoArchitecture interrupted_architecture;
        FixtureEvaluator interrupted_evaluator;
        ana::experiment::JsonlArtifactSink interrupted_sink(root / "interrupted");
        int interrupt_checks = 0;
        const auto interrupted_config = make_config(root / "interrupted");
        const auto interrupted = ana::experiment::ExperimentRunner{}.run(
            interrupted_config, make_context(interrupted_config), interrupted_tasks,
            interrupted_architecture, interrupted_evaluator, interrupted_sink,
            [&interrupt_checks]() { return ++interrupt_checks > 1; });
        require(interrupted.status == ana::experiment::RunStatus::Interrupted &&
                interrupted.examples_completed == 1 && interrupted.predictions_written == 1 &&
                interrupted.evaluations_written == 1,
                "interrupted run did not preserve completed example boundary");
        require(read_all(root / "interrupted" / "run_manifest.json").find("\"status\": \"interrupted\"") != std::string::npos,
                "interrupted status was not persisted");
        FixtureTasks replay_tasks;
        const auto replay = execute(root / "interrupted", replay_tasks);
        require(replay.status == ana::experiment::RunStatus::Failed,
                "existing run directory was silently overwritten");

        auto fingerprint_config = make_config(root / "fingerprint");
        const auto fingerprint_a = fingerprint_config.fingerprint();
        require(fingerprint_a == fingerprint_config.fingerprint() && fingerprint_a.size() == 16,
                "config fingerprint is not stable");
        auto same_settings_different_run = make_config(root / "different-output");
        same_settings_different_run.run_id = "different-run-id";
        require(fingerprint_a == same_settings_different_run.fingerprint(),
                "run identity/output path incorrectly changed the configuration fingerprint");
        ++fingerprint_config.seed;
        require(fingerprint_a != fingerprint_config.fingerprint(),
                "config fingerprint did not change when a run setting changed");
        const auto captured = ana::experiment::RunContext::capture(
            make_config(root / "captured"), "dataset-sha");
        require(!captured.source_revision.empty() && captured.source_revision != "unknown" &&
                !captured.compiler_id.empty() && !captured.compiler_version.empty() &&
                !captured.cmake_version.empty() && !captured.build_type.empty() && !captured.platform.empty(),
                "automatic build metadata capture is incomplete");

        std::cout << "WP-09 experiment runner smoke tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
