#include "ana_orchestrator.hpp"
#include <stdexcept>
#include <utility>
namespace ana::runtime {
LearningDisabledOrchestrator::LearningDisabledOrchestrator(temporal::TemporalProcessor&t,relational::Store&r,const neural::NeuralProcessor&n,std::size_t d):temporal_(t),relations_(r),neural_(n),feature_dimension_(d){
 if(!d||temporal_.state().u.size()!=d)throw Error(ErrorCode::InvalidDimension,"orchestrator feature and temporal dimensions must match");
 if(neural_.input_dimension()!=2*d+2)throw Error(ErrorCode::InvalidDimension,"neural input dimension must equal 2*feature_dimension+2");
}
CycleResult LearningDisabledOrchestrator::process(const ExecutionContext&c,const Observation&o,const relational::RetrievalQuery&q,const CycleOptions&options){
 validate(c);validate(o);
 if(o.features.size()!=feature_dimension_)throw Error(ErrorCode::InvalidDimension,"observation feature dimension mismatch");
 if(c.clocks.observed_time!=o.clocks.observed_time||c.clocks.processing_time<last_processing_time_)throw Error(ErrorCode::InvalidClock,"cycle clocks are inconsistent or processing time moved backwards");
 const auto before=temporal_.snapshot();
 try{
  if(options.use_temporal)temporal_.advance(o.features);
  const auto facts=options.use_relational?relations_.Retrieve(q):std::vector<relational::RelationFact>{};
  const auto stats=options.use_relational?relations_.Inspect():relational::StoreStats{};
  neural::NeuralOutput output;
  if(options.use_neural){
   neural::NeuralInput input;input.values.reserve(2*feature_dimension_+2);
   input.values.insert(input.values.end(),o.features.begin(),o.features.end());
   if(options.use_temporal)input.values.insert(input.values.end(),temporal_.readout().begin(),temporal_.readout().end());
   else input.values.insert(input.values.end(),feature_dimension_,0.0);
   input.values.push_back(static_cast<double>(facts.size()));input.values.push_back(static_cast<double>(stats.active_count));
   input.available.assign(input.values.size(),1);output=neural_.process(input);
  }
  CycleResult result;result.cycle_id=c.cycle_id;
  if(options.use_temporal)result.temporal_readout=temporal_.readout();
  result.retrieved_facts=facts;result.neural_output=std::move(output);
  result.relational_fact_count=stats.fact_count;result.active_fact_count=stats.active_count;
  result.temporal_executed=options.use_temporal;result.relational_executed=options.use_relational;result.neural_executed=options.use_neural;
  last_processing_time_=c.clocks.processing_time;return result;
 }catch(...){try{temporal_.restore(before);}catch(...){throw Error(ErrorCode::TransactionFailure,"cycle failed and temporal rollback failed");}throw;}
}
LearningDisabledOrchestrator::Checkpoint LearningDisabledOrchestrator::checkpoint()const{return{temporal_.snapshot(),relations_.snapshot(),neural_.parameter_version(),last_processing_time_};}
void LearningDisabledOrchestrator::restore(const Checkpoint&cp){
 if(cp.neural_parameter_version!=neural_.parameter_version())throw Error(ErrorCode::InvalidValue,"checkpoint neural parameter version mismatch");
 const auto old_t=temporal_.snapshot();const auto old_r=relations_.snapshot();const double old_time=last_processing_time_;
 try{temporal_.restore(cp.temporal);relations_.restore(cp.relational);last_processing_time_=cp.last_processing_time;}
 catch(...){try{temporal_.restore(old_t);relations_.restore(old_r);last_processing_time_=old_time;}catch(...){throw Error(ErrorCode::TransactionFailure,"checkpoint restore failed and rollback failed");}throw;}
}
}
