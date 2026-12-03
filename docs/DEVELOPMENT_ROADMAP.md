# ANA Development Roadmap

**Snapshot:** 2026-12-02  
**Status:** Active research and engineering plan. Stage progression is evidence-gated, not a promise that every hypothesis succeeds.

## ANA-0 — Research foundation and engineering readiness

1. **0.1 Governance:** research policy, decision register, research register and branch/evidence lineage.
2. **0.2 Upstream audit:** source/API review, branch-aware evidence inventory, component provenance and licence review.
3. **0.3 Architecture specification:** separate observation encoding, neural processing, temporal memory, relational evidence and orchestration; preserve flat and hierarchical alternatives.
4. **0.4 Mathematical/numerical audit:** test declared memory equations and bounded coupling families. Tested reference cases are useful engineering evidence, not a universal operating-envelope proof.
5. **0.5 Integrated architecture substrate:** C++17 interfaces and deterministic learning-disabled execution joining SOE temporal memory, HLG-derived typed relational organisation and a replaceable neural processor. See [ANA-0.5 integration plan](../research/ANA_0_5_INTEGRATION_PLAN.md).
6. **0.6 Experiment harness:** task/configuration schemas, deterministic task generators, runner, artifact capture, metrics and reproducible CI. Entry is conditional on the ANA-0.5 gate below.
7. **0.7 E1 freeze:** authorise a controlled first capability experiment only after harness validation and a frozen protocol.

### ANA-0.5 engineering scope

ANA-0.5 is authorised as a bounded engineering track; it is not blocked merely because all open mathematical questions are unresolved. Preserve both established memory modes and update order; finite non-negative SOE weights and finite positive rates; no silent clipping/reset; no convolution-based complete-monotonicity renormalisation; provisional h*gamma_max<=0.1 and T_ref=5/gamma_min; and configuration-specific coupled stability checks. The three-level negative-feedback boundary is not a universal limit.

The neural default is a small deterministic residual MLP behind an architecture-independent interface. GRU/LSTM, GNN, Transformer and neural state-space processors remain later controlled comparators. Initial parameters are fixed and learning is disabled.

HLG reuse is authorised under the HLG repository's merged GPL-3.0 licence. ANA is also GPL-3.0. Reuse is narrow and attributable: adopt typed relation, append-only event/revision, provenance, composition and lineage semantics; do not import the Python research/experiment stack or treat every HLG branch result as validated ANA capability. Pin exact HLG source revisions for any copied/ported implementation and preserve notices.

### ANA-0.5 work packages

- **WP-01 Contracts and runtime skeleton:** shared identifiers, clocks, dimensions, errors, state ownership and deterministic cycle boundary.
- **WP-02 SOE temporal adapter:** wrap the tested ANA/Aberconics vector-memory contract; preserve input-driven and negative-feedback modes; validate state capture/restore and exact update order.
- **WP-03 HLG relational integration:** ANA C++ typed relation store with Resolve, Compose, Retrieve, Revise, Trace, Activate and Inspect; retain evidence IDs and event/observation/processing times.
- **WP-04 Neural processor:** NeuralProcessor abstraction and deterministic residual-MLP reference; no learning or parameter mutation in ANA-0.5.
- **WP-05 Learning-disabled orchestrator:** encode -> temporal update/read -> relational query -> bounded neural context -> output; reject invalid cycles atomically.
- **WP-06 Observability and state control:** canonical config, state snapshots, traces, component diagnostics, deterministic replay and checkpoint/restore.
- **WP-07 Influence and ablation tests:** preserve the full seven-condition set (relational only, temporal only, neural only, each of the three pairs, and full ANA), plus one-factor perturbations; demonstrate each component changes only intended pathways.
- **WP-08 Hardening and research records:** resource accounting, sanitizers, dependency/licence inventory, packaging/install smoke test, updated ledgers and build instructions.

WP-01–WP-08 have passed the bounded ANA-0.5 acceptance scope at the final integrated checkpoint recorded below. PASS means the declared engineering contracts and tests passed; it does not imply full HLG operator parity, semantic relational encoding, portable checkpoint import, learning, task accuracy, or scientific validation.

## ANA-0.6 — Reproducible experiment harness

ANA-0.6 may begin only after all conditions are met at one identifiable commit:

