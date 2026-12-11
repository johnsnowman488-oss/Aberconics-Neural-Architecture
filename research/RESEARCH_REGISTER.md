# ANA Research Register

**Snapshot:** 2026-12-11  
**Register version:** 0.6

| ID | Objective | Current status | Required output | Next decision |
|---|---|---|---|---|
| ANA-0.1 | Governance and evidence lineage | ESTABLISHED | Policy, decisions, branch/evidence registers | Maintain append-only |
| ANA-0.2 | HLG/Aberconics source audit | COMPLETE; HLG GPL-3.0 merged | Source/API inventory, branch lineage, licence disposition | Pin only used components |
| ANA-0.3 | Architecture responsibilities and contracts | COMPLETE; amended neural default | Component contracts and flat/hierarchical alternatives | Implement bounded flat reference |
| ANA-0.4 | Mathematical/numerical audit | ENGINEERING BASELINE ACCEPTED WITH OPEN RESEARCH ITEMS | Tested reference maps, scoped guardrails and open questions | Revisit when affected assumptions/components change |
| ANA-0.5 | Integrated C++ architecture substrate | COMPLETE — merged to main at `70723a5332eae4efc3470365c16982237c5469cf` | WP-01–WP-08, CI-01–CI-09 and inspected artifacts | Preserve as learning-disabled reference |
| ANA-0.6 | Reproducible experiment infrastructure and controlled synthetic task contracts | **COMPLETE and merged to main; bounded WP-09–WP-15 scope** | Runner, shared world/task/evidence contracts, F1–F4 generators, independent evaluator, typed artifacts/runtime restore, inspected resource evidence and CI campaigns | Preserve the merged learning-disabled baseline; keep capability claims separate |
| ANA-0.7 | Developmental experience and selective learning | **WP-18A/WP-16/WP-17A/WP-17B/WP-18B accepted; WP-20 bounded checkpoint exit merged by PR #17; WP-21 v0.3 scoped prototype readiness, WP-19A v0.3 and WP-19B v0.1 bounded implementation exit accepted under D-0021 and merged by PR #18 to main at `f93c2678c6158dacdd85d9424c467ee01e789a63`.** | Exact SOE historical retrieval, provenance-preserving HLG evidence/context/trajectory, append-only encounter lifecycle, reference/eligibility integration, frozen learning-entry protocol and immutable developmental checkpoints | WP-19B implementation exit passed; preserve frozen ANA-0.6 and experimental-child isolation; WP-22 requires its own frozen protocol and execution authorisation |
| ANA-0.8 | External data, transfer and generalisation | PLANNED — ENTRY GATED | External dataset adaptation, synthetic-to-external transfer, retention/forgetting and matched baselines | Enter only after ANA-0.7 evidence and dataset-specific licence/protocol review |
| ANA-E1 | Structured execution/capability experiment | NOT_AUTHORISED | Frozen protocol and report | Separate authorisation and explicit approval |

## ANA-0.5 work-package status

| WP | Work package | Initial status | Acceptance evidence |
|---|---|---|---|
| WP-01 | Shared contracts/runtime skeleton | PASS — bounded runtime contract | Shared IDs/clocks/dimensions, typed errors, invalid dimension/clock rejection and failed-cycle rollback; CI-01/06 pass |
| WP-02 | SOE temporal adapter | PASS — tested adapter envelope | Both memory modes, parity, snapshot/restore, timestep guardrail and deterministic state fingerprints; CI-02 pass |
| WP-03 | HLG relational integration | PASS — bounded flat relational subset | Typed facts, declared composition, negative composition, revision lineage, half-open validity, activation, ancestry/descendants, and explicit no-result/unique/ambiguous/conflict outcomes; full leptograph M0–M2 operators remain deferred |
| WP-04 | Residual-MLP neural interface | PASS — frozen reference processor | Replaceable interface, deterministic forward pass, residual path, availability mask, finite/shape checks and parameter version; no learning |
| WP-05 | Learning-disabled orchestrator | PASS — read-only baseline | Temporal advance, relational query/status propagation, count-based neural context, conflict rejection and rollback on conflict/downstream error; semantic fact encoder and relational writes deferred |
| WP-06 | Observability and state control | PASS — in-memory checkpoint/replay | Successful/conflict/failed cycle traces, canonical checkpoint JSON, SOE and relational state/schema metadata, neural version, FNV-1a fingerprint and identical replay; JSON import/cross-process restore and cross-toolchain hash proof deferred |
| WP-07 | Influence and ablation tests | PASS — seven declared conditions | Seven subsystem conditions, temporal/relational influence measures, state-isolation checks and retained CSV artifact; mechanism evidence only |
| WP-08 | Hardening and research records | PASS — declared engineering scope | C++/CMake/runner manifest, D/C and relation-count resource report, ASan/UBSan, package/install manifest, notices and pinned HLG source blobs; no formal legal opinion or large-scale performance claim |

## ANA-0.5 CI campaigns

CI-01 contracts/build; CI-02 SOE memory regression; CI-03 HLG relational semantics; CI-04 neural processor; CI-05 deterministic replay and checkpoint/restore; CI-06 integrated runtime; CI-07 component influence/ablation; CI-08 resource accounting; CI-09 dependency/licence/build reproducibility. Independent tests/jobs run concurrently where inputs and outputs are disjoint. Full acceptance rules are in ANA_0_5_INTEGRATION_PLAN.md.

## ANA-0.6 entry and exit gates

The ANA-0.6 entry gate was satisfied by the merged ANA-0.5 baseline and accepted 0.6 design decisions. ANA-0.6 is now in implementation on PR #8. Its exit gate is defined in `docs/DEVELOPMENT_ROADMAP.md` and `research/ANA_0_6_DEVELOPMENT_PLAN.md`: WP-09–WP-15, validated F1–F4 generators/oracles and witnesses, matched-input/split isolation, reconstructable per-example metrics, portable artifact import/replay, resource evidence, CI-10–CI-16, and synchronized ledgers at one identifiable commit. Passing CI is implementation evidence, not scientific validation.

## Open research questions

1. Which SOE/GFE operations are needed by the first ANA task, and which can be consumed through stable upstream interfaces?
2. What HLG relational representation and operations are mature enough to define an adapter contract?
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
- Decision: HLG code is not reusable absent a licence/permission; its evidence and design lessons remain attributable research inputs.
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


## ANA-0.4 negative-feedback foundations extension — 2026-12-02

- Work branch: research/ana-04-negative-feedback-foundations, parented from research/ana-0-4-numerical-core at 679823e076aa81ff117c4f6067c92b43b81d0898.
- Protocol: research/ANA_0_4_NEGATIVE_FEEDBACK_FOUNDATIONS_PROTOCOL.md, ANA-04-NF-v0.1.
- Scope deliberately prioritises negative-feedback memory; input-driven coupling is excluded from the new campaign.
- Added an ANA-native C++17 positive-SOE fitting reference and deterministic synthetic test. The fitter recomputes training/validation errors from the returned post-pruning parameters; it does not claim a universal approximation guarantee.
- Added a three-level directed/non-normal linear coupling campaign with independent RK4 timestep-refinement reference, constant coupling sweep, and deterministic time-varying coupling stress. It records peak/final amplification and finite status without clipping/reset.
- These new jobs are pending CI execution and artifact inspection. They are exploratory/implementation evidence only. M-001 remains open; M-002 remains partial; M-005 remains partial; M-006 remains blocked. ANA-0.4 remains IN_PROGRESS, ANA-0.5 remains BLOCKED pending reassessment, and ANA-E1 remains NOT_AUTHORISED.


### ANA-0.4 negative-feedback foundations — final integrated result — 2026-12-02

- Branch: research/ana-04-negative-feedback-foundations, stacked on research/ana-0-4-numerical-core.
- Protocol: research/ANA_0_4_NEGATIVE_FEEDBACK_FOUNDATIONS_PROTOCOL.md.
- Final integrated run #80 (46797243803), commit 210d4708fc6c18f3888b00a7f45b531feead4ada: all 12 independent jobs SUCCESS.
- Corrected positive-SOE fitter: monotone accelerated projected gradient, KKT stopping; 8,204 iterations on the synthetic target; post-pruning train RMSE 1.1306e-4 and held-out validation RMSE 1.1527e-4.
- Three-level negative-feedback Euler refinement ratios 1.9880 and 1.9940 against RK4.
- Directed/non-normal three-level discrete map first spectral crossing alpha=1.06518772 through a complex pair. At alpha=1.05, rho<1 but finite-horizon basis amplification was 1.1544.
- The +1 crossing at alpha=1.4666667 is not the first stability boundary. The selected switched schedule's finite-horizon results do not establish arbitrary switched stability.
- M-002 and M-005 remain PARTIALLY_CLOSED; M-001 remains OPEN; M-006 remains BLOCKED. ANA-0.4 IN_PROGRESS. ANA-0.5 entry is pending explicit reassessment; ANA-E1 NOT_AUTHORISED.


### ANA-0.4 engineering disposition and progression decision — 2026-12-02

