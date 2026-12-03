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
 LearningDisabledOrchestrator(temporal::TemporalProcessor&,relational::Store&,const neural::NeuralProcessor&,std::size_t expected_feature_dimension);
 CycleResult process(const ExecutionContext&,const Observation&,const relational::RetrievalQuery& query={},const CycleOptions& options={});
 Checkpoint checkpoint() const;
 void restore(const Checkpoint& checkpoint);
private:
 temporal::TemporalProcessor& temporal_;
 relational::Store& relations_;
 const neural::NeuralProcessor& neural_;
 std::size_t feature_dimension_;
 double last_processing_time_=-1.0;
 bool has_last_trace_=false;
 CycleTrace last_trace_;
};
}
