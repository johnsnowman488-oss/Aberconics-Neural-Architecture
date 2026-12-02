# ANA-0.4 Evidence Consolidation and Exit Decision

**Date:** 2026-12-02  
**Branch:** research/ana-0-4-numerical-core  
**Evidence class:** implementation, numerical verification, diagnostics and exploratory stability analysis; not confirmatory benchmark evidence.

## Executive decision

The numerical reference is well tested over the declared flat-memory and two-level linear coupling cases. Stage D.1 identifies and analytically explains a genuine input-driven bidirectional instability boundary. The evidence is **not sufficient to freeze a universal ANA operating envelope** or to claim stability for arbitrary hierarchy, nonlinear learned coupling or task conditions.

ANA-0.4 remains IN_PROGRESS. M-003 is closed for the finite positive SOE representation; M-004 and M-005 are partially closed within declared linear reference families. M-001 remains open; M-002 is partially closed for positivity but not approximation error; M-006 is open/blocked after a counterexample to the upstream convolution-preservation claim; M-007/M-008 are deferred. ANA-0.5 remains BLOCKED pending the remaining task-scale and mathematical prerequisites; ANA-E1 remains NOT_AUTHORISED.

## Evidence by campaign

| Campaign | Tests | Evidence and interpretation |
|---|---|---|
| Stage A | N-01–N-06 | Hand-calculated mode parity, isolated Euler regimes, first-order timestep refinement, non-negative kernel check and invalid-input rejection passed for declared cases. |
| Stage B | N-07–N-08 | One-feature/one-channel negative-feedback augmented map matched direct update; parameter-specific gain transition was bracketed and derived for that map. |
| Stage B2 | N-09 | 72 parity cells across channel count, feature dimension, rate layouts and both memory modes at fixed W=0.8. No general spectral proof. |
| Stage C | N-10–N-12 | T_ref=5/gamma_min isolated-trace convention; first-order convergence against independent RK4 for the declared coupled case; selected 40-T_ref long run finite without clipping/reset. |
| Stage D | N-13–N-17 | Magnitude/initial-condition scaling, gain sweep through W=12.8, 288 two-level coupling cells and 36 resource configurations. Identified high-growth input-driven bidirectional coupling; no universal magnitude ceiling. |
| Stage D.1 | N-18–N-20 | 432 spectral cells all converged; 80 long trajectories; 36-step bisection of critical alpha/gain; analytic +1 eigenvalue boundary matched to approximately 1e-11. |

## Consolidated Stage D.1 results

- Spectral radius range over 432 cells: 0.99642017–1.01527382; 375 stable, 55 unstable, two marginal within tolerance.
- All 55 unstable cells were input-driven bidirectional cases. Negative-feedback bidirectional cells had no unstable cases in the declared grid.
- The critical input-driven symmetric-mode boundary is:
[
\alpha_{crit}=\frac{\lambda}{p(1+\sum_cw_c/\gamma_c)}
]
where p is the positive eigenvalue of the feature projection. For gamma={0.25,0.5,1,2}, equal weights and total gain W, this becomes 0.4/[p(1+1.875W)].
- For identity p=1. For signed-Hadamard/4 p=0.5, so its critical alpha is twice the identity threshold.
- Negative-feedback gain grid through W=512 and alpha=1 remained spectrally stable for both projections; this is sampled evidence, not unlimited-gain proof.
- Weighted infinity contraction was certified in 154/432 cells; the conservative weighted-Euclidean upper bound certified 24/432. Bounds >=1 are inconclusive.
- One-way coupling spectra were independent of alpha as expected for a block-triangular map; transient amplification remains possible.
- The 100,000-step trajectories immediately below/above the critical alpha showed decay/growth in the expected directions without clipping or reset.

Full tables, raw artifact IDs and SHA-256 digests: `research/ANA_0_4_STAGE_D1_PROTOCOL.md`.

## Mathematical-audit disposition

| Audit item | Status | Decision |
|---|---|---|
| M-001 Mori–Zwanzig derivation | OPEN | Pinned implementation equations do not identify ANA's projection/unresolved variables/closure. |
| M-002 SOE fit positivity/error | PARTIALLY CLOSED | NNLS enforces nonnegative iterates; positive rates require positive bounds. Fit error/convergence and post-pruning reconstruction consistency remain unproven. |
| M-003 Complete monotonicity | CLOSED (scoped) | Any finite SOE sum with w>=0 and gamma>0 is non-negative and completely monotone. |
| M-004 Discrete time stepping | PARTIALLY CLOSED | Isolated Euler conditions and exact finite-dimensional linear-map criterion verified; task-wide h margin remains open. |
| M-005 Coupling stability | PARTIALLY CLOSED | Exact two-level linear additive family analysed; arbitrary hierarchy/nonlinear/time-varying coupling remains open. |
| M-006 Compression/coarsening | OPEN/BLOCKED | Upstream claim that time convolution preserves CM is false; e^{-t}*e^{-t}=t e^{-t}. Do not use that renormalisation map. |
| M-007 Neural/dynamical interface | DEFERRED | Neural processor not yet implemented. |
| M-008 Learning horizons | DEFERRED | Learning remains disabled. |

