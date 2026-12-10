#include "ana_neural.hpp"
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace ana::neural {
namespace {
std::string json_quote(const std::string& value) {
    std::ostringstream out; out << '"';
    for (unsigned char c : value) {
        switch (c) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\b': out << "\\b"; break;
        case '\f': out << "\\f"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (c < 0x20) {
                const char* hex = "0123456789abcdef";
                out << "\\u00" << hex[(c >> 4) & 15] << hex[c & 15];
            } else out << static_cast<char>(c);
        }
    }
    out << '"'; return out.str();
}
std::string json_number(double value) {
    if (!std::isfinite(value)) throw std::invalid_argument("neural checkpoint contains non-finite value");
    std::ostringstream out; out.imbue(std::locale::classic());
    out << std::setprecision(std::numeric_limits<double>::max_digits10) << value;
    return out.str();
}
void json_vector(std::ostringstream& out, const std::vector<double>& values) {
    out << '[';
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) out << ',';
        out << json_number(values[i]);
    }
    out << ']';
}
void check_finite(const std::vector<double>& values, const char* name) {
    for (double x : values)
        if (!std::isfinite(x)) throw std::invalid_argument(std::string(name) + " contains non-finite value");
}
void check_size(const std::vector<double>& values, std::size_t expected, const char* name) {
    if (values.size() != expected) throw std::invalid_argument(std::string(name) + " has incorrect shape");
    check_finite(values, name);
}
ResidualMlpParameters combine_parameters(const SemanticAwareResidualMlpParameters& p) {
    if (p.semantic_dim <= 10)
        throw std::invalid_argument("semantic-aware MLP requires a projection dimension greater than ten");
    if (!p.numeric.input_dim || !p.numeric.hidden_dim || !p.numeric.output_dim)
        throw std::invalid_argument("semantic-aware MLP numeric dimensions must be positive");
    if (p.numeric.version.empty() || p.semantic_version.empty())
        throw std::invalid_argument("semantic-aware MLP requires numeric and semantic parameter versions");
    if (p.numeric.w1.size() != p.numeric.hidden_dim * p.numeric.input_dim ||
        p.numeric.residual_projection.size() != p.numeric.output_dim * p.numeric.input_dim)
        throw std::invalid_argument("semantic-aware MLP numeric input weights have incorrect shape");
    if (p.semantic_w1.size() != p.numeric.hidden_dim * p.semantic_dim)
        throw std::invalid_argument("semantic_w1 has incorrect shape");
    if (p.semantic_residual_projection.size() != p.numeric.output_dim * p.semantic_dim)
        throw std::invalid_argument("semantic residual projection has incorrect shape");
    ResidualMlpParameters combined = p.numeric;
    combined.input_dim += p.semantic_dim;
    combined.version += "/semantic-aware-fixed-projection-v1-ana-semantic-feature-hash-v1-d" + std::to_string(p.semantic_dim) + "/" + p.semantic_version;
    std::vector<double> w1;
    w1.reserve(p.numeric.hidden_dim * combined.input_dim);
    for (std::size_t h = 0; h < p.numeric.hidden_dim; ++h) {
        const auto begin = p.numeric.w1.begin() + static_cast<std::ptrdiff_t>(h * p.numeric.input_dim);
        w1.insert(w1.end(), begin, begin + static_cast<std::ptrdiff_t>(p.numeric.input_dim));
        const auto semantic_begin = p.semantic_w1.begin() + static_cast<std::ptrdiff_t>(h * p.semantic_dim);
        w1.insert(w1.end(), semantic_begin, semantic_begin + static_cast<std::ptrdiff_t>(p.semantic_dim));
    }
    combined.w1 = std::move(w1);
    std::vector<double> residual;
    residual.reserve(p.numeric.output_dim * combined.input_dim);
    for (std::size_t o = 0; o < p.numeric.output_dim; ++o) {
        const auto begin = p.numeric.residual_projection.begin() + static_cast<std::ptrdiff_t>(o * p.numeric.input_dim);
        residual.insert(residual.end(), begin, begin + static_cast<std::ptrdiff_t>(p.numeric.input_dim));
        const auto semantic_begin = p.semantic_residual_projection.begin() + static_cast<std::ptrdiff_t>(o * p.semantic_dim);
        residual.insert(residual.end(), semantic_begin, semantic_begin + static_cast<std::ptrdiff_t>(p.semantic_dim));
    }
    combined.residual_projection = std::move(residual);
    return combined;
}
}

ResidualMlp::ResidualMlp(ResidualMlpParameters parameters) : p_(std::move(parameters)) {
    if (!p_.input_dim || !p_.hidden_dim || !p_.output_dim || p_.version.empty())
        throw std::invalid_argument("MLP dimensions and parameter version must be specified");
    check_size(p_.w1, p_.hidden_dim*p_.input_dim, "w1");
    check_size(p_.b1, p_.hidden_dim, "b1");
    check_size(p_.w2, p_.output_dim*p_.hidden_dim, "w2");
    check_size(p_.b2, p_.output_dim, "b2");
    check_size(p_.residual_projection, p_.output_dim*p_.input_dim, "residual_projection");
}

