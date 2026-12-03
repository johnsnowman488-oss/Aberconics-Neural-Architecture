#include "ana_protocol.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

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
   if(p_+2>s_.size()||s_[p_]!='\\\\'||s_[p_+1]!='u')throw std::invalid_argument("unpaired artifact high surrogate");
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
void ConditionSpec::validate()const{
 if(schema_version!=1||id.empty()||implementation_version.empty()||input_representation.empty()||
    information_access_policy.empty()||baseline_source.empty()||parameter_count.empty()||tuning_budget.empty())
  throw std::invalid_argument("condition has missing identity, provenance or schema fields");
 if(learning_enabled)throw std::invalid_argument("ANA-0.6 condition registry forbids learning-enabled conditions");
 if(components&~7u)throw std::invalid_argument("condition has unknown component bits");
 for(const auto&f:families){auto it=applicability.find(f);if(it==applicability.end()||it->second.empty())throw std::invalid_argument("condition applicability must be explicit for "+f);
  if(it->second.rfind("not_applicable",0)==0&&it->second.find(':')==std::string::npos)throw std::invalid_argument("not-applicable condition requires a rationale");}
}
void ConditionRegistry::add(ConditionSpec c){c.validate();if(!conditions_.emplace(c.id,std::move(c)).second)throw std::invalid_argument("duplicate architecture condition id");}
const ConditionSpec& ConditionRegistry::at(const std::string&id)const{auto i=conditions_.find(id);if(i==conditions_.end())throw std::out_of_range("unknown architecture condition: "+id);return i->second;}
std::string ConditionRegistry::fingerprint()const{
 std::ostringstream s;for(const auto&e:conditions_){const auto&c=e.second;s<<c.id<<'|'<<c.schema_version<<'|'<<c.components<<'|'<<c.implementation_version<<'|'<<c.input_representation<<'|'<<c.information_access_policy<<'|'<<c.query_budget<<'|'<<c.memory_budget_bytes<<'|'<<c.compute_budget<<'|'<<c.learning_enabled<<'|'<<c.baseline_source<<'|'<<c.parameter_count<<'|'<<c.tuning_budget;for(const auto&a:c.applicability)s<<'|'<<a.first<<'='<<a.second;s<<'\n';}return hash_text(s.str());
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
void MatchedConditionSet::add(const ConditionSpec&c,const MatchedInput&i){
 c.validate();i.validate();if(c.learning_enabled)throw std::invalid_argument("learning-enabled condition not permitted in ANA-0.6");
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
 for(const auto&id:required)if(!entries_.count(id))throw std::invalid_argument("missing required condition: "+id);
 if(entries_.size()!=required.size())throw std::invalid_argument("matched set contains undeclared extra conditions");
}
EvaluationRecord IndependentEvaluator::evaluate(const PredictionRecord&p,const ana::task::GroundTruth&t)const{
 if(p.instance_id.empty()||t.task_instance_id!=p.instance_id)throw std::invalid_argument("prediction/ground-truth instance identity mismatch");
 EvaluationRecord r;r.run_id=p.run_id;r.condition_id=p.condition_id;r.instance_id=p.instance_id;r.expected_status=t.status;r.predicted_status=p.status;r.error=p.error;
 r.missing_output=!p.output_present;
 r.status_matches=p.status==t.status;
 std::size_t covered=0;r.required_answer_count=t.required_answers.size();for(const auto&expected:t.required_answers){if(std::find_if(p.answers.begin(),p.answers.end(),[&](const auto&a){return a.slot==expected.slot&&a.value==expected.value;})!=p.answers.end())++covered;}
 r.covered_answer_count=covered;r.answer_coverage=t.required_answers.empty()?(p.answers.empty()?1.0:0.0):static_cast<double>(covered)/t.required_answers.size();
 r.exact_match=r.status_matches&&!r.missing_output&&equal_answers(p.answers,t.required_answers);
 if(!t.acceptable_witness_sets.empty()){
  r.witness_metric_applicable=true;std::set<std::string> unique_witnesses(p.witness_ids.begin(),p.witness_ids.end());if(unique_witnesses.size()!=p.witness_ids.size())throw std::invalid_argument("prediction contains duplicate witness IDs");std::size_t best=0;std::size_t best_size=0;std::size_t best_false=std::numeric_limits<std::size_t>::max();
  for(const auto&set:t.acceptable_witness_sets){std::size_t hit=0;for(const auto&id:set)if(std::find(p.witness_ids.begin(),p.witness_ids.end(),id)!=p.witness_ids.end())++hit;
   std::size_t fp=0;for(const auto&id:p.witness_ids)if(std::find(set.begin(),set.end(),id)==set.end())++fp;
   if(hit>best||(hit==best&&fp<best_false)){best=hit;best_false=fp;r.witness_recall=set.empty()?1.0:static_cast<double>(hit)/set.size();best_size=set.size();r.false_witness_count=fp;}}
  r.predicted_witness_count=p.witness_ids.size();r.required_witness_count=best_size;r.recalled_witness_count=best;
 }
 return r;
}
MetricSummary IndependentEvaluator::summarize(const std::vector<EvaluationRecord>&records)const{
 MetricSummary m;for(const auto&r:records){++m.examples;if(r.exact_match)++m.exact_matches;if(r.status_matches)++m.status_matches;
  m.answer_elements+=r.required_answer_count;m.answer_elements_covered+=r.covered_answer_count;
  if(r.witness_metric_applicable){m.witness_expected+=r.required_witness_count;m.witness_recalled+=r.recalled_witness_count;m.false_witnesses+=r.false_witness_count;m.witness_predictions+=r.predicted_witness_count;}
  if(r.missing_output)++m.missing_outputs;
 }
 if(m.examples){m.exact_match_rate=static_cast<double>(m.exact_matches)/m.examples;m.status_accuracy=static_cast<double>(m.status_matches)/m.examples;m.answer_coverage=m.answer_elements?static_cast<double>(m.answer_elements_covered)/m.answer_elements:1.0;}
 if(m.witness_expected)m.witness_recall=static_cast<double>(m.witness_recalled)/m.witness_expected;
 if(m.witness_predictions)m.false_witness_rate=static_cast<double>(m.false_witnesses)/m.witness_predictions;
 return m;
}
void PortableRunArtifact::validate()const{
 if(schema_version!=1||run_id.empty()||source_revision.empty()||config_fingerprint.empty()||dataset_fingerprint.empty()||condition_id.empty()||evaluator_version.empty())
  throw std::invalid_argument("portable artifact missing required identity or unsupported schema");
 if(predictions_jsonl.size()>64u*1024u*1024u||evaluations_jsonl.size()>64u*1024u*1024u||traces_jsonl.size()>128u*1024u*1024u||checkpoint_json.size()>128u*1024u*1024u)
  throw std::invalid_argument("portable artifact exceeds schema size bound");
}
std::string PortableRunArtifact::canonical_json(bool digest)const{
 std::ostringstream o;o<<"{\"schema_version\":"<<schema_version
 <<",\"run_id\":"<<quote(run_id)<<",\"source_revision\":"<<quote(source_revision)
 <<",\"config_fingerprint\":"<<quote(config_fingerprint)<<",\"dataset_fingerprint\":"<<quote(dataset_fingerprint)
 <<",\"condition_id\":"<<quote(condition_id)<<",\"evaluator_version\":"<<quote(evaluator_version)
 <<",\"predictions_jsonl\":"<<quote(predictions_jsonl)<<",\"evaluations_jsonl\":"<<quote(evaluations_jsonl)
 <<",\"traces_jsonl\":"<<quote(traces_jsonl)<<",\"checkpoint_json\":"<<quote(checkpoint_json);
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
 auto m=FlatJsonReader(json).object();const std::set<std::string> expected={"schema_version","run_id","source_revision","config_fingerprint","dataset_fingerprint","condition_id","evaluator_version","predictions_jsonl","evaluations_jsonl","traces_jsonl","checkpoint_json","integrity_sha256"};
 if(m.size()!=expected.size())throw std::invalid_argument("portable artifact has missing or unknown fields");
 for(const auto&k:expected)if(!m.count(k))throw std::invalid_argument("portable artifact missing field: "+k);
 PortableRunArtifact a;const auto v=m.at("schema_version");if(v!="1")throw std::invalid_argument("unsupported portable artifact schema_version");a.schema_version=1;
 a.run_id=m.at("run_id");a.source_revision=m.at("source_revision");a.config_fingerprint=m.at("config_fingerprint");a.dataset_fingerprint=m.at("dataset_fingerprint");
 a.condition_id=m.at("condition_id");a.evaluator_version=m.at("evaluator_version");a.predictions_jsonl=m.at("predictions_jsonl");a.evaluations_jsonl=m.at("evaluations_jsonl");
 a.traces_jsonl=m.at("traces_jsonl");a.checkpoint_json=m.at("checkpoint_json");a.integrity_sha256=m.at("integrity_sha256");a.verify();return a;
}
PortableRunArtifact PortableRunArtifact::read(const std::filesystem::path&p){
 std::ifstream in(p,std::ios::binary);if(!in)throw std::runtime_error("cannot open portable artifact");std::ostringstream s;s<<in.rdbuf();if(s.tellp()>static_cast<std::streamoff>(320u*1024u*1024u))throw std::invalid_argument("portable artifact exceeds import bound");return parse(s.str());
}
} // namespace ana::protocol
