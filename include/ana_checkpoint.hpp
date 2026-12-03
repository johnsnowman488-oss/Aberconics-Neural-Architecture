#pragma once
#include "ana_orchestrator.hpp"
#include <string>
namespace ana::runtime {
std::string canonical_checkpoint(const LearningDisabledOrchestrator::Checkpoint& checkpoint);
std::string checkpoint_hash(const LearningDisabledOrchestrator::Checkpoint& checkpoint);
LearningDisabledOrchestrator::Checkpoint parse_checkpoint_json(const std::string& json);
void restore_checkpoint_json(const std::string& json, LearningDisabledOrchestrator& orchestrator);
}
