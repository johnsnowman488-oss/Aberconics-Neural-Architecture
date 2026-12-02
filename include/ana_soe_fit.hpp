#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace ana::soe {

struct FitResult {
    std::vector<double> gamma;
    std::vector<double> weights;
    std::size_t iterations = 0;
    bool converged = false;
    double train_rmse = 0.0;
    double validation_rmse = std::numeric_limits<double>::quiet_NaN();
    double train_max_abs = 0.0;
    double validation_max_abs = std::numeric_limits<double>::quiet_NaN();
};

inline void validate_samples(const std::vector<double>& t,
                             const std::vector<double>& y,
                             const char* label) {
    if (t.empty() || t.size() != y.size())
        throw std::invalid_argument(std::string(label) + " samples must be non-empty and shape-matched");
    for (std::size_t i=0;i<t.size();++i)
        if (!std::isfinite(t[i]) || t[i] < 0.0 || !std::isfinite(y[i]))
            throw std::invalid_argument(std::string(label) + " samples must be finite with non-negative times");
}

inline double rmse(const std::vector<double>& t, const std::vector<double>& y,
                   const std::vector<double>& gamma, const std::vector<double>& weights) {
    long double sum=0.0L;
    for (std::size_t i=0;i<t.size();++i) {
        long double pred=0.0L;
        for (std::size_t c=0;c<gamma.size();++c)
            pred += static_cast<long double>(weights[c])*std::exp(-gamma[c]*t[i]);
        const long double e=pred-y[i];
        sum += e*e;
    }
    return std::sqrt(static_cast<double>(sum/static_cast<long double>(t.size())));
}

inline double max_abs_error(const std::vector<double>& t, const std::vector<double>& y,
                            const std::vector<double>& gamma, const std::vector<double>& weights) {
    double result=0.0;
    for (std::size_t i=0;i<t.size();++i) {
        long double pred=0.0L;
        for (std::size_t c=0;c<gamma.size();++c)
            pred += static_cast<long double>(weights[c])*std::exp(-gamma[c]*t[i]);
        result=std::max(result,std::fabs(static_cast<double>(pred-y[i])));
    }
    return result;
}

