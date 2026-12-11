# ANA-0.7 WP-19B — Bounded Selective Learning Prototype

**Protocol ID:** ANA-07-WP19B-PROTOTYPE-01  
**Version:** 0.1  
**Status:** BOUNDED IMPLEMENTATION EXIT PASSED under D-0021  
**Workstream:** ANA-0.7 selective learning  
**Branch/PR:** `ana-0.7/wp-21-curriculum-readiness`, PR #18 (ready for review; merge pending required checks)  
**Mode:** exploratory/diagnostic prototype; no confirmatory claim or production activation

## 1. Objective

Determine whether one small, reproducible batch update to a trainable task-output readout can improve task-answer prediction from ANA's existing neural representations when learning from explicitly authorised Development feedback.

This is the first working learning prototype, not a full-network retraining campaign. It deliberately keeps the existing ANA-0.6 representation processor fixed and updates only a separately versioned output-readout head.

## 2. Scope and invariants

- ANA-0.6 remains the frozen, independently runnable learning-disabled baseline.
- The parent checkpoint is immutable. WP-19B creates a new experimental child checkpoint/fork; it never overwrites or activates the parent.
- The existing ResidualMlp/SemanticAwareResidualMlp representation parameters remain fixed in v0.1.
- The only trainable parameters are the task-output readout weights and biases.
- Experience recording, SOE retrieval, HLG evidence/context and checkpointing remain separate from parameter learning.
- No optimiser update occurs between encounters. Learning occurs only at the declared batch boundary.
- No external datasets, production checkpoint activation or HeldOut access are in scope.

## 3. Initial task-prediction adapter

The adapter consumes only:
1. the NeuralOutput representation produced from the current permitted TaskInstance/EvidencePacket; and
2. a frozen, Development-derived output-label vocabulary constructed from explicitly authorised feedback already released after prediction commitment.

It emits WP-18A PredictionData with answer status and canonical answer elements. The v0.1 adapter does not predict witness IDs; witness correctness is not a claim of this prototype. An output class absent from the frozen Development vocabulary must yield an abstention/InsufficientEvidence result rather than consult evaluator truth.

The adapter must not receive GroundTruth, hidden witness sets, split membership, generator internals, future observations, WP-18B eligibility/review metadata or Validation/HeldOut labels. The evaluator remains a separate caller after PredictionCommitted has been durably appended.

The decoder schema, vocabulary digest, adapter ID/version, base representation parameter version, readout parameter digest and implementation revision are recorded in each encounter and batch manifest.

## 4. Learning-unit selection

A candidate unit is a committed WP-18A encounter projection captured from the verified live event stream before the next encounter, together with its exact WP-18B reference bundle/review association or an explicit no-reference declaration.

A record is selectable only when:
- WP-18A journal events and event digests verify;
- prediction commitment precedes every feedback event in contiguous event_sequence;
- feedback was explicitly authorised and its availability sequence is valid;
- WP-18A integrity is VALID and learning access is ELIGIBLE;
- WP-18B references, when required, are complete and verified; retrieval is not EXCLUDED or DEFERRED;
- the canonical world belongs to Development in the frozen DatasetManifest;
- target status is RESOLVED, or NO_MATCH under an explicitly ClosedWorld task policy;
- duplicate, contradiction and provenance checks pass.

DEFERRED, REDUNDANT, AMBIGUOUS, CONTRADICTORY, INVALID and EXCLUDED records are not training examples. A missing reference bundle is not treated as a no-reference declaration. Validation and HeldOut never enter the batch.

The first prototype captures eligible projections in-process from the live verified journals. It does not parse raw JSONL bytes or claim cross-process historical enumeration. Durable historical batch selection is deferred.

## 5. Fixed update budget

The first implementation freezes one deterministic configuration:

| Parameter | v0.1 bound |
|---|---:|
| Training split | Development only |
| Maximum examples per batch | 8 |
| Epochs per batch | 1 |
| Optimizer | Stateless SGD |
| Learning rate | 0.001 |
| Maximum gradient L2 norm | 1.0 |
| Maximum readout parameter delta L2 norm | 0.001 |
| Update steps per candidate | 1 |
| Candidate configurations | 1 |
| Validation passes | 1 frozen pass/fail pass |