1. Integrated C++ runtime builds and passes contract, memory, relational, neural and end-to-end tests on the supported CPU toolchain.
2. Default learning-disabled execution is deterministic for fixed inputs/configuration; mutable state has explicit ownership and reproducible capture/restore.
3. SOE modes, update ordering, non-negativity/positive-rate checks and configuration-specific coupling guardrails are enforced. No unsupported universal stability claim is made.
4. HLG-derived relation operations preserve typed composition, provenance, revision history, temporal validity and explicit ambiguity/conflict/no-result states.
5. Neural interface is replaceable; residual MLP passes shape, finite-value, determinism and residual-path tests; learning remains disabled.
6. Component influence/ablation tests establish non-zero, interpretable influence without leakage between stores or silent state mutation.
7. Canonical configs, seeds, traces, metrics and artifacts are captured and replayable; build/compiler/dependency versions are recorded.
8. CI-01–CI-09 pass; resource and sanitizer evidence is retained; no blocking correctness or licence issue remains.
9. Roadmap, research register, component reuse ledger, branch ledger and interface contracts agree on the exact implementation commit and limitations.

ANA-0.6 unlocks the experiment runner, task/config schemas, deterministic controlled task environments, metrics and artifact registry. It does not authorise ANA-E1 automatically. E1 still requires a separate frozen protocol and approval.

## ANA-1 — Minimal flat architecture

Use the integrated runtime first with one vector-valued SOE memory bank, explicit relational store and residual-MLP reference. Keep learning disabled. Evaluate retrieval, temporal association, interruption/recovery, multi-hop composition, revision and provenance separately. Preserve the hierarchical vector-memory alternative for later matched testing.

## ANA-2 — Component contribution and architecture comparisons

Compare flat/distributed, recurrent, SOE-conditioned and explicit external-memory alternatives. Use ablations to test whether each component changes the outcome it is intended to influence.

## ANA-3 — Learning necessity and efficiency

Introduce learning in controlled increments. Compare frozen/no-learning execution, selective learning and broader learning. Measure additional capability and computational cost attributable to each mechanism.

## ANA-4 — External validation

Evaluate selected public relational, temporal and long-context tasks after checking licence, split integrity, contamination risk, task fit and baseline availability.

## ANA-5 — Hierarchical dynamical-neural architecture

Introduce multiple timescales and explicit cross-level coupling. Require measurable upper/lower-level influence, configuration-specific stability checks and ablation evidence before accepting hierarchy claims.

## ANA-6 — Learning and structural adaptation

Investigate predictive learning, TD-style error, consolidation, pruning and growth separately before testing combinations. Distinguish parameter learning from structural adaptation.

## ANA-7 — Adaptive architecture and transfer

Investigate adaptive hierarchy depth, conditional activation, cross-domain transfer and multimodal inputs only when earlier evidence justifies them.

## ANA-8 — Practical and production comparisons

Compare mature ANA variants against strong conventional systems under controlled and practical operating conditions.

## Progression rule

A stage advances when its predeclared objective is answered well enough to make a decision. A valid negative result can complete a stage. Open mathematical questions remain visible and trigger targeted revalidation when relevant equations, parameter domains or coupling structures change; they must not become blanket blockers to unrelated bounded engineering work.


## ANA-0.5 sequence reconciliation — 2026-12-02

The detailed proposal remains authoritative. This roadmap makes explicit that WP-03 retains entity/context identity and later leptograph grouping/routing as interface evolution points; the first flat typed-fact store does not claim full leptograph parity. WP-05 uses one frozen visibility policy: relational queries see the committed pre-cycle store, and the first runtime performs read-only relational retrieval. Any future observation-derived fact writes must be staged and atomically committed under a separately tested policy. WP-07 acceptance includes all seven subsystem combinations, not only single-component removal. WP-08 includes packaging/install verification alongside sanitizers and provenance.


## ANA-0.5 implementation and CI checkpoint — 2026-12-02

At commit `15869919a08a191995b0097ed9e7a492bb3d8f29`, integrated run `46900853301` passed CI-01 through CI-09. WP-01/WP-02/WP-05 have working initial implementations; WP-06 snapshot/checkpoint/replay tests pass; WP-07's seven-condition ablation campaign passes; WP-08's targeted sanitizer, install/package and licence-notice checks and resource probe pass. This is not yet the ANA-0.6 entry decision.

Remaining scope before gate review:
- WP-03 still needs full acceptance for explicit ambiguity/conflict semantics and remaining relational/leptograph operators; the initial flat C++ store is not full HLG parity.
- WP-05 currently supplies a bounded count-based relational summary to the MLP, not a semantic relation encoder; the runtime is read-only with respect to facts.
- WP-06 canonical state snapshot/replay passes, but full per-cycle trace coverage and stable cross-toolchain hash policy remain to be completed.
- WP-08 source provenance and exact HLG source-revision pinning remain open; CI-09 checked licence/notice presence and package installation, not a legal opinion or exhaustive contributor audit.

