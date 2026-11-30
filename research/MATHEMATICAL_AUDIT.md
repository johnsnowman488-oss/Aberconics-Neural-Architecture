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
