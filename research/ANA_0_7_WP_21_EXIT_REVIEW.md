# ANA-0.7 WP-21 Exit Review

**Review date:** 2026-12-10  
**Disposition:** <badge>NOT PASSED — PARTIAL IMPLEMENTATION</badge>  
**Workstream:** ANA-07-WP21-CURRICULUM-01 v0.2 (draft)  
**Branch/PR:** `ana-0.7/wp-21-curriculum-readiness`, draft [PR #18](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/18)  
**Base:** merged WP-20 mainline `9248bc712a8b119155a95474ab3489b688704ce2`

## Evidence reviewed

- Tested source/test head: `08c4ca147ee53bf48206b2b0cc87ec8d1226dd92`.
- Documentation reconciliation head: `9efef2663cb04f0f87f2cae14216d8e603ea9eea` (documentation-only relative to the tested source/test head).
- WP-21 full regression: [run 48554133568](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48554133568), C++17 Release all-target build and CTest **39/39 PASS**.
- Full applicable PR CI at documentation head: **11/11 workflows SUCCESS**.
- Evidence artifact: [16410630037](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48554133568/artifacts/16410630037), SHA-256 `141f205b28ebeaf5a783886dc01ddef81fca8e541b7b8f80c631191e60992722`.

## Acceptance assessment

| Criterion | Assessment | Evidence / limitation |
|---|---|---|
| Ordered curriculum manifest, task/world/evaluator identity, split manifest and reproducibility | PASS | Canonical JSON manifest, DatasetManifest binding and deterministic fingerprint; exact split/world fingerprints validated. |
| F1-F4 generator/oracle coverage and structural fixture | PASS — fixture scope | Existing F1-F4 regressions plus a distinct four-hop structural motif and independent oracle over 128 seeds. This is not a blinded holdout or scientific transfer evidence. |
| World-level split isolation and leakage resistance | PARTIAL | Duplicate world fingerprints and split tampering are rejected; broader ID/position/evidence-order/hidden-metadata shortcut tests remain open. |
| Matched-world condition pairing | PASS — diagnostic scope | Semantic-aware and numeric-only fixed-weight controls use identical task/evidence manifests; adapter identity is recorded. Output differences are not capability or accuracy results. |
| Acquisition, interleaving, delayed revisit, correction, composition and retention probes | PASS — fixture scope | Ordered manifest and deterministic replay fixtures exist; the structural motif is not yet executed as a blinded task-answer campaign. |
| Metric correctness and independent recomputability | PARTIAL | Arithmetic, denominators, zero-witness handling and retention deltas are tested; there is no complete per-task PredictionData/evaluator scoring campaign. |
| Frozen learning-disabled/fixed-weight controls | PASS | Exact ANA-0.6 semantic-aware parameter/version identity is preserved; matched numeric-only control is deterministic; no parameter or optimiser mutation occurs. |
| WP-18A/WP-18B lifecycle and partial association handling | PASS — bounded fixture | Four task families exercise real journals, prediction-before-feedback, authorised feedback, exact commit binding, reference review, incomplete deferral and partial-state rejection. The fixture is not yet joined to the manifest-driven runtime campaign. |
| Per-encounter artifacts, resource accounting and analysis outputs | PARTIAL | Canonical manifest, runtime diagnostics, journal hashes and CI artifacts are preserved. Task-answer predictions, independent evaluator records, production budgets and per-operation peak RSS are absent. |
| Full build, CTest and applicable CI | PASS | 39/39 CTest and 11/11 applicable workflows green at the reviewed evidence heads. |
| Exit review | COMPLETE | This review records NOT PASSED because the remaining gates below are material to answer-level retention and safe learner entry. |

## Blocking gaps before READINESS_PASS

1. **No task-level prediction adapter.** The exercised LearningDisabledOrchestrator produces NeuralOutput representations. The WP-21 fixtures do not convert these to WP-18A PredictionData answer/status/witness records. Consequently there is no task-answer accuracy, answer retention, forgetting or transfer score. WP19A v0.2 now requires a frozen non-learning adapter that consumes permitted inputs only and cannot access GroundTruth, hidden witnesses, split labels or generator internals. A versioned decision could instead scope WP-19B to representation-level targets, but that would be a material change to the learning question.
2. **No combined curriculum-to-experience campaign.** WP-21 has a manifest-driven runtime probe and a separate WP-18A/WP-18B lifecycle fixture. The exact EncounterExperienceBinding sidecar defined in WP19A v0.2 has not yet been implemented and exercised end-to-end.
3. **No historical read-only projection enumerator.** WP-18A learner_projection() is unavailable after eligibility review, and WP-18B has no typed historical bundle/review enumerator. WP-19B cannot safely select committed experiences until verified read-only projections and cross-journal association resolution exist.
4. **Leakage and holdout controls are incomplete.** World-level split consistency is enforced, but adversarial identifier/position/evidence-order/metadata shortcut checks and a blinded structural-composition holdout are not yet established.
5. **Resource and retention budgets remain open.** Production cumulative storage/retrieval/update/inference budgets and per-operation peak-memory measurements are not established.

## Required next sequence

1. Freeze the task-prediction adapter contract and decide whether WP-19B targets structured task answers or representation-level outcomes.
2. Implement verified read-only WP-18A/WP-18B historical projections and typed bundle/review enumeration.
3. Implement and test the exact WP-21 EncounterExperienceBinding sidecar and run one joined manifest-to-experience campaign with independently recomputable per-encounter artifacts.
4. Complete adversarial leakage checks, blinded structural holdout design and resource/retention measurement.
5. Re-run full CI at the exact reviewed head and issue a new WP-21 exit review.
6. Review and accept WP-19A v0.2 under proposed D-0020. This is a design decision only; a separate explicit learning-entry authorisation remains mandatory before any WP-19B learning execution.

## Safety and claim boundary

ANA-0.6 remains frozen and learning-disabled. No training, optimiser update, parameter mutation, learning activation, production checkpoint activation, external dataset adoption or confirmatory learning campaign occurred. Green CI demonstrates bounded engineering correctness, not learning benefit, generalisation or production readiness.

PR #18 must remain draft and unmerged until the blocking gaps are closed or resolved by an explicit, versioned protocol amendment.
