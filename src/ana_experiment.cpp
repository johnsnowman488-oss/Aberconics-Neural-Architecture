#include "ana_experiment.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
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

RunResult ExperimentRunner::run(const ExperimentConfig& config,
                                const RunContext& context,
                                TaskProvider& tasks,
                                ArchitectureAdapter& architecture,
                                Evaluator& evaluator) const {
    RunResult result;
    const std::filesystem::path output(config.output_directory);
    try {
        config.validate();
        if (tasks.expected_examples() != config.expected_examples)
            throw std::invalid_argument("task provider count does not match experiment config");
        if (context.seed != config.seed)
            throw std::invalid_argument("run context seed does not match experiment config");
        result.status = RunStatus::Validated;
        std::filesystem::create_directories(output);
        std::ofstream predictions(output / "predictions.jsonl", std::ios::binary | std::ios::trunc);
        std::ofstream evaluations(output / "evaluations.jsonl", std::ios::binary | std::ios::trunc);
        if (!predictions || !evaluations) throw std::runtime_error("cannot open per-example artifact streams");

        result.status = RunStatus::Running;
        write_manifest(output / "run_manifest.json", config, context, result);

        TaskInput input;
        while (result.examples_completed < config.expected_examples) {
            if (!tasks.next(input)) throw std::runtime_error("task provider ended before expected example count");
            if (input.instance_id.empty()) throw std::runtime_error("task provider emitted empty instance_id");

            const auto inference_start = Clock::now();
            Prediction prediction = architecture.execute(input);
            const auto inference_end = Clock::now();
            result.inference_nanoseconds += elapsed_ns(inference_start, inference_end);
            if (prediction.instance_id != input.instance_id)
                throw std::runtime_error("architecture prediction instance_id mismatch");
            if (prediction.status.empty()) throw std::runtime_error("architecture prediction status is empty");

            const auto evaluation_start = Clock::now();
            Evaluation evaluation = evaluator.evaluate(input.instance_id, prediction);
            const auto evaluation_end = Clock::now();
            result.evaluation_nanoseconds += elapsed_ns(evaluation_start, evaluation_end);
            if (evaluation.instance_id != input.instance_id)
                throw std::runtime_error("evaluator result instance_id mismatch");

            const auto serialization_start = Clock::now();
            predictions << "{\"instance_id\":" << json_quote(prediction.instance_id)
                        << ",\"status\":" << json_quote(prediction.status)
                        << ",\"payload\":" << json_quote(prediction.payload) << "}\n";
            evaluations << "{\"instance_id\":" << json_quote(evaluation.instance_id)
                        << ",\"payload\":" << json_quote(evaluation.payload) << "}\n";
            predictions.flush();
            evaluations.flush();
            if (!predictions || !evaluations) throw std::runtime_error("failed writing per-example artifact");
            ++result.examples_completed;
            result.serialization_nanoseconds += elapsed_ns(serialization_start, Clock::now());
        }

        if (tasks.next(input)) throw std::runtime_error("task provider emitted more examples than declared");
        predictions.close();
        evaluations.close();
        if (!predictions || !evaluations) throw std::runtime_error("failed closing per-example artifact streams");
        result.status = RunStatus::Completed;
        write_manifest(output / "run_manifest.json", config, context, result);
    } catch (const std::exception& error) {
        result.status = RunStatus::Failed;
        result.error = error.what();
        try {
            if (!output.empty()) {
                std::filesystem::create_directories(output);
                write_manifest(output / "run_manifest.json", config, context, result);
            }
        } catch (...) {
            // Preserve the primary run failure; callers still receive it.
        }
    } catch (...) {
        result.status = RunStatus::Failed;
        result.error = "non-standard exception";
        try {
            if (!output.empty()) {
                std::filesystem::create_directories(output);
                write_manifest(output / "run_manifest.json", config, context, result);
            }
        } catch (...) {
        }
    }
    return result;
}

} // namespace ana::experiment
