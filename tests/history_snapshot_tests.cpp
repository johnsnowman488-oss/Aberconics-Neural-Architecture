#include "ana_history.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
namespace {void req(bool b,const char*m){if(!b)throw std::runtime_error(m);}bool eq(double a,double b){return std::fabs(a-b)<1e-14*(1+std::fabs(a)+std::fabs(b));}}
int main(){try{
 const auto root=std::filesystem::temp_directory_path()/"ana-wp16-snapshot-test";std::filesystem::remove_all(root);
 ana::Config c{2,2,0.01,0.2,ana::Mode::NegativeFeedback};ana::Kernel k{{0.5,2.0},{0.3,0.2}};ana::State s{{0.2,-0.1},{0.01,0.02,-0.03,0.04},12.5};
 ana::temporal::Snapshot snap{c,k,s};ana::history::SnapshotIdentity id{"snap-1","stream-1","experience-1",7,"cycle-7",ana::history::CapturePoint::AfterCycle,"commit-abc","config-fp"};
 ana::history::SnapshotStore store(root);auto ref=store.put(id,snap);store.verify(ref);auto got=store.read(ref);
 req(got.config.dimension==2&&got.config.channels==2&&got.config.mode==ana::Mode::NegativeFeedback,"config round trip");
 req(eq(got.config.dt,c.dt)&&eq(got.config.leak,c.leak)&&eq(got.kernel.gamma[1],k.gamma[1])&&eq(got.kernel.weights[0],k.weights[0]),"kernel/config values");
 req(eq(got.state.time,s.time)&&got.state.u==s.u&&got.state.chi==s.chi,"state round trip");
 auto same=store.put(id,snap);req(same.digest_sha256==ref.digest_sha256,"idempotent content-addressed put");
 auto bad=ref;bad.encounter_sequence++;bool rejected=false;try{(void)store.read(bad);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"reference identity mismatch rejected");
 auto changed=snap;changed.state.time+=1.0;rejected=false;try{(void)store.put(id,changed);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"snapshot ID cannot be rebound to different content");
 auto unsafe=ref;unsafe.digest_sha256="../../etc/passwd";rejected=false;try{(void)store.read(unsafe);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"unsafe digest path rejected");
 auto invalid_mode=snap;invalid_mode.config.mode=static_cast<ana::Mode>(99);rejected=false;try{(void)store.put({"snap-invalid","stream-1","experience-1",8,"cycle-8",ana::history::CapturePoint::AfterCycle,"commit-abc","config-fp"},invalid_mode);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"unknown SOE mode rejected");
 auto path=root/"objects"/(ref.digest_sha256+".snap");{std::ofstream out(path,std::ios::binary|std::ios::app);out.put('x');}
 rejected=false;try{store.verify(ref);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"corruption rejected");
 req(store.stored_payload_bytes()>0,"storage accounting");
 std::filesystem::remove_all(root);std::cout<<"WP-16 exact snapshot store tests passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
