#include "ana_checkpoint.hpp"
#include "ana_protocol.hpp"
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <system_error>
#if defined(__unix__) || defined(__APPLE__)
#include <fcntl.h>
#include <unistd.h>
#endif
#include <cstdint>
#include <iomanip>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <map>
#include <set>
#include <variant>
#include <vector>
#include <cmath>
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
 o<<"{\"schema_version\":1,\"temporal\":{\"dimension\":"<<t.config.dimension<<",\"channels\":"<<t.config.channels<<",\"dt\":"<<number(t.config.dt)<<",\"leak\":"<<number(t.config.leak)<<",\"mode\":"<<static_cast<int>(t.config.mode)<<",\"gamma\":";vector_json(o,t.kernel.gamma);o<<",\"weights\":";vector_json(o,t.kernel.weights);o<<",\"u\":";vector_json(o,t.state.u);o<<",\"chi\":";vector_json(o,t.state.chi);o<<",\"time\":"<<number(t.state.time)<<"},";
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

namespace {
struct CheckpointJson {
 struct Number { std::string raw; };
 using Array=std::vector<CheckpointJson>;
 using Object=std::map<std::string,CheckpointJson>;
 std::variant<std::nullptr_t,bool,Number,std::string,Array,Object> value=nullptr;
 const Object& object()const{auto p=std::get_if<Object>(&value);if(!p)throw std::invalid_argument("checkpoint JSON object expected");return *p;}
 const Array& array()const{auto p=std::get_if<Array>(&value);if(!p)throw std::invalid_argument("checkpoint JSON array expected");return *p;}
 const CheckpointJson& at(const std::string&k)const{auto i=object().find(k);if(i==object().end())throw std::invalid_argument("checkpoint field missing: "+k);return i->second;}
 const std::string& string()const{auto p=std::get_if<std::string>(&value);if(!p)throw std::invalid_argument("checkpoint string expected");return *p;}
 bool boolean()const{auto p=std::get_if<bool>(&value);if(!p)throw std::invalid_argument("checkpoint boolean expected");return *p;}
 bool null()const{return std::holds_alternative<std::nullptr_t>(value);}
 double number()const{auto p=std::get_if<Number>(&value);if(!p)throw std::invalid_argument("checkpoint number expected");std::size_t n=0;double x=std::stod(p->raw,&n);if(n!=p->raw.size()||!std::isfinite(x))throw std::invalid_argument("invalid checkpoint number");return x;}
 std::uint64_t uint()const{auto p=std::get_if<Number>(&value);if(!p||p->raw.empty()||p->raw.front()=='-')throw std::invalid_argument("checkpoint unsigned integer expected");std::size_t n=0;auto x=std::stoull(p->raw,&n);if(n!=p->raw.size()||p->raw.find_first_of(".eE")!=std::string::npos)throw std::invalid_argument("invalid checkpoint unsigned integer");return x;}
};
class CheckpointJsonParser {
public:
 explicit CheckpointJsonParser(const std::string&s):s_(s){if(s.size()>128u*1024u*1024u)throw std::invalid_argument("checkpoint payload exceeds import limit");}
 CheckpointJson parse(){auto v=read(0);ws();if(p_!=s_.size())throw std::invalid_argument("trailing checkpoint JSON data");return v;}
private:
 void ws(){while(p_<s_.size()&&(s_[p_]==' '||s_[p_]=='\n'||s_[p_]=='\r'||s_[p_]=='\t'))++p_;}
 bool take(char c){ws();if(p_<s_.size()&&s_[p_]==c){++p_;return true;}return false;}
 void expect(char c){if(!take(c))throw std::invalid_argument("malformed checkpoint JSON");}
 unsigned hex4(){if(p_+4>s_.size())throw std::invalid_argument("truncated checkpoint unicode escape");unsigned x=0;for(int i=0;i<4;++i){char c=s_[p_++];x<<=4;if(c>='0'&&c<='9')x|=c-'0';else if(c>='a'&&c<='f')x|=c-'a'+10;else if(c>='A'&&c<='F')x|=c-'A'+10;else throw std::invalid_argument("invalid checkpoint unicode escape");}return x;}
 static void utf8(std::string&o,unsigned x){if(x<=127)o.push_back(char(x));else if(x<=2047){o.push_back(char(0xc0|(x>>6)));o.push_back(char(0x80|(x&63)));}else if(x<=65535){o.push_back(char(0xe0|(x>>12)));o.push_back(char(0x80|((x>>6)&63)));o.push_back(char(0x80|(x&63)));}else{o.push_back(char(0xf0|(x>>18)));o.push_back(char(0x80|((x>>12)&63)));o.push_back(char(0x80|((x>>6)&63)));o.push_back(char(0x80|(x&63)));}}
 std::string string(){expect('"');std::string o;while(p_<s_.size()){unsigned char c=s_[p_++];if(c=='"')return o;if(c<32)throw std::invalid_argument("checkpoint JSON control byte");if(c!='\\'){o.push_back(char(c));continue;}if(p_==s_.size())throw std::invalid_argument("truncated checkpoint escape");char e=s_[p_++];switch(e){case '"':o.push_back('"');break;case '\\':o.push_back('\\');break;case '/':o.push_back('/');break;case 'b':o.push_back('\b');break;case 'f':o.push_back('\f');break;case 'n':o.push_back('\n');break;case 'r':o.push_back('\r');break;case 't':o.push_back('\t');break;case 'u':{unsigned cp=hex4();if(cp>=0xd800&&cp<=0xdbff){if(p_+2>s_.size()||s_[p_]!='\\'||s_[p_+1]!='u')throw std::invalid_argument("unpaired checkpoint surrogate");p_+=2;unsigned lo=hex4();if(lo<0xdc00||lo>0xdfff)throw std::invalid_argument("invalid checkpoint surrogate");cp=0x10000+((cp-0xd800)<<10)+(lo-0xdc00);}else if(cp>=0xdc00&&cp<=0xdfff)throw std::invalid_argument("unpaired checkpoint surrogate");utf8(o,cp);break;}default:throw std::invalid_argument("invalid checkpoint escape");}}throw std::invalid_argument("unterminated checkpoint string");}
 CheckpointJson read(unsigned depth){if(depth>96)throw std::invalid_argument("checkpoint JSON nesting limit");ws();if(p_>=s_.size())throw std::invalid_argument("truncated checkpoint JSON");char c=s_[p_];if(c=='"'){CheckpointJson v;v.value=string();return v;}if(c=='{'){++p_;CheckpointJson::Object o;if(take('}')){CheckpointJson v;v.value=std::move(o);return v;}for(;;){auto k=string();expect(':');auto v=read(depth+1);if(!o.emplace(k,std::move(v)).second)throw std::invalid_argument("duplicate checkpoint JSON key");if(take('}'))break;expect(',');}CheckpointJson v;v.value=std::move(o);return v;}if(c=='['){++p_;CheckpointJson::Array a;if(take(']')){CheckpointJson v;v.value=std::move(a);return v;}for(;;){a.push_back(read(depth+1));if(take(']'))break;expect(',');}CheckpointJson v;v.value=std::move(a);return v;}if(s_.compare(p_,4,"true")==0){p_+=4;CheckpointJson v;v.value=true;return v;}if(s_.compare(p_,5,"false")==0){p_+=5;CheckpointJson v;v.value=false;return v;}if(s_.compare(p_,4,"null")==0){p_+=4;return CheckpointJson{};}std::size_t b=p_;if(c=='-')++p_;if(p_>=s_.size())throw std::invalid_argument("invalid checkpoint number");if(s_[p_]=='0')++p_;else{if(s_[p_]<'1'||s_[p_]>'9')throw std::invalid_argument("invalid checkpoint number");while(p_<s_.size()&&s_[p_]>='0'&&s_[p_]<='9')++p_;}if(p_<s_.size()&&s_[p_]=='.'){++p_;std::size_t q=p_;while(p_<s_.size()&&s_[p_]>='0'&&s_[p_]<='9')++p_;if(q==p_)throw std::invalid_argument("invalid checkpoint fraction");}if(p_<s_.size()&&(s_[p_]=='e'||s_[p_]=='E')){++p_;if(p_<s_.size()&&(s_[p_]=='+'||s_[p_]=='-'))++p_;std::size_t q=p_;while(p_<s_.size()&&s_[p_]>='0'&&s_[p_]<='9')++p_;if(q==p_)throw std::invalid_argument("invalid checkpoint exponent");}CheckpointJson v;v.value=CheckpointJson::Number{s_.substr(b,p_-b)};return v;}
 const std::string&s_;std::size_t p_=0;
};
void exact_keys(const CheckpointJson&j,std::initializer_list<const char*> names){
 std::set<std::string> expected;for(auto name:names)expected.insert(name);
 const auto&actual=j.object();if(actual.size()!=expected.size())throw std::invalid_argument("checkpoint object has missing or unknown fields");
 for(const auto&field:actual)if(!expected.count(field.first))throw std::invalid_argument("unknown checkpoint object field: "+field.first);
}
std::vector<double> doubles(const CheckpointJson&j){std::vector<double>v;for(const auto&x:j.array())v.push_back(x.number());return v;}
std::vector<std::string> strings(const CheckpointJson&j){std::vector<std::string>v;for(const auto&x:j.array())v.push_back(x.string());return v;}
std::optional<double> optional_double(const CheckpointJson&j){if(j.null())return std::nullopt;return j.number();}
std::optional<std::string> optional_string(const CheckpointJson&j){if(j.null())return std::nullopt;return j.string();}
std::pair<std::string,std::string> string_pair(const CheckpointJson&j){const auto&a=j.array();if(a.size()!=2)throw std::invalid_argument("checkpoint pair must contain two values");return {a[0].string(),a[1].string()};}
ana::neural::SemanticRelationBatch semantic_batch(const CheckpointJson&j){
 exact_keys(j,{"retrieval_status","total_count","overflow_count","overflow","records","inverse_rules","composition_rules","functional_predicates","conflicts"});
 ana::neural::SemanticRelationBatch b;b.retrieval_status=j.at("retrieval_status").string();
 if(b.retrieval_status!="NoResult"&&b.retrieval_status!="Unique"&&b.retrieval_status!="Ambiguous"&&b.retrieval_status!="Conflict")throw std::invalid_argument("invalid checkpoint semantic retrieval status");
 b.total_count=static_cast<std::size_t>(j.at("total_count").uint());b.overflow_count=static_cast<std::size_t>(j.at("overflow_count").uint());b.overflow=j.at("overflow").boolean();
 std::set<std::string> fact_ids;
 for(const auto&x:j.at("records").array()){exact_keys(x,{"fact_id","subject","predicate","object","evidence_id","event_time","observed_time","valid_until_available","valid_until","supersedes_available","supersedes","active","context_available"});ana::neural::SemanticRelationRecord r;r.fact_id=x.at("fact_id").string();r.subject=x.at("subject").string();r.predicate=x.at("predicate").string();r.object=x.at("object").string();r.evidence_id=x.at("evidence_id").string();r.event_time=x.at("event_time").number();r.observed_time=x.at("observed_time").number();r.valid_until_available=x.at("valid_until_available").boolean();if(!x.at("valid_until").null())r.valid_until=x.at("valid_until").number();r.supersedes_available=x.at("supersedes_available").boolean();if(!x.at("supersedes").null())r.supersedes=x.at("supersedes").string();r.active=x.at("active").boolean();r.context_available=x.at("context_available").boolean();if(r.fact_id.empty()||!fact_ids.insert(r.fact_id).second)throw std::invalid_argument("duplicate/empty semantic fact ID in checkpoint");b.records.push_back(std::move(r));}
 if(b.total_count<b.records.size()||b.overflow!=(b.overflow_count>0))throw std::invalid_argument("checkpoint semantic batch count/overflow mismatch");
 std::set<std::pair<std::string,std::string>> inverse_pairs;
 for(const auto&x:j.at("inverse_rules").array()){auto p=string_pair(x);if(!inverse_pairs.insert(p).second)throw std::invalid_argument("duplicate semantic inverse rule");b.inverse_rules.push_back(std::move(p));}
 std::set<std::pair<std::string,std::string>> composition_pairs;
 for(const auto&x:j.at("composition_rules").array()){exact_keys(x,{"left","right","result"});ana::neural::SemanticRelationBatch::CompositionRule r;r.left_predicate=x.at("left").string();r.right_predicate=x.at("right").string();r.result_predicate=x.at("result").string();if(!composition_pairs.emplace(r.left_predicate,r.right_predicate).second)throw std::invalid_argument("duplicate semantic composition rule");b.composition_rules.push_back(std::move(r));}
 b.functional_predicates=strings(j.at("functional_predicates"));{std::set<std::string> unique(b.functional_predicates.begin(),b.functional_predicates.end());if(unique.size()!=b.functional_predicates.size())throw std::invalid_argument("duplicate semantic functional predicate");}
 for(const auto&x:j.at("conflicts").array())b.conflicts.push_back(string_pair(x));return b;
}
ana::runtime::CycleTrace cycle_trace(const CheckpointJson&j){
 exact_keys(j,{"cycle_id","observation_id","source_id","config_hash","seed","event_time","relational_query","observed_time","processing_time","observation_features","temporal_readout","neural_input","semantic_projection","semantic_projection_version","semantic_projection_token_count","semantic_projection_collision_count","neural_output","retrieved_fact_ids","retrieval_status","relational_conflicts","semantic_relations","temporal_executed","relational_executed","neural_executed","error"});
 using namespace ana::runtime;CycleTrace t;t.cycle_id=j.at("cycle_id").string();t.observation_id=j.at("observation_id").string();t.source_id=j.at("source_id").string();t.config_hash=j.at("config_hash").string();t.seed=j.at("seed").uint();t.event_time=optional_double(j.at("event_time"));
 const auto&q=j.at("relational_query");exact_keys(q,{"subject","predicate","object","source_evidence_id","as_of"});t.relational_query.subject=optional_string(q.at("subject"));t.relational_query.predicate=optional_string(q.at("predicate"));t.relational_query.object=optional_string(q.at("object"));t.relational_query.source_evidence_id=optional_string(q.at("source_evidence_id"));t.relational_query.as_of=optional_double(q.at("as_of"));
 t.observed_time=j.at("observed_time").number();t.processing_time=j.at("processing_time").number();t.observation_features=doubles(j.at("observation_features"));t.temporal_readout=doubles(j.at("temporal_readout"));t.neural_input=doubles(j.at("neural_input"));t.semantic_projection=doubles(j.at("semantic_projection"));t.semantic_projection_version=j.at("semantic_projection_version").string();t.semantic_projection_token_count=static_cast<std::size_t>(j.at("semantic_projection_token_count").uint());t.semantic_projection_collision_count=static_cast<std::size_t>(j.at("semantic_projection_collision_count").uint());t.neural_output=doubles(j.at("neural_output"));t.retrieved_fact_ids=strings(j.at("retrieved_fact_ids"));
 const auto status=j.at("retrieval_status").uint();if(status>3)throw std::invalid_argument("invalid checkpoint retrieval status");t.retrieval_status=static_cast<ana::relational::RetrievalStatus>(status);
 for(const auto&x:j.at("relational_conflicts").array())t.relational_conflicts.push_back(string_pair(x));t.semantic_relations=semantic_batch(j.at("semantic_relations"));
 t.temporal_executed=j.at("temporal_executed").boolean();t.relational_executed=j.at("relational_executed").boolean();t.neural_executed=j.at("neural_executed").boolean();t.error=j.at("error").string();return t;
}
}
LearningDisabledOrchestrator::Checkpoint parse_checkpoint_json(const std::string&json){
 const auto root=CheckpointJsonParser(json).parse();
 LearningDisabledOrchestrator::Checkpoint cp;
 const auto& fields=root.object();const bool legacy=!fields.count("schema_version");
 const std::set<std::string> allowed={"schema_version","temporal","relational_schema","relation_count","relations","neural_parameter_version","last_processing_time","has_last_trace","last_trace"};
 if(fields.size()!=(legacy?allowed.size()-1:allowed.size()))throw std::invalid_argument("checkpoint has missing or unknown top-level fields");
 for(const auto&field:fields)if(!allowed.count(field.first))throw std::invalid_argument("unknown checkpoint field: "+field.first);
 if(!legacy&&root.at("schema_version").uint()!=1)throw std::invalid_argument("unsupported checkpoint schema version");
 const auto&t=root.at("temporal");exact_keys(t,{"dimension","channels","dt","leak","mode","gamma","weights","u","chi","time"});auto&ts=cp.temporal;
 const auto dim=t.at("dimension").uint(),channels=t.at("channels").uint();if(dim>std::numeric_limits<std::size_t>::max()||channels>std::numeric_limits<std::size_t>::max())throw std::invalid_argument("checkpoint dimensions overflow");
 ts.config.dimension=static_cast<std::size_t>(dim);ts.config.channels=static_cast<std::size_t>(channels);ts.config.dt=t.at("dt").number();ts.config.leak=t.at("leak").number();auto mode=t.at("mode").uint();if(mode>1)throw std::invalid_argument("checkpoint temporal mode invalid");ts.config.mode=static_cast<ana::Mode>(mode);
 ts.kernel.gamma=doubles(t.at("gamma"));ts.kernel.weights=doubles(t.at("weights"));ts.state.u=doubles(t.at("u"));ts.state.chi=doubles(t.at("chi"));ts.state.time=t.at("time").number();
 const auto&s=root.at("relational_schema");exact_keys(s,{"inverses","compositions","functional_predicates"});for(const auto&x:s.at("inverses").object())cp.relational.schema.inverses.emplace(x.first,x.second.string());
 for(const auto&x:s.at("compositions").array()){exact_keys(x,{"left","right","result"});if(!cp.relational.schema.compositions.emplace(std::make_pair(x.at("left").string(),x.at("right").string()),x.at("result").string()).second)throw std::invalid_argument("duplicate checkpoint composition rule");}
 cp.relational.schema.functional_predicates=strings(s.at("functional_predicates"));{std::set<std::string> unique(cp.relational.schema.functional_predicates.begin(),cp.relational.schema.functional_predicates.end());if(unique.size()!=cp.relational.schema.functional_predicates.size())throw std::invalid_argument("duplicate checkpoint functional predicate");}
 const auto&relations=root.at("relations").array();if(root.at("relation_count").uint()!=relations.size())throw std::invalid_argument("checkpoint relation count mismatch");
 for(const auto&x:relations){exact_keys(x,{"id","subject","predicate","object","evidence","event_time","observed_time","valid_until","supersedes","active"});ana::relational::RelationFact f;f.id=x.at("id").string();f.subject=x.at("subject").string();f.predicate=x.at("predicate").string();f.object=x.at("object").string();f.source_evidence_id=x.at("evidence").string();f.event_time=x.at("event_time").number();f.observed_time=x.at("observed_time").number();f.valid_until=optional_double(x.at("valid_until"));f.supersedes=optional_string(x.at("supersedes"));if(!cp.relational.activation.emplace(f.id,x.at("active").boolean()).second)throw std::invalid_argument("duplicate checkpoint relation ID");cp.relational.facts.push_back(std::move(f));}
 cp.neural_parameter_version=root.at("neural_parameter_version").string();cp.last_processing_time=root.at("last_processing_time").number();cp.has_last_trace=root.at("has_last_trace").boolean();
 if(cp.has_last_trace){if(root.at("last_trace").null())throw std::invalid_argument("checkpoint claims a missing last trace");cp.last_trace=cycle_trace(root.at("last_trace"));}else if(!root.at("last_trace").null())throw std::invalid_argument("checkpoint contains a trace while has_last_trace is false");
 if(cp.neural_parameter_version.empty()||cp.last_processing_time < -1.0)throw std::invalid_argument("checkpoint identity/time invalid");
 return cp;
}
void restore_checkpoint_json(const std::string&json,LearningDisabledOrchestrator&orchestrator){auto cp=parse_checkpoint_json(json);orchestrator.restore(cp);}