## Provisional engineering guardrails (not a frozen universal envelope)

1. Preserve the two existing memory modes and their exact update semantics.
2. Enforce finite non-negative kernel weights and finite positive decay rates.
3. Keep total gain fixed for matched primary comparisons; sweep gain separately.
4. For the declared two-level input-driven bidirectional model, stay strictly below its derived critical-alpha curve and verify rho(M)<1 for each actual parameter configuration. Do not use the curve as a universal multi-level rule.
5. Keep unrestricted input-driven bidirectional coupling disabled until an actual hierarchy's full coupled map is analysed.
6. Monitor state/trace norms and maxima, reject non-finite values, and do not silently clip or reset.
7. Keep h*gamma_max<=0.1 and T_ref=5/gamma_min provisional; absolute time and task-scale calibration are missing.
8. Treat Stage D runtime/RSS as microbenchmarks, not production sizing.

## Why the global envelope is not frozen

The remaining blockers are substantive, not CI failures:
- no ANA-specific Mori–Zwanzig projection/closure derivation;
- no target-kernel SOE fitting and approximation-error budget;
- no task-calibrated absolute simulation-time scale or feature/input magnitude convention;
- no timestep-refinement sweep around the coupled stability boundary;
- no proof or numerical envelope for general multi-level, nonlinear or time-varying coupling;
- no integrated relational/neural component resource measurement.

## CI lineage and evidence integrity

Final implementation/evidence head before this consolidation: `feee83ec86b492f213d2bd382c85fabf201fda70`.

- Push run #54 [46791303750](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/46791303750): SUCCESS, nine independent jobs.
- PR run #55 [46791310590](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/46791310590): SUCCESS, nine independent jobs.
- The initial D.1 QR implementation and an intermediate compile-only field mismatch were corrected; failed/invalid attempts remain in GitHub CI history and are explicitly excluded from the evidence set.
- Raw CSV artifacts were downloaded and inspected. No failure or counterexample was deleted or reclassified as success.

**Final decision:** the local two-level linear operating envelope is sufficiently supported. The architecture-wide ANA operating envelope is not. ANA-0.4 remains IN_PROGRESS; ANA-0.5 remains BLOCKED; ANA-E1 remains NOT_AUTHORISED.


## Upstream source audit amendment

Pinned source: Aberconics Framework commit `48228f8c326c0e8546855eb898d374453d705b77`. The D2C negative-feedback stability inequality is rejected as written; the corrected continuous-time Lyapunov proof is in `research/MATHEMATICAL_AUDIT.md`. GFE NNLS positivity is recognized, but its fit-error and pruning consistency remain open. The MIN_SOE claim that time convolution preserves CM is false in general, with `e^{-t}*e^{-t}=t e^{-t}` as a counterexample. M-006 is therefore blocked, not merely deferred.


## Negative-feedback foundations extension — inspected final evidence (2026-12-02)

The new branch campaign is recorded in ANA-0.4 protocol ANA-04-NF-v0.1. Final integrated push run #80 (46797243803; commit 210d4708fc6c18f3888b00a7f45b531feead4ada) passed all 12 independent jobs, including SOE fitting, three-level negative-feedback trajectory diagnostics and modal spectral analysis. Raw CSV artifacts and SHA-256 digests are recorded in the protocol.

