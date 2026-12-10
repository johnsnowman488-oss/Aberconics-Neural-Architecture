#include "ana_history.hpp"
#include "ana_experience.hpp"
#include "ana_orchestrator.hpp"
#include "ana_memory.hpp"
#include "ana_protocol.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <functional>
#include <iterator>
#include <iomanip>
#include <locale>
#include <thread>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <set>
#include <type_traits>
#include <vector>
#if defined(__unix__) || defined(__APPLE__)
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/resource.h>
#include <unistd.h>
#elif defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#endif

namespace {
std::uint64_t process_peak_resident_bytes() noexcept {
#if defined(__unix__) || defined(__APPLE__)
 struct rusage usage{};if(::getrusage(RUSAGE_SELF,&usage)!=0||usage.ru_maxrss<0)return 0;
#if defined(__APPLE__)
 return static_cast<std::uint64_t>(usage.ru_maxrss);
#else
 return static_cast<std::uint64_t>(usage.ru_maxrss)*1024ULL;
#endif
#elif defined(_WIN32)
 PROCESS_MEMORY_COUNTERS_EX counters{};if(!::GetProcessMemoryInfo(::GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),sizeof(counters)))return 0;
 return static_cast<std::uint64_t>(counters.PeakWorkingSetSize);
#else
 return 0;
#endif
}
}
namespace ana::history {
namespace {
constexpr char Magic[]="ANASNP01";
constexpr char IndexMagic[]="ANAHIDX1";
constexpr std::uint32_t SnapshotSchema=2;
constexpr std::uint32_t LegacySnapshotSchema=1;
constexpr std::uint32_t HistoricalSchema=1;
std::atomic<std::uint64_t> temp_counter{0};
void put_u8(std::string& b,std::uint8_t v){b.push_back(static_cast<char>(v));}
void put_u32(std::string& b,std::uint32_t v){for(unsigned i=0;i<4;++i)b.push_back(static_cast<char>((v>>(8*i))&0xff));}
void put_u64(std::string& b,std::uint64_t v){for(unsigned i=0;i<8;++i)b.push_back(static_cast<char>((v>>(8*i))&0xff));}
void put_string(std::string& b,const std::string& s){put_u64(b,static_cast<std::uint64_t>(s.size()));b.append(s);}
void put_double(std::string& b,double v){static_assert(sizeof(double)==sizeof(std::uint64_t),"binary64 required");std::uint64_t bits=0;std::memcpy(&bits,&v,sizeof(bits));put_u64(b,bits);}
class Reader {
public:
 explicit Reader(const std::string& bytes):b(bytes){}
 std::uint8_t u8(){need(1);return static_cast<std::uint8_t>(b[p++]);}
 std::uint32_t u32(){std::uint32_t v=0;for(unsigned i=0;i<4;++i)v|=static_cast<std::uint32_t>(u8())<<(8*i);return v;}
 std::uint64_t u64(){std::uint64_t v=0;for(unsigned i=0;i<8;++i)v|=static_cast<std::uint64_t>(u8())<<(8*i);return v;}
 std::string str(){auto n=u64();if(n>static_cast<std::uint64_t>(b.size()-p))throw std::invalid_argument("truncated snapshot string");std::string s=b.substr(p,static_cast<std::size_t>(n));p+=static_cast<std::size_t>(n);return s;}
 double dbl(){auto bits=u64();double v=0;std::memcpy(&v,&bits,sizeof(v));if(!std::isfinite(v))throw std::invalid_argument("non-finite snapshot value");return v;}
 void magic(){magic(Magic);}
 void magic(const char* expected){const auto n=std::strlen(expected);need(n);if(b.compare(p,n,expected,n)!=0)throw std::invalid_argument("invalid ANA history journal magic");p+=n;}
 std::size_t remaining()const noexcept{return b.size()-p;}
 void finish(){if(p!=b.size())throw std::invalid_argument("trailing SOE snapshot bytes");}
private:void need(std::size_t n){if(n>b.size()-p)throw std::invalid_argument("truncated SOE snapshot payload");}const std::string&b;std::size_t p=0;
};
void put_vector(std::string& b,const std::vector<double>& v){put_u64(b,static_cast<std::uint64_t>(v.size()));for(double x:v)put_double(b,x);}
std::vector<double> get_vector(Reader& r,std::uint64_t max){auto n=r.u64();if(n>max||n>static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())||n>r.remaining()/sizeof(double))throw std::invalid_argument("snapshot vector exceeds payload bounds");std::vector<double> v;v.reserve(static_cast<std::size_t>(n));for(std::uint64_t i=0;i<n;++i)v.push_back(r.dbl());return v;}
std::string encode(const SnapshotIdentity& id,const temporal::Snapshot& s){
 ana::validate(s.config,s.kernel,s.state);
 if(s.config.mode!=ana::Mode::InputDriven&&s.config.mode!=ana::Mode::NegativeFeedback)throw std::invalid_argument("unknown SOE mode");
 std::string b(Magic,sizeof(Magic)-1);put_u32(b,SnapshotSchema);
 put_string(b,id.snapshot_id);put_string(b,id.stream_id);put_string(b,id.experience_id);put_u64(b,id.encounter_sequence);
 put_string(b,id.cycle_id);put_u8(b,static_cast<std::uint8_t>(id.capture_point));put_string(b,id.source_commit);put_string(b,id.config_fingerprint);put_string(b,id.access_policy_id);
 put_u64(b,static_cast<std::uint64_t>(s.config.dimension));put_u64(b,static_cast<std::uint64_t>(s.config.channels));
 put_double(b,s.config.dt);put_double(b,s.config.leak);put_u8(b,static_cast<std::uint8_t>(s.config.mode));
 put_vector(b,s.kernel.gamma);put_vector(b,s.kernel.weights);put_vector(b,s.state.u);put_vector(b,s.state.chi);put_double(b,s.state.time);
 return b;
}
struct Decoded { SnapshotIdentity id; temporal::Snapshot snapshot; };
Decoded decode(const std::string& b){
 Reader r(b);r.magic();const auto schema=r.u32();if(schema!=SnapshotSchema&&schema!=LegacySnapshotSchema)throw std::invalid_argument("unsupported SOE snapshot schema");
 Decoded d;auto& id=d.id;id.snapshot_id=r.str();id.stream_id=r.str();id.experience_id=r.str();id.encounter_sequence=r.u64();id.cycle_id=r.str();
 auto cp=r.u8();if(cp!=1&&cp!=2)throw std::invalid_argument("unknown SOE snapshot capture point");id.capture_point=static_cast<CapturePoint>(cp);
 id.source_commit=r.str();id.config_fingerprint=r.str();if(schema>=SnapshotSchema)id.access_policy_id=r.str();
 auto dim=r.u64(),channels=r.u64();if(dim==0||channels==0||dim>10000000||channels>1000000||channels>std::numeric_limits<std::uint64_t>::max()/dim)throw std::invalid_argument("invalid SOE snapshot dimensions");
 auto& s=d.snapshot;s.config.dimension=static_cast<std::size_t>(dim);s.config.channels=static_cast<std::size_t>(channels);
 s.config.dt=r.dbl();s.config.leak=r.dbl();auto mode=r.u8();if(mode>1)throw std::invalid_argument("unknown SOE mode");s.config.mode=static_cast<ana::Mode>(mode);
 const auto max_channels=channels,max_dim=dim,max_chi=channels*dim;
 s.kernel.gamma=get_vector(r,max_channels);s.kernel.weights=get_vector(r,max_channels);s.state.u=get_vector(r,max_dim);s.state.chi=get_vector(r,max_chi);s.state.time=r.dbl();
 r.finish();id.validate();ana::validate(s.config,s.kernel,s.state);return d;
}
void sync_file(const std::filesystem::path& p){
#if defined(__unix__) || defined(__APPLE__)
 int fd=::open(p.c_str(),O_WRONLY);if(fd<0)throw std::runtime_error("cannot open snapshot object for fsync");
 int rc=::fsync(fd),e=errno;::close(fd);if(rc!=0)throw std::runtime_error("snapshot object fsync failed: "+std::string(std::strerror(e)));
#elif defined(_WIN32)
 int fd=::_open(p.string().c_str(),_O_WRONLY|_O_BINARY);if(fd<0)throw std::runtime_error("cannot open snapshot object for commit");
 int rc=::_commit(fd),e=errno;::_close(fd);if(rc!=0)throw std::runtime_error("snapshot object commit failed: "+std::string(std::strerror(e)));
#else
 (void)p;throw std::runtime_error("durable snapshot storage unsupported on this platform");
#endif
}
void sync_dir(const std::filesystem::path& p){
#if defined(__unix__) || defined(__APPLE__)
 int fd=::open(p.c_str(),O_RDONLY);if(fd<0)throw std::runtime_error("cannot open snapshot object directory for fsync");
 int rc=::fsync(fd),e=errno;::close(fd);if(rc!=0)throw std::runtime_error("snapshot object directory fsync failed: "+std::string(std::strerror(e)));
#else
 (void)p;
#endif
}
std::string read_bytes(const std::filesystem::path& p){std::ifstream in(p,std::ios::binary);if(!in)throw std::runtime_error("snapshot object is unavailable");return std::string(std::istreambuf_iterator<char>(in),{});}
void write_all_fd(int fd,const char* data,std::size_t size){
 std::size_t offset=0;while(offset<size){
#if defined(_WIN32)
  const auto chunk=static_cast<unsigned>(std::min<std::size_t>(size-offset,static_cast<std::size_t>(std::numeric_limits<int>::max())));
  const int n=::_write(fd,data+offset,chunk);
#else
  const auto n=::write(fd,data+offset,size-offset);
#endif
  if(n<=0)throw std::runtime_error("durable journal write failed: "+std::string(std::strerror(errno)));
  offset+=static_cast<std::size_t>(n);
 }
}
bool create_index_journal_exclusive(const std::filesystem::path& path){
#if defined(__unix__) || defined(__APPLE__)
 const int fd=::open(path.c_str(),O_WRONLY|O_CREAT|O_EXCL,0666);
 if(fd<0){if(errno==EEXIST)return false;throw std::runtime_error("cannot exclusively create history index journal: "+std::string(std::strerror(errno)));}
 try{write_all_fd(fd,IndexMagic,sizeof(IndexMagic)-1);if(::fsync(fd)!=0)throw std::runtime_error("history index header fsync failed");}catch(...){::close(fd);throw;}::close(fd);return true;
#elif defined(_WIN32)
 const int fd=::_open(path.string().c_str(),_O_WRONLY|_O_CREAT|_O_EXCL|_O_BINARY,_S_IREAD|_S_IWRITE);
 if(fd<0){if(errno==EEXIST)return false;throw std::runtime_error("cannot exclusively create history index journal");}
 try{write_all_fd(fd,IndexMagic,sizeof(IndexMagic)-1);if(::_commit(fd)!=0)throw std::runtime_error("history index header commit failed");}catch(...){::_close(fd);throw;}::_close(fd);return true;
#else
 (void)path;throw std::runtime_error("exclusive durable history journals unsupported on this platform");
#endif
}
void append_journal_durable_locked(const std::filesystem::path& path,const std::string& bytes,std::uint64_t expected_size){
#if defined(__unix__) || defined(__APPLE__)
 const int fd=::open(path.c_str(),O_WRONLY|O_APPEND);if(fd<0)throw std::runtime_error("cannot open history journal for append");
 if(::flock(fd,LOCK_EX)!=0){const int e=errno;::close(fd);throw std::runtime_error("cannot lock history journal: "+std::string(std::strerror(e)));}
 struct stat st{};if(::fstat(fd,&st)!=0||st.st_size<0||static_cast<std::uint64_t>(st.st_size)!=expected_size){::flock(fd,LOCK_UN);::close(fd);throw std::runtime_error("stale history-index writer detected; reopen journal before appending");}
 try{write_all_fd(fd,bytes.data(),bytes.size());if(::fsync(fd)!=0)throw std::runtime_error("history journal fsync failed");}catch(...){::flock(fd,LOCK_UN);::close(fd);throw;}
 ::flock(fd,LOCK_UN);::close(fd);
#elif defined(_WIN32)
 const int fd=::_open(path.string().c_str(),_O_RDWR|_O_BINARY);if(fd<0)throw std::runtime_error("cannot open history journal for append");
 if(::_lseek(fd,0,SEEK_SET)<0||::_locking(fd,_LK_LOCK,1)!=0){::_close(fd);throw std::runtime_error("cannot lock history journal");}
 const auto end=::_lseeki64(fd,0,SEEK_END);
 if(end<0||static_cast<std::uint64_t>(end)!=expected_size){::_lseek(fd,0,SEEK_SET);::_locking(fd,_LK_UNLCK,1);::_close(fd);throw std::runtime_error("stale history-index writer detected; reopen journal before appending");}
 try{write_all_fd(fd,bytes.data(),bytes.size());if(::_commit(fd)!=0)throw std::runtime_error("history journal commit failed");}catch(...){::_lseek(fd,0,SEEK_SET);::_locking(fd,_LK_UNLCK,1);::_close(fd);throw;}
 ::_lseek(fd,0,SEEK_SET);::_locking(fd,_LK_UNLCK,1);::_close(fd);
#else
 (void)path;(void)bytes;(void)expected_size;throw std::runtime_error("durable history journal locking unsupported on this platform");
#endif
}
void write_immutable(const std::filesystem::path& target,const std::string& bytes){
 if(std::filesystem::exists(target)){if(read_bytes(target)!=bytes)throw std::invalid_argument("immutable snapshot identity already maps to different content");return;}
 const auto thread_key=std::hash<std::thread::id>{}(std::this_thread::get_id());
 const auto temp=target.string()+".tmp-"+std::to_string(thread_key)+"-"+std::to_string(temp_counter.fetch_add(1));
 {std::ofstream out(temp,std::ios::binary|std::ios::trunc);if(!out)throw std::runtime_error("cannot create immutable snapshot file");out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));out.flush();if(!out)throw std::runtime_error("immutable snapshot file write failed");out.close();if(!out)throw std::runtime_error("immutable snapshot file close failed");}
 sync_file(temp);std::error_code ec;std::filesystem::rename(temp,target,ec);
 if(ec){if(std::filesystem::exists(target)){std::filesystem::remove(temp);if(read_bytes(target)!=bytes)throw std::invalid_argument("immutable snapshot identity race detected conflicting content");}else throw std::runtime_error("immutable snapshot rename failed: "+ec.message());}
 sync_dir(target.parent_path());
}
}
namespace { std::string json_quote(const std::string& value); }
std::string capture_point_name(CapturePoint p){switch(p){case CapturePoint::BeforeCycle:return "BEFORE_CYCLE";case CapturePoint::AfterCycle:return "AFTER_CYCLE";}throw std::invalid_argument("unknown capture point");}