- Decision: do not hold engineering progression until every scientific question is closed. Accept the negative-feedback memory reference as a bounded engineering baseline for its tested equations/configurations, subject to explicit guardrails and change-triggered revalidation.
- Engineering progression on the ANA-0.5 track is authorised within scope: deterministic learning-disabled structured execution, C++-native integration/interface work, component influence and ablation checks, and task-facing engineering requirements. This is not a universal stability, retention, accuracy, or generalisation claim.
- Preserve both memory modes and established negative-feedback update order; require finite non-negative SOE weights and finite positive rates; prohibit silent clipping/reset and convolution-based CM renormalisation.
- Keep h*gamma_max<=0.1 and T_ref=5/gamma_min provisional. The three-level first discrete crossing near alpha=1.06518772 is configuration-specific; engineering settings must retain margin and each changed coupling configuration requires its own parity/stability checks.
- M-001 remains OPEN; M-002 remains PARTIALLY_CLOSED and includes a fitter restart/objective-history audit; M-004 remains PARTIALLY_CLOSED; M-005 remains PARTIALLY_CLOSED; M-006 remains BLOCKED; M-007/M-008 remain DEFERRED. Task-scale calibration, approximation-error budgeting, general switched/nonlinear/multilevel stability and integrated resource/accuracy evidence remain explicit research boundaries.
- ANA-0.5 is no longer blocked solely by the existence of these open research questions; it may proceed as a bounded engineering track with feature-level gates. ANA-E1 remains NOT_AUTHORISED. See ANA_0_4_EVIDENCE_CONSOLIDATION.md, section “Engineering disposition and forward decision”.



---

## ANA-0.5 authoritative progression record — 2026-12-02

### ANA-0.4 engineering disposition

The former register status "ANA-0.5 BLOCKED ON ANA-0.4" is superseded by the inspected engineering disposition on the ANA-0.5 working branch. ANA-0.5 is authorised as a bounded engineering track. This does not close M-001, M-002, M-004, M-005 or M-006 globally and does not authorise confirmatory task experiments. Preserve the scoped negative-feedback baseline and its change-triggered guardrails.

### Neural processing decision

Adopt a small residual MLP as the first concrete neural processor behind an architecture-independent NeuralProcessor interface. Use explicit dimensions and deterministic fixed parameters. No training, optimiser, parameter update or online adaptation is enabled in ANA-0.5. GRU/LSTM, GNN, Transformer and neural state-space models are later comparator candidates, not defaults.

### HLG reuse authorisation

HLG PR #67, which adds the repository-level GNU GPL-3.0 licence, was merged on 2026-11-30 (merge commit 2e484b162e00ca2d99a9352093c69ddcd136f5f3). HLG repository metadata and root LICENSE now report GPL-3.0. ANA also declares GPL-3.0. HLG-derived code reuse is authorised within GPL-3.0 obligations, subject to checking provenance/rights of individual contributions and retaining copyright/licence notices. Initial ANA integration is narrow and C++-native: typed relation events, schema-governed composition, append-only revisions, provenance and lineage. Python experiment tooling and unreviewed branch-only capabilities are not imported.

### Initial implementation evidence

Branch research/ana-0-5-integrated-architecture contains the SOE fitter and negative-feedback foundations work and records the 12-job ANA-0.4 integrated run #80 (46797243803) as successful. Branch research/ana-0-5-contracts-runtime begins the relational and residual-MLP interface implementation. These are engineering implementation/diagnostic evidence only; no ANA-1 task accuracy or ANA-E1 result is claimed.

### Progression gate

ANA-0.6 remains NOT_STARTED until the full ANA-0.5 entry gate is satisfied at a single identifiable commit. E1 remains NOT_AUTHORISED.


### ANA-0.5 reconciliation and implementation increment — 2026-12-02

- CI-01 run 46891758538 completed SUCCESS: C++17 configure, all-target build and current regression suite. CI-03 and CI-04 also SUCCESS on head f09b8dc43cc9a179a4241a14de26a32fb9eee649.
- Upstream vector-memory source audited at Aberconics Framework commit 48228f8c326c0e8546855eb898d374453d705b77 (code/c++ core/include/gfe/gfe_digital_memory.hpp and code/c++ core/src/gfe_digital_memory.cpp). ANA's ana_memory is an independently maintained C++17 implementation of the same discrete vector update structure with ANA-specific non-negative-weight validation. WP-02 wraps this ANA-owned implementation; no upstream library is linked or vendored.
- Initial WP-01/WP-02/WP-05 code adds shared identity/clock validation, a temporal adapter with capture/restore and provisional dt*gamma_max<=0.1 guardrail, and a learning-disabled read-only orchestrator. Its first relational-to-neural context is a bounded numeric summary (retrieval count and active fact count), not a semantic embedding of fact contents.
- Reference cycle visibility: relational queries see the committed pre-cycle store; the current cycle performs no fact writes. Temporal state is rolled back if downstream neural inference fails. Cross-store atomic writes remain out of scope until designed and tested.
- Implementation commit e47c5fc44d1fb15b7ebe889e483708afd853f76e is not accepted until its CI passes. No WP completion or ANA-0.6 entry is claimed.


### ANA-0.5 integrated implementation and acceptance checkpoint — 2026-12-02

- Active branch `research/ana-0-5-contracts-runtime`; acceptance commit `15869919a08a191995b0097ed9e7a492bb3d8f29`.
- Integrated CI run `46900853301`: CI-01 through CI-09 all SUCCESS at this commit.
- CI-01: complete C++17 build and full current regression suite.
- CI-02: SOE adapter parity/restore regression across input-driven and negative-feedback modes.
- CI-03: relational contracts, now using build-mode-independent checks. The sanitizer campaign exposed and corrected immutable supersession visibility: deactivating a replacement no longer resurrects its predecessor.
- CI-04: frozen residual-MLP contract tests.
- CI-05: checkpoint/restore and deterministic continuation/replay test.
- CI-06: integrated learning-disabled runtime and rollback test.
- CI-07: all seven subsystem configurations plus temporal/relational influence probes and state-isolation checks.
- CI-08: resource CSV uploaded for D={1,4,16}, C={1,2,4}, 20,000 steps per configuration. Measurements are CI-runner diagnostics, not general hardware-performance claims.
- CI-09: targeted ASan/UBSan tests passed; CMake install/package smoke and licence/notice presence checks passed. This is not an exhaustive legal/provenance review.

WP-01/WP-02/WP-05 remain initial implementation increments pending full acceptance review. WP-06 checkpoint/replay core passes, but complete per-cycle trace coverage and cross-toolchain stable hashing are still open. WP-03 full relational acceptance, WP-08 source provenance/exact HLG source pin, and the remaining WP-specific acceptance evidence are open. ANA-0.6 remains NOT_STARTED; E1 remains NOT_AUTHORISED.


## ANA-0.5 final integrated checkpoint — 2026-12-02

- PR #7 remains open and draft on `research/ana-0-5-contracts-runtime`; current implementation commit: `18f26c856df9ccc15b5bf7762a0ff33ffef781ab`.
- Push acceptance run #67 (`46911413033`) and PR acceptance run #68 (`46911429699`) completed CI-01 through CI-09 successfully on that commit.
- CI evidence artifacts now include build environment and CTest logs, SOE state diagnostics/fingerprints, relational report and fixture, neural inputs/outputs and parameter version, successful/conflict/failed checkpoint JSON plus hash, integrated runtime traces, seven-condition ablation, D/C and relational-count resource measurements, and install/dependency manifests with sanitizer test log.
- The bounded WP-01 through WP-08 acceptance scope is recorded in the table above. Deferred research extensions are not silently promoted to completed work: full HLG leptograph M0–M2 operators, semantic relational encoding, relational write transactions, portable JSON checkpoint import, cross-toolchain hash guarantees and task-level accuracy/learning campaigns remain future work.
- ANA-0.6 is **ready for an entry-gate review**, not automatically started. The first 0.6 work should focus on experiment harness/artifact replay and dataset/task interfaces; no learning or task-accuracy claim follows from ANA-0.5 CI.


## ANA-0.5 final freeze and artifact audit — 2026-12-02

**Authoritative commit:** `5407add28817f26403fae0b5b4c82f8fd9dc7e3f`  
**Branch / review:** `research/ana-0-5-contracts-runtime`, PR #7  
**CI:** push run #69 (`46912231021`) and PR run #70 (`46912248886`) both completed with CI-01–CI-09 successful. PR workflow run #120 (`46912248864`) also succeeded. Release CTest retained 17/17 passing tests; the scoped CI-09 ASan/UBSan log retained 5/5 passing tests.

The nine artifacts from run #69 were downloaded and inspected. They include the build environment and CTest log; SOE adapter states/fingerprints; relational outcome report and provenance/time fixture; neural input/output/masking report; successful, conflict and failed checkpoint snapshots plus fingerprint; integrated runtime evidence; seven-condition ablation; D/C and relational-count resource measurements; and install/dependency manifest with sanitizer log.

WP-01–WP-08 are PASS within the bounded ANA-0.5 scope. WP-06 specifically passes typed in-memory checkpoint/restore, canonical JSON export, successful/conflict/failed-cycle trace retention, deterministic replay and FNV-1a fingerprint. Portable JSON import/cross-process restore and cross-toolchain hash guarantees are explicitly deferred. FNV-1a is a reproducibility fingerprint, not a cryptographic checksum.

The build manifest records GNU C++ 15.2.0, CMake 4.5.1, Linux x86_64, C++17 and no external linked runtime dependency. It records HLG semantics source pin `2e484b162e00ca2d99a9352093c69ddcd136f5f3` and Aberconics vector-memory source pin `48228f8c326c0e8546855eb898d374453d705b77`.

Resource measurements cover 20,000 SOE steps at D={1,4,16}, C={1,2,4}, and relational counts 10/100/1000. Observed SOE wall time was about 0.63–1.67 ms and relational insert/retrieve about 0.011–0.656 ms on the recorded runner. Payload/RSS caveats remain as stated in the roadmap. No task-accuracy, generalisation, learning-efficacy or large-scale performance claim follows from these measurements or passing CI.

