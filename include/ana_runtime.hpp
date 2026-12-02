#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace ana::runtime {

using CycleId = std::uint64_t;

struct CycleMetadata {
    CycleId cycle_id = 0;
    bool has_event_time = false;
    double event_time = 0.0;
    double observation_time = 0.0;
    double simulation_time = 0.0;
};

struct Observation {
    std::string id;
    std::string source_id;
    std::vector<double> features;
    CycleMetadata clock;
};

// Deliberately opaque at the ANA boundary: HLG-native relational structure is
// retained by its adapter and is not flattened into a generic edge list here.
class RelationalReadView {
public:
    virtual ~RelationalReadView() = default;
};

struct TemporalReadout {
    std::size_t dimension = 0;
    std::size_t channels = 0;
    std::vector<double> state;
    // Row-major [channels, dimension], matching the declared ANA memory layout.
    std::vector<double> traces;
    double simulation_time = 0.0;
    std::uint64_t step_index = 0;
};

struct NeuralInput {
    std::vector<double> observation_features;
    TemporalReadout temporal;
    std::shared_ptr<const RelationalReadView> relational;
};

struct NeuralOutput {
    std::vector<double> values;
    std::string processor_id;
    std::string parameter_version;
};

struct TemporalSnapshot {
    std::vector<double> state;
    std::vector<double> traces;
    std::size_t dimension = 0;
    std::size_t channels = 0;
    double simulation_time = 0.0;
    std::uint64_t step_index = 0;
};

class RelationalOrganisation {
public:
    virtual ~RelationalOrganisation() = default;
    virtual std::shared_ptr<const RelationalReadView>
    resolve(const Observation& observation) = 0;
    virtual std::string implementation_id() const = 0;
};

class TemporalMemory {
public:
    virtual ~TemporalMemory() = default;
    virtual TemporalReadout read() const = 0;
    virtual void step(const std::vector<double>& input) = 0;
    virtual TemporalSnapshot snapshot() const = 0;
    virtual void restore(const TemporalSnapshot& snapshot) = 0;
    virtual std::string implementation_id() const = 0;
};

class NeuralProcessor {
public:
    virtual ~NeuralProcessor() = default;
    virtual NeuralOutput infer(const NeuralInput& input) const = 0;
    virtual std::string implementation_id() const = 0;
    virtual std::string parameter_version() const = 0;
};

void validate_cycle_metadata(const CycleMetadata& metadata);
void validate_observation(const Observation& observation);
void validate_temporal_readout(const TemporalReadout& readout);
void validate_neural_input(const NeuralInput& input);

} // namespace ana::runtime
