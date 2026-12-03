#pragma once

#include "ana_world.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

namespace ana::task {

enum class TaskFamily { F1Relational, F2Temporal, F3Revision, F4Combined };
enum class AnswerPolicy { OpenWorld, ClosedWorld };
enum class AnswerStatus { Resolved, Ambiguous, Conflict, InsufficientEvidence, NoMatch };
enum class Split { Development, Validation, HeldOut };

const char* task_family_name(TaskFamily value) noexcept;
const char* answer_policy_name(AnswerPolicy value) noexcept;
const char* answer_status_name(AnswerStatus value) noexcept;
const char* split_name(Split value) noexcept;

// Public task contract. It contains no answers, witness IDs, split labels or generator state.
struct TaskSpec {
    std::string id;
    std::uint32_t schema_version = 1;
    TaskFamily family = TaskFamily::F1Relational;
    AnswerPolicy answer_policy = AnswerPolicy::OpenWorld;
    std::string query_type;
    std::string query_text;
    std::optional<world::LogicalTime> query_time;
    std::uint32_t max_reasoning_depth = 1;
    std::string evidence_policy_id;
    void validate() const;
    std::string fingerprint() const;
};

// Runtime-facing packet. It is constructed from the canonical world using an explicit allow-list.
// There is deliberately no GroundTruth, split, generator seed or hidden-world reference here.
struct EvidencePacket {
    std::string world_id;
    std::vector<world::EntityRecord> entities;
    std::vector<world::FactRecord> facts;
    std::vector<world::EventRecord> events;
    std::vector<world::RevisionRecord> revisions;
    std::vector<world::EvidenceRecord> evidence;
    std::string fingerprint() const;
};

struct TaskInstance {
    std::string id;
    std::string world_id;
    TaskSpec spec;
    EvidencePacket permitted_input;
    std::vector<std::string> permitted_evidence_ids;
    void validate_against(const world::SyntheticWorld& source_world) const;
    std::string fingerprint() const;
};

struct AnswerElement {
    std::string slot;
    std::string value;
};

struct GroundTruth {
    std::string task_instance_id;
    AnswerStatus status = AnswerStatus::InsufficientEvidence;
    std::vector<AnswerElement> required_answers;
    // Each inner vector is an alternative sufficient witness set, not a single canonical proof.
    std::vector<std::vector<std::string>> acceptable_witness_sets;
    std::string evaluator_rationale;
    void validate_against(const TaskInstance& instance,
                          const world::SyntheticWorld& source_world) const;
    std::string fingerprint() const;
};

// The manifest records world membership only. Split membership is never copied into TaskInstance
// or EvidencePacket. A world may occur in exactly one split.
struct WorldPartition {
    std::string world_id;
    std::string world_fingerprint;
};

struct DatasetManifest {
    std::string id;
    std::uint32_t schema_version = 1;
    std::string dataset_version;
    std::vector<WorldPartition> development;
    std::vector<WorldPartition> validation;
    std::vector<WorldPartition> held_out;
    void validate() const;
    Split split_for_world(const std::string& world_id) const;
    void validate_task(const TaskInstance& instance,
                       const world::SyntheticWorld& source_world) const;
    std::string fingerprint() const;
};

// Build a packet from exact evidence IDs. Facts/events with permitted source evidence are copied;
// referenced entities are closed over. Revisions require permitted revision evidence and visible
// target/replacement records, so hidden lineage cannot leak into the runtime packet.
EvidencePacket make_evidence_packet(const world::SyntheticWorld& source_world,
                                   const std::vector<std::string>& permitted_evidence_ids);

} // namespace ana::task
