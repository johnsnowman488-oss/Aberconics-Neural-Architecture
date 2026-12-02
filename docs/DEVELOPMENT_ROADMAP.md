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

WP-03 and WP-04 have initial implementation spikes; WP-01/WP-02/WP-05 now have first implementation increments on the active branch. Their acceptance remains IN_PROGRESS pending CI and expanded contract coverage.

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

The active PR is #7 on \`research/ana-0-5-contracts-runtime\`, not the separate \`research/ana-0-5-roadmap-and-runtime\` branch. Implementation commit \`18f26c856df9ccc15b5bf7762a0ff33ffef781ab\` passed CI-01–CI-09 in both push run #65 (\`46910558811\`) and PR run #66 (\`46910575881\`). PR #7 is still a draft and is mergeable; it has not been merged.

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
