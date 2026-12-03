#pragma once
#include "ana_task.hpp"
#include <string>

namespace ana::portable {

// Canonical, versioned JSON codecs for evaluator/runtime data. Importers reject
// unknown fields, duplicate keys, invalid enums, malformed references and bad schemas.
std::string export_dataset_manifest(const task::DatasetManifest& value);
task::DatasetManifest import_dataset_manifest(const std::string& json);

std::string export_evidence_packet(const task::EvidencePacket& value);
task::EvidencePacket import_evidence_packet(const std::string& json);

std::string export_task_instance(const task::TaskInstance& value);
task::TaskInstance import_task_instance(const std::string& json);

std::string export_ground_truth(const task::GroundTruth& value);
task::GroundTruth import_ground_truth(const std::string& json);
task::GroundTruth import_ground_truth(const std::string& json, const task::TaskInstance& instance);

} // namespace ana::portable
