#pragma once
#include "ana_memory.hpp"
namespace ana::temporal {
struct Snapshot { ana::Config config; ana::Kernel kernel; ana::State state; };
class TemporalProcessor {
public: virtual ~TemporalProcessor()=default;
 virtual const std::vector<double>& readout() const noexcept=0;
 virtual const ana::State& state() const noexcept=0;
 virtual void advance(const std::vector<double>& forcing)=0;
 virtual Snapshot snapshot() const=0;
 virtual void restore(const Snapshot& snapshot)=0;
};
class SoeTemporalAdapter final:public TemporalProcessor {
public:
 SoeTemporalAdapter(ana::Config config,ana::Kernel kernel,ana::State initial,double max_step_rate_product=0.1);
 const std::vector<double>& readout() const noexcept override{return state_.u;}
 const ana::State& state() const noexcept override{return state_;}
 void advance(const std::vector<double>& forcing) override;
 Snapshot snapshot() const override{return Snapshot{config_,kernel_,state_};}
 void restore(const Snapshot& snapshot) override;
 double reference_horizon() const noexcept;
private:
 void validate_operating_point() const;
 ana::Config config_; ana::Kernel kernel_; ana::State state_; double max_step_rate_product_;
};
} // namespace ana::temporal
