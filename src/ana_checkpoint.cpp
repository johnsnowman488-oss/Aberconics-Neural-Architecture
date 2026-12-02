#include "ana_checkpoint.hpp"
#include <iomanip>
#include <limits>
#include <sstream>
namespace ana::runtime {
namespace {
void vector_json(std::ostringstream& out,const std::vector<double>& values){out<<'[';for(std::size_t i=0;i<values.size();++i){if(i)out<<',';out<<values[i];}out<<']';}
}
std::string canonical_checkpoint(const LearningDisabledOrchestrator::Checkpoint& cp){
 std::ostringstream o;o<<std::setprecision(std::numeric_limits<double>::max_digits10);
 const auto&t=cp.temporal;const auto&r=cp.relational;
 o<<"{\"temporal\":{\"dimension\":"<<t.config.dimension<<",\"channels\":"<<t.config.channels<<",\"dt\":"<<t.config.dt<<",\"leak\":"<<t.config.leak<<",\"mode\":"<<static_cast<int>(t.config.mode)<<",\"gamma\":";vector_json(o,t.kernel.gamma);o<<",\"weights\":";vector_json(o,t.kernel.weights);o<<",\"u\":";vector_json(o,t.state.u);o<<",\"chi\":";vector_json(o,t.state.chi);o<<",\"time\":"<<t.state.time<<"},";
 o<<"\"relation_count\":"<<r.facts.size()<<",\"relations\":[";
 for(std::size_t i=0;i<r.facts.size();++i){if(i)o<<',';const auto&f=r.facts[i];o<<"{\"id\":"<<std::quoted(f.id)<<",\"subject\":"<<std::quoted(f.subject)<<",\"predicate\":"<<std::quoted(f.predicate)<<",\"object\":"<<std::quoted(f.object)<<",\"evidence\":"<<std::quoted(f.source_evidence_id)<<",\"event_time\":"<<f.event_time<<",\"observed_time\":"<<f.observed_time<<",\"active\":"<<(r.activation.at(f.id)?"true":"false")<<'}';}
 o<<"],\"neural_parameter_version\":"<<std::quoted(cp.neural_parameter_version)<<",\"last_processing_time\":"<<cp.last_processing_time<<'}';return o.str();
}
}
