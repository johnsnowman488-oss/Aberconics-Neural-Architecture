#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
namespace ana::runtime {
using Id = std::string;
enum class ErrorCode { InvalidIdentity, InvalidClock, InvalidDimension, InvalidValue, ComponentFailure, TransactionFailure };
class Error : public std::runtime_error {
public: Error(ErrorCode code,const std::string& message):std::runtime_error(message),code_(code){}
 ErrorCode code() const noexcept{return code_;}
private: ErrorCode code_;
};
struct Clocks { std::optional<double> event_time; double observed_time=0.0; double processing_time=0.0; };
struct ExecutionContext { Id cycle_id; Clocks clocks; std::string config_hash; std::uint64_t seed=0; };
struct Observation { Id observation_id; Id source_id; Clocks clocks; std::vector<double> features; };
inline void validate(const ExecutionContext& c) {
 if(c.cycle_id.empty()||c.config_hash.empty()) throw Error(ErrorCode::InvalidIdentity,"cycle_id and config_hash are required");
 if((c.clocks.event_time&&(!std::isfinite(*c.clocks.event_time)||*c.clocks.event_time<0.0))||!std::isfinite(c.clocks.observed_time)||c.clocks.observed_time<0.0||!std::isfinite(c.clocks.processing_time)||c.clocks.processing_time<0.0) throw Error(ErrorCode::InvalidClock,"event, observation and processing clocks must be finite and non-negative");
}
inline void validate(const Observation& o) {
 if(o.observation_id.empty()||o.source_id.empty()) throw Error(ErrorCode::InvalidIdentity,"observation_id and source_id are required");
 if((o.clocks.event_time&&(!std::isfinite(*o.clocks.event_time)||*o.clocks.event_time<0.0))||!std::isfinite(o.clocks.observed_time)||o.clocks.observed_time<0.0||!std::isfinite(o.clocks.processing_time)||o.clocks.processing_time<0.0) throw Error(ErrorCode::InvalidClock,"observation clocks must be finite and non-negative");
 if(o.features.empty()) throw Error(ErrorCode::InvalidDimension,"observation features must not be empty");
 for(double x:o.features) if(!std::isfinite(x)) throw Error(ErrorCode::InvalidValue,"observation contains a non-finite feature");
}
} // namespace ana::runtime