namespace {
bool checkpoint_digest_shape(const std::string& value) {
 return value.size()==64 && std::all_of(value.begin(),value.end(),[](unsigned char c){
  return (c>='0'&&c<='9')||(c>='a'&&c<='f');
 });
}
bool checkpoint_safe_id(const std::string& value) {
 return !value.empty() && std::all_of(value.begin(),value.end(),[](unsigned char c){
  return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.';
 });
}
const char* availability_name(CheckpointSectionAvailability value) {
 switch(value) {
 case CheckpointSectionAvailability::Available:return "AVAILABLE";
 case CheckpointSectionAvailability::NotApplicable:return "NOT_APPLICABLE";
 case CheckpointSectionAvailability::Unavailable:return "UNAVAILABLE";
 }
 throw std::invalid_argument("unknown checkpoint section availability");
}
CheckpointSectionAvailability parse_availability(const std::string& value) {
 if(value=="AVAILABLE")return CheckpointSectionAvailability::Available;
 if(value=="NOT_APPLICABLE")return CheckpointSectionAvailability::NotApplicable;
 if(value=="UNAVAILABLE")return CheckpointSectionAvailability::Unavailable;
 throw std::invalid_argument("invalid checkpoint section availability");
}
void sync_checkpoint_path(const std::filesystem::path& path, bool directory) {
#if defined(__unix__) || defined(__APPLE__)
 const int flags=directory?O_RDONLY:(O_RDONLY);
 const int fd=::open(path.c_str(),flags);
 if(fd<0)throw std::runtime_error("cannot open checkpoint path for sync: "+path.string());
 const int result=::fsync(fd);const int saved=errno;::close(fd);
 if(result!=0)throw std::runtime_error("checkpoint fsync failed: "+std::to_string(saved));
#else
 (void)path;(void)directory;
#endif
}
void write_checkpoint_atomic(const std::filesystem::path& path,const std::string& bytes) {
 std::filesystem::create_directories(path.parent_path());
 auto temp=path;temp += ".tmp";
 std::error_code ec;std::filesystem::remove(temp,ec);
 {
  std::ofstream out(temp,std::ios::binary|std::ios::trunc);
  if(!out)throw std::runtime_error("cannot create checkpoint temporary file: "+temp.string());
  out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));out.flush();
  if(!out)throw std::runtime_error("checkpoint write/flush failed: "+temp.string());
 }
 sync_checkpoint_path(temp,false);
 std::filesystem::rename(temp,path);
 sync_checkpoint_path(path.parent_path(),true);
}
std::string read_checkpoint_file(const std::filesystem::path& path,std::uint64_t max_bytes) {
 std::error_code ec;const auto size=std::filesystem::file_size(path,ec);
 if(ec)throw std::runtime_error("cannot stat checkpoint file: "+path.string());
 if(size>max_bytes)throw std::invalid_argument("checkpoint file exceeds read limit");
 std::ifstream in(path,std::ios::binary);
 if(!in)throw std::runtime_error("cannot open checkpoint file: "+path.string());
 std::string bytes(static_cast<std::size_t>(size),'\0');
 if(size && !in.read(&bytes[0],static_cast<std::streamsize>(size)))
  throw std::runtime_error("checkpoint file read failed: "+path.string());
 return bytes;
}
std::size_t checked_dimension(const CheckpointJson& value) {
 const auto n=value.uint();
 if(n>std::numeric_limits<std::size_t>::max())throw std::invalid_argument("neural checkpoint dimension overflow");
 return static_cast<std::size_t>(n);
}
ana::neural::ResidualMlpParameters parse_numeric_parameters(const CheckpointJson& value,bool with_kind=false) {
 if(with_kind)exact_keys(value,{"kind","input_dim","hidden_dim","output_dim","version","w1","b1","w2","b2","residual_projection"});
 else exact_keys(value,{"input_dim","hidden_dim","output_dim","version","w1","b1","w2","b2","residual_projection"});
 ana::neural::ResidualMlpParameters p;
 p.input_dim=checked_dimension(value.at("input_dim"));p.hidden_dim=checked_dimension(value.at("hidden_dim"));
 p.output_dim=checked_dimension(value.at("output_dim"));p.version=value.at("version").string();
 p.w1=doubles(value.at("w1"));p.b1=doubles(value.at("b1"));p.w2=doubles(value.at("w2"));
 p.b2=doubles(value.at("b2"));p.residual_projection=doubles(value.at("residual_projection"));
 return p;
}
}
std::unique_ptr<ana::neural::NeuralProcessor> parse_neural_processor_checkpoint_json(const std::string& json) {
 const auto root=CheckpointJsonParser(json).parse();
 const auto kind=root.at("kind").string();
 if(kind=="ResidualMlp") {
  exact_keys(root,{"kind","input_dim","hidden_dim","output_dim","version","w1","b1","w2","b2","residual_projection"});
  return std::make_unique<ana::neural::ResidualMlp>(parse_numeric_parameters(root,true));
 }
 if(kind=="SemanticAwareResidualMlp") {
  exact_keys(root,{"kind","numeric","semantic_dim","semantic_version","semantic_w1","semantic_residual_projection"});
  ana::neural::SemanticAwareResidualMlpParameters p;
  p.numeric=parse_numeric_parameters(root.at("numeric"));p.semantic_dim=checked_dimension(root.at("semantic_dim"));
  p.semantic_version=root.at("semantic_version").string();p.semantic_w1=doubles(root.at("semantic_w1"));
  p.semantic_residual_projection=doubles(root.at("semantic_residual_projection"));
  return std::make_unique<ana::neural::SemanticAwareResidualMlp>(std::move(p));
 }
 throw std::invalid_argument("unsupported neural processor checkpoint kind");
}
const std::vector<std::string>& DevelopmentalCheckpointStore::required_sections() {
 static const std::vector<std::string> names={
  "neural_parameters","optimizer_state","soe_runtime","soe_tail_manifest",
  "hlg_context_manifest","hlg_trajectory_manifest","experience_lineage",
  "rng_continuation","run_provenance"};
 return names;
}
void CheckpointContinuationMetadata::validate() const {
 if(schema_version!=1||experiment_id.empty()||stream_id.empty()||next_encounter_sequence==0||
    task_provider_id.empty()||generator_version.empty()||source_revision.empty()||
    config_fingerprint.empty()||condition_id.empty())
  throw std::invalid_argument("checkpoint continuation identity/scheduler metadata is incomplete");
 if(!checkpoint_digest_shape(dataset_manifest_digest)||!checkpoint_digest_shape(split_manifest_digest)||
    !checkpoint_digest_shape(scheduler_state_digest)||scheduler_state_payload.empty()||
    ana::protocol::sha256_hex(scheduler_state_payload)!=scheduler_state_digest)
  throw std::invalid_argument("checkpoint continuation dataset/split/scheduler digest is invalid");
 if(global_rng_state_available) {
  if(global_rng_algorithm.empty()||global_rng_state.empty()||!checkpoint_digest_shape(global_rng_state_digest)||
     ana::protocol::sha256_hex(global_rng_state)!=global_rng_state_digest||!global_rng_not_applicable_reason.empty())
   throw std::invalid_argument("checkpoint global RNG state is incomplete or inconsistent");
 } else if(!global_rng_algorithm.empty()||!global_rng_state.empty()||!global_rng_state_digest.empty()||
           global_rng_not_applicable_reason.empty()) {
  throw std::invalid_argument("global RNG NOT_APPLICABLE state requires a reason and no fabricated RNG payload");
 }
 std::uint64_t previous_sequence=0;
 for(const auto& seed:encounter_seeds) {
  if(seed.encounter_sequence==0||seed.encounter_sequence>=next_encounter_sequence||
     seed.encounter_sequence<=previous_sequence||seed.task_id.empty())
   throw std::invalid_argument("checkpoint per-encounter seed lineage is invalid or unordered");
  previous_sequence=seed.encounter_sequence;
 }
 if(next_encounter_sequence>1&&encounter_seeds.empty())
  throw std::invalid_argument("checkpoint continuation lacks per-encounter seed lineage");
}
std::string CheckpointContinuationMetadata::canonical_json() const {
 validate();std::ostringstream out;out.imbue(std::locale::classic());
 out<<"{\"schema_version\":"<<schema_version
    <<",\"experiment_id\":"<<quoted_json(experiment_id)
    <<",\"stream_id\":"<<quoted_json(stream_id)
    <<",\"next_encounter_sequence\":"<<next_encounter_sequence
    <<",\"task_provider_id\":"<<quoted_json(task_provider_id)
    <<",\"generator_version\":"<<quoted_json(generator_version)
    <<",\"dataset_manifest_digest\":"<<quoted_json(dataset_manifest_digest)
    <<",\"split_manifest_digest\":"<<quoted_json(split_manifest_digest)
    <<",\"source_revision\":"<<quoted_json(source_revision)
    <<",\"config_fingerprint\":"<<quoted_json(config_fingerprint)
    <<",\"condition_id\":"<<quoted_json(condition_id)
    <<",\"global_rng_state_available\":"<<(global_rng_state_available?"true":"false")
    <<",\"global_rng_algorithm\":"<<quoted_json(global_rng_algorithm)
    <<",\"global_rng_state\":"<<quoted_json(global_rng_state)
    <<",\"global_rng_state_digest\":"<<quoted_json(global_rng_state_digest)
    <<",\"global_rng_not_applicable_reason\":"<<quoted_json(global_rng_not_applicable_reason)
    <<",\"encounter_seeds\":[";
 for(std::size_t i=0;i<encounter_seeds.size();++i){if(i)out<<',';
  const auto& seed=encounter_seeds[i];
  out<<"{\"encounter_sequence\":"<<seed.encounter_sequence
     <<",\"task_id\":"<<quoted_json(seed.task_id)<<",\"seed\":"<<seed.seed<<'}';
 }
 out<<"],\"scheduler_state_payload\":"<<quoted_json(scheduler_state_payload)
    <<",\"scheduler_state_digest\":"<<quoted_json(scheduler_state_digest)<<'}';
 return out.str();
}
CheckpointContinuationMetadata parse_checkpoint_continuation_json(const std::string& json) {
 const auto root=CheckpointJsonParser(json).parse();
 exact_keys(root,{"schema_version","experiment_id","stream_id","next_encounter_sequence",
  "task_provider_id","generator_version","dataset_manifest_digest","split_manifest_digest",
  "source_revision","config_fingerprint","condition_id","global_rng_state_available",
  "global_rng_algorithm","global_rng_state","global_rng_state_digest","global_rng_not_applicable_reason",
  "encounter_seeds","scheduler_state_payload","scheduler_state_digest"});
 CheckpointContinuationMetadata result;
 const auto schema=root.at("schema_version").uint();
 if(schema>std::numeric_limits<std::uint32_t>::max())throw std::invalid_argument("checkpoint continuation schema overflow");
 result.schema_version=static_cast<std::uint32_t>(schema);
 result.experiment_id=root.at("experiment_id").string();result.stream_id=root.at("stream_id").string();
 result.next_encounter_sequence=root.at("next_encounter_sequence").uint();
 result.task_provider_id=root.at("task_provider_id").string();result.generator_version=root.at("generator_version").string();
 result.dataset_manifest_digest=root.at("dataset_manifest_digest").string();result.split_manifest_digest=root.at("split_manifest_digest").string();
 result.source_revision=root.at("source_revision").string();result.config_fingerprint=root.at("config_fingerprint").string();
 result.condition_id=root.at("condition_id").string();result.global_rng_state_available=root.at("global_rng_state_available").boolean();
 result.global_rng_algorithm=root.at("global_rng_algorithm").string();result.global_rng_state=root.at("global_rng_state").string();
 result.global_rng_state_digest=root.at("global_rng_state_digest").string();
 result.global_rng_not_applicable_reason=root.at("global_rng_not_applicable_reason").string();
 for(const auto& item:root.at("encounter_seeds").array()){
  exact_keys(item,{"encounter_sequence","task_id","seed"});
  result.encounter_seeds.push_back({item.at("encounter_sequence").uint(),item.at("task_id").string(),item.at("seed").uint()});
 }
 result.scheduler_state_payload=root.at("scheduler_state_payload").string();
 result.scheduler_state_digest=root.at("scheduler_state_digest").string();
 result.validate();
 if(result.canonical_json()!=json)throw std::invalid_argument("checkpoint continuation metadata is not canonical JSON");
 return result;
}
std::string DevelopmentalCheckpointManifest::canonical_json(bool include_digest) const {
 std::ostringstream out;out.imbue(std::locale::classic());
 out<<"{\"schema_version\":"<<schema_version
    <<",\"checkpoint_id\":"<<quoted_json(checkpoint_id)
    <<",\"parent_checkpoint_id\":"<<(parent_checkpoint_id.empty()?"null":quoted_json(parent_checkpoint_id))
    <<",\"source_revision\":"<<quoted_json(source_revision)
    <<",\"architecture_version\":"<<quoted_json(architecture_version)
    <<",\"parameter_version\":"<<quoted_json(parameter_version)
    <<",\"config_fingerprint\":"<<quoted_json(config_fingerprint)
    <<",\"condition_id\":"<<quoted_json(condition_id)
    <<",\"experience_ledger_digest\":"<<quoted_json(experience_ledger_digest)
    <<",\"integration_ledger_digest\":"<<quoted_json(integration_ledger_digest)
    <<",\"history_index_digest\":"<<quoted_json(history_index_digest)
    <<",\"hlg_source_revision\":"<<quoted_json(hlg_source_revision)
    <<",\"sections\":[";
 for(std::size_t i=0;i<sections.size();++i) {
  if(i)out<<',';
  const auto& section=sections[i];
  out<<"{\"name\":"<<quoted_json(section.name)
     <<",\"availability\":"<<quoted_json(availability_name(section.availability))
     <<",\"digest_sha256\":"<<quoted_json(section.digest_sha256)
     <<",\"payload_bytes\":"<<section.payload_bytes<<'}';
 }
 out<<']';
 if(include_digest)out<<",\"integrity_sha256\":"<<quoted_json(integrity_sha256);
 out<<'}';return out.str();
}
void DevelopmentalCheckpointManifest::seal() {
 integrity_sha256=ana::protocol::sha256_hex(canonical_json(false));verify();
}
void DevelopmentalCheckpointManifest::verify() const {
 if(schema_version!=1||!checkpoint_safe_id(checkpoint_id)||source_revision.empty()||
    architecture_version.empty()||parameter_version.empty()||config_fingerprint.empty()||condition_id.empty()||
    !checkpoint_digest_shape(experience_ledger_digest)||!checkpoint_digest_shape(integration_ledger_digest)||
    !checkpoint_digest_shape(history_index_digest)||hlg_source_revision.empty())
  throw std::invalid_argument("developmental checkpoint manifest identity/provenance is incomplete");
 if(!parent_checkpoint_id.empty()&&(!checkpoint_safe_id(parent_checkpoint_id)||parent_checkpoint_id==checkpoint_id))
  throw std::invalid_argument("developmental checkpoint parent identity is invalid");
 if(sections.size()!=DevelopmentalCheckpointStore::required_sections().size())
  throw std::invalid_argument("developmental checkpoint section set is incomplete");
 std::map<std::string,bool> seen;
 for(const auto& section:sections) {
  if(section.name.empty()||!checkpoint_digest_shape(section.digest_sha256)||!section.payload_bytes||
     !seen.emplace(section.name,true).second)
   throw std::invalid_argument("developmental checkpoint section identity/digest/size is invalid");
  (void)availability_name(section.availability);
  if(section.availability==CheckpointSectionAvailability::NotApplicable&&section.name!="optimizer_state")
   throw std::invalid_argument("NOT_APPLICABLE is reserved for optimizer_state");
 }
 for(const auto& name:DevelopmentalCheckpointStore::required_sections())
  if(!seen.count(name))throw std::invalid_argument("developmental checkpoint required section missing: "+name);
 if(!checkpoint_digest_shape(integrity_sha256)||
    ana::protocol::sha256_hex(canonical_json(false))!=integrity_sha256)
  throw std::invalid_argument("developmental checkpoint manifest SHA-256 verification failed");
}
bool DevelopmentalCheckpointManifest::restorable() const noexcept {
 for(const auto& section:sections)
  if(section.availability==CheckpointSectionAvailability::Unavailable)return false;
 return true;
}
DevelopmentalCheckpointStore::DevelopmentalCheckpointStore(std::filesystem::path root):root_(std::move(root)) {
 if(root_.empty())throw std::invalid_argument("developmental checkpoint root is required");
}
std::filesystem::path DevelopmentalCheckpointStore::object_path(const std::string& digest) const {
 if(!checkpoint_digest_shape(digest))throw std::invalid_argument("invalid checkpoint object digest");
 return root_/"objects"/digest.substr(0,2)/digest;
}
std::filesystem::path DevelopmentalCheckpointStore::manifest_path(const std::string& id) const {
 if(!checkpoint_safe_id(id))throw std::invalid_argument("invalid checkpoint ID");
 return root_/"manifests"/(id+".json");
}
DevelopmentalCheckpointManifest DevelopmentalCheckpointStore::commit(
 DevelopmentalCheckpointManifest manifest,
 const std::map<std::string,DevelopmentalCheckpointSectionInput>& inputs) const {
 if(inputs.size()!=required_sections().size())throw std::invalid_argument("checkpoint payload set must contain every required section exactly once");
 const auto continuation_input=inputs.find("rng_continuation");
 if(continuation_input==inputs.end()||continuation_input->second.payload.empty())
  throw std::invalid_argument("checkpoint continuation metadata is required");
 const auto continuation=parse_checkpoint_continuation_json(continuation_input->second.payload);
 if(continuation.source_revision!=manifest.source_revision||
    continuation.config_fingerprint!=manifest.config_fingerprint||
    continuation.condition_id!=manifest.condition_id)
  throw std::invalid_argument("checkpoint continuation metadata does not match manifest source/configuration/condition");
 if(!manifest.parent_checkpoint_id.empty()) {
  const auto parent=load_manifest(manifest.parent_checkpoint_id);
  if(!parent.restorable())throw std::invalid_argument("checkpoint parent is incomplete and cannot be forked");
  verify(parent);
  std::set<std::string> ancestry;
  auto cursor=parent.checkpoint_id;
  while(!cursor.empty()) {
   if(cursor==manifest.checkpoint_id||!ancestry.insert(cursor).second)
    throw std::invalid_argument("checkpoint parent lineage contains a cycle");
   cursor=load_manifest(cursor).parent_checkpoint_id;
  }
 }
 manifest.sections.clear();
 for(const auto& name:required_sections()) {
  auto it=inputs.find(name);
  if(it==inputs.end()||it->second.payload.empty())throw std::invalid_argument("checkpoint payload missing/empty: "+name);
  const auto& bytes=it->second.payload;
  if(it->second.availability==CheckpointSectionAvailability::NotApplicable&&
     (name!="optimizer_state"||bytes.find("NOT_PRESENT")==std::string::npos))
   throw std::invalid_argument("NOT_APPLICABLE checkpoint payload requires an explicit not-present declaration");
  const auto digest=ana::protocol::sha256_hex(bytes);
  auto path=object_path(digest);
  if(std::filesystem::exists(path)) {
   const auto existing=read_checkpoint_file(path,512u*1024u*1024u);
   if(existing.size()!=bytes.size()||ana::protocol::sha256_hex(existing)!=digest)
    throw std::runtime_error("existing content-addressed checkpoint object failed integrity verification");
  } else write_checkpoint_atomic(path,bytes);
  manifest.sections.push_back({name,it->second.availability,digest,static_cast<std::uint64_t>(bytes.size())});
 }
 manifest.seal();
 const auto target=manifest_path(manifest.checkpoint_id);
 if(std::filesystem::exists(target))throw std::invalid_argument("checkpoint ID already exists; immutable manifests cannot be overwritten");
 write_checkpoint_atomic(target,manifest.canonical_json());
 return manifest;
}
DevelopmentalCheckpointManifest DevelopmentalCheckpointStore::load_manifest(const std::string& id) const {
 const auto bytes=read_checkpoint_file(manifest_path(id),16u*1024u*1024u);
 const auto root=CheckpointJsonParser(bytes).parse();
 exact_keys(root,{"schema_version","checkpoint_id","parent_checkpoint_id","source_revision","architecture_version",
  "parameter_version","config_fingerprint","condition_id","experience_ledger_digest","integration_ledger_digest",
  "history_index_digest","hlg_source_revision","sections","integrity_sha256"});
 DevelopmentalCheckpointManifest m;
 const auto schema=root.at("schema_version").uint();
 if(schema>std::numeric_limits<std::uint32_t>::max())throw std::invalid_argument("checkpoint manifest schema version overflow");
 m.schema_version=static_cast<std::uint32_t>(schema);
 m.checkpoint_id=root.at("checkpoint_id").string();
 if(!root.at("parent_checkpoint_id").null())m.parent_checkpoint_id=root.at("parent_checkpoint_id").string();
 m.source_revision=root.at("source_revision").string();m.architecture_version=root.at("architecture_version").string();
 m.parameter_version=root.at("parameter_version").string();m.config_fingerprint=root.at("config_fingerprint").string();
 m.condition_id=root.at("condition_id").string();m.experience_ledger_digest=root.at("experience_ledger_digest").string();
 m.integration_ledger_digest=root.at("integration_ledger_digest").string();m.history_index_digest=root.at("history_index_digest").string();
 m.hlg_source_revision=root.at("hlg_source_revision").string();m.integrity_sha256=root.at("integrity_sha256").string();
 for(const auto& item:root.at("sections").array()) {
  exact_keys(item,{"name","availability","digest_sha256","payload_bytes"});
  const auto bytes_count=item.at("payload_bytes").uint();
  m.sections.push_back({item.at("name").string(),parse_availability(item.at("availability").string()),
                        item.at("digest_sha256").string(),bytes_count});
 }
 m.verify();
 if(m.checkpoint_id!=id)throw std::invalid_argument("checkpoint manifest path/identity mismatch");
 return m;
}
std::string DevelopmentalCheckpointStore::read_payload(
 const DevelopmentalCheckpointManifest& manifest,const std::string& name) const {
 manifest.verify();
 auto it=std::find_if(manifest.sections.begin(),manifest.sections.end(),[&](const auto& s){return s.name==name;});
 if(it==manifest.sections.end())throw std::out_of_range("checkpoint section not found: "+name);
 const auto bytes=read_checkpoint_file(object_path(it->digest_sha256),512u*1024u*1024u);
 if(bytes.size()!=it->payload_bytes||ana::protocol::sha256_hex(bytes)!=it->digest_sha256)
  throw std::invalid_argument("checkpoint payload SHA-256/size verification failed: "+name);
 return bytes;
}
std::map<std::string,std::string> DevelopmentalCheckpointStore::restore_payloads(
 const DevelopmentalCheckpointManifest& manifest) const {
 verify(manifest);
 if(!manifest.restorable())throw std::invalid_argument("checkpoint is incomplete and cannot be restored");
 std::map<std::string,std::string> result;
 for(const auto& section:manifest.sections)result.emplace(section.name,read_payload(manifest,section.name));
 return result;
}
void DevelopmentalCheckpointStore::verify(const DevelopmentalCheckpointManifest& manifest) const {
 manifest.verify();
 std::string continuation_payload;
 for(const auto& section:manifest.sections) {
  const auto payload=read_payload(manifest,section.name);
  if(section.name=="rng_continuation")continuation_payload=payload;
  if(section.availability==CheckpointSectionAvailability::NotApplicable&&
     (section.name!="optimizer_state"||payload.find("NOT_PRESENT")==std::string::npos))
   throw std::invalid_argument("checkpoint NOT_APPLICABLE payload lacks explicit not-present declaration");
 }
 const auto continuation=parse_checkpoint_continuation_json(continuation_payload);
 if(continuation.source_revision!=manifest.source_revision||
    continuation.config_fingerprint!=manifest.config_fingerprint||
    continuation.condition_id!=manifest.condition_id)
  throw std::invalid_argument("checkpoint continuation metadata does not match manifest source/configuration/condition");
}
DevelopmentalCheckpointResourceStats DevelopmentalCheckpointStore::resource_stats(
 const DevelopmentalCheckpointManifest& manifest) const {
 verify(manifest);
 DevelopmentalCheckpointResourceStats stats;
 stats.section_count=static_cast<std::uint64_t>(manifest.sections.size());
 stats.manifest_bytes=static_cast<std::uint64_t>(manifest.canonical_json().size());
 std::set<std::string> unique_objects;
 for(const auto& section:manifest.sections) {
  const auto payload=read_payload(manifest,section.name);
  const auto bytes=static_cast<std::uint64_t>(payload.size());
  if(bytes!=section.payload_bytes)throw std::invalid_argument("checkpoint payload byte accounting mismatch");
  if(bytes>std::numeric_limits<std::uint64_t>::max()-stats.logical_payload_bytes)
   throw std::overflow_error("checkpoint logical payload byte counter overflow");
  stats.logical_payload_bytes+=bytes;
  if(unique_objects.insert(section.digest_sha256).second) {
   if(bytes>std::numeric_limits<std::uint64_t>::max()-stats.unique_payload_bytes)
    throw std::overflow_error("checkpoint unique payload byte counter overflow");
   stats.unique_payload_bytes+=bytes;++stats.unique_payload_object_count;
  }
 }
 return stats;
}
std::vector<std::string> DevelopmentalCheckpointStore::checkpoint_ids() const {
 const auto directory=root_/"manifests";
 std::error_code error;
 if(!std::filesystem::exists(directory,error)) {
  if(error)throw std::filesystem::filesystem_error("cannot inspect checkpoint manifest directory",directory,error);
  return {};
 }
 std::vector<std::string> ids;
 std::filesystem::directory_iterator iterator(directory,error),last;
 if(error)throw std::filesystem::filesystem_error("cannot enumerate checkpoint manifests",directory,error);
 while(iterator!=last) {
  const auto entry=*iterator;
  if(entry.path().extension()==".json") {
   if(!entry.is_regular_file(error)) {
    if(error)throw std::filesystem::filesystem_error("cannot inspect checkpoint manifest entry",entry.path(),error);
   } else {
    const auto id=entry.path().stem().string();
    (void)load_manifest(id); // A corrupt manifest blocks reconciliation; it is never treated as absent.
    ids.push_back(id);
   }
  }
  iterator.increment(error);
  if(error)throw std::filesystem::filesystem_error("checkpoint manifest enumeration failed",directory,error);
 }
 std::sort(ids.begin(),ids.end());
 return ids;
}
std::vector<std::string> DevelopmentalCheckpointStore::orphan_payload_object_digests() const {
 std::set<std::string> referenced;
 for(const auto& id:checkpoint_ids()) {
  const auto manifest=load_manifest(id);
  verify(manifest); // Any damaged committed checkpoint blocks destructive recovery decisions.
  for(const auto& section:manifest.sections)referenced.insert(section.digest_sha256);
 }
 const auto directory=root_/"objects";
 std::error_code error;
 if(!std::filesystem::exists(directory,error)) {
  if(error)throw std::filesystem::filesystem_error("cannot inspect checkpoint object directory",directory,error);
  return {};
 }
 std::vector<std::string> orphans;
 std::filesystem::recursive_directory_iterator iterator(directory,error),last;
 if(error)throw std::filesystem::filesystem_error("cannot enumerate checkpoint objects",directory,error);
 while(iterator!=last) {
  const auto entry=*iterator;
  if(entry.is_symlink(error)) {
   if(error)throw std::filesystem::filesystem_error("cannot inspect checkpoint object entry",entry.path(),error);
   throw std::invalid_argument("checkpoint object inventory refuses symlink entries");
  }
  if(entry.is_regular_file(error)) {
   if(error)throw std::filesystem::filesystem_error("cannot inspect checkpoint object file",entry.path(),error);
   const auto digest=entry.path().filename().string();
   if(digest.size()>=4&&digest.compare(digest.size()-4,4,".tmp")==0) {
    // Temporary files are inventoried separately; they are never treated as committed objects.
   } else if(!checkpoint_digest_shape(digest)||entry.path().parent_path().filename().string()!=digest.substr(0,2))
    throw std::invalid_argument("checkpoint object path does not match its content digest");
   if(digest.size()>=4&&digest.compare(digest.size()-4,4,".tmp")==0) {
    // The separate temporary-file inventory owns this path.
   } else {
    const auto bytes=read_checkpoint_file(entry.path(),512u*1024u*1024u);
    if(ana::protocol::sha256_hex(bytes)!=digest)
     throw std::runtime_error("checkpoint object inventory found a content-address mismatch");
    if(!referenced.count(digest))orphans.push_back(digest);
   }
  } else if(error) {
   throw std::filesystem::filesystem_error("cannot inspect checkpoint object entry",entry.path(),error);
  }
  iterator.increment(error);
  if(error)throw std::filesystem::filesystem_error("checkpoint object enumeration failed",directory,error);
 }
 std::sort(orphans.begin(),orphans.end());
 return orphans;
}
std::vector<CheckpointTemporaryFileRecord> DevelopmentalCheckpointStore::temporary_checkpoint_files() const {
 std::error_code error;
 if(!std::filesystem::exists(root_,error)) {
  if(error)throw std::filesystem::filesystem_error("cannot inspect checkpoint root",root_,error);
  return {};
 }
 std::vector<CheckpointTemporaryFileRecord> temporary;
 std::filesystem::recursive_directory_iterator iterator(root_,error),last;
 if(error)throw std::filesystem::filesystem_error("cannot enumerate checkpoint root",root_,error);
 while(iterator!=last) {
  const auto entry=*iterator;
  if(entry.is_symlink(error)) {
   if(error)throw std::filesystem::filesystem_error("cannot inspect checkpoint entry",entry.path(),error);
   throw std::invalid_argument("checkpoint temporary inventory refuses symlink entries");
  }
  if(entry.is_regular_file(error)) {
   if(error)throw std::filesystem::filesystem_error("cannot inspect checkpoint file",entry.path(),error);
   const auto name=entry.path().filename().string();
   if(name.size()>=4&&name.compare(name.size()-4,4,".tmp")==0) {
    const auto bytes=read_checkpoint_file(entry.path(),512u*1024u*1024u);
    temporary.push_back({entry.path().lexically_relative(root_).generic_string(),
                         static_cast<std::uint64_t>(bytes.size()),
                         ana::protocol::sha256_hex(bytes)});
   }
  } else if(error) {
   throw std::filesystem::filesystem_error("cannot inspect checkpoint entry",entry.path(),error);
  }
  iterator.increment(error);
  if(error)throw std::filesystem::filesystem_error("checkpoint temporary enumeration failed",root_,error);
 }
 std::sort(temporary.begin(),temporary.end(),[](const auto& a,const auto& b){
  return a.relative_path<b.relative_path;
 });
 return temporary;
}