No hyperparameter search, repeated candidate selection or Validation-driven tuning is permitted. If fewer than two distinct eligible examples are available, the batch is deferred without an update. A rejected or incomplete batch is preserved as diagnostic evidence.

## 6. Candidate checkpoint and rollback

Before the first update, restore and verify the exact parent checkpoint. Create an immutable child identity and record the parent ID/digest.

The candidate checkpoint records:
- frozen base neural parameter payload and version;
- trainable readout parameters, output vocabulary and adapter schema;
- actual SGD configuration and update count in optimizer_state (not NOT_APPLICABLE);
- ordered selected experience IDs, event IDs and digests;
- excluded/deferred/duplicate records and reasons;
- curriculum/DatasetManifest/split identity;
- source commit, build/runtime/configuration, deterministic settings and resource summary;
- one frozen Validation receipt, if the candidate reaches that stage.

Any shape, digest, provenance, split, event-order, finite-value, gradient-bound, parameter-delta or checkpoint-integrity failure rejects the update. The candidate remains inspectable as rejected/diagnostic. The parent and ANA-0.6 baseline remain unchanged. The active-checkpoint pointer is never moved by this prototype.

Rollback means discarding the candidate from execution and restoring the verified parent; it does not delete the rejected artifact.

## 7. Evaluation and evidence

The prototype records per encounter:
- task/encounter identity and permitted-input fingerprint;
- pre-feedback PredictionData and readout parameter digest;
- post-feedback selection disposition;
- parent/candidate checkpoint identity;
- whether the encounter entered the batch;
- update and gradient/parameter-delta norms;
- post-update prediction on the same Development probe for diagnostic inspection;
- errors, abstentions, runtime and resource observations.

The single Validation pass uses a predeclared, fixed set and cannot update parameters or select among candidates. HeldOut remains sealed. Results are exploratory/diagnostic and must distinguish output-readout learning from the frozen representation substrate.

No claim of broad retention, forgetting, transfer, structural generalisation or architecture superiority follows from v0.1. Existing WP-16/WP-17 resource-measurement limitations remain explicit.

## 8. Stop conditions

Stop and reject the candidate on any of:
- baseline parameter/version or payload changes;
- evaluator/hidden-label/split leakage into learner inputs;
- invalid or incomplete experience/reference association;
- any attempt to train on Validation or HeldOut;
- non-finite values or exceeded gradient/parameter-delta bounds;
- checkpoint payload or lineage verification failure;
- non-deterministic batch order/configuration not represented in the manifest.

## 9. Acceptance criteria

WP-19B v0.1 implementation passes only when tests demonstrate:
1. deterministic adapter output schema and provenance;
2. evaluator-isolated PredictionData generation before feedback;
3. fail-closed selection of eligible Development experiences only;
4. a real bounded parameter update to the readout head;
5. exact enforcement of batch, epoch, step, gradient and parameter-delta limits;
6. immutable parent and ANA-0.6 parameter identity across the update;
7. child checkpoint payload integrity, restore and parent lineage;
8. rejected candidate/rollback behavior;
9. one frozen Validation manifest restricted to the DatasetManifest Validation partition; one evaluator-only pass with no parameter mutation; and a content-addressed receipt bound to the exact candidate, parent and Development batch, persisted and verified on checkpoint restore;
10. one complete C++17 Release build, CTest and all applicable PR workflows green.

Passing is implementation evidence for a bounded learning prototype, not a scientific learning-benefit pass. The candidate remains experimental and unactivated.

## 10. Deferred follow-up

After v0.1 works, evaluate whether to extend trainable scope beyond the readout, add durable historical projection enumeration, join a complete manifest-to-experience campaign, expand leakage checks, and measure retention/forgetting/transfer on frozen probes. Each expansion requires its own evidence and protocol version.


## 11. Implementation tranche record — 2026-12-10

The first WP-19B implementation tranche now covers the trainable task-output readout, bounded parameter update and isolated candidate-checkpoint integration.

