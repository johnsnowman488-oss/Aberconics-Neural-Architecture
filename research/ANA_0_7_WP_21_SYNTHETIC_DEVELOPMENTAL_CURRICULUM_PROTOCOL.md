# ANA-0.7 WP-21 — Synthetic Developmental Curriculum and Retention Readiness

**Protocol ID:** ANA-07-WP21-CURRICULUM-01  
**Version:** 0.3  
**Status:** ACCEPTED SCOPED PROTOTYPE-READINESS BASELINE under D-0021  
**Scope:** deterministic sequential curriculum, split isolation, learning-disabled baselines and the minimum readiness evidence for a bounded WP-19B prototype; confirmatory retention/transfer validation remains separately gated  
**Dependencies:** accepted ANA-0.6 task/world/evaluator contracts; WP-16/17/18 experience interfaces; WP-19A design v0.1; WP-20 bounded checkpoint implementation

## 1. Purpose and claim boundary

WP-21 establishes a reproducible synthetic curriculum and the test fixtures needed to evaluate sequential acquisition, delayed retrieval, retention/forgetting, correction, composition and transfer before WP-19B is considered.

WP-21 is a **readiness and baseline work package**. Its implementation may generate deterministic task sequences, execute learning-disabled/fixed-weight controls, validate evaluator and split behavior, and preserve reproducible artifacts. It must not perform neural parameter updates, optimiser steps, learner activation, developmental checkpoint activation or learning-enabled comparisons.

A WP-21 pass means that the curriculum, splits, metrics, baseline fixtures and analysis rules are executable and frozen. It does not show that ANA learns, remembers across tasks, transfers, generalises or benefits from parameter updates. Those claims require a separately authorised WP-19B protocol and execution.

ANA-0.6 remains the independently runnable, frozen learning-disabled reference throughout.

## 2. Normative inputs and precedence

This protocol is constrained by:

- `AGENTS.md` — ANA Research Operating Policy, especially research lineage, frozen protocols, leakage, fair comparisons, reproducibility, claim boundaries and computational accounting;
- `research/ANA_0_6_SYNTHETIC_TASK_SPEC.md` — F1–F4 task-family, world-level split, independent oracle, witness, matched-world and task-family acceptance contracts;
- `research/ANA_0_6_WORLD_MODEL_CONTRACTS.md` and the task/evaluator implementation in `include/ana_task.hpp`, `include/ana_task_generators.hpp`, `src/ana_task_generators.cpp`;
- ANA-0.6 task generator/oracle tests and the accepted ANA-0.6 learning-disabled runtime;
- `research/ANA_0_7_WP_19A_LEARNING_ENTRY_PROTOCOL.md` — learning-unit, feedback, eligibility, batch-manifest and candidate rejection design;
- accepted WP-16, WP-17A/WP-17B, WP-18A/WP-18B and WP-20 protocols, exit records and limitations;
- `research/ANA_0_7_EXPERIENCE_PRESERVATION_AND_CHECKPOINT_POLICY.md`, while preserving its PROPOSED status and approval boundary.

If a proposed curriculum choice conflicts with an accepted contract or a recorded limitation, the accepted contract/limitation prevails. Missing runtime capability must be reported as missing, not inferred from a fixture or a protocol statement.

## 3. Curriculum units and task-family coverage

The curriculum unit is a generated `TaskInstance` with its permitted `EvidencePacket`, linked evaluator-side to its canonical source world, `GroundTruth`, world-level split manifest and generator provenance. Runtime-facing inputs must never contain answer keys, acceptable witness sets, split labels, hidden world truth or generator state.

The curriculum covers the existing four task families:

- **F1 relational:** direct lookup, multi-hop composition, multiple paths, distractors, ambiguity, conflict and no-result cases.
- **F2 temporal:** point-in-time validity, event/observation-time separation, interval boundaries, gaps, overlaps, out-of-order observations and historical queries.
- **F3 revision:** replacement, correction, retraction, reinstatement, late evidence, multi-generation lineage, unresolved conflict and no-predecessor-resurrection.
- **F4 combined:** relational composition after revision resolution and temporal filtering, including competing paths and abstention.

F4 is not an independent substitute for F1–F3. Its fixtures must be derived only after the relevant F1–F3 generator/oracle contracts are validated. Existing generator tests and their seed sweeps are prerequisites, not proof that a sequential curriculum has been validated.

