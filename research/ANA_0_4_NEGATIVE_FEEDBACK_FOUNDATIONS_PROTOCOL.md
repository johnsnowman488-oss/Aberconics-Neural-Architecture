# ANA-0.4 Negative-Feedback Foundations and Extended Stability Protocol

- Protocol: ANA-04-NF-v0.1
- Parent: ANA-0.4 Stage D.1 and upstream mathematical audit
- Branch: research/ana-04-negative-feedback-foundations
- Parent commit: 679823e076aa81ff117c4f6067c92b43b81d0898
- Evidence class: implementation + exploratory numerical diagnostics
- Execution: C++17, deterministic, CPU reference; no Python runtime
- Scope: negative-feedback memory only for this campaign; input-driven mode is deliberately excluded.

## Research decisions carried forward

1. Preserve the established negative-feedback update order: update each trace from the previous local state, then update the state using the newly updated traces.
2. Keep kernel weights non-negative and decay rates finite/strictly positive.
3. Do not import the upstream D2C condition lambda > sum(w_c/gamma_c) as a necessary continuous-time stability condition.
4. Do not use time convolution as a complete-monotonicity-preserving kernel composition rule.
5. Do not clip, reset or silently renormalise state/trace trajectories.
6. Treat all results as scoped to the exact equations, parameters, timestep and coupling operator tested.

## Mathematical basis

For the uncoupled continuous-time negative-feedback subsystem,

  du/dt = -lambda*u - sum_c w_c*chi_c
  dchi_c/dt = u - gamma_c*chi_c

with lambda>0, gamma_c>0 and w_c>0, use

  V = 0.5*||u||^2 + 0.5*sum_c w_c*||chi_c||^2.

Then

  dV/dt = -lambda*||u||^2 - sum_c w_c*gamma_c*||chi_c||^2 < 0

away from the origin. This establishes global exponential stability of the stated continuous-time linear subsystem. It does not prove stability of its explicit/semi-implicit discrete update.

For the discrete update used by ANA, define A=diag(1-h*gamma_c). With the new trace consumed by the state update, the uncoupled augmented map is

  [u_next]   [1-h*lambda-h^2*sum(w)    -h*w^T*A] [u]
  [chi_next] [h*1^T                    A       ] [chi].

For L levels with common pre-step snapshot and state-only additive context alpha*B*u, the state-state block becomes
  (1-h*lambda-h^2*sum(w))*I + h*alpha*B,
while each level retains its local trace block and local state-to-trace source. This formula is the target for independent map-assembly parity checks before any spectral claim is made. A continuous-time Lyapunov result must not be substituted for rho(M)<1 of the actual discrete map.

## Fitting foundation

The upstream GFE fitter has useful non-negativity projection, but it does not validate all input bounds, provide a general fit-error guarantee, or report reconstruction error from the returned post-pruning parameters.

The ANA reference fitter added in this branch:
- validates finite non-negative sample times, finite targets, positive ordered gamma bounds and fitter controls;
- uses a fixed log-spaced positive rate basis;
- solves non-negative least squares with projected gradient and a conservative Frobenius-norm-squared Lipschitz bound for A^T A;
- prunes only after fitting;
- recomputes training and held-out validation RMSE and maximum absolute error from the exact returned gamma/weight arrays.

No uniform approximation theorem or convergence certificate is claimed. Validation samples are diagnostic only and must not be used to select the basis, rates, pruning threshold or stopping rule in a confirmatory experiment. The initial deterministic test uses a known positive three-exponential synthetic target and separate validation lag points.

## Extended stability campaign

### NF-01 — SOE fitting and pruning consistency
- Known synthetic kernel: three positive exponentials.
- Train grid: 161 equally spaced lag samples over [0,8].
- Validation grid: 81 offset lag samples.
- Candidate basis: 24 log-spaced rates over [0.2,4].
- Relative pruning threshold: 1e-5.
- Required checks: positive rates, non-negative finite weights, returned-parameter reconstruction parity, finite train/validation errors, rejection of gamma_min=0.
- Interpretation: implementation correctness and one synthetic approximation diagnostic only; not a general approximation guarantee.

