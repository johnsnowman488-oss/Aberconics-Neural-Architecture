#include "ana_experiment.hpp"

#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <utility>

namespace ana::experiment {
namespace {

using Clock = std::chrono::steady_clock;

std::uint64_t elapsed_ns(Clock::time_point start, Clock::time_point end) {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
}

std::string json_quote(const std::string& value) {
    std::string out;
    out.reserve(value.size() + 2);
    out.push_back('"');
    for (const unsigned char c : value) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                static const char hex[] = "0123456789abcdef";
                out += "\\u00";
                out.push_back(hex[(c >> 4) & 0x0f]);
                out.push_back(hex[c & 0x0f]);
            } else {
                out.push_back(static_cast<char>(c));
            }
        }
    }
    out.push_back('"');
    return out;
}

void require_nonempty(const std::string& value, const char* field) {
    if (value.empty()) throw std::invalid_argument(std::string("experiment config missing ") + field);
}

void write_manifest(const std::filesystem::path& path,
                    const ExperimentConfig& config,
                    const RunContext& context,
                    const RunResult& result) {
    const auto temporary = path.string() + ".tmp";
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        if (!out) throw std::runtime_error("cannot open run manifest");
        out << "{\n"
            << "  \"schema_version\": " << config.schema_version << ",\n"
            << "  \"run_id\": " << json_quote(config.run_id) << ",\n"
            << "  \"status\": " << json_quote(run_status_name(result.status)) << ",\n"
            << "  \"source_revision\": " << json_quote(context.source_revision) << ",\n"
            << "  \"compiler_id\": " << json_quote(context.compiler_id) << ",\n"
            << "  \"compiler_version\": " << json_quote(context.compiler_version) << ",\n"
            << "  \"build_type\": " << json_quote(context.build_type) << ",\n"
            << "  \"platform\": " << json_quote(context.platform) << ",\n"
            << "  \"seed\": " << config.seed << ",\n"
            << "  \"config_fingerprint\": " << json_quote(context.config_fingerprint) << ",\n"
            << "  \"dataset_fingerprint\": " << json_quote(context.dataset_fingerprint) << ",\n"
            << "  \"task_provider\": " << json_quote(config.task_provider_id) << ",\n"
            << "  \"architecture_condition\": " << json_quote(config.architecture_condition_id) << ",\n"
            << "  \"evaluator\": " << json_quote(config.evaluator_id) << ",\n"
            << "  \"expected_examples\": " << config.expected_examples << ",\n"
            << "  \"examples_completed\": " << result.examples_completed << ",\n"
            << "  \"predictions_written\": " << result.predictions_written << ",\n"
            << "  \"evaluations_written\": " << result.evaluations_written << ",\n"
            << "  \"generation_nanoseconds\": " << result.generation_nanoseconds << ",\n"
            << "  \"setup_nanoseconds\": " << result.setup_nanoseconds << ",\n"
            << "  \"inference_nanoseconds\": " << result.inference_nanoseconds << ",\n"
            << "  \"evaluation_nanoseconds\": " << result.evaluation_nanoseconds << ",\n"
            << "  \"serialization_nanoseconds\": " << result.serialization_nanoseconds << ",\n"
            << "  \"error\": " << json_quote(result.error) << "\n"
            << "}\n";
        out.flush();
        if (!out) throw std::runtime_error("failed writing run manifest");
    }
    std::error_code ec;
    std::filesystem::rename(temporary, path, ec);
    if (ec) {
        std::filesystem::remove(path, ec);
        ec.clear();
        std::filesystem::rename(temporary, path, ec);
        if (ec) throw std::runtime_error("cannot atomically replace run manifest: " + ec.message());
    }
}

} // namespace

const char* run_status_name(RunStatus status) noexcept {
    switch (status) {
    case RunStatus::Created: return "created";
    case RunStatus::Validated: return "validated";
    case RunStatus::Running: return "running";
    case RunStatus::Completed: return "completed";
    case RunStatus::Failed: return "failed";
    case RunStatus::Interrupted: return "interrupted";
    }
    return "unknown";
}

void ExperimentConfig::validate() const {
    if (schema_version != 1) throw std::invalid_argument("unsupported experiment config schema_version");
    require_nonempty(run_id, "run_id");
    require_nonempty(output_directory, "output_directory");
    require_nonempty(task_provider_id, "task_provider_id");
    require_nonempty(architecture_condition_id, "architecture_condition_id");
    require_nonempty(evaluator_id, "evaluator_id");
    if (expected_examples == 0) throw std::invalid_argument("expected_examples must be greater than zero");
}

JsonlArtifactSink::JsonlArtifactSink(std::filesystem::path output_directory)
    : output_directory_(std::move(output_directory)) {}

JsonlArtifactSink::~JsonlArtifactSink() {
    if (predictions_.is_open()) predictions_.close();
    if (evaluations_.is_open()) evaluations_.close();
}

