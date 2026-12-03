#include "ana_experiment.hpp"

#include <fstream>
#include <set>
#include <stdexcept>
#include <string>

namespace ana::experiment {
namespace {
std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}
std::uint64_t parse_unsigned(const std::string& value, const char* key) {
    if (value.empty() || value.front() == '-') throw std::invalid_argument(std::string("invalid unsigned value for ") + key);
    std::size_t used = 0;
    const auto parsed = std::stoull(value, &used, 10);
    if (used != value.size()) throw std::invalid_argument(std::string("invalid numeric value for ") + key);
    return parsed;
}
}


std::string ExperimentConfig::fingerprint() const {
    validate();
    std::uint64_t hash = 14695981039346656037ull;
    const auto add = [&hash](const std::string& value) {
        for (const unsigned char byte : value) {
            hash ^= byte;
            hash *= 1099511628211ull;
        }
        hash ^= 0xffu;
        hash *= 1099511628211ull;
    };
    add(std::to_string(schema_version));
    add(run_id);
    add(output_directory);
    add(task_provider_id);
    add(architecture_condition_id);
    add(evaluator_id);
    add(std::to_string(seed));
    add(std::to_string(expected_examples));
    static const char digits[] = "0123456789abcdef";
    std::string result(16, '0');
    for (std::size_t i = 0; i < result.size(); ++i) {
        result[result.size() - 1 - i] = digits[hash & 0x0fu];
        hash >>= 4u;
    }
    return result;
}

ExperimentConfig load_config_file(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("cannot open experiment config: " + path.string());
    ExperimentConfig config;
    std::set<std::string> seen;
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        line = trim(line);
        if (line.empty() || line.front() == '#') continue;
        const auto separator = line.find('=');
        if (separator == std::string::npos)
            throw std::invalid_argument("config line " + std::to_string(line_number) + " is not key=value");
        const auto key = trim(line.substr(0, separator));
        const auto value = trim(line.substr(separator + 1));
        if (key.empty() || value.empty())
            throw std::invalid_argument("config line " + std::to_string(line_number) + " has empty key/value");
        if (!seen.insert(key).second) throw std::invalid_argument("duplicate experiment config key: " + key);
        if (key == "schema_version") {
            const auto parsed = parse_unsigned(value, "schema_version");
            if (parsed > UINT32_MAX) throw std::invalid_argument("schema_version is out of range");
            config.schema_version = static_cast<std::uint32_t>(parsed);
        } else if (key == "run_id") config.run_id = value;
        else if (key == "output_directory") config.output_directory = value;
        else if (key == "task_provider_id") config.task_provider_id = value;
        else if (key == "architecture_condition_id") config.architecture_condition_id = value;
        else if (key == "evaluator_id") config.evaluator_id = value;
        else if (key == "seed") config.seed = parse_unsigned(value, "seed");
        else if (key == "expected_examples") {
            const auto parsed = parse_unsigned(value, "expected_examples");
            if (parsed > static_cast<std::uint64_t>(static_cast<std::size_t>(-1)))
                throw std::invalid_argument("expected_examples is out of range");
            config.expected_examples = static_cast<std::size_t>(parsed);
        } else throw std::invalid_argument("unknown experiment config key: " + key);
    }
    static const char* required[] = {"schema_version", "run_id", "output_directory",
        "task_provider_id", "architecture_condition_id", "evaluator_id", "seed", "expected_examples"};
    for (const auto* key : required)
        if (seen.count(key) == 0) throw std::invalid_argument(std::string("missing experiment config key: ") + key);
    config.validate();
    return config;
}
} // namespace ana::experiment
