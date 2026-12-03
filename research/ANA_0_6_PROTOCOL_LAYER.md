# ANA-0.6 Integrated Protocol Layer — WP-11/WP-12/WP-13

**Status:** WP-11/WP-12/WP-13 implementation and CI acceptance passed on code head `f8813ac50a1b20afa220fdc39b862439170ccb8e` (PR merge-test commit `ea95589fc0abe3cc070383742ceff880e75baced`). WP-14/WP-15 remain open.
**Scope:** named no-learning conditions, matched-input enforcement, independent answer/witness evaluator, and portable run-artifact envelope.
**Architecture boundary:** flat SOE, semantic-aware fixed neural pathway, learning disabled, C++17/CPU-first.

## Why these packages are integrated

WP-11 defines the comparison conditions and the information/budget contract. WP-12 consumes predictions and evaluator-only truth under one versioned scoring contract. WP-13 packages run identity, outputs, traces and checkpoint payload so the same evidence can be independently inspected and replay-checked. A run is not scientifically interpretable unless all three contracts agree.

## WP-11 implementation

The new include/ana_protocol.hpp and src/ana_protocol.cpp define:

- ConditionSpec: schema version, component mask, implementation/source provenance, representation, information-access policy, query/memory/compute budgets, learning flag, parameter/tuning declarations and explicit applicability for F1–F4.
- ConditionRegistry::ana06_defaults(): seven named no-learning conditions: relational-only, flat-SOE-only, frozen-neural-only, SOE+relational, neural+SOE, neural+relational and full learning-disabled ANA.
- MatchedInput: world/task/query/permitted-evidence fingerprints, split, seed and resource budgets.
- MatchedConditionSet: bound to a frozen registry snapshot; rejects unknown conditions and registered IDs with altered provenance, representation, applicability or budgets; rejects unequal world/task/query/evidence/split/seed/budget inputs, duplicate conditions, missing conditions and extras. Completion requires the exact full registered condition set.

The semantic projection is a deterministic representation of the same permitted evidence packet, not permission to access additional hidden facts. Task-specific non-applicability is explicit and requires a rationale. No learned external baseline is introduced.

## WP-12 implementation

IndependentEvaluator is a separate protocol module and has no dependency on the ANA runtime/orchestrator. It compares structured answer slots and status against evaluator-only GroundTruth, and scores alternative acceptable witness sets by the best-supported alternative.

Version-2 per-example records retain:
- exact answer/status match;
- answer-element coverage with explicit required/covered element counts;
- supporting-witness recall with explicit required/recalled witness counts;
- false-witness count and predicted-witness denominator;
- missing-output flag and error;
- run, condition and instance identity.

MetricSummary is reconstructed only from those per-example records. Exact match, answer coverage, witness recall, false-witness rate, status accuracy and missing-output count use explicit denominators. A missing output cannot score exact match. Duplicate predicted witness IDs are rejected.

**Final WP-12 implementation increment:**
- F1 path evidence: validates the declared relational path structure and records path precision, recall, false positives/negatives and exactness.
- F2/F4 temporal evidence: validates half-open interval membership at the task query tick; invalid or expired evidence cannot count as a true positive.
- F3/F4 revision evidence: checks visible target, evidence and replacement references, direct supersession linkage and revision operation shape; for no-match revision cases, the decisive visible revision is selected by effective time, with append order breaking ties.
- Ambiguity and conflict are separately scored as binary precision/recall classifications; five-way status confusion remains available.
- Timeout and missing-output counts/rates are explicit. Missing output and timed-out results cannot receive exact-match credit; unavailable classification records are excluded from ambiguity/conflict denominators.
- Paired comparison keys each example by world, seed and instance ID, rejects duplicates or unequal instance sets, then estimates the paired mean difference and standard error across worlds.
- Per-example component execution flags are retained and aggregated. Every family metric now retains its applicable-example denominator, evidence TP/FP/FN counts and reconstructable exact rate.
- Missing outputs cannot gain answer coverage or witness credit. Duplicate predicted witness IDs are rejected for every answer state.

The family evaluators remain task-specification-bound to the four ANA-0.6 synthetic families; these metrics are not a generic evaluator for arbitrary external tasks.

## WP-13 implementation

PortableRunArtifact provides a strict version-1 JSON envelope with canonical field ordering and fields for:
- run ID, source revision, config fingerprint, dataset fingerprint, condition ID and evaluator version;
- prediction, evaluation and trace JSONL streams;
- canonical checkpoint JSON payload;
- SHA-256 integrity digest over the canonical envelope excluding the digest field.

Import rejects missing/unknown/duplicate fields, unsupported schema versions, invalid required identity, oversized payloads and digest mismatch. Replay checks source/config/dataset/condition/evaluator identity separately from integrity. The SHA-256 digest is not the FNV-1a reproducibility fingerprint used elsewhere in ANA.

The CI fixture verifies canonical export/import, corruption/truncation rejection, replay-identity rejection and a separate-process artifact import.

