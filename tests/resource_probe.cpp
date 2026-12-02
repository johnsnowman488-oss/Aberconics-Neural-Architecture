#include "ana_temporal.hpp"
#include "ana_relational.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#if defined(__unix__) || defined(__APPLE__)
#include <sys/resource.h>
#endif
static long peak_rss_kb(){
 long rss=0;
#if defined(__unix__) || defined(__APPLE__)
 rusage usage{};if(getrusage(RUSAGE_SELF,&usage)==0)rss=usage.ru_maxrss;
#endif
 return rss;
}
int main(int argc,char**argv){
 const std::string path=argc>1?argv[1]:"ana_resources.csv";std::ofstream out(path);if(!out)return 2;
 out<<"kind,dimension,channels,steps,fact_count,wall_ms,peak_rss_kb,payload_bytes,query_results\n";
 for(std::size_t d:{1u,4u,16u})for(std::size_t c:{1u,2u,4u}){
  ana::Config cfg{d,c,0.001,0.2,ana::Mode::InputDriven};ana::Kernel k;
  for(std::size_t i=0;i<c;++i){k.gamma.push_back(0.5+0.5*i);k.weights.push_back(0.1);}
  ana::State s;s.u.assign(d,0.0);s.chi.assign(d*c,0.0);
  ana::temporal::SoeTemporalAdapter memory(cfg,k,s);std::vector<double> input(d,0.01);
  const auto start=std::chrono::steady_clock::now();const std::size_t steps=20000;
  for(std::size_t i=0;i<steps;++i)memory.advance(input);
  const auto stop=std::chrono::steady_clock::now();
  const auto&state=memory.state();const std::size_t bytes=(state.u.size()+state.chi.size())*sizeof(double)+sizeof(state.time);
  out<<"soe,"<<d<<','<<c<<','<<steps<<",0,"<<std::chrono::duration<double,std::milli>(stop-start).count()<<','<<peak_rss_kb()<<','<<bytes<<",0\n";
 }
 for(std::size_t count:{10u,100u,1000u}){
  ana::relational::Store store;const auto start=std::chrono::steady_clock::now();
  for(std::size_t i=0;i<count;++i){const auto id=std::to_string(i);store.insert({"r"+id,"entity-"+id,"relates","target-"+id,"evidence-"+id,static_cast<double>(i),static_cast<double>(i),std::nullopt,std::nullopt});}
  ana::relational::RetrievalQuery q;q.predicate="relates";const auto results=store.Retrieve(q);const auto stop=std::chrono::steady_clock::now();
  std::size_t payload=count*sizeof(ana::relational::RelationFact);const auto snapshot=store.snapshot();
  for(const auto&fact:snapshot.facts)payload+=fact.id.size()+fact.subject.size()+fact.predicate.size()+fact.object.size()+fact.source_evidence_id.size();
  out<<"relational,0,0,0,"<<count<<','<<std::chrono::duration<double,std::milli>(stop-start).count()<<','<<peak_rss_kb()<<','<<payload<<','<<results.size()<<"\n";
 }
 std::cout<<"Resource report: "<<path<<'\n';return 0;
}
