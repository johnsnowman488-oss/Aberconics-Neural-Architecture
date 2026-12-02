# ANA Research Register

**Snapshot:** 2026-12-02  
**Register version:** 0.2

> Current status table supersedes older stage-status statements in the append-only historical records below. Historical entries describe what was known at the time and are retained for audit lineage.

| ID | Objective | Current status | Required output | Next decision |
|---|---|---|---|---|
| ANA-0.1 | Establish governance and evidence lineage | IN_PROGRESS | Policy, decision register, branch/evidence registers | Approve operating rules |
| ANA-0.2 | Audit HLG and Aberconics source evidence | COMPLETE | Detailed audit, pinned branch inventory, component reuse and licence status | Proceed to architecture contracts |
| ANA-0.3 | Specify architecture responsibilities and interfaces | COMPLETE — bounded ANA-0.5 architecture decisions selected | Architecture specification, Option C ownership, HLG-derived relational subsystem and residual-MLP interface | Implement and validate the approved contracts in ANA-0.5 |
| ANA-0.4 | Mathematical/numerical foundation | ENGINEERING BASELINE ACCEPTED for tested equations/configurations; research boundaries remain open/partial as itemized below | Evidence consolidation, numerical decision ledger and bounded operating rules | Reopen specific mathematical questions when a proposed feature depends on them |
| ANA-0.5 | Integrated C++ architecture | IN_PROGRESS — bounded engineering progression authorized | Integrated HLG-derived relational organisation, SOE memory and residual-MLP neural processor; observability, ablation, resource and CI evidence | Complete the work packages and meet the ANA-0.6 entry gate |
| ANA-0.6 | Reproducible experiment harness | PLANNED — ENTRY CONDITIONAL ON ANA-0.5 EXIT GATE | Runner, task/config schema, seeds/controls, artifact capture, metrics, resource accounting and reporting | Validate harness repeatability; then separately propose an E1 protocol |
| ANA-E1 | First controlled capability experiment | NOT_AUTHORISED | Frozen hypothesis, task, baselines, controls, metrics, seeds, compute budget and claim boundaries | Requires separate explicit authorization |


## Open research questions

1. Which SOE/GFE operations are needed by the first ANA task, and which can be consumed through stable upstream interfaces?
2. Which exact HLG APIs, native data structures and mutation/provenance semantics should the pinned ANA-0.5 adapter expose, and what compatibility tests establish parity?
3. Which HLG branch results are diagnostic, exploratory or confirmatory, and what dependencies do they rely on?
4. What is the minimum neural capability required for raw/noisy observation encoding, distinct from structured execution?
5. Which mathematical properties are essential for the first flat prototype, and under what parameter assumptions?
6. What are the simplest controlled tasks that separate retrieval, reasoning, learning and prediction?
7. What is the fair compute accounting unit for each task family?

## Entry requirements for a new experiment

Create a unique ID, state the question and claim boundary, cite motivating evidence, identify parent objective, name the owner/branch, and define whether the work is exploratory or confirmatory. Confirmatory work additionally requires a frozen protocol.


## ANA-0.2 completion record — 2026-11-30

- Detailed source/evidence review: `research/ANA_0_2_UPSTREAM_AUDIT.md`.
- Updated branch lineage and licence status: `research/BRANCH_EVIDENCE_LEDGER.md`.
- Updated component disposition: `research/COMPONENT_REUSE_LEDGER.md`.
- Decision: evaluate Aberconics `gfe::digital` vector-valued memory first; retain ABERSOE and persistent Hierarchical MIN as distinct comparators/specialised candidates.
- Historical decision at the time of the ANA-0.2 audit: HLG source reuse was held pending licensing.
- **Superseded on 2026-11-30:** HLG repository PR #67 added the canonical GPL-3.0 license and was merged. The user approved proceeding with HLG reuse under that license. See the current reuse disposition and ANA-0.5 plan.
- No upstream code was imported, no source dependency pinned, and no performance benchmark executed.
- ANA-0.3 is now the next active objective.


## ANA-0.3 completion record — 2026-11-30