**Final WP-13 implementation increment:**
- Portable run artifacts use schema v2 and retain typed JSON payloads for DatasetManifest, TaskInstance, EvidencePacket and GroundTruth, alongside prediction/evaluation/trace JSONL and the runtime checkpoint.
- The typed codecs are C++17 and dependency-free; DatasetManifest, EvidencePacket, TaskInstance and GroundTruth payloads each carry an explicit codec schema version. They reject duplicate/unknown/missing fields, invalid enums and integer types, duplicate/global record IDs, invalid typed references, hidden/dangling evidence, entity-closure violations, invalid intervals, supersession cycles, malformed revision operations, invalid replacement lineage, split overlap, task/evidence-policy mismatch and invalid ground-truth witnesses.
- The v2 artifact importer verifies SHA-256 integrity, binds the typed manifest fingerprint to run identity, checks task/packet/truth counts and identities, and validates each typed record before returning the artifact.
- Schema-v1 run artifacts are integrity-verified using their original canonical representation, then migrated in memory to v2 and resealed.
- Runtime checkpoints now carry schema version 1. The importer reconstructs temporal configuration/kernel/state, relational schema/facts/activation, neural parameter identity, processing clock and the complete last CycleTrace including semantic relation/projection diagnostics. It then invokes the orchestrator runtime restore API; restore retains the runtime's transactional validation/rollback behavior.
- Checkpoint payloads from the pre-versioned layout are accepted as legacy schema 0 and normalize to current schema 1. Unknown top-level/nested fields, duplicate keys, invalid types, bad dimensions/modes, non-finite values and malformed traces are rejected.

Cross-toolchain bitwise floating-point equivalence remains a declared compatibility limitation: schema portability and successful runtime restoration do not promise identical floating-point trajectories across different compilers, CPUs or math libraries.

## CI and acceptance

Dedicated workflow: .github/workflows/ana-06-wp11-13-protocol.yml.
It builds and tests the integrated protocol target under C++17. Its tests cover seven-condition registration, explicit applicability, matched-input equality and mismatch rejection, learning-disabled enforcement, exact/partial answer scoring, alternative witness scoring, denominator reconstruction, missing outputs, SHA-256 sealed artifact round trip, replay identity, corruption/truncation and separate-process import.

Validation on commit `6285fc385abd40d8492b224c816059ea2a40cebf`: dedicated CI-13/14/15 run `47189892277` SUCCESS; full ANA-0.5 CI-01–CI-09 run `47189892525` SUCCESS across all ten jobs; ANA-0.4 numerical validation run `47189892596` SUCCESS across all twelve jobs; WP-10-A/B/C/D runs `47189892492`, `47189892408`, `47189892375`, `47189892412` SUCCESS. Retained portable artifact `15766887235`, SHA-256 `6525d74de155d0492fa5f10ee104f659a5b1a0f94aa3a3b1d3ab2db07984894f`. A successful dedicated CI run is necessary but not sufficient for package closure. Full build/CTest, ASan/UBSan, installation/package/licence checks and all applicable WP-09/WP-10 regression campaigns must also pass on the same frozen commit. Remaining WP-12/WP-13 scope above must be completed or explicitly dispositioned before declaring those work packages accepted.

## Research boundary

This protocol layer validates fair comparison and evidence custody. It does not run a capability campaign, prove that any condition is superior, authorise ANA-E1, or enable neural learning, hierarchical SOE or external datasets.


## Final WP-11/WP-12/WP-13 implementation checkpoint — 2026-12-03

- Continuation branch: `ana-0.6/wp-11-12-13-final-contracts`.
- Validated implementation head: `f8813ac50a1b20afa220fdc39b862439170ccb8e`.
- WP-11 registry membership and exact declaration matching are enforced by the matched-set contract.
- WP-12 family-specific evidence metrics, status classification, timeout/missing-output handling, paired per-world uncertainty and component diagnostics are implemented.
- WP-13 typed portable dataset/task/evidence/ground-truth codecs, v2 artifact payloads, v1 artifact migration, checkpoint schema import and actual runtime restore are implemented with focused tests. Typed task artifacts are retained as a separate CI artifact for inspection.
- **Final validation passed on the implementation head above.** Dedicated WP-11/12/13 protocol run `47199896112` SUCCESS; retained artifact `15770404978`, SHA-256 `06a4805ac1efa7890c681efbbc9777fe247fb1643a5965dd722979479c3a325e`. Full ANA-0.5 CI-01–CI-09 run `47199892859` SUCCESS across all ten jobs, including complete C++17 build/CTest, ASan/UBSan, install/package and licence checks; install artifact `15772540559`. WP-09 CI-10 run `47199892954` SUCCESS; runner artifact `15771990844`. WP-10 shared-world, task/evidence, F1–F3 and F4 campaigns `47199892858`, `47199892912`, `47199892971`, `47199893083` all SUCCESS. ANA-0.4 numerical validation `47199893055` SUCCESS across all twelve jobs.
- WP-11/WP-12/WP-13 are accepted at this bounded implementation scope. ANA-0.6 as a whole remains open for WP-14 resource/scaling and WP-15 CI-10–CI-16 integration/final exit review. These infrastructure results do not establish task capability, learning benefit, prediction, generalisation or efficiency superiority.
