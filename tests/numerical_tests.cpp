#include "ana_memory.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
namespace {
bool eq(double a,double b,double tol=1e-10){return std::fabs(a-b)<=tol*(1+std::max(std::fabs(a),std::fabs(b)));}
void req(bool b,const char*m){if(!b)throw std::runtime_error(m);}
void emit(std::ofstream&o,const char*id,const char*m,double v,const char*n){o<<id<<','<<m<<','<<v<<",\""<<n<<"\"\n";}
void stage_a(std::ofstream&o){
 // N-01: hand-calculated one-step checks for both modes.
 ana::Config c{1,2,.1,.2,ana::Mode::InputDriven};ana::Kernel k{{1,2},{.3,.2}};ana::State s{{.4},{.1,.2},0};
 auto a=ana::step(c,k,s,{.5});req(eq(a.chi[0],.14)&&eq(a.chi[1],.21)&&eq(a.u[0],.4504),"N-01 input-driven hand result");emit(o,"N-01","input_u",a.u[0],"hand-calculated input-driven update");
 c.mode=ana::Mode::NegativeFeedback;auto b=ana::step(c,k,s,{.5});req(eq(b.chi[0],.13)&&eq(b.chi[1],.2)&&eq(b.u[0],.4341),"N-01 negative-feedback hand result");emit(o,"N-01","negative_u",b.u[0],"hand-calculated negative-feedback update");
 // N-02: isolated trace Euler regimes.
 for(double q:{.5,1.5,2.1}){double z=1;for(int i=0;i<9;++i)z*=1-q;if(q==.5)req(z>0&&std::fabs(z)<1,"N-02 monotone stable");if(q==1.5)req(z<0&&std::fabs(z)<1,"N-02 alternating stable");if(q==2.1)req(std::fabs(z)>1,"N-02 unstable");emit(o,"N-02","h_gamma",q,"Euler trace regime parameter");emit(o,"N-02","trace_after_9",z,"homogeneous isolated trace after nine steps");}
 // N-03: isolated state-leak Euler regimes.
 for(double q:{.25,1.25,2.05}){double z=1;for(int i=0;i<9;++i)z*=1-q;if(q==.25)req(z>0&&std::fabs(z)<1,"N-03 monotone stable");if(q==1.25)req(z<0&&std::fabs(z)<1,"N-03 alternating stable");if(q==2.05)req(std::fabs(z)>1,"N-03 unstable");emit(o,"N-03","h_lambda",q,"Euler state-leak regime parameter");emit(o,"N-03","state_after_9",z,"homogeneous isolated state after nine steps");}
 // N-04: equal-duration h,h/2,h/4 refinement.
 const double g=1.3,T=1,exact=std::exp(-g*T);double err[3];int j=0;
 for(double h:{.1,.05,.025}){double z=1;int n=int(std::llround(T/h));for(int i=0;i<n;++i)z*=1-h*g;err[j++]=std::fabs(z-exact);emit(o,"N-04","dt",h,"equal simulated duration");emit(o,"N-04","absolute_error",std::fabs(z-exact),"against analytic exponential");}
 req(err[1]<err[0]&&err[2]<err[1]&&err[0]/err[1]>1.7&&err[1]/err[2]>1.7,"N-04 first-order refinement");
 // N-05: positivity and K(0)=W.
 ana::Kernel pk{{.1,.7,2},{.2,.3,.5}};for(double t:{0.,.01,.1,1.,5.,20.}){double v=ana::kernel_value(pk,t);req(v>=0&&std::isfinite(v),"N-05 kernel positivity");emit(o,"N-05","K_t",v,"exponential-sum kernel at t>=0");}req(eq(ana::kernel_value(pk,0),1),"N-05 K(0)=sum weights");
 // N-06: parameter boundary rejection.
 ana::Config vc{1,1,.01,.2,ana::Mode::InputDriven};ana::Kernel vk{{1},{.5}};ana::State vs{{0},{0},0};
 auto rejects=[](const ana::Config&cc,const ana::Kernel&kk,const ana::State&ss){try{ana::validate(cc,kk,ss);return false;}catch(const std::invalid_argument&){return true;}};
 req(rejects({1,1,0,.2,vc.mode},vk,vs),"N-06 zero dt");req(rejects(vc,{{0},{.5}},vs),"N-06 zero gamma");req(rejects(vc,{{1},{-.1}},vs),"N-06 negative weight");req(rejects(vc,vk,{{NAN},{0},0}),"N-06 non-finite state");req(rejects(vc,{{1,2},{.5}},vs),"N-06 malformed kernel");
 emit(o,"N-06","rejected_invalid_cases",5,"zero dt/gamma, negative weight, NaN state, malformed shape");
}
void stage_b(std::ofstream&o){
 // N-07: direct negative-feedback step versus the audited augmented matrix.
 const double h=.05,l=.7,g=1.4,w=.35,A=1-h*g;
 const double m00=1-h*l-h*h*w,m01=-h*w*A,m10=h,m11=A,u=.6,ch=-.2;
 const double mu=m00*u+m01*ch,mc=m10*u+m11*ch;
 ana::Config c{1,1,h,l,ana::Mode::NegativeFeedback};ana::Kernel k{{g},{w}};ana::State s{{u},{ch},0};auto n=ana::step(c,k,s,{0});
 req(eq(n.u[0],mu)&&eq(n.chi[0],mc),"N-07 augmented matrix and direct step mismatch");
 emit(o,"N-07","M00",m00,"augmented discrete map");emit(o,"N-07","M01",m01,"augmented discrete map");emit(o,"N-07","M10",m10,"augmented discrete map");emit(o,"N-07","M11",m11,"augmented discrete map");emit(o,"N-07","step_u",n.u[0],"direct step matches M*[u,chi]");emit(o,"N-07","step_chi",n.chi[0],"direct step matches M*[u,chi]");
 // N-08: exploratory total-gain sweep; no universal threshold is asserted.
 bool stable_seen=false,unstable_seen=false;
 for(double gain:{0.,.05,.2,.5,1.,2.,4.,8.,16.,32.,64.,128.,512.,1024.,2048.,4096.}){double rho=ana::negative_feedback_rho(h,l,g,gain);req(std::isfinite(rho),"N-08 finite spectral radius");bool stable=rho<1;stable_seen|=stable;unstable_seen|=!stable;emit(o,"N-08","total_gain",gain,"exploratory one-channel gain sweep");emit(o,"N-08","spectral_radius",rho,"rho(M) for one-feature linear negative-feedback map");emit(o,"N-08","rho_less_than_one",stable?1:0,"stability only for this exact tested map");}
 req(stable_seen,"N-08 includes stable gain");emit(o,"N-08","unstable_case_observed",unstable_seen?1:0,"whether selected sweep crossed rho=1");
}
}
int main(int argc,char**argv){try{if(argc<2)throw std::runtime_error("stage A or B required");std::string stage=argv[1],path=argc>2?argv[2]:(stage=="A"?"stage_a.csv":"stage_b.csv");std::ofstream o(path);if(!o)throw std::runtime_error("cannot create output CSV");o<<"test_id,metric,value,note\n";if(stage=="A"){stage_a(o);std::cout<<"Stage A N-01..N-06 passed: "<<path<<"\n";}else if(stage=="B"){stage_b(o);std::cout<<"Stage B N-07..N-08 passed: "<<path<<"\n";}else throw std::runtime_error("unknown stage");return 0;}catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