void JsonlArtifactSink::begin(const ExperimentConfig& config, const RunContext& context) {
    if (output_directory_.lexically_normal() != std::filesystem::path(config.output_directory).lexically_normal())
        throw std::invalid_argument("artifact sink directory does not match experiment config");
    std::filesystem::create_directories(output_directory_);
    predictions_.open(output_directory_ / "predictions.jsonl", std::ios::binary | std::ios::trunc);
    evaluations_.open(output_directory_ / "evaluations.jsonl", std::ios::binary | std::ios::trunc);
    if (!predictions_ || !evaluations_)
        throw std::runtime_error("cannot open per-example artifact streams");
    started_ = true;
    RunResult initial;
    initial.status = RunStatus::Running;
    write_manifest(output_directory_ / "run_manifest.json", config, context, initial);
}

void JsonlArtifactSink::write_prediction(const Prediction& prediction) {
    if (!started_) throw std::logic_error("artifact sink has not begun");
    predictions_ << "{\"instance_id\":" << json_quote(prediction.instance_id)
                 << ",\"status\":" << json_quote(prediction.status)
                 << ",\"payload\":" << json_quote(prediction.payload) << "}\n";
    predictions_.flush();
    if (!predictions_) throw std::runtime_error("failed writing prediction artifact");
}

void JsonlArtifactSink::write_evaluation(const Evaluation& evaluation) {
    if (!started_) throw std::logic_error("artifact sink has not begun");
    evaluations_ << "{\"instance_id\":" << json_quote(evaluation.instance_id)
                 << ",\"payload\":" << json_quote(evaluation.payload) << "}\n";
    evaluations_.flush();
    if (!evaluations_) throw std::runtime_error("failed writing evaluation artifact");
}

void JsonlArtifactSink::finish(const ExperimentConfig& config,
                               const RunContext& context,
                               const RunResult& result) {
    if (predictions_.is_open()) predictions_.close();
    if (evaluations_.is_open()) evaluations_.close();
    if (started_) write_manifest(output_directory_ / "run_manifest.json", config, context, result);
}

RunResult ExperimentRunner::run(const ExperimentConfig& config,
                                const RunContext& context,
                                TaskProvider& tasks,
                                ArchitectureAdapter& architecture,
                                Evaluator& evaluator,
                                ArtifactSink& artifacts) const {
    RunResult result;
    bool sink_started = false;
    try {
        const auto setup_start = Clock::now();
        config.validate();
        if (tasks.expected_examples() != config.expected_examples)
            throw std::invalid_argument("task provider count does not match experiment config");
        if (context.seed != config.seed)
            throw std::invalid_argument("run context seed does not match experiment config");
        result.status = RunStatus::Validated;
        artifacts.begin(config, context);
        sink_started = true;
        result.status = RunStatus::Running;
        result.setup_nanoseconds = elapsed_ns(setup_start, Clock::now());

        TaskInput input;
        while (result.examples_completed < config.expected_examples) {
            const auto generation_start = Clock::now();
            const bool available = tasks.next(input);
            result.generation_nanoseconds += elapsed_ns(generation_start, Clock::now());
            if (!available) throw std::runtime_error("task provider ended before expected example count");
            if (input.instance_id.empty()) throw std::runtime_error("task provider emitted empty instance_id");

            const auto inference_start = Clock::now();
            Prediction prediction = architecture.execute(input);
            result.inference_nanoseconds += elapsed_ns(inference_start, Clock::now());
            if (prediction.instance_id != input.instance_id)
                throw std::runtime_error("architecture prediction instance_id mismatch");
            if (prediction.status.empty()) throw std::runtime_error("architecture prediction status is empty");

            const auto prediction_serialization_start = Clock::now();
            artifacts.write_prediction(prediction);
            ++result.predictions_written;
            result.serialization_nanoseconds += elapsed_ns(prediction_serialization_start, Clock::now());

            const auto evaluation_start = Clock::now();
            Evaluation evaluation = evaluator.evaluate(input.instance_id, prediction);
            result.evaluation_nanoseconds += elapsed_ns(evaluation_start, Clock::now());
            if (evaluation.instance_id != input.instance_id)
                throw std::runtime_error("evaluator result instance_id mismatch");

            const auto evaluation_serialization_start = Clock::now();
            artifacts.write_evaluation(evaluation);
            ++result.evaluations_written;
            ++result.examples_completed;
            result.serialization_nanoseconds += elapsed_ns(evaluation_serialization_start, Clock::now());
        }

        const auto overflow_check_start = Clock::now();
        const bool extra = tasks.next(input);
        result.generation_nanoseconds += elapsed_ns(overflow_check_start, Clock::now());
        if (extra) throw std::runtime_error("task provider emitted more examples than declared");

        result.status = RunStatus::Completed;
        artifacts.finish(config, context, result);
    } catch (const std::exception& error) {
        result.status = RunStatus::Failed;
        result.error = error.what();
        if (sink_started) {
            try { artifacts.finish(config, context, result); } catch (...) {}
        }
    } catch (...) {
        result.status = RunStatus::Failed;
        result.error = "non-standard exception";
        if (sink_started) {
            try { artifacts.finish(config, context, result); } catch (...) {}
        }
    }
    return result;
}

} // namespace ana::experiment
