#pragma once
#include "ana_neural.hpp"
#include "ana_relational.hpp"
#include "ana_runtime.hpp"
#include "ana_temporal.hpp"
namespace ana::runtime {
struct CycleResult { std::string cycle_id; std::vector<double> temporal_readout; std::vector<relational::RelationFact> retrieved_facts; neural::NeuralOutput neural_output; std::size_t relational_fact_count=0; std::size_t active_fact_count=0; };
class LearningDisabledOrchestrator {
public:
 LearningDisabledOrchestrator(temporal::TemporalProcessor&,const relational::Store&,const neural::NeuralProcessor&,std::size_t expected_feature_dimension);
 CycleResult process(const ExecutionContext&,const Observation&,const relational::RetrievalQuery& query={});
private:
 temporal::TemporalProcessor& temporal_; const relational::Store& relations_; const neural::NeuralProcessor& neural_; std::size_t feature_dimension_; double last_processing_time_=-1.0;
};
} // namespace ana::runtime
