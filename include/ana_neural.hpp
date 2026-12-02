#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace ana::neural {

struct NeuralInput {
    std::vector<double> values;
    std::vector<unsigned char> available;
};

struct NeuralOutput {
    std::vector<double> representation;
    std::string parameter_version;
};

class NeuralProcessor {
public:
    virtual ~NeuralProcessor() = default;
    virtual NeuralOutput process(const NeuralInput& input) const = 0;
    virtual std::size_t input_dimension() const noexcept = 0;
    virtual std::size_t output_dimension() const noexcept = 0;
    virtual const std::string& parameter_version() const noexcept = 0;
};

struct ResidualMlpParameters {
    std::size_t input_dim = 0, hidden_dim = 0, output_dim = 0;
    std::vector<double> w1, b1, w2, b2, residual_projection;
    std::string version;
};

class ResidualMlp final : public NeuralProcessor {
public:
    explicit ResidualMlp(ResidualMlpParameters parameters);
    NeuralOutput process(const NeuralInput& input) const override;
    std::size_t input_dimension() const noexcept override { return p_.input_dim; }
    std::size_t output_dimension() const noexcept override { return p_.output_dim; }
    const std::string& parameter_version() const noexcept override { return p_.version; }
private:
    ResidualMlpParameters p_;
};

} // namespace ana::neural