ANA-0.5 is COMPLETE for its bounded engineering acceptance scope. ANA-0.6 is READY FOR FORMAL ENTRY-GATE REVIEW only; it is not started or automatically authorised. ANA-E1 and learning-enabled work remain NOT AUTHORISED pending separate protocol and approval. PR #7 is the review vehicle and remains unmerged until the review/merge action.


---

## ANA-0.5 merged-mainline correction and ANA-0.6 planning baseline — 2026-12-03

**This is the authoritative current-state record and supersedes earlier intermediate entries below/above wherever their branch, PR, gate or status statements conflict.**

### ANA-0.5 final status

- ANA-0.5 PR #7 was squash-merged to `main` at `70723a5332eae4efc3470365c16982237c5469cf` on 2026-12-02.
- The final roadmap/research reconciliation commit `850ebed190559ad70c353dd72cfa788dde49cacf` and implementation were included in the merged mainline.
- Fresh post-documentation push run #71 (`46913435095`) and PR run #72 (`46913460426`) passed CI-01–CI-09; additional PR workflow #121 (`46913460676`) passed.
- The authoritative WP-01–WP-08 bounded acceptance, artifact inventory, metrics caveats and deferred capabilities are in `research/ANA_0_5_INTEGRATION_PLAN.md` sections 8.2–8.3 and the merged implementation. Older records saying PR #7 is open/draft/unmerged or ANA-0.5 is still blocked are historical snapshots only.

### Current architecture freeze

ANA-0.6 retains one flat vector-valued SOE bank. The state vector is (u\in\mathbb{R}^{D}); the trace matrix is (\chi\in\mathbb{R}^{C\times D}). The C exponential channels are parallel timescales within one memory bank, not hierarchy levels. The implementation retains input-driven and negative-feedback modes. No hierarchical vector-memory bank, cross-level coupling, adaptive depth, pruning or growth is implemented or included in 0.6.

The rest of the frozen reference is the ANA-owned bounded typed relational store, frozen residual MLP, learning-disabled/read-only orchestrator and ANA-0.5 checkpoint/replay contract. Relation context supplied to the MLP is a bounded numeric summary, not a semantic encoding of relation contents. No task-level accuracy, learning, prediction, generalisation or efficiency advantage is established.

### ANA-0.6 planning disposition

ANA-0.6 is **PLANNING / DESIGN REVIEW**. Implementation has not started. The accepted planning direction is recorded in:
- `research/ANA_0_6_DEVELOPMENT_PLAN.md`;
- `research/ANA_0_6_SYNTHETIC_TASK_SPEC.md`;
- `docs/DEVELOPMENT_ROADMAP.md`;
- `DECISIONS.md`, decision D-0014.

Proposed work packages are WP-09 runner; WP-10 task/world/dataset contracts and generators; WP-11 named conditions and baseline registry; WP-12 evaluator and per-example evidence; WP-13 portable artifacts/import/replay; WP-14 resource/scaling; WP-15 integrated CI campaigns. Proposed campaigns are CI-10–CI-16. The synthetic families are relational, temporal, revision/contradiction and combined temporal-relational reasoning.

The design requires an embedded C++ runner initially; one common world/evidence model; independently implemented ground truth; task-family generators validated on hand-authored and exhaustive small-world fixtures; world-separated development/validation/test partitions; opaque randomized IDs; matched-world comparisons; and explicit condition-specific information access. C++17/CMake/CPU-first remains the validated implementation baseline; no Python dependency is introduced.

### Gates

- **0.6 entry:** formal review of the merged 0.5 baseline and approval of the 0.6 interface/acceptance design. This documentation update does not itself start implementation.
- **0.6 exit:** WP-09–WP-15 and CI-10–CI-16 pass; all four synthetic families have validated generators/oracles/witnesses; matched-input and split-isolation checks pass; per-example evidence reconstructs metrics; portable artifacts replay under a declared compatibility policy; resource artifacts and all ledgers align to one commit.
- **ANA-E1:** remains NOT_AUTHORISED until a separate task protocol, partitions, baselines, metrics, resource ceilings and explicit approval are frozen.
- **Learning-enabled work:** separate research question/protocol and approval required.
- **Hierarchy:** outside ANA-0.6; any later flat-vs-hierarchical comparison requires matched total trace capacity and compute, explicit cross-level influence measures and stability checks.

No scientific capability claim is promoted by this planning record.


## ANA-0.6 design freeze and implementation start — 2026-12-03

- Accepted decisions: `research/ANA_0_6_DESIGN_DECISIONS.md` resolves the world/evidence schema, answer states, matched neural input, initial partitions, artifact integrity/replay, CI/resource split, fixture format and JSONL output.
- Semantic-aware neural input is the only neural pathway: fixed semantic projection + typed relation sidecar + unchanged numerical observation/temporal feature vector. No count-only neural variant or comparison. PR #9 merged at `41c77fd3922aaf107fb2ce2f4fc8f6809c7f7a8d`.
- Initial partition: 32/16/16 world-level development/validation/held-out allocation for infrastructure validation only; no ANA-E1 power claim.
- Answer statuses: resolved, no_match, insufficient_evidence, ambiguous, conflict. Open/closed-world policy is declared per task.
- Artifact contract: versioned JSON manifests, append-safe JSONL, SHA-256 integrity; FNV-1a remains a non-cryptographic reproducibility fingerprint. Runtime and evaluator-only records remain separate.
- WP-09 implementation begins on PR #8. Initial deliverable is a C++17 embedded runner lifecycle, validated config, injected interfaces, run manifest and recoverable per-example artifacts. No task capability campaign is authorised.


## ANA-0.6 current implementation evidence — 2026-12-03

This entry supersedes the immediately preceding ANA-0.6 planning-only status and earlier ANA-0.5 semantic-input descriptions where they conflict.

- PR #9 semantic-aware relation pathway is merged to main at `41c77fd3922aaf107fb2ce2f4fc8f6809c7f7a8d`.
- PR #8 design decisions are accepted in `research/ANA_0_6_DESIGN_DECISIONS.md`. The sole neural pathway in ANA-0.6 is semantic-aware: fixed semantic projection + typed relation sidecar + unchanged numeric observation/temporal features. No count-only neural variant or comparison.
- Initial partition allocation is 32/16/16 world-level development/validation/held-out for infrastructure validation only. E1 sample-size/power policy remains open.
- WP-09 first implementation increment is on `docs/ana-0-6-planning-ledger`, head `63955cb77053c18502708446dfe2140f7c8be326`.
- CI-10 run `47147134151` SUCCESS. The runner lifecycle test, deterministic repeat records, partial-output failure handling and standalone smoke passed. Artifact `15746811899` is retained with SHA-256 `8f5e752c6daa2d44488b6f8af06b64c4ecad5cb19be7873ffa17f5cf3ac82d94`.
- WP-09 remains in progress pending complete regression/sanitizer/package validation and remaining lifecycle acceptance. This CI result validates the runner smoke fixture only; it is not task capability evidence.


## ANA-0.6 WP-09 validation checkpoint — 2026-12-03

- C++ code-validation commit: `03abd09c51bf713ea98dcc23f2e7df6814415e80`.
- CI-10 `47148033112` SUCCESS. Runner lifecycle/reproducibility/failure tests and standalone smoke passed. Artifact `15748820653`, SHA-256 `c01d785539098ed6313d9e7756106aae2142bc0adeb490e488f9975f442f7d65`.
- Full existing ANA-0.5 CI workflow `47148033277` SUCCESS: CI-01–CI-09 plus semantic relational encoding/projection evidence all passed. CI-01 complete build/CTest passed; CI-09 ASan/UBSan included the runner lifecycle test and package install verified the public runner header/library.
- WP-09 first increment is validated; WP-09 is not complete. CI-11–CI-16, automatic environment metadata, external config loading/schema validation, interruption recovery and broader resource accounting remain to be implemented.
- PR #8 remains draft/open. ANA-E1, learning-enabled processing and hierarchical SOE remain separately gated.


## ANA-0.6 WP-09 accepted and closed — 2026-12-03

- Validation commit: `2b3fc4c378940ad8eac1e362b48a54cca99d2a11` on PR #8; branch remains open/draft and unmerged.
- WP-09 lifecycle/reproducibility acceptance passed. CI-10 run `47157017598` SUCCESS; artifact `15750614012`, SHA-256 `569bf423e15212c91770ccad155e865698c03f9361088fb8616002d25fd93afa`. Inspected run manifest and separated prediction/evaluation JSONL streams.
- ANA-0.5 regression run `47157017419` SUCCESS: CI-01–CI-09 plus semantic encoding/projection campaign passed. CI-09 sanitizer, install/package and licence audit passed. Install artifact `15752640347`, SHA-256 `0be385b54dc063ca6ecd6e231356e0ad170a441e1ae62c92ee4edc65971a8719`; public runner header and static library are present.
- WP-09 includes strict JSON config loading/validation, deterministic config fingerprint checks, source/build metadata capture, cooperative interruption/no-resume policy, failure injection and wall/CPU/RSS resource fields. RSS is process-lifetime peak; use fresh processes for comparable condition peaks.
- WP-09 is **closed/accepted**. Begin WP-10 shared world/task/dataset contracts. This closes infrastructure only; it does not establish task capability or authorise ANA-E1, neural learning, hierarchical SOE or projector optimisation.


## ANA-0.6 WP-10-A world model accepted — 2026-12-03

