#pragma once

#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ana::detail {

struct JsonValue {
    enum class Type { Null, Boolean, Number, String, Object, Array };
    Type type = Type::Null;
    std::string scalar;
    std::map<std::string, JsonValue> object;
    std::vector<JsonValue> array;

    const JsonValue& at(const std::string& key) const {
        if (type != Type::Object) throw std::invalid_argument("JSON value is not an object");
        const auto found = object.find(key);
        if (found == object.end()) throw std::invalid_argument("missing JSON field: " + key);
        return found->second;
    }
    const JsonValue* find(const std::string& key) const noexcept {
        if (type != Type::Object) return nullptr;
        const auto found = object.find(key);
        return found == object.end() ? nullptr : &found->second;
    }
    std::string string() const {
        if (type != Type::String) throw std::invalid_argument("JSON value is not a string");
        return scalar;
    }
    std::uint64_t u64() const {
        if (type != Type::Number || scalar.empty() || scalar[0] == '-' ||
            scalar.find_first_not_of("0123456789") != std::string::npos)
            throw std::invalid_argument("JSON value is not an unsigned integer");
        try {
            std::size_t used = 0;
            const auto value = std::stoull(scalar, &used);
            if (used != scalar.size()) throw std::invalid_argument("malformed JSON integer");
            return static_cast<std::uint64_t>(value);
        } catch (const std::out_of_range&) {
            throw std::invalid_argument("JSON integer is out of range");
        }
    }
    bool boolean() const {
        if (type != Type::Boolean) throw std::invalid_argument("JSON value is not boolean");
        return scalar == "true";
    }
    bool is_null() const noexcept { return type == Type::Null; }
};