- `TaskOutputReadout` is a deterministic softmax classifier over the fixed ANA `NeuralOutput::representation`. It emits WP-18A `PredictionData`, binds to the exact base `parameter_version`, and deliberately omits witness prediction in v0.1.
- `train_once` performs one stateless-SGD batch update only. It enforces the 2–8 example batch, one-step limit, learning rate 0.001, gradient L2 cap 1.0 and parameter-delta L2 cap 0.001. The update receipt binds the ordered experience IDs, feedback event IDs and digests, exact batch digest, before/after parameter digests and frozen update configuration.
- `ReadoutCandidateCheckpoint` writes the readout/update receipt to the candidate's `optimizer_state` payload while retaining the parent's exact `neural_parameters` bytes and `parameter_version`. The candidate manifest binds exact parent ID and parent manifest digest; restore verifies parent lineage and frozen neural payload identity. Rollback selects the verified parent without touching the active-checkpoint pointer.
- `ANA_WP19B_Readout_Update_Checkpoint` exercises an actual parameter change, PredictionData generation, immutable child commit, restore, parent-byte preservation and rollback selection.
- Exact-head evidence: WP-21 workflow [48646139930](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48646139930), head `ae5f67e6bef9da1a2d3f046bc7d10608a7964f55`, C++17 Release build, **40/40 CTest passed**; artifact [16456552580](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48646139930/artifacts/16456552580), SHA-256 `aecc34c89733308d38aa6f2f948b12348ca1bc830a37ac5115d37c8de1e5b1e5`.

**Historical tranche boundary:** at the time this first implementation tranche was recorded, live selection, evaluator-barrier integration and a frozen Validation receipt were still open. Those items are superseded by the implementation record in Section 12 below. The first tranche remains valid as evidence of the readout/update/checkpoint mechanism only; it did not establish a learning campaign or retention/transfer benefit.


## 12. Live WP-18 selector, evaluator barrier and frozen Validation receipt — implementation tranche

The live selector is implemented in `ana_learning_selection.hpp/.cpp`. It verifies the in-process WP-18A journal and WP-18B integration journal, exact curriculum-to-experience binding, Development world fingerprint/split, adapter and representation digests, prediction event ordering, exact authorised feedback event and policy, WP-18A integrity/learning axes, WP-18B reference bundle/review or explicit no-reference declaration, and deterministic duplicate/disposition handling. The selector consumes the committed learner projection and exact pre-feedback representation; it does not accept evaluator ground truth as an input.

The existing `ExperienceLedger::execute_prediction_barrier` is the execution boundary used by the live selector fixture: architecture prediction is committed and flushed before the evaluator callback runs. Feedback is appended only after that barrier.

The frozen Validation contract is implemented in `ana_learning_validation.cpp`:

- `FrozenValidationManifest` binds a versioned fixed probe set to the exact DatasetManifest and accepts only worlds in its Validation partition with matching fingerprints.
- Each probe binds world/task/evidence identities and the representation. Its expected answer is marked evaluator-only and is not passed to `TaskOutputReadout::predict`.
- `ReadoutValidationEvaluator::evaluate_once` executes inference only, checks that the candidate already has exactly one update and that the update receipt binds the exact Development batch, and verifies the readout digest is unchanged after evaluation.
- The receipt records the exact parent/candidate identities, parent manifest digest, candidate readout digest, Development batch digest, dataset/Validation manifest digests, per-probe predictions and evaluator-side correctness.
- Candidate checkpoint commit requires the exact validated `DevelopmentLearningBatch` used by the update, verifies ordered experience/feedback IDs and digests against the update receipt, and requires the evaluator to have consumed the readout's single Validation-pass allowance. It stores the receipt inside the immutable candidate optimizer-state envelope. Restore reparses the receipt and marks the restored readout's Validation allowance exhausted. A second Validation pass or second candidate child from the same frozen parent is rejected. The parent remains byte-identical; no active-checkpoint pointer is changed.

The WP-19B live selector test now exercises the complete bounded path from WP-18 lifecycle records through Development batch, one update, one frozen Validation pass, candidate checkpoint persistence/restore and rollback. Candidate commit cannot be reached with a manually supplied batch digest alone: it requires the validated batch object whose canonical manifest and ordered source IDs/digests match the actual update receipt. The lower-level readout test also verifies the receipt survives checkpoint restore. These are implementation fixtures. They do not constitute a WP-22 comparison, a full multi-task developmental campaign, or a scientific learning-benefit result.

