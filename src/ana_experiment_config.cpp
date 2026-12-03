#include "ana_experiment.hpp"

#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

namespace ana::experiment {
namespace {
class JsonConfigReader {
public:
    explicit JsonConfigReader(std::string input) : input_(std::move(input)) {}
    void whitespace() {
        while (position_ < input_.size() &&
               (input_[position_] == ' ' || input_[position_] == '\t' ||
                input_[position_] == '\r' || input_[position_] == '\n')) ++position_;
    }
    bool consume(char expected) {
        whitespace();
        if (position_ < input_.size() && input_[position_] == expected) {
            ++position_;
            return true;
        }
        return false;
    }
    void expect(char expected) {
        if (!consume(expected)) throw std::invalid_argument(std::string("expected JSON token '") + expected + "'");
    }
    bool done() {
        whitespace();
        return position_ == input_.size();
    }
    std::string string() {
        expect('"');
        std::string result;
        while (position_ < input_.size()) {
            const unsigned char ch = static_cast<unsigned char>(input_[position_++]);
            if (ch == '"') {
                if (!valid_utf8(result)) throw std::invalid_argument("invalid UTF-8 in JSON string");
                return result;
            }
            if (ch < 0x20) throw std::invalid_argument("unescaped control byte in JSON string");
            if (ch != '\\') {
                result.push_back(static_cast<char>(ch));
                continue;
            }
            if (position_ >= input_.size()) throw std::invalid_argument("truncated JSON escape");
            const char escaped = input_[position_++];
            switch (escaped) {
            case '"': result.push_back('"'); break;
            case '\\': result.push_back('\\'); break;
            case '/': result.push_back('/'); break;
            case 'b': result.push_back('\b'); break;
            case 'f': result.push_back('\f'); break;
            case 'n': result.push_back('\n'); break;
            case 'r': result.push_back('\r'); break;
            case 't': result.push_back('\t'); break;
            case 'u': append_unicode(result, escaped_unicode()); break;
            default: throw std::invalid_argument("invalid JSON string escape");
            }
        }
        throw std::invalid_argument("unterminated JSON string");
    }
    std::uint64_t unsigned_integer() {
        whitespace();
        const auto start = position_;
        if (position_ >= input_.size() || input_[position_] < '0' || input_[position_] > '9')
            throw std::invalid_argument("expected unsigned JSON integer");
        if (input_[position_] == '0') {
            ++position_;
            if (position_ < input_.size() && input_[position_] >= '0' && input_[position_] <= '9')
                throw std::invalid_argument("leading zero in JSON integer");
        } else {
            while (position_ < input_.size() && input_[position_] >= '0' && input_[position_] <= '9')
                ++position_;
        }
        return static_cast<std::uint64_t>(std::stoull(input_.substr(start, position_ - start)));
    }
private:
    static bool valid_utf8(const std::string& value) {
        std::size_t i = 0;
        const auto continuation = [&value](std::size_t index) {
            return index < value.size() &&
                (static_cast<unsigned char>(value[index]) & 0xc0u) == 0x80u;
        };
        while (i < value.size()) {
            const unsigned char first = static_cast<unsigned char>(value[i]);
            if (first <= 0x7fu) { ++i; continue; }
            if (first >= 0xc2u && first <= 0xdfu) {
                if (!continuation(i + 1)) return false;
                i += 2; continue;
            }
            if (first >= 0xe0u && first <= 0xefu) {
                if (i + 2 >= value.size() || !continuation(i + 2)) return false;
                const unsigned char second = static_cast<unsigned char>(value[i + 1]);
                if ((first == 0xe0u && (second < 0xa0u || second > 0xbfu)) ||
                    (first == 0xedu && (second < 0x80u || second > 0x9fu)) ||
                    (first != 0xe0u && first != 0xedu && (second < 0x80u || second > 0xbfu)))
                    return false;
                i += 3; continue;
            }
            if (first >= 0xf0u && first <= 0xf4u) {
                if (i + 3 >= value.size() || !continuation(i + 2) || !continuation(i + 3))
                    return false;
                const unsigned char second = static_cast<unsigned char>(value[i + 1]);
                if ((first == 0xf0u && (second < 0x90u || second > 0xbfu)) ||
                    (first == 0xf4u && (second < 0x80u || second > 0x8fu)) ||
                    (first != 0xf0u && first != 0xf4u && (second < 0x80u || second > 0xbfu)))
                    return false;
                i += 4; continue;
            }
            return false;
        }
        return true;
    }
    unsigned escaped_unicode() {
        const unsigned first = unicode_unit();
        if (first >= 0xd800 && first <= 0xdbff) {
            if (position_ + 2 > input_.size() || input_[position_] != '\\' || input_[position_ + 1] != 'u')
                throw std::invalid_argument("JSON high surrogate requires a paired escape");
            position_ += 2;
            const unsigned second = unicode_unit();
            if (second < 0xdc00 || second > 0xdfff)
                throw std::invalid_argument("invalid JSON low surrogate");
            return 0x10000u + ((first - 0xd800u) << 10u) + (second - 0xdc00u);
        }
        if (first >= 0xdc00 && first <= 0xdfff)
            throw std::invalid_argument("unpaired JSON low surrogate");
        return first;
    }
    unsigned unicode_unit() {
        if (position_ + 4 > input_.size()) throw std::invalid_argument("truncated JSON unicode escape");
        unsigned value = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = input_[position_++];
            value <<= 4u;
            if (c >= '0' && c <= '9') value |= static_cast<unsigned>(c - '0');
            else if (c >= 'a' && c <= 'f') value |= static_cast<unsigned>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') value |= static_cast<unsigned>(c - 'A' + 10);
            else throw std::invalid_argument("invalid JSON unicode escape");
        }
        return value;
    }
    static void append_unicode(std::string& output, unsigned codepoint) {
        if (codepoint <= 0x7f) output.push_back(static_cast<char>(codepoint));
        else if (codepoint <= 0x7ff) {
            output.push_back(static_cast<char>(0xc0 | (codepoint >> 6)));
            output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
        } else if (codepoint <= 0xffff) {
            output.push_back(static_cast<char>(0xe0 | (codepoint >> 12)));
            output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
            output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
        } else {
            output.push_back(static_cast<char>(0xf0 | (codepoint >> 18)));
            output.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3f)));
            output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
            output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
        }
    }
    std::string input_;
    std::size_t position_ = 0;
};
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
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("cannot open experiment config: " + path.string());
    const std::string source((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    JsonConfigReader reader(source);
    ExperimentConfig config;
    std::set<std::string> seen;
    reader.expect('{');
    if (!reader.consume('}')) {
        do {
            const auto key = reader.string();
            if (!seen.insert(key).second) throw std::invalid_argument("duplicate experiment config key: " + key);
            reader.expect(':');
            if (key == "schema_version") {
                const auto value = reader.unsigned_integer();
                if (value > UINT32_MAX) throw std::invalid_argument("schema_version is out of range");
                config.schema_version = static_cast<std::uint32_t>(value);
            } else if (key == "run_id") config.run_id = reader.string();
            else if (key == "output_directory") config.output_directory = reader.string();
            else if (key == "task_provider_id") config.task_provider_id = reader.string();
            else if (key == "architecture_condition_id") config.architecture_condition_id = reader.string();
            else if (key == "evaluator_id") config.evaluator_id = reader.string();
            else if (key == "seed") config.seed = reader.unsigned_integer();
            else if (key == "expected_examples") {
                const auto value = reader.unsigned_integer();
                if (value > static_cast<std::uint64_t>(static_cast<std::size_t>(-1)))
                    throw std::invalid_argument("expected_examples is out of range");
                config.expected_examples = static_cast<std::size_t>(value);
            } else throw std::invalid_argument("unknown experiment config key: " + key);
        } while (reader.consume(','));
        reader.expect('}');
    }
    if (!reader.done()) throw std::invalid_argument("trailing data after experiment config JSON");
    static const char* required[] = {"schema_version", "run_id", "output_directory",
        "task_provider_id", "architecture_condition_id", "evaluator_id", "seed", "expected_examples"};
    for (const auto* key : required)
        if (seen.count(key) == 0) throw std::invalid_argument(std::string("missing experiment config key: ") + key);
    config.validate();
    return config;
}
} // namespace ana::experiment
