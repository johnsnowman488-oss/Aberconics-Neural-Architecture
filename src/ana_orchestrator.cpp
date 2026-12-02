#include "ana_orchestrator.hpp"
#include <stdexcept>
namespace ana::runtime {
LearningDisabledOrchestrator::LearningDisabledOrchestrator(temporal::TemporalProcessor&t,relational::Store&r,const neural::NeuralProcessor&n,std::size_t d):temporal_(t),relations_(r),neural_(n),feature_dimension_(d){
 if(!d||temporal_.state().u.size()!=d)throw Error(ErrorCode::InvalidDimension,"orchestrator feature and temporal dimensions must match");
 if(neural_.input_dimension()!=2*d+2)throw Error(ErrorCode::InvalidDimension,"neural input dimension must equal 2*feature_dimension+2");
}
CycleResult LearningDisabledOrchestrator::process(const ExecutionContext&c,const Observation&o,const relational::RetrievalQuery&q){
 validate(c);validate(o);
 if(o.features.size()!=feature_dimension_)throw Error(ErrorCode::InvalidDimension,"observation feature dimension mismatch");
 if(c.clocks.observed_time!=o.clocks.observed_time||c.clocks.processing_time<last_processing_time_)throw Error(ErrorCode::InvalidClock,"cycle clocks are inconsistent or processing time moved backwards");
 const auto before=temporal_.snapshot();
 try{
  temporal_.advance(o.features);
  const auto facts=relations_.Retrieve(q);const auto stats=relations_.Inspect();
  neural::NeuralInput input;input.values.reserve(2*feature_dimension_+2);
  input.values.insert(input.values.end(),o.features.begin(),o.features.end());
  input.values.insert(input.values.end(),temporal_.readout().begin(),temporal_.readout().end());
  input.values.push_back(static_cast<double>(facts.size()));input.values.push_back(static_cast<double>(stats.active_count));input.available.assign(input.values.size(),1);
  auto output=neural_.process(input);
  CycleResult result;result.cycle_id=c.cycle_id;result.temporal_readout=temporal_.readout();result.retrieved_facts=facts;result.neural_output=std::move(output);result.relational_fact_count=stats.fact_count;result.active_fact_count=stats.active_count;last_processing_time_=c.clocks.processing_time;return result;
 }catch(...){try{temporal_.restore(before);}catch(...){throw Error(ErrorCode::TransactionFailure,"cycle failed and temporal rollback failed");}throw;}
}
} // namespace ana::runtime

ana::runtime::LearningDisabledOrchestrator::Checkpoint ana::runtime::LearningDisabledOrchestrator::checkpoint() const { return {temporal_.snapshot(), relations_.snapshot(), neural_.parameter_version(), last_processing_time_}; }

void ana::runtime::LearningDisabledOrchestrator::restore(const Checkpoint& cp) {
 if(cp.neural_parameter_version!=neural_.parameter_version()) throw Error(ErrorCode::InvalidValue,"checkpoint neural parameter version mismatch");
 const auto old_temporal=temporal_.snapshot(); const auto old_relational=relations_.snapshot(); const double old_time=last_processing_time_;
 try { temporal_.restore(cp.temporal); relations_.restore(cp.relational); last_processing_time_=cp.last_processing_time; }
 catch(...) { try { temporal_.restore(old_temporal); relations_.restore(old_relational); last_processing_time_=old_time; } catch(...) { throw Error(ErrorCode::TransactionFailure,"checkpoint restore failed and rollback failed"); } throw; }
}