Exact-head CI evidence for this tranche must be appended to the branch evidence ledger only after the new head's WP-21 workflow and all applicable PR workflows complete successfully.


## 13. v0.1 implementation exit evidence — 2026-12-11

The bounded implementation exit is recorded as PASS at reviewed code head `630bae6b6da392d88993ea3f945e4b3cc0ad4029` on PR #18. Exact-head workflow [48682440669](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669) completed all three jobs successfully:

- C++17 Release all-target build and full CTest: **41/41 PASS**.
- ASan/UBSan build and targeted WP-19B regression: **2/2 PASS**.
- LeakSanitizer targeted WP-19B regression: **2/2 PASS**.
- Release package/install: all installable targets built, installation completed, and WP-19B public headers, library and exported CMake targets verified.

Evidence artifacts: Release/test [16472675874](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669/artifacts/16472675874), SHA-256 `e6448f2eab2ce52bf145ebda6d4e9eda9b5d6bf002b53d87cdd540add0810222`; sanitizer [16473480544](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669/artifacts/16473480544), SHA-256 `8e7aba59d5a588ffd876b261004f368fe85e507c5ef586dbf7077677732177a7`; package/install [16471793177](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669/artifacts/16471793177), SHA-256 `6f65335e9a566e577644160e0dfa106809124359edbc41db0a1d145c4268aa83`.

The two WP-19B tests exercise the bounded live Development selector → prediction barrier → authorised feedback → one readout update → frozen Validation receipt → immutable candidate checkpoint/restore/rollback path. The Validation target remains evaluator-only and does not enter the readout input. Parent neural payload and ANA-0.6 parameter version remain unchanged. The candidate is never activated and HeldOut remains sealed.

**Interpretation:** this is an implementation/engineering pass only. It does not establish a complete multi-task curriculum campaign, learning benefit, retention/forgetting benefit, transfer, generalisation or architecture superiority. Durable cross-process historical projection enumeration, broader adversarial leakage tests, blinded structural holdout and production resource/per-operation peak-memory evidence remain deferred. WP-22 still requires a separate frozen protocol and explicit execution authorisation.

The final exit review is `research/ANA_0_7_WP_19B_EXIT_REVIEW.md`; the evidence ledger and research register carry the corresponding disposition and artifact digests. PR #18 merged to `main` at `f93c2678c6158dacdd85d9424c467ee01e789a63`. All 11/11 applicable pull-request workflow runs and 17/17 individual check runs passed on merged PR head `8ba1d4043e4521aa8bdb225c5fab48e4e096a381`. The merged mainline closes WP-19B v0.1 implementation only; all scientific claim and WP-22 execution boundaries remain unchanged.


## 14. Repository integration status — 2026-12-11

WP-19B v0.1 bounded implementation acceptance remains PASS as recorded in Section 13 and the exit review. PR #18 is no longer draft. Documentation has been reconciled across README, roadmap, research register, evidence ledger, protocol and exit review. The final documentation update is covered by branch workflow run [48683560971](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48683560971); Release/full CTest and package/install jobs passed, with sanitizer hardening pending at the time this note was written. Do not merge until all applicable PR checks are green and GitHub reports the PR mergeable. This repository-integration gate is distinct from the already-passed bounded implementation gate.


## 14. Post-merge integration closure — 2026-12-11

PR #18 is merged to `main` at `f93c2678c6158dacdd85d9424c467ee01e789a63`. All 11/11 applicable PR workflows and 17/17 check runs passed on the final PR head `8ba1d4043e4521aa8bdb225c5fab48e4e096a381`. The exact WP-19B code-head and documentation-reconciliation runs, test counts and artifact digests are recorded in `research/ANA_0_7_WP_19B_EXIT_REVIEW.md`, `research/BRANCH_EVIDENCE_LEDGER.md` and `research/RESEARCH_REGISTER.md`.

This closes the v0.1 bounded implementation stage. It does not authorise repeated learning updates, candidate activation, HeldOut access, confirmatory testing or WP-22 execution. WP-22 remains a separate experiment requiring a frozen protocol and explicit execution authorisation.
