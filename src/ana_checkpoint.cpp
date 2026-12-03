#include "ana_checkpoint.hpp"
#include <cstdint>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
namespace ana::runtime {
namespace {
std::string quoted_json(const std::string& value){
 std::ostringstream out;out<<'"';
 for(unsigned char c:value){
  switch(c){case '"':out<<"\\\"";break;case '\\':out<<"\\\\";break;case '\b':out<<"\\b";break;case '\f':out<<"\\f";break;case '\n':out<<"\\n";break;case '\r':out<<"\\r";break;case '\t':out<<"\\t";break;default:if(c<0x20)out<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')<<static_cast<unsigned int>(c)<<std::dec;else out<<static_cast<char>(c);}
 }
 out<<'"';return out.str();
}
std::string number(double value){
 if(!std::isfinite(value))throw std::invalid_argument("checkpoint contains a non-finite number");
 std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(std::numeric_limits<double>::max_digits10)<<value;return out.str();
}
void vector_json(std::ostringstream&out,const std::vector<double>&values){out<<'[';for(std::size_t i=0;i<values.size();++i){if(i)out<<',';out<<number(values[i]);}out<<']';}
void string_vector_json(std::ostringstream&out,const std::vector<std::string>&values){out<<'[';for(std::size_t i=0;i<values.size();++i){if(i)out<<',';out<<quoted_json(values[i]);}out<<']';}
void optional_number(std::ostringstream&out,const std::optional<double>&value){if(value)out<<number(*value);else out<<"null";}
void write_semantic(std::ostringstream&out,const neural::SemanticRelationBatch&b){
 out<<"{\"retrieval_status\":"<<quoted_json(b.retrieval_status)<<",\"total_count\":"<<b.total_count<<",\"overflow_count\":"<<b.overflow_count<<",\"overflow\":"<<(b.overflow?"true":"false")<<",\"records\":[";
 for(std::size_t i=0;i<b.records.size();++i){if(i)out<<',';const auto&r=b.records[i];
  out<<"{\"fact_id\":"<<quoted_json(r.fact_id)<<",\"subject\":"<<quoted_json(r.subject)<<",\"predicate\":"<<quoted_json(r.predicate)<<",\"object\":"<<quoted_json(r.object)<<",\"evidence_id\":"<<quoted_json(r.evidence_id)<<",\"event_time\":"<<number(r.event_time)<<",\"observed_time\":"<<number(r.observed_time)<<",\"valid_until_available\":"<<(r.valid_until_available?"true":"false")<<",\"valid_until\":"<<(r.valid_until_available?number(r.valid_until):"null")<<",\"supersedes_available\":"<<(r.supersedes_available?"true":"false")<<",\"supersedes\":"<<(r.supersedes_available?quoted_json(r.supersedes):"null")<<",\"active\":"<<(r.active?"true":"false")<<",\"context_available\":"<<(r.context_available?"true":"false")<<'}';
 }
 out<<"],\"inverse_rules\":[";
 for(std::size_t i=0;i<b.inverse_rules.size();++i){if(i)out<<',';out<<'['<<quoted_json(b.inverse_rules[i].first)<<','<<quoted_json(b.inverse_rules[i].second)<<']';}
 out<<"],\"composition_rules\":[";
 for(std::size_t i=0;i<b.composition_rules.size();++i){if(i)out<<',';const auto&r=b.composition_rules[i];out<<"{\"left\":"<<quoted_json(r.left_predicate)<<",\"right\":"<<quoted_json(r.right_predicate)<<",\"result\":"<<quoted_json(r.result_predicate)<<'}';}
 out<<"],\"functional_predicates\":";string_vector_json(out,b.functional_predicates);out<<",\"conflicts\":[";
 for(std::size_t i=0;i<b.conflicts.size();++i){if(i)out<<',';out<<'['<<quoted_json(b.conflicts[i].first)<<','<<quoted_json(b.conflicts[i].second)<<']';}
 out<<"]}";
}
void write_trace(std::ostringstream&out,const CycleTrace&t){
 out<<"{\"cycle_id\":"<<quoted_json(t.cycle_id)<<",\"observation_id\":"<<quoted_json(t.observation_id)<<",\"source_id\":"<<quoted_json(t.source_id)<<",\"config_hash\":"<<quoted_json(t.config_hash)<<",\"seed\":"<<t.seed<<",\"event_time\":";optional_number(out,t.event_time);
 out<<",\"relational_query\":{\"subject\":";if(t.relational_query.subject)out<<quoted_json(*t.relational_query.subject);else out<<"null";out<<",\"predicate\":";if(t.relational_query.predicate)out<<quoted_json(*t.relational_query.predicate);else out<<"null";out<<",\"object\":";if(t.relational_query.object)out<<quoted_json(*t.relational_query.object);else out<<"null";out<<",\"source_evidence_id\":";if(t.relational_query.source_evidence_id)out<<quoted_json(*t.relational_query.source_evidence_id);else out<<"null";out<<",\"as_of\":";optional_number(out,t.relational_query.as_of);out<<"},\"observed_time\":"<<number(t.observed_time)<<",\"processing_time\":"<<number(t.processing_time)<<",\"observation_features\":";vector_json(out,t.observation_features);
 out<<",\"temporal_readout\":";vector_json(out,t.temporal_readout);out<<",\"neural_input\":";vector_json(out,t.neural_input);out<<",\"semantic_projection\":";vector_json(out,t.semantic_projection);out<<",\"semantic_projection_version\":"<<quoted_json(t.semantic_projection_version);out<<",\"semantic_projection_token_count\":"<<t.semantic_projection_token_count<<",\"semantic_projection_collision_count\":"<<t.semantic_projection_collision_count;out<<",\"neural_output\":";vector_json(out,t.neural_output);
 out<<",\"retrieved_fact_ids\":";string_vector_json(out,t.retrieved_fact_ids);out<<",\"retrieval_status\":"<<static_cast<int>(t.retrieval_status)<<",\"relational_conflicts\":[";
 for(std::size_t i=0;i<t.relational_conflicts.size();++i){if(i)out<<',';out<<'['<<quoted_json(t.relational_conflicts[i].first)<<','<<quoted_json(t.relational_conflicts[i].second)<<']';}
 out<<"],\"semantic_relations\":";write_semantic(out,t.semantic_relations);
 out<<",\"temporal_executed\":"<<(t.temporal_executed?"true":"false")<<",\"relational_executed\":"<<(t.relational_executed?"true":"false")<<",\"neural_executed\":"<<(t.neural_executed?"true":"false")<<",\"error\":"<<quoted_json(t.error)<<'}';
}
}
std::string canonical_checkpoint(const LearningDisabledOrchestrator::Checkpoint&cp){
 std::ostringstream o;o.imbue(std::locale::classic());const auto&t=cp.temporal;const auto&r=cp.relational;
 o<<"{\"temporal\":{\"dimension\":"<<t.config.dimension<<",\"channels\":"<<t.config.channels<<",\"dt\":"<<number(t.config.dt)<<",\"leak\":"<<number(t.config.leak)<<",\"mode\":"<<static_cast<int>(t.config.mode)<<",\"gamma\":";vector_json(o,t.kernel.gamma);o<<",\"weights\":";vector_json(o,t.kernel.weights);o<<",\"u\":";vector_json(o,t.state.u);o<<",\"chi\":";vector_json(o,t.state.chi);o<<",\"time\":"<<number(t.state.time)<<"},";
 o<<"\"relational_schema\":{\"inverses\":{";bool first=true;for(const auto&entry:r.schema.inverses){if(!first)o<<',';first=false;o<<quoted_json(entry.first)<<':'<<quoted_json(entry.second);}
 o<<"},\"compositions\":[";first=true;for(const auto&entry:r.schema.compositions){if(!first)o<<',';first=false;o<<"{\"left\":"<<quoted_json(entry.first.first)<<",\"right\":"<<quoted_json(entry.first.second)<<",\"result\":"<<quoted_json(entry.second)<<'}';}
 o<<"],\"functional_predicates\":";string_vector_json(o,r.schema.functional_predicates);o<<"},\"relation_count\":"<<r.facts.size()<<",\"relations\":[";
 for(std::size_t i=0;i<r.facts.size();++i){if(i)o<<',';const auto&f=r.facts[i];const auto active=r.activation.find(f.id);if(active==r.activation.end())throw std::invalid_argument("checkpoint activation entry missing");
  o<<"{\"id\":"<<quoted_json(f.id)<<",\"subject\":"<<quoted_json(f.subject)<<",\"predicate\":"<<quoted_json(f.predicate)<<",\"object\":"<<quoted_json(f.object)<<",\"evidence\":"<<quoted_json(f.source_evidence_id)<<",\"event_time\":"<<number(f.event_time)<<",\"observed_time\":"<<number(f.observed_time)<<",\"valid_until\":";optional_number(o,f.valid_until);o<<",\"supersedes\":";if(f.supersedes)o<<quoted_json(*f.supersedes);else o<<"null";o<<",\"active\":"<<(active->second?"true":"false")<<'}';
 }
 o<<"],\"neural_parameter_version\":"<<quoted_json(cp.neural_parameter_version)<<",\"last_processing_time\":"<<number(cp.last_processing_time)<<",\"has_last_trace\":"<<(cp.has_last_trace?"true":"false")<<",\"last_trace\":";
 if(cp.has_last_trace)write_trace(o,cp.last_trace);else o<<"null";o<<'}';return o.str();
}
std::string checkpoint_hash(const LearningDisabledOrchestrator::Checkpoint&cp){
 const auto bytes=canonical_checkpoint(cp);std::uint64_t hash=14695981039346656037ULL;
 for(unsigned char c:bytes){hash^=c;hash*=1099511628211ULL;}
 std::ostringstream out;out<<std::hex<<std::setfill('0')<<std::setw(16)<<hash;return out.str();
}
}