Difficulty must remain a vector of declared axes from the ANA-0.6 task specification. Curriculum fixtures vary one or a small declared subset of axes per contrast. A single opaque easy/medium/hard label is insufficient for diagnosing failures.

## 4. Curriculum phases and sequence contract

The curriculum manifest shall define an ordered sequence with stable phase and encounter identities. The initial readiness design uses these phases:

1. **Entry baseline:** evaluate each task family before any sequential exposure. Preserve per-encounter predictions, answer/witness scores, abstention and resource records.
2. **Family acquisition blocks:** present controlled F1, F2 and F3 sequences independently; introduce F4 only after its prerequisite family fixtures pass.
3. **Interleaved sequence:** interleave family encounters to expose ordering and interference effects without changing the underlying task/world identities.
4. **Delayed revisit:** revisit selected earlier encounters after a declared number of intervening encounters and record retrieval and answer/witness correctness. The exact delay schedule is frozen in the machine-readable curriculum manifest, not improvised by the runner.
5. **Correction/revision sequence:** present original evidence, append correction/retraction/reinstatement evidence in its declared observation order, and test both current-state resolution and historical trace preservation.
6. **Composition/structural transfer:** test declared combinations and held-out structural motifs. Name/entity randomisation alone is instance generalisation, not structural transfer.
7. **Post-sequence retention audit:** replay the predeclared earlier-task probes and compare with their entry-baseline records using the same task, permitted evidence, adapter and scoring contract.

The sequence manifest must record the exact ordered encounter IDs, task IDs, world IDs, generator/version, seeds, task-family and difficulty vectors, split identity (evaluator-side only), phase, delay/intervening-count definition, permitted evidence fingerprint, expected evaluator fingerprint and parent protocol version.

The manifest must be deterministic for a fixed source commit, generator version, seed schedule and configuration. If any component is nondeterministic, every nondeterministic input must be recorded and the run must not be described as bitwise reproducible.

No numeric curriculum size, delay length, retention horizon or resource ceiling is invented by this design. These values must be selected from fixture feasibility and frozen in the WP-21 implementation addendum before the readiness campaign. Do not tune them against held-out outcomes.

## 5. Split construction and leakage controls

Splits are assigned at the **canonical world level**, never by random task row. A world and all derived tasks, variants, revisions and matched probes belong to exactly one split.

- **Development:** generator debugging, interface development and fixture construction.
- **Validation:** predeclared protocol/adapter checks and metric/fixture verification only during WP-21. For a future WP-19B protocol, validation may serve a frozen pass/fail acceptance role only; it must not be used for gradient/update batches, hyperparameter tuning, threshold adjustment or choosing among candidates.
- **Held-out:** sealed structural and instance probes; no tuning, curriculum redesign, generator parameter selection or candidate selection may use their outcomes. Confirmatory outcomes remain sealed until the candidate and analysis plan are frozen.

The dataset manifest is the trusted source of split assignment. Split labels and hidden world truth remain evaluator-side and must not be copied into `TaskInstance`, `EvidencePacket`, learner-visible experience, logs supplied to ANA or batch inputs.

Required adversarial checks:

- duplicate world IDs or fingerprints across splits are rejected;
- tasks derived from one world cannot be assigned to different splits;
- opaque IDs, labels, evidence order and generator iteration order do not encode answer, role, split or difficulty;
- removing or changing evaluator-only fields cannot change the runtime packet;
- held-out answer keys and witness sets are inaccessible from runtime-facing objects and artifacts;
- validation/held-out outcomes are not fed back into task selection or subsequent encounter inputs;
- matched comparisons use the same world, task, evidence, query, split, seed and scoring contract.

A split-integrity test failure invalidates the affected campaign; it is not a low model score.

## 6. Baseline conditions and fairness

WP-21 readiness runs only authorised no-learning conditions. At minimum, the implementation must preserve:

- the accepted ANA-0.6 learning-disabled full-runtime reference;
- the corresponding fixed-weight neural condition where the task/input adapter is applicable;
- structured relational/SOE conditions only where the ANA-0.6 task specification declares them meaningful.