class JsonValueParser {
public:
    explicit JsonValueParser(const std::string& input) : input_(input) {}
    JsonValue parse() {
        auto value = parse_value();
        whitespace();
        if (position_ != input_.size()) fail("trailing data");
        return value;
    }
private:
    [[noreturn]] void fail(const char* what) const {
        throw std::invalid_argument(std::string("invalid journal JSON: ") + what);
    }
    void whitespace() {
        while (position_ < input_.size() &&
               (input_[position_] == ' ' || input_[position_] == '\t' ||
                input_[position_] == '\r' || input_[position_] == '\n')) ++position_;
    }
    bool consume(char c) {
        whitespace();
        if (position_ < input_.size() && input_[position_] == c) {
            ++position_;
            return true;
        }
        return false;
    }
    void expect(char c) {
        if (!consume(c)) fail("unexpected token");
    }
    JsonValue parse_value() {
        whitespace();
        if (position_ >= input_.size()) fail("unexpected end");
        const char c = input_[position_];
        if (c == '"') {
            JsonValue value; value.type = JsonValue::Type::String; value.scalar = parse_string(); return value;
        }
        if (c == '{') return parse_object();
        if (c == '[') return parse_array();
        if (c == 't') return parse_literal("true", JsonValue::Type::Boolean);
        if (c == 'f') return parse_literal("false", JsonValue::Type::Boolean);
        if (c == 'n') return parse_literal("null", JsonValue::Type::Null);
        if (c == '-' || (c >= '0' && c <= '9')) return parse_number();
        fail("unexpected value");
    }
    JsonValue parse_literal(const char* literal, JsonValue::Type type) {
        const std::string value(literal);
        if (input_.compare(position_, value.size(), value) != 0) fail("invalid literal");
        position_ += value.size();
        JsonValue out; out.type = type; out.scalar = value; return out;
    }
    static void append_utf8(std::string& out, std::uint32_t cp) {
        if (cp <= 0x7f) out.push_back(static_cast<char>(cp));
        else if (cp <= 0x7ff) {
            out.push_back(static_cast<char>(0xc0u | (cp >> 6u)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3fu)));
        } else if (cp <= 0xffff) {
            out.push_back(static_cast<char>(0xe0u | (cp >> 12u)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6u) & 0x3fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3fu)));
        } else {
            out.push_back(static_cast<char>(0xf0u | (cp >> 18u)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 12u) & 0x3fu)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6u) & 0x3fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3fu)));
        }
    }
    std::uint32_t unicode_unit() {
        if (position_ + 4 > input_.size()) fail("truncated unicode escape");
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = input_[position_++]; value <<= 4u;
            if (c >= '0' && c <= '9') value |= static_cast<std::uint32_t>(c - '0');
            else if (c >= 'a' && c <= 'f') value |= static_cast<std::uint32_t>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') value |= static_cast<std::uint32_t>(c - 'A' + 10);
            else fail("invalid unicode escape");
        }
        return value;
    }
    std::string parse_string() {
        expect('"');
        std::string out;
        while (position_ < input_.size()) {
            const auto c = static_cast<unsigned char>(input_[position_++]);
            if (c == '"') return out;
            if (c < 0x20) fail("unescaped control character");
            if (c != '\\') { out.push_back(static_cast<char>(c)); continue; }
            if (position_ >= input_.size()) fail("truncated escape");
            const char e = input_[position_++];
            switch (e) {
            case '"': out.push_back('"'); break;
            case '\\': out.push_back('\\'); break;
            case '/': out.push_back('/'); break;
            case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break;
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            case 'u': {
                std::uint32_t cp = unicode_unit();
                if (cp >= 0xd800u && cp <= 0xdbffu) {
                    if (position_ + 2 > input_.size() || input_[position_] != '\\' || input_[position_ + 1] != 'u')
                        fail("unpaired high surrogate");
                    position_ += 2;
                    const auto low = unicode_unit();
                    if (low < 0xdc00u || low > 0xdfffu) fail("invalid low surrogate");
                    cp = 0x10000u + ((cp - 0xd800u) << 10u) + (low - 0xdc00u);
                } else if (cp >= 0xdc00u && cp <= 0xdfffu) fail("unpaired low surrogate");
                append_utf8(out, cp); break;
            }
            default: fail("invalid string escape");
            }
        }
        fail("unterminated string");
    }
    JsonValue parse_number() {
        const auto start = position_;
        if (input_[position_] == '-') ++position_;
        if (position_ >= input_.size()) fail("truncated number");
        if (input_[position_] == '0') {
            ++position_;
            if (position_ < input_.size() && input_[position_] >= '0' && input_[position_] <= '9')
                fail("leading zero");
        } else {
            if (input_[position_] < '1' || input_[position_] > '9') fail("malformed number");
            while (position_ < input_.size() && input_[position_] >= '0' && input_[position_] <= '9') ++position_;
        }
        if (position_ < input_.size() && input_[position_] == '.') {
            ++position_;
            const auto fraction = position_;
            while (position_ < input_.size() && input_[position_] >= '0' && input_[position_] <= '9') ++position_;
            if (fraction == position_) fail("empty fraction");
        }
        if (position_ < input_.size() && (input_[position_] == 'e' || input_[position_] == 'E')) {
            ++position_;
            if (position_ < input_.size() && (input_[position_] == '+' || input_[position_] == '-')) ++position_;
            const auto exponent = position_;
            while (position_ < input_.size() && input_[position_] >= '0' && input_[position_] <= '9') ++position_;
            if (exponent == position_) fail("empty exponent");
        }
        JsonValue out; out.type = JsonValue::Type::Number; out.scalar = input_.substr(start, position_ - start); return out;
    }
    JsonValue parse_object() {
        expect('{'); JsonValue out; out.type = JsonValue::Type::Object;
        if (consume('}')) return out;
        do {
            whitespace();
            if (position_ >= input_.size() || input_[position_] != '"') fail("object key is not a string");
            const auto key = parse_string();
            expect(':');
            auto value = parse_value();
            if (!out.object.emplace(key, std::move(value)).second) fail("duplicate object key");
        } while (consume(','));
        expect('}'); return out;
    }
    JsonValue parse_array() {
        expect('['); JsonValue out; out.type = JsonValue::Type::Array;
        if (consume(']')) return out;
        do { out.array.push_back(parse_value()); } while (consume(','));
        expect(']'); return out;
    }
    const std::string& input_;
    std::size_t position_ = 0;
};

inline JsonValue parse_json_value(const std::string& input) {
    return JsonValueParser(input).parse();
}

} // namespace ana::detail