std::string serialize_cycle_trace(const runtime::CycleTrace& t){
 if(t.cycle_id.empty())throw std::invalid_argument("cycle trace identity is missing");
 auto number=[](double x){if(!std::isfinite(x))throw std::invalid_argument("cycle trace contains non-finite number");std::ostringstream o;o.imbue(std::locale::classic());o<<std::setprecision(std::numeric_limits<double>::max_digits10)<<x;return o.str();};
 auto doubles=[&](const std::vector<double>& v){std::string o="[";for(std::size_t i=0;i<v.size();++i){if(i)o+=",";o+=number(v[i]);}return o+"]";};
 auto strings=[](const std::vector<std::string>& v){std::string o="[";for(std::size_t i=0;i<v.size();++i){if(i)o+=",";o+=json_quote(v[i]);}return o+"]";};
 auto pairs=[](const std::vector<std::pair<std::string,std::string>>& v){std::string o="[";for(std::size_t i=0;i<v.size();++i){if(i)o+=",";o+="["+json_quote(v[i].first)+","+json_quote(v[i].second)+"]";}return o+"]";};
 auto optional_string=[](const std::optional<std::string>& v){return v?json_quote(*v):"null";};
 auto optional_double=[&](const std::optional<double>& v){return v?number(*v):"null";};
 std::string out="{\"schema_version\":1,\"cycle_id\":"+json_quote(t.cycle_id)+",\"observation_id\":"+json_quote(t.observation_id)+",\"source_id\":"+json_quote(t.source_id)+",\"config_hash\":"+json_quote(t.config_hash)+",\"seed\":"+std::to_string(t.seed)+",\"event_time\":"+optional_double(t.event_time)+",\"observed_time\":"+number(t.observed_time)+",\"processing_time\":"+number(t.processing_time);
 out+=",\"observation_features\":"+doubles(t.observation_features)+",\"temporal_readout\":"+doubles(t.temporal_readout)+",\"neural_input\":"+doubles(t.neural_input)+",\"neural_output\":"+doubles(t.neural_output)+",\"semantic_projection\":"+doubles(t.semantic_projection);
 out+=",\"semantic_projection_token_count\":"+std::to_string(t.semantic_projection_token_count)+",\"semantic_projection_collision_count\":"+std::to_string(t.semantic_projection_collision_count)+",\"semantic_projection_version\":"+json_quote(t.semantic_projection_version)+",\"retrieved_fact_ids\":"+strings(t.retrieved_fact_ids);
 out+=",\"relational_query\":{\"subject\":"+optional_string(t.relational_query.subject)+",\"predicate\":"+optional_string(t.relational_query.predicate)+",\"object\":"+optional_string(t.relational_query.object)+",\"source_evidence_id\":"+optional_string(t.relational_query.source_evidence_id)+",\"as_of\":"+optional_double(t.relational_query.as_of)+"}";
 const char* retrieval="NoResult";switch(t.retrieval_status){case relational::RetrievalStatus::NoResult:retrieval="NoResult";break;case relational::RetrievalStatus::Unique:retrieval="Unique";break;case relational::RetrievalStatus::Ambiguous:retrieval="Ambiguous";break;case relational::RetrievalStatus::Conflict:retrieval="Conflict";break;}
 out+=",\"retrieval_status\":"+json_quote(retrieval)+",\"relational_conflicts\":"+pairs(t.relational_conflicts);
 out+=",\"semantic_relations\":{\"records\":[";
 for(std::size_t i=0;i<t.semantic_relations.records.size();++i){if(i)out+=",";const auto& r=t.semantic_relations.records[i];
  out+="{\"fact_id\":"+json_quote(r.fact_id)+",\"subject\":"+json_quote(r.subject)+",\"predicate\":"+json_quote(r.predicate)+",\"object\":"+json_quote(r.object)+",\"evidence_id\":"+json_quote(r.evidence_id)+",\"event_time\":"+number(r.event_time)+",\"observed_time\":"+number(r.observed_time)+",\"valid_until_value\":"+number(r.valid_until)+",\"valid_until_available\":"+(r.valid_until_available?"true":"false")+",\"supersedes_value\":"+json_quote(r.supersedes)+",\"supersedes_available\":"+(r.supersedes_available?"true":"false")+",\"active\":"+(r.active?"true":"false")+",\"context_available\":"+(r.context_available?"true":"false")+"}";
 }
 out+="],\"inverse_rules\":"+pairs(t.semantic_relations.inverse_rules)+",\"composition_rules\":[";
 for(std::size_t i=0;i<t.semantic_relations.composition_rules.size();++i){if(i)out+=",";const auto& r=t.semantic_relations.composition_rules[i];out+="{\"left_predicate\":"+json_quote(r.left_predicate)+",\"right_predicate\":"+json_quote(r.right_predicate)+",\"result_predicate\":"+json_quote(r.result_predicate)+"}";}
 out+="],\"functional_predicates\":"+strings(t.semantic_relations.functional_predicates)+",\"conflicts\":"+pairs(t.semantic_relations.conflicts)+",\"retrieval_status\":"+json_quote(t.semantic_relations.retrieval_status)+",\"total_count\":"+std::to_string(t.semantic_relations.total_count)+",\"overflow_count\":"+std::to_string(t.semantic_relations.overflow_count)+",\"overflow\":"+(t.semantic_relations.overflow?"true":"false")+"}";
 out+=",\"temporal_executed\":"+(t.temporal_executed?std::string("true"):"false")+",\"relational_executed\":"+(t.relational_executed?"true":"false")+",\"neural_executed\":"+(t.neural_executed?"true":"false")+",\"error\":"+json_quote(t.error)+"}";
 return out;
}

