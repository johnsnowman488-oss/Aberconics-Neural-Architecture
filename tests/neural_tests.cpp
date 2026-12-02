#include "ana_neural.hpp"
#include <cassert>
#include <cmath>
#include <stdexcept>
using namespace ana::neural;
int main() {
    ResidualMlpParameters p;
    p.input_dim=2; p.hidden_dim=3; p.output_dim=2; p.version="fixed-v1";
    p.w1.assign(6,0.0); p.b1.assign(3,0.0); p.w2.assign(6,0.0); p.b2.assign(2,0.0);
    p.residual_projection={1.0,0.0,0.0,1.0};
    ResidualMlp model(p);
    NeuralInput in{{0.25,-0.5},{1,1}};
    auto a=model.process(in), b=model.process(in);
    assert(a.representation==b.representation);
    assert(a.representation[0]==0.25 && a.representation[1]==-0.5);
    assert(a.parameter_version=="fixed-v1");
    in.available={1,0};
    auto masked=model.process(in);
    assert(masked.representation[0]==0.25 && masked.representation[1]==0.0);
    bool rejected=false;
    try { model.process(NeuralInput{{1.0},{1}}); }
    catch(const std::invalid_argument&) { rejected=true; }
    assert(rejected);
    return 0;
}