- Independent C++17 `ana_world` library implements the WP-10-A shared typed world records and validation/fingerprint contract. It does not depend on ANA runtime libraries or alter the existing relation Store contract.
- CI-11 run `47159557742` SUCCESS; world model build and tests passed. Full CI-01–CI-09 regression run `47160156415` SUCCESS; CI-01 complete build/CTest and CI-09 ASan/UBSan/package/license checks passed. The sanitizer log includes `ANA_World_Model_Contracts`; install artifact `15753321180` (SHA-256 `b96d328f941de9d92d6d0e0c3dda89ad5d3334e664f6aa15bc9c7294661bc802`) contains the public header and static library.
- WP-10-A is **accepted/complete**. WP-10-B is next: separate task input from evaluator-only ground truth, define permitted-evidence packets and world-level partition manifests. F1–F4 generators and independent oracle tests remain outstanding.


## ANA-0.6 implementation and progression checkpoint — 2026-12-03

- Current implementation/review vehicle: PR #8, branch `docs/ana-0-6-planning-ledger`; WP-10-B acceptance validation commit: `3d140fe84b7b871ce7104c0f3c174e54f39560ba`.
- ANA-0.5 is complete and merged to main at `70723a5332eae4efc3470365c16982237c5469cf`. ANA-0.6 remains flat-SOE, semantic-aware, fixed-neural-parameter and learning-disabled. No hierarchy, neural training or external benchmark campaign is brought into 0.6.
- WP-09 is accepted with CI-10 and regression/sanitizer/package evidence. WP-10-A is accepted with the independent C++17 world model and CI-11 world-model contract evidence.
- WP-10-B is **accepted** on validation commit `3d140fe84b7b871ce7104c0f3c174e54f39560ba`: task-contract CI-11 run `47179858998` SUCCESS; shared world model run `47179858921` SUCCESS; WP-09 runner CI-10 run `47179859026` SUCCESS; full CI-01–CI-09 regression run `47179858879` SUCCESS, including complete C++17 build/CTest, sanitizers, install/package and licence checks. Install manifest artifact `15762478028`, SHA-256 `975a915346da27cb24cb12c79d0247650679820e43960df11d44ef367d29ad4c`.
- WP-10-B runtime TaskInstance/EvidencePacket excludes GroundTruth, split membership, generator state and canonical hidden-world fingerprints. Evaluator-side DatasetManifest retains canonical world fingerprints and split membership. Evidence allow-lists govern facts, events, eligible revisions and entity closure; supersession pointers to non-visible predecessors are redacted. The five serialized answer states are `resolved`, `no_match`, `insufficient_evidence`, `ambiguous` and `conflict`; `no_match` requires a closed-world policy. Tests cover hidden-world noninterference, packet tampering, revision visibility, answer-state constraints and partition isolation.
- Developmental principle: each task must establish the strongest valid learning-disabled SOE/HLG result before neural learning is credited. A task is a potential cumulative experience, not merely a disposable benchmark sample. Prediction precedes feedback; updates follow evaluation; evaluator-only truth remains inaccessible to the learner.
- ANA-0.7 is planned for SOE historical-tail retrieval, HLG selected-evidence/context/trajectory integration, experience lifecycle, selective online learning, developmental checkpointing, sequential synthetic curriculum and resource governance. It is gated on 0.6 exit plus a separately approved learning/retention protocol.
- ANA-0.8 is planned for external datasets and transfer/generalisation. It is gated on reproducible 0.7 cumulative-retention evidence and per-dataset licence, provenance, split, contamination, baseline and resource review.
- These roadmap entries do not authorise ANA-E1, online learning or external benchmark use. Each requires its own explicit protocol and approval.
- WP-10-C is now the active next increment: implement deterministic F1 relational, F2 temporal and F3 revision generators, validate them against hand-authored and exhaustive small-world oracle fixtures, and preserve world-level split isolation. F4 remains gated on F1–F3 acceptance.

 
## WP-10-C implementation checkpoint — 2026-12-03

Implementation commit `ae983cf032b383df2680747fde558da29e5cc1e3` adds the C++17 F1 relational, F2 temporal and F3 revision generators and independent reference routines. F3 covers replace, correct, retract and reinstate scenarios; retraction is a closed-world no-match task. Tests include deterministic 256-seed sweeps per family, exhaustive 64-world F1 graph subsets, 24 F2 interval-boundary combinations, revision chains of depths 1–4, witness checks and world-level split isolation. Dedicated CI-11 generator run `47183523688` is pending; this is an implementation checkpoint, not acceptance. F4 remains gated.


## WP-10-C bounded generator/oracle acceptance — 2026-12-03

Implementation/test commit `4bc33ce41bf4734e78c8ca67ad1ba3019b587627` passed dedicated F1–F3 generator CI-11 run `47183963231` and full CI-01–CI-09 regression run `47183963119`. WP-09 CI-10 `47183963164`, WP-10-A world-model CI-11 `47183963168` and WP-10-B task-contract CI-11 `47183963644` also passed on the same commit. The bounded test suite covers 256 deterministic seeds per family, all four F3 revision operations, exhaustive 64-world F1 graphs, 24 F2 interval-boundary cases, F3 revision chains of depths 1–4, semantic witness correctness and three-way world-level split isolation. Install manifest artifact `15763607585` is retained.

WP-10-C is accepted for this bounded generator/oracle contract scope. Broader task-family coverage remains open: F1 distractors/multiple paths/ambiguity/no-result; F2 event ordering, out-of-order observation, overlaps and gaps; F3 multi-source unresolved conflict, late arrivals and richer historical tracing. F4 remains gated on that coverage and its fixtures. No task capability, generalisation or scientific-superiority claim follows from these infrastructure tests.


## ANA-0.6 WP-11/WP-12/WP-13 integrated implementation checkpoint — 2026-12-03

The first combined protocol increment is implemented on feature branch `ana-0.6/wp-11-13-integrated-protocol`. See [ANA-0.6 Integrated Protocol Layer](ANA_0_6_PROTOCOL_LAYER.md) for contracts and limitations.

- WP-11: seven named no-learning conditions, explicit applicability and matched input/evidence/budget checks.
- WP-12: independent answer/status and alternative-witness evaluator, per-example evidence and denominator-correct aggregates.
- WP-13: canonical JSON run-artifact envelope, SHA-256 integrity, replay identity and separate-process import test.

Dedicated CI-13/14/15 run 47189892277 passed on commit 6285fc385abd40d8492b224c816059ea2a40cebf; full ANA-0.5 CI-01–CI-09 run 47189892525 and ANA-0.4 numerical validation run 47189892596 also passed. Portable artifact 15766887235 was retained. The current increment does not yet implement all WP-12 family-specific metrics or WP-13 typed dataset/task import and runtime checkpoint restore; these remain explicit gates, not silently waived.


## ANA-0.6 final protocol implementation checkpoint — 2026-12-03

- Active continuation branch: ana-0.6/wp-11-12-13-final-contracts.
- WP-11 implementation closes exact registry membership, metadata matching, matched-input enforcement and full-registry completion.
- WP-12 implementation closes F1–F4 family metrics, half-open temporal validation, revision evidence validation, ambiguity/conflict classification, timeout/missing-output accounting, paired per-world uncertainty and component diagnostics with reconstructable denominators.
- WP-13 implementation closes typed DatasetManifest/TaskInstance/EvidencePacket/GroundTruth JSON import/export, schema-v2 typed run-artifact payloads, v1 artifact migration, versioned checkpoint import and actual orchestrator checkpoint restore including last trace.
- Focused C++ tests were added for each of these contracts. No CI was run on the final implementation increment; earlier protocol CI results remain historical and do not validate these changes.
- Status is implementation-complete, CI-pending. WP-11/12/13 cannot be accepted until dedicated CI-13/14/15 and full applicable regression/sanitizer/package/licence campaigns pass on one frozen commit.
- ANA-0.7 remains entry-gated; ANA-E1 remains not authorised.


## ANA-0.6 final protocol acceptance — 2026-12-03

- Validated code head: f8813ac50a1b20afa220fdc39b862439170ccb8e; PR merge-test commit ea95589fc0abe3cc070383742ceff880e75baced.
- WP-11/WP-12/WP-13 accepted after dedicated integrated protocol run 47199896112 SUCCESS; retained artifact 15770404978, SHA-256 06a4805ac1efa7890c681efbbc9777fe247fb1643a5965dd722979479c3a325e.
- Full ANA-0.5 CI-01–CI-09 regression run 47199892859 SUCCESS across all ten jobs, including full C++17 build/CTest, sanitizers, install/package and licence checks.
- WP-09 CI-10 run 47199892954 SUCCESS. WP-10 shared-world, task/evidence, F1–F3 and F4 campaigns 47199892858, 47199892912, 47199892971 and 47199893083 all SUCCESS. ANA-0.4 numerical validation run 47199893055 SUCCESS across twelve jobs.
- No capability experiment is authorised by these engineering campaigns. WP-14, WP-15 and ANA-0.6 overall exit remain open.


## ANA-0.6 WP-14/WP-15 coordinated implementation — 2026-12-03