void HistoryAccessPolicy::validate() const{
 if(policy_id.empty()||version==0||allowed_reference_access_classes.empty()||allowed_kinds.empty())throw std::invalid_argument("history access policy requires an ID, version, access classes and record kinds");
 std::set<std::string> classes;for(const auto& c:allowed_reference_access_classes)if(c.empty()||!classes.insert(c).second)throw std::invalid_argument("history access policy contains an empty or duplicate access class");
 std::set<unsigned> kinds;for(auto k:allowed_kinds){switch(k){case RecordKind::SoeStateSnapshot:case RecordKind::SoeCycleTrace:case RecordKind::ExperienceEvent:break;default:throw std::invalid_argument("history access policy contains an unknown record kind");}if(!kinds.insert(static_cast<unsigned>(k)).second)throw std::invalid_argument("history access policy contains a duplicate record kind");}
}
bool HistoryAccessPolicy::allows(const std::string& access_class,RecordKind kind)const{
 return std::find(allowed_reference_access_classes.begin(),allowed_reference_access_classes.end(),access_class)!=allowed_reference_access_classes.end()&&std::find(allowed_kinds.begin(),allowed_kinds.end(),kind)!=allowed_kinds.end();
}
void HistoryAccessPolicyRegistry::add(HistoryAccessPolicy policy){
 policy.validate();if(policies_.count(policy.policy_id))throw std::invalid_argument("duplicate history access policy ID");const auto id=policy.policy_id;policies_.emplace(id,std::move(policy));
}
const HistoryAccessPolicy& HistoryAccessPolicyRegistry::at(const std::string& id,std::uint32_t version)const{
 const auto it=policies_.find(id);if(it==policies_.end()||it->second.version!=version)throw std::invalid_argument("unknown or unsupported history access policy/version");return it->second;
}
HistoryAccessPolicyRegistry HistoryAccessPolicyRegistry::ana07_defaults(){
 HistoryAccessPolicyRegistry registry;const std::vector<RecordKind> all_kinds{RecordKind::SoeStateSnapshot,RecordKind::SoeCycleTrace,RecordKind::ExperienceEvent};
 registry.add({"ANA_WP16_DEFAULT",1,{"ANA_WP16_DEFAULT"},all_kinds});
 registry.add({"ANA_WP16_AUDIT_ONLY",1,{"ANA_WP16_AUDIT_ONLY"},all_kinds});
 registry.add({"ANA_WP16_LEARNER",1,{"ANA_WP16_DEFAULT"},all_kinds});
 registry.add({"ANA_WP16_VALIDATION_REVIEWER",1,{"ANA_WP16_VALIDATION_AUDIT"},all_kinds});
 registry.add({"ANA_WP16_HELDOUT_REVIEWER",1,{"ANA_WP16_HELDOUT_AUDIT"},all_kinds});
 registry.add({"ANA_WP16_AUDITOR",1,{"ANA_WP16_DEFAULT","ANA_WP16_AUDIT_ONLY","ANA_WP16_VALIDATION_AUDIT","ANA_WP16_HELDOUT_AUDIT"},all_kinds});
 return registry;
}
std::string history_record_access_class_for_split(ana::task::Split split){
 switch(split){
  case ana::task::Split::Development:return "ANA_WP16_DEFAULT";
  case ana::task::Split::Validation:return "ANA_WP16_VALIDATION_AUDIT";
  case ana::task::Split::HeldOut:return "ANA_WP16_HELDOUT_AUDIT";
 }
 throw std::invalid_argument("unknown dataset split for history access classification");
}
std::string history_record_access_class_for_task(const ana::task::DatasetManifest& manifest,const ana::task::TaskInstance& task){
 if(task.world_id.empty())throw std::invalid_argument("task world identity is required for split-derived history access");
 return history_record_access_class_for_split(manifest.split_for_world(task.world_id));
}
void SnapshotIdentity::validate() const{
 if(snapshot_id.empty()||stream_id.empty()||experience_id.empty()||encounter_sequence==0||cycle_id.empty()||source_commit.empty()||config_fingerprint.empty()||access_policy_id.empty())throw std::invalid_argument("SOE snapshot identity is incomplete");
 if(capture_point!=CapturePoint::BeforeCycle&&capture_point!=CapturePoint::AfterCycle)throw std::invalid_argument("unknown capture point");
}
void SnapshotReference::validate() const{
 if((schema_version!=SnapshotSchema&&schema_version!=LegacySnapshotSchema)||reference_kind!="SOE_STATE_SNAPSHOT"||snapshot_id.empty()||stream_id.empty()||experience_id.empty()||encounter_sequence==0||cycle_id.empty()||source_commit.empty()||config_fingerprint.empty()||access_policy_id.empty()||(schema_version==LegacySnapshotSchema&&access_policy_id!="ANA_WP16_DEFAULT")||digest_sha256.size()!=64||payload_bytes==0)throw std::invalid_argument("SOE snapshot reference is incomplete or unsupported");
 for(unsigned char c:digest_sha256)if(!std::isdigit(c)&&!(c>='a'&&c<='f'))throw std::invalid_argument("snapshot digest must be 64 lowercase hexadecimal characters");
 if(capture_point!=CapturePoint::BeforeCycle&&capture_point!=CapturePoint::AfterCycle)throw std::invalid_argument("unknown capture point");
}
SnapshotStore::SnapshotStore(std::filesystem::path root):root_(std::move(root)){
 if(root_.empty())throw std::invalid_argument("snapshot store root is required");
 std::filesystem::create_directories(root_/"objects");std::filesystem::create_directories(root_/"ids");sync_dir(root_);sync_dir(root_/"objects");sync_dir(root_/"ids");
}
std::filesystem::path SnapshotStore::object_path(const std::string& digest)const{return root_/"objects"/(digest+".snap");}
std::filesystem::path SnapshotStore::identity_path(const std::string& stream,const std::string& id)const{std::string key;put_string(key,stream);put_string(key,id);return root_/"ids"/(ana::protocol::sha256_hex(key)+".ref");}
SnapshotReference SnapshotStore::put(const SnapshotIdentity& id,const temporal::Snapshot& s,HistoryOperationMetrics* metrics){
 const auto started=std::chrono::steady_clock::now();if(metrics)*metrics={};
 id.validate();const auto bytes=encode(id,s);const auto digest=ana::protocol::sha256_hex(bytes);const auto target=object_path(digest);
 const auto index_path=identity_path(id.stream_id,id.snapshot_id);
 write_immutable(index_path,digest);
 write_immutable(target,bytes);
 SnapshotReference ref;ref.schema_version=SnapshotSchema;ref.snapshot_id=id.snapshot_id;ref.stream_id=id.stream_id;ref.experience_id=id.experience_id;ref.encounter_sequence=id.encounter_sequence;ref.cycle_id=id.cycle_id;ref.capture_point=id.capture_point;ref.source_commit=id.source_commit;ref.config_fingerprint=id.config_fingerprint;ref.access_policy_id=id.access_policy_id;ref.digest_sha256=digest;ref.payload_bytes=static_cast<std::uint64_t>(bytes.size());ref.validate();if(metrics){metrics->elapsed_nanoseconds=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-started).count());metrics->bytes_processed=static_cast<std::uint64_t>(bytes.size());metrics->work_units=1;metrics->process_peak_resident_bytes=process_peak_resident_bytes();metrics->working_set_bytes_estimate=static_cast<std::uint64_t>(bytes.capacity()+sizeof(s));}return ref;
}
temporal::Snapshot SnapshotStore::read(const SnapshotReference& ref,HistoryOperationMetrics* metrics)const{
 const auto started=std::chrono::steady_clock::now();if(metrics)*metrics={};
 ref.validate();const auto indexed_digest=read_bytes(identity_path(ref.stream_id,ref.snapshot_id));if(indexed_digest!=ref.digest_sha256)throw std::invalid_argument("SOE snapshot identity index mismatch");const auto bytes=read_bytes(object_path(ref.digest_sha256));if(static_cast<std::uint64_t>(bytes.size())!=ref.payload_bytes||ana::protocol::sha256_hex(bytes)!=ref.digest_sha256)throw std::invalid_argument("SOE snapshot content digest/size mismatch");
 const auto d=decode(bytes);const auto& i=d.id;
 if(i.snapshot_id!=ref.snapshot_id||i.stream_id!=ref.stream_id||i.experience_id!=ref.experience_id||i.encounter_sequence!=ref.encounter_sequence||i.cycle_id!=ref.cycle_id||i.capture_point!=ref.capture_point||i.source_commit!=ref.source_commit||i.config_fingerprint!=ref.config_fingerprint||i.access_policy_id!=ref.access_policy_id)throw std::invalid_argument("SOE snapshot reference identity mismatch");
 if(metrics){metrics->elapsed_nanoseconds=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-started).count());metrics->bytes_processed=static_cast<std::uint64_t>(bytes.size());metrics->work_units=1;metrics->process_peak_resident_bytes=process_peak_resident_bytes();metrics->working_set_bytes_estimate=static_cast<std::uint64_t>(bytes.capacity()+sizeof(d.snapshot));}
 return d.snapshot;
}
void SnapshotStore::verify(const SnapshotReference& ref)const{(void)read(ref);}
std::uint64_t SnapshotStore::stored_payload_bytes()const{
 std::uint64_t total=0;const auto dir=root_/"objects";if(!std::filesystem::exists(dir))return 0;
 for(const auto& e:std::filesystem::directory_iterator(dir)) {
  if(e.is_regular_file()&&e.path().extension()==".snap"){
   const auto n=e.file_size();
   if(n>std::numeric_limits<std::uint64_t>::max()-total)throw std::overflow_error("snapshot storage byte counter overflow");
   total+=n;
  }
 }
 return total;
}

