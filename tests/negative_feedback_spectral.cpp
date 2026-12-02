#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>
namespace {
using Z=std::complex<double>;
constexpr int L=3,C=2,N=9;
const double h=.01, leak=.4, gamma_[C]={.5,1.5}, weight_[C]={.4,.4};
const double B[L][L]={{0,1,0},{.5,0,.5},{0,1,0}};
void ck(bool q,const char*m){if(!q)throw std::runtime_error(m);}
struct State{std::array<double,N>x{};};
State step(const State&s,double alpha){
 State n;
 for(int l=0;l<L;++l){int b=l*(C+1);double u=s.x[b],ctx=0,fb=0;
  for(int j=0;j<L;++j)ctx+=B[l][j]*s.x[j*(C+1)];
  for(int c=0;c<C;++c){int q=b+1+c;n.x[q]=s.x[q]+h*(-gamma_[c]*s.x[q]+u);fb+=weight_[c]*n.x[q];}
  n.x[b]=u+h*(-leak*u+alpha*ctx-fb);
 }return n;
}
double infnorm(const State&s){double a=0;for(double x:s.x)a=std::max(a,std::fabs(x));return a;}
struct Eig{double rho;double dominant_imag;bool converged;};
Eig cubic_eigs(double p,double alpha){
 double a00=1-h*leak-h*h*(weight_[0]+weight_[1])+h*alpha*p;
 double a01=-h*weight_[0]*(1-h*gamma_[0]),a02=-h*weight_[1]*(1-h*gamma_[1]);
 double a10=h,a11=1-h*gamma_[0],a20=h,a22=1-h*gamma_[1];
 double tr=a00+a11+a22;
 double b=(a00*a11-a01*a10)+(a00*a22-a02*a20)+(a11*a22);
 double det=a00*a11*a22-a00*a02*0.0-a01*a10*a22+a01*0.0*a20+a02*a10*0.0-a02*a11*a20;
 // The trace-state block has zeros at (1,2) and (2,1).
 const double c0=-det,c1=b,c2=-tr;
 auto f=[&](Z z){return ((z+c2)*z+c1)*z+c0;};
 const double pi=std::acos(-1.0);
 Z roots[3]={Z(1.0,0.0),std::polar(1.0,2*pi/3),std::polar(1.0,4*pi/3)};
 bool done=false;
 for(int it=0;it<2000;++it){double maxd=0;Z next[3];
  for(int i=0;i<3;++i){Z den=1.;for(int j=0;j<3;++j)if(i!=j)den*=roots[i]-roots[j];if(std::abs(den)<1e-24)den+=Z(1e-12,1e-12);Z d=f(roots[i])/den;next[i]=roots[i]-d;maxd=std::max(maxd,std::abs(d));}
  for(int i=0;i<3;++i)roots[i]=next[i];
  if(maxd<1e-10){done=true;break;}
 }
 double rho=0,im=0;for(Z z:roots)if(std::abs(z)>rho){rho=std::abs(z);im=std::fabs(z.imag());}
 return {rho,im,done};
}
Eig full_rho(double alpha){
 // B has the three distinct eigenvalues +1, 0, -1. Modal blocks share the
 // same local memory dynamics; similarity preserves the union of spectra.
 Eig best{0,0,true};
 for(double p:{-1.0,0.0,1.0}){auto e=cubic_eigs(p,alpha);best.converged=best.converged&&e.converged;if(e.rho>best.rho){best.rho=e.rho;best.dominant_imag=e.dominant_imag;}}
 return best;
}
struct Peak{double gain;int basis;int step;bool finite;};
Peak basis_peak(double alpha,bool switching,int steps){
 Peak best{1.0,0,0,true};
 for(int j=0;j<N;++j){State s;s.x[j]=1.0;
  for(int k=0;k<steps;++k){double a=switching?(((k/250)%2)==0?.15:1.10):alpha;s=step(s,a);double g=infnorm(s);
   if(g>best.gain)best={g,j,k+1,std::isfinite(g)};
   if(!std::isfinite(g)||g>1e100)break;
  }
 }return best;
}
}
int main(int argc,char**argv){try{
 std::string path=argc>1?argv[1]:"negative_feedback_spectral.csv";std::ofstream o(path);ck(bool(o),"cannot open spectral output");o<<std::setprecision(17);
 o<<"record,alpha,spectral_radius,dominant_imag,converged,peak_basis_gain,basis_index,peak_step,detail\n";
 for(double a:{.8,1.0,1.05,1.1,1.3,1.45}){auto e=full_rho(a);auto p=basis_peak(a,false,50000);ck(e.converged,"modal cubic eigensolver failed");o<<"constant,"<<a<<','<<e.rho<<','<<e.dominant_imag<<",1,"<<p.gain<<','<<p.basis<<','<<p.step<<",three-level directed coupling\n";}
 double lo=1.0,hi=1.2;for(int i=0;i<48;++i){double mid=(lo+hi)/2;if(full_rho(mid).rho<1.0)lo=mid;else hi=mid;}
 const double crit=(lo+hi)/2;auto eb=full_rho(crit);ck(std::fabs(eb.rho-1.0)<1e-10,"spectral boundary bisection did not converge");
 ck(eb.dominant_imag>1e-5,"first instability was not a complex-pair crossing as expected");
 ck(full_rho(1.0).rho<1.0&&full_rho(1.1).rho>1.0,"spectral classification did not bracket instability");
 o<<"critical_complex_pair,"<<crit<<','<<eb.rho<<','<<eb.dominant_imag<<",1,0,-1,0,bisection over modal spectra; complex pair crosses unit circle before +1 crossing\n";
 for(bool sw:{false,true}){auto p=basis_peak(.8,sw,50000);o<<(sw?"time_varying_basis":"stable_constant_basis")<<','<<(sw?0.0:.8)<<",0,0,1,"<<p.gain<<','<<p.basis<<','<<p.step<<','<<(sw?"alpha alternates 0.15 and 1.10 every 250 steps":"alpha=0.8")<<"\n";}
 o.flush();ck(bool(o),"spectral output write failed");
 std::cout<<"negative-feedback modal stability passed; first complex-pair boundary alpha="<<crit<<"\n";
 return 0;
 }catch(const std::exception&e){std::cerr<<"negative-feedback modal stability failed: "<<e.what()<<"\n";return 1;}}