- PR #10 merged into main at 670da3054e1fd82b5ab041a7953293a48b3aeb56; WP-11/12/13 are accepted at the bounded scopes and exact evidence recorded in the merged PR.
- Continuation branch: ana-0.6/wp-14-15-resource-ci-exit, based directly on the merged main commit.
- Added C++17 per-family/per-condition resource harness and ANA-06-RESOURCE-v1 protocol; existing runner timing and resource probe are reused.
- Added CI-12 independent ground-truth/oracle campaign and CI-16 isolated family/condition resource matrix. CI-10/11 and integrated CI-13/14/15 remain the existing workflows.
- The C++17 resource harness now checks every adjacent relation composition along the selected path depth and adds a nine-cell temporal grid crossing 12/50/100 steps with timesteps 0.001/0.005/0.01. A push that changes `.github/workflows/ana-06-resource-campaign.yml` on the reserved exit branch executes the full CI-16 sweep; ordinary PR runs retain the small smoke profile and manual `workflow_dispatch` remains available.
- Final validation head `cf6a83fbeac35a4094efe77445f84b1cf422873b`: CI-16 run `47214857529` SUCCESS across F1–F4; CI-01/09 run `47214870087` SUCCESS; CI-12 run `47214869625` SUCCESS; integrated CI-13/14/15 run `47214869632` SUCCESS. Full C++17 build/CTest, sanitizer, package/install, dependency/licence and integrated protocol checks passed.
- The four CI-16 artifacts (`15777288945`, `15777792802`, `15777362755`, `15778062647`) contain 924 well-formed CSV records: 463 measured and 461 explicit non-applicability records. Each family has 231 records. The coverage consists of eleven one-factor axes, the composite profile and nine temporal-grid combinations; no missing or malformed CSV rows were found.
- Diagnostic scope remains bounded: process high-water RSS is not a per-subsystem allocation; persistent-state bytes are estimates. No external architecture baselines, energy measurements or multi-process throughput were included. These measurements establish resource instrumentation coverage, not efficiency superiority.
- ANA-0.6 is complete within the frozen C++17, CPU-first, flat-SOE, semantic-aware fixed-neural, learning-disabled scope. No ANA-0.7, ANA-E1, hierarchy, adaptive learning, pruning/growth or external-dataset authorisation follows from this work.


## ANA-0.6 final engineering acceptance — 2026-12-03

- **Accepted validation head:** `cf6a83fbeac35a4094efe77445f84b1cf422873b` on `ana-0.6/wp-14-15-resource-ci-exit`; PR #11 remains open and unmerged pending user review.
- **WP-14 / CI-16:** run `47214857529` SUCCESS, four family matrix jobs. Retained artifacts: F1 `15777288945` (SHA-256 `bdf3eaebf2bd454fac9f80af65e88788363070ebebd856184a3f7627b1ff7eef`); F2 `15777792802` (`d1375b852d045aa5d5cf0151ad226d733793fa60092a87e23e5f51f6dda8532f`); F3 `15777362755` (`ebe892509b204a00684c64c89fe95300bb2e57b63f87c058ccd9ac6bf23bcf40`); F4 `15778062647` (`77e2ef30fb8b2d5c0ff69407cbb8e75dbdcc93495b5854751370f439456021d7`).
- The four artifacts contain 231 per-cell CSV records each (924 total), exactly 32 columns per row: 463 measured and 461 explicit not-applicable. Every family includes eleven one-factor axes at small/full levels, the two-level composite profile and nine temporal-grid levels; all expected cells are present and the CSV audit found no malformed rows.
- The independent temporal grid crosses sequence lengths 12, 50 and 100 with SOE timestep 0.001, 0.005 and 0.01. Reported horizons range from 0.012 s to 1.0 s. Path-depth full cells use depth-six chains and validate five adjacent composition pairs.
- Same-head supporting campaigns: CI-01/09 run `47214870087` SUCCESS; CI-12 run `47214869625` SUCCESS; integrated CI-13/14/15 run `47214869632` SUCCESS. CI-10/11 WP-09/WP-10 acceptance is carried forward from the earlier unchanged implementation campaigns and re-covered by full current-head C++ build/CTest plus independent generator/oracle validation.
- Environment: Ubuntu x86_64, kernel 7.0.0-1020-azure, CMake 4.5.1, GCC 15.2.0. RSS and persistent-state figures retain distinct semantics; no external baselines, energy or multi-process-throughput claims are made.
- **Disposition:** ANA-0.6 engineering infrastructure is complete within the frozen learning-disabled scope. ANA-E1 and ANA-0.7 remain separately gated; 0.6 completion does not demonstrate task capability, learning benefit, prediction, generalisation or architecture efficiency superiority.


## Current mainline reconciliation — 2026-12-04

This note supersedes earlier in-progress and pre-merge snapshots retained below for historical lineage.

- ANA-0.6 WP-09–WP-15 is accepted within its bounded engineering scope. PR #11 is merged to `main` at `4386becf7319a23f0de3ca58aad8ee7196abfaa7`. Earlier statements that PR #11 was open/unmerged are historical, not current status.
- The four bounded synthetic task families F1–F4 and generator/oracle contracts are accepted as experimental infrastructure. This does not establish ANA task capability.
- ANA-0.7 remains planned and entry-gated. [The experience-preservation and checkpoint policy](ANA_0_7_EXPERIENCE_PRESERVATION_AND_CHECKPOINT_POLICY.md) is a proposed design contract only; it does not mean experience persistence, developmental checkpointing or online learning has been implemented or approved.
- The next decision is explicit review/approval of that policy and a separate frozen ANA-0.7 experiment protocol. No implementation, ANA-E1, external benchmark use or scientific capability claim is authorised by this documentation update.


## ANA-0.7 staged engineering status — 2026-12-07

The preceding 2026-12-04 disposition bullets are historical and are superseded by this later staged-engineering checkpoint.

- WP-18A core experience lifecycle: accepted engineering implementation; prediction-before-feedback, learner/audit separation and append-only SHA-256 journal are recorded in the merged WP-18A branch history and evidence ledger.
- WP-16 SOE historical retrieval: engineering exit accepted with explicit limits in `research/ANA_0_7_WP_16_EXIT_REVIEW.md`.
- WP-17A evidence/assertion/revision graph: `IMPLEMENTATION_PASS`; exact CI run/artifact recorded in the branch evidence ledger and WP-17A implementation record.
- WP-17B context/trajectory derivation: `IMPLEMENTATION_PASS`; exact CI run/artifact recorded in the branch evidence ledger and WP-17B implementation record.
- WP-18B: `IMPLEMENTATION_PASS`; exit accepted with recorded limitations. Tested commit `170d5832128703014626b2a3da26fe111fd45bda`, CI run [47872409190](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47872409190), CTest 33/33, artifact `16084116529` (SHA-256 `5cb10a6c5d050c152f237ea79037b216306ee2561b1773e7c273255a16a90d2d`). Records: `research/ANA_0_7_WP_18B_IMPLEMENTATION_RECORD.md` and `research/ANA_0_7_WP_18B_EXIT_REVIEW.md`. PR #15 is merged; the WP-18B exit evidence remains tied to the tested commit and recorded CI artifact.

The 0.7 engineering sequence does not authorise neural parameter updates, optimiser training, developmental checkpoint activation, external dataset adoption or scientific claim promotion. The proposed experience-preservation/checkpoint policy remains proposed for learning/checkpoint scope.


## ANA-0.7 WP-19A learning-entry protocol design — 2026-12-09

- **Protocol:** [ANA-0.7 WP-19A Learning-Entry Protocol Design](ANA_0_7_WP_19A_LEARNING_ENTRY_PROTOCOL.md), `ANA-07-WP19A-DESIGN-01`, version 0.1.
- **Disposition:** ACCEPTED DESIGN BASELINE under D-0019 for WP-20 engineering input. It defines the encounter learning unit, feedback and evaluator-only boundaries, fail-closed eligibility, reproducible batch manifests, candidate evaluation/rejection and dependencies on WP-20 and WP-21. WP-19A remains subject to the pre-WP-19B cross-check specified by WP-21.
- **Not authorised:** WP-19A does not implement a learner, execute training, update neural parameters/optimiser state, activate checkpoints, adopt external datasets or promote scientific claims. ANA-0.6 remains the frozen learning-disabled baseline.
- **Required order:** WP-19A protocol review → WP-20 checkpoint integrity/restore/fork/rollback → WP-21 curriculum/retention test readiness → separate explicit learning-entry decision → WP-19B bounded batch learner. WP-22 resource governance applies throughout.


## ANA-0.7 D-0019 — WP-19A design acceptance and WP-20 continuation — 2026-12-09

- **Decision:** D-0019 accepts ANA-07-WP19A-DESIGN-01 v0.1 as the frozen protocol-design input for WP-20 engineering on PR #17.
- **Boundary:** this is not approval of ANA-07-EXP-PRES-01 as a whole and does not authorise WP-19B, training, optimiser updates, production checkpoint activation, external datasets or scientific claim promotion. ANA-0.6 remains frozen and learning-disabled.
- **WP-20 bounded implementation:** immutable SHA-256 manifest/payload store, strict manifest parsing, payload verification, fork lineage, unavailable-section rejection, fixed neural parameter snapshot/factory, runtime capture/restore, explicit active pointer and ancestor rollback.
- **Exact evidence:** tested commit c3b9fba89cb330f149a9e1582de166d3a83de5ac; CI run 48282484230 SUCCESS; C++17 Release configure/build and complete CTest 34/34 PASS; artifact 16273276764, SHA-256 90ff586760922b92a02eca60215f8f3c750b883167ce89a55d54c59f915e3325.
- **Disposition:** WP-20 checkpoint store/API sub-scope passes its bounded test suite; WP-20 overall exit is NOT PASSED. Production HLG context/trajectory payloads are in-memory, journal/tail closure and clean-process baseline restore remain open, and activation decision IDs are trusted caller references rather than authenticated governance records. WP-21 does not begin until WP-20 overall exit is accepted. WP-19B remains separately gated.


