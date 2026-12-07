#include "ana_orchestrator.hpp"
#include <cmath>
#include <stdexcept>
#include <utility>
namespace ana::runtime {
namespace {
const char* retrieval_name(relational::RetrievalStatus status) {
 switch (status) {
 case relational::RetrievalStatus::NoResult: return "NoResult";
 case relational::RetrievalStatus::Unique: return "Unique";
 case relational::RetrievalStatus::Ambiguous: return "Ambiguous";
 case relational::RetrievalStatus::Conflict: return "Conflict";
 }
 return "Unknown";
}
}
void CycleCaptureIdentity::validate(const std::string& expected_cycle_id) const {
 if(stream_id.empty()||experience_id.empty()||cycle_id.empty()||cycle_id!=expected_cycle_id||encounter_sequence==0||cycle_sequence==0||before_snapshot_id.empty()||after_snapshot_id.empty()||trace_record_id.empty()||failed_trace_record_id.empty()||source_commit.empty()||config_fingerprint.empty()||snapshot_access_policy_id.empty())throw std::invalid_argument("cycle history capture identity is incomplete or does not match the execution cycle");
 const std::vector<std::string> ids{before_snapshot_id,after_snapshot_id,trace_record_id,failed_trace_record_id};
 for(std::size_t i=0;i<ids.size();++i)for(std::size_t j=i+1;j<ids.size();++j)if(ids[i]==ids[j])throw std::invalid_argument("cycle history capture record IDs must be distinct");
}
LearningDisabledOrchestrator::LearningDisabledOrchestrator(temporal::TemporalProcessor&t,relational::Store&r,const neural::NeuralProcessor&n,std::size_t d,CycleCaptureHook* capture_hook):temporal_(t),relations_(r),neural_(n),feature_dimension_(d),capture_hook_(capture_hook){
 if(!d||temporal_.state().u.size()!=d)throw Error(ErrorCode::InvalidDimension,"orchestrator feature and temporal dimensions must match");
 if(neural_.input_dimension()!=2*d+2)throw Error(ErrorCode::InvalidDimension,"neural input dimension must equal 2*feature_dimension+2");
}
CycleResult LearningDisabledOrchestrator::process(const ExecutionContext&c,const Observation&o,const relational::RetrievalQuery&q,const CycleOptions&options,const CycleCaptureIdentity* capture_identity){
 validate(c);validate(o);
 if(o.features.size()!=feature_dimension_)throw Error(ErrorCode::InvalidDimension,"observation feature dimension mismatch");
 if(c.clocks.observed_time!=o.clocks.observed_time||c.clocks.processing_time<last_processing_time_)throw Error(ErrorCode::InvalidClock,"cycle clocks are inconsistent or processing time moved backwards");
 CycleTrace trace;trace.cycle_id=c.cycle_id;trace.observation_id=o.observation_id;trace.source_id=o.source_id;trace.config_hash=c.config_hash;trace.seed=c.seed;trace.event_time=o.clocks.event_time;trace.observed_time=o.clocks.observed_time;trace.processing_time=c.clocks.processing_time;trace.observation_features=o.features;trace.relational_query=q;trace.temporal_executed=options.use_temporal;trace.relational_executed=options.use_relational;trace.neural_executed=options.use_neural;
 if(capture_identity){if(!capture_hook_)throw std::invalid_argument("cycle capture identity supplied without a capture hook");capture_identity->validate(c.cycle_id);}
 const auto before=temporal_.snapshot();
 if(capture_identity)capture_hook_->before_cycle(*capture_identity,before);
 try{
  if(options.use_temporal)temporal_.advance(o.features);
  const auto retrieval=options.use_relational?relations_.Query(q):relational::RetrievalResult{};
  const auto& facts=retrieval.facts;
  const auto stats=options.use_relational?relations_.Inspect():relational::StoreStats{};
  trace.retrieval_status=retrieval.status;trace.relational_conflicts=retrieval.conflicts;
  for(const auto& fact:facts)trace.retrieved_fact_ids.push_back(fact.id);
  neural::SemanticRelationBatch semantic_batch;
  if(options.use_relational) {
   neural::SemanticRelationEncoder encoder;
   semantic_batch=encoder.encode(relations_.snapshot(),facts,retrieval_name(retrieval.status),retrieval.conflicts);
  }
  trace.semantic_relations=semantic_batch;
  if(retrieval.status==relational::RetrievalStatus::Conflict)throw Error(ErrorCode::ComponentFailure,"relational functional-predicate conflict");
  neural::NeuralOutput output;
  if(options.use_neural){
   neural::NeuralInput input;input.values.reserve(2*feature_dimension_+2);
   input.values.insert(input.values.end(),o.features.begin(),o.features.end());
   if(options.use_temporal)input.values.insert(input.values.end(),temporal_.readout().begin(),temporal_.readout().end());
   else input.values.insert(input.values.end(),feature_dimension_,0.0);
   // Retain the legacy count summary as a matched baseline/diagnostic channel.
   input.values.push_back(static_cast<double>(facts.size()));input.values.push_back(static_cast<double>(stats.active_count));
   input.available.assign(input.values.size(),1);
   input.semantic_relations=semantic_batch;
   if (neural_.semantic_input_dimension() > 0) {
    neural::SemanticFeatureProjector projector(neural_.semantic_input_dimension());
    input.semantic_projection=projector.project(semantic_batch);
    trace.semantic_projection=input.semantic_projection.values;
    trace.semantic_projection_version=input.semantic_projection.version;
    trace.semantic_projection_token_count=input.semantic_projection.token_count;
    trace.semantic_projection_collision_count=input.semantic_projection.collision_count;
   }
   trace.neural_input=input.values;
   output=neural_.process(input);trace.neural_output=output.representation;
  }
  CycleResult result;result.cycle_id=c.cycle_id;
  if(options.use_temporal)result.temporal_readout=temporal_.readout();
  trace.temporal_readout=result.temporal_readout;
  result.retrieved_facts=facts;result.neural_output=std::move(output);result.retrieval_status=retrieval.status;result.relational_conflicts=retrieval.conflicts;result.trace=trace;
  result.relational_fact_count=stats.fact_count;result.active_fact_count=stats.active_count;
  result.temporal_executed=options.use_temporal;result.relational_executed=options.use_relational;result.neural_executed=options.use_neural;
  if(capture_identity)capture_hook_->after_cycle(*capture_identity,temporal_.snapshot(),trace);
  last_processing_time_=c.clocks.processing_time;last_trace_=trace;has_last_trace_=true;return result;
 }catch(const std::exception&e){
  try{temporal_.restore(before);}catch(...){trace.error="cycle failed and temporal rollback failed";last_trace_=trace;has_last_trace_=true;throw Error(ErrorCode::TransactionFailure,"cycle failed and temporal rollback failed");}
  trace.error=e.what();last_trace_=trace;has_last_trace_=true;
  if(capture_identity){try{capture_hook_->failed_cycle(*capture_identity,trace);}catch(...){throw Error(ErrorCode::TransactionFailure,"cycle failed and its failure trace could not be durably captured");}}
  throw;
 }catch(...){
  try{temporal_.restore(before);}catch(...){trace.error="cycle failed and temporal rollback failed";last_trace_=trace;has_last_trace_=true;throw Error(ErrorCode::TransactionFailure,"cycle failed and temporal rollback failed");}
  trace.error="non-standard exception";last_trace_=trace;has_last_trace_=true;
  if(capture_identity){try{capture_hook_->failed_cycle(*capture_identity,trace);}catch(...){throw Error(ErrorCode::TransactionFailure,"cycle failed and its failure trace could not be durably captured");}}
  throw;
 }
}
LearningDisabledOrchestrator::Checkpoint LearningDisabledOrchestrator::checkpoint()const{return{temporal_.snapshot(),relations_.snapshot(),neural_.parameter_version(),last_processing_time_,has_last_trace_,last_trace_};}
void LearningDisabledOrchestrator::restore(const Checkpoint&cp){
 if(cp.neural_parameter_version!=neural_.parameter_version())throw Error(ErrorCode::InvalidValue,"checkpoint neural parameter version mismatch");
 if(!std::isfinite(cp.last_processing_time)||cp.last_processing_time < -1.0)throw Error(ErrorCode::InvalidValue,"checkpoint processing time is invalid");
 const auto old_t=temporal_.snapshot();const auto old_r=relations_.snapshot();const double old_time=last_processing_time_;const bool old_has_trace=has_last_trace_;const auto old_trace=last_trace_;
 try{temporal_.restore(cp.temporal);relations_.restore(cp.relational);last_processing_time_=cp.last_processing_time;has_last_trace_=cp.has_last_trace;last_trace_=cp.last_trace;}
 catch(...){try{temporal_.restore(old_t);relations_.restore(old_r);last_processing_time_=old_time;has_last_trace_=old_has_trace;last_trace_=old_trace;}catch(...){throw Error(ErrorCode::TransactionFailure,"checkpoint restore failed and rollback failed");}throw;}
}
}
