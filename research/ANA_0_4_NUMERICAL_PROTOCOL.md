# ANA-0.4 Numerical Core — Stage A/B Protocol

- **Protocol:** ANA-04-NUMCORE-v0.1
- **Parent objective:** ANA-0.4 mathematical/numerical audit
- **Branch:** `research/ana-0-4-numerical-core`
- **Evidence:** implementation, diagnostic and exploratory; not confirmatory
- **Status:** frozen for this implementation pass (2026-11-30)

## Question

Does an independently authored C++17 reference reproduce the audited vector-memory discrete equations and update order, and do isolated Euler regimes and the one-feature negative-feedback augmented map behave as derived over the declared cases?

## Pinned source contract

Equation source is Aberconics Framework commit `48228f8c326c0e8546855eb898d374453d705b77`:
- `code/c++ core/src/gfe_digital_memory.cpp`
- `code/c++ core/include/gfe/gfe_digital_memory.hpp`
- `docs/VECTORIZED_DIGITAL_ABI.md`

The pinned source confirms: input-driven traces use forcing; negative-feedback traces use the previous state; state feedback is computed from updated traces; input-driven adds feedback and negative-feedback subtracts it. ANA code is independently authored; no upstream code is copied. The source repository declares GPL-3.0; this campaign does not introduce it as a dependency.

## Update equations

`chi_next[c,d] = chi[c,d] + h*(-gamma[c]*chi[c,d] + source[d])`

Source is forcing in input-driven mode and previous state in negative-feedback mode.

`feedback[d] = sum_c weights[c] * chi_next[c,d]`

`u_next[d] = u[d] + h*(-leak*u[d] + forcing[d] +/- feedback[d])`

The positive sign is input-driven; the negative sign is negative-feedback. ANA additionally enforces finite non-negative kernel weights and finite positive decay rates; state, trace and forcing may be signed.

## Stage A — isolated dynamics (N-01 to N-06)

- N-01: hand-calculated one-step results for both modes.
- N-02: isolated trace Euler regimes (hgamma=0.5,1.5,2.1).
- N-03: isolated state leakage regimes (hlambda=0.25,1.25,2.05).
- N-04: (h,h/2,h/4) refinement over equal duration against analytic exponential; first-order convergence.
- N-05: kernel positivity for (tgeq0) and (K(0)=sum w_c).
- N-06: reject zero timestep/rate, negative weight, non-finite state and malformed kernel shape.

## Stage B — coupled dynamics (N-07 to N-08)

For one feature and one channel in homogeneous negative-feedback mode, (A=1-hgamma):

[
M=egin{bmatrix}1-hlambda-h^2w&-hwA\\h&Aend{bmatrix}.
]

- N-07: compare direct implementation step with multiplication by this matrix.
- N-08: exploratory gain sweep (w=[0,0.05,0.2,0.5,1,2,4,8]), recording (ho(M)) and whether (ho(M)<1). No universal gain limit is predeclared.

## CI and outputs

Stage A and Stage B run as independent concurrent GitHub Actions jobs. Each builds C++17, runs its own test group, and uploads raw CSV output even on failure. No stochastic seeds are needed; all cases are deterministic.

## Claim boundaries

Passing establishes only implementation consistency for the listed equations and numerical cases. N-02/N-03 are isolated scalar recurrences. N-07/N-08 cover a one-feature, one-channel, linear negative-feedback map only. They do not certify multi-channel, multi-feature, nonlinear, hierarchical or time-varying systems. The gain sweep is exploratory.

The provisional horizon (T_{ref}=5/gamma_{min}) and timestep candidate (hgamma_{max}leq0.1) remain provisional; this campaign does not task-calibrate absolute simulation time. No task accuracy, learning, prediction, generalisation, architecture superiority or ANA-E1 claim is in scope.
