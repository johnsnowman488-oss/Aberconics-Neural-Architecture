#include "ana_runtime.hpp"

#include <cassert>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

namespace {
class TestRelationalView final : public ana::runtime::RelationalReadView {};

template <typename F>
bool throws_invalid(F&& fn) {
    try {
        fn();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}
}

int main() {
    using namespace ana::runtime;

    Observation observation;
    observation.id = "obs-1";
    observation.source_id = "fixture";
    observation.features = {0.25, -0.5};
    observation.clock.cycle_id = 1;
    observation.clock.observation_time = 1.0;
    observation.clock.simulation_time = 0.5;
    validate_observation(observation);

    TemporalReadout temporal;
    temporal.dimension = 2;
    temporal.channels = 2;
    temporal.state = {0.1, 0.2};
    temporal.traces = {0.01, 0.02, 0.03, 0.04};
    temporal.simulation_time = 0.5;
    temporal.step_index = 1;
    validate_temporal_readout(temporal);

    NeuralInput input;
    input.observation_features = observation.features;
    input.temporal = temporal;
    input.relational = std::make_shared<TestRelationalView>();
    validate_neural_input(input);

    Observation missing_id = observation;
    missing_id.id.clear();
    assert(throws_invalid([&] { validate_observation(missing_id); }));

    Observation non_finite = observation;
    non_finite.features[0] = std::numeric_limits<double>::infinity();
    assert(throws_invalid([&] { validate_observation(non_finite); }));

    TemporalReadout wrong_shape = temporal;
    wrong_shape.traces.pop_back();
    assert(throws_invalid([&] { validate_temporal_readout(wrong_shape); }));

    NeuralInput missing_relations = input;
    missing_relations.relational.reset();
    assert(throws_invalid([&] { validate_neural_input(missing_relations); }));

    CycleMetadata invalid_clock = observation.clock;
    invalid_clock.simulation_time = -1.0;
    assert(throws_invalid([&] { validate_cycle_metadata(invalid_clock); }));

    return 0;
}
