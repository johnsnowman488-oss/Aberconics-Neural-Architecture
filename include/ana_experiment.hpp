#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>

namespace ana::experiment {

enum class RunStatus { Created, Validated, Running, Completed, Failed, Interrupted };
const char* run_status_name(RunStatus status) noexcept;

struct ExperimentConfig {
    std::uint32_t schema_version = 1;
    std::string run_id;
    std::string output_directory;
    std::string task_provider_id;
    std::string architecture_condition_id;
    std::string evaluator_id;
    std::uint64_t seed = 0;
    std::size_t expected_examples = 0;
    void validate() const;
    // Stable FNV-1a reproducibility fingerprint; not a cryptographic digest.
    std::string fingerprint() const;
};

// Strict dependency-free version-1 JSON loader for the flat runner bootstrap schema.
// Unknown, duplicate, missing and malformed fields are rejected; artifact import is WP-13.
ExperimentConfig load_config_file(const std::filesystem::path& path);

struct RunContext {
    std::string source_revision;
    std::string compiler_id;
    std::string compiler_version;
    std::string cmake_version;
    std::string build_type;
    std::string platform;
    std::string config_fingerprint;
    std::string dataset_fingerprint;
    std::uint64_t seed = 0;
    static RunContext capture(std::uint64_t seed,
                              std::string config_fingerprint,
                              std::string dataset_fingerprint);
    static RunContext capture(const ExperimentConfig& config,
                              std::string dataset_fingerprint);
};

struct TaskInput {
    std::string instance_id;
    // Opaque architecture-facing payload. The runner never adds evaluator data.
    std::string payload;
};
struct Prediction {
    std::string instance_id;
    std::string status = "ok";
    std::string payload;
};
struct Evaluation {
    std::string instance_id;
    std::string payload;
};

class TaskProvider {
public:
    virtual ~TaskProvider() = default;
    virtual std::size_t expected_examples() const noexcept = 0;
    virtual bool next(TaskInput& input) = 0;
};
class ArchitectureAdapter {
public:
    virtual ~ArchitectureAdapter() = default;
    virtual Prediction execute(const TaskInput& input) = 0;
};
class Evaluator {
public:
    virtual ~Evaluator() = default;
    virtual Evaluation evaluate(const std::string& instance_id,
                                const Prediction& prediction) = 0;
};

struct RunResult {
    RunStatus status = RunStatus::Created;
    std::size_t examples_completed = 0;
    std::size_t predictions_written = 0;
    std::size_t evaluations_written = 0;
    std::string error;
    std::uint64_t generation_nanoseconds = 0;
    std::uint64_t setup_nanoseconds = 0;
    std::uint64_t inference_nanoseconds = 0;
    std::uint64_t evaluation_nanoseconds = 0;
    std::uint64_t serialization_nanoseconds = 0;
    std::uint64_t wall_nanoseconds = 0;
    std::uint64_t process_cpu_nanoseconds = 0;
    // Process-lifetime RSS high-water mark (not isolated per-run); zero means unavailable.
    std::uint64_t process_peak_rss_bytes = 0;
};

class ArtifactSink {
public:
    virtual ~ArtifactSink() = default;
    virtual void begin(const ExperimentConfig& config, const RunContext& context) = 0;
    virtual void write_prediction(const Prediction& prediction) = 0;
    virtual void write_evaluation(const Evaluation& evaluation) = 0;
    virtual void finish(const ExperimentConfig& config,
                        const RunContext& context,
                        const RunResult& result) = 0;
};

class JsonlArtifactSink final : public ArtifactSink {
public:
    explicit JsonlArtifactSink(std::filesystem::path output_directory);
    ~JsonlArtifactSink() override;
    void begin(const ExperimentConfig& config, const RunContext& context) override;
    void write_prediction(const Prediction& prediction) override;
    void write_evaluation(const Evaluation& evaluation) override;
    void finish(const ExperimentConfig& config,
                const RunContext& context,
                const RunResult& result) override;
private:
    std::filesystem::path output_directory_;
    std::ofstream predictions_;
    std::ofstream evaluations_;
    bool started_ = false;
};

class ExperimentRunner {
public:
    // Interruption is observed only between examples. Interrupted runs preserve
    // completed records and are terminal; automatic resume is deliberately unsupported.
    RunResult run(const ExperimentConfig& config,
                  const RunContext& context,
                  TaskProvider& tasks,
                  ArchitectureAdapter& architecture,
                  Evaluator& evaluator,
                  ArtifactSink& artifacts,
                  const std::function<bool()>& should_interrupt = {}) const;
};

} // namespace ana::experiment