### NF-02 — Three-level negative-feedback timestep refinement
- Three levels, two traces per level; gamma={0.5,1.5}, weights={0.4,0.4}, lambda=0.4.
- Directed nearest-neighbour chain context matrix with row sums <=1 and a non-normal state-coupling operator.
- Constant alpha=0.8; duration=10.
- Compare the implemented semi-implicit trace/state Euler update at h={0.02,0.01,0.005} against an independent RK4 integration of the corresponding continuous-time ODE over the same duration.
- Require decreasing max-absolute errors and first-order ratios in [1.7,2.3].
- This validates the tested discretisation/order, not a universal timestep ceiling.

### NF-03 — Constant three-level coupling sweep
- alpha={0,0.4,0.8,1.1,1.3,1.45}; h=0.01; 50,000 steps.
- Record initial, peak and final infinity norms, finite status and peak amplification.
- The continuous-time +1 modal crossing threshold for the selected B, whose largest real eigenvalue is 1, is alpha=lambda+sum(w/gamma)=1.466666..., but the campaign records finite trajectories and does not infer discrete stability from that continuous-time threshold alone.

### NF-04 — Time-varying coupling stress
- alpha alternates deterministically between 0.15 and 1.10 every 250 updates; h=0.01; 50,000 steps.
- Initial state/trace scales={1,10,100}.
- Record peak/final magnitude and peak amplification.
- Both frozen coupling values are below the selected continuous-time +1 modal crossing threshold. The switched product can nevertheless exhibit transient amplification; report it, do not assume frozen-matrix stability implies arbitrary switching stability.

## Interpretation and acceptance

- A CI pass means the code built and its predeclared assertions passed.
- First-order convergence is a numerical result for the declared smooth linear test.
- Finite trajectories over 50,000 updates are finite-horizon observations only.
- Peak amplification is not itself asymptotic instability.
- No universal coupling, gain, timestep, magnitude or hierarchy-depth limit is frozen by this campaign.
- The three-level model is still linear and uses a fixed directed, non-normal coupling matrix. Nonlinear, learned, asymmetric, delayed and adaptive coupling remain open.
- No ANA-0.5 or ANA-E1 authorization follows automatically.


## Initial CI observations and spectral-boundary amendment — 2026-12-02

Initial run #64 (commit 0e94cd81f767461630002cf659955b191cf704b4) passed all 11 jobs, including the first SOE-fit and three-level negative-feedback campaigns. Its negative-feedback CSV showed:
- alpha=0, 0.4 and 0.8 decayed over 50,000 updates;
- alpha=1.1 reached peak amplification about 9.96e3;
- alpha=1.3 reached about 6.45e26;
- alpha=1.45 reached about 3.49e82;
- the selected alternating 0.15/1.10 schedule decayed for the tested initial condition and scales.

The analytical expression alpha=lambda+sum(w_c/gamma_c)=1.466666... is only the symmetric-mode eigenvalue +1 crossing for the selected level-coupling matrix. It is NOT the first discrete stability-loss boundary and must not be used as one. A complex-conjugate eigenpair can cross the unit circle earlier. The new modal spectral campaign explicitly tests for this and bisects the first rho(M)=1 crossing. The three-level coupling matrix is directed and non-normal; its eigenvalues are +1, 0 and -1, but its eigenvectors are not orthogonal.

The continuous-time Lyapunov proof for uncoupled negative-feedback memory remains valid. With state coupling alpha*B*u, its derivative gains the additional term alpha*u^T B u. The same Lyapunov function therefore gives the sufficient condition lambda > alpha*lambda_max((B+B^T)/2) when B is fixed; it does not certify all stable cases and is not a necessary condition. For time-varying B or alpha, a common Lyapunov argument or direct switched-system analysis is required.

The initial alternating-coupling run is only one deterministic initial condition, so its decay is not a general switched-stability result. The added modal/basis campaign measures the first frozen-map spectral boundary and worst observed finite-horizon amplification across coordinate basis perturbations. It still does not prove arbitrary switching stability.