- Architecture specification: `research/ANA_0_3_ARCHITECTURE_SPECIFICATION.md`.
- Defined separate responsibilities for observation encoding, neural processing, temporal memory, relational evidence storage and orchestration.
- Defined identity, dimensionality, event/observation/processing clocks, state ownership, transaction and data-flow contracts.
- Specified flat vector-memory and hierarchical vector-memory alternatives under common interfaces; neither is declared the winner.
- Retained scalar ABERSOE as a distinct comparator.
- Set deterministic, learning-disabled structured execution as the initial reference path; learning, prediction and adaptive structure remain separate future questions.
- No implementation, dependency pin, benchmark, experiment or CI run is claimed by this stage.
- ANA-0.4 mathematical audit is next; ANA-E1 remains unauthorised.


## ANA-0.4 working record — 2026-11-30

- Numerical decision ledger: `research/ANA_0_4_NUMERICAL_DECISION_LEDGER.md`.
- Append-only architectural decision D-0011 records the agreed memory-mode preservation, kernel positivity boundary, fixed-gain comparison policy and bounded additive vector-coupling direction.
- The reference simulation-time horizon and all final numerical values remain open. The ledger distinguishes accepted invariants, provisional operating rules and deferred mechanisms.
- ANA-0.4 remains in progress pending source-level equation verification and numerical tests. ANA-0.5 remains blocked on completion of its required audit; ANA-E1 remains not authorised.


- D-0012 records the provisional five-slowest-timescale reference horizon \(T_{ref}=5/\gamma_{min}\), its isolated-trace residual interpretation, the separate state-leak timescale and the provisional \(h\gamma_{max}\leq0.1\) timestep candidate.
- The horizon convention is not an absolute physical-time choice or task-level retention claim. Final \(T_{ref}\), decay-rate bounds and timestep margin remain open pending task-scale specification and numerical verification.


## ANA-0.4 numerical core implementation — Stage A/B (2026-11-30)