## ANA-0.7 WP-20 continuation — HLG derived-record codec — 2026-12-09

- **Added:** versioned binary serialization/parser for WP-17 context records, trajectory records and correction invalidations; restore into a fresh ContextLedger validates the same world identity and lineage.
- **Exact tested commit:** 27b484f1b02e1062b0c0cdb90fb99160a7e78964.
- **CI:** run 48284139185 SUCCESS; C++17 Release build and complete CTest 34/34 PASS.
- **Artifact:** 16271429780, SHA-256 237121194aac5d16aab5c97a8fe3f9c6300b465f96d842c3945db98bd7fbbbbd.
- **Limit:** underlying SyntheticWorld/EvidenceGraph and trusted access-class/observation-sequence maps are not included in the codec. Their clean-process reconstruction remains required. WP-20 overall exit remains open; WP-21 remains gated behind it.


### WP-20 HLG complete-bundle clean-process validation — 2026-12-09

- HLG checkpoint bundle v2 includes source SyntheticWorld, trusted access-class assignments, observation-sequence map, WP-17 contexts, trajectories and correction invalidations.
- A separate process reconstructs the source EvidenceGraph and rehydrates a fresh ContextLedger from the persisted bundle.
- Tested commit: e0d2916b43cbecf0e6f8ab1357b7c6dc79fe6245.
- CI: run 48407044995 SUCCESS; C++17 Release; complete CTest 34/34 PASS.
- Artifact: 16336715197, SHA-256 93543897acd8336acc5dec0c7b8b7b54344dc5ce995c269d81d56cdf8bb31fc8.
- Scope: HLG source-graph serialization/rehydration sub-gate passed for the exercised fixture. WP-20 overall exit remains open.


### WP-20 WP-16/WP-18 checkpoint lineage validation — 2026-12-09

- **Tested commit:** 949321c18dec6c6e492db4458c1db3ef4b766345.
- **CI:** run 48408483369 SUCCESS; C++17 Release build; complete CTest 34/34 PASS.
- **Artifact:** 16337250919; SHA-256 6996739606cf7580319e958f90f766a6e7fb47ae4586036fb5c075e34f1934d8.
- **WP-16:** exact retrieval receipt, tail manifest and history-index journal digest bound into checkpoint; clean process reopened HistoryIndex/SnapshotStore and resolved selected SOE snapshot.
- **WP-18:** exact WP-18A/WP-18B journal bytes and SHA-256 values bound into checkpoint; clean process restored and chain-verified both journals. Test follows WP-18B commit/review before WP-18A overall eligibility review.
- **Remaining:** checkpoint-aware SOE retention/GC pinning; WP-18 writable resume and cross-journal atomicity; continuation completeness; actual ANA-0.6 baseline restore; authenticated activation governance; resource evidence. WP-20 overall exit remains open.


### WP-20 checkpoint-aware WP-16 retention — 2026-12-09

- Tested commit: afc50ac0d1aa3bb59e601ba766f1b39d88fcf1ea.
- CI: run 48409272270 SUCCESS; C++17 Release; complete CTest 34/34 PASS.
- Artifact: 16338081434; SHA-256 5b171aa8fec0f02af04599d339bc32be1502d4e3eab09408d925738bb5908fd2.
- Implementation: WP-16 HistoryIndex journals checkpoint pins/releases; pinned records reject tombstones and keep payload digests live for SnapshotStore/HistoryPayloadStore GC. Resource stats report pin count and pinned bytes.
- Validation: pin survives restart; tombstone is rejected; GC preserves payload; explicit retirement decision releases the pin.
- Remaining: WP-16 pin and WP-20 manifest commits are separate journals. Crash-safe ordering is pin-before-manifest; orphan-pin reconciliation remains required. WP-20 overall exit remains open.


## WP-20 baseline restore sub-gate — 2026-12-10

The accepted ANA-0.6 semantic-aware fixed-weight processor and learning-disabled runtime are now exercised by the WP-20 clean-process capture/restore test. The child process reconstructs the processor/runtime, reopens the WP-16 HistoryIndex, verifies parameter identity and restored SOE/orchestrator state, and confirms incompatible restore fails before runtime mutation.

Validation: tested commit `2a102e860457ab528a94befea6db24a48b58d146`; WP-20 CI [48449704246](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449704246) SUCCESS; C++17 Release; complete CTest **34/34 PASS**; artifact [16355884841](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449704246/artifacts/16355884841), SHA-256 `1c992eaf87c16607f8ffe7fbd8b6f1fa33a34c27273667b56c0f704eeadb637`.

Disposition: close the bounded ANA-0.6 clean-process baseline-restore sub-gate. Do not claim cross-version migration or production-wide configuration coverage. WP-20 overall remains open on writable WP-18 journal continuation, production scheduler continuation, compatibility/recovery hardening and bounded resource/governance limitations.


## WP-20 exit review — 2026-12-10

**Status: EXIT NOT MET.** CI at head `987e7c59de12fe02ee72c2d3815a18e372ea4b01` passed all nine PR workflows, but two functional gates remain unimplemented:

1. WP-18A/WP-18B writable restart continuation and mutable projection reconstruction. Both constructors reject non-empty journals; existing typed readers are read-only and do not reconstruct full mutable projections. WP-18A RECEIVED payload omits provenance fields needed for lossless replay; WP-18B bundle/review projections lack restart deserialization.
2. Production scheduler continuation. Current checkpoint scheduler metadata is fixture-authored; no production scheduler/task-provider cursor API consumes it to dispatch the next task after restart.

The WP-18 verification helpers currently buffer complete JSONL files into an `ostringstream`, so verification-only mode does not retain event vectors but is not streaming-memory verification. Prior contrary wording is withdrawn.

The ANA-0.6 baseline-restore sub-gate remains closed for the exercised configuration. Keep PR #17 open and WP-19B gated. See WP-20 protocol section 20 for the full exit review and required acceptance tests.


## WP-20 developmental exit — 2026-12-10

**Status: IMPLEMENTATION PASS within bounded developmental scope.** The two functional continuation gates previously recorded as open are now implemented and tested on code head `6b734e2db96dd441502b81c3459f43e98161e12d`.

- WP-18A schema-v2 journal Resume reconstructs complete lifecycle projections and identity indexes under a single-writer lock. It appends only after a committed and eligibility-reviewed boundary; incomplete encounters fail closed, and schema-v1 journals remain read-only.
- WP-18B Resume reconstructs canonical bundle/review projections and indexes, supports append-after-restart, and recovers a bundle committed before its review.
- The production ExperimentRunner consumes the GeneratedTaskProvider cursor, validates all continuation identities before dispatch, and passes a clean child-process test comparing next-task identity, input fingerprint and deterministic seed with an uninterrupted control.
- WP-20 C++17 Release build and complete CTest: **35/35 PASS**, [CI run 48538088653](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48538088653), artifact [16401322355](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48538088653/artifacts/16401322355).
- WP-18A full regression [48538088688](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48538088688), WP-18B full regression [48538088675](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48538088675), and WP-16 full regression [48538089163](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48538089163) all passed.

The former section titled “WP-20 exit review — EXIT NOT MET” is historical and superseded by this acceptance. Remaining limitations are non-atomic cross-journal commits, manual orphan/temp cleanup, no cross-version migration, unauthenticated caller-supplied activation decision IDs, fresh output directory for resumed scheduler segments, and no production-scale/per-operation peak-memory evidence. ANA-0.6 remains frozen and learning-disabled. No training, optimizer update or production checkpoint activation occurred. WP-19B remains gated behind WP-21 curriculum/retention readiness and separate explicit authorisation.


## ANA-0.7 WP-21 curriculum/retention readiness — 2026-12-10

- **Branch:** `ana-0.7/wp-21-curriculum-readiness`, based on main merge commit `9248bc712a8b119155a95474ab3489b688704ce2`.
- **Protocol:** [ANA-07-WP21-CURRICULUM-01](ANA_0_7_WP_21_SYNTHETIC_DEVELOPMENTAL_CURRICULUM_PROTOCOL.md), version 0.1, design draft.
- **Scope:** deterministic F1–F4 sequence, world-level split/leakage controls, learning-disabled/fixed-weight baselines, delayed retrieval, retention/forgetting, correction, composition/structural-transfer probes, metrics and artifact requirements.
- **Boundary:** readiness and baseline fixtures only; no training, optimiser updates, learning activation, production checkpoint activation or scientific claim promotion.
- **Initial implementation:** `include/ana_curriculum.hpp`, `src/ana_curriculum.cpp`, `tests/developmental_curriculum_tests.cpp`, CMake registration and dedicated WP-21 full-regression workflow. It validates evaluator-side ordered encounters, task/world/evaluator fingerprints, world-level split consistency, exact delayed/post-sequence replay identity and descriptive retention metric arithmetic. A separate fixed-weight runtime fixture executes seven sequential F1/F2/F3/F4/correction/revisit encounters through the accepted learning-disabled orchestrator, checks parameter payload/version immutability and reproduces outputs/final checkpoint across two runs.
- **Known gaps:** current F4 generator uses one canonical motif, so seed variation is not structural transfer; the fixed-weight runtime sequence is a plumbing/stability probe only, not task-level scoring or a complete manifest-driven per-encounter artifact campaign; full WP-18 experience orchestration remains open. WP-21 is not ready to exit.
- **WP-19A cross-check findings:** WP-18's implemented typed eligibility fields are integrity VALID/INVALID/INCOMPLETE and retrieval/learning access ELIGIBLE/DEFERRED/EXCLUDED; REDUNDANT/AMBIGUOUS/CONTRADICTORY are not existing typed WP-18 values. WP-19A v0.1 also needs a precise validation-set pass/fail versus tuning/candidate-selection rule. These are mandatory pre-WP-19B clarifications.
- **Next:** finish implementation and full CI, add structural-composition fixtures and real no-learning runtime/artifact coverage, then complete WP-21 exit review and version the WP-19A cross-check. No learning execution is authorised.

