#include "ana_neural.hpp"
#include <cmath>
#include <stdexcept>
#include <string>

namespace ana::neural {
namespace {
void check_finite(const std::vector<double>& values, const char* name) {
    for (double x : values)
        if (!std::isfinite(x)) throw std::invalid_argument(std::string(name) + " contains non-finite value");
}
void check_size(const std::vector<double>& values, std::size_t expected, const char* name) {
    if (values.size() != expected) throw std::invalid_argument(std::string(name) + " has incorrect shape");
    check_finite(values, name);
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
} // namespace ana::neural
