#include "ana_temporal.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
namespace { void req(bool b,const char*m){if(!b)throw std::runtime_error(m);} bool eq(double a,double b){return std::fabs(a-b)<1e-12*(1+std::fabs(a)+std::fabs(b));}}
int main(){try{
 for(auto mode:{ana::Mode::InputDriven,ana::Mode::NegativeFeedback}){
  ana::Config c{2,2,0.01,0.2,mode};ana::Kernel k{{0.5,2.0},{0.3,0.2}};
  ana::State s{{0.2,-0.1},{0.01,0.02,-0.03,0.04},0.0};
  ana::temporal::SoeTemporalAdapter adapter(c,k,s);auto expected=ana::step(c,k,s,{0.4,-0.2});
  adapter.advance({0.4,-0.2});
  for(std::size_t i=0;i<2;++i)req(eq(adapter.state().u[i],expected.u[i]),"adapter u parity");
  for(std::size_t i=0;i<4;++i)req(eq(adapter.state().chi[i],expected.chi[i]),"adapter chi parity");
  auto snap=adapter.snapshot();adapter.advance({-0.1,0.3});auto continuation=adapter.state();
  adapter.restore(snap);adapter.advance({-0.1,0.3});
  for(std::size_t i=0;i<2;++i)req(eq(adapter.state().u[i],continuation.u[i]),"restore continuation u");
  for(std::size_t i=0;i<4;++i)req(eq(adapter.state().chi[i],continuation.chi[i]),"restore continuation chi");
 }
 std::cout<<"SOE adapter parity and restore passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
