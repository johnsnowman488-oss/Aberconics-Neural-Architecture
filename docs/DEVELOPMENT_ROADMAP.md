# ANA Development Roadmap

**Snapshot:** 2026-12-11  
**Current stage:** WP-21 v0.3 scoped prototype readiness, WP-19A v0.3 and WP-19B v0.1 bounded implementation exit is accepted under D-0021 and merged to `main` by PR #18 at `f93c2678c6158dacdd85d9424c467ee01e789a63`. WP-19B implementation on PR #18 now includes live WP-18 Development selection, PredictionCommitted evaluator barrier, exact Development batch/feedback binding, a single frozen Validation receipt, bounded readout update and immutable candidate-checkpoint restore/rollback. At code head `630bae6b6da392d88993ea3f945e4b3cc0ad4029`, workflow [48682440669](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669) passed C++17 Release all-target build and 41/41 CTest, targeted WP-19B ASan/UBSan and LeakSanitizer tests (2/2 each), and Release package/install interface verification. This is an implementation pass only; ANA-0.6 base representation parameters remain frozen and the candidate is never activated. PR #18 has been marked ready for review; repository integration remains gated on final sanitizer/required PR checks and GitHub mergeability.
**Mainline baseline:** `9248bc712a8b119155a95474ab3489b688704ce2` (PR #17 merge commit; includes accepted WP-20 bounded engineering exit)

Stage progression is evidence-gated. A valid negative or inconclusive result can complete a research stage when it resolves the predeclared question. Implementation acceptance and scientific capability claims remain separate.

## WP-20 post-merge close-out — 2026-12-10

PR #17 ([WP-19A and bounded WP-20 exit](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/17)) was merged to `main` at [`9248bc712a8b119155a95474ab3489b688704ce2`](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/commit/9248bc712a8b119155a95474ab3489b688704ce2). WP-20 is accepted within the bounded scope and limitations recorded in `research/ANA_0_7_WP_20_DEVELOPMENTAL_CHECKPOINT_PROTOCOL.md`. This does not authorise learning or checkpoint activation.

## Historical roadmap reconciliation — 2026-12-09

PR #16 ([docs: reconcile ANA-0.7 roadmap after WP-18B merge](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/16)) was merged to `main` at [`0a045bab9a23936d70a2151e33b00a8049ad074d`](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/commit/0a045bab9a23936d70a2151e33b00a8049ad074d). It reconciled the roadmap and branch evidence ledger after PR #15. This follow-up updates remaining stale PR #15 review-status statements and establishes the WP-19A protocol-design stage; it does not alter runtime code or authorise learning.

## Historical WP-18B integration — 2026-12-07

PR #15 (`ANA-0.7: integrate WP-16/WP-17 references into experience lifecycle (WP-18B)`) was merged to `main` at [`e8944568649955db612668e74e84fef0dba45955`](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/commit/e8944568649955db612668e74e84fef0dba45955). The merge commit has the reviewed PR head `1f9c161da6dd3f084e90c5916da6e3b3abdf25da` as its second parent. All 11 PR-head GitHub Actions check runs passed before merge. The WP-18B exit evidence remains tied to tested commit `170d5832128703014626b2a3da26fe111fd45bda` (33/33 CTest); merge does not change that evidence identity. See the WP-18B exit review, implementation record and branch evidence ledger for accepted limitations and exact evidence.

## Stage history and current disposition

| Stage | Purpose | Current disposition |
|---|---|---|
| ANA-0.1 | Governance and repository foundation | Complete |
| ANA-0.2 | Upstream source/API, branch and licence audit | Complete; historical snapshots retained |
| ANA-0.3 | Architecture responsibilities, alternatives and interfaces | Specification complete; amended by implemented ANA-0.5 scope |
| ANA-0.4 | Mathematical/numerical audit and bounded stability/fitting investigations | Bounded engineering disposition complete; open mathematical questions remain in the numerical ledgers |
| ANA-0.5 | C++ integrated learning-disabled runtime | Complete within bounded scope; merged to main |
| ANA-0.6 | Reproducible experiment infrastructure and controlled synthetic task environment | **WP-09–WP-15 accepted within bounded scope; full resource evidence and final applicable CI audited at `cf6a83fbeac35a4094efe77445f84b1cf422873b`** |
| ANA-0.7 | Developmental experience and selective learning | **WP-18A/WP-16/WP-17A/WP-17B/WP-18B accepted; WP-20 bounded exit accepted; WP-21 scoped prototype readiness, WP-19A v0.3 and WP-19B v0.1 bounded implementation exit accepted under D-0021; PR #18 merged to main.** |
| ANA-0.8 | External data, transfer and generalisation | Planned; entry gated on ANA-0.7 evidence and per-dataset adoption review |
| ANA-E1 | First confirmatory capability experiment | Not authorised; requires separate frozen protocol and explicit approval |

## ANA-0.5 — authoritative implementation baseline

ANA-0.5 was merged to `main` at [`70723a5332eae4efc3470365c16982237c5469cf`](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/commit/70723a5332eae4efc3470365c16982237c5469cf), from PR #7. The final documentation reconciliation and implementation evidence are recorded in [ANA-0.5 Integration Plan](../research/ANA_0_5_INTEGRATION_PLAN.md).

Bounded WP-01–WP-08 acceptance passed with CI-01–CI-09. The validated environment was C++17/CMake, CPU-first. Implemented components are:
- ANA-owned flat vector-valued SOE memory, preserving input-driven and negative-feedback modes;
- typed relational store with bounded HLG-derived relation, composition, provenance, revision and temporal-validity semantics;
- fixed-parameter residual MLP behind a replaceable interface;
- deterministic learning-disabled, read-only relational orchestrator;
- typed in-memory checkpoint/restore, canonical JSON export and deterministic replay;
- seven named subsystem conditions and component-influence diagnostics;
- resource, sanitizer, install/package and dependency/licence evidence.

**Memory architecture decision:** retain one flat vector SOE bank. Its (C) exponential channels are timescales within that bank, not separate hierarchical levels. There is no implemented hierarchical vector SOE, cross-level coupling, adaptive depth, pruning or growth.

Important bounded-scope limitations remain: no full HLG leptograph M0–M2 parity; relational-to-neural context is a bounded numeric summary, not semantic relation encoding; relational writes/transactions are not part of the first orchestrator; portable JSON checkpoint import/cross-process restore and cross-toolchain hash equivalence are deferred; FNV-1a is not cryptographic. The 0.5 CI and microbenchmarks do not establish task accuracy, learning, prediction, generalisation or large-scale performance.

## ANA-0.6 — Experimental Infrastructure and Controlled Capability Evaluation

**Objective:** make ANA systematically testable with deterministic C++ task generation, named architecture conditions, independent ground truth, common evaluation, per-example evidence, replayable artifacts and measured resource costs.

The normative planning documents are:
- [ANA-0.6 Development Plan](../research/ANA_0_6_DEVELOPMENT_PLAN.md) — work packages, interfaces, acceptance criteria, CI-10–CI-16, implementation order and gates.
- [ANA-0.6 Resource Campaign Protocol](../research/ANA_0_6_RESOURCE_CAMPAIGN_PROTOCOL.md) — WP-14 workload dimensions, metrics, process isolation and claim boundaries.
- [ANA-0.6 Synthetic Task Specification](../research/ANA_0_6_SYNTHETIC_TASK_SPEC.md) — common world model, four task families, difficulty axes, split/leakage policy, witnesses and generator validation.
- [Dataset and Baseline Registry](../research/DATASET_BASELINE_REGISTRY.md) — candidate datasets and baseline controls.

### Fixed 0.6 boundaries

- Flat vector SOE only; preserve both existing modes and update ordering.
- Learning-disabled ANA-0.5 runtime and frozen residual MLP remain the reference.
- C++17/CMake/CPU-first; no Python execution or data-preparation dependency.
- No hierarchical memory, adaptive depth, pruning/growth or neural learning.
- External benchmark adoption, ANA-E1 and learning-enabled campaigns require separate approval.

### Work packages

| WP | Scope | Primary acceptance outcome |
|---|---|---|
| WP-09 | Embedded C++ experiment runner | Reproducible run lifecycle, config validation, environment capture and artifact sink |
| WP-10 | Task/world/dataset interfaces and generators | Four deterministic task families with independent ground truth and split isolation |
| WP-11 | Named architecture conditions and baseline registry | Matched-world comparisons with explicit information-access contracts |
| WP-12 | Evaluator, metrics and per-example evidence | Reconstructable capability-specific results and witness/path scoring |
| WP-13 | Portable artifact schema, JSON import and replay | Validated cross-process restore, corruption detection and compatibility policy |
| WP-14 | Resource/scaling measurements | Component and full-cycle costs over declared independent scaling dimensions |
| WP-15 | CI integration and controlled synthetic campaigns | CI-10–CI-16 pass with retained inspectable artifacts |

### Task-family order

1. Relational retrieval and composition.
2. Temporal validity and event ordering.
3. Revision, supersession, provenance and contradiction.
4. Combined temporal-relational multi-hop reasoning.

The families share one world/evidence/task/answer contract. A generated world can yield matched questions and controls. Difficulty dimensions (evidence volume, path depth, branching, distractors, temporal complexity and revision depth) are varied independently. Ground truth and witness sets are hidden from ANA and generated/validated independently of the runtime.

### CI campaigns

| CI | Campaign |
|---|---|
| CI-10 | Experiment runner lifecycle and manifests |
| CI-11 | Task contracts, deterministic generators and split fingerprints |
| CI-12 | Ground-truth/reference-solver validation |
| CI-13 | Named configurations and matched-input enforcement |
| CI-14 | Evaluator, per-example evidence and metric reconstruction |
| CI-15 | Serialization, import, cross-process restore, replay and corruption checks |
| CI-16 | Integrated synthetic campaign, resource measurements and artifact audit |

Independent campaigns should be distinct jobs where practical. Small CI fixtures validate infrastructure; larger scaling runs are scheduled/manual and use the same versioned runner.

### Implementation order

1. Design freeze: world, task, run, answer, witness and artifact schemas.
2. WP-09 runner skeleton with hand-authored tiny fixture.
3. WP-10 shared world model and deterministic generation.
4. WP-10-C F1–F3 generators/oracles and WP-10-D combined F4 generator/oracle (bounded scope accepted and CI-validated).
5. WP-12 independent oracle and evaluator validation.
6. WP-11 named architecture conditions and fairness enforcement.
7. WP-13 portable artifacts and replay.
8. WP-14 resource instrumentation and declared scaling campaigns.
9. WP-15 CI-10–CI-16 integration and artifact review (CI-12 and CI-16 added; CI-13/14/15 remain integrated).

### ANA-0.6 exit gate

At one identifiable commit: WP-09–WP-15 acceptance criteria pass; all four task families have validated deterministic generators and witnesses; matched-world/split checks pass; conditions declare information access; per-example evidence reconstructs aggregate metrics; portable artifacts import/replay under the declared compatibility policy; resource campaigns are retained; CI-10–CI-16 pass; and all governing documents agree on the implementation SHA and limitations.

Exit means the experiment infrastructure is ready. It does not automatically authorise ANA-E1 or any learning-enabled campaign.

## Later research directions (not part of 0.6)

- **ANA-E1:** controlled learning-disabled capability experiment, separately frozen and authorised.
- **Neural comparisons:** GRU/LSTM, GNN, Transformer, state-space and retrieval-augmented alternatives under matched task and compute budgets.
- **Learning necessity:** compare structured execution, selective learning and broader learning only under a separate approved protocol.
- **Hierarchical vector memory:** consider only after a specific hypothesis justifies it; compare against flat SOE at matched total trace capacity and compute, with measurable cross-level influence and stability checks.
- **Adaptive structure:** pruning, growth, conditional activation and dynamic depth require separate mechanisms, ablations and evidence.
- **External validation:** select public benchmarks only after task fit, licence, split integrity, contamination risk and baseline feasibility are reviewed.

## ANA-0.7 — Developmental Experience and Selective Learning (scoped engineering active; learning entry gate remains)

**Purpose:** move from independent task execution to a persistent learner whose experience accumulates across successive tasks. Synthetic tasks become developmental encounters as well as controlled evaluations: ANA attempts, receives permitted feedback, retains selected experience and is later tested on retrieval and reuse.

**Invariant:** first establish the strongest valid learning-disabled result for each task. SOE/HLG structured execution remains an independently testable capability. Neural learning is introduced only where it demonstrates additional capability, transfer, robustness or efficiency. No separate general-purpose Experience Vault is introduced.

**Experience preservation policy:** [ANA-0.7 Experience Preservation and Checkpoint Policy](../research/ANA_0_7_EXPERIENCE_PRESERVATION_AND_CHECKPOINT_POLICY.md) defines the proposed encounter lifecycle, immutable experience records, feedback eligibility, bounded SOE-tail/HLG evidence retention, batch-update default, immutable developmental checkpoints, restore/fork/rollback and activation rules. It remains a proposed policy for learning/checkpoint scope. D-0018 authorises the bounded engineering sequence only. WP-18A/WP-16/WP-17A/WP-17B/WP-18B engineering exits are integrated on `main` through PR #15 (runtime integration) and PR #16 (documentation reconciliation). PR #15 is merged, not awaiting review. Learning-enabled execution and developmental checkpoint activation still require their own explicit protocol approval.

**WP-18A accepted engineering contract:** [Core Experience Record Contract](../research/ANA_0_7_WP_18A_CORE_EXPERIENCE_RECORD_CONTRACT.md) defines encounter/task identity, learner-vs-audit data boundaries, prediction-before-feedback ordering, append-only lifecycle events, provenance and independent eligibility axes. It reserves SOE and HLG references without defining their payload formats. The contract was implemented and accepted under D-0018 and frozen protocol ANA-07-WP18A-ENG-01; it does not authorise neural learning or checkpoint activation.

**WP-18A implementation evidence:** [Experience ledger and lifecycle implementation](../include/ana_experience.hpp), [implementation protocol](../research/ANA_0_7_WP_18A_IMPLEMENTATION_PROTOCOL.md), and [branch evidence entry](../research/BRANCH_EVIDENCE_LEDGER.md). Full C++17 build and CTest passed 29/29 on commit `8636dec246a6ddc44443177e01998b0efbc0526b` (CI run 47355596873). The ledger provides an explicit durable prediction-before-evaluator barrier and read-only journal verification. WP-18B now adds an explicit reference/eligibility sidecar linked to the exact experience commit; this is not automatic `ExperimentRunner` orchestration and does not make the separate WP-17 context store persistent. A non-empty WP-18A journal is verified read-only rather than resumed.

**Work-package sequence (WP-18A engineering authorised by D-0018; later packages begin only after preceding-stage acceptance):**

**WP-16 engineering protocol:** [SOE Historical Retrieval Implementation Protocol](../research/ANA_0_7_WP_16_IMPLEMENTATION_PROTOCOL.md) is frozen as ANA-07-WP16-ENG-01. It fixes exact snapshot fields to the actual ANA `Config + Kernel + State` types, bounded request-supplied retrieval budgets, deterministic receipts, explicit gaps/tombstones and resource accounting. It does not invent numeric retention quotas.

**Design/implementation dependency order (distinct from WP numbering):** WP-18A core identity and prediction/feedback contract → WP-16 SOE historical-tail/snapshot references and bounded retrieval → WP-17 HLG evidence/context/trajectory references → WP-18B complete experience association, commit and eligibility integration. WP-18 is therefore staged: its core contract is defined first, while its final integration depends on WP-16 and WP-17. This ordering follows the proposed policy's schema-first dependency and does not reorder or renumber the work packages.

Contracts: [WP-18A](../research/ANA_0_7_WP_18A_CORE_EXPERIENCE_RECORD_CONTRACT.md), [WP-16](../research/ANA_0_7_WP_16_SOE_HISTORICAL_RETRIEVAL_CONTRACT.md), and [WP-17](../research/ANA_0_7_WP_17_HLG_CONTEXT_INTEGRATION_CONTRACT.md). WP-18A, WP-16, WP-17A/WP-17B and WP-18B now have accepted implementation records; WP-18B is governed by frozen protocol [ANA-07-WP18B-ENG-01](../research/ANA_0_7_WP_18B_IMPLEMENTATION_PROTOCOL.md) and [exit review](../research/ANA_0_7_WP_18B_EXIT_REVIEW.md).

**WP-16 implementation evidence:** [Snapshot/history API](../include/ana_history.hpp), [frozen implementation protocol and mapping addendum](../research/ANA_0_7_WP_16_IMPLEMENTATION_PROTOCOL.md), and [branch evidence ledger](../research/BRANCH_EVIDENCE_LEDGER.md). The initial C++17 release build and full CTest passed 30/30 on commit `6fe8f130d8af0eb8f246121217cd70732db6c2d6` (CI run 47368768097). The expanded capture/access implementation passed C++17 build and full CTest 30/30 on commit `874a6342e1326cde1ba2b9bdb4ed13fc98247559` (CI run 47374613887; [evidence artifact](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47374613887/artifacts/15861387365)). The opt-in orchestrator hook persists pre/post SOE snapshots and success/failure CycleTrace records. A versioned `HistoryAccessPolicyRegistry` maps evaluator-side development/validation/held-out split classes to retrieval roles; learner retrieval cannot resolve validation or held-out records. Snapshot schema v2 carries access class and reads schema v1 compatibly. The ordered per-stream index bounds retrieval to the requested sequence window; incomplete candidate scans cannot produce exact-tail manifests; journal appends use OS locking and a size fence to reject stale writers. Operation metrics include elapsed time, bytes/work, working-set estimates and a process-lifetime RSS high-water sample; per-operation peak RSS is not measured. Callers still supply stable capture IDs and provenance, and the host must derive access class from its trusted dataset manifest. WP-16 subsequently closed with recorded limitations in `research/ANA_0_7_WP_16_EXIT_REVIEW.md`; those limitations remain in force and are not treated as implemented capabilities.

| WP | Scope | Required outcome |
|---|---|---|
| WP-16 | SOE historical experience retrieval | Query-conditioned retrieval of selected exact historical tails/snapshots by stable reference; bounded retention, provenance and resource limits; no claim that compressed SOE state reconstructs arbitrary history |
| WP-17 | HLG evidence/context/trajectory integration | Context and trajectory references retain source evidence/revision lineage; validate selection, ambiguity, novelty, correction and retrieval lifecycle |
| WP-18A | Core experience record contract | Encounter/task identity, prediction-before-feedback barrier, learner/audit separation, provenance and immutable lifecycle events; no SOE/HLG payload formats |
| WP-18B | Experience lifecycle integration | Append-only experience commit and eligibility review integrating WP-16/WP-17 references; no neural learning |
| WP-19A | [Learning-entry protocol design](../research/ANA_0_7_WP_19A_LEARNING_ENTRY_PROTOCOL.md) | v0.1 historically accepted under D-0019 for WP-20 engineering; v0.3 accepted under D-0021 for bounded WP-19B prototype, preserving source-axis/feedback/split/duplicate rules and allowing verified in-process encounter capture plus a trainable output readout |
| WP-19B | Selective online learning | **Bounded v0.1 implementation exit passed.** Trainable softmax readout, live eligible Development selector, PredictionCommitted evaluator barrier, exact batch/feedback provenance, one frozen Validation receipt, one bounded stateless-SGD update and immutable child-checkpoint commit/restore/rollback implemented and tested. |
| WP-20 | Developmental checkpointing | Immutable, content-verified checkpoints for weights, optimiser, SOE/tails, HLG contexts/trajectories, evidence/revisions, experience lineage and continuation metadata; restore/fork/rollback and gated activation |
| WP-21 | [Synthetic developmental curriculum](../research/ANA_0_7_WP_21_SYNTHETIC_DEVELOPMENTAL_CURRICULUM_PROTOCOL.md) ([exit review](../research/ANA_0_7_WP_21_EXIT_REVIEW.md)) | v0.3 scoped prototype readiness accepted under D-0021: canonical dataset/split binding, ordered manifest, F1-F4 regression baseline, matched fixed-weight controls, WP-18 lifecycle fixtures and WP-20 checkpoint support. WP-21 exact-head C++17 Release build and CTest 40/40 passed at `ae5f67e6`; broader leakage/holdout, joined full-curriculum campaign, durable historical enumeration and production resource budgets remain deferred. |
| WP-22 | Controlled learning/experience comparisons and resource/retention governance | Compare no-parameter-update and learning-enabled conditions while separating SOE historical retrieval and HLG evidence/context contributions; assess acquisition, delayed reuse, correction, composition/structural transfer and retention/forgetting; account for cumulative storage, retrieval, update, inference and checkpoint costs |

**Next ANA-0.7 sequence (current state and dependencies, reconciled 2026-12-10):**

1. **WP-20 — Developmental checkpointing:** bounded engineering exit accepted and merged in PR #17. Preserve its documented limitations; do not reopen it without a specific defect or new requirement.
2. **WP-21 — Curriculum/retention readiness:** **PASS — SCOPED PROTOTYPE READINESS** under D-0021. It is no longer the active work package. The earlier NOT PASSED / PARTIAL review remains historical and is superseded only for bounded prototype entry, not for confirmatory claims.
3. **WP-19A — Learning-entry protocol:** v0.3 is accepted under D-0021 for the bounded WP-19B prototype. The initial prototype captures verified live WP-18 projections/reviews in-process; durable cross-process historical enumeration is deferred and is not a v0.1 entry prerequisite.
4. **WP-19B — Selective learner:** bounded v0.1 implementation exit passed on PR #18. Live WP-18 Development selection, exact feedback/eligibility/reference binding, PredictionCommitted evaluator barrier, frozen Validation receipt, one bounded readout update and immutable child-checkpoint lifecycle are implemented and exercised by the WP-19B tests. Exact code-head Release/CTest, targeted ASan/UBSan, LeakSanitizer and package/install gates passed; see the final WP-19B exit review and branch evidence ledger. This is not a scientific learning-benefit result.
5. **WP-22 — Controlled comparison and resource/retention governance:** after WP-19B v0.1 implementation acceptance, freeze a dedicated experiment protocol comparing no-parameter-update and learning-enabled conditions. Separate the effects of SOE historical retrieval, HLG evidence/context and parameter updates; include curriculum acquisition, interleaving, delayed revisit, correction/revision, composition/structural transfer, retention/forgetting and full lifecycle resource costs. The current planning outline is research/ANA_0_7_WP_22_CONTROLLED_COMPARISON_PLAN.md.
6. **WP-22 execution gate:** do not run the comparison campaign merely because WP-19B is implemented. The WP-22 protocol must freeze condition matrix, hypotheses, task/split/seed identities, metrics, analysis, resource/update limits, stop/rollback rules and then receive separate explicit execution authorisation. HeldOut/confirmatory use and candidate activation remain separately gated.

WP-21 readiness runs themselves remain learning-disabled. D-0021 separately authorises only the bounded WP-19B Development-only readout prototype; it does not authorise WP-22 experiments, repeated update campaigns or candidate activation. The no-learning comparator may still preserve and retrieve experience; it is the learned parameter state that remains fixed.



**ANA-0.7 entry gate:**
1. ANA-0.6 exit gate is satisfied at one identifiable commit, including WP-09–WP-15, CI-10–CI-16, validated F1–F4 generator/oracle contracts, evaluator isolation, portable artifacts/replay and resource evidence.
2. The learning-enabled research question and protocol are separately approved, including allowed feedback, prequential ordering, held-out evaluation, leakage controls, update policy, baselines, compute budget and rollback criteria.
3. SOE tail-retention semantics and limits are specified without claiming the compressed SOE bank can exactly reconstruct arbitrary history; exact selected history is retained only through explicit bounded tail/snapshot records.
4. HLG reuse inputs and exact source/licence provenance are pinned; context/trajectory activation, novelty/abstention, evidence revision and retrieval lifecycle have testable contracts.
5. The no-learning and fixed-weight modes remain runnable and comparable; candidate learning/checkpoints cannot overwrite the accepted reference state.
6. A developmental checkpoint includes architecture/schema manifest, neural weights and optimiser state when present, SOE state/tails, HLG contexts/trajectories, evidence/revisions, task history and deterministic continuation metadata.
7. Resource budgets and CI-safe versus scheduled/manual campaign boundaries are declared before training begins.
8. The experience-preservation/checkpoint policy is explicitly approved and reconciled with a frozen ANA-0.7 experiment protocol, including encounter commit semantics, learner-visible feedback, record eligibility, batch/update policy, immutable checkpoint schema, restore guarantees and activation/rollback criteria.

D-0018 authorised the bounded WP-18A → WP-16 → WP-17 → WP-18B engineering sequence. PR #15 integrated that sequence into `main`; PR #16 subsequently reconciled the roadmap and evidence ledger. The broader learning/checkpoint entry gate below remains applicable to learning-enabled work and activation. Passing that gate authorises only the approved 0.7 scope; it does not assert learning benefit. CI success remains engineering evidence, while cumulative learning claims require task-level evaluation. The experience-preservation policy is not considered approved merely because it is present in the repository; its approval must be recorded explicitly.

## ANA-0.8 — External Data, Transfer and Generalisation (planned; entry gated)

**Purpose:** determine whether accumulated synthetic experience transfers to unfamiliar and externally sourced tasks, rather than producing competence confined to ANA's own generators.

Candidate sources include bAbI, CLUTRR, HotpotQA, MuSiQue, TimeQA, TORQUE, RULER, LongBench, LongMemEval and LoCoMo. Their presence in the registry is not approval to train on or evaluate them.

**ANA-0.8 entry gate:**
1. ANA-0.7 demonstrates reproducible cumulative experience: earlier tasks measurably support later retrieval/reuse under frozen evaluation, with retention and forgetting reported.
2. The learning-disabled structured baseline and fixed-weight semantic-aware condition remain preserved as matched references.
3. Synthetic-to-external transfer questions, task mappings, capability claims, metrics, baselines and resource budgets are preregistered before confirmatory use.
4. Every dataset has a reviewed version/release, licence and permitted-use status, provenance/checksum, original and adapted split policy, contamination assessment and preprocessing record.
5. Training, validation and held-out data remain separated; held-out labels/answer keys are unavailable to the learner and configuration-selection process.
6. Baseline access, retrieval corpus, model/pretraining status, parameter/compute budgets and tool access are matched or explicitly qualified.
7. Resource and retention costs are measured over the full developmental lifecycle, not only per-query inference.

The stage evaluates transfer, generalisation, retention, adaptation and practical cost. External benchmark adoption and ANA-E1-style confirmatory claims require their own explicit protocol and approval.

### Experience commit and learning boundary

Every completed encounter should be retained as an immutable, provenance-linked record after prediction and any permitted feedback have been separately recorded. A task without feedback may be retained as unverified experience but cannot silently become a supervised target. Learning is a separate operation over eligible records; the proposed initial 0.7 policy uses reproducible batches rather than automatic weight mutation after every task. Each accepted batch creates a new immutable developmental checkpoint. Failed candidates remain inspectable and do not replace the active checkpoint. See the linked experience-preservation policy for the full contract.

## Progression invariant across 0.6–0.8

ANA's task lifecycle must distinguish solving from learning. For each task, establish what SOE and HLG can accomplish without neural parameter updates before attributing additional value to learning. Retain prediction-before-feedback ordering, keep evaluator-only ground truth isolated, preserve negative and forgetting results, and measure accuracy/coverage/witness recall alongside latency, CPU, memory, storage and training cost. Architecture versions and developmental state versions remain independently identifiable.

## Research progression rules

- Freeze task, split, baseline, metric and resource definitions before confirmatory runs.
- Keep generator, ground-truth engine, architecture and evaluator independent.
- Use matched worlds and paired per-instance comparisons where possible.
- Report capability categories separately: retrieval, structured reasoning, temporal association, learning, prediction, generalisation and efficiency.
- Preserve negative, failed, missing and superseded evidence.
- Reopen numerical guardrails when the implemented equations, parameter domain or coupling structure changes; do not treat unresolved unrelated questions as blanket blockers.
- Never interpret CI success as task-level scientific validation.

## Historical record

Earlier ANA-0.5 intermediate checkpoint notes and pre-merge PR status were retained in the research register and prior roadmap history. They are superseded by the authoritative merged mainline checkpoint above. The final ANA-0.5 implementation and artifact audit in `research/ANA_0_5_INTEGRATION_PLAN.md` governs current status.


## ANA-0.6 design resolution and WP-09 start — 2026-12-03

The design review blockers are resolved in [ANA-0.6 Design Decisions](../research/ANA_0_6_DESIGN_DECISIONS.md). The accepted neural pathway is semantic-aware only: unchanged declared numeric observation/temporal features plus the typed semantic relation sidecar and fixed semantic projection from merged PR #9. No count-only neural variant or redundant count-only comparison will be implemented. Learning remains disabled; the relational Store remains authoritative.

Initial partition allocation is 32 development / 16 validation / 16 held-out worlds for infrastructure validation only. Answerability uses `resolved`, `no_match`, `insufficient_evidence`, `ambiguous` and `conflict`. World records use opaque IDs, logical time ticks, half-open validity intervals and append-only revisions. Artifacts use versioned JSON, append-safe JSONL and SHA-256 integrity, with runtime and evaluator-only records isolated. C++17 generators coexist with schema-matched hand-authored JSON fixtures.

**WP-09 runner/lifecycle/reproducibility and WP-10-A shared world model acceptance are complete on PR #8.** CI-10, CI-11 and the full ANA-0.5 CI-01–CI-09 regression/sanitizer/package campaign passed; artifacts were inspected and recorded in the evidence ledger. WP-10-B task/evidence/ground-truth/partition contracts are accepted: dedicated CI-11 task-contract tests passed, and the full C++17 build/CTest, regression, sanitizer, install/package and licence checks passed on validation commit `3d140fe84b7b871ce7104c0f3c174e54f39560ba`. The next package is WP-10-C: F1–F3 deterministic generators and independent oracle validation. The five-minute job target, ten-minute timeout and one-gigabyte memory ceiling remain provisional guardrails to validate, not performance guarantees. Broad resource sweeps remain scheduled/manual. ANA-E1, learning-enabled work, hierarchy and semantic-projector optimisation remain separately deferred.

 
## WP-10-C implementation checkpoint — 2026-12-03

F1 relational, F2 temporal and F3 revision generator code is now present on PR #8 at commit `ae983cf032b383df2680747fde558da29e5cc1e3`. It includes an independent small-world oracle suite, deterministic seed sweeps, explicit witness validation and world-level split isolation. F3 covers replacement, correction, retraction and reinstatement. Dedicated generator CI-11 run `47183523688` is pending; WP-10-C remains IN VALIDATION, not accepted. F4 is not to begin until the F1–F3 acceptance gate passes.


## WP-10-C bounded acceptance — 2026-12-03

The deterministic F1 relational, F2 temporal and F3 revision generator/oracle increment is accepted on commit `4bc33ce41bf4734e78c8ca67ad1ba3019b587627`. Dedicated generator CI-11 `47183963231`, full CI-01–CI-09 regression `47183963119`, WP-09 CI-10 `47183963164`, WP-10-A world-model CI-11 `47183963168` and WP-10-B task-contract CI-11 `47183963644` all succeeded on that commit. This includes full C++17 build/CTest, sanitizer, package/install and licence checks. Install manifest artifact: `15763607585`.

The accepted scope is deliberately bounded to deterministic positive relational paths, point-in-time validity, and explicit replace/correct/retract/reinstate revision histories, with independent small-world oracles, semantic witness checks and world-level split isolation. Broader ambiguity/distractor/event-ordering/conflict/late-arrival coverage remains an expansion task. F4 remains gated; these tests establish generator infrastructure correctness, not ANA capability.


## ANA-0.6 integrated protocol increment — WP-11/WP-12/WP-13

The next implementation increment combines the architecture-condition registry, independent evaluator and portable run-artifact envelope. The rationale is that fair comparisons, per-example scoring and replayable evidence must share the same condition/run/task identities.

- WP-11 establishes the seven no-learning conditions, explicit task-family applicability and matched-input/budget contracts.
- WP-12 scores structured answers and acceptable evidence witnesses independently, preserving per-example records and reconstructable denominators.
- WP-13 packages run/config/dataset/condition/evaluator identity, prediction/evaluation/trace streams and canonical checkpoint payload with SHA-256 integrity and replay identity checks.

Implementation history for the first protocol increment is tracked in [ANA-0.6 Integrated Protocol Layer](../research/ANA_0_6_PROTOCOL_LAYER.md). At that initial checkpoint, family-specific evaluator metrics, typed task/dataset import and runtime checkpoint restoration were still open. Those implementation gaps have since been closed and WP-11/12/13 accepted after the final CI campaigns, as recorded in the final checkpoint below. WP-14 resource/scaling and WP-15 CI-10–CI-16 integration remain subsequent work.


## ANA-0.6 final WP-11/WP-12/WP-13 implementation — 2026-12-03

The initial integrated protocol increment has been extended to close the remaining implementation gaps without changing ANA-0.6's frozen architecture scope.

- WP-11 now binds matched comparison sets to the exact frozen condition registry, including condition metadata and budgets. Unknown, forged, altered, incomplete and extra conditions are rejected.
- WP-12 now records family-specific path, half-open temporal, revision/supersession, ambiguity/conflict, timeout/missing-output, paired per-world uncertainty and component execution metrics. Family-level denominators and exact rates are reconstructable from per-example records.
- WP-13 now packages typed DatasetManifest, TaskInstance, EvidencePacket and GroundTruth JSON payloads in schema-v2 run artifacts. The importer validates their identities and evidence boundaries, verifies SHA-256 integrity and migrates v1 artifacts. Runtime checkpoints are versioned, decoded into the complete runtime checkpoint including trace state, and restored through the orchestrator API; legacy unversioned checkpoints are accepted and normalized.
- The C++17/CPU-first, flat-SOE, semantic-aware, learning-disabled boundary remains unchanged. No hierarchy, adaptive learning, external benchmarks or ANA-E1 scope was added.

**Implementation and validation status:** WP-11/12/13 accepted on code head f8813ac50a1b20afa220fdc39b862439170ccb8e. Dedicated CI-13/14/15 run 47199896112, full CI-01–CI-09 run 47199892859, CI-10 run 47199892954, WP-10-A/B/C/D runs 47199892858/47199892912/47199892971/47199893083 and ANA-0.4 numerical validation run 47199893055 all passed. Protocol artifact 15770404978 SHA-256 06a4805ac1efa7890c681efbbc9777fe247fb1643a5965dd722979479c3a325e. WP-14 resource/scaling, WP-15 CI integration/final exit review and the overall ANA-0.6 exit gate remain open.


### Final implementation increment — WP-14/WP-15

PR #10 is merged at main commit 670da3054e1fd82b5ab041a7953293a48b3aeb56. The coordinated continuation branch ana-0.6/wp-14-15-resource-ci-exit adds a C++ resource campaign, a versioned resource protocol, distinct CI-12 ground-truth validation, and a CI-16 family/condition resource matrix. Existing CI-10/11 and integrated CI-13/14/15 workflows are reused.

**Final status: WP-14/WP-15 accepted within the declared measurement scope.** Full CI-16 run `47214857529` passed all four independent family jobs on `cf6a83fbeac35a4094efe77445f84b1cf422873b`. Its four retained artifacts contain 924 inspected 32-column CSV records (463 measured; 461 registry/component non-applicability rows), 231 records per family. The records cover eleven one-factor axes at small/full levels, nine step-count × timestep combinations, and the composite reference profile. Path-depth timing now checks and composes every adjacent path pair. CI-01/09 run `47214870087`, CI-12 run `47214869625`, and integrated CI-13/14/15 run `47214869632` also passed on the same head. Earlier CI-10/11 WP-09/WP-10 work remains accepted and unchanged; the final full build/CTest and CI-12 independently revalidated the integrated tests and generators. See the final evidence record in the research register and branch evidence ledger.


## ANA-0.6 final acceptance — 2026-12-03

**Validation head:** `cf6a83fbeac35a4094efe77445f84b1cf422873b` on `ana-0.6/wp-14-15-resource-ci-exit`; PR #11 was subsequently merged to `main` at `4386becf7319a23f0de3ca58aad8ee7196abfaa7`.

- WP-14 full CI-16 run `47214857529`: F1 relational, F2 temporal, F3 revision and F4 combined jobs all SUCCESS. Artifacts: F1 `15777288945`, F2 `15777792802`, F3 `15777362755`, F4 `15778062647`.
- Artifact audit: 231 CSV records per family, 924 total; 463 measured and 461 explicit not-applicable rows. All 32-column records parsed, with no missing cells or malformed rows. Thirteen axes were present: eleven one-factor axes at small/full levels, a two-level composite profile, and a nine-cell temporal step-count × timestep grid.
- The path-depth workload now performs and checks all adjacent relation compositions along the generated path. The temporal grid independently crosses 12/50/100 steps with timesteps 0.001/0.005/0.01, covering horizons from 0.012 s to 1.0 s.
- Final applicable validation on the same head: CI-01/09 run `47214870087` SUCCESS; CI-12 run `47214869625` SUCCESS; integrated CI-13/14/15 run `47214869632` SUCCESS; CI-16 run `47214857529` SUCCESS. Previously accepted CI-10/11 WP-09/WP-10 campaigns remain part of the accepted baseline; final C++ build/CTest and CI-12 revalidate the integrated tests.
- Resource figures are diagnostic measurements, not architecture superiority claims. Process high-water RSS is not per-subsystem allocation; persistent-state bytes are estimates. External architecture baselines, energy and multiprocess throughput are outside this gate.
- ANA-0.6 is complete within its frozen C++17, CPU-first, flat-SOE, semantic-aware fixed-neural, learning-disabled scope. ANA-E1 and ANA-0.7 remain separately gated; hierarchy, adaptive learning, pruning/growth and ANA-0.8 external datasets are not authorised by this acceptance.


## ANA-0.7 staged engineering checkpoint — 2026-12-07

WP-18A, WP-16, WP-17A/WP-17B and WP-18B have accepted engineering records and exact CI evidence in the [branch evidence ledger](../research/BRANCH_EVIDENCE_LEDGER.md). WP-18B implementation/exit records: [implementation](../research/ANA_0_7_WP_18B_IMPLEMENTATION_RECORD.md) and [exit review](../research/ANA_0_7_WP_18B_EXIT_REVIEW.md). PR #15 is merged; WP-18B engineering acceptance and limitations remain as recorded in its exit review.

WP-18B binds WP-16 historical references to exact indexed encounter records and WP-17 context/trajectory references to exact source records with explicit encounter-to-HLG sequence mappings. It records reference eligibility separately and rejects learning eligibility under the current authorisation. The integration journal is separate from the accepted WP-18A journal; the two journals are not an atomic transaction. WP-17 context/trajectory payloads remain in-memory, so the WP-18B journal preserves reference identity/lineage but does not provide restart-time HLG payload recovery.

**Validation:** C++17 Release configure/build passed and the full CTest suite passed **33/33** on commit `170d5832128703014626b2a3da26fe111fd45bda`, CI run [47872409190](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47872409190), artifact `16084116529` (SHA-256 `5cb10a6c5d050c152f237ea79037b216306ee2561b1773e7c273255a16a90d2d`). This is engineering acceptance only; the ANA-0.7 learning/checkpoint entry gate remains closed.


## WP-19A and WP-20 continuation — 2026-12-09

D-0019 accepts the WP-19A learning-entry design as the engineering input for WP-20 only. WP-20 has a bounded SHA-256 checkpoint store/API implementation with a successful 34/34 CTest run at exact commit c3b9fba89cb330f149a9e1582de166d3a83de5ac (CI run 48282484230, artifact 16273276764). This is not the WP-20 exit: production HLG context/trajectory payloads remain in-memory, and the full WP-16/WP-18 journal closure, clean-process baseline restore and authenticated activation governance remain to be completed. WP-21 remains sequenced after WP-20 acceptance; WP-19B remains separately authorised only.


WP-20 continuation update: WP-17 derived-record binary checkpoint codec is implemented and validated at commit 27b484f1b02e1062b0c0cdb90fb99160a7e78964 (CI 48284139185, 34/34 CTest, artifact 16271429780). It rehydrates context/trajectory/invalidation records against the same verified EvidenceGraph. It does not independently persist/reconstruct the underlying SyntheticWorld or trusted host access/sequence maps. WP-20 overall exit remains open; WP-21 is not started until that gate passes.


WP-20 HLG source-graph closure update: checkpoint bundle v2 now serializes the source SyntheticWorld, trusted evidence access-class assignments, observation-sequence map, contexts, trajectories and correction invalidations. A child process reconstructs a fresh EvidenceGraph and ContextLedger from the persisted bundle. Validated at commit e0d2916b43cbecf0e6f8ab1357b7c6dc79fe6245, CI run 48407044995, C++17 Release and 34/34 CTest; artifact 16336715197 (SHA-256 93543897acd8336acc5dec0c7b8b7b54344dc5ce995c269d81d56cdf8bb31fc8). This closes the HLG serialization/rehydration sub-gate for the fixture; WP-20 overall remains open on SOE, experience-journal, baseline and governance closure.


WP-20 checkpoint lineage update: tested against the real WP-16 HistoryIndex/SnapshotStore and WP-18A/WP-18B journal APIs. A separate process reopened the exact selected SOE snapshot using the checkpoint-bound retrieval receipt, tail manifest and history-index digest; it also restored and chain-verified the WP-18A lifecycle and WP-18B integration journals, with exact journal SHA-256 values bound into the checkpoint. Validation: commit 949321c18dec6c6e492db4458c1db3ef4b766345, CI 48408483369, C++17 Release, 34/34 CTest; artifact 16337250919 (SHA-256 6996739606cf7580319e958f90f766a6e7fb47ae4586036fb5c075e34f1934d8). These fixture-level restart sub-gates pass. Checkpoint-aware SOE GC pinning, WP-18 writable resume/cross-journal atomicity, continuation completeness, actual ANA-0.6 baseline restore, activation governance and resource evidence remain open.


WP-20 SOE retention update: WP-16 HistoryIndex now records checkpoint pin/release events. Pinned record IDs cannot be tombstoned, and snapshot/history payload garbage collection treats pinned digests as live. Pin count and pinned bytes are included in index resource statistics. A clean-process test confirms pin persistence, tombstone rejection and GC protection; explicit retirement releases the pin. Validation: commit afc50ac0d1aa3bb59e601ba766f1b39d88fcf1ea, CI 48409272270, C++17 Release, 34/34 CTest; artifact 16338081434 (SHA-256 5b171aa8fec0f02af04599d339bc32be1502d4e3eab09408d925738bb5908fd2). Pin and checkpoint manifest remain separate journals, so crash reconciliation of orphan pins remains open.

## WP-20 continuation — 2026-12-10

WP-20 now includes read-only reconciliation inventory across WP-20 manifest IDs and WP-16 checkpoint-pin IDs. The inventory classifies orphan pins and manifests lacking pins; corrupt manifests fail closed. The test confirms an orphan can be retired only with an explicit decision-record ID and versioned retention policy, without disturbing the committed checkpoint's pin. This is not automatic crash recovery or cross-journal atomicity.

Fixture-level resource instrumentation records 26,021 logical payload bytes, 26,021 unique payload bytes across 9 objects, a 2,325-byte canonical manifest, 4,802 μs store time and 718 μs restore-payload verification time. These measurements are specific to the exercised fixture and are not production performance budgets or peak-memory measurements.

Validation: tested commit `06783ee099f1f07b14fec7aa1adc97e7a16f3714`, CI run [48446176299](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48446176299), C++17 Release and complete CTest **34/34 PASS**, artifact [16354077103](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48446176299/artifacts/16354077103), SHA-256 `635eceb9e543bf33f040c41f189b6ffcf974986da225e97df12a554e143920d1`.

WP-20 overall exit remains open. Exact SOE-tail-to-pin set reconciliation, automatic orphan-pin recovery, WP-16/WP-20 atomicity, WP-18 writable resume/cross-journal recovery, complete production scheduler continuation, authenticated activation authority, schema/recovery hardening and production resource budgets remain exit items. WP-21 and WP-19B remain gated behind WP-20 acceptance and separate authorisation.

## WP-20 experience-lineage continuation — 2026-12-10

WP-20 clean-process restore now reconstructs typed WP-18A LifecycleEvent and WP-18B IntegrationEvent sequences from the exact journal bytes bound into the checkpoint. The readers verify digests, sequence continuity, encounter/stream identity, event-chain order and WP-18B commit-before-review. Verification-only journal checks remain streaming. This is read-only reconstruction; non-empty journal writer resume, mutable projection reconstruction and atomic cross-journal commits remain unsupported.

Validation: tested commit `3f92f5c88d8cab2902d9d901e356a745128ffec8`, CI run [48447462406](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48447462406), C++17 Release, complete CTest **34/34 PASS**, artifact [16354622974](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48447462406/artifacts/16354622974), SHA-256 `9df7fc9bcb05a42f63a733e19452ab253f48f9e9e79b084ee48b8a05d2bea96c`.

WP-20 overall exit remains open. WP-21 curriculum/retention readiness and WP-19B selective learning implementation remain gated behind WP-20 acceptance and separate explicit authorisation.

## WP-20 exact history-pin restore gate — 2026-12-10

The checkpoint store now validates canonical SOE-tail and retrieval-receipt digests, compares exact tail member record IDs against the WP-16 HistoryIndex pin set, and requires this check before learning-disabled runtime restore. Missing or extra pins reject restore. Orphan pins are classified and require explicit audited retirement; no automatic cleanup or atomic cross-journal transaction is claimed.

Validation: tested commit `7426a915701cbef79953f423f7c8219d4df66965`, CI run [48448550617](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48448550617), C++17 Release, complete CTest **34/34 PASS**, artifact [16355022567](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48448550617/artifacts/16355022567), SHA-256 `ef12fb0dd43f19a9e018e45352fd44b133eb8612dd41e80f9ef01ee5f12f5c96`.

WP-20 overall exit remains open; writable WP-18 resume, cross-journal recovery, production scheduler continuation, authenticated activation, interrupted-publication recovery and production resource budgets remain outstanding.

## WP-20 interrupted-publication inventory — 2026-12-10

The checkpoint store now inventories content-verified orphan payload objects that can remain when a payload is written but its manifest is not published. It verifies every committed manifest and referenced payload first, then validates orphan object path prefixes and SHA-256 contents. The test confirms an unreferenced object is reported and corrupted bytes are rejected. This is read-only inventory; no object deletion, temporary-file cleanup or automatic recovery is claimed.

Validation: tested commit `dea95cdc4bc3d4df44a10cb6e605e4e8c01f76ff`, CI run [48449206506](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449206506), C++17 Release, complete CTest **34/34 PASS**, artifact [16354144478](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449206506/artifacts/16354144478), SHA-256 `4682275cdf7268c2d034c0d15c449ff96a75f2b729170fb6fe67cdbd88ace42d`.

WP-20 overall exit remains open. Object cleanup/GC, writable WP-18 resume, cross-journal recovery, production scheduler continuation, authenticated activation, schema compatibility and production resource budgets remain outstanding.

## WP-20 temporary-file recovery inventory — 2026-12-10

A separate checkpoint-root inventory now records temporary files by relative path, size and SHA-256, while the orphan-object inventory excludes temporary files and checks content-addressed objects independently. Tests cover partial object, manifest and active-pointer files. This provides visibility into interrupted writes but does not delete temporary files or perform automatic recovery.

Validation: tested commit `2a102e860457ab528a94befea6db24a48b58d146`, CI run [48449704246](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449704246), C++17 Release, complete CTest **34/34 PASS**, artifact [16355884841](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449704246/artifacts/16355884841), SHA-256 `1c992eaf87c16607f8ffe7f7bd8b6f1fa33a34c27273667b56c0f704eeadb637`.

WP-20 overall exit remains open. Temporary-file cleanup, orphan-object GC, atomic multi-file recovery, writable WP-18 resume, cross-journal recovery, production scheduler continuation, authenticated activation and production resource budgets remain outstanding.


## WP-20 baseline restore evidence update — 2026-12-10

The clean-process checkpoint test now restores the accepted ANA-0.6 semantic-aware fixed-weight processor and learning-disabled runtime. It reconstructs the processor/runtime in a separate process, reopens the WP-16 HistoryIndex, verifies exact parameter identity and SOE/orchestrator state, and rejects incompatible restore before mutating runtime state.

Validation: tested commit `2a102e860457ab528a94befea6db24a48b58d146`; WP-20 CI [48449704246](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449704246) SUCCESS; C++17 Release; complete CTest **34/34 PASS**; artifact [16355884841](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449704246/artifacts/16355884841), SHA-256 `1c992eaf87c16607f8ffe7fbd8b6f1fa33a34c27273667b56c0f704eeadb637`.

This closes the baseline-restore sub-gate for the exercised ANA-0.6 configuration only. WP-20 remains open; writable WP-18 journal continuation and production scheduler continuation are the next functional blockers. Learning and checkpoint activation remain separately gated.


## WP-20 exit review — 2026-12-10

WP-20 remains **IMPLEMENTATION IN PROGRESS — EXIT NOT MET**. All nine PR workflows passed at the previously validated head `987e7c59de12fe02ee72c2d3815a18e372ea4b01`, but two functional continuation gates remain unimplemented:

- WP-18A/WP-18B writable journal restart and mutable projection reconstruction: current writers reject non-empty journals; typed readers are read-only, and complete projections are not restored. The WP-18A RECEIVED payload also omits provenance fields required for lossless replay.
- Production scheduler continuation: current scheduler metadata is manually constructed by the fixture; no production task-provider/ExperimentRunner cursor consumes it to restore and dispatch the next task.

The WP-18 verification helpers buffer complete JSONL files in memory; they do not retain event vectors in verification-only mode, but they are not streaming-memory verification. See section 20 of the WP-20 protocol for the full exit review and required tests. Keep PR #17 open and WP-19B gated; no learning or activation is authorised.


## WP-20 developmental exit accepted — 2026-12-10

WP-20 has passed its bounded developmental implementation exit on PR #17. The prior “WP-20 overall exit remains open” notes above are historical snapshots and are superseded by this entry and the final review in [the WP-20 protocol](../research/ANA_0_7_WP_20_DEVELOPMENTAL_CHECKPOINT_PROTOCOL.md).

The two continuation gates are implemented and CI-validated:
- WP-18A explicit schema-v2 Resume rebuilds the lifecycle projection and identity indexes under a single-writer lock; it appends only after a committed/reviewed boundary and rejects incomplete encounters. Legacy schema-v1 journals remain read-only.
- WP-18B explicit Resume reconstructs canonical reference-bundle and review projections; it supports append-after-restart and recovery of a committed bundle whose review was interrupted.
- The production ExperimentRunner consumes the generated task-provider cursor and validates provider/generator/dataset/split/source/config/condition identity before dispatch. A clean child process restores and dispatches the next task, matching an uninterrupted control's task identity, input fingerprint and deterministic seed.
- WP-20 full C++17 Release build and CTest **35/35 PASS** at tested code head `6b734e2db96dd441502b81c3459f43e98161e12d` ([CI 48538088653](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48538088653), [artifact 16401322355](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48538088653/artifacts/16401322355)).
- WP-18A, WP-18B and WP-16 full regression workflows passed at the same code head.

The exit is bounded. WP-16/WP-20 and WP-18A/WP-18B journals are not one atomic transaction; orphan pins/objects/temp files are inventoried but not automatically cleaned; interrupted WP-18A encounters cannot resume under the same identity; resumed scheduler segments use a fresh output directory and are not automatically aggregated; schema migration, authenticated activation governance, production-scale resource budgets and per-operation peak RSS remain unsupported. ANA-0.6 remains the frozen learning-disabled baseline. No training, optimizer update or production checkpoint activation is authorised. WP-19B remains gated behind WP-21 curriculum/retention readiness and separate explicit authorisation.


## WP-19B readout/update/checkpoint tranche — 2026-12-10

The first implementation tranche is present in `include/ana_learning.hpp` and `src/ana_learning.cpp`. It provides a deterministic softmax task-output readout over the fixed ANA representation, WP-18A PredictionData output, one bounded stateless-SGD update, and immutable candidate-checkpoint commit/restore/rollback. The candidate stores readout/update state in its optimizer-state payload; the parent neural payload and base parameter version remain identical. The WP-19B CTest fixture demonstrates an actual parameter change and exact candidate restoration.

Exact-head WP-21 evidence: run [48646139930](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48646139930), C++17 Release, **40/40 CTest passed**; artifact [16456552580](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48646139930/artifacts/16456552580).

Still open: connect batches to verified live WP-18 Development projections and exact authorized feedback/eligibility events; integrate the PredictionCommitted evaluator barrier; produce one frozen Validation receipt. The current fixture examples prove the actual readout/update/checkpoint mechanism but do not establish an end-to-end curriculum learning campaign or learning benefit. ANA-0.6 remains frozen; candidate activation and HeldOut training remain prohibited.


**Historical roadmap note:** earlier sections that state WP-19B is unauthorised or gated behind WP-21/WP-19A v0.2 are historical snapshots. They are superseded by D-0021 and the current WP-19B protocol/implementation record above. This supersession authorises only the isolated readout update; it does not authorise base-model updates or candidate activation.


## WP-19B v0.1 bounded implementation exit — 2026-12-11

WP-19B v0.1 has passed its bounded implementation exit. The final code head reviewed for implementation evidence is `630bae6b6da392d88993ea3f945e4b3cc0ad4029` on PR #18. PR #18 subsequently passed 11/11 applicable PR workflows and 17/17 individual check runs on head `8ba1d4043e4521aa8bdb225c5fab48e4e096a381` and merged to `main` at `f93c2678c6158dacdd85d9424c467ee01e789a63`. The exact-head WP-21 workflow [48682440669](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669) passed all three jobs: C++17 Release all-target build and **41/41 CTest**, targeted WP-19B ASan/UBSan **2/2**, targeted LeakSanitizer **2/2**, and Release package/install interface verification. See [WP-19B Exit Review](../research/ANA_0_7_WP_19B_EXIT_REVIEW.md) for acceptance criteria, evidence artifacts and claim boundaries.

The exit is strictly an implementation pass. The readout is the only trainable component; ANA-0.6 representation weights, bytes and parameter version remain unchanged. The candidate is an immutable experimental child and is never activated. HeldOut remains sealed. No multi-task developmental campaign, retention/forgetting benefit, transfer, generalisation or architecture-superiority claim is established. WP-22 still requires a frozen protocol and separate explicit execution authorisation.


## WP-19B repository integration — 2026-12-11

WP-19B v0.1 bounded implementation exit is accepted; see the final exit review. PR #18 remains the single review vehicle and has been marked ready for review. The final documentation reconciliation is covered by branch workflow [48683560971](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48683560971): Release/full CTest and package/install jobs passed; sanitizer hardening was still running when this note was added. Merge only after all applicable PR checks pass on the final head and GitHub reports the PR mergeable. WP-22 remains a planning stage requiring a separate frozen protocol and explicit execution authorisation.


**Post-merge verification — 2026-12-11:** PR #18 is closed/merged. The merge commit `f93c2678c6158dacdd85d9424c467ee01e789a63` is the verified `main` head. All 11/11 PR workflows and 17/17 check runs passed at PR head `8ba1d4043e4521aa8bdb225c5fab48e4e096a381`. WP-19B is closed at the bounded implementation level only; WP-22 remains planning-only and requires its own frozen protocol and explicit execution authorisation.
