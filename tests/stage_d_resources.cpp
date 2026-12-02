#include "ana_memory.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#if defined(__unix__) || defined(__APPLE__)
#include <sys/resource.h>
#endif
double peak_rss(){
#if defined(__unix__) || defined(__APPLE__)
 struct rusage r{};if(getrusage(RUSAGE_SELF,&r)==0)return double(r.ru_maxrss);
#endif
 return -1;
}
int main(int argc,char**argv){try{std::ofstream o(argc>1?argv[1]:"stage_d_resources.csv");if(!o)throw std::runtime_error("open output failed");o<<"test_id,metric,value,note\n";const int sn=400,rn=80;for(std::size_t D:{16u,64u,256u,1024u})for(std::size_t C:{4u,8u,16u})for(std::size_t L:{1u,2u,4u}){ana::Kernel k;k.weights.assign(C,.8/double(C));k.gamma.resize(C);for(std::size_t c=0;c<C;++c)k.gamma[c]=.25+1.75*double(c)/double(C-1);std::vector<ana::State>s(L);std::vector<std::vector<double>>x(L,std::vector<double>(D,.001));for(auto&v:s){v.u.assign(D,.01);v.chi.assign(C*D,.01);}ana::Config cfg{D,C,.01,.4,ana::Mode::NegativeFeedback};auto a=std::chrono::steady_clock::now();for(int n=0;n<sn;++n)for(std::size_t l=0;l<L;++l)s[l]=ana::step(cfg,k,s[l],x[l]);auto b=std::chrono::steady_clock::now();double sec=std::chrono::duration<double>(b-a).count(),payload=8.*L*D*(C+1);auto emit=[&](const char*m,double v,const char*n){o<<"D-05,"<<m<<','<<v<<",\""<<n<<"\"\n";};emit("features",D,"feature dimension");emit("channels",C,"channels per level");emit("levels",L,"independent levels; no coupling in resource microbenchmark");emit("stream_steps",sn,"steps per level");emit("stream_seconds",sec,"wall clock includes allocations and copies");emit("level_updates_per_second",sn*L/sec,"runner-dependent throughput");emit("state_trace_payload_bytes",payload,"current state/trace numeric payload");emit("kernel_payload_bytes",16.*C,"rate and weight payload");emit("input_payload_bytes",8.*L*D,"forcing payload");std::vector<std::vector<ana::State>>history;history.reserve(rn);for(int n=0;n<rn;++n){for(std::size_t l=0;l<L;++l)s[l]=ana::step(cfg,k,s[l],x[l]);history.push_back(s);}emit("retained_steps",rn,"full state/trace snapshots");emit("trajectory_payload_bytes",payload*rn,"numeric payload estimate excludes allocator/object overhead");emit("peak_rss_kib",peak_rss(),"process cumulative peak RSS where supported");}std::cout<<"Stage D resource measurements completed\n";return 0;}catch(const std::exception&e){std::cerr<<"Stage D resources FAIL: "<<e.what()<<"\n";return 1;}}
