#include "ana_soe_fit.hpp"
#include <cmath>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <stdexcept>
#include <vector>

static void require(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main(int argc,char**argv){
    try {
        std::vector<double> train_t,train_y,valid_t,valid_y;
        const double true_g[]={0.35,1.4,3.2}, true_w[]={0.7,0.25,0.05};
        for(int i=0;i<=160;++i){double t=0.05*i;long double y=0;for(int c=0;c<3;++c)y+=true_w[c]*std::exp(-true_g[c]*t);train_t.push_back(t);train_y.push_back(static_cast<double>(y));}
        for(int i=0;i<=80;++i){double t=0.0375+0.1*i;long double y=0;for(int c=0;c<3;++c)y+=true_w[c]*std::exp(-true_g[c]*t);valid_t.push_back(t);valid_y.push_back(static_cast<double>(y));}
        auto fit=ana::soe::fit_positive_soe(train_t,train_y,valid_t,valid_y,0.2,4.0,24,1e-5,50000,1e-12);
        require(!fit.gamma.empty()&&fit.gamma.size()==fit.weights.size(),"fit returned inconsistent parameter shapes");
        for(double g:fit.gamma)require(std::isfinite(g)&&g>0.0,"non-positive or non-finite fitted rate");
        for(double w:fit.weights)require(std::isfinite(w)&&w>=0.0,"negative or non-finite fitted weight");
        require(fit.train_rmse<0.025,"training reconstruction error unexpectedly large");
        require(std::isfinite(fit.validation_rmse)&&fit.validation_rmse<0.03,"validation reconstruction error unexpectedly large");
        require(std::isfinite(fit.train_max_abs)&&std::isfinite(fit.validation_max_abs),"post-pruning errors were not reported");
        // Verify reported error exactly matches the returned (pruned) parameters.
        const double recomputed=ana::soe::rmse(train_t,train_y,fit.gamma,fit.weights);
        require(std::fabs(recomputed-fit.train_rmse)<1e-14,"reported train error does not match returned parameters");
        // Invalid decay bounds must be rejected.
        bool rejected=false;try{(void)ana::soe::fit_positive_soe(train_t,train_y,valid_t,valid_y,0.0,4.0,8);}catch(const std::invalid_argument&){rejected=true;}
        require(rejected,"zero gamma_min was not rejected");
        std::cout<<"ANA SOE fitting tests passed; channels="<<fit.gamma.size()<<", train_rmse="<<fit.train_rmse<<", validation_rmse="<<fit.validation_rmse<<"\n";
        return 0;
    } catch(const std::exception& e){std::cerr<<"ANA SOE fitting tests failed: "<<e.what()<<"\n";return 1;}
}
