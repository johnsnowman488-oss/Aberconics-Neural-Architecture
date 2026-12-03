# ANA-0.6 Integrated Protocol Layer — WP-11/WP-12/WP-13

**Status:** first integrated C++ contract increment implemented; dedicated and full regression CI passed; WP-12/WP-13 residual acceptance gates remain open.
**Scope:** named no-learning conditions, matched-input enforcement, independent answer/witness evaluator, and portable run-artifact envelope.
**Architecture boundary:** flat SOE, semantic-aware fixed neural pathway, learning disabled, C++17/CPU-first.

## Why these packages are integrated

WP-11 defines the comparison conditions and the information/budget contract. WP-12 consumes predictions and evaluator-only truth under one versioned scoring contract. WP-13 packages run identity, outputs, traces and checkpoint payload so the same evidence can be independently inspected and replay-checked. A run is not scientifically interpretable unless all three contracts agree.

## WP-11 implementation

The new include/ana_protocol.hpp and src/ana_protocol.cpp define:

- ConditionSpec: schema version, component mask, implementation/source provenance, representation, information-access policy, query/memory/compute budgets, learning flag, parameter/tuning declarations and explicit applicability for F1–F4.
- ConditionRegistry::ana06_defaults(): seven named no-learning conditions: relational-only, flat-SOE-only, frozen-neural-only, SOE+relational, neural+SOE, neural+relational and full learning-disabled ANA.
- MatchedInput: world/task/query/permitted-evidence fingerprints, split, seed and resource budgets.
- MatchedConditionSet: rejects unequal world/task/query/evidence/split/seed/budget inputs, duplicate conditions, missing required conditions and unregistered extras.

The semantic projection is a deterministic representation of the same permitted evidence packet, not permission to access additional hidden facts. Task-specific non-applicability is explicit and requires a rationale. No learned external baseline is introduced.

## WP-12 implementation

IndependentEvaluator is a separate protocol module and has no dependency on the ANA runtime/orchestrator. It compares structured answer slots and status against evaluator-only GroundTruth, and scores alternative acceptable witness sets by the best-supported alternative.

Version-1 per-example records retain:
- exact answer/status match;
- answer-element coverage with explicit required/covered element counts;
- supporting-witness recall with explicit required/recalled witness counts;
- false-witness count and predicted-witness denominator;
- missing-output flag and error;
- run, condition and instance identity.

MetricSummary is reconstructed only from those per-example records. Exact match, answer coverage, witness recall, false-witness rate, status accuracy and missing-output count use explicit denominators. A missing output cannot score exact match. Duplicate predicted witness IDs are rejected.

**Bounded scope / not yet implemented:** task-family-specific path-validity, half-open temporal correctness, revision/supersession correctness, ambiguity/conflict precision/recall, timeout classification, paired per-world uncertainty and full component diagnostics are not yet part of evaluator v1. They remain WP-12 follow-up acceptance items; the current evaluator must not be presented as satisfying the complete WP-12 specification.

## WP-13 implementation

PortableRunArtifact provides a strict version-1 JSON envelope with canonical field ordering and fields for:
- run ID, source revision, config fingerprint, dataset fingerprint, condition ID and evaluator version;
- prediction, evaluation and trace JSONL streams;
- canonical checkpoint JSON payload;
- SHA-256 integrity digest over the canonical envelope excluding the digest field.

Import rejects missing/unknown/duplicate fields, unsupported schema versions, invalid required identity, oversized payloads and digest mismatch. Replay checks source/config/dataset/condition/evaluator identity separately from integrity. The SHA-256 digest is not the FNV-1a reproducibility fingerprint used elsewhere in ANA.

The CI fixture verifies canonical export/import, corruption/truncation rejection, replay-identity rejection and a separate-process artifact import.

**Bounded scope / not yet implemented:** the checkpoint JSON is currently an opaque canonical payload. The envelope importer verifies and preserves it but does not yet decode it into LearningDisabledOrchestrator::Checkpoint and invoke runtime restore. Nor does v1 yet provide dedicated typed JSON serializers/importers for DatasetManifest, TaskInstance, EvidencePacket or GroundTruth. Cross-toolchain floating-point replay equivalence and schema migration from prior artifact versions remain open. Therefore this increment is portable artifact-envelope/replay-identity validation, not full runtime checkpoint restore or complete WP-13 closure.

## CI and acceptance

Dedicated workflow: .github/workflows/ana-06-wp11-13-protocol.yml.
It builds and tests the integrated protocol target under C++17. Its tests cover seven-condition registration, explicit applicability, matched-input equality and mismatch rejection, learning-disabled enforcement, exact/partial answer scoring, alternative witness scoring, denominator reconstruction, missing outputs, SHA-256 sealed artifact round trip, replay identity, corruption/truncation and separate-process import.

Validation on commit `6285fc385abd40d8492b224c816059ea2a40cebf`: dedicated CI-13/14/15 run `47189892277` SUCCESS; full ANA-0.5 CI-01–CI-09 run `47189892525` SUCCESS across all ten jobs; ANA-0.4 numerical validation run `47189892596` SUCCESS across all twelve jobs; WP-10-A/B/C/D runs `47189892492`, `47189892408`, `47189892375`, `47189892412` SUCCESS. Retained portable artifact `15766887235`, SHA-256 `6525d74de155d0492fa5f10ee104f659a5b1a0f94aa3a3b1d3ab2db07984894f`. A successful dedicated CI run is necessary but not sufficient for package closure. Full build/CTest, ASan/UBSan, installation/package/licence checks and all applicable WP-09/WP-10 regression campaigns must also pass on the same frozen commit. Remaining WP-12/WP-13 scope above must be completed or explicitly dispositioned before declaring those work packages accepted.

## Research boundary

This protocol layer validates fair comparison and evidence custody. It does not run a capability campaign, prove that any condition is superior, authorise ANA-E1, or enable neural learning, hierarchical SOE or external datasets.