namespace {
std::string json_quote(const std::string& value){
 std::string out="\"";for(unsigned char c:value){switch(c){case '"':out+="\\\"";break;case '\\':out+="\\\\";break;case '\n':out+="\\n";break;case '\r':out+="\\r";break;case '\t':out+="\\t";break;default:if(c<0x20){static const char hex[]="0123456789abcdef";out+="\\u00";out.push_back(hex[c>>4]);out.push_back(hex[c&15]);}else out.push_back(static_cast<char>(c));}}
 return out+"\"";
}
const char* kind_name(RecordKind k){switch(k){case RecordKind::SoeStateSnapshot:return "SOE_STATE_SNAPSHOT";case RecordKind::SoeCycleTrace:return "SOE_CYCLE_TRACE";case RecordKind::ExperienceEvent:return "EXPERIENCE_EVENT";}throw std::invalid_argument("unknown historical record kind");}
bool valid_digest(const std::string& d){if(d.size()!=64)return false;for(unsigned char c:d)if(!std::isdigit(c)&&!(c>='a'&&c<='f'))return false;return true;}
void add_checked(std::uint64_t& target,std::uint64_t value,const char* label){if(value>std::numeric_limits<std::uint64_t>::max()-target)throw std::overflow_error(std::string(label)+" overflow");target+=value;}
std::uint64_t work_cost(std::uint64_t bytes){return 1+(bytes+63)/64;}
HistoryOrderKey order_key(const HistoricalReference& r){return {r.encounter_sequence,r.item_sequence,static_cast<std::uint8_t>(r.kind),r.record_id};}
void increment_live_digest(std::map<std::string,std::uint64_t>& counts,const std::string& digest){
 auto& count=counts[digest];if(count==std::numeric_limits<std::uint64_t>::max())throw std::overflow_error("live history digest reference counter overflow");++count;
}
void decrement_live_digest(std::map<std::string,std::uint64_t>& counts,const std::string& digest){
 auto it=counts.find(digest);if(it==counts.end()||it->second==0)throw std::logic_error("live history digest reference counter underflow");
 if(--it->second==0)counts.erase(it);
}
void index_ordered_reference(std::map<std::string,std::vector<std::pair<HistoryOrderKey,std::string>>>& index,const HistoricalReference& r){
 auto& entries=index[r.stream_id];const auto key=order_key(r);
 auto pos=std::lower_bound(entries.begin(),entries.end(),key,[](const auto& entry,const HistoryOrderKey& value){return entry.first<value;});
 entries.insert(pos,{key,r.record_id});
}
bool ref_less(const HistoricalReference&a,const HistoricalReference&b){if(a.encounter_sequence!=b.encounter_sequence)return a.encounter_sequence<b.encounter_sequence;if(a.item_sequence!=b.item_sequence)return a.item_sequence<b.item_sequence;if(a.kind!=b.kind)return static_cast<unsigned>(a.kind)<static_cast<unsigned>(b.kind);return a.record_id<b.record_id;}
void encode_reference(std::string& b,const HistoricalReference& r){
 r.validate();put_u32(b,r.schema_version);put_u8(b,static_cast<std::uint8_t>(r.kind));put_string(b,r.record_id);put_string(b,r.stream_id);put_string(b,r.experience_id);put_u64(b,r.encounter_sequence);put_u64(b,r.item_sequence);put_string(b,r.cycle_id);put_string(b,r.capture_point);put_string(b,r.source_commit);put_string(b,r.config_fingerprint);put_string(b,r.digest_sha256);put_u64(b,r.payload_bytes);put_string(b,r.access_policy_id);put_string(b,r.retention_class);
}
HistoricalReference decode_reference(Reader& r){
 HistoricalReference h;h.schema_version=r.u32();auto kind=r.u8();if(kind<1||kind>3)throw std::invalid_argument("unknown journal historical record kind");h.kind=static_cast<RecordKind>(kind);h.record_id=r.str();h.stream_id=r.str();h.experience_id=r.str();h.encounter_sequence=r.u64();h.item_sequence=r.u64();h.cycle_id=r.str();h.capture_point=r.str();h.source_commit=r.str();h.config_fingerprint=r.str();h.digest_sha256=r.str();h.payload_bytes=r.u64();h.access_policy_id=r.str();h.retention_class=r.str();h.validate();return h;
}
std::string gaps_json(const std::vector<SequenceGap>& gaps){std::string out="[";for(std::size_t i=0;i<gaps.size();++i){if(i)out+=",";out+="{\"first\":"+std::to_string(gaps[i].first_sequence)+",\"last\":"+std::to_string(gaps[i].last_sequence)+",\"reason\":"+json_quote(gaps[i].reason)+"}";}return out+"]";}
std::string refs_json(const std::vector<HistoricalReference>& refs){std::string out="[";for(std::size_t i=0;i<refs.size();++i){if(i)out+=",";out+=refs[i].canonical_json();}return out+"]";}
}
void HistoricalReference::validate()const{
 if(schema_version!=HistoricalSchema||record_id.empty()||stream_id.empty()||experience_id.empty()||encounter_sequence==0||!valid_digest(digest_sha256)||payload_bytes==0||access_policy_id.empty()||retention_class.empty())throw std::invalid_argument("historical reference identity/digest/access/retention metadata is incomplete");
 (void)kind_name(kind);
 if(kind!=RecordKind::ExperienceEvent&&cycle_id.empty())throw std::invalid_argument("SOE snapshot/trace reference requires cycle identity");
 const bool valid_capture_point=capture_point=="BEFORE_CYCLE"||capture_point=="AFTER_CYCLE";
 if(kind==RecordKind::SoeStateSnapshot&&(!valid_capture_point||source_commit.empty()||config_fingerprint.empty()))throw std::invalid_argument("SOE snapshot reference requires capture boundary and producer/config identity");
 if(kind!=RecordKind::SoeStateSnapshot&&(!capture_point.empty()||!source_commit.empty()||!config_fingerprint.empty()))throw std::invalid_argument("non-snapshot reference cannot carry snapshot-only metadata");
 if((kind==RecordKind::SoeCycleTrace||kind==RecordKind::ExperienceEvent)&&item_sequence==0)throw std::invalid_argument("trace/event reference requires item sequence");
}
std::string HistoricalReference::canonical_json()const{
 validate();return "{\"schema_version\":"+std::to_string(schema_version)+",\"kind\":"+json_quote(kind_name(kind))+",\"record_id\":"+json_quote(record_id)+",\"stream_id\":"+json_quote(stream_id)+",\"experience_id\":"+json_quote(experience_id)+",\"encounter_sequence\":"+std::to_string(encounter_sequence)+",\"item_sequence\":"+std::to_string(item_sequence)+",\"cycle_id\":"+json_quote(cycle_id)+",\"capture_point\":"+json_quote(capture_point)+",\"source_commit\":"+json_quote(source_commit)+",\"config_fingerprint\":"+json_quote(config_fingerprint)+",\"digest_sha256\":"+json_quote(digest_sha256)+",\"payload_bytes\":"+std::to_string(payload_bytes)+",\"access_policy_id\":"+json_quote(access_policy_id)+",\"retention_class\":"+json_quote(retention_class)+"}";
}
void RetrievalRequest::validate()const{
 if(request_id.empty()||stream_id.empty()||current_experience_id.empty()||current_sequence==0||first_sequence==0||last_sequence<first_sequence||last_sequence>current_sequence||query_identity.empty()||access_policy_id.empty()||access_policy_version==0||retrieval_policy_id.empty()||retrieval_policy_version==0||max_candidates==0||max_reference_bytes==0||max_work_units==0||allowed_kinds.empty())throw std::invalid_argument("retrieval request identity, window, policy, kinds and explicit nonzero budgets are required");
 std::set<unsigned> kinds;for(auto k:allowed_kinds){(void)kind_name(k);if(!kinds.insert(static_cast<unsigned>(k)).second)throw std::invalid_argument("duplicate allowed historical record kind");}
}
std::string RetrievalReceipt::canonical_json(bool include_digest)const{
 std::string out="{\"request_id\":"+json_quote(request_id)+",\"stream_id\":"+json_quote(stream_id)+",\"current_experience_id\":"+json_quote(current_experience_id)+",\"current_sequence\":"+std::to_string(current_sequence)+",\"first_sequence\":"+std::to_string(first_sequence)+",\"last_sequence\":"+std::to_string(last_sequence)+",\"query_identity\":"+json_quote(query_identity)+",\"access_policy_id\":"+json_quote(access_policy_id)+",\"access_policy_version\":"+std::to_string(access_policy_version)+",\"max_candidates\":"+std::to_string(max_candidates)+",\"max_reference_bytes\":"+std::to_string(max_reference_bytes)+",\"max_work_units\":"+std::to_string(max_work_units)+",\"retrieval_policy_id\":"+json_quote(retrieval_policy_id)+",\"retrieval_policy_version\":"+std::to_string(retrieval_policy_version)+",\"candidate_manifest_sha256\":"+json_quote(candidate_manifest_sha256)+",\"candidate_count\":"+std::to_string(candidate_count)+",\"future_excluded_count\":"+std::to_string(future_excluded_count)+",\"candidates_inspected\":"+std::to_string(candidates_inspected)+",\"uninspected_candidates\":"+std::to_string(uninspected_candidates)+",\"candidate_manifest_complete\":"+(candidate_manifest_complete?"true":"false")+",\"gaps_complete\":"+(gaps_complete?"true":"false")+",\"selected\":"+refs_json(selected)+",\"selection_decisions\":[";
 for(std::size_t i=0;i<selection_decisions.size();++i){if(i)out+=",";out+="{\"record_id\":"+json_quote(selection_decisions[i].record_id)+",\"reason\":"+json_quote(selection_decisions[i].reason)+",\"tie_break\":"+json_quote(selection_decisions[i].tie_break)+"}";}
 out+="],\"excluded\":[";
 for(std::size_t i=0;i<excluded.size();++i){if(i)out+=",";out+="{\"record_id\":"+json_quote(excluded[i].record_id)+",\"reason\":"+json_quote(excluded[i].reason)+"}";}
 out+="],\"gaps\":"+gaps_json(gaps)+",\"bytes_inspected\":"+std::to_string(bytes_inspected)+",\"reference_bytes_returned\":"+std::to_string(reference_bytes_returned)+",\"payload_bytes_referenced\":"+std::to_string(payload_bytes_referenced)+",\"work_units\":"+std::to_string(work_units)+",\"truncated\":"+(truncated?"true":"false");
 if(include_digest)out+=",\"digest_sha256\":"+json_quote(digest_sha256);
 return out+"}";
}
void RetrievalReceipt::seal(){digest_sha256=ana::protocol::sha256_hex(canonical_json(false));}
void RetrievalReceipt::verify()const{
 if(request_id.empty()||stream_id.empty()||current_experience_id.empty()||current_sequence==0||first_sequence==0||last_sequence<first_sequence||last_sequence>current_sequence||query_identity.empty()||access_policy_id.empty()||access_policy_version==0||max_candidates==0||max_reference_bytes==0||max_work_units==0||retrieval_policy_id.empty()||retrieval_policy_version==0||candidate_count<candidates_inspected||uninspected_candidates!=candidate_count-candidates_inspected||candidate_manifest_complete!=(uninspected_candidates==0)||gaps_complete!=candidate_manifest_complete||candidates_inspected>max_candidates||!valid_digest(candidate_manifest_sha256)||!valid_digest(digest_sha256)||ana::protocol::sha256_hex(canonical_json(false))!=digest_sha256||selection_decisions.size()!=selected.size())throw std::invalid_argument("retrieval receipt identity/digest verification failed");
 std::uint64_t expected_reference_bytes=0,expected_payload_bytes=0;
 for(std::size_t i=0;i<selected.size();++i){
  selected[i].validate();
  if(selection_decisions[i].record_id!=selected[i].record_id||selection_decisions[i].reason.empty()||selection_decisions[i].tie_break.empty())throw std::invalid_argument("retrieval receipt selection decision mismatch");
  if(i&&ref_less(selected[i],selected[i-1]))throw std::invalid_argument("retrieval receipt selected references are not deterministically ordered");
  add_checked(expected_reference_bytes,static_cast<std::uint64_t>(selected[i].canonical_json().size()),"receipt reference bytes");
  add_checked(expected_payload_bytes,selected[i].payload_bytes,"receipt payload bytes");
 }
 if(expected_reference_bytes!=reference_bytes_returned||expected_payload_bytes!=payload_bytes_referenced||candidates_inspected>max_candidates||reference_bytes_returned>max_reference_bytes||work_units>max_work_units||work_units<candidates_inspected||bytes_inspected<reference_bytes_returned)throw std::invalid_argument("retrieval receipt resource accounting is inconsistent");
}
void RetrievalReceipt::persist(const std::filesystem::path& path)const{
 verify();if(path.empty())throw std::invalid_argument("retrieval receipt persistence path is required");
 if(path.has_parent_path())std::filesystem::create_directories(path.parent_path());
 write_immutable(path,canonical_json());
}
void RetrievalReceipt::verify_persisted(const std::filesystem::path& path)const{
 verify();if(path.empty()||read_bytes(path)!=canonical_json())throw std::invalid_argument("persisted retrieval receipt differs from sealed receipt");
}
std::string ExactTailManifest::canonical_json(bool include_digest)const{
 std::string out="{\"tail_id\":"+json_quote(tail_id)+",\"stream_id\":"+json_quote(stream_id)+",\"first_sequence\":"+std::to_string(first_sequence)+",\"last_sequence\":"+std::to_string(last_sequence)+",\"members\":"+refs_json(members)+",\"tombstones\":[";
 for(std::size_t i=0;i<tombstones.size();++i){if(i)out+=",";out+="{\"reference\":"+tombstones[i].reference.canonical_json()+",\"reason\":"+json_quote(tombstones[i].reason)+",\"retention_policy_id\":"+json_quote(tombstones[i].retention_policy_id)+",\"retention_policy_version\":"+std::to_string(tombstones[i].retention_policy_version)+"}";}
 out+="],\"gaps\":"+gaps_json(gaps)+",\"source_receipt_digest\":"+json_quote(source_receipt_digest);
 if(include_digest)out+=",\"digest_sha256\":"+json_quote(digest_sha256);
 return out+"}";
}
void ExactTailManifest::seal(){digest_sha256=ana::protocol::sha256_hex(canonical_json(false));}
void ExactTailManifest::verify()const{
 if(tail_id.empty()||stream_id.empty()||first_sequence==0||last_sequence<first_sequence||!valid_digest(source_receipt_digest)||!valid_digest(digest_sha256)||ana::protocol::sha256_hex(canonical_json(false))!=digest_sha256)throw std::invalid_argument("exact-tail manifest identity/digest verification failed");
 std::set<std::string> member_ids;const HistoricalReference* previous_ref=nullptr;
 for(const auto& r:members){r.validate();if(r.stream_id!=stream_id||r.encounter_sequence<first_sequence||r.encounter_sequence>last_sequence||(previous_ref&&ref_less(r,*previous_ref))||!member_ids.insert(r.record_id).second)throw std::invalid_argument("tail member stream/range/order/identity mismatch");previous_ref=&r;}
 previous_ref=nullptr;std::set<std::string> tombstone_ids;
 for(const auto& t:tombstones){t.reference.validate();if(t.reference.stream_id!=stream_id||t.reference.encounter_sequence<first_sequence||t.reference.encounter_sequence>last_sequence||t.reason.empty()||t.retention_policy_id.empty()||t.retention_policy_version==0||member_ids.count(t.reference.record_id)||!tombstone_ids.insert(t.reference.record_id).second||(previous_ref&&ref_less(t.reference,*previous_ref)))throw std::invalid_argument("tail tombstone stream/range/order/identity mismatch");previous_ref=&t.reference;}
 for(const auto& g:gaps)if(g.first_sequence==0||g.last_sequence<g.first_sequence||g.first_sequence<first_sequence||g.last_sequence>last_sequence||g.reason.empty())throw std::invalid_argument("invalid exact-tail gap");
}
void ExactTailManifest::persist(const std::filesystem::path& path)const{
 verify();if(path.empty())throw std::invalid_argument("exact-tail manifest persistence path is required");
 if(path.has_parent_path())std::filesystem::create_directories(path.parent_path());
 write_immutable(path,canonical_json());
}
void ExactTailManifest::verify_persisted(const std::filesystem::path& path)const{
 verify();if(path.empty()||read_bytes(path)!=canonical_json())throw std::invalid_argument("persisted exact-tail manifest differs from sealed manifest");
}
HistoricalReference reference_for_snapshot(const SnapshotReference& r){
 r.validate();HistoricalReference h;h.kind=RecordKind::SoeStateSnapshot;h.record_id=r.snapshot_id;h.stream_id=r.stream_id;h.experience_id=r.experience_id;h.encounter_sequence=r.encounter_sequence;h.cycle_id=r.cycle_id;h.capture_point=capture_point_name(r.capture_point);h.source_commit=r.source_commit;h.config_fingerprint=r.config_fingerprint;h.access_policy_id=r.access_policy_id;h.digest_sha256=r.digest_sha256;h.payload_bytes=r.payload_bytes;h.retention_class="EXACT_SNAPSHOT";h.validate();return h;
}
HistoryPayloadStore::HistoryPayloadStore(std::filesystem::path root):root_(std::move(root)){
 if(root_.empty())throw std::invalid_argument("history payload store root is required");
 std::filesystem::create_directories(root_/"objects");std::filesystem::create_directories(root_/"ids");sync_dir(root_);sync_dir(root_/"objects");sync_dir(root_/"ids");
}
std::filesystem::path HistoryPayloadStore::object_path(const std::string& digest)const{return root_/"objects"/(digest+".blob");}
std::filesystem::path HistoryPayloadStore::identity_path(const std::string& stream,const std::string& id)const{std::string key;put_string(key,stream);put_string(key,id);return root_/"ids"/(ana::protocol::sha256_hex(key)+".ref");}
HistoricalReference HistoryPayloadStore::put(RecordKind kind,const std::string& id,const std::string& stream,const std::string& experience,std::uint64_t encounter,std::uint64_t item,const std::string& cycle,const std::string& access,const std::string& payload,HistoryOperationMetrics* metrics){
 const auto started=std::chrono::steady_clock::now();if(metrics)*metrics={};
 if(kind!=RecordKind::SoeCycleTrace&&kind!=RecordKind::ExperienceEvent)throw std::invalid_argument("opaque payload store accepts only exact trace or experience-event records");
 if(payload.empty())throw std::invalid_argument("exact historical payload cannot be empty");
 HistoricalReference ref;ref.kind=kind;ref.record_id=id;ref.stream_id=stream;ref.experience_id=experience;ref.encounter_sequence=encounter;ref.item_sequence=item;ref.cycle_id=cycle;ref.digest_sha256=ana::protocol::sha256_hex(payload);ref.payload_bytes=static_cast<std::uint64_t>(payload.size());ref.access_policy_id=access;ref.retention_class=(kind==RecordKind::SoeCycleTrace?"EXACT_TRACE":"EXACT_EVENT");ref.validate();
 write_immutable(identity_path(stream,id),ref.digest_sha256);write_immutable(object_path(ref.digest_sha256),payload);if(metrics){metrics->elapsed_nanoseconds=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-started).count());metrics->bytes_processed=static_cast<std::uint64_t>(payload.size());metrics->work_units=1;metrics->process_peak_resident_bytes=process_peak_resident_bytes();metrics->working_set_bytes_estimate=static_cast<std::uint64_t>(payload.capacity()+sizeof(ref));}return ref;
}
HistoricalReference HistoryPayloadStore::put_experience_event(const experience::LifecycleEvent& event,const std::string& access_policy_id,HistoryOperationMetrics* metrics){
 event.verify();return put(RecordKind::ExperienceEvent,event.event_id,event.stream_id,event.experience_id,event.encounter_sequence,event.event_sequence,"",access_policy_id,event.canonical_json(),metrics);
}
HistoricalReference HistoryPayloadStore::put_cycle_trace(const std::string& record_id,const std::string& stream_id,const std::string& experience_id,std::uint64_t encounter_sequence,std::uint64_t item_sequence,const runtime::CycleTrace& trace,HistoryOperationMetrics* metrics){
 return put(RecordKind::SoeCycleTrace,record_id,stream_id,experience_id,encounter_sequence,item_sequence,trace.cycle_id,"ANA_WP16_AUDIT_ONLY",serialize_cycle_trace(trace),metrics);
}
std::string HistoryPayloadStore::read(const HistoricalReference& ref,HistoryOperationMetrics* metrics)const{
 const auto started=std::chrono::steady_clock::now();if(metrics)*metrics={};
 ref.validate();if(ref.kind!=RecordKind::SoeCycleTrace&&ref.kind!=RecordKind::ExperienceEvent)throw std::invalid_argument("opaque payload store cannot resolve SOE snapshot references");
 if(read_bytes(identity_path(ref.stream_id,ref.record_id))!=ref.digest_sha256)throw std::invalid_argument("historical payload identity index mismatch");
 const auto payload=read_bytes(object_path(ref.digest_sha256));if(payload.size()!=ref.payload_bytes||ana::protocol::sha256_hex(payload)!=ref.digest_sha256)throw std::invalid_argument("historical payload digest/size mismatch");if(metrics){metrics->elapsed_nanoseconds=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-started).count());metrics->bytes_processed=static_cast<std::uint64_t>(payload.size());metrics->work_units=1;metrics->process_peak_resident_bytes=process_peak_resident_bytes();metrics->working_set_bytes_estimate=static_cast<std::uint64_t>(payload.capacity()+sizeof(ref));}return payload;
}
void HistoryPayloadStore::verify(const HistoricalReference& ref)const{(void)read(ref);}
std::uint64_t HistoryPayloadStore::stored_payload_bytes()const{
 std::uint64_t total=0;const auto dir=root_/"objects";if(!std::filesystem::exists(dir))return 0;
 for(const auto& e:std::filesystem::directory_iterator(dir)) {
  if(e.is_regular_file()&&e.path().extension()==".blob"){
   const auto n=e.file_size();
   if(n>std::numeric_limits<std::uint64_t>::max()-total)throw std::overflow_error("history payload byte counter overflow");
   total+=n;
  }
 }
 return total;
}
HistoryIndex::HistoryIndex(std::filesystem::path path):journal_path_(std::move(path)){
 if(journal_path_.empty())throw std::invalid_argument("history index journal path is required");
 if(journal_path_.has_parent_path())std::filesystem::create_directories(journal_path_.parent_path());
 if(std::filesystem::exists(journal_path_)){load_journal();return;}
 if(!create_index_journal_exclusive(journal_path_)){load_journal();return;}
 journal_size_bytes_=sizeof(IndexMagic)-1;
 sync_dir(journal_path_.has_parent_path()?journal_path_.parent_path():std::filesystem::path("."));
}
void HistoryIndex::append_journal_event(std::uint8_t operation,const HistoricalReference* reference,const std::string& id,const std::string& reason,const std::string& policy_id,std::uint32_t policy_version,const std::vector<std::string>& checkpoint_record_ids){
 if(journal_path_.empty())return;
 if(poisoned_)throw std::logic_error("history index is poisoned after an uncertain journal write");
 poisoned_=true;
 std::string frame;put_u64(frame,next_journal_sequence_);put_u8(frame,operation);put_string(frame,previous_journal_digest_);
 if(operation==1){if(!reference)throw std::logic_error("history journal add event missing reference");encode_reference(frame,*reference);}
 else if(operation==2){put_string(frame,id);put_string(frame,reason);put_string(frame,policy_id);put_u32(frame,policy_version);}
 else if(operation==3){put_string(frame,id);put_u64(frame,checkpoint_record_ids.size());for(const auto& record_id:checkpoint_record_ids)put_string(frame,record_id);}
 else if(operation==4){put_string(frame,id);put_string(frame,reason);put_string(frame,policy_id);put_u32(frame,policy_version);}
 else throw std::logic_error("unknown history journal operation");
 const auto digest=ana::protocol::sha256_hex(frame);std::string encoded;put_string(encoded,frame);put_string(encoded,digest);
 if(encoded.size()>std::numeric_limits<std::uint64_t>::max()-journal_size_bytes_)throw std::overflow_error("history journal byte counter overflow");
 append_journal_durable_locked(journal_path_,encoded,journal_size_bytes_);
 journal_size_bytes_+=static_cast<std::uint64_t>(encoded.size());previous_journal_digest_=digest;++next_journal_sequence_;poisoned_=false;
}
void HistoryIndex::load_journal(){
 const auto bytes=read_bytes(journal_path_);Reader journal(bytes);journal.magic(IndexMagic);
 while(journal.remaining()!=0){
  const auto frame=journal.str();const auto digest=journal.str();
  if(!valid_digest(digest)||ana::protocol::sha256_hex(frame)!=digest)throw std::invalid_argument("history index journal event digest mismatch");
  Reader event(frame);const auto sequence=event.u64();const auto operation=event.u8();const auto previous=event.str();
  if(sequence!=next_journal_sequence_||previous!=previous_journal_digest_)throw std::invalid_argument("history index journal sequence/hash-chain mismatch");
  if(operation==1){
   auto reference=decode_reference(event);if(records_.count(reference.record_id))throw std::invalid_argument("duplicate historical record in append-only journal");const auto id=reference.record_id,stream=reference.stream_id,digest=reference.digest_sha256;index_ordered_reference(stream_order_,reference);records_.emplace(id,std::move(reference));increment_live_digest(live_digest_counts_,digest);
  }else if(operation==2){
   const auto id=event.str(),reason=event.str(),policy=event.str();const auto version=event.u32();if(id.empty()||reason.empty()||policy.empty()||version==0||!records_.count(id)||tombstones_.count(id)||record_is_checkpoint_pinned(id))throw std::invalid_argument("invalid or checkpoint-pinned history tombstone");tombstones_.emplace(id,TombstoneRecord{reason,policy,version});decrement_live_digest(live_digest_counts_,records_.at(id).digest_sha256);
  }else if(operation==3){
   const auto checkpoint_id=event.str();const auto count=event.u64();
   if(checkpoint_id.empty()||count==0||count>records_.size()||checkpoint_pins_.count(checkpoint_id))throw std::invalid_argument("invalid or duplicate checkpoint history pin");
   std::vector<std::string> ids;std::set<std::string> unique;
   for(std::uint64_t i=0;i<count;++i){auto record_id=event.str();if(record_id.empty()||!unique.insert(record_id).second||!records_.count(record_id)||tombstones_.count(record_id))throw std::invalid_argument("checkpoint history pin references an unavailable/duplicate record");ids.push_back(record_id);increment_live_digest(checkpoint_pinned_digest_counts_,records_.at(record_id).digest_sha256);}
   checkpoint_pins_.emplace(checkpoint_id,std::move(ids));
  }else if(operation==4){
   const auto checkpoint_id=event.str(),reason=event.str(),policy=event.str();const auto version=event.u32();
   auto pin=checkpoint_pins_.find(checkpoint_id);
   if(checkpoint_id.empty()||reason.empty()||policy.empty()||version==0||pin==checkpoint_pins_.end())throw std::invalid_argument("invalid checkpoint history pin release");
   for(const auto& record_id:pin->second)decrement_live_digest(checkpoint_pinned_digest_counts_,records_.at(record_id).digest_sha256);
   checkpoint_pins_.erase(pin);
  }else throw std::invalid_argument("unknown history journal operation");
  event.finish();previous_journal_digest_=digest;++next_journal_sequence_;
 }
 journal_size_bytes_=static_cast<std::uint64_t>(bytes.size());
}
void HistoryIndex::require_available(const HistoricalReference& reference)const{
 if(poisoned_)throw std::logic_error("history index is poisoned; reopen and verify its journal");
 reference.validate();auto it=records_.find(reference.record_id);
 if(it==records_.end()||it->second.canonical_json()!=reference.canonical_json())throw std::invalid_argument("historical reference is unknown or does not match indexed immutable identity");
 auto t=tombstones_.find(reference.record_id);if(t!=tombstones_.end())throw std::invalid_argument("historical reference is tombstoned by "+t->second.policy_id+": "+t->second.reason);
}
std::string HistoryIndex::read_payload(const HistoricalReference& reference,const HistoryPayloadStore& store,const std::string& access_policy_id)const{
 if(access_policy_id.empty()||reference.access_policy_id!=access_policy_id)throw std::invalid_argument("historical payload access policy mismatch");
 require_available(reference);return store.read(reference);
}
temporal::Snapshot HistoryIndex::read_snapshot(const SnapshotReference& reference,const SnapshotStore& store,const std::string& access_policy_id)const{
 const auto indexed=reference_for_snapshot(reference);if(access_policy_id.empty()||indexed.access_policy_id!=access_policy_id)throw std::invalid_argument("SOE snapshot access policy mismatch");require_available(indexed);return store.read(reference);
}
std::string HistoryIndex::read_payload(const HistoricalReference& reference,const HistoryPayloadStore& store,const std::string& access_policy_id,const HistoryAccessPolicyRegistry& policies)const{
 const auto& policy=policies.at(access_policy_id);if(!policy.allows(reference.access_policy_id,reference.kind))throw std::invalid_argument("historical payload is outside the registered access policy");
 require_available(reference);return store.read(reference);
}
temporal::Snapshot HistoryIndex::read_snapshot(const SnapshotReference& reference,const SnapshotStore& store,const std::string& access_policy_id,const HistoryAccessPolicyRegistry& policies)const{
 const auto indexed=reference_for_snapshot(reference);const auto& policy=policies.at(access_policy_id);
 if(!policy.allows(indexed.access_policy_id,indexed.kind))throw std::invalid_argument("SOE snapshot is outside the registered access policy");
 require_available(indexed);return store.read(reference);
}
HistoryIndexResourceStats HistoryIndex::resource_stats()const{
 if(poisoned_)throw std::logic_error("history index is poisoned; reopen and verify its journal");
 HistoryIndexResourceStats stats;stats.record_count=static_cast<std::uint64_t>(records_.size());stats.tombstone_count=static_cast<std::uint64_t>(tombstones_.size());stats.journal_bytes=journal_size_bytes_;
 std::uint64_t estimate=sizeof(*this);
 for(const auto& p:records_){
  const auto& r=p.second;++stats.records_by_kind[r.kind];++stats.records_by_retention_class[r.retention_class];add_checked(stats.indexed_payload_bytes_by_retention_class[r.retention_class],r.payload_bytes,"retention-class payload bytes");if(!tombstones_.count(p.first))add_checked(stats.live_payload_bytes_by_retention_class[r.retention_class],r.payload_bytes,"live retention-class payload bytes");
  add_checked(estimate,static_cast<std::uint64_t>(sizeof(r)+3*sizeof(void*)+p.first.capacity()+r.stream_id.capacity()+r.experience_id.capacity()+r.cycle_id.capacity()+r.capture_point.capacity()+r.source_commit.capacity()+r.config_fingerprint.capacity()+r.digest_sha256.capacity()+r.access_policy_id.capacity()+r.retention_class.capacity()),"history index memory estimate");
 }
 for(const auto& p:stream_order_)add_checked(estimate,static_cast<std::uint64_t>(p.first.capacity()+3*sizeof(void*)+p.second.capacity()*sizeof(std::pair<HistoryOrderKey,std::string>)),"history index memory estimate");
 for(const auto& p:tombstones_)add_checked(estimate,static_cast<std::uint64_t>(sizeof(p.second)+3*sizeof(void*)+p.first.capacity()+p.second.reason.capacity()+p.second.policy_id.capacity()),"history index memory estimate");
 for(const auto& p:live_digest_counts_)add_checked(estimate,static_cast<std::uint64_t>(sizeof(p.second)+3*sizeof(void*)+p.first.capacity()),"history index memory estimate");
 std::set<std::string> pinned_digests;
 for(const auto& pin:checkpoint_pins_){stats.checkpoint_pin_count+=static_cast<std::uint64_t>(pin.second.size());
  add_checked(estimate,static_cast<std::uint64_t>(pin.first.capacity()+3*sizeof(void*)+pin.second.capacity()*sizeof(std::string)),"history checkpoint pin memory estimate");
  for(const auto& id:pin.second){const auto& ref=records_.at(id);if(pinned_digests.insert(ref.digest_sha256).second)
   add_checked(stats.checkpoint_pinned_payload_bytes,ref.payload_bytes,"checkpoint-pinned history payload bytes");}}
 for(const auto& p:checkpoint_pinned_digest_counts_)add_checked(estimate,static_cast<std::uint64_t>(sizeof(p.second)+3*sizeof(void*)+p.first.capacity()),"history checkpoint digest-pin memory estimate");
 stats.estimated_index_bytes=estimate;return stats;
}
bool HistoryIndex::is_payload_live(const std::string& digest)const{
 if(poisoned_)throw std::logic_error("history index is poisoned; reopen and verify its journal");
 if(!valid_digest(digest))throw std::invalid_argument("invalid payload digest query");
 const auto it=live_digest_counts_.find(digest);if(it!=live_digest_counts_.end()&&it->second>0)return true;
 const auto pinned=checkpoint_pinned_digest_counts_.find(digest);return pinned!=checkpoint_pinned_digest_counts_.end()&&pinned->second>0;
}
std::uint64_t SnapshotStore::collect_garbage(const HistoryIndex& index,HistoryOperationMetrics* metrics){
 const auto started=std::chrono::steady_clock::now();if(metrics)*metrics={};std::uint64_t examined=0;
 index.verify_journal();std::uint64_t removed=0;bool changed=false;const auto dir=root_/"objects";
 for(const auto& e:std::filesystem::directory_iterator(dir)){
  if(e.is_regular_file()&&e.path().extension()==".snap"){++examined;
   const auto digest=e.path().stem().string();
   if(!index.is_payload_live(digest)){
    const auto bytes=e.file_size();if(bytes>std::numeric_limits<std::uint64_t>::max()-removed)throw std::overflow_error("snapshot garbage collection byte counter overflow");
    std::filesystem::remove(e.path());removed+=bytes;changed=true;
   }
  }
 }
 if(changed)sync_dir(dir);
 if(metrics){metrics->elapsed_nanoseconds=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-started).count());metrics->bytes_processed=removed;metrics->work_units=examined;metrics->process_peak_resident_bytes=process_peak_resident_bytes();metrics->working_set_bytes_estimate=sizeof(std::filesystem::directory_entry);}
 return removed;
}
std::uint64_t HistoryPayloadStore::collect_garbage(const HistoryIndex& index,HistoryOperationMetrics* metrics){
 const auto started=std::chrono::steady_clock::now();if(metrics)*metrics={};std::uint64_t examined=0;
 index.verify_journal();std::uint64_t removed=0;bool changed=false;const auto dir=root_/"objects";
 for(const auto& e:std::filesystem::directory_iterator(dir)){
  if(e.is_regular_file()&&e.path().extension()==".blob"){++examined;
   const auto digest=e.path().stem().string();
   if(!index.is_payload_live(digest)){
    const auto bytes=e.file_size();if(bytes>std::numeric_limits<std::uint64_t>::max()-removed)throw std::overflow_error("history payload garbage collection byte counter overflow");
    std::filesystem::remove(e.path());removed+=bytes;changed=true;
   }
  }
 }
 if(changed)sync_dir(dir);
 if(metrics){metrics->elapsed_nanoseconds=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-started).count());metrics->bytes_processed=removed;metrics->work_units=examined;metrics->process_peak_resident_bytes=process_peak_resident_bytes();metrics->working_set_bytes_estimate=sizeof(std::filesystem::directory_entry);}
 return removed;
}
void HistoryIndex::verify_journal()const{
 if(poisoned_)throw std::logic_error("history index is poisoned; reopen it to verify the durable journal");
 if(journal_path_.empty())throw std::logic_error("in-memory history index has no durable journal");
 HistoryIndex verified(journal_path_);
 if(verified.journal_size_bytes_!=journal_size_bytes_||verified.records_.size()!=records_.size()||verified.stream_order_!=stream_order_||verified.tombstones_.size()!=tombstones_.size())throw std::invalid_argument("history journal does not match in-memory index");
 for(const auto& p:records_){auto it=verified.records_.find(p.first);if(it==verified.records_.end()||it->second.canonical_json()!=p.second.canonical_json())throw std::invalid_argument("history journal record differs from in-memory index");}
 for(const auto& p:tombstones_){auto it=verified.tombstones_.find(p.first);if(it==verified.tombstones_.end()||it->second.reason!=p.second.reason||it->second.policy_id!=p.second.policy_id||it->second.policy_version!=p.second.policy_version)throw std::invalid_argument("history journal tombstone differs from in-memory index");}
 if(verified.live_digest_counts_!=live_digest_counts_)throw std::invalid_argument("history journal live-payload reference counts differ from in-memory index");
 if(verified.checkpoint_pins_!=checkpoint_pins_||verified.checkpoint_pinned_digest_counts_!=checkpoint_pinned_digest_counts_)
  throw std::invalid_argument("history journal checkpoint retention pins differ from in-memory index");
}
void HistoryIndex::verify_journal_file(const std::filesystem::path& path){
 if(path.empty()||!std::filesystem::is_regular_file(path))throw std::invalid_argument("history index journal file is unavailable");
 HistoryIndex verified(path);verified.verify_journal();
}
void HistoryIndex::add(const HistoricalReference& r){
 r.validate();auto it=records_.find(r.record_id);if(it!=records_.end()){if(it->second.canonical_json()!=r.canonical_json())throw std::invalid_argument("historical record ID reused with different immutable content");return;}append_journal_event(1,&r,{},{},{},0);index_ordered_reference(stream_order_,r);records_.emplace(r.record_id,r);increment_live_digest(live_digest_counts_,r.digest_sha256);
}
bool HistoryIndex::record_is_checkpoint_pinned(const std::string& record_id)const{
 for(const auto& pin:checkpoint_pins_)if(std::find(pin.second.begin(),pin.second.end(),record_id)!=pin.second.end())return true;
 return false;
}
bool HistoryIndex::is_checkpoint_pinned(const std::string& checkpoint_id,const std::string& record_id)const{
 if(poisoned_)throw std::logic_error("history index is poisoned; reopen and verify its journal");
 const auto it=checkpoint_pins_.find(checkpoint_id);
 return it!=checkpoint_pins_.end()&&std::find(it->second.begin(),it->second.end(),record_id)!=it->second.end();
}
std::map<std::string,std::vector<std::string>> HistoryIndex::checkpoint_pins() const {
 if(poisoned_)throw std::logic_error("history index is poisoned; reopen and verify its journal");
 return checkpoint_pins_;
}
void HistoryIndex::pin_checkpoint(const std::string& checkpoint_id,const std::vector<std::string>& record_ids){
 if(poisoned_)throw std::logic_error("history index is poisoned; reopen and verify its journal");
 if(checkpoint_id.empty()||record_ids.empty())throw std::invalid_argument("checkpoint pin requires an ID and at least one history record");
 auto ids=record_ids;std::sort(ids.begin(),ids.end());
 if(std::adjacent_find(ids.begin(),ids.end())!=ids.end())throw std::invalid_argument("checkpoint pin contains duplicate record IDs");
 for(const auto& id:ids)if(!records_.count(id)||tombstones_.count(id))throw std::invalid_argument("checkpoint pin references an unavailable history record");
 auto existing=checkpoint_pins_.find(checkpoint_id);
 if(existing!=checkpoint_pins_.end()){if(existing->second==ids)return;throw std::invalid_argument("checkpoint ID is already pinned to a different history set");}
 append_journal_event(3,nullptr,checkpoint_id,{},{},0,ids);
 checkpoint_pins_.emplace(checkpoint_id,ids);
 for(const auto& id:ids)increment_live_digest(checkpoint_pinned_digest_counts_,records_.at(id).digest_sha256);
}
void HistoryIndex::release_checkpoint(const std::string& checkpoint_id,const std::string& decision_record_id,const std::string& policy,std::uint32_t version){
 if(poisoned_)throw std::logic_error("history index is poisoned; reopen and verify its journal");
 if(checkpoint_id.empty()||decision_record_id.empty()||policy.empty()||version==0)throw std::invalid_argument("checkpoint pin release requires a decision record and versioned retention policy");
 auto pin=checkpoint_pins_.find(checkpoint_id);if(pin==checkpoint_pins_.end())throw std::invalid_argument("checkpoint has no history retention pin");
 append_journal_event(4,nullptr,checkpoint_id,decision_record_id,policy,version);
 for(const auto& id:pin->second)decrement_live_digest(checkpoint_pinned_digest_counts_,records_.at(id).digest_sha256);
 checkpoint_pins_.erase(pin);
}
void HistoryIndex::tombstone(const std::string& id,const std::string& reason,const std::string& policy,std::uint32_t version){
 if(id.empty()||reason.empty()||policy.empty()||version==0||records_.find(id)==records_.end())throw std::invalid_argument("tombstone requires an existing record, reason and versioned retention policy");
 auto it=tombstones_.find(id);if(it!=tombstones_.end()){if(it->second.reason!=reason||it->second.policy_id!=policy||it->second.policy_version!=version)throw std::invalid_argument("tombstone decision is immutable");return;}
 if(record_is_checkpoint_pinned(id))throw std::invalid_argument("history record is pinned by a developmental checkpoint");
 append_journal_event(2,nullptr,id,reason,policy,version);tombstones_.emplace(id,TombstoneRecord{reason,policy,version});decrement_live_digest(live_digest_counts_,records_.at(id).digest_sha256);
}
RetrievalReceipt HistoryIndex::retrieve(const RetrievalRequest& q,HistoryOperationMetrics* metrics)const{return retrieve_impl(q,nullptr,metrics);}
RetrievalReceipt HistoryIndex::retrieve(const RetrievalRequest& q,const HistoryAccessPolicyRegistry& policies,HistoryOperationMetrics* metrics)const{return retrieve_impl(q,&policies,metrics);}
RetrievalReceipt HistoryIndex::retrieve_impl(const RetrievalRequest& q,const HistoryAccessPolicyRegistry* policies,HistoryOperationMetrics* metrics)const{
 const auto started=std::chrono::steady_clock::now();if(metrics)*metrics={};
 if(poisoned_)throw std::logic_error("history index is poisoned; reopen and verify its journal");
 q.validate();const HistoryAccessPolicy* access_policy=policies?&policies->at(q.access_policy_id,q.access_policy_version):nullptr;RetrievalReceipt receipt;
 receipt.request_id=q.request_id;receipt.stream_id=q.stream_id;receipt.current_experience_id=q.current_experience_id;receipt.current_sequence=q.current_sequence;receipt.first_sequence=q.first_sequence;receipt.last_sequence=q.last_sequence;receipt.query_identity=q.query_identity;receipt.access_policy_id=q.access_policy_id;receipt.access_policy_version=q.access_policy_version;receipt.max_candidates=q.max_candidates;receipt.max_reference_bytes=q.max_reference_bytes;receipt.max_work_units=q.max_work_units;receipt.retrieval_policy_id=q.retrieval_policy_id;receipt.retrieval_policy_version=q.retrieval_policy_version;
 std::string candidate_bytes;std::set<std::uint64_t> observed;std::set<unsigned> allowed;for(auto k:q.allowed_kinds)allowed.insert(static_cast<unsigned>(k));
 const auto stream=stream_order_.find(q.stream_id);
 if(stream!=stream_order_.end()){
  const auto& ordered=stream->second;
  const auto lower=std::lower_bound(ordered.begin(),ordered.end(),q.first_sequence,[](const auto& entry,std::uint64_t sequence){return entry.first.encounter_sequence<sequence;});
  const auto upper=std::upper_bound(lower,ordered.end(),q.last_sequence,[](std::uint64_t sequence,const auto& entry){return sequence<entry.first.encounter_sequence;});
  const auto future=std::upper_bound(ordered.begin(),ordered.end(),q.current_sequence,[](std::uint64_t sequence,const auto& entry){return sequence<entry.first.encounter_sequence;});
  receipt.future_excluded_count=static_cast<std::uint64_t>(ordered.end()-future);
  receipt.candidate_count=static_cast<std::uint64_t>(upper-lower);
  for(auto it=lower;it!=upper;++it){
   if(receipt.candidates_inspected>=q.max_candidates){receipt.uninspected_candidates=receipt.candidate_count-receipt.candidates_inspected;receipt.truncated=true;break;}
   const auto& c=records_.at(it->second);const auto descriptor_bytes=static_cast<std::uint64_t>(c.canonical_json().size());const auto cost=work_cost(descriptor_bytes);
   if(cost>q.max_work_units-receipt.work_units){receipt.uninspected_candidates=receipt.candidate_count-receipt.candidates_inspected;receipt.truncated=true;break;}
   ++receipt.candidates_inspected;add_checked(receipt.bytes_inspected,descriptor_bytes,"retrieval inspected bytes");add_checked(receipt.work_units,cost,"retrieval work units");candidate_bytes+=c.canonical_json()+"\n";observed.insert(c.encounter_sequence);
   std::string reason;
   if(tombstones_.count(c.record_id))reason="TOMBSTONED:"+tombstones_.at(c.record_id).reason+"@"+tombstones_.at(c.record_id).policy_id+":"+std::to_string(tombstones_.at(c.record_id).policy_version);
   else if(!allowed.count(static_cast<unsigned>(c.kind)))reason="DISALLOWED_REFERENCE_KIND";
   else if(policies?!access_policy->allows(c.access_policy_id,c.kind):c.access_policy_id!=q.access_policy_id)reason=policies?"ACCESS_POLICY_RESTRICTED":"ACCESS_POLICY_MISMATCH";
   else{
    const auto used=receipt.reference_bytes_returned;
    if(descriptor_bytes>q.max_reference_bytes-used){reason="REFERENCE_BYTE_BUDGET_EXHAUSTED";receipt.truncated=true;}
    else{receipt.selected.push_back(c);receipt.selection_decisions.push_back({c.record_id,"IN_WINDOW_ALLOWED_KIND_ACCESSIBLE_AND_AVAILABLE","encounter_sequence,item_sequence,record_kind,record_id"});add_checked(receipt.reference_bytes_returned,descriptor_bytes,"retrieval returned bytes");add_checked(receipt.payload_bytes_referenced,c.payload_bytes,"retrieval referenced payload bytes");}
   }
   if(!reason.empty())receipt.excluded.push_back({c.record_id,reason});
  }
 }
 receipt.candidate_manifest_complete=receipt.uninspected_candidates==0;receipt.gaps_complete=receipt.candidate_manifest_complete;
 receipt.candidate_manifest_sha256=ana::protocol::sha256_hex(candidate_bytes);
 std::uint64_t cursor=q.first_sequence;bool complete=false;
 for(auto seq:observed){if(seq>cursor)receipt.gaps.push_back({cursor,seq-1,"NO_RECORDED_ENCOUNTER"});if(seq==std::numeric_limits<std::uint64_t>::max()){complete=true;break;}cursor=seq+1;}
 if(!complete&&cursor<=q.last_sequence)receipt.gaps.push_back({cursor,q.last_sequence,"NO_RECORDED_ENCOUNTER"});
 receipt.seal();
 if(metrics){
  metrics->elapsed_nanoseconds=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-started).count());
  metrics->bytes_processed=receipt.bytes_inspected;metrics->work_units=receipt.work_units;metrics->process_peak_resident_bytes=process_peak_resident_bytes();
  std::uint64_t estimate=static_cast<std::uint64_t>(candidate_bytes.capacity());
  add_checked(estimate,static_cast<std::uint64_t>(observed.size()*sizeof(std::uint64_t)),"retrieval working-set estimate");
  add_checked(estimate,static_cast<std::uint64_t>(receipt.selected.capacity()*sizeof(HistoricalReference)),"retrieval working-set estimate");
  add_checked(estimate,static_cast<std::uint64_t>(receipt.excluded.capacity()*sizeof(ExcludedReference)),"retrieval working-set estimate");
  add_checked(estimate,static_cast<std::uint64_t>(receipt.selection_decisions.capacity()*sizeof(SelectionDecision)),"retrieval working-set estimate");
  add_checked(estimate,static_cast<std::uint64_t>(receipt.gaps.capacity()*sizeof(SequenceGap)),"retrieval working-set estimate");
  for(const auto& r:receipt.selected){add_checked(estimate,static_cast<std::uint64_t>(r.record_id.capacity()+r.stream_id.capacity()+r.experience_id.capacity()+r.cycle_id.capacity()+r.capture_point.capacity()+r.source_commit.capacity()+r.config_fingerprint.capacity()+r.digest_sha256.capacity()+r.access_policy_id.capacity()+r.retention_class.capacity()),"retrieval working-set estimate");}
  for(const auto& r:receipt.excluded)add_checked(estimate,static_cast<std::uint64_t>(r.record_id.capacity()+r.reason.capacity()),"retrieval working-set estimate");
  metrics->working_set_bytes_estimate=estimate;
 }
 return receipt;
}
ExactTailManifest HistoryIndex::make_tail_manifest(const std::string& id,const RetrievalRequest& q,const RetrievalReceipt& receipt)const{
 q.validate();receipt.verify();if(id.empty()||receipt.truncated||!receipt.candidate_manifest_complete||!receipt.gaps_complete||receipt.request_id!=q.request_id||receipt.stream_id!=q.stream_id||receipt.current_experience_id!=q.current_experience_id||receipt.current_sequence!=q.current_sequence||receipt.first_sequence!=q.first_sequence||receipt.last_sequence!=q.last_sequence||receipt.query_identity!=q.query_identity||receipt.access_policy_id!=q.access_policy_id||receipt.access_policy_version!=q.access_policy_version||receipt.max_candidates!=q.max_candidates||receipt.max_reference_bytes!=q.max_reference_bytes||receipt.max_work_units!=q.max_work_units||receipt.retrieval_policy_id!=q.retrieval_policy_id||receipt.retrieval_policy_version!=q.retrieval_policy_version)throw std::invalid_argument("tail manifest source receipt/request mismatch");
 for(const auto& member:receipt.selected){auto it=records_.find(member.record_id);if(it==records_.end()||it->second.canonical_json()!=member.canonical_json()||tombstones_.count(member.record_id))throw std::invalid_argument("tail manifest contains unknown, changed or tombstoned member");}
 ExactTailManifest m;m.tail_id=id;m.stream_id=q.stream_id;m.first_sequence=q.first_sequence;m.last_sequence=q.last_sequence;m.members=receipt.selected;m.gaps=receipt.gaps;
 for(const auto& excluded_ref:receipt.excluded){auto t=tombstones_.find(excluded_ref.record_id);if(t!=tombstones_.end()){const auto& reference=records_.at(excluded_ref.record_id);if(reference.stream_id==q.stream_id&&reference.encounter_sequence>=q.first_sequence&&reference.encounter_sequence<=q.last_sequence)m.tombstones.push_back({reference,t->second.reason,t->second.policy_id,t->second.policy_version});}}
 std::sort(m.tombstones.begin(),m.tombstones.end(),[](const TombstoneReference&a,const TombstoneReference&b){return ref_less(a.reference,b.reference);});
 m.source_receipt_digest=receipt.digest_sha256;m.seal();m.verify();return m;
}