CI-09 sanitizer scope is the ANA-0.5 runtime/component test set (runtime, SOE adapter, relational, neural and seven-condition ablation), not every historical ANA-0.4 numerical campaign.


## ANA-0.5 final integrated checkpoint — 2026-12-02

The active PR is #7 on `research/ana-0-5-contracts-runtime`, not the separate `research/ana-0-5-roadmap-and-runtime` branch. Implementation commit `18f26c856df9ccc15b5bf7762a0ff33ffef781ab` passed CI-01–CI-09 in both push run #67 (`46911413033`) and PR run #68 (`46911429699`). PR #7 is still a draft and is mergeable; it has not been merged.

### Work-package disposition

- WP-01: bounded shared contracts, dimension/clock rejection and rollback checks passed.
- WP-02: tested SOE adapter modes, parity, snapshot/restore and timestep guardrails passed.
- WP-03: bounded typed relational semantics passed, including explicit query outcomes and contradiction detection. This is not full HLG leptograph operator parity.
- WP-04: frozen residual-MLP reference interface passed. No learning is enabled.
- WP-05: read-only learning-disabled orchestration passed, including relational conflict propagation and rollback. Neural context remains a count-based summary, not a semantic fact encoder.
- WP-06: in-memory checkpoint/restore, canonical JSON export, cycle traces, failure diagnostics, FNV-1a fingerprint and deterministic replay passed. JSON import/restore across processes and cross-toolchain hash guarantees remain deferred.
- WP-07: seven-condition ablation and component-influence probes passed.
- WP-08: build/dependency manifest, package/install, notice checks, targeted ASan/UBSan and resource artifacts passed.

### Latest measured envelope

The retained resource report covers 20,000 SOE steps for D={1,4,16} and C={1,2,4}, plus relational fact counts of 10, 100 and 1,000. On the recorded Ubuntu/GNU 15.2.0/CMake 4.5.1 runner, SOE probe wall time ranged about 0.59–1.61 ms; the relational insert+retrieve probe ranged about 0.012–0.63 ms. The reported SOE state payload ranged 24–648 bytes. Relational payload bytes are estimates based on object sizes and string lengths; peak RSS is process-level, not isolated per cell. These are microbenchmarks, not large-scale or task-performance evidence.

### Remaining research boundaries and next gate

Full HLG leptograph M0–M2 operators, semantic relational encoding, relational writes/transactions, persistent JSON checkpoint import, cross-toolchain hashing and task-level learning/accuracy remain future work. The selected HLG source snapshot and file hashes are now recorded in the component-reuse and third-party ledgers.

ANA-0.6 is ready for a formal entry-gate review, with experiment harness, artifact replay and dataset/task interfaces as its first scope. It has not been started by this update. ANA-E1 or any learning-enabled campaign remains separately gated.


## ANA-0.5 authoritative final reconciliation — 2026-12-02

