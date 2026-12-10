#pragma once

#include "ana_task.hpp"

#include <cstdint>
#include <string>
#include <utility>

namespace ana::task::generators {

inline constexpr const char* GeneratorVersion = "ana-task-generators-0.1.0";

struct GeneratedTask {
    world::SyntheticWorld source_world;
    TaskInstance instance;
    GroundTruth ground_truth;
    GeneratedTask(world::SyntheticWorld world, TaskInstance task, GroundTruth truth)
        : source_world(std::move(world)), instance(std::move(task)), ground_truth(std::move(truth)) {}
};

GeneratedTask make_f1_relational(std::uint64_t seed, const std::string& world_id);
GeneratedTask make_f2_temporal(std::uint64_t seed, const std::string& world_id);
GeneratedTask make_f3_revision(std::uint64_t seed, const std::string& world_id,
                                world::RevisionOperation scenario = world::RevisionOperation::Correct);
GeneratedTask make_f4_combined(std::uint64_t seed, const std::string& world_id);
GeneratedTask make_f4_structural_transfer(std::uint64_t seed, const std::string& world_id);

struct F4OracleResult {
    AnswerStatus status = AnswerStatus::InsufficientEvidence;
    std::vector<AnswerElement> answers;
    std::vector<std::vector<std::string>> acceptable_witness_sets;
};

// Small, deliberately independent reference evaluators. They inspect canonical world
// records directly and do not call ANA's runtime Store or orchestrator.
std::string oracle_f1_two_hop(const world::SyntheticWorld& world,
                              const std::string& subject,
                              const std::string& first_predicate,
                              const std::string& second_predicate);
std::string oracle_f2_at_time(const world::SyntheticWorld& world,
                              const std::string& subject,
                              const std::string& predicate,
                              world::LogicalTime query_time);
std::string oracle_f3_current_value(const world::SyntheticWorld& world,
                                    const std::string& subject,
                                    const std::string& predicate);
F4OracleResult oracle_f4_combined(const world::SyntheticWorld& world,
                                  const std::string& person,
                                  world::LogicalTime query_time);
F4OracleResult oracle_f4_structural_transfer(const world::SyntheticWorld& world,
                                             const std::string& person,
                                             world::LogicalTime query_time);

} // namespace ana::task::generators
