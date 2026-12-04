#include "ana_protocol.hpp"
#include "ana_portable.hpp"

#include <algorithm>
#include <cmath>
#include <array>
#include <fstream>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <tuple>

namespace ana::protocol {
namespace {
std::string hash_text(const std::string& value) {
    std::uint64_t h=14695981039346656037ull;
    for(unsigned char c:value){h^=c;h*=1099511628211ull;}
    std::ostringstream o;o<<std::hex<<std::setfill('0')<<std::setw(16)<<h;return o.str();
}
bool has(std::uint32_t mask,Component c){return (mask&bit(c))!=0;}
const std::vector<std::string> families={"f1_relational","f2_temporal","f3_revision","f4_combined"};
std::string quote(const std::string& s){
    std::string o="\"";
    for(unsigned char c:s){switch(c){case '"':o+="\\\"";break;case '\\':o+="\\\\";break;case '\b':o+="\\b";break;case '\f':o+="\\f";break;case '\n':o+="\\n";break;case '\r':o+="\\r";break;case '\t':o+="\\t";break;default:
        if(c<0x20){static const char x[]="0123456789abcdef";o+="\\u00";o.push_back(x[c>>4]);o.push_back(x[c&15]);}
        else o.push_back(static_cast<char>(c));}}
    return o+"\"";
}
std::string sha256(const std::string& input){
    static constexpr std::array<std::uint32_t,64> k={{
      0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
      0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
      0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
      0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
      0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
      0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
      0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
      0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2}};
    std::vector<std::uint8_t> msg(input.begin(),input.end());const std::uint64_t bits=static_cast<std::uint64_t>(msg.size())*8u;
    msg.push_back(0x80);while((msg.size()%64)!=56)msg.push_back(0);
    for(int i=7;i>=0;--i)msg.push_back(static_cast<std::uint8_t>(bits>>(i*8)));
    std::array<std::uint32_t,8> h={{0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}};
    auto rotr=[](std::uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));};
    for(std::size_t off=0;off<msg.size();off+=64){
        std::array<std::uint32_t,64>w{};
        for(int i=0;i<16;++i)w[i]=(std::uint32_t(msg[off+4*i])<<24)|(std::uint32_t(msg[off+4*i+1])<<16)|(std::uint32_t(msg[off+4*i+2])<<8)|msg[off+4*i+3];
        for(int i=16;i<64;++i){auto s0=rotr(w[i-15],7)^rotr(w[i-15],18)^(w[i-15]>>3);auto s1=rotr(w[i-2],17)^rotr(w[i-2],19)^(w[i-2]>>10);w[i]=w[i-16]+s0+w[i-7]+s1;}
        auto a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],z=h[7];
        for(int i=0;i<64;++i){auto S1=rotr(e,6)^rotr(e,11)^rotr(e,25);auto ch=(e&f)^(~e&g);auto t1=z+S1+ch+k[i]+w[i];auto S0=rotr(a,2)^rotr(a,13)^rotr(a,22);auto maj=(a&b)^(a&c)^(b&c);auto t2=S0+maj;z=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;}
        h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=z;
    }
    std::ostringstream out;out<<std::hex<<std::setfill('0');for(auto v:h)out<<std::setw(8)<<v;return out.str();
}
class FlatJsonReader{
public:
 explicit FlatJsonReader(const std::string&s):s_(s){}
 std::map<std::string,std::string> object(){
  ws();expect('{');std::map<std::string,std::string> m;ws();if(take('}'))return m;
  for(;;){auto k=str();ws();expect(':');ws();auto v=value();if(!m.emplace(k,v).second)throw std::invalid_argument("duplicate artifact field: "+k);ws();if(take('}'))break;expect(',');}
  ws();if(p_!=s_.size())throw std::invalid_argument("trailing data after artifact JSON");return m;
 }
private:
 void ws(){while(p_<s_.size()&&(s_[p_]==' '||s_[p_]=='\n'||s_[p_]=='\r'||s_[p_]=='\t'))++p_;}
 bool take(char c){ws();if(p_<s_.size()&&s_[p_]==c){++p_;return true;}return false;}
 void expect(char c){if(!take(c))throw std::invalid_argument("invalid portable artifact JSON");}
 std::string value(){ws();if(p_<s_.size()&&s_[p_]=='"')return str();std::size_t b=p_;while(p_<s_.size()&&s_[p_]!=','&&s_[p_]!='}'&&s_[p_]!=' '&&s_[p_]!='\n'&&s_[p_]!='\r'&&s_[p_]!='\t')++p_;if(b==p_)throw std::invalid_argument("missing artifact value");return s_.substr(b,p_-b);}
 std::string str(){
  expect('"');std::string o;
  while(p_<s_.size()){unsigned char c=s_[p_++];if(c=='"')return o;if(c<0x20)throw std::invalid_argument("control byte in artifact string");
   if(c!='\\'){o.push_back(static_cast<char>(c));continue;}if(p_>=s_.size())throw std::invalid_argument("truncated artifact escape");
   char e=s_[p_++];switch(e){case '"':o.push_back('"');break;case '\\':o.push_back('\\');break;case '/':o.push_back('/');break;case 'b':o.push_back('\b');break;case 'f':o.push_back('\f');break;case 'n':o.push_back('\n');break;case 'r':o.push_back('\r');break;case 't':o.push_back('\t');break;case 'u':append_utf8(o,escaped_unicode());break;default:throw std::invalid_argument("unsupported or invalid artifact escape");}
  }throw std::invalid_argument("unterminated artifact string");
 }
 unsigned hex4(){
  if(p_+4>s_.size())throw std::invalid_argument("truncated artifact unicode escape");
  unsigned v=0;for(int i=0;i<4;++i){char c=s_[p_++];v<<=4;
   if(c>='0'&&c<='9')v|=static_cast<unsigned>(c-'0');
   else if(c>='a'&&c<='f')v|=static_cast<unsigned>(c-'a'+10);
   else if(c>='A'&&c<='F')v|=static_cast<unsigned>(c-'A'+10);
   else throw std::invalid_argument("invalid artifact unicode escape");}
  return v;
 }
 unsigned escaped_unicode(){
  unsigned cp=hex4();
  if(cp>=0xd800&&cp<=0xdbff){
   if(p_+2>s_.size()||s_[p_]!='\\'||s_[p_+1]!='u')throw std::invalid_argument("unpaired artifact high surrogate");
   p_+=2;unsigned low=hex4();if(low<0xdc00||low>0xdfff)throw std::invalid_argument("invalid artifact low surrogate");
   cp=0x10000+((cp-0xd800)<<10)+(low-0xdc00);
  }else if(cp>=0xdc00&&cp<=0xdfff)throw std::invalid_argument("unpaired artifact low surrogate");
  return cp;
 }
 static void append_utf8(std::string&out,unsigned cp){
  if(cp<=0x7f)out.push_back(static_cast<char>(cp));
  else if(cp<=0x7ff){out.push_back(static_cast<char>(0xc0|(cp>>6)));out.push_back(static_cast<char>(0x80|(cp&0x3f)));}
  else if(cp<=0xffff){out.push_back(static_cast<char>(0xe0|(cp>>12)));out.push_back(static_cast<char>(0x80|((cp>>6)&0x3f)));out.push_back(static_cast<char>(0x80|(cp&0x3f)));}
  else{out.push_back(static_cast<char>(0xf0|(cp>>18)));out.push_back(static_cast<char>(0x80|((cp>>12)&0x3f)));out.push_back(static_cast<char>(0x80|((cp>>6)&0x3f)));out.push_back(static_cast<char>(0x80|(cp&0x3f)));}
 }
 const std::string&s_;std::size_t p_=0;
};
bool equal_answers(const std::vector<ana::task::AnswerElement>&a,const std::vector<ana::task::AnswerElement>&b){
 auto x=a,y=b;auto less=[](const auto&l,const auto&r){return l.slot==r.slot?l.value<r.value:l.slot<r.slot;};
 std::sort(x.begin(),x.end(),less);std::sort(y.begin(),y.end(),less);
 return x.size()==y.size()&&std::equal(x.begin(),x.end(),y.begin(),[](const auto&l,const auto&r){return l.slot==r.slot&&l.value==r.value;});
}
}
std::string sha256_hex(const std::string& value) { return sha256(value); }
void ConditionSpec::validate()const{
 if(schema_version!=1||id.empty()||implementation_version.empty()||input_representation.empty()||
    information_access_policy.empty()||baseline_source.empty()||parameter_count.empty()||tuning_budget.empty())
  throw std::invalid_argument("condition has missing identity, provenance or schema fields");
 if(learning_enabled)throw std::invalid_argument("ANA-0.6 condition registry forbids learning-enabled conditions");
 if(components&~7u)throw std::invalid_argument("condition has unknown component bits");
 if(!query_budget||!memory_budget_bytes||!compute_budget)
  throw std::invalid_argument("condition must declare positive query, memory and compute budgets");
 const bool neural=(components&bit(Component::Neural))!=0;
 if(neural==(parameter_count=="not_applicable"))
  throw std::invalid_argument("neural parameter-count declaration does not match component availability");
 if(tuning_budget=="")throw std::invalid_argument("condition tuning budget is not declared");
 if(applicability.size()!=families.size())
  throw std::invalid_argument("condition applicability contains missing or unknown task-family keys");
 for(const auto&f:families){
  auto it=applicability.find(f);
  if(it==applicability.end()||it->second.empty())
   throw std::invalid_argument("condition applicability must be explicit for "+f);
  if(it->second=="applicable")continue;
  const std::string prefix="not_applicable:";
  if(it->second.rfind(prefix,0)!=0||it->second.size()==prefix.size())
   throw std::invalid_argument("task-family non-applicability requires a non-empty rationale for "+f);
 }
}
void ConditionRegistry::add(ConditionSpec c){c.validate();if(!conditions_.emplace(c.id,std::move(c)).second)throw std::invalid_argument("duplicate architecture condition id");}
const ConditionSpec& ConditionRegistry::at(const std::string&id)const{auto i=conditions_.find(id);if(i==conditions_.end())throw std::out_of_range("unknown architecture condition: "+id);return i->second;}
std::string ConditionRegistry::fingerprint()const{
 std::ostringstream s;for(const auto&e:conditions_){const auto&c=e.second;s<<c.id<<'|'<<c.schema_version<<'|'<<c.components<<'|'<<c.implementation_version<<'|'<<c.input_representation<<'|'<<c.information_access_policy<<'|'<<c.query_budget<<'|'<<c.memory_budget_bytes<<'|'<<c.compute_budget<<'|'<<c.learning_enabled<<'|'<<c.baseline_source<<'|'<<c.parameter_count<<'|'<<c.tuning_budget;for(const auto&a:c.applicability)s<<'|'<<a.first<<'='<<a.second;s<<'\n';}return hash_text(s.str());
}
bool ConditionRegistry::matches(const ConditionSpec& candidate)const{
 auto it=conditions_.find(candidate.id);if(it==conditions_.end())return false;
 const auto& c=it->second;
 return c.schema_version==candidate.schema_version&&c.components==candidate.components&&
  c.implementation_version==candidate.implementation_version&&c.input_representation==candidate.input_representation&&
  c.information_access_policy==candidate.information_access_policy&&c.query_budget==candidate.query_budget&&
  c.memory_budget_bytes==candidate.memory_budget_bytes&&c.compute_budget==candidate.compute_budget&&
  c.learning_enabled==candidate.learning_enabled&&c.baseline_source==candidate.baseline_source&&
  c.parameter_count==candidate.parameter_count&&c.tuning_budget==candidate.tuning_budget&&
  c.applicability==candidate.applicability;
}
ConditionRegistry ConditionRegistry::ana06_defaults(){
 ConditionRegistry r;
 auto add=[&](std::string id,std::uint32_t mask,std::string rep,std::map<std::string,std::string> app,std::string source){
  ConditionSpec c;c.id=std::move(id);c.components=mask;c.implementation_version="ana-0.6-condition-v1";c.input_representation=std::move(rep);
  c.information_access_policy="same-permitted-evidence-packet-v1";c.query_budget=100;c.memory_budget_bytes=64u*1024u*1024u;c.compute_budget=1000000;
  c.baseline_source=std::move(source);c.parameter_count=has(mask,Component::Neural)?"fixed-neural-parameter-count-recorded-at-build":"not_applicable";c.tuning_budget="zero_learning_fixed_weights";
  c.applicability=std::move(app);r.add(std::move(c));
 };
 const auto all=std::map<std::string,std::string>{{"f1_relational","applicable"},{"f2_temporal","applicable"},{"f3_revision","applicable"},{"f4_combined","applicable"}};
 add("relational_only",bit(Component::Relational),"typed_relational_evidence",{{"f1_relational","applicable"},{"f2_temporal","not_applicable:no_temporal_state"},{"f3_revision","applicable"},{"f4_combined","not_applicable:no_temporal_state"}}, "ANA relational Store");
 add("flat_soe_only",bit(Component::Temporal),"numeric_temporal_state",{{"f1_relational","not_applicable:no_relational_composition"},{"f2_temporal","applicable"},{"f3_revision","not_applicable:no_revision_reasoning"},{"f4_combined","not_applicable:no_relational_composition"}}, "ANA flat SOE");
 add("frozen_neural_only",bit(Component::Neural),"declared_neural_input_projection",all,"ANA frozen neural processor");
 add("soe_relational",bit(Component::Temporal)|bit(Component::Relational),"typed_evidence_plus_flat_soe",all,"ANA SOE plus relational Store");
 add("neural_soe",bit(Component::Neural)|bit(Component::Temporal),"declared_projection_plus_flat_soe",all,"ANA frozen neural plus SOE");
 add("neural_relational",bit(Component::Neural)|bit(Component::Relational),"declared_projection_plus_relations",all,"ANA frozen neural plus relational Store");
 add("full_learning_disabled_ana",7u,"semantic_projection_plus_flat_soe_plus_relations",all,"ANA integrated learning-disabled runtime");
 return r;
}
void MatchedInput::validate()const{
 if(world_fingerprint.empty()||task_fingerprint.empty()||query_fingerprint.empty()||permitted_evidence_fingerprint.empty()||
    (split!="development"&&split!="validation"&&split!="held_out")||query_budget==0||memory_budget_bytes==0||compute_budget==0)
  throw std::invalid_argument("matched input has missing fingerprints, split or declared budgets");
}
MatchedConditionSet::MatchedConditionSet():registry_(ConditionRegistry::ana06_defaults()){}
MatchedConditionSet::MatchedConditionSet(ConditionRegistry registry):registry_(std::move(registry)){}
void MatchedConditionSet::add(const ConditionSpec&c,const MatchedInput&i){
 c.validate();i.validate();
 if(!registry_.matches(c))throw std::invalid_argument("condition is unregistered or differs from the frozen registry declaration");
 if(c.learning_enabled)throw std::invalid_argument("learning-enabled condition not permitted in ANA-0.6");
 if(c.query_budget!=i.query_budget||c.memory_budget_bytes!=i.memory_budget_bytes||c.compute_budget!=i.compute_budget)
  throw std::invalid_argument("condition budget differs from matched input budget");
 if(entries_.count(c.id))throw std::invalid_argument("condition already present in matched set");
 if(!entries_.empty()){
  const auto&b=entries_.begin()->second;
  if(b.world_fingerprint!=i.world_fingerprint||b.task_fingerprint!=i.task_fingerprint||b.query_fingerprint!=i.query_fingerprint||
     b.permitted_evidence_fingerprint!=i.permitted_evidence_fingerprint||b.split!=i.split||b.seed!=i.seed||
     b.query_budget!=i.query_budget||b.memory_budget_bytes!=i.memory_budget_bytes||b.compute_budget!=i.compute_budget)
   throw std::invalid_argument("matched conditions do not share identical world/task/query/evidence/split/seed/budgets");
 }
 entries_.emplace(c.id,i);
}
void MatchedConditionSet::validate_complete(const std::vector<std::string>&required)const{
 if(required.empty())throw std::invalid_argument("required condition set is empty");
 std::set<std::string> unique;
 for(const auto&id:required){
  if(id.empty()||!unique.insert(id).second)throw std::invalid_argument("required condition list contains an empty or duplicate ID");
  if(!registry_.all().count(id))throw std::invalid_argument("required condition is not in the frozen registry: "+id);
  if(!entries_.count(id))throw std::invalid_argument("missing required condition: "+id);
 }
 if(unique.size()!=registry_.all().size())throw std::invalid_argument("required set must enumerate the complete frozen condition registry");
 if(entries_.size()!=unique.size())throw std::invalid_argument("matched set contains undeclared extra conditions");
}
namespace {
std::size_t status_index(ana::task::AnswerStatus s){
 switch(s){
 case ana::task::AnswerStatus::Resolved:return 0;
 case ana::task::AnswerStatus::Ambiguous:return 1;
 case ana::task::AnswerStatus::Conflict:return 2;
 case ana::task::AnswerStatus::InsufficientEvidence:return 3;
 case ana::task::AnswerStatus::NoMatch:return 4;
 }
 throw std::invalid_argument("unknown answer status");
}
void finish_metric(FamilyMetric& m){
 if(m.expected||m.true_positive||m.false_positive){
  const auto pd=m.true_positive+m.false_positive;
  m.precision=pd?static_cast<double>(m.true_positive)/pd:0.0;
 }
 if(m.expected)m.recall=static_cast<double>(m.true_positive)/m.expected;
 m.exact=m.applicable&&m.false_positive==0&&m.false_negative==0;
 if(m.examples==1)m.exact_examples=m.exact?1:0;
 if(m.examples)m.exact_rate=static_cast<double>(m.exact_examples)/m.examples;
}
void invalidate_metric(FamilyMetric& m){
 m.exact=false;if(m.examples==1)m.exact_examples=0;
 if(m.examples)m.exact_rate=static_cast<double>(m.exact_examples)/m.examples;
}
void add_metric(FamilyMetric& total,const FamilyMetric& part){
 if(!part.applicable)return;
 total.applicable=true;total.examples+=part.examples;total.exact_examples+=part.exact_examples;total.expected+=part.expected;total.true_positive+=part.true_positive;
 total.false_positive+=part.false_positive;total.false_negative+=part.false_negative;
}
bool has_id(const std::vector<std::string>& ids,const std::string& id){
 return std::find(ids.begin(),ids.end(),id)!=ids.end();
}
std::string entity_object(const ana::world::FactRecord& f){
 if(const auto* e=std::get_if<ana::world::EntityReference>(&f.object))return e->entity_id;
 return {};
}
bool fact_path_valid(const ana::task::TaskInstance& instance,
                     const ana::task::GroundTruth& truth,
                     const std::vector<std::string>& predicted){
 std::vector<const ana::world::FactRecord*> facts;
 for(const auto& f:instance.permitted_input.facts)
  if(has_id(predicted,f.evidence_id))facts.push_back(&f);
 if(instance.spec.family==ana::task::TaskFamily::F1Relational){
  std::string target;
  for(const auto& a:truth.required_answers)if(a.slot=="answer_entity")target=a.value;
  if(target.empty())return false;
  for(const auto* a:facts)if(a->predicate=="employed_by"){
   const auto middle=entity_object(*a);if(middle.empty())continue;
   for(const auto* b:facts)if(b->subject_id==middle&&b->predicate=="located_in"&&entity_object(*b)==target)return true;
  }
  return false;
 }
 if(instance.spec.family==ana::task::TaskFamily::F4Combined){
  std::string project,manager;
  for(const auto& a:truth.required_answers){if(a.slot=="project_entity")project=a.value;if(a.slot=="manager_entity")manager=a.value;}
  if(project.empty()||manager.empty())return false;
  for(const auto* employment:facts)if(employment->predicate=="employed_by"){
   const auto employer=entity_object(*employment);if(employer.empty())continue;
   for(const auto* ownership:facts)if(ownership->predicate=="owned_by"&&ownership->subject_id==project&&entity_object(*ownership)==employer){
    for(const auto* management:facts)if(management->predicate=="managed_by"&&management->subject_id==project&&entity_object(*management)==manager)return true;
   }
  }
  return false;
 }
 return false;
}
std::vector<std::string> best_witness_set(const PredictionRecord& p,const ana::task::GroundTruth& t){
 std::vector<std::string> best;std::size_t best_hit=0,best_false=std::numeric_limits<std::size_t>::max();
 for(const auto& candidate:t.acceptable_witness_sets){
  std::size_t hit=0;for(const auto& id:candidate)if(has_id(p.witness_ids,id))++hit;
  std::size_t fp=0;for(const auto& id:p.witness_ids)if(!has_id(candidate,id))++fp;
  if(hit>best_hit||(hit==best_hit&&fp<best_false)){best=candidate;best_hit=hit;best_false=fp;}
 }
 return best;
}
}
EvaluationRecord IndependentEvaluator::evaluate(const PredictionRecord&p,const ana::task::GroundTruth&t)const{
 if(p.instance_id.empty()||t.task_instance_id!=p.instance_id)throw std::invalid_argument("prediction/ground-truth instance identity mismatch");
 EvaluationRecord r;r.run_id=p.run_id;r.condition_id=p.condition_id;r.instance_id=p.instance_id;r.world_id=p.world_id;r.seed=p.seed;
 r.expected_status=t.status;r.predicted_status=p.status;r.error=p.error;r.missing_output=!p.output_present;r.timed_out=p.timed_out;
 r.temporal_executed=p.temporal_executed;r.relational_executed=p.relational_executed;r.neural_executed=p.neural_executed;
 r.status_matches=p.output_present&&!p.timed_out&&p.status==t.status;
 std::set<std::string> unique_witnesses(p.witness_ids.begin(),p.witness_ids.end());
 if(unique_witnesses.size()!=p.witness_ids.size())throw std::invalid_argument("prediction contains duplicate witness IDs");
 std::size_t covered=0;r.required_answer_count=t.required_answers.size();
 if(p.output_present)for(const auto&expected:t.required_answers)if(std::find_if(p.answers.begin(),p.answers.end(),[&](const auto&a){return a.slot==expected.slot&&a.value==expected.value;})!=p.answers.end())++covered;
 r.covered_answer_count=covered;r.answer_coverage=t.required_answers.empty()?(p.output_present&&p.answers.empty()?1.0:0.0):static_cast<double>(covered)/t.required_answers.size();
 r.exact_match=r.status_matches&&!r.missing_output&&!r.timed_out&&equal_answers(p.answers,t.required_answers);
 r.witness_metric_applicable=true;
 const auto best=best_witness_set(p,t);std::size_t hit=0;for(const auto&id:best)if(p.output_present&&has_id(p.witness_ids,id))++hit;
 r.required_witness_count=best.size();r.recalled_witness_count=hit;r.predicted_witness_count=p.output_present?p.witness_ids.size():0;
 r.witness_recall=best.empty()?0.0:static_cast<double>(hit)/best.size();
 r.false_witness_count=p.output_present?p.witness_ids.size()-hit:0;
 r.ambiguity_metric.applicable=p.output_present&&!p.timed_out;r.ambiguity_metric.examples=r.ambiguity_metric.applicable?1:0;
 const bool expected_ambiguous=t.status==ana::task::AnswerStatus::Ambiguous;
 const bool predicted_ambiguous=p.output_present&&!p.timed_out&&p.status==ana::task::AnswerStatus::Ambiguous;
 r.ambiguity_metric.expected=expected_ambiguous?1:0;
 r.ambiguity_metric.true_positive=expected_ambiguous&&predicted_ambiguous?1:0;
 r.ambiguity_metric.false_positive=!expected_ambiguous&&predicted_ambiguous?1:0;
 r.ambiguity_metric.false_negative=expected_ambiguous&&!predicted_ambiguous?1:0;
 finish_metric(r.ambiguity_metric);
 r.conflict_metric.applicable=p.output_present&&!p.timed_out;r.conflict_metric.examples=r.conflict_metric.applicable?1:0;
 const bool expected_conflict=t.status==ana::task::AnswerStatus::Conflict;
 const bool predicted_conflict=p.output_present&&!p.timed_out&&p.status==ana::task::AnswerStatus::Conflict;
 r.conflict_metric.expected=expected_conflict?1:0;
 r.conflict_metric.true_positive=expected_conflict&&predicted_conflict?1:0;
 r.conflict_metric.false_positive=!expected_conflict&&predicted_conflict?1:0;
 r.conflict_metric.false_negative=expected_conflict&&!predicted_conflict?1:0;
 finish_metric(r.conflict_metric);
 return r;
}
EvaluationRecord IndependentEvaluator::evaluate(const PredictionRecord&p,const ana::task::TaskInstance&instance,const ana::task::GroundTruth&t)const{
 if(instance.id!=p.instance_id||instance.id!=t.task_instance_id)throw std::invalid_argument("task/prediction/ground-truth identity mismatch");
 auto r=evaluate(p,t);
 const auto best=best_witness_set(p,t);
 const auto family=instance.spec.family;
 if(family==ana::task::TaskFamily::F1Relational||family==ana::task::TaskFamily::F4Combined){
  r.path_metric.applicable=true;r.path_metric.examples=1;
  std::set<std::string> expected;
  for(const auto& f:instance.permitted_input.facts)if(has_id(best,f.evidence_id))expected.insert(f.evidence_id);
  std::set<std::string> predicted;
  if(p.output_present)for(const auto& f:instance.permitted_input.facts)if(has_id(p.witness_ids,f.evidence_id))predicted.insert(f.evidence_id);
  r.path_metric.expected=expected.size();
  for(const auto&id:predicted){if(expected.count(id))++r.path_metric.true_positive;else ++r.path_metric.false_positive;}
  for(const auto&id:expected)if(!predicted.count(id))++r.path_metric.false_negative;
  finish_metric(r.path_metric);
  if(!p.output_present||p.timed_out)invalidate_metric(r.path_metric);
  if(r.path_metric.exact&&!fact_path_valid(instance,t,p.witness_ids)){
   r.path_metric.true_positive=0;r.path_metric.false_negative=r.path_metric.expected;
   r.path_metric.false_positive=predicted.size();finish_metric(r.path_metric);
  }
 }
 if((family==ana::task::TaskFamily::F2Temporal||family==ana::task::TaskFamily::F4Combined)&&instance.spec.query_time){
  r.temporal_metric.applicable=true;r.temporal_metric.examples=1;std::set<std::string> expected,predicted;
  for(const auto& f:instance.permitted_input.facts)if(has_id(best,f.evidence_id))expected.insert(f.evidence_id);
  if(p.output_present)for(const auto& f:instance.permitted_input.facts)if(has_id(p.witness_ids,f.evidence_id))predicted.insert(f.evidence_id);
  r.temporal_metric.expected=expected.size();
  for(const auto&id:predicted){
   const auto it=std::find_if(instance.permitted_input.facts.begin(),instance.permitted_input.facts.end(),[&](const auto&f){return f.evidence_id==id;});
   const bool valid=it!=instance.permitted_input.facts.end()&&(!it->validity||it->validity->contains(*instance.spec.query_time));
   if(expected.count(id)&&valid)++r.temporal_metric.true_positive;
   else{++r.temporal_metric.false_positive;if(expected.count(id))++r.temporal_metric.false_negative;}
  }
  for(const auto&id:expected)if(!predicted.count(id))++r.temporal_metric.false_negative;
  finish_metric(r.temporal_metric);
  if(!p.output_present||p.timed_out)invalidate_metric(r.temporal_metric);
 }
 if(family==ana::task::TaskFamily::F3Revision||family==ana::task::TaskFamily::F4Combined){
  r.revision_metric.applicable=true;r.revision_metric.examples=1;std::set<std::string> expected,predicted;
  for(const auto& revision:instance.permitted_input.revisions)if(has_id(best,revision.evidence_id))expected.insert(revision.evidence_id);
  if(family==ana::task::TaskFamily::F3Revision&&expected.empty()&&!instance.permitted_input.revisions.empty()){
   std::map<std::string,const ana::world::RevisionRecord*> latest;
   for(const auto& revision:instance.permitted_input.revisions){
    const auto key=std::to_string(static_cast<int>(revision.target_kind))+":"+revision.target_id;
    // Effective time selects the current revision; append order breaks equal-time ties.
    auto it=latest.find(key);
    if(it==latest.end()||revision.effective_time>=it->second->effective_time)latest[key]=&revision;
   }
   for(const auto& item:latest)expected.insert(item.second->evidence_id);
  }
  if(p.output_present)for(const auto& revision:instance.permitted_input.revisions)if(has_id(p.witness_ids,revision.evidence_id))predicted.insert(revision.evidence_id);
  r.revision_metric.expected=expected.size();
  for(const auto&id:predicted){
   const auto it=std::find_if(instance.permitted_input.revisions.begin(),instance.permitted_input.revisions.end(),[&](const auto&v){return v.evidence_id==id;});
   bool valid=it!=instance.permitted_input.revisions.end();
   if(valid){
    const bool target=it->target_kind==ana::world::RevisionTargetKind::Fact?
      std::any_of(instance.permitted_input.facts.begin(),instance.permitted_input.facts.end(),[&](const auto&v){return v.id==it->target_id;}):
      std::any_of(instance.permitted_input.events.begin(),instance.permitted_input.events.end(),[&](const auto&v){return v.id==it->target_id;});
    const bool evidence=std::any_of(instance.permitted_input.evidence.begin(),instance.permitted_input.evidence.end(),[&](const auto&v){return v.id==it->evidence_id;});
    bool replacement=true;
    if(it->replacement_id)replacement=it->target_kind==ana::world::RevisionTargetKind::Fact?
      std::any_of(instance.permitted_input.facts.begin(),instance.permitted_input.facts.end(),[&](const auto&v){return v.id==*it->replacement_id;}):
      std::any_of(instance.permitted_input.events.begin(),instance.permitted_input.events.end(),[&](const auto&v){return v.id==*it->replacement_id;});
    valid=target&&evidence&&replacement;
   }
   if(expected.count(id)&&valid)++r.revision_metric.true_positive;
   else{++r.revision_metric.false_positive;if(expected.count(id))++r.revision_metric.false_negative;}
  }
  for(const auto&id:expected)if(!predicted.count(id))++r.revision_metric.false_negative;
  finish_metric(r.revision_metric);
  if(!p.output_present||p.timed_out)invalidate_metric(r.revision_metric);
 }
 return r;
}
MetricSummary IndependentEvaluator::summarize(const std::vector<EvaluationRecord>&records)const{
 MetricSummary m;
 for(const auto&r:records){
  ++m.examples;if(r.exact_match)++m.exact_matches;if(r.status_matches)++m.status_matches;
  m.answer_elements+=r.required_answer_count;m.answer_elements_covered+=r.covered_answer_count;
  if(r.witness_metric_applicable){++m.witness_examples;m.witness_expected+=r.required_witness_count;m.witness_recalled+=r.recalled_witness_count;m.false_witnesses+=r.false_witness_count;m.witness_predictions+=r.predicted_witness_count;}
  if(r.missing_output)++m.missing_outputs;
  if(r.timed_out)++m.timeouts;
  if(r.temporal_executed)++m.temporal_executions;
  if(r.relational_executed)++m.relational_executions;
  if(r.neural_executed)++m.neural_executions;
  ++m.status_confusion[status_index(r.expected_status)][status_index(r.predicted_status)];
  add_metric(m.path_metric,r.path_metric);add_metric(m.temporal_metric,r.temporal_metric);add_metric(m.revision_metric,r.revision_metric);
  add_metric(m.ambiguity_metric,r.ambiguity_metric);add_metric(m.conflict_metric,r.conflict_metric);
 }
 if(m.examples){m.exact_match_rate=static_cast<double>(m.exact_matches)/m.examples;m.status_accuracy=static_cast<double>(m.status_matches)/m.examples;m.answer_coverage=m.answer_elements?static_cast<double>(m.answer_elements_covered)/m.answer_elements:1.0;m.timeout_rate=static_cast<double>(m.timeouts)/m.examples;}
 if(m.witness_expected)m.witness_recall=static_cast<double>(m.witness_recalled)/m.witness_expected;
 if(m.witness_predictions)m.false_witness_rate=static_cast<double>(m.false_witnesses)/m.witness_predictions;
 finish_metric(m.path_metric);finish_metric(m.temporal_metric);finish_metric(m.revision_metric);
 finish_metric(m.ambiguity_metric);finish_metric(m.conflict_metric);
 for(auto* metric:{&m.path_metric,&m.temporal_metric,&m.revision_metric,&m.ambiguity_metric,&m.conflict_metric})
  metric->exact_rate=metric->examples?static_cast<double>(metric->exact_examples)/metric->examples:0.0;
 return m;
}
PairedMetricSummary IndependentEvaluator::summarize_paired(const std::vector<EvaluationRecord>&left,const std::vector<EvaluationRecord>&right)const{
 using Key=std::tuple<std::string,std::uint64_t,std::string>;
 std::map<Key,double> l,r;
 for(const auto&x:left){
  if(x.world_id.empty()||x.instance_id.empty())throw std::invalid_argument("paired evaluation requires world and instance identity");
  if(!l.emplace(Key{x.world_id,x.seed,x.instance_id},x.exact_match?1.0:0.0).second)
   throw std::invalid_argument("duplicate left paired evaluation identity");
 }
 for(const auto&x:right){
  if(x.world_id.empty()||x.instance_id.empty())throw std::invalid_argument("paired evaluation requires world and instance identity");
  if(!r.emplace(Key{x.world_id,x.seed,x.instance_id},x.exact_match?1.0:0.0).second)
   throw std::invalid_argument("duplicate right paired evaluation identity");
 }
 if(l.size()!=r.size())throw std::invalid_argument("paired conditions contain different instance sets");
 std::map<std::string,std::vector<double>> by_world;
 for(const auto&entry:l){
  auto it=r.find(entry.first);if(it==r.end())throw std::invalid_argument("paired condition is missing a world/seed/instance");
  by_world[std::get<0>(entry.first)].push_back(entry.second-it->second);
 }
 std::vector<double> differences;
 for(const auto&entry:by_world){
  double sum=0.0;for(double d:entry.second)sum+=d;
  differences.push_back(sum/static_cast<double>(entry.second.size()));
 }
 PairedMetricSummary out;out.paired_worlds=differences.size();if(differences.empty())return out;
 for(double x:differences)out.mean_exact_match_difference+=x;
 out.mean_exact_match_difference/=static_cast<double>(differences.size());
 if(differences.size()>1){double sum=0;for(double x:differences){const double d=x-out.mean_exact_match_difference;sum+=d*d;}out.standard_error=std::sqrt(sum/static_cast<double>(differences.size()-1)/static_cast<double>(differences.size()));}
 return out;
}
void PortableRunArtifact::validate()const{
 if((schema_version!=1&&schema_version!=2)||run_id.empty()||source_revision.empty()||config_fingerprint.empty()||dataset_fingerprint.empty()||condition_id.empty()||evaluator_version.empty())
  throw std::invalid_argument("portable artifact missing required identity or unsupported schema");
 if(predictions_jsonl.size()>64u*1024u*1024u||evaluations_jsonl.size()>64u*1024u*1024u||traces_jsonl.size()>128u*1024u*1024u||checkpoint_json.size()>128u*1024u*1024u||
    dataset_manifest_json.size()>16u*1024u*1024u||task_instances_jsonl.size()>64u*1024u*1024u||evidence_packets_jsonl.size()>64u*1024u*1024u||ground_truth_jsonl.size()>64u*1024u*1024u)
  throw std::invalid_argument("portable artifact exceeds schema size bound");
 const bool has_typed=!dataset_manifest_json.empty()||!task_instances_jsonl.empty()||!evidence_packets_jsonl.empty()||!ground_truth_jsonl.empty();
 if(schema_version==1&&has_typed)throw std::invalid_argument("legacy v1 artifact cannot contain v2 typed payloads");
 if(has_typed){
  if(dataset_manifest_json.empty()||task_instances_jsonl.empty()||evidence_packets_jsonl.empty()||ground_truth_jsonl.empty())
   throw std::invalid_argument("typed portable payload requires manifest, tasks, packets and ground truths");
  const auto manifest=ana::portable::import_dataset_manifest(dataset_manifest_json);
  if(manifest.fingerprint()!=dataset_fingerprint)throw std::invalid_argument("typed dataset manifest fingerprint differs from run identity");
  auto lines=[](const std::string&source){
   std::vector<std::string> out;std::size_t begin=0;
   while(begin<source.size()){auto end=source.find('\n',begin);if(end==std::string::npos)end=source.size();if(end==begin)throw std::invalid_argument("blank line in typed JSONL payload");out.push_back(source.substr(begin,end-begin));begin=end+1;}
   if(out.empty())throw std::invalid_argument("typed JSONL payload is empty");
   return out;
  };
  const auto tasks=lines(task_instances_jsonl),packets=lines(evidence_packets_jsonl),truths=lines(ground_truth_jsonl);
  if(tasks.size()!=packets.size()||tasks.size()!=truths.size())throw std::invalid_argument("typed task/packet/truth JSONL counts differ");
  std::set<std::string> instance_ids;
  for(std::size_t i=0;i<tasks.size();++i){
   const auto task=ana::portable::import_task_instance(tasks[i]);
   const auto packet=ana::portable::import_evidence_packet(packets[i]);
   const auto truth=ana::portable::import_ground_truth(truths[i],task);
   if(!instance_ids.insert(task.id).second)throw std::invalid_argument("duplicate task instance in typed artifact");
   if(task.permitted_input.fingerprint()!=packet.fingerprint())throw std::invalid_argument("typed packet does not match task evidence packet");
   (void)manifest.split_for_world(task.world_id);
   if(truth.task_instance_id!=task.id)throw std::invalid_argument("typed ground truth task identity mismatch");
  }
 }
}
std::string PortableRunArtifact::canonical_json(bool digest)const{
 std::ostringstream o;o<<"{\"schema_version\":"<<schema_version
 <<",\"run_id\":"<<quote(run_id)<<",\"source_revision\":"<<quote(source_revision)
 <<",\"config_fingerprint\":"<<quote(config_fingerprint)<<",\"dataset_fingerprint\":"<<quote(dataset_fingerprint)
 <<",\"condition_id\":"<<quote(condition_id)<<",\"evaluator_version\":"<<quote(evaluator_version)
 <<",\"predictions_jsonl\":"<<quote(predictions_jsonl)<<",\"evaluations_jsonl\":"<<quote(evaluations_jsonl)
 <<",\"traces_jsonl\":"<<quote(traces_jsonl)<<",\"checkpoint_json\":"<<quote(checkpoint_json);
 if(schema_version>=2)o<<",\"dataset_manifest_json\":"<<quote(dataset_manifest_json)
  <<",\"task_instances_jsonl\":"<<quote(task_instances_jsonl)<<",\"evidence_packets_jsonl\":"<<quote(evidence_packets_jsonl)
  <<",\"ground_truth_jsonl\":"<<quote(ground_truth_jsonl);
 if(digest)o<<",\"integrity_sha256\":"<<quote(integrity_sha256);o<<'}';return o.str();
}
void PortableRunArtifact::seal(){validate();integrity_sha256=sha256(canonical_json(false));}
void PortableRunArtifact::verify()const{validate();if(integrity_sha256.size()!=64||sha256(canonical_json(false))!=integrity_sha256)throw std::invalid_argument("portable artifact SHA-256 integrity check failed");}
void PortableRunArtifact::require_replay_identity(const ReplayIdentity&e)const{
 verify();if(source_revision!=e.source_revision||config_fingerprint!=e.config_fingerprint||dataset_fingerprint!=e.dataset_fingerprint||
 condition_id!=e.condition_id||evaluator_version!=e.evaluator_version)throw std::invalid_argument("replay identity mismatch: source/config/dataset/condition/evaluator differs");
}
void PortableRunArtifact::write(const std::filesystem::path&p)const{
 verify();auto tmp=p;tmp+=".tmp";{std::ofstream out(tmp,std::ios::binary|std::ios::trunc);if(!out)throw std::runtime_error("cannot create portable artifact");out<<canonical_json();out.flush();if(!out)throw std::runtime_error("portable artifact write failed");}
 std::error_code ec;std::filesystem::rename(tmp,p,ec);if(ec)throw std::runtime_error("atomic artifact rename failed: "+ec.message());
}
PortableRunArtifact PortableRunArtifact::parse(const std::string&json){
 auto m=FlatJsonReader(json).object();
 const auto version=m.find("schema_version");if(version==m.end())throw std::invalid_argument("portable artifact has no schema version");
 PortableRunArtifact a;
 const std::set<std::string> common={"schema_version","run_id","source_revision","config_fingerprint","dataset_fingerprint","condition_id","evaluator_version","predictions_jsonl","evaluations_jsonl","traces_jsonl","checkpoint_json","integrity_sha256"};
 const std::set<std::string> v2={"dataset_manifest_json","task_instances_jsonl","evidence_packets_jsonl","ground_truth_jsonl"};
 const bool legacy=version->second=="1";
 if(!legacy&&version->second!="2")throw std::invalid_argument("unsupported portable artifact schema_version");
 std::set<std::string> expected=common;if(!legacy)expected.insert(v2.begin(),v2.end());
 if(m.size()!=expected.size())throw std::invalid_argument("portable artifact has missing or unknown fields");
 for(const auto&k:expected)if(!m.count(k))throw std::invalid_argument("portable artifact missing field: "+k);
 a.schema_version=legacy?1u:2u;
 a.run_id=m.at("run_id");a.source_revision=m.at("source_revision");a.config_fingerprint=m.at("config_fingerprint");a.dataset_fingerprint=m.at("dataset_fingerprint");
 a.condition_id=m.at("condition_id");a.evaluator_version=m.at("evaluator_version");a.predictions_jsonl=m.at("predictions_jsonl");a.evaluations_jsonl=m.at("evaluations_jsonl");
 a.traces_jsonl=m.at("traces_jsonl");a.checkpoint_json=m.at("checkpoint_json");a.integrity_sha256=m.at("integrity_sha256");
 if(!legacy){a.dataset_manifest_json=m.at("dataset_manifest_json");a.task_instances_jsonl=m.at("task_instances_jsonl");a.evidence_packets_jsonl=m.at("evidence_packets_jsonl");a.ground_truth_jsonl=m.at("ground_truth_jsonl");}
 a.verify();
 // v1 is verified against its original canonical bytes, then migrated in memory to v2.
 if(legacy){a.schema_version=2;a.seal();}
 return a;
}
PortableRunArtifact PortableRunArtifact::read(const std::filesystem::path&p){
 std::ifstream in(p,std::ios::binary);if(!in)throw std::runtime_error("cannot open portable artifact");std::ostringstream s;s<<in.rdbuf();if(s.tellp()>static_cast<std::streamoff>(512u*1024u*1024u))throw std::invalid_argument("portable artifact exceeds import bound");return parse(s.str());
}
} // namespace ana::protocol