This entry supersedes the earlier intermediate checkpoint notes above. The final validated implementation head is `5407add28817f26403fae0b5b4c82f8fd9dc7e3f` on `research/ana-0-5-contracts-runtime` (PR #7). Push run #69 (`46912231021`) and PR run #70 (`46912248886`) both completed successfully with CI-01 through CI-09 green. The PR-head run also includes a separate PR workflow run #120 (`46912248864`), successful. The final release CTest log records 17/17 tests passed; the CI-09 ASan/UBSan CTest log records 5/5 scoped tests passed. No test failures were recorded in either retained log.

### Final work-package disposition

- WP-01 — PASS: shared runtime contracts, dimensions/clocks, typed errors, invalid-input rejection and failed-cycle rollback.
- WP-02 — PASS: ANA-owned SOE adapter, input-driven and negative-feedback parity, snapshot/restore, guardrail and deterministic state fingerprints.
- WP-03 — PASS within bounded flat scope: typed facts, composition, revision lineage, half-open validity, activation, explicit no-result/unique/ambiguous/conflict outcomes and contradiction checks. Full HLG leptograph M0–M2 operator parity remains deferred.
- WP-04 — PASS: replaceable frozen residual-MLP interface, deterministic forward path, shape/finite-value validation, availability masking and parameter-version reporting. Learning remains disabled.
- WP-05 — PASS: learning-disabled read-only orchestrator, pre-cycle relational visibility, bounded count-based relational context, conflict propagation and temporal rollback. Semantic fact encoding and relational writes/transactions remain deferred.
- WP-06 — PASS within the declared checkpoint contract: typed in-memory snapshots and restore of temporal/relational state, schema and trace metadata; canonical JSON export; successful/conflict/failed-cycle traces; FNV-1a reproducibility fingerprint; deterministic replay. Portable JSON import/cross-process restore and cross-toolchain hash equivalence remain deferred. FNV-1a is not cryptographic.
- WP-07 — PASS: seven subsystem conditions and component-influence probes retained. These establish implementation-path influence, not task capability or accuracy.
- WP-08 — PASS within declared hardening scope: C++17/CMake build, dependency/environment and install manifests, package/install smoke checks, notice-presence audit, targeted ASan/UBSan, and SOE/relational resource probes. This is not a formal legal opinion or large-scale performance assessment.

### Retained artifact inspection

All nine artifacts from push run #69 were downloaded and inspected: build environment, SOE adapter report, relational report/fixture, neural report, checkpoint/replay, integrated runtime, ablation report, resource report, and install/dependency manifest.

- The build environment records Linux x86_64, GNU C++ 15.2.0, CMake 4.5.1, C++17 and no external linked runtime package. It pins the HLG semantics reference to `2e484b162e00ca2d99a9352093c69ddcd136f5f3` and Aberconics vector-memory reference to `48228f8c326c0e8546855eb898d374453d705b77`.
- SOE report contains both memory modes and 16-digit state fingerprints. Neural report records masked and unmasked inputs/outputs and invalid-input rejection. Relational report records three facts, one revision, unique/ambiguous/conflict outcomes and one conflict pair; the fixture retains evidence IDs and event/observation times.
- Checkpoint artifact contains successful, conflict and failed-cycle JSON snapshots plus hash `c4f5137b625d27bb`. The integrated runtime artifact repeats the successful checkpoint and component reports.
- Ablation artifact contains all seven named subsystem combinations plus temporal and relational influence rows.
- Resource artifact records 20,000 SOE steps for D={1,4,16}, C={1,2,4}, and relational counts 10/100/1000. SOE wall times were approximately 0.63–1.67 ms; relational insert/retrieve approximately 0.011–0.656 ms. SOE state payloads were 24–648 bytes. Relational payload is an estimate; peak RSS is process-level. These are runner-specific microbenchmarks only.
- Install artifact contains installed public headers, static libraries and CMake target exports, plus the sanitizer test log.

### Gate and PR disposition

ANA-0.5 is COMPLETE for the bounded engineering scope above. This is not a claim that every broader architectural objective is complete. ANA-0.6 is eligible for a formal entry-gate decision, not automatically authorised or started. Its proposed initial scope remains the C++ experiment harness, task/configuration interfaces, deterministic task generators, metrics, artifact capture/import/replay and environment capture. ANA-E1 and all learning-enabled work remain separately gated. PR #7 is the review vehicle for this freeze; no merge is implied by this roadmap record.


## ANA-0.5.x semantic relational encoding correction — 2026-12-03

The bounded ANA-0.5 runtime is being extended before ANA-0.6. This is a correction to the relational-to-neural information pathway, not a new architecture stage. Work is isolated on `ana-0.5.x/semantic-relational-encoding`, based on merged ANA-0.5 commit `70723a5332eae4efc3470365c16982237c5469cf`.

Five packages are in scope: SR-01 typed semantic record contract; SR-02 deterministic C++ encoder; SR-03 neural-input/orchestrator/checkpoint integration; SR-04 regression tests; SR-05 matched count-summary versus semantic-sidecar comparison. The detailed contract and acceptance tests are in [SEMANTIC_RELATION_ENCODING.md](SEMANTIC_RELATION_ENCODING.md).

The existing numeric count summary is retained unchanged as the A condition. B adds typed records with fact identity, subject, predicate, object, evidence, event/observation time, optional validity endpoint, supersession, activation, schema inverse/composition/functional rules, retrieval status and conflict witnesses. Records are canonicalised by fact ID. Capacity is bounded and overflow is explicit. Context is unavailable in v1 because RelationFact has no context field; event_time is the current store's validity lower bound, not a newly invented valid_from property.

The current residual MLP receives the typed sidecar through NeuralInput but still computes only from its numeric values. This checkpoint therefore tests information exposure and preservation, not neural interpretation or learned reasoning. Do not claim an A/B accuracy gain from this interface change.

**Architecture freeze:** one flat vector SOE bank only. No hierarchical SOE, adaptive depth, pruning/growth, online operator learning, M0–M3 leptograph operator integration or neural training is included. ANA-0.6 remains gated until this correction is reviewed/merged and its formal entry gate is reconciled; CI and A/B artifact inspection passed at the validation checkpoint below.


### Semantic encoding validation checkpoint — 2026-12-03

PR #9 workflow run #74 (`47131410462`) passed CI-01–CI-10 at head `4cca58665f883b5c77749accf1bcc8213208a733`. The full C++17 build and CTest suite passed; targeted ASan/UBSan tests passed; install/package checks verified the semantic header and libraries; deterministic checkpoint/replay included semantic records; and CI-10 passed the dedicated matched A/B test. Artifact `15737560025` was downloaded and inspected. A and B both had two retrieved facts; B carried two semantic records, no overflow, and the frozen MLP output remained 2 in both conditions. The semantic correction is implementation-validated but PR #9 remains draft/open for review. This does not authorise ANA-0.6 or E1.


### PR #9 semantic-aware projection iteration — 2026-12-03

The next bounded iteration on the existing semantic-relational branch introduces a deterministic semantic feature projector and a semantic-aware fixed residual MLP. The projector uses role-tagged categorical signed feature hashing plus ten bounded summary coordinates; exact temporal values are also hashed as canonical categorical tokens. Hash collisions are measured and reported. The typed relation batch remains authoritative and is preserved alongside the projected vector.

Three matched conditions are now required: A = legacy count-summary + legacy frozen MLP; B = identical numeric values plus typed semantic sidecar + the same legacy MLP; C = identical numeric values plus semantic projection + semantic-aware fixed MLP. A/B should remain invariant to changed relation content; C should respond to the changed projection. This demonstrates an information pathway, not semantic understanding or task correctness. No training or online learning is enabled.

Implementation adds projection and processor APIs, orchestrator integration, trace/checkpoint persistence, a semantic-aware runtime replay test and an expanded CI-10 campaign. See [ANA-SRP-01](../research/SEMANTIC_AWARE_PROJECTION_PROTOCOL.md). CI and artifact inspection are pending. Keep work on PR #9; no ANA-0.6 entry and no ANA-E1 task campaign are authorised by this iteration.


### PR #9 semantic projection experiment strengthening — 2026-12-03

The semantic-aware iteration is expanded under ANA-SRP-01 revision 0.2 on the existing PR #9 branch. A C++17 experiment executable compares projection dimensions 128D/256D/512D; isolates direction, predicate, subject, object and temporal perturbations; uses five deterministic fixed-weight seeds; compares an explicitly supplied connected two-edge relation path with a same-size disconnected chain; and measures count-only, projector-only and full semantic-path runtime plus owned-payload memory estimates.

The experiment is a sensitivity and overhead screen. The composition probe does not claim that the neural component discovers paths or executes HLG composition, and no inferred facts are written back to the relational store. Resource memory is an owned-capacity estimate, not RSS. CI-10 publishes a separate CSV artifact. Acceptance requires full C++17 build/CTest, targeted ASan/UBSan, install/package, successful per-seed assertions and artifact inspection. No learning, ANA-E1, or ANA-0.6 entry is authorised by this work.


### PR #9 semantic projection experiment — validation checkpoint 2026-12-03

ANA-SRP-01 revision 0.2 passed PR workflow run #113 (`47140919196`) at validated code commit `cb411bb42ba5d3e33209a18efa05315e644e2992`: CI-01–CI-10 all SUCCESS; full CTest 20/20; targeted ASan/UBSan 7/7; CI-10 3/3. The 93-row semantic projection artifact (`15743238044`) was downloaded and inspected.

All 75 isolated semantic perturbations and 15 explicit connected/disconnected path comparisons passed across 128D/256D/512D and five fixed-weight seeds. Mean collision counts declined modestly (4.6, 4.0, 3.0) with dimension; mean output sensitivity did not improve with dimension (0.007395, 0.007340, 0.006739). The supplied path changed neural output at every tested seed/dimension, but no path discovery or schema composition reasoning is claimed.

Resource median estimates on the CI runner: count-only 76 ns/cycle; projector-only 9.02–9.51 µs/cycle; full semantic path 11.63–18.59 µs/cycle. Retained payload estimate was 330 B count-only versus 2,329/3,353/5,401 B. This shows a substantial prototype overhead; transient allocations and RSS are not measured. 128D remains the provisional low-cost reference, not a proven optimum. Optimisation and larger relation-batch scaling should precede any hot-path or task-capability claim. PR #9 remains open/draft; ANA-0.6 and ANA-E1 remain gated.
