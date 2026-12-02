#include "ana_neural.hpp"
#include <cmath>
#include <stdexcept>
#include <fstream>
using namespace ana::neural;
namespace { void require(bool condition,const char* message){if(!condition)throw std::runtime_error(message);} }
int main() {
    ResidualMlpParameters p;
    p.input_dim=2; p.hidden_dim=3; p.output_dim=2; p.version="fixed-v1";
    p.w1.assign(6,0.0); p.b1.assign(3,0.0); p.w2.assign(6,0.0); p.b2.assign(2,0.0);
    p.residual_projection={1.0,0.0,0.0,1.0};
    ResidualMlp model(p);
    NeuralInput in{{0.25,-0.5},{1,1}};
    auto a=model.process(in), b=model.process(in);
    require(a.representation==b.representation,"fixed processor is not deterministic");
    require(a.representation[0]==0.25 && a.representation[1]==-0.5,"residual identity path mismatch");
    require(a.parameter_version=="fixed-v1","parameter version missing");
    in.available={1,0};
    auto masked=model.process(in);
    require(masked.representation[0]==0.25 && masked.representation[1]==0.0,"availability mask mismatch");
    bool rejected=false;
    try { model.process(NeuralInput{{1.0},{1}}); }
    catch(const std::invalid_argument&) { rejected=true; }
    require(rejected,"invalid neural input was not rejected");
    std::ofstream report("ana_neural_report.csv");require(bool(report),"cannot open neural report");report<<"item,index,value,available\n"<<"parameter_version,0,"<<a.parameter_version<<",\n";for(std::size_t i=0;i<in.values.size();++i)report<<"input,"<<i<<","<<in.values[i]<<","<<static_cast<int>(in.available[i])<<"\n";for(std::size_t i=0;i<a.representation.size();++i)report<<"output,"<<i<<","<<a.representation[i]<<"\n";for(std::size_t i=0;i<masked.representation.size();++i)report<<"masked_output,"<<i<<","<<masked.representation[i]<<"\n";report<<"invalid_input_rejected,0,"<<(rejected?1:0)<<"\n";report.flush();require(bool(report),"neural report write failed");
    return 0;
}