namespace {
std::vector<std::string> checkpoint_soe_tail_member_ids(
 const DevelopmentalCheckpointStore& checkpoints,const DevelopmentalCheckpointManifest& manifest) {
 const auto bytes=checkpoints.read_payload(manifest,"soe_tail_manifest");
 const auto separator=bytes.find('\n');
 if(separator==std::string::npos||bytes.find('\n',separator+1)!=std::string::npos||separator==0||separator+1>=bytes.size())
  throw std::invalid_argument("checkpoint SOE tail section must contain one canonical tail and one receipt");
 const auto tail_json=bytes.substr(0,separator);
 const auto receipt_json=bytes.substr(separator+1);
 const auto tail=CheckpointJsonParser(tail_json).parse();
 const auto receipt=CheckpointJsonParser(receipt_json).parse();
 exact_keys(tail,{"tail_id","stream_id","first_sequence","last_sequence","members","tombstones","gaps","source_receipt_digest","digest_sha256"});
 exact_keys(receipt,{"request_id","stream_id","current_experience_id","current_sequence","first_sequence","last_sequence","query_identity","access_policy_id","access_policy_version","max_candidates","max_reference_bytes","max_work_units","retrieval_policy_id","retrieval_policy_version","candidate_manifest_sha256","candidate_count","future_excluded_count","candidates_inspected","uninspected_candidates","candidate_manifest_complete","gaps_complete","selected","selection_decisions","excluded","gaps","bytes_inspected","reference_bytes_returned","payload_bytes_referenced","work_units","truncated","digest_sha256"});
 const auto tail_digest=tail.at("digest_sha256").string();
 const auto receipt_digest=receipt.at("digest_sha256").string();
 const auto verify_digest_suffix=[](const std::string& json,const std::string& digest,const char* label) {
  const auto key=json.rfind(",\"digest_sha256\":");
  if(key==std::string::npos||json.empty()||json.back()!='}'||
     ana::protocol::sha256_hex(json.substr(0,key)+"}")!=digest)
   throw std::invalid_argument(std::string("checkpoint SOE ")+label+" canonical digest mismatch");
 };
 verify_digest_suffix(tail_json,tail_digest,"tail");
 verify_digest_suffix(receipt_json,receipt_digest,"receipt");
 if(tail.at("tail_id").string().empty()||tail.at("stream_id").string().empty()||
    tail.at("first_sequence").uint()==0||tail.at("last_sequence").uint()<tail.at("first_sequence").uint()||
    !checkpoint_digest_shape(tail.at("source_receipt_digest").string())||
    !checkpoint_digest_shape(tail_digest)||!checkpoint_digest_shape(receipt_digest)||
    tail.at("source_receipt_digest").string()!=receipt_digest)
  throw std::invalid_argument("checkpoint SOE tail/receipt identity or digest binding is incomplete");
 std::vector<std::string> ids;
 std::set<std::string> unique;
 for(const auto& member:tail.at("members").array()) {
  const auto id=member.at("record_id").string();
  if(id.empty()||!unique.insert(id).second)
   throw std::invalid_argument("checkpoint SOE tail contains an empty or duplicate member record ID");
  ids.push_back(id);
 }
 std::sort(ids.begin(),ids.end());
 return ids;
}
}
void DevelopmentalCheckpointStore::verify_history_pins(
 const DevelopmentalCheckpointManifest& manifest,const ana::history::HistoryIndex& history_index) const {
 verify(manifest);
 const auto tail_ids=checkpoint_soe_tail_member_ids(*this,manifest);
 const auto pins=history_index.checkpoint_pins();
 const auto found=pins.find(manifest.checkpoint_id);
 std::vector<std::string> pinned_ids=found==pins.end()?std::vector<std::string>{}:found->second;
 std::sort(pinned_ids.begin(),pinned_ids.end());
 if(tail_ids!=pinned_ids)
  throw std::invalid_argument("checkpoint WP-16 history pins do not exactly match the committed SOE tail record IDs");
}
CheckpointHistoryPinReconciliation inspect_checkpoint_history_pins(
 const DevelopmentalCheckpointStore& checkpoints,const ana::history::HistoryIndex& history_index) {
 CheckpointHistoryPinReconciliation result;
 const auto manifests=checkpoints.checkpoint_ids();
 const auto pins=history_index.checkpoint_pins();
 const std::set<std::string> manifest_ids(manifests.begin(),manifests.end());
 for(const auto& pin:pins)if(!manifest_ids.count(pin.first))result.orphan_pin_checkpoint_ids.push_back(pin.first);
 for(const auto& id:manifests) {
  const auto manifest=checkpoints.load_manifest(id);
  const auto tail_ids=checkpoint_soe_tail_member_ids(checkpoints,manifest);
  const auto pin=pins.find(id);
  if(pin==pins.end())result.manifests_without_history_pins.push_back(id);
  const std::set<std::string> tail_set(tail_ids.begin(),tail_ids.end());
  const std::set<std::string> pin_set=pin==pins.end()?std::set<std::string>{}:
   std::set<std::string>(pin->second.begin(),pin->second.end());
  CheckpointHistoryPinSetMismatch mismatch;mismatch.checkpoint_id=id;
  std::set_difference(tail_set.begin(),tail_set.end(),pin_set.begin(),pin_set.end(),
   std::back_inserter(mismatch.tail_record_ids_without_pins));
  std::set_difference(pin_set.begin(),pin_set.end(),tail_set.begin(),tail_set.end(),
   std::back_inserter(mismatch.pinned_record_ids_not_in_tail));
  if(!mismatch.tail_record_ids_without_pins.empty()||!mismatch.pinned_record_ids_not_in_tail.empty())
   result.record_set_mismatches.push_back(std::move(mismatch));
 }
 return result;
}

