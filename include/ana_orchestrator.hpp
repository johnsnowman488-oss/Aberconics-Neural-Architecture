#pragma once
#include "ana_neural.hpp"
#include "ana_relational.hpp"
#include "ana_runtime.hpp"
#include "ana_semantic.hpp"
#include "ana_temporal.hpp"
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
namespace ana::runtime {
struct CycleOptions { bool use_relational=true; bool use_temporal=true; bool use_neural=true; };
struct CycleTrace {
 std::string cycle_id, observation_id, source_id, config_hash;
 std::uint64_t seed=0;
 std::optional<double> event_time;
 double observed_time=0.0, processing_time=0.0;
 std::vector<double> observation_features, temporal_readout, neural_input, neural_output, semantic_projection;
 std::size_t semantic_projection_token_count=0, semantic_projection_collision_count=0;
 std::string semantic_projection_version;
 std::vector<std::string> retrieved_fact_ids;
 relational::RetrievalQuery relational_query;
 relational::RetrievalStatus retrieval_status=relational::RetrievalStatus::NoResult;
 std::vector<std::pair<std::string,std::string>> relational_conflicts;
 neural::SemanticRelationBatch semantic_relations;
 bool temporal_executed=true, relational_executed=true, neural_executed=true;
 std::string error;
};
struct CycleCaptureIdentity {
 std::string stream_id,experience_id,cycle_id;
 std::uint64_t encounter_sequence=0,cycle_sequence=0;
 std::string before_snapshot_id,after_snapshot_id,trace_record_id,failed_trace_record_id;
 std::string source_commit,config_fingerprint;
 std::string snapshot_access_policy_id="ANA_WP16_DEFAULT";
 void validate(const std::string& expected_cycle_id) const;
};
class CycleCaptureHook {
public:
 virtual ~CycleCaptureHook()=default;
 virtual void before_cycle(const CycleCaptureIdentity&,const temporal::Snapshot&)=0;
 virtual void after_cycle(const CycleCaptureIdentity&,const temporal::Snapshot&,const CycleTrace&)=0;
 virtual void failed_cycle(const CycleCaptureIdentity&,const CycleTrace&)=0;
};
struct CycleResult {
 std::string cycle_id;
 std::vector<double> temporal_readout;
 std::vector<relational::RelationFact> retrieved_facts;
 neural::NeuralOutput neural_output;
 relational::RetrievalStatus retrieval_status=relational::RetrievalStatus::NoResult;
 std::vector<std::pair<std::string,std::string>> relational_conflicts;
 CycleTrace trace;
 std::size_t relational_fact_count=0,active_fact_count=0;
 bool temporal_executed=true,relational_executed=true,neural_executed=true;
};
class LearningDisabledOrchestrator {
public:
 struct Checkpoint {
  temporal::Snapshot temporal;
  relational::StoreSnapshot relational;
  std::string neural_parameter_version;
  double last_processing_time=-1.0;
  bool has_last_trace=false;
  CycleTrace last_trace;
 };
 LearningDisabledOrchestrator(temporal::TemporalProcessor&,relational::Store&,const neural::NeuralProcessor&,std::size_t expected_feature_dimension,CycleCaptureHook* capture_hook=nullptr);
 CycleResult process(const ExecutionContext&,const Observation&,const relational::RetrievalQuery& query={},const CycleOptions& options={},const CycleCaptureIdentity* capture_identity=nullptr);
 Checkpoint checkpoint() const;
 void restore(const Checkpoint& checkpoint);
private:
 temporal::TemporalProcessor& temporal_;
 relational::Store& relations_;
 const neural::NeuralProcessor& neural_;
 std::size_t feature_dimension_;
 CycleCaptureHook* capture_hook_=nullptr;
 double last_processing_time_=-1.0;
 bool has_last_trace_=false;
 CycleTrace last_trace_;
};
}
