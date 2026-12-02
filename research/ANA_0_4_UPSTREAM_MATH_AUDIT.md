# ANA-0.4 Upstream Mathematical Source Audit

**Pinned source:** `johnsnowman488-oss/aberconics-framework` commit `48228f8c326c0e8546855eb898d374453d705b77`  
**Reviewed files:** `D2C.md`, `docs/MIN_SOE.md`, `code/julia/src/GFE.jl`, `code/julia/src/test/GFE_validation.jl`, `docs/theory.md`  
**Purpose:** determine which upstream mathematical claims can legitimately be reused in ANA. This is a source audit, not an endorsement of every claim in those documents.

## 1. Mori–Zwanzig grounding — not yet established for ANA

D2C states that the memory kernel is an exact reduction of hidden degrees of freedom and that any Lipschitz nonlinear Markovian system projected onto observables yields a linear non-Markovian system with a completely monotone kernel. The text does not provide an ANA-specific projection operator P, complementary Q, unresolved-state definition, orthogonal dynamics, initial-condition term or closure assumptions.

A generic Mori–Zwanzig identity gives an exact projected equation with a memory term and orthogonal-dynamics contribution, but does not by itself imply a scalar linear kernel, complete monotonicity, or the particular input-driven/negative-feedback equations used by ANA. M-001 remains OPEN until those operators and assumptions are specified and the resulting kernel is derived.

## 2. D2C negative-feedback stability theorem — condition rejected as written

The pinned D2C Formulation B is:
[
\dot u=-\lambda u-\sum_cw_c\chi_c,\qquad
\dot\chi_c=u-\gamma_c\chi_c.
]
For one channel, the matrix is
[
A=\begin{bmatrix}-\lambda&-w\\1&-\gamma\end{bmatrix},
]
with characteristic polynomial
[
s^2+(\lambda+\gamma)s+(\lambda\gamma+w).
]
For all positive \lambda,\gamma,w, both coefficients are positive, so the second-order polynomial is Hurwitz. In particular, \lambda>w/\gamma is not necessary. For example, \lambda=0.4, \gamma=1, w=10 gives eigenvalues \(-0.7\pm i\sqrt{39.64}/2\), with negative real part, despite violating the D2C condition.

For the multi-channel/vector system, choose
[
V(u,\chi)=\frac12\|u\|^2+
\frac12\sum_cw_c\|\chi_c\|^2.
]
Then
[
\dot V
=u^T\left(-\lambda u-\sum_cw_c\chi_c\right)
+\sum_cw_c\chi_c^T(u-\gamma_c\chi_c)
=-\lambda\|u\|^2-\sum_cw_c\gamma_c\|\chi_c\|^2.
]
This is a strict quadratic Lyapunov function for \lambda>0, w_c>0 and \gamma_c>0, proving global exponential stability of this continuous-time linear negative-feedback subsystem. The D2C proof uses weights w_c/gamma_c in V, which leaves cross terms; its stated determinant sign is inconsistent with the matrix. ANA must not import the condition as a required continuous-time gain bound.

This continuous-time proof does not certify the actual sequential discrete update. Its exact finite-dimensional map still requires \rho(M)<1; Stage B and Stage D.1 provide numerical checks for declared discrete configurations.

For input-driven mode with zero external input, traces decay independently and the state is driven by their decaying outputs, giving a block-triangular continuous-time system with eigenvalues -lambda and -gamma_c. It is stable for positive leak and decay rates. Again, the discrete update must be checked separately.

## 3. GFE SOE fitting — positivity mechanism identified, error guarantee absent

In `GFE.jl`, `nnls_pg` performs projected-gradient iterations:
`w_new = max(w - lr * grad, 0)`. This keeps each iterate non-negative. `fit_soe_kernel` uses a log-spaced rate basis; rates are positive only when the supplied gamma bounds are positive. The function does not itself validate those bounds.

Limitations:
- The learning rate is a fixed user/default value; no Lipschitz-based step selection or convergence certificate is supplied.
- The finite iteration count and iterate-difference stopping rule do not provide a general objective-error bound.
- No uniform approximation bound is supplied over a continuous lag interval; reported errors are empirical on sampled data.
- Small weights are pruned after fitting, but the returned reconstruction is computed as `A*w` before pruning. It therefore need not equal the reconstruction from the returned pruned `gamma_fit,w_fit`.
- The ANA C++ reference currently has no selected/ported SOE fitter.

Disposition: M-002 is PARTIALLY_CLOSED for nonnegative weight construction and positive log-grid rates under positive bounds. Fit convergence, post-pruning consistency and approximation-error guarantees remain OPEN. Any ANA fitter must reconstruct from the returned parameters after pruning and validate error on declared train/validation lag grids.

## 4. Complete monotonicity of finite positive SOE — scoped proof

