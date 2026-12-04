#include "ana_history.hpp"
#include "ana_memory.hpp"
#include "ana_protocol.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <functional>
#include <iterator>
#include <thread>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <vector>
#if defined(__unix__) || defined(__APPLE__)
#include <fcntl.h>
#include <unistd.h>
#elif defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

namespace ana::history {
namespace {
constexpr char Magic[]="ANASNP01";
constexpr std::uint32_t Schema=1;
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
 void magic(){need(sizeof(Magic)-1);if(b.compare(p,sizeof(Magic)-1,Magic,sizeof(Magic)-1)!=0)throw std::invalid_argument("invalid SOE snapshot magic");p+=sizeof(Magic)-1;}
 void finish(){if(p!=b.size())throw std::invalid_argument("trailing SOE snapshot bytes");}
private:void need(std::size_t n){if(n>b.size()-p)throw std::invalid_argument("truncated SOE snapshot payload");}const std::string&b;std::size_t p=0;
};
void put_vector(std::string& b,const std::vector<double>& v){put_u64(b,static_cast<std::uint64_t>(v.size()));for(double x:v)put_double(b,x);}
std::vector<double> get_vector(Reader& r,std::uint64_t max){auto n=r.u64();if(n>max||n>static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))throw std::invalid_argument("snapshot vector exceeds bounds");std::vector<double> v;v.reserve(static_cast<std::size_t>(n));for(std::uint64_t i=0;i<n;++i)v.push_back(r.dbl());return v;}
std::string encode(const SnapshotIdentity& id,const temporal::Snapshot& s){
 ana::validate(s.config,s.kernel,s.state);
 if(s.config.mode!=ana::Mode::InputDriven&&s.config.mode!=ana::Mode::NegativeFeedback)throw std::invalid_argument("unknown SOE mode");
 std::string b(Magic,sizeof(Magic)-1);put_u32(b,Schema);
 put_string(b,id.snapshot_id);put_string(b,id.stream_id);put_string(b,id.experience_id);put_u64(b,id.encounter_sequence);
 put_string(b,id.cycle_id);put_u8(b,static_cast<std::uint8_t>(id.capture_point));put_string(b,id.source_commit);put_string(b,id.config_fingerprint);
 put_u64(b,static_cast<std::uint64_t>(s.config.dimension));put_u64(b,static_cast<std::uint64_t>(s.config.channels));
 put_double(b,s.config.dt);put_double(b,s.config.leak);put_u8(b,static_cast<std::uint8_t>(s.config.mode));
 put_vector(b,s.kernel.gamma);put_vector(b,s.kernel.weights);put_vector(b,s.state.u);put_vector(b,s.state.chi);put_double(b,s.state.time);
 return b;
}
struct Decoded { SnapshotIdentity id; temporal::Snapshot snapshot; };
Decoded decode(const std::string& b){
 Reader r(b);r.magic();if(r.u32()!=Schema)throw std::invalid_argument("unsupported SOE snapshot schema");
 Decoded d;auto& id=d.id;id.snapshot_id=r.str();id.stream_id=r.str();id.experience_id=r.str();id.encounter_sequence=r.u64();id.cycle_id=r.str();
 auto cp=r.u8();if(cp!=1&&cp!=2)throw std::invalid_argument("unknown SOE snapshot capture point");id.capture_point=static_cast<CapturePoint>(cp);
 id.source_commit=r.str();id.config_fingerprint=r.str();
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
std::string capture_point_name(CapturePoint p){switch(p){case CapturePoint::BeforeCycle:return "BEFORE_CYCLE";case CapturePoint::AfterCycle:return "AFTER_CYCLE";}throw std::invalid_argument("unknown capture point");}
void SnapshotIdentity::validate() const{
 if(snapshot_id.empty()||stream_id.empty()||experience_id.empty()||encounter_sequence==0||cycle_id.empty()||source_commit.empty()||config_fingerprint.empty())throw std::invalid_argument("SOE snapshot identity is incomplete");
 if(capture_point!=CapturePoint::BeforeCycle&&capture_point!=CapturePoint::AfterCycle)throw std::invalid_argument("unknown capture point");
}
void SnapshotReference::validate() const{
 if(schema_version!=Schema||reference_kind!="SOE_STATE_SNAPSHOT"||snapshot_id.empty()||stream_id.empty()||experience_id.empty()||encounter_sequence==0||cycle_id.empty()||source_commit.empty()||config_fingerprint.empty()||digest_sha256.size()!=64||payload_bytes==0)throw std::invalid_argument("SOE snapshot reference is incomplete or unsupported");
 for(unsigned char c:digest_sha256)if(!std::isdigit(c)&&!(c>='a'&&c<='f'))throw std::invalid_argument("snapshot digest must be 64 lowercase hexadecimal characters");
 if(capture_point!=CapturePoint::BeforeCycle&&capture_point!=CapturePoint::AfterCycle)throw std::invalid_argument("unknown capture point");
}
SnapshotStore::SnapshotStore(std::filesystem::path root):root_(std::move(root)){
 if(root_.empty())throw std::invalid_argument("snapshot store root is required");
 std::filesystem::create_directories(root_/"objects");std::filesystem::create_directories(root_/"ids");sync_dir(root_);sync_dir(root_/"objects");sync_dir(root_/"ids");
}
std::filesystem::path SnapshotStore::object_path(const std::string& digest)const{return root_/"objects"/(digest+".snap");}
std::filesystem::path SnapshotStore::identity_path(const std::string& stream,const std::string& id)const{return root_/"ids"/(ana::protocol::sha256_hex(stream+std::string(1,'\\0')+id)+".ref");}
SnapshotReference SnapshotStore::put(const SnapshotIdentity& id,const temporal::Snapshot& s){
 id.validate();const auto bytes=encode(id,s);const auto digest=ana::protocol::sha256_hex(bytes);const auto target=object_path(digest);
 write_immutable(target,bytes);
 const auto index_path=identity_path(id.stream_id,id.snapshot_id);
 write_immutable(index_path,digest);
 SnapshotReference ref;ref.snapshot_id=id.snapshot_id;ref.stream_id=id.stream_id;ref.experience_id=id.experience_id;ref.encounter_sequence=id.encounter_sequence;ref.cycle_id=id.cycle_id;ref.capture_point=id.capture_point;ref.source_commit=id.source_commit;ref.config_fingerprint=id.config_fingerprint;ref.digest_sha256=digest;ref.payload_bytes=static_cast<std::uint64_t>(bytes.size());ref.validate();return ref;
}
temporal::Snapshot SnapshotStore::read(const SnapshotReference& ref)const{
 ref.validate();const auto indexed_digest=read_bytes(identity_path(ref.stream_id,ref.snapshot_id));if(indexed_digest!=ref.digest_sha256)throw std::invalid_argument("SOE snapshot identity index mismatch");const auto bytes=read_bytes(object_path(ref.digest_sha256));if(static_cast<std::uint64_t>(bytes.size())!=ref.payload_bytes||ana::protocol::sha256_hex(bytes)!=ref.digest_sha256)throw std::invalid_argument("SOE snapshot content digest/size mismatch");
 const auto d=decode(bytes);const auto& i=d.id;
 if(i.snapshot_id!=ref.snapshot_id||i.stream_id!=ref.stream_id||i.experience_id!=ref.experience_id||i.encounter_sequence!=ref.encounter_sequence||i.cycle_id!=ref.cycle_id||i.capture_point!=ref.capture_point||i.source_commit!=ref.source_commit||i.config_fingerprint!=ref.config_fingerprint)throw std::invalid_argument("SOE snapshot reference identity mismatch");
 return d.snapshot;
}
void SnapshotStore::verify(const SnapshotReference& ref)const{(void)read(ref);}
std::uint64_t SnapshotStore::stored_payload_bytes()const{
 std::uint64_t total=0;const auto dir=root_/"objects";if(!std::filesystem::exists(dir))return 0;
 for(const auto& e:std::filesystem::directory_iterator(dir))if(e.is_regular_file()&&e.path().extension()==".snap"){const auto n=e.file_size();if(n>std::numeric_limits<std::uint64_t>::max()-total)throw std::overflow_error("snapshot storage byte counter overflow");total+=n;}return total;
}
} // namespace ana::history