DevelopmentalCheckpointManifest DevelopmentalCheckpointStore::fork(
 const std::string& parent_id,const std::string& child_id,const std::string& child_revision) const {
 const auto parent=load_manifest(parent_id);
 std::map<std::string,DevelopmentalCheckpointSectionInput> inputs;
 for(const auto& section:parent.sections)
  inputs.emplace(section.name,DevelopmentalCheckpointSectionInput{section.availability,read_payload(parent,section.name)});
 auto continuation=parse_checkpoint_continuation_json(inputs.at("rng_continuation").payload);
 continuation.source_revision=child_revision;
 inputs.at("rng_continuation").payload=continuation.canonical_json();
 auto child=parent;child.checkpoint_id=child_id;child.parent_checkpoint_id=parent_id;
 child.source_revision=child_revision;child.integrity_sha256.clear();child.sections.clear();
 return commit(std::move(child),inputs);
}

std::map<std::string,DevelopmentalCheckpointSectionInput> capture_learning_disabled_sections(
 const LearningDisabledOrchestrator::Checkpoint& runtime_checkpoint,
 const ana::neural::NeuralProcessor& processor,
 const std::map<std::string,DevelopmentalCheckpointSectionInput>& auxiliary_sections) {
 if(processor.parameter_version().empty()||runtime_checkpoint.neural_parameter_version!=processor.parameter_version())
  throw std::invalid_argument("runtime checkpoint and neural processor parameter versions do not match");
 const auto neural_payload=processor.checkpoint_payload_json();
 if(neural_payload.empty())throw std::invalid_argument("neural processor does not expose a checkpointable parameter snapshot");
 (void)parse_neural_processor_checkpoint_json(neural_payload);
 const std::vector<std::string> auxiliary={
  "soe_tail_manifest","hlg_context_manifest","hlg_trajectory_manifest",
  "experience_lineage","rng_continuation","run_provenance"};
 if(auxiliary_sections.size()!=auxiliary.size())throw std::invalid_argument("checkpoint auxiliary section set is incomplete");
 std::map<std::string,DevelopmentalCheckpointSectionInput> result;
 result.emplace("neural_parameters",DevelopmentalCheckpointSectionInput{CheckpointSectionAvailability::Available,neural_payload});
 result.emplace("optimizer_state",DevelopmentalCheckpointSectionInput{
  CheckpointSectionAvailability::NotApplicable,"{\"status\":\"NOT_PRESENT_LEARNING_DISABLED\"}"});
 result.emplace("soe_runtime",DevelopmentalCheckpointSectionInput{
  CheckpointSectionAvailability::Available,canonical_checkpoint(runtime_checkpoint)});
 for(const auto& name:auxiliary) {
  auto it=auxiliary_sections.find(name);
  if(it==auxiliary_sections.end()||it->second.payload.empty())
   throw std::invalid_argument("checkpoint auxiliary payload missing/empty: "+name);
  result.emplace(name,it->second);
 }
 return result;
}
void DevelopmentalCheckpointStore::restore_learning_disabled(
 const DevelopmentalCheckpointManifest& manifest,
 LearningDisabledOrchestrator& orchestrator,
 const ana::neural::NeuralProcessor& processor,
 const ana::history::HistoryIndex& history_index,
 const DevelopmentalCheckpointCompatibility& compatibility) const {
 verify_history_pins(manifest,history_index);
 if(compatibility.architecture_version.empty()||compatibility.config_fingerprint.empty()||compatibility.condition_id.empty()||
    compatibility.architecture_version!=manifest.architecture_version||
    compatibility.config_fingerprint!=manifest.config_fingerprint||compatibility.condition_id!=manifest.condition_id)
  throw std::invalid_argument("checkpoint architecture/configuration/condition compatibility mismatch");
 const auto payloads=restore_payloads(manifest);
 const auto stored_neural=payloads.at("neural_parameters");
 if(processor.checkpoint_payload_json()!=stored_neural||
    processor.parameter_version()!=manifest.parameter_version)
  throw std::invalid_argument("constructed neural processor does not match checkpoint parameter payload/version");
 const auto runtime=parse_checkpoint_json(payloads.at("soe_runtime"));
 if(runtime.neural_parameter_version!=processor.parameter_version())
  throw std::invalid_argument("runtime checkpoint neural parameter version mismatch");
 orchestrator.restore(runtime);
}