## ANA-0.7 WP-21 / WP-19A cross-check — 2026-12-10

- **Active work:** draft PR #18, branch `ana-0.7/wp-21-curriculum-readiness`.
- **WP-21 protocol:** ANA-07-WP21-CURRICULUM-01 v0.2 (draft). It now requires canonical DatasetManifest binding, structural-transfer coverage, manifest-driven fixed-weight baseline, real WP-18 lifecycle integration, task-level per-encounter artifacts, leakage checks and exact-head full CI before READINESS_PASS.
- **WP-21 implementation additions:** canonical DatasetManifest/world-fingerprint/split validation; canonical JSON ordered manifest; five-axis task-complexity descriptors; exact matched-condition validation; distinct four-hop F4 structural-transfer oracle with a decoy former-parent path and 128-seed tests; matched ANA-0.6 semantic-aware and numeric-only fixed-weight runtime sequences; and a real WP-18A/WP-18B lifecycle journal fixture covering feedback ordering, commit binding, reference review and partial-state rejection.
- **Exact current tested head:** `08c4ca147ee53bf48206b2b0cc87ec8d1226dd92`. WP-21 run [48554133568](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48554133568) passed C++17 Release all-target build and complete CTest **39/39**. All **11/11 applicable PR workflows** passed at the same head. Artifact [16410630037](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48554133568/artifacts/16410630037), SHA-256 `141f205b28ebeaf5a783886dc01ddef81fca8e541b7b8f80c631191e60992722`.
- **Current status:** engineering CI is green at the exact tested head, but WP-21 remains PARTIAL / not READINESS_PASS. Open gaps are task-level answer/evaluator scoring artifacts, a combined manifest-to-WP-18 experience campaign, a blinded structural holdout, broader leakage checks, and production resource/peak-memory evidence.
- **WP-19A cross-check:** v0.2 proposed amendment resolves WP-18 source-axis versus WP-19 selector-disposition semantics; deterministic duplicate/deferred/conflict rules; prediction/feedback event ordering; Development/Validation/HeldOut roles; exact WP-21 encounter-to-WP-18 experience binding; batch-manifest completeness; and the missing read-only historical projection/enumeration API required to select committed WP-18A/WP-18B experiences safely.
- **Decision boundary:** D-0019 remains historical acceptance of WP-19A v0.1 for WP-20 engineering only. Proposed D-0020 would accept v0.2 as a corrected design baseline, not authorise WP-19B training, optimiser execution, candidate activation or confirmatory learning claims. Separate explicit learning-entry authorisation remains mandatory.


## WP-21 exit review — 2026-12-10

- **Review:** [ANA-0.7 WP-21 Exit Review](ANA_0_7_WP_21_EXIT_REVIEW.md), disposition NOT PASSED / PARTIAL IMPLEMENTATION.
- **Evidence:** source/test head `08c4ca147ee53bf48206b2b0cc87ec8d1226dd92`; documentation-only head `9efef2663cb04f0f87f2cae14216d8e603ea9eea`; WP-21 CTest 39/39 and 11/11 applicable PR workflows green.
- **Remaining blockers:** no task-level PredictionData adapter; no combined curriculum-to-experience binding campaign; no WP-18 historical read-only projection enumerator; incomplete adversarial leakage/structural holdout controls; no production resource budgets/per-operation peak RSS.
- **WP-19A:** v0.2/D-0020 remains proposed. It now includes the prediction-adapter boundary and historical projection prerequisite. D-0019 remains the historical acceptance of v0.1 for WP-20 engineering only.
- **Decision boundary:** WP-19B remains blocked. No learning or checkpoint activation is authorised.


## ANA-0.7 WP-21 scoped exit and WP-19B entry — 2026-12-10

- **WP-21 disposition:** PASS — SCOPED PROTOTYPE READINESS under D-0021. The canonical curriculum and world-level split binding, F1-F4 generator/oracle regression baseline, fixed-weight controls, WP-18 lifecycle fixtures, accepted WP-20 checkpoint implementation and exact-head CI are sufficient to start a bounded prototype. This is not confirmatory scientific readiness.
- **WP-21 evidence:** reviewed head 380d30ac6ee3b8f993ea53aec827a42edd3ccd67; run [48555981817](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48555981817), C++17 Release, CTest 39/39 and 11/11 applicable workflows passed; artifact [16409268891](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48555981817/artifacts/16409268891).
- **WP-19A:** v0.3 accepted under D-0021 for the bounded prototype. It retains the v0.2 source-axis, feedback-order, split, duplicate, conflict, provenance and fail-closed rules. For v0.1, verified current-process WP-18 projections/reviews are captured live; durable cross-process historical enumeration is deferred. The task-prediction adapter is the trainable readout itself, not a separate frozen precondition.
- **WP-19B:** protocol ANA-07-WP19B-PROTOTYPE-01 v0.1 accepted for implementation. It permits one deterministic Development-only batch update (max 8 examples, one epoch, one stateless-SGD step, learning rate 0.001, gradient norm <=1.0, parameter delta <=0.001) to an isolated task-output readout over the fixed ANA representation processor. Candidate is a child checkpoint/fork, never activated; ANA-0.6 remains unchanged.
- **Deferred:** full manifest-to-experience campaign, durable historical projection enumeration, broader adversarial leakage tests, blinded structural holdout and production resource/peak-memory budgets. These remain prerequisites for confirmatory or broader claims, not for the bounded first prototype.
- **Next:** implement and test the readout, PredictionData adapter, live eligible-batch capture, checkpoint child lineage and rollback on the same PR #18; run full C++17 Release build, complete CTest and all applicable PR workflows. Do not merge until exact-head acceptance is recorded.


## WP-19B implementation tranche — 2026-12-10

- **Implemented:** `include/ana_learning.hpp`, `src/ana_learning.cpp`, and `tests/wp19b_readout_checkpoint_tests.cpp`.
- **Readout:** deterministic softmax classifier over `NeuralOutput::representation`; output schema is WP-18A `PredictionData`; it binds to the exact frozen base parameter version and does not fabricate witness IDs.
- **Update:** one stateless-SGD batch update, Development fixture examples only, 2–8 examples, one step, learning rate 0.001, gradient L2 cap 1.0 and parameter-delta L2 cap 0.001. The receipt binds ordered experience IDs, feedback event IDs/digests, exact batch digest and parameter digests.
- **Checkpoint:** readout and update receipt are persisted in the child checkpoint optimizer-state section. Restore verifies exact parent ID/manifest digest, frozen neural payload digest and parameter version. Parent payload bytes remain unchanged. Rejected-candidate rollback selects the verified parent; the active-checkpoint pointer is never moved.
- **Exact-head test evidence:** WP-21 workflow [48646139930](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48646139930) on head `ae5f67e6bef9da1a2d3f046bc7d10608a7964f55`; C++17 Release build and CTest **40/40 passed**, including `ANA_WP19B_Readout_Update_Checkpoint`. Artifact [16456552580](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48646139930/artifacts/16456552580), SHA-256 `aecc34c89733308d38aa6f2f948b12348ca1bc830a37ac5115d37c8de1e5b1e5`.
- **Remaining WP-19B work:** connect the readout batch API to verified live WP-18 Development projections and their exact feedback/eligibility evidence; complete evaluator-barrier integration and frozen Validation receipt; finish all applicable PR workflows. The current test proves the actual readout update and checkpoint isolation using explicit fixture training examples; it does not claim the live curriculum-to-experience selection pipeline is complete.
- **Boundary:** only the experimental readout parameters change. ANA-0.6 neural parameter bytes/version remain unchanged; no candidate activation, HeldOut training, optimizer changes to the base processor or scientific claim promotion.


## WP-19B tranche exact-head regression closure — 2026-12-10

- **Reviewed branch head:** `79e8908c954e128a954e59120b7af6067da78efd` on draft PR #18. The WP-19B code was unchanged from the tested code head; subsequent changes reconciled README/research roadmap/ledger status.
- **WP-21 full C++17 Release:** run [48647142792](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48647142792), CTest **40/40 passed**, including `ANA_WP19B_Readout_Update_Checkpoint`. Artifact [16454579383](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48647142792/artifacts/16454579383), SHA-256 `a5c2a333950566b50e96d2a7cb5df57eb8ccc5dcb916bbd3ef68601651d85041`.
- **Applicable PR workflows:** **11/11 passed** at the reviewed head, including WP-16, WP-18A, WP-18B, WP-20, WP-21, ANA-0.6 F1-F4 generator/oracle suites, WP-11–WP-13, WP-14 resource campaign and final hardening.
- **Hardening:** sanitizer build/test, package build/install, installed header/library verification and dependency/environment evidence all passed in the final hardening workflow.
- **Disposition:** the readout/update/candidate-checkpoint tranche is implementation-tested and regression-clean. WP-19B v0.1 remains open for verified live WP-18 eligible Development batch selection, evaluator-barrier integration and one frozen Validation receipt. The current fixture test is not a learning campaign and does not establish retention, forgetting, transfer or generalisation benefit.


## ANA-0.7 WP-21 status reconciliation and WP-22 comparison planning — 2026-12-10