HistoryCycleCaptureHook::HistoryCycleCaptureHook(SnapshotStore& snapshots,HistoryPayloadStore& payloads,HistoryIndex& index)
 :snapshots_(snapshots),payloads_(payloads),index_(index){}
void HistoryCycleCaptureHook::before_cycle(const runtime::CycleCaptureIdentity& identity,
                                            const temporal::Snapshot& snapshot){
 identity.validate(identity.cycle_id);
 SnapshotIdentity snapshot_identity{identity.before_snapshot_id,identity.stream_id,identity.experience_id,
   identity.encounter_sequence,identity.cycle_id,CapturePoint::BeforeCycle,identity.source_commit,identity.config_fingerprint,identity.snapshot_access_policy_id};
 const auto reference=snapshots_.put(snapshot_identity,snapshot);
 index_.add(reference_for_snapshot(reference));
}
void HistoryCycleCaptureHook::after_cycle(const runtime::CycleCaptureIdentity& identity,
                                           const temporal::Snapshot& snapshot,
                                           const runtime::CycleTrace& trace){
 identity.validate(identity.cycle_id);
 if(trace.cycle_id!=identity.cycle_id)throw std::invalid_argument("captured CycleTrace identity does not match capture request");
 SnapshotIdentity snapshot_identity{identity.after_snapshot_id,identity.stream_id,identity.experience_id,
   identity.encounter_sequence,identity.cycle_id,CapturePoint::AfterCycle,identity.source_commit,identity.config_fingerprint,identity.snapshot_access_policy_id};
 const auto snapshot_reference=snapshots_.put(snapshot_identity,snapshot);
 const auto trace_reference=payloads_.put_cycle_trace(identity.trace_record_id,identity.stream_id,identity.experience_id,
   identity.encounter_sequence,identity.cycle_sequence,trace);
 index_.add(reference_for_snapshot(snapshot_reference));
 index_.add(trace_reference);
}
void HistoryCycleCaptureHook::failed_cycle(const runtime::CycleCaptureIdentity& identity,
                                            const runtime::CycleTrace& trace){
 identity.validate(identity.cycle_id);
 if(trace.cycle_id!=identity.cycle_id||trace.error.empty())throw std::invalid_argument("failed cycle capture requires matching cycle identity and a diagnostic");
 const auto trace_reference=payloads_.put(RecordKind::SoeCycleTrace,identity.failed_trace_record_id,
   identity.stream_id,identity.experience_id,identity.encounter_sequence,identity.cycle_sequence,
   identity.cycle_id,"ANA_WP16_AUDIT_ONLY",serialize_cycle_trace(trace));
 index_.add(trace_reference);
}

} // namespace ana::history
