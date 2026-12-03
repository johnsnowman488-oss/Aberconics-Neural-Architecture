#pragma once
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ana::neural {

struct SemanticRelationRecord {
    std::string fact_id, subject, predicate, object, evidence_id;
    double event_time = 0.0, observed_time = 0.0, valid_until = 0.0;
    std::string supersedes;
    bool valid_until_available = false, supersedes_available = false;
    bool active = true;
    bool context_available = false;
};

struct SemanticRelationBatch {
    std::vector<SemanticRelationRecord> records;
    std::vector<std::pair<std::string, std::string>> inverse_rules;
    struct CompositionRule { std::string left_predicate, right_predicate, result_predicate; };
    std::vector<CompositionRule> composition_rules;
    std::vector<std::string> functional_predicates;
    std::vector<std::pair<std::string, std::string>> conflicts;
    std::string retrieval_status = "NoResult";
    std::size_t total_count = 0, overflow_count = 0;
    bool overflow = false;
};

struct NeuralInput {
    std::vector<double> values;
    std::vector<unsigned char> available;
    SemanticRelationBatch semantic_relations;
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