WP-21 has an explicit record in this register, in the branch evidence ledger and in the standalone exit review. D-0021 supersedes the earlier strict-scope NOT PASSED / PARTIAL review for bounded prototype-entry purposes only: WP-21 v0.3 is **PASS — SCOPED PROTOTYPE READINESS**, not confirmatory scientific readiness. The earlier partial findings remain historically visible and the deferred leakage, blinded holdout, joined full-curriculum campaign, durable historical enumeration and production resource evidence remain necessary before broader/confirmatory claims.

**Current PR #18 head:** 97d8dd7d3ca2e1b5e4fb499419b669fa7f78a85f. All 11/11 applicable PR workflows completed SUCCESS at that exact head. The WP-21 workflow [48647883256](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48647883256) completed SUCCESS and produced artifact [16455558687](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48647883256/artifacts/16455558687); final ANA-0.6 hardening [48647883350](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48647883350) completed SUCCESS. The WP-19B implementation remains in progress: live WP-18 eligible Development batch selection, PredictionCommitted evaluator barrier and one frozen Validation receipt remain open.

**D-0022 / WP-22 planning:** WP-22 is intended to compare no-parameter-update and learning-enabled conditions while separating SOE historical retrieval and HLG context/evidence contributions. No-learning may still retain and retrieve experience; it means no optimiser/parameter update, not no experience. The plan also covers acquisition, task-order/interleaving, delayed revisit, correction/revision, composition/structural transfer, retention/forgetting and cumulative resource/retention costs. The planning outline is research/ANA_0_7_WP_22_CONTROLLED_COMPARISON_PLAN.md; it is not a frozen execution protocol. D-0021's single bounded WP-19B prototype authorisation does not authorise WP-22 experiments or repeated updates.


## WP-19B live selector and frozen Validation receipt tranche — 2026-12-10

Implementation is now present on draft PR #18 for live in-process WP-18 capture, exact Development batch selection, the PredictionCommitted evaluator barrier and a frozen Validation receipt persisted within the candidate checkpoint. The Validation manifest is checked against the DatasetManifest Validation split; evaluator targets are not passed to the readout; the receipt binds the exact candidate, parent, Development batch and Validation manifest and is verified on restore.

The new/extended tests are `ANA_WP19B_Live_Development_Selector` and `ANA_WP19B_Readout_Update_Checkpoint`. At head `c72d99ad7e6d28223f35e78ba5368b84dc5309ba`, the 11 applicable PR workflows have been triggered but were still pending. This is implementation-in-progress evidence only; no implementation pass is claimed until exact-head CI and exit review complete. ANA-0.6 remains unchanged and the candidate remains unactivated.


**WP-19B entry-gate tightening — 2026-12-10:** candidate commit and Validation now require the exact `DevelopmentLearningBatch` object used by the update; selected experience IDs and feedback IDs/digests are cross-checked. The single Validation allowance is consumed and restored as exhausted, and a second Validation/candidate child is rejected. This closes a potential API bypass in which a caller could have supplied only a non-empty batch-manifest string. Current source head `c72d99ad7e6d28223f35e78ba5368b84dc5309ba`; CI is pending and no implementation pass is claimed.


## WP-19B implementation status reconciliation — 2026-12-10

At branch head `545f2e5253b58e5aac0f4c7b0e73029cdbe6a11c`, live WP-18 selection, PredictionCommitted evaluator barrier, batch-bound candidate entry and frozen Validation receipt persistence are implemented and covered by the two WP-19B tests. The previous ledger/register statements describing these as still open are historical snapshots, superseded by this status entry.

Exact-head CI is outstanding: the earlier run at `77bbaffdf3d678d63da22b6b30d97548757f2dbd` was cancelled during build, and no workflow runs are currently recorded for the latest head. Do not mark WP-19B v0.1 passed until exact-head Release build, full CTest, all applicable PR workflows, final hardening and exit review are complete.


## WP-19B v0.1 bounded implementation exit — 2026-12-11

**Disposition: PASS — BOUNDED IMPLEMENTATION EXIT.** This closes the implementation gate for ANA-07-WP19B-PROTOTYPE-01 v0.1. It does not establish a scientific learning benefit or authorise repeated training, candidate activation or WP-22 execution.

- **Reviewed code head:** `630bae6b6da392d88993ea3f945e4b3cc0ad4029`, branch `ana-0.7/wp-21-curriculum-readiness`, draft PR #18.
- **Exact-head CI:** WP-21 workflow [48682440669](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669), all 3 jobs SUCCESS.
- **Release:** all C++17 Release targets built; complete CTest **41/41 PASS**. The run verified required WP-21 test registration, including the curriculum readiness, structural transfer, experience lifecycle, learning-disabled sequence and generator/oracle tests.
- **ASan/UBSan:** all targets built with sanitizers; both WP-19B tests passed (**2/2**) under ASan/UBSan.
- **LeakSanitizer:** both WP-19B tests passed (**2/2**) with leak detection enabled.
- **Package/install:** all installable Release targets built, package installed, `ana_learning.hpp`, `ana_learning_selection.hpp`, `libana_learning` and exported CMake targets verified.
- **Evidence artifacts:** Release/test [16472675874](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669/artifacts/16472675874), SHA-256 `e6448f2eab2ce52bf145ebda6d4e9eda9b5d6bf002b53d87cdd540add0810222`; sanitizer [16473480544](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669/artifacts/16473480544), SHA-256 `8e7aba59d5a588ffd876b261004f368fe85e507c5ef586dbf7077677732177a7`; package/install [16471793177](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669/artifacts/16471793177), SHA-256 `6f65335e9a566e577644160e0dfa106809124359edbc41db0a1d145c4268aa83`.

**Implementation acceptance cross-check:** the two WP-19B tests exercise the live WP-18A/WP-18B Development selector, deterministic eligibility/reference/duplicate dispositions, PredictionCommitted append/flush before evaluator callback, exact feedback-event provenance, one bounded readout update, Validation partition binding and evaluator-only labels, single non-mutating Validation receipt, immutable candidate checkpoint commit/restore, exact parent neural payload/version preservation and rollback. Candidate commit requires the validated DevelopmentLearningBatch object and rejects second Validation use/second child from the same frozen parent.

**Historical supersession:** earlier register/ledger statements that WP-19B live selection, evaluator barrier or frozen Validation remained open are historical snapshots superseded by this exit record. Earlier cancelled runs and pre-fix test failures remain retained as debugging history; they are not the final validation result.

**Safety/claim boundary:** ANA-0.6 remains frozen, learning-disabled and byte/version unchanged. Only the isolated task-output readout updates within the authorised experimental child. The candidate is not activated; active-checkpoint pointer is unchanged; HeldOut is sealed. This pass does not show multi-task retention, forgetting, transfer, generalisation, structural learning or architecture superiority. Deferred items include durable cross-process historical projection enumeration, joined full-curriculum experience campaign, broader adversarial leakage tests, blinded structural holdout and production-scale/per-operation peak-memory evidence. WP-22 remains a separate gated experiment requiring a frozen protocol and explicit authorisation.


## WP-19B bounded implementation acceptance and repository integration — 2026-12-11

- **Implementation disposition:** PASS — bounded v0.1 implementation exit under D-0021. See `research/ANA_0_7_WP_19B_EXIT_REVIEW.md` and the exact implementation evidence at code head `630bae6b6da392d88993ea3f945e4b3cc0ad4029` (workflow 48682440669; Release CTest 41/41, WP-19B ASan/UBSan 2/2, LeakSanitizer 2/2, package/install interface PASS).
- **Repository state:** same branch `ana-0.7/wp-21-curriculum-readiness`, PR #18. PR #18 has been marked ready for review; PR description and README/roadmap/protocol/ledger now reflect the bounded implementation disposition and its limits.
- **Final integration workflow:** run [48683560971](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48683560971) covers the documentation-reconciled branch state. Release/full CTest and package/install jobs completed SUCCESS; sanitizer hardening was still in progress at the time of this note. This does not substitute for successful applicable PR checks on the final PR head.
- **Merge condition:** keep PR #18 open until sanitizer hardening and all required PR checks are green and GitHub reports mergeable. The implementation PASS is not a merge authorization override and does not authorise candidate activation, HeldOut access or WP-22 execution.


## WP-19B post-merge integration verification — 2026-12-11

PR #18 is merged to `main` at `f93c2678c6158dacdd85d9424c467ee01e789a63`. The merged PR head was `8ba1d4043e4521aa8bdb225c5fab48e4e096a381`. All **11/11 applicable pull-request workflow runs** and **17/17 individual check runs** completed SUCCESS on that exact head. This includes ANA-0.6 final build/hardening, CI-01, CI-09, CI-11/12/13/14/15/16, WP-16, WP-18A, WP-18B, WP-20 and WP-21, as well as WP-19B sanitizer and package/install checks.

The successful WP-19B exact-code-head run remains [48682440669](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669): C++17 Release 41/41 CTest, ASan/UBSan 2/2, LeakSanitizer 2/2 and package/install verification. The documentation/workflow reconciliation run [48683560971](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48683560971) also passed all three jobs. The compare from the validated code head through the final PR head shows only documentation files changed after the code validation head; no source or test file changed.

**Final disposition:** WP-19B v0.1 bounded implementation exit is closed and merged. ANA-0.6 remains frozen, learning-disabled and unchanged; candidate remains unactivated and HeldOut sealed. This does not establish scientific learning benefit and does not authorise WP-22 execution. WP-22 still requires a frozen protocol and separate explicit approval.
