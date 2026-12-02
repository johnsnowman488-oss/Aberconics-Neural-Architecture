#include "ana_runtime.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace ana::runtime {
namespace {
void require_finite_vector(const std::vector<double>& values, const char* label) {
    for (double value : values) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument(std::string(label) + " contains a non-finite value");
        }
    }
}
}

void validate_cycle_metadata(const CycleMetadata& metadata) {
    if (metadata.cycle_id == 0) {
        throw std::invalid_argument("cycle_id must be non-zero");
    }
    if (!std::isfinite(metadata.observation_time) ||
        !std::isfinite(metadata.simulation_time) ||
        metadata.simulation_time < 0.0) {
        throw std::invalid_argument("observation and simulation times must be finite; simulation time must be non-negative");
    }
    if (metadata.has_event_time && !std::isfinite(metadata.event_time)) {
        throw std::invalid_argument("event_time must be finite when present");
    }
}

void validate_observation(const Observation& observation) {
    if (observation.id.empty()) {
        throw std::invalid_argument("observation id must not be empty");
    }
    if (observation.features.empty()) {
        throw std::invalid_argument("observation feature vector must not be empty");
    }
    require_finite_vector(observation.features, "observation features");
    validate_cycle_metadata(observation.clock);
}

void validate_temporal_readout(const TemporalReadout& readout) {
    if (readout.dimension == 0 || readout.channels == 0 ||
        readout.channels > std::numeric_limits<std::size_t>::max() / readout.dimension) {
        throw std::invalid_argument("temporal readout dimensions are invalid");
    }
    if (readout.state.size() != readout.dimension ||
        readout.traces.size() != readout.channels * readout.dimension) {
        throw std::invalid_argument("temporal readout shape mismatch");
    }
    if (!std::isfinite(readout.simulation_time) || readout.simulation_time < 0.0) {
        throw std::invalid_argument("temporal readout time must be finite and non-negative");
    }
    require_finite_vector(readout.state, "temporal state");
    require_finite_vector(readout.traces, "temporal traces");
}

void validate_neural_input(const NeuralInput& input) {
    if (input.observation_features.empty()) {
        throw std::invalid_argument("neural observation features must not be empty");
    }
    require_finite_vector(input.observation_features, "neural observation features");
    validate_temporal_readout(input.temporal);
    if (!input.relational) {
        throw std::invalid_argument("neural input requires an explicit relational read view");
    }
}

} // namespace ana::runtime