Do not force every architecture condition onto every task family. Each condition must declare visible evidence, temporal update/read opportunities, relational query/composition access, memory/parameter budgets, preprocessing, runtime cost and applicability rationale.

For matched comparisons, all conditions receive equivalent permitted information and evaluation opportunities. Any adapter difference is documented and tested for hidden-answer leakage. A relational-only rule engine is a structured execution floor, not a learned comparator. A fixed neural processor with a semantic sidecar remains fixed-weight; it is not evidence of learned semantic understanding.

No trainable variant is executed under WP-21. No candidate is selected or activated.

## 7. Metrics and operational definitions

All metrics are computed from preserved per-encounter records and evaluator-side truth. Report family, phase, split, seed, condition and difficulty-axis breakdowns; do not report only a pooled score.

### 7.1 Task correctness and evidence quality

- **Exact answer accuracy:** fraction of resolved tasks whose complete required answer elements match.
- **Answer-element coverage:** correctly supplied required answer elements divided by required answer elements.
- **Witness recall:** required/acceptable supporting evidence recovered by the answer divided by the evaluator-defined acceptable witness evidence, using the declared alternative-witness rule.
- **False-witness rate:** returned evidence not belonging to any acceptable sufficient witness set, under the evaluator's declared set semantics.
- **Status accuracy:** correct distinction among resolved, ambiguous, conflict, insufficient-evidence and no-match outcomes.
- **Abstention quality:** correct abstentions on unanswerable/ambiguous cases and inappropriate abstentions on answerable cases, reported separately.

Answer-string match alone is not full correctness when witness or path validity is required.

### 7.2 Acquisition

For readiness baselines, acquisition is the predeclared performance profile across the first exposure to each family/phase. It establishes the starting reference only. WP-21 must not label a difference between separate no-learning task instances as learning or improvement from experience.

A future WP-19B protocol may define post-exposure acquisition deltas against this frozen entry baseline, using matched probes and separate authorised learning runs.

### 7.3 Delayed retrieval

For each delayed probe, report exact answer/status and witness metrics, the number of intervening encounters, elapsed logical sequence position, retrieval source/reference availability, and whether the probe's permitted evidence is identical to its entry version.

Separate:
- retrieval from current permitted evidence;
- retrieval requiring exact WP-16 selected historical tail/snapshot references;
- retrieval of a corrected/current assertion with its historical lineage.

Do not treat compressed SOE state as a lossless transcript. Do not claim durable HLG payload retrieval where the accepted WP-17/WP-20 limitations do not support it.

### 7.4 Retention and forgetting

For a matched earlier-task probe (i), define the descriptive retention delta as:

[
\Delta_i = S_{i,post} - S_{i,entry}
]

where (S) is a predeclared score (answer correctness and witness correctness reported separately) on the same task, condition, adapter and evidence contract. Report the per-probe distribution and family-level aggregates; do not hide regressions behind an overall mean.

Define descriptive forgetting as a negative retention delta. Also report task-status regressions, false-witness increases and loss of provenance/retrieval availability. In WP-21 these are baseline stability measurements only; they do not imply parameter learning or catastrophic forgetting.

### 7.5 Correction and contradiction handling

Measure:
- correct current-state answer after correction/retraction/reinstatement;
- correct historical answer for the pre-correction as-of point;
- correct identification of unresolved ambiguity/conflict;
- no resurrection of superseded predecessors;
- preservation of original prediction/evidence and append-only correction lineage;
- correct provenance/witness linkage before and after correction.

### 7.6 Composition and transfer

Report F4 multi-hop answer and witness correctness, temporal consistency, revision-before-time-filter ordering and abstention on insufficient evidence. Separate:
- instance generalisation to new IDs/labels under familiar structures;
- structural generalisation to motifs/compositions held out at the world level.

A random rename or new seed using the same template is not structural transfer.

### 7.7 Resource and operational metrics

Record encounter count, wall time, CPU/runtime where available, retrieval operation count and bytes, selected-tail bytes, HLG reference/payload availability, experience record bytes, checkpoint bytes/store/restore time, and process-level memory observations with their exact measurement semantics.

Do not report WP-16 working-set estimates or process-lifetime RSS high-water samples as per-operation peak RSS. WP-17 estimated byte accounting and in-memory context/trajectory payloads must retain their documented caveats. Resource limits are frozen before the readiness run; failed/retried work is included in accounting.

