# ANA-0.7 WP-20 — Developmental Checkpoint Protocol

**Protocol ID:** ANA-07-WP20-CKPT-01  
**Version:** 0.1  
**Status:** IMPLEMENTATION IN PROGRESS — bounded storage/API tests exist; full lifecycle exit is not yet accepted  
**Scope:** immutable checkpoint manifest, content-addressed payload storage, fixed-weight parameter snapshots, runtime capture/restore verification and fork lineage

## 1. Purpose and non-goals

WP-20 defines a developmental checkpoint as an immutable, content-addressed manifest plus a complete set of separately stored payloads. A checkpoint is restorable only when every required section is present, its availability is not UNAVAILABLE, and every payload digest and byte count verifies.

This protocol does not authorise neural learning, optimiser updates, checkpoint activation, external data adoption or scientific claim promotion. ANA-0.6 remains the frozen learning-disabled reference.

## 2. Required manifest identity and provenance

The schema records:
- schema version and immutable checkpoint ID;
- optional parent checkpoint ID for a fork;
- source revision, architecture version and neural parameter version;
- runtime configuration fingerprint and condition ID;
- experience-ledger and WP-18B integration-ledger digests;
- WP-16 history-index digest and HLG source revision pin;
- exact required payload section names, availability, SHA-256 and byte count;
- manifest SHA-256 over canonical JSON without the digest field.

Checkpoint IDs are path-safe and immutable. A duplicate ID is rejected; a child fork has a new ID and exact parent identity.

## 3. Required payload sections

Every manifest contains exactly these named sections:

1. neural_parameters — canonical fixed/trainable processor parameters. The current fixed ResidualMlp and SemanticAwareResidualMlp expose exact parameter snapshots and a reconstruction factory.
2. optimizer_state — explicit NOT_APPLICABLE marker while no optimiser exists in the learning-disabled baseline. A future learner must provide actual optimiser state; a placeholder is not accepted as an optimiser snapshot.
3. soe_runtime — canonical runtime checkpoint containing temporal state, relational store snapshot, last processing time and last trace.
4. soe_tail_manifest — exact WP-16 selected tail/snapshot references, receipt and retention metadata. The referenced WP-16 payload objects must independently verify.
5. hlg_context_manifest — exact context identities, as-of sequence, source evidence/revision lineage and payload references.
6. hlg_trajectory_manifest — exact trajectory identities, ordered lineage and payload references.
7. experience_lineage — WP-18A committed experience IDs/digests and WP-18B bundle/review references, including explicit incomplete associations.
8. rng_continuation — all continuation-relevant RNG state and per-encounter seeds; do not infer global RNG state where none exists.
9. run_provenance — source commit, configuration, dataset/generator/split identities, validation evidence and resource metadata.

AVAILABLE, NOT_APPLICABLE and UNAVAILABLE are distinct. NOT_APPLICABLE is permitted only with an explicit reason and is valid for optimizer state in the current learning-disabled system. Any required UNAVAILABLE section makes the checkpoint non-restorable. The store preserves such an incomplete manifest for diagnosis but restore_payloads rejects it.

## 4. Storage and commit semantics

- Payloads are stored by SHA-256 content address; identical bytes deduplicate.
- Every payload is re-read and digest/size checked before it can be returned.
- Canonical manifest JSON is itself SHA-256 sealed.
- Payload objects are written first. The manifest is published last via temporary-file write, flush, file sync where supported, atomic rename and parent-directory sync where supported. The manifest is the commit marker; an orphaned object without a manifest is not a committed checkpoint.
- The current implementation is a serialized single-writer store. Multi-writer coordination, garbage collection and crash-recovery reconciliation are not claimed.
- The active-checkpoint pointer is separate from immutable manifests and is not moved by commit, fork or restore. The current API provides explicit activate/ancestor-rollback operations requiring a caller-supplied decision-record ID and validation-receipt SHA-256. These IDs are trusted references, not cryptographically authenticated approvals; no production checkpoint was activated.

## 5. Capture, restore and fork

Capture binds:
- the exact LearningDisabledOrchestrator::Checkpoint;
- the exact neural processor parameter snapshot, requiring parameter-version agreement;
- explicit caller-supplied WP-16, HLG, experience, RNG and provenance payloads.

Restore verifies the complete section set and all object hashes, checks the reconstructed neural processor's exact parameter payload and version, parses the runtime checkpoint, then applies the runtime restore. The caller must construct the orchestrator around the exact reconstructed processor and compatible temporal/relational components.

Fork copies the verified payload set into a new immutable child manifest and records the parent ID. It never overwrites the parent.

## 6. Current implementation and evidence boundary

Implemented on PR #17:
- canonical SHA-256 manifest sealing and strict schema parsing;
- content-addressed payload writes and verified reads;
- manifest-last atomic publication;
- immutable checkpoint IDs and parent-linked fork;
- unavailable-section restore rejection;
- exact fixed neural parameter serialization/reconstruction for the two current MLP processors;
- helper capture of runtime and neural state;
- helper restore that checks parameter identity before applying runtime state;
- versioned HLG checkpoint bundle v2 serializes the complete SyntheticWorld, trusted evidence access-class assignments, observation-sequence map, context records, trajectory records and correction invalidations; a fresh process reconstructs the source world/EvidenceGraph and rehydrates a fresh ContextLedger;
- separate active pointer with verified manifest/payload lookup, explicit decision/validation references, and ancestor-only rollback; failed incomplete activation leaves the prior pointer unchanged.

