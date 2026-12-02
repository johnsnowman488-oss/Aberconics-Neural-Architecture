#include "ana_orchestrator.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
namespace {
void require(bool b,const char*m){if(!b)throw std::runtime_error(m);}
class ThrowingProcessor final:public ana::neural::NeuralProcessor{
public:ana::neural::NeuralOutput process(const ana::neural::NeuralInput&)const override{throw std::runtime_error("deliberate downstream failure");}
 std::size_t input_dimension()const noexcept override{return 4;}std::size_t output_dimension()const noexcept override{return 1;}
};
ana::neural::ResidualMlp mlp(){ana::neural::ResidualMlpParameters p;p.input_dim=4;p.hidden_dim=2;p.output_dim=2;p.version="ana-0.5-fixed-test-v1";p.w1.assign(8,0);p.b1.assign(2,0);p.w2.assign(4,0);p.b2.assign(2,0);p.residual_projection={1,0,0,0,0,1,0,0};return ana::neural::ResidualMlp(std::move(p));}
}
int main(){try{
 ana::Config c{1,1,0.01,0.2,ana::Mode::InputDriven};ana::Kernel k{{2.0},{0.5}};ana::State s{{0.0},{0.0},0.0};
 ana::temporal::SoeTemporalAdapter memory(c,k,s);const auto initial=memory.snapshot();memory.advance({1.0});require(memory.state().time>0,"adapter did not advance");memory.restore(initial);require(memory.state().time==0&&memory.state().u[0]==0,"snapshot restore mismatch");require(std::fabs(memory.reference_horizon()-2.5)<1e-12,"reference horizon mismatch");
 bool guard=false;try{ana::temporal::SoeTemporalAdapter bad({1,1,0.1,0.2,ana::Mode::InputDriven},k,s);}catch(const std::invalid_argument&){guard=true;}require(guard,"dt*gamma guardrail not enforced");
 ana::relational::Store store;store.insert({"f1","entity-a","knows","entity-b","evidence-1",0,0,std::nullopt,std::nullopt});auto processor=mlp();
 ana::runtime::LearningDisabledOrchestrator orchestrator(memory,store,processor,1);
 ana::runtime::ExecutionContext ctx{"cycle-1",{{0.0},1.0,1.0},"cfg-v1",7};ana::runtime::Observation obs{"obs-1","source-1",{{0.0},1.0,1.0},{0.25}};ana::relational::RetrievalQuery q;q.subject="entity-a";
 auto result=orchestrator.process(ctx,obs,q);require(result.cycle_id=="cycle-1"&&result.retrieved_facts.size()==1,"orchestrator result mismatch");require(result.neural_output.parameter_version=="ana-0.5-fixed-test-v1","neural version missing");
 const auto before=memory.snapshot();ThrowingProcessor throwing;ana::runtime::LearningDisabledOrchestrator failing(memory,store,throwing,1);bool failed=false;
 try{failing.process({"cycle-fail",{{0.0},2.0,2.0},"cfg-v1",7},{"obs-fail","source-1",{{0.0},2.0,2.0},{0.5}},q);}catch(const std::runtime_error&){failed=true;}
 require(failed,"expected downstream failure not raised");require(memory.state().time==before.state.time&&memory.state().u==before.state.u&&memory.state().chi==before.state.chi,"failed cycle did not roll back temporal state");
 std::cout<<"ANA runtime contracts passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
