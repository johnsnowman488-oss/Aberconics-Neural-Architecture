#include "ana_checkpoint.hpp"
#include <cstdint>
#include <iomanip>
#include <initializer_list>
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

}