## 8. Experience and feedback ordering

Every sequential encounter used to exercise experience integration must preserve the WP-18 lifecycle ordering:

1. receive task identity and provenance;
2. seal learner-visible evidence;
3. commit prediction before feedback;
4. record only permitted feedback after prediction;
5. commit experience and eligibility review with complete resolvable WP-18A/WP-18B lineage.

Evaluator-only truth, hidden witnesses, split labels and generator internals are never feedback merely because the evaluator possesses them. A no-feedback encounter remains unlabelled and cannot be treated as a supervised target.

Because WP-18A/WP-18B are separate journals and not cross-journal atomic, any partial/unresolved association must be classified and excluded from future learning-unit fixtures. WP-21 may test this exclusion behavior but must not repair or silently reinterpret incomplete records.

## 9. Reproducibility and artifact contract

Each readiness run must preserve:

- protocol ID/version and curriculum-manifest schema/version;
- source commit and clean/dirty status;
- generator, task, evaluator and runtime versions;
- dataset manifest and world fingerprints;
- exact ordered encounter manifest and all seeds;
- condition/adapter/configuration identity and budgets;
- raw predictions, abstentions, witnesses and per-encounter scores;
- evaluator-only answer key/witness artifacts in a separate protected stream;
- experience, SOE retrieval and HLG lineage references where applicable;
- resource logs, failures/retries and test output;
- summary metrics with analysis script/source version and deterministic recomputation check;
- artifact digests and a conclusion stating what the evidence does and does not support.

A summary without raw per-encounter records and enough evaluator-side data to recompute the metrics is insufficient.

## 10. Current implementation audit and open readiness gaps

The WP-21 implementation now includes:
- an evaluator-side ordered curriculum manifest with task/world/evaluator fingerprints, phase ordering, delayed/post-sequence revisit identity checks, explicit condition/adapter identity and a five-axis deterministic complexity vector (max reasoning depth, permitted fact count, temporal fact count, revision count, permitted evidence count); these are reproducibility descriptors, not empirically calibrated difficulty scores;
- an embedded canonical ANA-0.6 DatasetManifest; the curriculum validator verifies its fingerprint, each encounter's world ID and world fingerprint, and exact development/validation/held-out assignment; a canonical JSON manifest artifact preserves the exact order and split partitions;
- score aggregation and descriptive entry/post retention deltas with denominator and invalid-count checks;
- a separate F4 structural-transfer generator using a four-edge employment → subsidiary-parent → corrected ownership → management motif, with a decoy former-parent path that requires revision resolution, plus an independent direct-world oracle and deterministic 128-seed fixture covering witness lineage, temporal boundary and ambiguity;
- a seven-encounter learning-disabled orchestrator stability probe using the exact fixed-weight parameter/version identity from the accepted ANA-0.6 semantic runtime fixture; it verifies unchanged parameter payload/version and deterministic outputs/final checkpoint over replay.

These are **bounded engineering fixtures, not a WP-21 readiness pass or scientific transfer evidence**. The following gaps remain open:
- The paired runtime probes are dispatched from exact matched manifests and preserve per-encounter identity/fingerprint/runtime diagnostics plus final checkpoints. They still do not produce task-level answer predictions or a complete prediction/evaluator scoring artifact set; they check runtime plumbing, fixed-weight immutability and adapter influence only, not task-answer capability or learning benefit.
- A dedicated WP-21 lifecycle fixture now exercises four generated task families through the real WP-18A/WP-18B journals. It verifies prediction-before-feedback event ordering, explicit feedback authorisation, exact experience-commit binding, reference bundle/review ordering, no-reference declarations, incomplete-reference deferral, an unreviewed partial bundle, and rejection of retroactive WP-18B integration after WP-18A eligibility review. This fixture is not yet joined into the same manifest-driven runtime campaign, and WP-18 still lacks a read-only historical learner-projection/bundle-review enumerator for safe batch selection.
- The new structural motif is a deterministic synthetic fixture in the repository, not a blinded confirmatory holdout. It demonstrates that the fixture/oracle contract can express a distinct graph structure; it does not establish generalisation or transfer by ANA.
- The five-axis difficulty vector is a deterministic task-complexity descriptor, not an empirically calibrated difficulty scale; no psychometric or capability ranking is claimed. Current score observations are aggregate booleans/counts. A production campaign still needs raw per-encounter task predictions, status, answer elements, alternative-witness and evaluator records sufficient to recompute all declared metrics independently.
- The validator binds encounter split labels to the canonical dataset manifest, but broader adversarial leakage tests (ID/position shortcuts, evidence-order shortcuts and forbidden metadata exposure) remain to be completed.
- No production-scale resource budget or per-operation peak-memory evidence is established. Existing WP-16/WP-17 measurement limitations remain binding.

