#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void ck(bool x,const char*m){if(!x)throw std::runtime_error(m);}
constexpr int L=3,C=2,N=L*(C+1);
struct State{std::array<double,N> v{};};
const double gamma_[C]={0.5,1.5};
const double weight_[C]={0.4,0.4};
const double leak=0.4;
const double B[L][L]={{0.0,1.0,0.0},{0.5,0.0,0.5},{0.0,1.0,0.0}};
double alpha_at(int step,bool varying){
    if(!varying)return 0.8;
    // Deterministic piecewise-constant schedule; switching is deliberately
    // abrupt to expose finite-horizon amplification, not to imply a learned controller.
    return ((step/250)%2)==0 ? 0.15 : 1.10;
}
State euler_step(const State&s,double h,double alpha){
    State n;
    for(int l=0;l<L;++l){
        const int base=l*(C+1);
        const double u=s.v[base];
        for(int c=0;c<C;++c){
            const int q=base+1+c;
            n.v[q]=s.v[q]+h*(-gamma_[c]*s.v[q]+u);
        }
        double context=0.0;
        for(int j=0;j<L;++j)context+=B[l][j]*s.v[j*(C+1)];
        double feedback=0.0;
        for(int c=0;c<C;++c)feedback+=weight_[c]*n.v[base+1+c];
        n.v[base]=u+h*(-leak*u+alpha*context-feedback);
    }
    return n;
}
State derivative(const State&s,double alpha){
    State d;
    for(int l=0;l<L;++l){
        const int base=l*(C+1);
        const double u=s.v[base];
        double context=0.0,feedback=0.0;
        for(int j=0;j<L;++j)context+=B[l][j]*s.v[j*(C+1)];
        for(int c=0;c<C;++c)feedback+=weight_[c]*s.v[base+1+c];
        d.v[base]=-leak*u+alpha*context-feedback;
        for(int c=0;c<C;++c)d.v[base+1+c]=u-gamma_[c]*s.v[base+1+c];
    }
    return d;
}
State add_scaled(const State&a,const State&b,double scale){State r;for(int i=0;i<N;++i)r.v[i]=a.v[i]+scale*b.v[i];return r;}
State rk4_step(const State&s,double h,double alpha){
    auto k1=derivative(s,alpha);
    auto k2=derivative(add_scaled(s,k1,h*.5),alpha);
    auto k3=derivative(add_scaled(s,k2,h*.5),alpha);
    auto k4=derivative(add_scaled(s,k3,h),alpha);
    State r;
    for(int i=0;i<N;++i)r.v[i]=s.v[i]+h*(k1.v[i]+2*k2.v[i]+2*k3.v[i]+k4.v[i])/6.0;
    return r;
}
double norm_inf(const State&s){double a=0;for(double x:s.v)a=std::max(a,std::fabs(x));return a;}
State initial(){State s;for(int l=0;l<L;++l){s.v[l*(C+1)]=0.01*(1+l);for(int c=0;c<C;++c)s.v[l*(C+1)+1+c]=0.005*(1+l+c);}return s;}
double run_error(double h,double duration){
    State a=initial(),b=a;const int n=static_cast<int>(std::llround(duration/h));
    for(int i=0;i<n;++i){a=euler_step(a,h,0.8);b=rk4_step(b,h,0.8);}
    double e=0;for(int i=0;i<N;++i)e=std::max(e,std::fabs(a.v[i]-b.v[i]));return e;
}
void run_campaign(const std::string&path){
    std::ofstream o(path);ck(bool(o),"cannot open negative-feedback stability CSV");
    o<<std::setprecision(17);
    o<<"campaign,levels,channels,dt,alpha,steps,finite,initial_norm,peak_norm,final_norm,peak_gain,detail\n";
    for(double h:{0.02,0.01,0.005}){
        const double e=run_error(h,10.0);
        o<<"timestep_refinement,"<<L<<','<<C<<','<<h<<",0.8,"<<static_cast<int>(10.0/h)<<",1,"<<norm_inf(initial())<<','<<e<<','<<e<<','<<e<<",max_abs_error_vs_RK4\n";
    }
    for(double alpha:{0.0,0.4,0.8,1.1,1.3,1.45}){
        State s=initial();const double init=norm_inf(s);double peak=init;bool finite=true;int steps=50000;
        for(int i=0;i<steps;++i){s=euler_step(s,0.01,alpha);double q=norm_inf(s);peak=std::max(peak,q);if(!std::isfinite(q)){finite=false;steps=i+1;break;}}
        o<<"constant_coupling,"<<L<<','<<C<<",0.01,"<<alpha<<','<<steps<<','<<(finite?1:0)<<','<<init<<','<<peak<<','<<norm_inf(s)<<','<<peak/init<<",three_level_chain\n";
        ck(finite,"constant negative-feedback trajectory became non-finite");
    }
    for(double scale:{1.0,10.0,100.0}){
        State s=initial();for(auto&x:s.v)x*=scale;const double init=norm_inf(s);double peak=init;bool finite=true;int steps=50000;
        for(int i=0;i<steps;++i){s=euler_step(s,0.01,alpha_at(i,true));double q=norm_inf(s);peak=std::max(peak,q);if(!std::isfinite(q)){finite=false;steps=i+1;break;}}
        o<<"time_varying_coupling,"<<L<<','<<C<<",0.01,0.15_to_1.10,"<<steps<<','<<(finite?1:0)<<','<<init<<','<<peak<<','<<norm_inf(s)<<','<<peak/init<<",periodic_switching_250_steps\n";
        ck(finite,"time-varying negative-feedback trajectory became non-finite");
    }
    o.flush();ck(bool(o),"negative-feedback CSV write failed");
    const double e1=run_error(0.02,10.0),e2=run_error(0.01,10.0),e3=run_error(0.005,10.0);
    ck(e1>e2&&e2>e3,"Euler refinement did not reduce error");
    const double r1=e1/e2,r2=e2/e3;
    ck(r1>1.7&&r1<2.3&&r2>1.7&&r2<2.3,"Euler refinement did not show first-order convergence");
    std::cout<<"negative-feedback extended stability campaign passed; error ratios "<<r1<<", "<<r2<<"\n";
}
}
int main(int argc,char**argv){try{run_campaign(argc>1?argv[1]:"negative_feedback_extended.csv");return 0;}catch(const std::exception&e){std::cerr<<"negative-feedback campaign failed: "<<e.what()<<"\n";return 1;}}
