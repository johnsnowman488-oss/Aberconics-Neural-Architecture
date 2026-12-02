# ANA Mathematical and Numerical Audit

**Status:** Open. This document records questions and proof obligations; it does not certify upstream mathematics.

## Claim classifications

- **DERIVED/PROVED:** follows from stated equations and assumptions with a documented derivation.
- **NUMERICALLY_VERIFIED:** tested over an explicitly stated domain; not a general proof.
- **EMPIRICAL:** observed in experiments.
- **ENGINEERING_ASSUMPTION:** adopted for implementation pending validation.
- **OPEN_HYPOTHESIS:** requires investigation.

## Initial audit items

| ID | Topic | Question / obligation | Required evidence | Status |
|---|---|---|---|---|
| M-001 | Mori–Zwanzig | Which projection, unresolved variables and closure assumptions yield the memory equation used by the chosen SOE implementation? | Exact equations, assumptions, derivation/reference | OPEN — no ANA-specific projection/closure supplied |
| M-002 | SOE approximation | Under what conditions are fitted weights and decay rates positive, and what approximation error is controlled? | Fit constraints, domain, error metric and tests | PARTIALLY_CLOSED — NNLS positivity identified; fit error/pruning consistency unproven |
| M-003 | Complete monotonicity | Does the kernel representation satisfy the required positivity/complete-monotonicity conditions, and which transformations preserve them? | Theorem or explicit counterexample/domain | CLOSED for finite positive SOE representation only |
| M-004 | Time stepping | What stability and error conditions apply to the actual discrete augmented-state update? | Discrete update derivation and numerical tests | PARTIALLY_CLOSED — exact linear-map criterion and declared cases verified; task-wide timestep margin open |
| M-005 | Coupling stability | What bounds apply to the implemented bottom-up/top-down coupling, including normalization and forcing? | Exact coupled equations, Jacobian/spectral or Lyapunov analysis as appropriate | PARTIALLY_CLOSED — exact two-level linear additive family analysed; general hierarchy remains open |
| M-006 | Compression/coarsening | Under which assumptions do kernel convolution, channel merging or hierarchy compression preserve positivity and approximation bounds? | Operation-specific derivation and tests | OPEN/BLOCKED — upstream CM-under-convolution claim has a counterexample; do not implement renormalisation yet |
| M-007 | Neural/dynamical interface | What are the dimensions, units, normalization, gradient boundaries and update frequencies at the interface? | Interface contract and dimensional analysis | DEFERRED — neural processor/interface not yet implemented |
| M-008 | Learning horizons | Is any proposed relation between SOE timescales and discount/TD horizons derived, empirically useful, or merely a heuristic? | Derivation or controlled experiment | DEFERRED — learning disabled in current reference path |

## Audit procedure

For each item:
1. Capture the exact upstream equation and source commit/path.
2. State variables, dimensions, parameter domain and assumptions.
3. Re-derive the property for the actual discrete implementation, not only a continuous idealisation.
4. Add a minimal numerical/property test where possible.
5. Record counterexamples and parameter regimes where the claim fails.
6. Classify the conclusion and link the evidence.

## Priority for ANA-0

The first prototype needs a bounded flat SOE memory path. Prioritise M-001 through M-004 and only the coupling properties required by the chosen interface. Full hierarchy, compression and learning-horizon audits can wait until those mechanisms enter an authorised experiment.


## ANA-0.4 numerical operating-envelope decision companion — 2026-11-30

The working decisions, candidate constraints, open numerical values and verification plan are recorded in [ANA-0.4 Numerical Decision Ledger](ANA_0_4_NUMERICAL_DECISION_LEDGER.md).

The audit now explicitly covers:
- preservation and parity verification of the established input-driven and negative-feedback discrete updates;
- non-negative kernel weights, strictly positive decay rates and constrained neural parameter interfaces;
- timestep constraints relative to the fastest trace decay and state leakage;
- reference simulation-time horizon and slowest decay selection;
- fixed total kernel gain for primary comparisons and mode-specific coupled stability analysis;
- state/trace magnitude monitoring and failure semantics;
- bounded additive vector hierarchy coupling, projection norms and finite-horizon perturbation tests;
- sequence trajectory retention, streaming/output policy and adapter overhead.

All numerical values remain provisional or open until the reference horizon, exact upstream equations and numerical tests are complete. The ledger does not certify stability, select an architecture winner, authorise ANA-E1 or claim benchmark results.


### Reference simulation-time horizon — 2026-11-30

