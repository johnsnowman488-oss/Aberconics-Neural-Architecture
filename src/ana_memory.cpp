#include "ana_memory.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
namespace ana {
namespace {
bool finite(const std::vector<double>& v){return std::all_of(v.begin(),v.end(),[](double x){return std::isfinite(x);});}
}
void validate(const Config& c,const Kernel& k,const State& s){
 if(!c.dimension||!c.channels||c.channels>std::numeric_limits<std::size_t>::max()/c.dimension)throw std::invalid_argument("invalid dimensions");
 if(!std::isfinite(c.dt)||c.dt<=0||!std::isfinite(c.leak)||c.leak<=0)throw std::invalid_argument("dt and leak must be finite and positive");
 if(k.gamma.size()!=c.channels||k.weights.size()!=c.channels||s.u.size()!=c.dimension||s.chi.size()!=c.channels*c.dimension)throw std::invalid_argument("shape mismatch");
 if(!std::isfinite(s.time)||!finite(k.gamma)||!finite(k.weights)||!finite(s.u)||!finite(s.chi))throw std::invalid_argument("non-finite parameter or state");
 for(double g:k.gamma)if(g<=0)throw std::invalid_argument("decay rates must be positive");
 for(double w:k.weights)if(w<0)throw std::invalid_argument("kernel weights must be non-negative");
}
State step(const Config& c,const Kernel& k,const State& s,const std::vector<double>& x){
 validate(c,k,s);if(x.size()!=c.dimension||!finite(x))throw std::invalid_argument("forcing shape/value invalid");
 State n;n.u.resize(c.dimension);n.chi.resize(c.channels*c.dimension);n.time=s.time+c.dt;
 const bool input=c.mode==Mode::InputDriven;const auto& source=input?x:s.u;
 for(std::size_t ch=0;ch<c.channels;++ch)for(std::size_t d=0;d<c.dimension;++d){auto i=ch*c.dimension+d;n.chi[i]=s.chi[i]+c.dt*(-k.gamma[ch]*s.chi[i]+source[d]);}
 const double sign=input?1.0:-1.0;
 for(std::size_t d=0;d<c.dimension;++d){double fb=0;for(std::size_t ch=0;ch<c.channels;++ch)fb+=k.weights[ch]*n.chi[ch*c.dimension+d];n.u[d]=s.u[d]+c.dt*(-c.leak*s.u[d]+x[d]+sign*fb);}
 if(!std::isfinite(n.time)||!finite(n.u)||!finite(n.chi))throw std::runtime_error("non-finite update");
 return n;
}
double kernel_value(const Kernel& k,double t){
 if(!std::isfinite(t)||t<0||k.gamma.size()!=k.weights.size())throw std::invalid_argument("invalid kernel query");
 double v=0;for(std::size_t i=0;i<k.gamma.size();++i){if(!std::isfinite(k.gamma[i])||k.gamma[i]<=0||!std::isfinite(k.weights[i])||k.weights[i]<0)throw std::invalid_argument("invalid kernel parameters");v+=k.weights[i]*std::exp(-k.gamma[i]*t);}return v;
}
double negative_feedback_rho(double h,double l,double g,double w){
 if(!std::isfinite(h)||!std::isfinite(l)||!std::isfinite(g)||!std::isfinite(w)||h<=0||l<=0||g<=0||w<0)throw std::invalid_argument("invalid map parameters");
 const double a=1-h*g,m00=1-h*l-h*h*w,m01=-h*w*a,m10=h,m11=a;
 const double tr=m00+m11,det=m00*m11-m01*m10,disc=tr*tr-4*det;
 if(disc>=0){double q=std::sqrt(disc);return std::max(std::fabs((tr+q)/2),std::fabs((tr-q)/2));}
 return std::sqrt(std::fabs(det));
}
}