// Fixed log-spaced rate basis and non-negative least squares by projected gradient.
// The Frobenius-norm squared is a conservative Lipschitz upper bound for A^T A,
// so the fixed step 1/L is safe for the convex quadratic objective.
inline FitResult fit_positive_soe(const std::vector<double>& train_t,
                                  const std::vector<double>& train_y,
                                  const std::vector<double>& validation_t,
                                  const std::vector<double>& validation_y,
                                  double gamma_min, double gamma_max,
                                  std::size_t basis_size,
                                  double prune_relative_threshold = 0.0,
                                  std::size_t max_iterations = 20000,
                                  double relative_tolerance = 1e-11) {
    validate_samples(train_t,train_y,"training");
    if (!validation_t.empty() || !validation_y.empty())
        validate_samples(validation_t,validation_y,"validation");
    if (!std::isfinite(gamma_min) || !std::isfinite(gamma_max) ||
        gamma_min<=0.0 || gamma_max<gamma_min)
        throw std::invalid_argument("gamma bounds must be finite, positive and ordered");
    if (basis_size==0 || max_iterations==0 ||
        !std::isfinite(prune_relative_threshold) || prune_relative_threshold<0.0 ||
        !std::isfinite(relative_tolerance) || relative_tolerance<=0.0)
        throw std::invalid_argument("invalid fitter controls");

    FitResult out;
    out.gamma.resize(basis_size);
    if (basis_size==1) out.gamma[0]=gamma_min;
    else for (std::size_t c=0;c<basis_size;++c) {
        const double f=static_cast<double>(c)/static_cast<double>(basis_size-1);
        out.gamma[c]=std::exp(std::log(gamma_min)+f*(std::log(gamma_max)-std::log(gamma_min)));
    }

    const std::size_t n=train_t.size(), m=basis_size;
    std::vector<double> A(n*m);
    long double frob2=0.0L;
    for (std::size_t i=0;i<n;++i) for (std::size_t c=0;c<m;++c) {
        const double a=std::exp(-out.gamma[c]*train_t[i]);
        A[i*m+c]=a;
        frob2+=static_cast<long double>(a)*a;
    }
    const double L=static_cast<double>(frob2);
    if (!std::isfinite(L) || L<=0.0) throw std::runtime_error("invalid design-matrix Lipschitz bound");

    std::vector<double> w(m,0.0), y(m,0.0), next(m,0.0), extrap(m,0.0);
    double acceleration=1.0;
    auto objective=[&](const std::vector<double>& candidate){
        long double value=0.0L;
        for(std::size_t i=0;i<n;++i){
            long double pred=0.0L;
            for(std::size_t c=0;c<m;++c)pred+=static_cast<long double>(A[i*m+c])*candidate[c];
            const long double e=pred-train_y[i];
            value+=0.5L*e*e;
        }
        return value;
    };
    for(std::size_t it=0;it<max_iterations;++it){
        std::vector<long double> residual(n,0.0L),grad(m,0.0L);
        for(std::size_t i=0;i<n;++i){
            long double pred=0.0L;
            for(std::size_t c=0;c<m;++c)pred+=static_cast<long double>(A[i*m+c])*y[c];
            residual[i]=pred-train_y[i];
        }
        for(std::size_t c=0;c<m;++c)
            for(std::size_t i=0;i<n;++i)grad[c]+=static_cast<long double>(A[i*m+c])*residual[i];
        for(std::size_t c=0;c<m;++c)
            next[c]=std::max(0.0,y[c]-static_cast<double>(grad[c]/L));

        double next_acceleration=(1.0+std::sqrt(1.0+4.0*acceleration*acceleration))/2.0;
        const long double old_objective=objective(w),next_objective=objective(next);
        if(next_objective>old_objective+1e-18L*std::max(1.0L,old_objective))
            next_acceleration=1.0;
        const double momentum=(next_acceleration-1.0)/next_acceleration;
        for(std::size_t c=0;c<m;++c)
            extrap[c]=next[c]+momentum*(next[c]-w[c]);
        if(next_acceleration==1.0)extrap=next;

        std::vector<long double> next_residual(n,0.0L),next_grad(m,0.0L);
        for(std::size_t i=0;i<n;++i){
            long double pred=0.0L;
            for(std::size_t c=0;c<m;++c)pred+=static_cast<long double>(A[i*m+c])*next[c];
            next_residual[i]=pred-train_y[i];
        }
        for(std::size_t c=0;c<m;++c)
            for(std::size_t i=0;i<n;++i)next_grad[c]+=static_cast<long double>(A[i*m+c])*next_residual[i];
        double kkt=0.0,scale=1.0;
        for(std::size_t c=0;c<m;++c){
            const double projected=std::max(0.0,next[c]-static_cast<double>(next_grad[c]/L));
            kkt=std::max(kkt,std::fabs(next[c]-projected));
            scale=std::max(scale,std::fabs(next[c]));
        }
        w=next;
        y=extrap;
        acceleration=next_acceleration;
        out.iterations=it+1;
        if(kkt<=relative_tolerance*scale){out.converged=true;break;}
    }

    double max_weight=0.0;
    for (double x:w) max_weight=std::max(max_weight,x);
    std::vector<double> kept_gamma,kept_weights;
    for (std::size_t c=0;c<m;++c)
        if (w[c]>prune_relative_threshold*max_weight) {
            kept_gamma.push_back(out.gamma[c]);
            kept_weights.push_back(w[c]);
        }
    out.gamma.swap(kept_gamma);
    out.weights.swap(kept_weights);

    // Crucial: all reported errors are reconstructed from the returned,
    // post-pruning parameters, never from the pre-pruning NNLS vector.
    out.train_rmse=rmse(train_t,train_y,out.gamma,out.weights);
    out.train_max_abs=max_abs_error(train_t,train_y,out.gamma,out.weights);
    if (!validation_t.empty()) {
        out.validation_rmse=rmse(validation_t,validation_y,out.gamma,out.weights);
        out.validation_max_abs=max_abs_error(validation_t,validation_y,out.gamma,out.weights);
    }
    return out;
}

} // namespace ana::soe
