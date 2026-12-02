#include "ana_orchestrator.hpp"
#include <cmath>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <vector>
namespace {void req(bool x,const char*m){if(!x)throw std::runtime_error(m);}
ana::neural::ResidualMlp processor(){
 ana::neural::ResidualMlpParameters p;p.input_dim=4;p.hidden_dim=2;p.output_dim=1;p.version="ana-ablation-probe-v1";
 p.w1={0,1,0,0, 0,0,1,0};p.b1={0,0};p.w2={1,1};p.b2={0};p.residual_projection={0,0,0,0};return ana::neural::ResidualMlp(p);
}
struct Outcome{ana::runtime::CycleResult result;ana::temporal::Snapshot temporal;std::size_t facts;};
Outcome run(ana::runtime::CycleOptions options){
 ana::Config c{1,1,0.01,0.2,ana::Mode::InputDriven};ana::Kernel k{{2.0},{0.5}};ana::State s{{0.0},{0.0},0};
 ana::temporal::SoeTemporalAdapter memory(c,k,s);ana::relational::Store store;
 store.insert({"f1","a","knows","b","ev-1",0,0,std::nullopt,std::nullopt});
 auto net=processor();ana::runtime::LearningDisabledOrchestrator runtime(memory,store,net,1);
 ana::runtime::ExecutionContext ctx{"ablation-cycle",{{0.0},1.0,1.0},"ablation-config",3};
 ana::runtime::Observation obs{"ablation-observation","source",{{0.0},1.0,1.0},{0.25}};
 ana::relational::RetrievalQuery q;q.subject="a";
 auto result=runtime.process(ctx,obs,q,options);return{result,memory.snapshot(),store.Inspect().fact_count};
}}
int main(){try{
 const std::vector<ana::runtime::CycleOptions> conditions={
 {false,false,true},{false,true,false},{true,false,false},
 {true,true,false},{true,false,true},{false,true,true},{true,true,true}};
 std::ofstream report("ana_ablation.csv");req(bool(report),"cannot open ablation report");report<<"condition,temporal,relational,neural,temporal_time,relational_facts,retrieved_facts,neural_output_0\n";
 for(const auto&c:conditions){auto x=run(c);req(x.result.temporal_executed==c.use_temporal,"temporal ablation flag");req(x.result.relational_executed==c.use_relational,"relational ablation flag");req(x.result.neural_executed==c.use_neural,"neural ablation flag");req(x.facts==1,"ablation mutated relational store");req((x.temporal.state.time>0)==c.use_temporal,"temporal state changed outside its enabled condition");req(x.result.retrieved_facts.size()==(c.use_relational?1u:0u),"relational pathway did not match condition");req(x.result.neural_output.representation.empty()!=c.use_neural,"neural output presence mismatch");report<<(c.use_temporal&&c.use_relational&&c.use_neural?"full":c.use_temporal?(c.use_relational?"temporal_relational":(c.use_neural?"temporal_neural":"temporal")):c.use_relational?(c.use_neural?"relational_neural":"relational"):(c.use_neural?"neural":"none"))<<","<<c.use_temporal<<","<<c.use_relational<<","<<c.use_neural<<","<<x.temporal.state.time<<","<<x.facts<<","<<x.result.retrieved_facts.size()<<","<<(x.result.neural_output.representation.empty()?0.0:x.result.neural_output.representation[0])<<"\n";}
 const auto full=run({true,true,true}),no_temporal=run({true,false,true}),no_relational=run({false,true,true});
 req(std::fabs(full.result.neural_output.representation[0]-no_temporal.result.neural_output.representation[0])>1e-9,"temporal context did not influence neural output");
 req(std::fabs(full.result.neural_output.representation[0]-no_relational.result.neural_output.representation[0])>1e-9,"relational summary did not influence neural output");report<<"temporal_influence,0,0,0,0,0,0,"<<full.result.neural_output.representation[0]-no_temporal.result.neural_output.representation[0]<<"\n";report<<"relational_influence,0,0,0,0,0,0,"<<full.result.neural_output.representation[0]-no_relational.result.neural_output.representation[0]<<"\n";report.flush();req(bool(report),"ablation report write failed");
 std::cout<<"Seven-condition ANA component ablation passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
