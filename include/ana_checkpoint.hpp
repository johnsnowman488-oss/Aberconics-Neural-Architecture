#pragma once
#include "ana_orchestrator.hpp"
#include <string>
namespace ana::runtime {
std::string canonical_checkpoint(const LearningDisabledOrchestrator::Checkpoint& checkpoint);
std::string checkpoint_hash(const LearningDisabledOrchestrator::Checkpoint& checkpoint);
}
