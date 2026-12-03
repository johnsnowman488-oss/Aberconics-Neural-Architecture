#include "ana_task_generators.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace ana::task;
using namespace ana::task::generators;

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
}

int main() {
    try {
        for (std::uint64_t seed = 0; seed < 256; ++seed) {
            const auto world_id = "f4-world-" + std::to_string(seed);
            auto generated = make_f4_combined(seed, world_id);
            auto repeated = make_f4_combined(seed, world_id);
            require(generated.source_world.fingerprint() == repeated.source_world.fingerprint(),
                    "F4 world generation is not deterministic");
            require(generated.instance.fingerprint() == repeated.instance.fingerprint(),
                    "F4 task generation is not deterministic");
            require(generated.ground_truth.fingerprint() == repeated.ground_truth.fingerprint(),
                    "F4 ground truth is not deterministic");

            const auto person = generated.source_world.entities().front().id;
            const auto query_time = *generated.instance.spec.query_time;
            const auto oracle = oracle_f4_combined(generated.source_world, person, query_time);
            require(oracle.status == AnswerStatus::Resolved,
                    "F4 independent oracle did not resolve the combined path");
            require(oracle.answers.size() == 2 &&
                    oracle.answers[0].value == generated.ground_truth.required_answers[0].value &&
                    oracle.answers[1].value == generated.ground_truth.required_answers[1].value,
                    "F4 oracle disagrees with generated answer key");
            require(oracle.acceptable_witness_sets ==
                    generated.ground_truth.acceptable_witness_sets,
                    "F4 oracle witness set disagrees with generated answer key");
            require(oracle.acceptable_witness_sets.front().size() == 4,
                    "F4 witness must include employment, corrected ownership, revision and management evidence");

            generated.instance.validate_against(generated.source_world);
            generated.ground_truth.validate_against(generated.instance, generated.source_world);

            require(oracle_f4_combined(generated.source_world, person, query_time - 2).status ==
                    AnswerStatus::InsufficientEvidence,
                    "F4 query before the employment interval should be insufficient");

            auto ambiguous_world = generated.source_world;
            const auto project = generated.ground_truth.required_answers[0].value;
            const auto alternate_manager = "alternate-manager-" + std::to_string(seed);
            const auto alternate_evidence = "alternate-evidence-" + std::to_string(seed);
            ambiguous_world.add_entity({alternate_manager, "person", std::nullopt});
            ambiguous_world.add_evidence({alternate_evidence, "source-" + alternate_evidence,
                "hand-authored", "competing management assertion", "generator-visible-v1"});
            ambiguous_world.add_fact({"alternate-fact-" + std::to_string(seed), project,
                "managed_by", ana::world::EntityReference{alternate_manager},
                alternate_evidence, query_time, query_time,
                ana::world::ValidityInterval{query_time, std::nullopt}, std::nullopt});
            ambiguous_world.validate();
            require(oracle_f4_combined(ambiguous_world, person, query_time).status ==
                    AnswerStatus::Ambiguous,
                    "F4 oracle failed to detect competing valid management paths");
        }
        std::cout << "ANA-0.6 F4 combined generator/oracle checks passed (256 seeds)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