The current test evidence must be read against its exact tested commit and CI artifact. The HLG bundle now includes the underlying SyntheticWorld and trusted host access/sequence maps and is tested through a separate-process restore. This closes the HLG source-graph reconstruction sub-gate for the tested fixture. It does not establish production HLG capture wiring for every experiment or close SOE-tail and experience-journal recovery. Synthetic checkpoint fixture payloads still do not prove that every production SOE tail and experience journal is durable and rehydratable.

## 7. Known blockers to full WP-20 exit

The following are explicit remaining gates, not assumed capabilities:

1. **SOE history closure:** prove selected WP-16 tail/snapshot references resolve to retained payloads after process restart, bind the exact retrieval/tail receipts into the checkpoint, and define consistent checkpoint retention/GC behavior.
3. **Experience journal closure:** bind and verify WP-18A and WP-18B journal heads and make committed experience/reference projections available after restart. WP-18A/WP-18B writers currently reject non-empty journal resume; partial cross-journal commits remain non-atomic and must fail closed.
4. **Continuation completeness:** identify all RNG and runtime continuation state. Existing per-task seeds are not evidence of a global RNG state; preserve exact experiment/task scheduler position and any future optimizer state when applicable.
5. **Activation authority:** the pointer/rollback mechanics and failure-preservation behavior are implemented and tested, but decision IDs are trusted caller inputs rather than authenticated governance records. No production checkpoint has been activated. Connect activation to the approved repository decision/validation ledger before production use.
6. **Baseline independence:** exercise the actual accepted ANA-0.6 fixed-weight configuration and checkpoint from a clean process, not only a synthetic fixed-weight fixture, and confirm the accepted baseline commit remains unchanged.
7. **Compatibility and recovery:** freeze architecture/schema compatibility rules, test corrupted/missing payloads and interrupted publication, and define single-writer recovery/GC behavior.
8. **Resource evidence:** report actual payload bytes and store/restore resource cost without re-labelling WP-16 estimates or process-wide RSS high-water as per-operation peak memory.

## 8. WP-20 exit criteria

WP-20 cannot be marked IMPLEMENTATION_PASS until:
- every required production section is complete and verified;
- HLG context/trajectory payloads are restart-durable and rehydratable;
- SOE tails and experience lineage resolve exactly after restart;
- neural parameters and any applicable optimiser state restore exactly;
- restore/continuation, fork isolation, activation gating and rollback pass tests;
- a failed/incomplete candidate leaves the previous active pointer unchanged;
- the ANA-0.6 baseline independently restores;
- full C++17 build/CTest and artifact evidence are recorded;
- a reviewed exit record documents all remaining bounded limitations.

A passing storage/API unit test is not the WP-20 exit. Checkpoint engineering evidence is not learning-benefit evidence.

The first bounded implementation CI at commit c3b9fba89cb330f149a9e1582de166d3a83de5ac passed the full C++17 Release build and 34/34 CTest tests (run 48282484230; artifact 16273276764; artifact SHA-256 90ff586760922b92a02eca60215f8f3c750b883167ce89a55d54c59f915e3325). This evidence covers the code at that exact commit only; the listed production payload and governance gaps remain.

## 9. Learning boundary

No code in this work package performs a neural parameter update. The optimizer section is explicitly NOT_APPLICABLE for the fixed-weight baseline. WP-19B remains separately gated behind WP-20 acceptance, WP-21 curriculum/retention readiness and a separate explicit learning-entry authorisation.


## 10. HLG checkpoint codec update — 2026-12-09

WP-17 derived context records, trajectory records and correction invalidations now have a versioned binary serialization/parser. A fresh ContextLedger can restore these records when bound to the same verified EvidenceGraph; world identity and record lineage are checked during restore. The codec preserves the original WP-17 content digests as record identities; the enclosing WP-20 content-addressed payload adds SHA-256 integrity.

Exact validation: commit 27b484f1b02e1062b0c0cdb90fb99160a7e78964; CI run 48284139185 SUCCESS; C++17 Release build and complete CTest 34/34 PASS; artifact 16271429780, SHA-256 237121194aac5d16aab5c97a8fe3f9c6300b465f96d842c3945db98bd7fbbbbd.

The v2 bundle serializes the underlying SyntheticWorld and the exact trusted access-class/observation-sequence maps alongside context records, trajectory records and correction invalidations. The tested child process reconstructs a fresh SyntheticWorld/EvidenceGraph and restores the complete ContextLedger; it does not rely on the parent process's in-memory graph.


## 11. HLG complete-bundle clean-process validation — 2026-12-09

The HLG checkpoint bundle is now version 2 and includes the complete source SyntheticWorld, trusted evidence access-class assignments, observation-sequence map, WP-17 contexts, trajectories and correction invalidations. A separate process reads the persisted bundle, reconstructs a fresh EvidenceGraph and rehydrates a fresh ContextLedger, including invalidation state.

Exact validation: commit e0d2916b43cbecf0e6f8ab1357b7c6dc79fe6245; CI run 48407044995 SUCCESS; C++17 Release build and complete CTest 34/34 PASS; artifact 16336715197, SHA-256 93543897acd8336acc5dec0c7b8b7b54344dc5ce995c269d81d56cdf8bb31fc8.

This closes the HLG source-graph serialization/rehydration sub-gate for the exercised fixture. It does not close production capture wiring, SOE history, experience journal recovery, baseline restore or activation governance. WP-20 overall remains IMPLEMENTATION IN PROGRESS.