For
[
K(t)=\sum_cw_ce^{-\gamma_ct},\quad w_c\geq0,\quad\gamma_c>0,
]
[
(-1)^nK^{(n)}(t)=\sum_cw_c\gamma_c^ne^{-\gamma_ct}\geq0.
]
Thus the finite positive SOE representation is nonnegative and completely monotone. This does not imply that every physical memory kernel is CM, nor that a fitted SOE approximates it accurately.

## 5. Convolution does not preserve complete monotonicity in general

D2C/MIN_SOE claims that time convolution of CM kernels preserves CM and that convolution of positive SOEs remains a positive SOE after pruning. This is false in general. For a>0,
[
(e^{-at}*e^{-at})(t)=te^{-at}.
]
Its derivative is (e^{-at}(1-at)), which is positive for (0\leq t<1/a). A CM function must be non-increasing, so this convolution is not CM. For distinct rates, the convolution is a difference of exponentials with opposite-signed coefficients, not generally a positive SOE.

The confusion is between pointwise products and time convolution: the pointwise product of CM functions is CM, but time convolution is not generally CM. The proposed MIN_SOE renormalisation map cannot be treated as a CM-preserving operation without additional assumptions or a corrected operator. M-006 is OPEN/BLOCKED; no convolution-based kernel renormalisation, channel coarsening or positivity claim should be implemented from this source alone.

## 6. Audit dispositions

- M-001: OPEN — ANA-specific projection/orthogonal-dynamics derivation missing.
- M-002: PARTIALLY_CLOSED — positivity mechanism identified; approximation error and pruning consistency unresolved.
- M-003: CLOSED for finite positive SOE representation only.
- M-004: PARTIALLY_CLOSED — continuous-time negative-feedback Lyapunov proof corrected; discrete maps tested in declared cases; global timestep margin open.
- M-005: PARTIALLY_CLOSED — exact two-level linear additive boundary derived and tested; general hierarchy open.
- M-006: OPEN/BLOCKED — upstream convolution-preserves-CM claim refuted by counterexample.
- M-007: DEFERRED — neural interface not yet implemented.
- M-008: DEFERRED — learning/TD horizon not in the current reference path.


## 7. ANA negative-feedback and fitting correction — 2026-12-02

The continuous-time negative-feedback Lyapunov correction above is retained. The D2C inequality lambda > sum(w_c/gamma_c) is not a necessary condition for the stated continuous-time Formulation B. The corrected proof applies only to that continuous-time linear subsystem with positive lambda, rates and weights.

For the actual ANA discrete update, the newly updated traces are consumed by the state update. With A=diag(1-h gamma_c), the one-feature augmented map is

M = [[1-h*lambda-h^2*sum(w_c), -h*w^T*A], [h*1^T, A]].

Discrete asymptotic stability still requires rho(M)<1; continuous-time Lyapunov stability is not a substitute. For multiple levels, additive state-only context changes the state-state block and the full map must be reassembled and checked.

An ANA-native C++17 positive-SOE reference fitter is added at include/ana_soe_fit.hpp. It validates positive finite rate bounds, constructs a positive log-spaced basis, projects NNLS weights onto the nonnegative orthant, prunes after fitting, and computes both training and held-out validation errors from the exact returned post-pruning parameters. The synthetic test is an implementation/diagnostic check, not a general approximation-error theorem. M-002 remains PARTIALLY_CLOSED until fit quality, convergence behaviour and target-kernel error budgets are evaluated on a declared task-relevant kernel family.

The MIN_SOE time-convolution claim remains blocked. No convolution-based kernel composition, channel coarsening or renormalisation is introduced.

See research/ANA_0_4_NEGATIVE_FEEDBACK_FOUNDATIONS_PROTOCOL.md for the new negative-feedback-only numerical campaign.


## 8. Accelerated ANA SOE fitter result — 2026-12-02

The first ANA reference fitter used plain projected gradient with a weight-delta stopping rule. Its initial synthetic CI artifact reached the iteration cap and did not satisfy that stopping rule, despite producing finite post-pruning reconstruction errors. This was not counted as a converged fit.

The fitter was amended to monotone accelerated projected gradient (FISTA-style extrapolation with objective-based restart) and a projected-gradient/KKT residual stopping criterion. The step size remains 1/L with L=||A||_F^2, a conservative upper bound on the spectral norm squared of the design matrix. On the declared synthetic three-exponential target, the fitter converged in 8,204 iterations. All reported train/validation errors are recomputed from the exact returned post-pruning rates and weights.

This improves implementation evidence but does not close M-002. A general approximation guarantee, target-kernel family, task-relevant lag horizon, noise sensitivity and independent validation protocol are still required. Validation samples must not be used for basis or hyperparameter selection in confirmatory work.