namespace {
std::string active_pointer_json(const std::string& checkpoint_id,const std::string& decision_id,
 const std::string& validation_digest,const std::string& manifest_digest,const std::string& decision,
 bool include_digest=true) {
 std::ostringstream out;out<<"{\"schema_version\":1,\"checkpoint_id\":"<<quoted_json(checkpoint_id)
  <<",\"decision_id\":"<<quoted_json(decision_id)
  <<",\"validation_receipt_sha256\":"<<quoted_json(validation_digest)
  <<",\"manifest_sha256\":"<<quoted_json(manifest_digest)
  <<",\"decision\":"<<quoted_json(decision)<<'}';
 if(include_digest) {
  const auto body=out.str();
  return body.substr(0,body.size()-1)+",\"integrity_sha256\":"+
   quoted_json(ana::protocol::sha256_hex(body))+"}";
 }
 return out.str();
}
}
void DevelopmentalCheckpointStore::activate(const std::string& id,const std::string& approval_id,
 const std::string& validation_digest) const {
 if(!checkpoint_safe_id(approval_id)||!checkpoint_digest_shape(validation_digest))
  throw std::invalid_argument("checkpoint activation requires an approval record ID and validation receipt SHA-256");
 const auto manifest=load_manifest(id);
 if(!manifest.restorable())throw std::invalid_argument("incomplete checkpoint cannot become active");
 verify(manifest);
 write_checkpoint_atomic(root_/"active.json",
  active_pointer_json(id,approval_id,validation_digest,manifest.integrity_sha256,"ACTIVATE"));
}
void DevelopmentalCheckpointStore::rollback_to(const std::string& id,const std::string& rollback_id,
 const std::string& validation_digest) const {
 if(!checkpoint_safe_id(rollback_id)||!checkpoint_digest_shape(validation_digest))
  throw std::invalid_argument("checkpoint rollback requires a decision record ID and validation receipt SHA-256");
 const auto current=active_checkpoint_id();
 if(current.empty()||current==id)throw std::invalid_argument("rollback target must differ from an existing active checkpoint");
 bool ancestor=false;std::string cursor=current;
 while(!cursor.empty()) {
  if(cursor==id){ancestor=true;break;}
  cursor=load_manifest(cursor).parent_checkpoint_id;
 }
 if(!ancestor)throw std::invalid_argument("rollback target is not an ancestor of the active checkpoint");
 const auto manifest=load_manifest(id);
 if(!manifest.restorable())throw std::invalid_argument("incomplete rollback target cannot become active");
 verify(manifest);
 write_checkpoint_atomic(root_/"active.json",
  active_pointer_json(id,rollback_id,validation_digest,manifest.integrity_sha256,"ROLLBACK"));
}
std::string DevelopmentalCheckpointStore::active_checkpoint_id() const {
 const auto path=root_/"active.json";
 if(!std::filesystem::exists(path))return {};
 const auto root=CheckpointJsonParser(read_checkpoint_file(path,1024u*1024u)).parse();
 exact_keys(root,{"schema_version","checkpoint_id","decision_id","validation_receipt_sha256",
                  "manifest_sha256","decision","integrity_sha256"});
 if(root.at("schema_version").uint()!=1)throw std::invalid_argument("unsupported active checkpoint pointer schema");
 const auto id=root.at("checkpoint_id").string(),decision_id=root.at("decision_id").string();
 const auto validation=root.at("validation_receipt_sha256").string(),manifest_digest=root.at("manifest_sha256").string();
 const auto decision=root.at("decision").string(),integrity=root.at("integrity_sha256").string();
 if(!checkpoint_safe_id(id)||!checkpoint_safe_id(decision_id)||!checkpoint_digest_shape(validation)||
    !checkpoint_digest_shape(manifest_digest)||(decision!="ACTIVATE"&&decision!="ROLLBACK"))
  throw std::invalid_argument("active checkpoint pointer fields are invalid");
 if(ana::protocol::sha256_hex(active_pointer_json(id,decision_id,validation,manifest_digest,decision,false))!=integrity)
  throw std::invalid_argument("active checkpoint pointer integrity verification failed");
 const auto manifest=load_manifest(id);
 if(manifest.integrity_sha256!=manifest_digest||!manifest.restorable())
  throw std::invalid_argument("active checkpoint pointer does not resolve to a complete verified manifest");
 verify(manifest);
 return id;
}

}
