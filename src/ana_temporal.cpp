#include "ana_temporal.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
namespace ana::temporal {
namespace {
bool same_config(const ana::Config&a,const ana::Config&b){return a.dimension==b.dimension&&a.channels==b.channels&&a.dt==b.dt&&a.leak==b.leak&&a.mode==b.mode;}
bool same_kernel(const ana::Kernel&a,const ana::Kernel&b){return a.gamma==b.gamma&&a.weights==b.weights;}
}
SoeTemporalAdapter::SoeTemporalAdapter(ana::Config c,ana::Kernel k,ana::State s,double limit):config_(std::move(c)),kernel_(std::move(k)),state_(std::move(s)),max_step_rate_product_(limit){ana::validate(config_,kernel_,state_);validate_operating_point();}
void SoeTemporalAdapter::validate_operating_point() const{
 if(!std::isfinite(max_step_rate_product_)||max_step_rate_product_<=0.0)throw std::invalid_argument("max_step_rate_product must be finite and positive");
 const double fastest=*std::max_element(kernel_.gamma.begin(),kernel_.gamma.end());
 if(config_.dt*fastest>max_step_rate_product_)throw std::invalid_argument("SOE timestep guardrail dt*gamma_max exceeded");
}
void SoeTemporalAdapter::advance(const std::vector<double>& forcing){validate_operating_point();ana::State next=ana::step(config_,kernel_,state_,forcing);state_=std::move(next);}
void SoeTemporalAdapter::restore(const Snapshot&s){if(!same_config(config_,s.config)||!same_kernel(kernel_,s.kernel))throw std::invalid_argument("snapshot configuration/kernel identity mismatch");ana::validate(s.config,s.kernel,s.state);state_=s.state;}
double SoeTemporalAdapter::reference_horizon() const noexcept{return 5.0/(*std::min_element(kernel_.gamma.begin(),kernel_.gamma.end()));}
} // namespace ana::temporal