The WP-21 gate remains open until these items are implemented or addressed by a versioned, justified protocol amendment before the readiness campaign. A protocol checklist or synthetic placeholder adapter is not a substitute for exercising the production learning-disabled runtime and actual WP-18 journals where the criterion requires it.

## 11. WP-21 implementation acceptance and exit criteria

WP-21 may receive **READINESS_PASS** only when all of the following are evidenced:

1. The versioned curriculum manifest represents all phases and exact encounter order, seeds, generator identities, difficulty vectors and evaluator-only split membership.
2. F1–F3 generator/oracle contracts pass their accepted family checks; F4 is used only after its prerequisites pass.
3. World-level split isolation and adversarial leakage tests pass.
4. Matched-world/condition pairing is demonstrated with equivalent permitted information and recorded adapter differences.
5. Entry, delayed-retrieval, post-sequence retention, correction and composition/structural-transfer probes are present and deterministically reproducible.
6. Metrics above are implemented with unit tests for denominators, alternative witnesses, abstention, no-match, ambiguity and missing/invalid records.
7. The accepted ANA-0.6 learning-disabled baseline and fixed-weight controls execute without parameter or optimiser mutation; exact parameter identity is checked before/after.
8. Experience prediction-before-feedback ordering and incomplete cross-journal exclusion are tested where the relevant runtime interfaces permit; unsupported orchestration is documented rather than mocked as production behavior.
9. Raw per-encounter/evaluator artifacts, fingerprints, resource records and analysis outputs are preserved and independently recomputable.
10. Full applicable C++17 build, complete CTest and dedicated WP-21 CI pass at the exact reviewed head.
11. A WP-21 exit review records limitations, claim boundaries, exact evidence identities and the readiness disposition.

A missing item yields PARTIAL or NOT_READY, not a waived criterion. A valid negative or inconclusive baseline is still useful evidence and must be recorded without changing acceptance criteria after observing results.

## 12. WP-19A cross-check required before WP-19B

WP-21 exit does not automatically make WP-19A sufficient. Before WP-19B, a versioned WP-19A review/addendum must resolve these items against the actual WP-21 schemas and fixtures:

- exact mapping from WP-21 encounter/evaluator manifest to the WP-19A committed-experience learning unit;
- explicit validation semantics: resolve WP-19A v0.1's ambiguity between "validation excluded from tuning" and "permitted validation use". The conservative default is validation for frozen pass/fail acceptance only, never gradient/update input, hyperparameter/threshold tuning or selection among candidates; held-out/confirmatory data are excluded from all tuning and candidate selection;
- reconcile the WP-19A eligibility vocabulary with the implemented WP-18 types: WP-18 stores integrity as VALID/INVALID/INCOMPLETE and retrieval/learning access as ELIGIBLE/DEFERRED/EXCLUDED; it does not currently provide typed REDUNDANT, AMBIGUOUS or CONTRADICTORY dispositions. WP-19A must preserve these source axes and define any additional selector disposition explicitly rather than claiming those values already exist;
- deterministic duplicate/redundancy grouping and treatment of deferred records;
- conflict/ambiguity policy (default exclusion unless a separately frozen rule is justified);
- exact batch-manifest schema and deterministic reconstruction from eligible experience IDs/digests;
- proof that learner-visible feedback is post-prediction and excludes answer keys, witnesses, split labels and generator internals;
- checkpoint parent/child lineage and WP-20 restore/rollback integration;
- candidate evaluation, acceptance/rejection and rollback criteria tied to WP-21's frozen retention and correction metrics;
- resource budgets and stop conditions fixed before any learning-enabled execution.

