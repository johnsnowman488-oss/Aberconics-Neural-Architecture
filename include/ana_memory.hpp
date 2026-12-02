#pragma once
#include <cstddef>
#include <vector>
namespace ana {
enum class Mode { InputDriven, NegativeFeedback };
struct Config { std::size_t dimension, channels; double dt, leak; Mode mode; };
struct Kernel { std::vector<double> gamma, weights; };
struct State { std::vector<double> u, chi; double time=0.0; };
void validate(const Config&,const Kernel&,const State&);
State step(const Config&,const Kernel&,const State&,const std::vector<double>&);
double kernel_value(const Kernel&,double);
double negative_feedback_rho(double,double,double,double);
}