The ANA-0.4 working convention is \(T_{ref}=5/\gamma_{min}=5\tau_{slow}\). For an isolated unforced exponential trace, the residual at this observation horizon is \(e^{-5}\approx0.0067379\). This quantifies decay of an isolated trace amplitude only; it does not imply a task-level retention/erasure guarantee under continued input, feedback, multiple channels or coupling.

The convention fixes the relationship between \(T_{ref}\) and \(\gamma_{min}\), not their absolute values. The task-calibrated simulation-time scale and units remain open. The fastest configured rate determines the timestep refinement requirement. \(h\gamma_{max}\leq0.1\) is a provisional conservative candidate, not a coupled stability proof. The state-leak timescale \(1/\lambda\) is tracked separately. See [A04-D07 in the numerical decision ledger](ANA_0_4_NUMERICAL_DECISION_LEDGER.md#a04-d07--reference-simulation-time-horizon) for equations, update-count implications and evidence requirements.


## Stage A/B numerical core implementation — 2026-11-30

The first numerical implementation pass is recorded in `research/ANA_0_4_NUMERICAL_PROTOCOL.md`. It adds an independently authored C++17 reference for the pinned vector-memory equations and separates Stage A (N-01–N-06) from Stage B (N-07–N-08) in independent CI jobs. The equation lineage is pinned to Aberconics Framework commit `48228f8c326c0e8546855eb898d374453d705b77`.

**Status:** implementation authored; CI numerical verification is pending. The isolated Euler tests and one-feature negative-feedback map are narrow checks, not a general stability certificate. No final timestep, gain, decay-rate or absolute horizon values are frozen by this implementation pass.


## Extended coupled numerical checks — 2026-11-30

N-09 extends implementation parity across channel counts, feature dimensions, decay-rate layouts and both preserved memory modes at fixed total gain. It verifies the actual partitioned update component by component. It is not a general spectral-radius/stability calculation.

N-10 records the provisional reference horizon relative to the slowest configured decay rate. N-11 checks first-order convergence of the coupled discrete update against an independent RK4 integration of the corresponding continuous-time equations. N-12 observes a finite selected configuration over 40 reference horizons without clipping/reset. These are numerical diagnostics over declared configurations; they do not prove a universal coupled operating envelope, global boundedness, or task-level retention.


### Extended coupled validation and Stage C results — 2026-12-02

The v0.3 campaign passed in both branch push and pull-request CI. N-09 passed 72 deterministic parity cells spanning C={1,2,4,8}, D={1,4,16}, three decay-rate layouts and both memory modes at fixed W=0.8. N-11 exhibited approximately first-order error reduction under timestep halving for both modes against an independent RK4 reference over T_ref. N-12 remained finite and below the selected diagnostic bound over 40 T_ref in both modes.

**Interpretation boundary:** these results verify the implemented update against the tested component equations, demonstrate convergence for the declared coupled examples, and document selected long-run behaviour. They do not establish a general multi-channel spectral-radius bound, a global Lyapunov/boundedness result, task-level retention, or universal numerical operating limits. M-005 remains open for a general coupled stability analysis; the final timestep/gain envelope remains unfrozen.


## Stage D — magnitude, gain, vector coupling and resources (2026-12-02)

N-13/N-14 examine amplitude response under both modes; no absolute state/trace threshold is universal because units and feature scaling remain task-dependent. N-15 measures finite-run response over a fixed-total-gain sweep.

N-16 defines a bounded two-level additive context c_l=alpha P_(l<-j)u_j, ||P||_infinity<=1, computed from a common pre-step snapshot. Effective forcing is x_l+c_l. Input-driven mode uses it as trace source and state forcing; negative-feedback mode preserves the previous-local-state trace source and adds context only to state forcing. The homogeneous one-step matrix is assembled by basis evaluation and checked against direct update. Its induced infinity norm below one is sufficient contraction in the selected coordinate norm; a norm at or above one is inconclusive.

N-17 records measured throughput, current state/trace payload, kernel/input payload, retained-history payload and process peak RSS over declared C/D/L configurations. Runtime is runner-dependent; RSS is cumulative process peak; payload estimates exclude allocator/object overhead. Stage D is exploratory/diagnostic and does not establish global boundedness or a universal operating envelope. M-005 remains open.


### Stage D numerical evidence — 2026-12-02

The Stage D push and PR workflows both passed six independent jobs and their raw D artifacts were inspected. Input/initial-condition sweeps confirmed scale-proportional magnitude response for the chosen linear reference, not universal magnitude limits. The gain sweep through W=12.8 remained finite for the declared finite horizon but did not identify a critical gain.

The two-level vector-coupling map matched its direct update to floating-point roundoff over 288 cells. Its induced infinity norm was below one in 24 cells only, providing a sufficient contraction certificate for those specific cases. A high-growth counterexample occurred in input-driven identity-projection bidirectional coupling at W=3.2, alpha=0.8, reaching peak magnitude 2.46803e11 over 2,000 steps. This indicates a real coupling hazard in that tested extension. The norm bound being >=1 elsewhere is inconclusive, not proof of instability.

Resource measurements over 36 C/D/L configurations gave maximum current state/trace payload 557,056 bytes, maximum 80-snapshot payload 44,564,500 bytes, and peak process RSS about 47.8 MiB. Timing remains runner-dependent.

**Audit consequence:** M-005 remains OPEN. Do not freeze an absolute magnitude limit, general gain ceiling or general coupling ceiling from this campaign. Further work should derive a weighted-norm/spectral criterion and refine the boundary around input-driven bidirectional coupling. Resource accounting should be repeated with realistic sequence lengths and actual hierarchy/relational/neural components before production sizing.


## ANA-0.4 Stage D.1 audit closure review — 2026-12-02

### M-003 — complete monotonicity of the represented kernel: CLOSED (scoped)

For the finite SOE representation
[
K(t)=\sum_{c=1}^{C}w_c e^{-\gamma_c t},\qquad
w_c\geq0,\quad \gamma_c>0,
]
[
(-1)^n K^{(n)}(t)=\sum_{c=1}^{C}w_c\gamma_c^n e^{-\gamma_c t}\geq0
\quad(t\geq0, n=0,1,\ldots).
]
Thus the represented kernel is completely monotone and non-negative under the declared parameter domain. The property is preserved by non-negative linear combinations, positive amplitude scaling, positive time rescaling (which rescales each rate by a positive factor), and exact merging of channels with identical rates by summing their weights. Replacing distinct rates with one averaged rate is not exact and has no approximation guarantee from this result. This closes the property of the finite positive SOE representation; it does not prove that an unknown physical/Mori–Zwanzig kernel is completely monotone or well approximated by a particular SOE fit. Fit quality remains M-002.

### M-004 — discrete time stepping: PARTIALLY CLOSED

For an isolated Euler decay multiplier (1-h\gamma), asymptotic stability requires (0<h\gamma<2); non-alternating homogeneous decay requires (0<h\gamma\leq1). The state-leak multiplier has the analogous condition with \(\lambda\). First-order convergence was observed in N-04 and N-11 for their declared cases. For any fixed finite-dimensional linear homogeneous discrete map (z_{n+1}=Mz_n), asymptotic stability is equivalent to \(\rho(M)<1\). N-18 computed the spectrum of the declared 40-dimensional two-level reference map via exact feature-modal decomposition and a converged shifted-QR solver. This does not determine a task-wide timestep margin, validate arbitrary nonlinear/time-varying dynamics, or calibrate the absolute time unit. The candidate \(h\gamma_{max}\leq0.1\) remains provisional.

### M-005 — two-level vector coupling: PARTIALLY CLOSED

For the declared symmetric two-level coupling, a feature mode of the projection with eigenvalue \(p\) has cross-level coefficient \(\beta=\alpha p\). With equal levels, zero external forcing, and input-driven trace source equal to cross-level context, a unit eigenvalue satisfies
[
\chi_c=\frac{\beta}{\gamma_c}u_{other},\qquad
\lambda=\beta\left(1+\sum_c\frac{w_c}{\gamma_c}\right).
]
Therefore the positive symmetric-mode crossing is
[
\boxed{\alpha_{crit}=\frac{\lambda}{p\left(1+\sum_c w_c/\gamma_c\right)}}.
]
For the tested rates \(\{0.25,0.5,1,2\}\) and equal channel weights, \(\sum_cw_c/\gamma_c=1.875W\), giving \(\alpha_{crit}=0.4/[p(1+1.875W)]\). The 36-step bisection matched this expression to approximately \(10^{-11}\) across both projections and six gains. The signed-Hadamard/4 positive mode has \(p=0.5\), hence twice the critical alpha of identity projection.

For negative-feedback mode, the corresponding symmetric-mode +1 crossing satisfies
[
\alpha_{+1}=\frac{\lambda+\sum_c w_c/\gamma_c}{p}.
]
This is a +1 eigenvalue crossing condition, not by itself a complete stability proof. The tested negative-feedback grid (W through 512, alpha through 1, both projections) remained spectrally stable. The input-driven grid contained 55 unstable bidirectional cells; the negative-feedback grid contained none. One-way coupling gives a block-triangular map, so its eigenvalues are independent of the one-way coupling coefficient, though transient amplification may still depend on it.

These conclusions are exact/numerically verified only for the specified two-level, linear, common-pre-step, additive coupling family and the tested parameter domains. They do not close M-005 for arbitrary level graphs, nonlinear learned projections, time-varying coupling, different local parameters or adaptive hierarchy.

### M-001, M-002 and M-006–M-008 — remaining scope

- M-001 remains open: D2C asserts a general Mori–Zwanzig grounding but does not specify the projection P/Q, unresolved dynamics, orthogonal evolution or closure needed to derive the ANA equation. The broad nonlinear-to-linear-CM claim is not accepted as a proof.
- M-002 is partially closed: the pinned GFE NNLS path projects weights to non-negative values and uses positive log-spaced rates when positive bounds are supplied. However, no general approximation-error bound is provided; the fixed-step projected-gradient method has no stated convergence certificate; and `fit_soe_kernel` reconstructs `fit=A*w` before pruning while returning pruned rates/weights. The fit therefore need not match the returned parameters. No ANA fitter is selected.
- M-006 is OPEN/BLOCKED: the pinned MIN_SOE/D2C claim that time convolution preserves complete monotonicity is false as stated. The counterexample and correction are recorded in `research/ANA_0_4_UPSTREAM_MATH_AUDIT.md`. Do not reuse the convolution-based renormalisation map until a valid positivity-preserving alternative and error bound are derived.
- M-007 is deferred until a neural processor and its dimensional/gradient/time interface are introduced.
- M-008 is deferred until a learning mechanism and discount/TD horizon are in scope.

### Operating-envelope decision

The evidence is sufficient to characterize and exclude unstable regions of the declared two-level linear coupling model. It is not sufficient to freeze a universal ANA operating envelope. Absolute task-time calibration, the target kernel/fitting error, a task-scaled magnitude convention, timestep-margin refinement around the coupled boundary, and general multi-level/nonlinear coupling analysis remain outstanding. Do not promote the two-level critical curve into a universal architecture constant.


## Upstream theorem corrections and source audit — 2026-12-02

The pinned upstream D2C/GFE material is reference evidence, not proof by authority. A source-level audit found:

1. **D2C Formulation B stability condition.** For `dot u=-lambda*u-sum(w_c*chi_c)`, `dot chi_c=u-gamma_c*chi_c`, the scalar one-channel state matrix is `[[-lambda,-w],[1,-gamma]]`. Its characteristic polynomial is `s^2+(lambda+gamma)s+(lambda*gamma+w)`, which is Hurwitz for every positive lambda, gamma and w. The D2C condition `lambda>w/gamma` is therefore not necessary. More generally, with vector-valued u and channel traces, use
[
V=\tfrac12\|u\|^2+\tfrac12\sum_cw_c\|\chi_c\|^2,
\quad
\dot V=-\lambda\|u\|^2-\sum_cw_c\gamma_c\|\chi_c\|^2.
]
This is a direct continuous-time proof for the stated negative-feedback equations. The D2C proof uses w/gamma in V, which leaves uncancelled cross terms; its determinant sign is also inconsistent with the stated matrix. Do not import the condition into ANA.

2. **Mori–Zwanzig/nonlinearity-memory claim.** D2C states that any Lipschitz nonlinear Markovian system projected to observables produces a linear non-Markovian system with a CM kernel. The cited text does not define the projection, unresolved subspace, orthogonal dynamics or assumptions needed for that conclusion. Generic Mori–Zwanzig identities do not by themselves imply a scalar linear CM kernel. M-001 remains open.

3. **SOE fitting.** The pinned GFE implementation uses projected gradient updates `w <- max(w-lr*grad,0)`; this enforces non-negativity of the iterate. Positive log-spaced decay rates require positive `gamma_min` and `gamma_max`. The fitter does not validate these bounds, select a step from a Lipschitz constant, certify convergence, or provide a uniform approximation-error bound. It prunes weights after fitting but returns the reconstruction formed from the pre-pruned weights. Thus positivity is partially addressed, but fit quality and output consistency remain open under M-002.

4. **CM under time convolution.** The claim in D2C/MIN_SOE that convolution of CM kernels is CM is false. For positive a, `e^{-a t}*e^{-a t}=t e^{-a t}`; its derivative is positive for `0<=t<1/a`, so it is not non-increasing and is not CM. The distinct-rate expression is a signed difference of exponentials, not generally a positive SOE. M-006 is OPEN/BLOCKED pending a corrected renormalisation operator and proof.