Any material change to WP-19A learning-unit, feedback, eligibility, batch or evaluation semantics requires a new protocol version and recorded decision. No WP-19B implementation may start until WP-21 READINESS_PASS, WP-19A review acceptance and a separate explicit learning-entry authorisation are all recorded.

## 13. Explicit non-authorisations

This protocol does not authorise:
- neural parameter updates or optimiser execution;
- training, online learning or learner activation;
- production developmental checkpoint activation;
- external dataset adoption;
- confirmatory learning-benefit campaigns;
- changes to the frozen ANA-0.6 baseline;
- promotion of claim-ledger statuses.

## 14. Change control

Freeze the exact curriculum sequence, split identities, seeds, metrics, acceptance criteria, resource budget and analysis plan before the readiness campaign. A material change creates a new protocol version and run lineage. Do not retrospectively alter thresholds, delay definitions, split membership or metric formulas to accommodate observed results.

### Version 0.2 amendment — 2026-12-10

Adds canonical DatasetManifest binding and world-fingerprint/split validation; the five-axis ANA-07-WP21-DIFFICULTY-01 task-complexity vector; exact matched-condition manifest validation; a distinct four-hop F4 structural-transfer generator/oracle fixture; paired semantic-aware and numeric-only fixed-weight runtime controls; and real WP-18A/WP-18B lifecycle journal fixtures. This is a readiness-fixture expansion only; the task-answer/evaluator artifact, combined curriculum-to-experience binding campaign, broader leakage checks and resource-budget gaps remain open. No learning/activation authority is created.



### Initial exact-head engineering CI evidence — 2026-12-10

- Tested PR head: `08c4ca147ee53bf48206b2b0cc87ec8d1226dd92`.
- WP-21 full-regression run [48554133568](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48554133568): C++17 Release all-target build and complete CTest **39/39 PASS**.
- All 11 applicable PR workflows passed at the same head.
- Evidence artifact [16410630037](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48554133568/artifacts/16410630037), SHA-256 `141f205b28ebeaf5a783886dc01ddef81fca8e541b7b8f80c631191e60992722`.
- This is bounded implementation/CI evidence only. It does not close the remaining section 10 gaps or constitute READINESS_PASS.


## 15. Version 0.3 scoped prototype-readiness amendment — 2026-12-10

**Decision:** D-0021 accepts WP-21 as prototype-entry readiness, not as confirmatory scientific readiness. This amendment supersedes the v0.2 interpretation that every section 10/11 research-validation item blocks any WP-19B implementation.

The following are the minimum WP-19B entry foundations and are evidenced by the reviewed implementation and accepted earlier work packages:
- canonical ordered curriculum manifest and exact DatasetManifest/world-split binding;
- validated F1-F4 generator/oracle regression baseline;
- runnable learning-disabled/fixed-weight controls with parameter identity checks;
- WP-18A prediction-before-feedback and explicit feedback authorisation;
- WP-18B reference association/review and fail-closed partial-state handling;
- WP-20 immutable checkpoint, fork, restore and rollback implementation;
- full C++17 Release build, complete CTest and applicable PR workflows at one reviewed head.

The following v0.2 items are **deferred from prototype entry** and remain prerequisites for confirmatory or broader claims: full manifest-to-journal campaign across all phases; durable read-only historical projection enumeration; exhaustive adversarial shortcut/leakage suite; blinded structural holdout; independent recomputation of broad answer/witness/retention metrics; production resource budgets and per-operation peak memory.

For the first WP-19B implementation, the learner must capture each committed Development projection and its verified WP-18B review association from the live event streams in-process before the next encounter. It must not parse raw journal files or infer missing associations. Cross-process historical batch enumeration is deferred. The trainable task-output readout and PredictionData adapter are implemented and tested as part of WP-19B, not as a separate non-learning WP-21 blocker.

The initial WP-19B run is exploratory/diagnostic, Development-only, one candidate, one bounded update, one frozen Validation pass at most, and no HeldOut access. The existing representation processor remains fixed; only the isolated task-output readout is trainable. No activation or scientific claim promotion follows.

This v0.3 amendment narrows the engineering entry gate without erasing the v0.2 findings or changing their evidence status. The earlier v0.2 exit review remains in Git history; the current scoped disposition is recorded in ANA_0_7_WP_21_EXIT_REVIEW.md.