std::string ResidualMlp::checkpoint_payload_json() const {
    std::ostringstream out; out.imbue(std::locale::classic());
    out << "{\"kind\":\"ResidualMlp\",\"input_dim\":" << p_.input_dim
        << ",\"hidden_dim\":" << p_.hidden_dim << ",\"output_dim\":" << p_.output_dim
        << ",\"version\":" << json_quote(p_.version) << ",\"w1\":";
    json_vector(out, p_.w1); out << ",\"b1\":"; json_vector(out, p_.b1);
    out << ",\"w2\":"; json_vector(out, p_.w2); out << ",\"b2\":"; json_vector(out, p_.b2);
    out << ",\"residual_projection\":"; json_vector(out, p_.residual_projection); out << '}';
    return out.str();
}

NeuralOutput ResidualMlp::process(const NeuralInput& input) const {
    check_size(input.values, p_.input_dim, "neural input");
    if (!input.available.empty() && input.available.size() != p_.input_dim)
        throw std::invalid_argument("availability mask has incorrect shape");
    std::vector<double> x = input.values;
    for (std::size_t i=0;i<input.available.size();++i)
        if (!input.available[i]) x[i] = 0.0;
    std::vector<double> hidden(p_.hidden_dim, 0.0);
    for (std::size_t h=0;h<p_.hidden_dim;++h) {
        double sum=p_.b1[h];
        for (std::size_t i=0;i<p_.input_dim;++i) sum += p_.w1[h*p_.input_dim+i]*x[i];
        hidden[h]=std::tanh(sum);
    }
    NeuralOutput out;
    out.representation.assign(p_.output_dim, 0.0);
    for (std::size_t o=0;o<p_.output_dim;++o) {
        double sum=p_.b2[o];
        for (std::size_t h=0;h<p_.hidden_dim;++h) sum += p_.w2[o*p_.hidden_dim+h]*hidden[h];
        for (std::size_t i=0;i<p_.input_dim;++i)
            sum += p_.residual_projection[o*p_.input_dim+i]*x[i];
        if (!std::isfinite(sum)) throw std::runtime_error("non-finite neural output");
        out.representation[o]=sum;
    }
    out.parameter_version=p_.version;
    return out;
}

SemanticAwareResidualMlp::SemanticAwareResidualMlp(SemanticAwareResidualMlpParameters parameters)
    : numeric_input_dimension_(parameters.numeric.input_dim),
      semantic_dim_(parameters.semantic_dim),
      parameters_(std::move(parameters)),
      combined_(combine_parameters(parameters_)) {}

std::string SemanticAwareResidualMlp::checkpoint_payload_json() const {
    const auto& n = parameters_.numeric;
    std::ostringstream out; out.imbue(std::locale::classic());
    out << "{\"kind\":\"SemanticAwareResidualMlp\",\"numeric\":{\"input_dim\":"
        << n.input_dim << ",\"hidden_dim\":" << n.hidden_dim << ",\"output_dim\":" << n.output_dim
        << ",\"version\":" << json_quote(n.version) << ",\"w1\":";
    json_vector(out, n.w1); out << ",\"b1\":"; json_vector(out, n.b1);
    out << ",\"w2\":"; json_vector(out, n.w2); out << ",\"b2\":"; json_vector(out, n.b2);
    out << ",\"residual_projection\":"; json_vector(out, n.residual_projection);
    out << "},\"semantic_dim\":" << parameters_.semantic_dim
        << ",\"semantic_version\":" << json_quote(parameters_.semantic_version)
        << ",\"semantic_w1\":";
    json_vector(out, parameters_.semantic_w1); out << ",\"semantic_residual_projection\":";
    json_vector(out, parameters_.semantic_residual_projection); out << '}';
    return out.str();
}

NeuralOutput SemanticAwareResidualMlp::process(const NeuralInput& input) const {
    if (input.semantic_projection.version != "ana-semantic-feature-hash-v1")
        throw std::invalid_argument("semantic projection version is unsupported");
    if (input.semantic_projection.records_projected != input.semantic_relations.records.size() ||
        input.semantic_projection.overflow_count != input.semantic_relations.overflow_count ||
        input.semantic_projection.collision_count > input.semantic_projection.token_count)
        throw std::invalid_argument("semantic projection diagnostics do not match the typed relation batch");
    check_size(input.semantic_projection.values, semantic_dim_, "semantic projection");
    if (!input.available.empty() && input.available.size() != numeric_input_dimension_)
        throw std::invalid_argument("numeric availability mask has incorrect shape");
    NeuralInput combined;
    combined.values = input.values;
    combined.values.insert(combined.values.end(),
                           input.semantic_projection.values.begin(),
                           input.semantic_projection.values.end());
    if (!input.available.empty()) {
        combined.available = input.available;
        combined.available.insert(combined.available.end(), semantic_dim_, 1);
    }
    return combined_.process(combined);
}
} // namespace ana::neural
