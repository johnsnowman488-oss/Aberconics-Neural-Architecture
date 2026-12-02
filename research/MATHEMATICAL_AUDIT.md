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
| M-001 | Mori–Zwanzig | Which projection, unresolved variables and closure assumptions yield the memory equation used by the chosen SOE implementation? | Exact equations, assumptions, derivation/reference | OPEN |
| M-002 | SOE approximation | Under what conditions are fitted weights and decay rates positive, and what approximation error is controlled? | Fit constraints, domain, error metric and tests | OPEN |
| M-003 | Complete monotonicity | Does the kernel representation satisfy the required positivity/complete-monotonicity conditions, and which transformations preserve them? | Theorem or explicit counterexample/domain | OPEN |
| M-004 | Time stepping | What stability and error conditions apply to the actual discrete augmented-state update? | Discrete update derivation and numerical tests | OPEN |
| M-005 | Coupling stability | What bounds apply to the implemented bottom-up/top-down coupling, including normalization and forcing? | Exact coupled equations, Jacobian/spectral or Lyapunov analysis as appropriate | OPEN |
| M-006 | Compression/coarsening | Under which assumptions do kernel convolution, channel merging or hierarchy compression preserve positivity and approximation bounds? | Operation-specific derivation and tests | OPEN |
| M-007 | Neural/dynamical interface | What are the dimensions, units, normalization, gradient boundaries and update frequencies at the interface? | Interface contract and dimensional analysis | OPEN |
| M-008 | Learning horizons | Is any proposed relation between SOE timescales and discount/TD horizons derived, empirically useful, or merely a heuristic? | Derivation or controlled experiment | OPEN |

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
