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
- separate active pointer with verified manifest/payload lookup, explicit decision/validation references, and ancestor-only rollback; failed incomplete activation leaves the prior pointer unchanged.

The current test evidence must be read against its exact tested commit and CI artifact. Synthetic fixture payloads exercise store integrity and fork semantics; they do not prove that the live WP-17 HLG payloads or every production SOE tail are durable and rehydratable.

## 7. Known blockers to full WP-20 exit

The following are explicit remaining gates, not assumed capabilities:

1. **HLG durability:** WP-17 context/trajectory payloads are currently in-memory. Persist exact payloads and implement validated rehydration or keep checkpoint availability UNAVAILABLE; reference-only JSON does not satisfy complete restore.
2. **SOE history closure:** prove selected WP-16 tail/snapshot references resolve to retained payloads after process restart and define consistent checkpoint retention/GC behavior.
3. **Experience journal closure:** bind and verify WP-18A and WP-18B journal heads and resolve partial cross-journal commits without claiming atomicity.
4. **Continuation completeness:** identify all RNG and runtime continuation state. Existing per-task seeds are not evidence of a global RNG state.
5. **Activation authority:** the pointer/rollback mechanics and failure-preservation behavior are implemented and tested, but decision IDs are trusted caller inputs rather than authenticated governance records. No production checkpoint has been activated. Connect activation to the approved repository decision/validation ledger before production use.
6. **Baseline independence:** exercise a full ANA-0.6 fixed-weight checkpoint restore from a clean process and confirm the accepted baseline commit remains unchanged.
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