Key findings:
- The corrected accelerated NNLS fitter converged by projected-gradient/KKT residual in 8,204 iterations; post-pruning training/validation RMSE were 1.1306e-4 and 1.1527e-4 on a synthetic positive three-exponential target. No general approximation guarantee is claimed.
- Three-level negative-feedback timestep refinement gave error ratios 1.9880 and 1.9940 against independent RK4, consistent with first-order convergence.
- The directed/non-normal three-level discrete map first lost spectral stability at alpha approximately 1.06518772 through a complex-conjugate pair, earlier than its positive-real +1 crossing at 1.4666667.
- At alpha=1.05 the map remained spectrally stable but showed finite-horizon coordinate-basis amplification of 1.1544, confirming that spectral radius below one does not rule out transient growth.
- The selected switched schedule alpha={0.15,1.10} in 250-step blocks decayed for the tested 9 coordinate-basis starts over 50,000 updates. This is not a general switched-stability proof.
- The two early modal-solver CI failures (#72/#73) were retained; the root method was corrected and the final integrated run passed.

M-002 remains partial, M-005 remains partial, M-001 remains open and M-006 remains blocked. ANA-0.4 remains in progress; ANA-0.5 entry is pending reassessment, not automatically authorised.


## Engineering disposition and forward decision — 2026-12-02

**Decision class:** engineering progression decision; not scientific closure or universal validation.

The team will not make completion of every open mathematical question a prerequisite for continued engineering. The evidence is sufficient to carry the negative-feedback memory reference implementation forward as a **bounded engineering baseline**, provided its declared equations and guardrails are preserved and its limits remain visible. The CI campaign is accepted as implementation/numerical evidence for the tested configurations; it is not promoted into a general stability theorem or task-performance claim.

### Engineering decisions now accepted

1. Preserve the established negative-feedback update semantics and both existing memory modes; do not silently substitute a different recurrence.
2. Enforce finite non-negative SOE weights and finite strictly positive decay rates. Do not use convolution-based CM-preserving renormalisation.
3. Keep the tested three-level negative-feedback configuration as a validated reference case, not a universal hierarchy template. For any changed coupling operator, level count, timestep or rate distribution, run the corresponding assembled-map parity and stability/trajectory checks.
4. Use the measured three-level discrete boundary (first frozen-map crossing near alpha=1.06518772 for the exact campaign configuration) only as a configuration-specific exclusion boundary. Keep engineering settings inside a margin below the measured boundary; do not set alpha at the boundary or transfer the number to another topology.
5. Preserve state/trace observability, finite-value rejection and explicit magnitude monitoring. No silent clipping, reset or renormalisation.
6. Retain h*gamma_max<=0.1 and T_ref=5/gamma_min as provisional engineering defaults, not universal guarantees. Any task-scale or parameter change must be recorded and checked.
7. Treat runtime/RSS results as reference microbenchmarks, not production capacity claims.

### Engineering progression authorised

Proceed with the next ANA engineering workstream using the above bounded reference as the starting point. The next work should prioritise integration and interface correctness, deterministic learning-disabled structured execution, component influence/ablation checks, and task-facing engineering requirements. Keep the implementation C++-native and preserve separate evidence for memory, relational and neural components. Do not introduce adaptive learning, arbitrary dynamic hierarchy, or unrestricted time-varying coupling as assumed-safe capabilities.

This is a staged engineering progression, not an assertion that all ANA-0.4 research gates are closed. ANA-0.5 may proceed on the bounded engineering track with explicit acceptance criteria and change-triggered revalidation; any feature that depends on an unresolved mathematical claim remains gated until its own evidence is supplied. ANA-E1 remains NOT_AUTHORISED.

### Scientific and technical boundaries retained as open ledger items

- M-001: ANA-specific Mori–Zwanzig projection, unresolved variables and closure derivation.
- M-002: correct monotone-restart implementation audit, objective-history diagnostics, broader target-kernel fitting and a task-horizon approximation-error budget. The synthetic fit is not parameter-identification or universal approximation evidence.
- M-004: task-calibrated absolute time, timestep margin and refinement around relevant coupled boundaries.
- M-005: general multi-level, nonlinear, learned and arbitrary time-varying coupling stability; the selected switched schedule is finite-horizon evidence only.
- M-006: compression/coarsening and CM-preserving composition remain blocked; the known convolution counterexample stands.
- M-007/M-008: neural/dynamical interface and learning-horizon questions remain deferred until those components are introduced.
- Task-level retention, accuracy, generalisation and integrated resource performance remain unproven.

### Change-control rule

A change to memory equations, update order, kernel sign/rate constraints, coupling topology or direction, level count, timestep, rate distribution, gain convention, state scaling, compression, neural integration or learning behavior invalidates whichever part of this bounded evidence it touches. Re-run the relevant focused checks and update the operating notes before relying on the changed configuration. Record any out-of-envelope experiment as exploratory, with no production/generalisation claim.

**Status interpretation:** engineering progression is approved within the stated scope; scientific closure remains partial/open as itemised above. This amendment supersedes the earlier blanket implication that all ANA-0.5 engineering work must wait for complete resolution of every scientific question, but it does not close those questions.