- Branch: `research/ana-0-4-numerical-core` (branched from main after PR #4 merge).
- Protocol: `research/ANA_0_4_NUMERICAL_PROTOCOL.md`, version `ANA-04-NUMCORE-v0.1`.
- Configurations: `research/ANA_0_4_NUMERICAL_CONFIGURATIONS.json`.
- Independently authored C++17 reference update and Stage A/B tests are present; no upstream source is copied or vendored.
- Stage A covers N-01 through N-06; Stage B covers N-07 and N-08. CI defines separate concurrent jobs and raw CSV artifact uploads.
- Evidence status: implementation has been authored; numerical verification is PENDING actual CI execution/results. Do not mark tests passed or the operating envelope verified until the jobs and artifacts are inspected.
- The protocol is implementation/diagnostic/exploratory, not confirmatory. No task-level performance or architecture-selection claim is in scope.
- ANA-0.4 remains IN_PROGRESS; ANA-0.5 remains blocked pending completion of the mathematical/numerical audit; ANA-E1 remains NOT_AUTHORISED.


### Stage A/B first-run analysis and protocol amendment — 2026-11-30

- CI run 46451939189 completed successfully: both independent jobs passed, and both raw CSV artifacts were uploaded.
- N-01 matched the hand calculations for both modes: input-driven u1=0.4504, negative-feedback u1=0.4341.
- N-02/N-03 matched the expected qualitative explicit-Euler regimes; N-04 errors decreased from 0.0241084 to 0.011777 to 0.00582201 under timestep halving; N-05 remained non-negative; N-06 rejected all five invalid cases.
- N-07 matched the direct step to the one-feature augmented matrix. The initial N-08 sweep through gain 8 remained below rho=1, so it did not locate a gain boundary. This is a limited sweep, not evidence of a universal stable gain range.
- Artifact inspection also found a metric-label mismatch (the scalar recurrence runs nine iterations, while the first artifact said ten). Protocol v0.2 corrects the labels/configuration and extends N-08 through gain 4096. The v0.1 artifacts remain retained as historical evidence; a new CI run is required for v0.2.
- Current numerical status: Stage A first run IMPLEMENTATION_PASS for the tested cases; Stage B N-07 IMPLEMENTATION_PASS; Stage B N-08 PARTIAL pending the extended sweep. No operating-envelope limit is frozen.


### Stage A/B v0.2 numerical results — 2026-11-30

- Final v0.2 CI run: 46452198824; commit 94afe5723020d3b58322c46aaf2cc66752d6b0b7; both independent jobs SUCCESS.
- Stage A artifact: ID 15394462495; SHA-256 e04229afe622a5a61bcea87ac4a1b7218c85ce2f6da1d6cf0bde5ff052995435.
- Stage B artifact: ID 15394956299; SHA-256 eff0b625ad417d43c201d8bc7b659ef56a414927063b33551cbb4fd0bcb74aec.
- N-01 through N-06 passed. N-04 refinement errors: 0.0241084, 0.011777, 0.00582201 for dt 0.1, 0.05, 0.025. N-05 kernel values were non-negative at all tested times. N-06 rejected five invalid cases.
- N-07 passed direct-step versus augmented-matrix agreement. N-08 found rho(M)<1 through gain 1024 and rho(M)>1 at 2048 and 4096 for the declared one-feature, one-channel map. The transition is sampled between 1024 and 2048; a Jury-bound derivation gives a candidate marginal gain 1516.98 for these exact h, leak and gamma values. This is not a general gain limit.
- Stage A: IMPLEMENTATION_PASS for listed cases. Stage B: N-07 IMPLEMENTATION_PASS; N-08 EXPLORATORY/DIAGNOSTIC with a parameter-specific stability transition. Full ANA-0.4 envelope remains open.
- v0.1 artifacts/run remain retained; v0.2 corrects the nine-step metric labels and extends the gain range. No prior evidence was erased.


### CI lineage and early test-harness correction — 2026-11-30

- The first three workflow runs (run numbers 1–3; IDs 46451829309, 46451829372, 46451831473) had Stage B pass but Stage A fail. This was an assertion defect in the test harness: the alternating Euler multiplier was checked after an even number of iterations, when the sign had flipped back positive. It was not a memory-equation failure. The test was corrected to use nine iterations and the output labels/configuration were aligned.
- Runs 4–21 all completed successfully. Run IDs: 46451857968, 46451867816, 46451903169, 46451909205, 46451939189, 46452085163, 46452096612, 46452100518, 46452101126, 46452114639, 46452134853, 46452143608, 46452150849, 46452198824, 46452212333, 46452429049, 46452441657, 46452452382.
- Final authoritative PR run: 46452452382, pull_request event, final head 1730809556724d2bfe9ae91834472233e59a9e02, SUCCESS. Final push run: 46452441657, same head, SUCCESS.
- The 21 runs include redundant push/PR executions caused by sequentially committing the initial files and later amendments. This consumed avoidable CI capacity. Future repository updates should be batched into a single tree/commit before pushing where possible. All early failed runs and their correction lineage remain visible; no results were deleted.


### ANA-0.4 extended coupled validation and Stage C — protocol v0.3 (2026-11-30)

- Extended test source: `tests/extended_numerical_tests.cpp`; configuration: `research/ANA_0_4_NUMERICAL_CONFIGURATIONS.json`; protocol: `research/ANA_0_4_NUMERICAL_PROTOCOL.md`.
- N-09 is a 72-cell deterministic parity campaign across C={1,2,4,8}, D={1,4,16}, three decay-rate layouts, and both input-driven and negative-feedback modes. Total kernel gain is fixed at W=0.8 for channel-count/rate-layout comparisons. It checks direct implementation updates against independently assembled component-wise equations; it does not compute a general multi-channel spectral radius.
- N-10 records the five-slowest-timescale reference convention and isolated-trace residual only.
- N-11 compares coupled Euler refinement at h={0.05,0.025,0.0125} against an independent RK4 ODE reference for both modes over equal T_ref.
- N-12 runs both modes for 16,000 steps (800 simulation-time units, 40 T_ref), recording peak/final magnitudes without clipping or reset. The threshold is a selected-case diagnostic, not a global bound.
- CI workflow is split into four independent concurrent jobs: Stage A, Stage B, extended B2, and Stage C. Raw CSV artifacts are retained separately.
- Push run #24 (46785495437) and PR run #25 (46785503923) both completed SUCCESS with all four jobs passing. Raw artifacts were inspected: N-09 passed all 72 declared parity cells; N-11 showed approximately 2x error reduction at each timestep halving for both modes; N-12 remained finite and below the selected diagnostic bound for both modes over 40 T_ref. Exact values, artifact IDs and SHA-256 digests are recorded in the protocol v0.3 results section. ANA-0.4 remains IN_PROGRESS, ANA-0.5 remains blocked, and ANA-E1 remains NOT_AUTHORISED.


### ANA-0.4 v0.3 results review — 2026-12-02

- Current branch-head push run #24 and PR run #25 both succeeded with Stage A, Stage B, Stage B2 and Stage C in separate concurrent jobs.
- Raw artifacts were downloaded and inspected; artifact identifiers and SHA-256 digests are recorded in `ANA_0_4_NUMERICAL_PROTOCOL.md`.
- N-09 passed all 72 deterministic direct-update/component-equation parity cells across channel counts, feature dimensions, rate layouts and both modes at fixed total gain.
- N-11 errors decreased by approximately a factor of two under each timestep halving for both modes, consistent with first-order convergence against the independent RK4 ODE reference for the declared configuration.
- N-12 remained finite and below the selected absolute-magnitude diagnostic bound for both modes across 16,000 steps / 40 reference horizons without clipping or reset.
- These results extend implementation and numerical diagnostics, but do not prove general multi-channel spectral stability, global boundedness, or a universal safe timestep/gain. The operating envelope remains open. ANA-0.4 remains IN_PROGRESS; ANA-0.5 remains BLOCKED; ANA-E1 remains NOT_AUTHORISED.


### ANA-0.4 Stage D submitted — 2026-12-02

N-13/D-01 measures input-amplitude response; N-14/D-02 varies initial state/trace scale; N-15/D-03 sweeps total gain in both memory modes. N-16/D-04 defines a two-level bounded additive vector-coupling experiment with identity and signed-Hadamard projections, three directions, six alpha values, four fixed total gains and both modes. Its homogeneous one-step matrix is assembled from basis responses and checked against a deterministic direct-update probe. q<1 in the induced infinity norm is sufficient contraction in that coordinate norm; q>=1 is inconclusive. N-17/D-05 measures streaming runtime and payload memory over 36 feature/channel/level combinations, retained-history payload and process peak RSS.

Existing memory equations and production reference implementation are unchanged; coupling is isolated to the experiment harness. Push run #28 (46787425597) and PR run #29 (46787434394) both passed all six independent jobs. Both D-dynamics and D-resource artifacts were downloaded and inspected; details and SHA-256 digests are recorded in the Stage D protocol. The observed input-driven bidirectional high-coupling growth is preserved as a counterexample, not filtered as a test failure. No universal magnitude, gain or coupling limits are claimed.


### ANA-0.4 Stage D results review — 2026-12-02

- N-13/N-14 showed proportional amplitude response in the declared linear tests; large absolute values reflect the chosen input/state units and do not define safe magnitude limits.
- N-15 remained finite across W up to 12.8 for the declared 5,000-step cases; no gain transition was found.
- N-16 verified assembled-map parity to 5.56e-17 across 288 cells. q<1 certified contraction in only 24 input-driven, W=0.2, alpha<=0.2 cells. High input-driven bidirectional coupling produced a peak of 2.46803e11 for identity projection, W=3.2, alpha=0.8. Negative-feedback cells remained finite in this sweep but were not norm-certified.
- N-17 measured 36 configurations; maximum state/trace payload 557,056 bytes, retained 80-snapshot payload 44,564,500 bytes, peak RSS about 47.8 MiB. Throughput is noisy and runner-specific.
- The experiment identifies a concrete coupling-risk region but does not establish a universal coupling/gain envelope. M-005 remains OPEN; ANA-0.4 IN_PROGRESS; ANA-0.5 BLOCKED; ANA-E1 NOT_AUTHORISED.


## ANA-0.4 Stage D.1 stability-boundary and audit review — 2026-12-02

- Protocol: `research/ANA_0_4_STAGE_D1_PROTOCOL.md`; consolidated evidence: `research/ANA_0_4_EVIDENCE_CONSOLIDATION.md`.
- Final Stage D.1 code and full A–D.1 workflow head: `feee83ec86b492f213d2bd382c85fabf201fda70`.
- Push run #54 [46791303750](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/46791303750) and PR run #55 [46791310590](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/46791310590) both passed all nine independent jobs.
- N-18: 432 coupled spectral cells, all eigenvalue solves converged. Spectral radii ranged 0.99642017–1.01527382. There were 55 unstable input-driven bidirectional cells and no unstable negative-feedback cells in the declared grid. Weighted infinity contraction was certified in 154 cells; the conservative weighted-Euclidean upper bound certified 24. These certificates are sufficient conditions only.
- N-19: 80 zero-forcing trajectories, up to 50,000 steps. Input-driven bidirectional trajectories agreed with the spectral classification (39/40 unstable); 29 reached the diagnostic 1e100 stop threshold. All 40 negative-feedback trajectories remained finite and spectrally stable in this grid.
- N-20: 36-step bisection and 100,000-step bracketing trajectories located the input-driven bidirectional boundary. For the declared rate distribution, `sum(w_c/gamma_c)=1.875 W`; the measured critical curve agrees with `alpha_crit=0.4/[p(1+1.875 W)]` to approximately 1e-11, where p=1 for identity and p=0.5 for the positive signed-Hadamard mode. The negative-feedback gain grid covered W through 512 and alpha through 1; all 80 points remained spectrally stable, but this is not a universal gain proof.
- The exact analytic boundary is restricted to the declared two-level, equal-level, linear additive coupling family. M-005 is PARTIALLY_CLOSED for that family, not closed for arbitrary hierarchy or nonlinear coupling.
- Audit disposition: M-003 CLOSED for finite positive SOE sums; M-004 PARTIALLY_CLOSED for the tested discrete reference maps; M-005 PARTIALLY_CLOSED for the declared two-level linear family; M-001 and M-002 remain OPEN; M-006, M-007 and M-008 are DEFERRED until compression, neural interfaces and learning are introduced.
- Decision: no universal ANA operating envelope is frozen. The local two-level linear boundary is now well supported; the full architecture envelope is not. ANA-0.4 remains IN_PROGRESS, ANA-0.5 remains BLOCKED pending remaining scope/task calibration, and ANA-E1 remains NOT_AUTHORISED.


## Upstream mathematical source audit — 2026-12-02

Pinned source reviewed: Aberconics Framework commit `48228f8c326c0e8546855eb898d374453d705b77`, especially `D2C.md`, `docs/MIN_SOE.md`, `code/julia/src/GFE.jl` and `code/julia/src/test/GFE_validation.jl`.

- The D2C negative-feedback stability condition `lambda > sum(w_c/gamma_c)` is not valid for the stated Formulation B. The scalar one-channel matrix is Hurwitz for all positive lambda, gamma and w; the correct Lyapunov function uses coefficient w (not w/gamma). See `research/ANA_0_4_UPSTREAM_MATH_AUDIT.md`.
- The claim that time convolution of completely monotone kernels preserves complete monotonicity is false in general; `e^{-t}*e^{-t}=t e^{-t}` is a counterexample. The renormalisation/convolution operation is blocked pending a corrected formulation and proof.
- GFE's NNLS projection enforces nonnegative weights at each iteration, and positive log-spaced rates follow when positive rate bounds are supplied. But the fixed-step solver has no general approximation-error guarantee; the returned reconstruction is formed before pruning and therefore does not necessarily correspond to returned pruned weights/rates. M-002 is PARTIALLY_CLOSED only for the positivity mechanism.


## Current ANA-0.5 authorization and execution record — 2026-12-02

- ANA-0.4 engineering progression is authorized on the bounded engineering track. Open mathematical questions remain recorded; they are not blanket blockers to ANA-0.5.
- ANA-0.5 implementation plan: `research/ANA_0_5_IMPLEMENTATION_PLAN.md`.
- Development roadmap: `docs/DEVELOPMENT_ROADMAP.md`.
- Integration architecture: hybrid Option C. Relational, temporal and neural subsystems retain independent state ownership; a shared execution context coordinates validated exchanges and cycle order.
- HLG reuse correction: `johnsnowman488-oss/relational-grassmannian-research` PR #67, “Add GNU GPL-3.0 repository licence”, merged 2026-11-30; merge commit `2e484b162e00ca2d99a9352093c69ddcd136f5f3`. User authorized HLG reuse under GPL-3.0. Preserve upstream copyright/license notices and inspect any separately licensed third-party material before importing affected files.
- HLG source pin for initial integration audit: repository main at `2e484b162e00ca2d99a9352093c69ddcd136f5f3`; any subsequent source update requires an explicit pin change and compatibility review.
- Neural processor decision: architecture-independent interface; initial concrete implementation is a small deterministic residual MLP. No trainable learning in ANA-0.5.
- ANA-0.6 entry is conditional on the mandatory criteria in the implementation plan. ANA-0.6 does not authorize ANA-E1.
- Branch: `research/ana-0-5-roadmap-and-runtime`. Documentation refresh is underway; runtime interface implementation follows the plan.


### ANA-0.5 initial implementation update — 2026-12-02

- Branch: `research/ana-0-5-roadmap-and-runtime`, created from main `36c7e7fbe13722a4cc6913c7a15c0a6e18b7d53b`.
- Approved implementation plan: `research/ANA_0_5_IMPLEMENTATION_PLAN.md`; refreshed roadmap, component reuse ledger and ANA-0.3 architecture specification.
- HLG reuse: GPL-3.0 authorization confirmed; HLG PR #67 merged, pinned audit snapshot `2e484b162e00ca2d99a9352093c69ddcd136f5f3`.
- First implementation slice: C++17 runtime contracts, opaque HLG-native relational read-view boundary, SOE temporal readout/snapshot contracts, neural input/output contract, component interfaces, finite-value/shape/time validation, and contract tests.
- CMake now builds `ana_runtime_core` and registers `ANA_05_Runtime_Contracts`.
- Dedicated workflow `.github/workflows/ana-05-runtime-contracts.yml`; run #46889969617 completed SUCCESS in Debug configuration, including full build and CTest. Run #46889942843 also completed SUCCESS (initial Release configuration). Later documentation-only commits triggered additional runs; their builds completed and tests were still in progress at the latest inspection.
- Not yet implemented: actual HLG source adapter/import, SOE runtime adapter, residual MLP forward implementation, full orchestrator, end-to-end fixtures, ablations and CI campaigns 02–09.
- No ANA-0.5 exit criterion is claimed complete; ANA-0.6 remains conditional on the documented entry gate; ANA-E1 remains NOT_AUTHORISED.


### ANA-0.5 HLG port scope and CI follow-up — 2026-12-02

- HLG source inspection confirms the pinned implementation is Python/NumPy. ANA will remain C++17-native and port/adapt the HLG semantics into C++; no Python runtime dependency is introduced. Source-to-port mapping is in `research/COMPONENT_REUSE_LEDGER.md` and the ANA-0.5 plan.
- The HLG port must preserve more than a generic graph: typed temporal relation events and algebra; heterogeneous operator routing and Grassmannian/metric invariants; multi-route sum-versus-stack semantics; metric-aware context routing and explicit abstention; evidence-based hysteretic activation; and two-phase revision. Adaptive M3 updates remain disabled in the initial no-learning baseline.
- Runs #46890226744 and #46890244387 both completed SUCCESS after the documentation updates; configuration, all-target build and CTest passed. Run #46889969617 is the initial authoritative Debug validation of the runtime contract scaffold.


### ANA-0.5 HLG relation-event port implementation — 2026-12-02

- C++17 port added for the HLG typed temporal relation-event layer: schema, inverse/composition, validity intervals, append-only revisions/supersession, functional-predicate contradiction checks and immutable read views.
- Files: `include/ana_hlg_relations.hpp`, `src/ana_hlg_relations.cpp`, `tests/hlg_relation_port_tests.cpp`; CMake target `ana_hlg_relations`.
- Source pin: HLG `2e484b162e00ca2d99a9352093c69ddcd136f5f3`, GPL-3.0. CI run #46891305154 SUCCESS, including all-target build and CTest.
- This is one foundational layer only. M0/M1/M2/M3 leptograph components, SOE adapter, residual MLP and orchestrator remain to be implemented.
