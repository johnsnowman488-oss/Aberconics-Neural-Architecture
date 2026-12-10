# ANA-0.7 WP-20 — Developmental Checkpoint Protocol

**Protocol ID:** ANA-07-WP20-CKPT-01  
**Version:** 0.6  
**Status:** IMPLEMENTATION PASS — developmental exit accepted within bounded scope; see section 21  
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
- The checkpoint store is a serialized single-writer store. A fail-closed orphan-object inventory verifies every committed manifest and referenced payload, then reports content-verified unreferenced payload objects left by manifest-last interrupted publication. A separate temporary-file inventory records relative path, size and SHA-256 for `.tmp` files across the checkpoint root. Neither inventory deletes files; object/temp cleanup remains an explicit future gate. The WP-16 HistoryIndex supports durable checkpoint pins: pin exact record IDs before publishing the checkpoint manifest; tombstoning a pinned record is rejected and payload liveness includes pinned references. The WP-20 reconciliation inventory compares validated checkpoint manifest IDs with journal-recovered pin IDs and classifies orphan pins and manifests without pins. It is inspection-only and never releases a pin automatically. Explicit retirement releases a pin with a decision-record ID and versioned retention policy. Pin/index and checkpoint-manifest publication are not one atomic transaction; a crash after pinning but before manifest publication can leave a safe orphan pin.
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
- WP-16/WP-20 checkpoint-pin inventory and reconciliation classification: validated manifest IDs are compared with recovered HistoryIndex pin IDs; orphan pins and manifests lacking pins are reported without automatic release, and explicit retirement is required.

The current test evidence must be read against its exact tested commit and CI artifact. HLG bundle v2 is restored in a separate process. A real WP-16 HistoryIndex/SnapshotStore fixture is reopened in a separate process and the exact selected SOE snapshot is resolved against its checkpoint-bound receipt, tail manifest and history-index digest. WP-18A schema-v2 and WP-18B canonical bundle/review projections now have explicit single-writer Resume paths with append-after-restart and partial-commit tests. The production ExperimentRunner consumes scheduler continuation metadata and is exercised across a clean child-process boundary. These are bounded fixture and scheduler acceptance tests; cross-journal atomicity, automated retention cleanup and production-scale resource budgets remain limitations.

## 7. Bounded limitations at WP-20 developmental exit

The following limitations remain explicit. They do not invalidate the bounded developmental exit, but they do prevent claims of production-readiness or learning activation:

1. **Cross-journal atomicity and retention recovery:** WP-16 pins are committed before WP-20 manifests, which prefers safe over-retention. Pin/index and checkpoint-manifest publication are separate journals; a crash can leave an orphan pin. Orphan pins and orphan manifests are inventoried and retirement requires an explicit decision-record ID and versioned retention policy. Automatic startup cleanup, object deletion and temporary-file cleanup are not implemented.
2. **WP-18A journal compatibility and interrupted encounters:** explicit `JournalOpenMode::Resume` reconstructs schema-v2 task/evidence/provenance, prediction, feedback, execution, completion/review and correction identity projections under a single-writer lock. Resume is permitted only after the last encounter is committed and eligibility-reviewed, so a new encounter can be appended. An incomplete/interrupted encounter fails closed and cannot be resumed under the same identity. Legacy schema-v1 RECEIVED records remain verifiable/read-only because their provenance is incomplete.
3. **WP-18B partial commits:** explicit Resume reconstructs canonical bundle and review projections and identity indexes under a single-writer lock. A committed bundle with no review can be reopened and its matching review appended. A review cannot precede its bundle. WP-18A and WP-18B are still separate journals: no cross-journal atomic transaction exists, and a crash between the WP-18B review and WP-18A eligibility-review boundary can leave a state that must be preserved read-only and handled by a new stream/fork rather than silently resumed.
4. **Journal verification memory:** verified readers reconstruct typed event vectors for explicit Resume. Verification-only helpers do not retain event vectors, but they currently buffer the complete JSONL file before parsing; they are not streaming-memory verification.
5. **Scheduler output segmentation:** production `ExperimentRunner::run_resumable` consumes and validates the persisted provider cursor, source/config/provider/generator/dataset/split identities and deterministic seed records before dispatch. The clean-process acceptance test resumes into a fresh output directory; automatic aggregation of the prior and resumed output segments into one artifact directory is not implemented.
6. **Activation authority:** active-pointer and ancestor-rollback mechanics preserve the prior pointer on failed activation, but decision IDs are trusted caller-supplied references, not authenticated governance approvals. No production checkpoint has been activated.
7. **Compatibility:** schema-v1 WP-18A journals are read-only for resume; general cross-version checkpoint/journal migration is not implemented.
8. **Resource evidence:** WP-20 byte counts and store/restore timings are fixture measurements only. Production-scale resource budgets and per-operation peak RSS remain unmeasured; WP-16 working-set estimates and process-wide RSS high-water samples are not per-operation peak memory.
9. **Learning boundary:** the fixed-weight ANA-0.6 baseline remains learning-disabled. Optimizer state is NOT_APPLICABLE. No training, parameter update, learner activation or production checkpoint activation is performed or authorised by WP-20 acceptance.

## 8. WP-20 developmental exit criteria

The bounded developmental exit is accepted because the repository now has evidence for:
- complete, digest-verified checkpoint payload storage, restore, fork and rollback behavior;
- clean-process HLG source-world, evidence graph, context, trajectory and invalidation reconstruction;
- exact WP-16 selected-tail/receipt/snapshot resolution and tail-to-pin set validation;
- explicit WP-18A schema-v2 replay at a reviewed boundary, append of a distinct next encounter, and fail-closed handling of incomplete encounters;
- explicit WP-18B bundle/review projection replay, append after restart, single-writer exclusion and recovery of a bundle committed before its review;
- production ExperimentRunner/task-provider continuation in a clean child process, with identity/config/source validation and comparison of the next task identity, input fingerprint and deterministic seed against an uninterrupted control;
- independent ANA-0.6 learning-disabled baseline restore for the exercised configuration;
- full C++17 Release build, complete CTest and applicable PR CI evidence;
- a reviewed record of the limitations above.

This is a bounded engineering acceptance, not production deployment readiness, learning-benefit evidence, authorisation to activate a checkpoint, or permission to implement WP-19B. The exact final validation and disposition are recorded in section 21.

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


## 12. WP-16 and WP-18 checkpoint lineage clean-process validation — 2026-12-09

The WP-20 checkpoint integration test now uses the actual WP-16 APIs to create a SOE snapshot, append its exact reference to a durable HistoryIndex, generate a bounded RetrievalReceipt and ExactTailManifest, and persist both receipts. The checkpoint binds the exact history-index journal SHA-256 and the canonical tail/receipt payload. A separate process reopens the HistoryIndex and SnapshotStore, verifies the persisted receipt/tail, recomputes the deterministic retrieval, and resolves the exact selected snapshot.

The same checkpoint includes the exact WP-18A lifecycle journal and WP-18B reference-integration journal bytes in a length-delimited lineage bundle. The manifest binds each journal's SHA-256. A separate process restores the journal bytes, reconstructs typed LifecycleEvent and IntegrationEvent sequences through read-only verified readers, and verifies both event chains. Verification-only journal checks remain streaming and do not materialize the event vectors. The test preserves the required WP-18B reference-commit/review-before-WP-18A overall eligibility-review ordering.

Exact validation: tested commit 949321c18dec6c6e492db4458c1db3ef4b766345; CI run 48408483369 SUCCESS; C++17 Release build and complete CTest 34/34 PASS; artifact 16337250919, SHA-256 6996739606cf7580319e958f90f766a6e7fb47ae4586036fb5c075e34f1934d8.

This closes SOE selected-snapshot resolution and WP-18 journal byte-integrity/restart-verification sub-gates for the exercised fixtures. It does not add WP-18 writer resume, make the two journals atomic, or provide checkpoint-aware SOE garbage-collection pinning. WP-20 overall remains IMPLEMENTATION IN PROGRESS.


## 13. WP-16 checkpoint retention pins — 2026-12-09

The WP-16 HistoryIndex now journals checkpoint pin and release events. A checkpoint pins an explicit set of exact historical record IDs. Pinned records cannot be tombstoned; payload liveness includes pinned digest counts so SnapshotStore and HistoryPayloadStore garbage collection preserve the underlying payload. Resource statistics report checkpoint pin count and pinned payload bytes. Pin release requires a caller-supplied retirement decision record ID and versioned retention policy.

The required ordering is pin first, then publish the WP-20 checkpoint manifest. This intentionally prefers safe over-retention: a crash between the two journals can leave an orphan pin, but cannot make a committed checkpoint lose a referenced SOE payload. Automatic cross-journal transaction/reconciliation is not implemented; orphan-pin recovery remains an exit item.

Exact validation: tested commit afc50ac0d1aa3bb59e601ba766f1b39d88fcf1ea; CI run 48409272270 SUCCESS; C++17 Release build and complete CTest 34/34 PASS; artifact 16338081434, SHA-256 5b171aa8fec0f02af04599d339bc32be1502d4e3eab09408d925738bb5908fd2.

The tests verify pin persistence after process restart, tombstone rejection, garbage-collection protection and explicit pin release. WP-20 overall remains IMPLEMENTATION IN PROGRESS.

## 14. Checkpoint-pin reconciliation and resource measurement — 2026-12-10

The HistoryIndex exposes a read-only snapshot of its recovered checkpoint-pin inventory. The checkpoint store enumerates manifest IDs and validates each manifest before including it; a corrupt manifest blocks inventory rather than being misclassified as absent. The inspection function verifies the canonical tail and retrieval-receipt digests, reports orphan pin IDs and manifests lacking pins, and compares each manifest's exact SOE-tail member IDs with its HistoryIndex pin set. The learning-disabled restore API requires the reopened HistoryIndex and fails closed before applying runtime state if the record sets differ. The inspection function performs no automatic release. The regression fixture creates a committed manifest, its matching WP-16 pin and an orphan pin, verifies that only the orphan is classified, then retires that orphan through an explicit decision-record ID and versioned retention policy while preserving the committed pin.

Exact validation: tested commit `06783ee099f1f07b14fec7aa1adc97e7a16f3714`; CI run `48446176299` SUCCESS; C++17 Release build and complete CTest **34/34 PASS**; artifact `16354077103`, SHA-256 `635eceb9e543bf33f040c41f189b6ffcf974986da225e97df12a554e143920d1`.

Fixture resource measurements from the WP-20 test: logical payload bytes **26,021**; unique content-addressed payload bytes **26,021** across **9** objects; canonical manifest bytes **2,325**; measured store time **4,802 μs** and restore-payload verification time **718 μs**. These are single-fixture wall-clock measurements, not performance claims or production budgets. They do not measure per-operation peak RSS.

This closes only the orphan-pin classification/explicit-retirement test sub-gate and fixture byte/latency instrumentation. Automatic crash recovery, exact tail-to-pin set reconciliation, cross-journal atomicity, production resource budgets and WP-20 overall exit remain open.

## 15. Typed WP-18 journal recovery — 2026-12-10

WP-18A and WP-18B now expose explicit read-only `read_verified_journal` APIs. Each parser reconstructs the complete typed event sequence from canonical JSONL only after checking event digests, contiguous sequence numbers, stream/encounter identity, previous-event chains, uniqueness and WP-18B commit-before-review ordering. The existing `verify_journal_file` entry points share the validation logic but do not retain the event vectors, preserving streaming verification memory behavior. WP-20's clean-process restore test now asserts the reconstructed WP-18A lifecycle events and WP-18B reference commit/review events, not merely the presence of selected strings in the journal bytes.

Exact validation: tested commit `3f92f5c88d8cab2902d9d901e356a745128ffec8`; CI run `48447462406` SUCCESS; C++17 Release build and complete CTest **34/34 PASS**; artifact `16354622974`, SHA-256 `9df7fc9bcb05a42f63a733e19452ab253f48f9e9e79b084ee48b8a05d2bea96c`.

Fixture resource measurements on this run: logical payload bytes **26,021**; unique content-addressed payload bytes **26,021** across **9** objects; canonical manifest bytes **2,325**; store time **6,899 μs**; restore-payload verification time **1,046 μs**. These remain fixture-only measurements and do not represent production-scale throughput or per-operation peak RSS.

This closes typed read-only WP-18 event reconstruction for the exercised fixture. Writable journal resume, mutable projection recovery, cross-journal transaction/reconciliation and WP-20 overall exit remain open.

## 16. Exact SOE-tail/pin reconciliation and restore gate — 2026-12-10

Checkpoint pin reconciliation now parses the checkpoint-bound canonical SOE tail and retrieval receipt, verifies both canonical SHA-256 digests and the receipt digest binding, and extracts the exact tail member record IDs. It compares those IDs against the durable HistoryIndex pin set and reports missing and extra IDs separately. `restore_learning_disabled` now requires the reopened HistoryIndex and runs this exact comparison before applying the runtime snapshot. Missing or extra pins reject restore. The regression fixture exercises a correct pin set, a missing pin, an extra pin, an orphan checkpoint pin and explicit orphan retirement; the committed checkpoint pin remains intact.

Exact validation: tested commit `7426a915701cbef79953f423f7c8219d4df66965`; CI run `48448550617` SUCCESS; C++17 Release build and complete CTest **34/34 PASS**; artifact `16355022567`, SHA-256 `ef12fb0dd43f19a9e018e45352fd44b133eb8612dd41e80f9ef01ee5f12f5c96`.

Fixture resource measurements: logical payload bytes **26,021**; unique content-addressed bytes **26,021** across **9** objects; canonical manifest bytes **2,325**; store time **4,614 μs**; restore-payload verification time **855 μs**. Fixture-only; no production budget or per-operation peak-memory claim.

The exact tail-to-pin comparison and fail-closed restore sub-gate are evidenced. Manual orphan review/retirement and cross-journal atomicity remain explicit limitations; WP-20 overall exit remains open.

## 17. Interrupted manifest-last publication inventory — 2026-12-10

The checkpoint store exposes `orphan_payload_object_digests()` and `temporary_checkpoint_files()`. Before classifying payload objects, it enumerates and verifies every committed manifest and every referenced payload. It then recursively scans the content-addressed object tree, validates each object's path prefix and SHA-256 content digest, and reports only valid objects not referenced by any committed manifest. `.tmp` files are excluded from the committed-object scan and are separately reported with relative path, size and SHA-256. Corrupt objects, invalid object paths and symlinks fail closed. Both methods are inventory-only and do not delete files. Tests simulate an object written before its manifest, corrupt its bytes to confirm digest mismatch rejection, restore the correct content, and create partial object/manifest/active-pointer temporary files to confirm separate classification.

Exact validation: tested commit `dea95cdc4bc3d4df44a10cb6e605e4e8c01f76ff`; CI run `48449206506` SUCCESS; C++17 Release build and complete CTest **34/34 PASS**; artifact `16354144478`, SHA-256 `4682275cdf7268c2d034c0d15c449ff96a75f2b729170fb6fe67cdbd88ace42d`.

Fixture resource measurements: logical payload bytes **26,021**; unique content-addressed bytes **26,021** across **9** objects; canonical manifest bytes **2,325**; store time **6,487 μs**; restore-payload verification time **1,103 μs**. Fixture-only; no production resource budget or per-operation peak-memory claim.

This closes orphan-object identification and content-integrity checking for the exercised interrupted-publication case. Object cleanup, temporary-file reconciliation, automatic recovery, schema compatibility and WP-20 overall exit remain open.

## 18. Temporary-file recovery inventory — 2026-12-10

A separate `temporary_checkpoint_files()` inventory now lists `.tmp` files anywhere under the checkpoint root with their relative path, byte size and content SHA-256. The orphan payload-object inventory ignores these temporary files rather than confusing them with committed content-addressed objects. The regression fixture creates partial object, manifest and active-pointer temporary files and verifies all three are reported separately; it also confirms the content-verified orphan object remains independently classified. No automatic deletion or publication recovery is performed.

Exact validation: tested commit `2a102e860457ab528a94befea6db24a48b58d146`; CI run `48449704246` SUCCESS; C++17 Release build and complete CTest **34/34 PASS**; artifact `16355884841`, SHA-256 `1c992eaf87c16607f8ffe7f7bd8b6f1fa33a34c27273667b56c0f704eeadb637`.

Fixture resource measurements: logical payload bytes **26,021**; unique content-addressed bytes **26,021** across **9** objects; canonical manifest bytes **2,325**; store time **7,491 μs**; restore-payload verification time **992 μs**. Fixture-only.

Temporary-file inventory is now evidenced. Automatic cleanup, atomic multi-file recovery, schema compatibility, writable WP-18 resume and WP-20 overall exit remain open.


## WP-20 bounded ANA-0.6 baseline restore — 2026-12-10

The clean-process checkpoint test now exercises the accepted ANA-0.6 semantic-aware fixed-weight processor and learning-disabled runtime, rather than only a synthetic processor fixture. It captures the actual runtime/model state, persists the checkpoint and its required lineage payloads, launches a separate restore process, reconstructs the fixed processor and runtime components, reopens the WP-16 HistoryIndex, and verifies exact neural parameter identity plus restored SOE/orchestrator state. The test also verifies that an incompatible restore is rejected before the fresh runtime state is mutated.

**Exact validation:** tested commit `2a102e860457ab528a94befea6db24a48b58d146`; WP-20 CI run [48449704246](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449704246) SUCCESS; C++17 Release build; complete CTest **34/34 PASS**; artifact [16355884841](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449704246/artifacts/16355884841), SHA-256 `1c992eaf87c16607f8ffe7fbd8b6f1fa33a34c27273667b56c0f704eeadb637`.

**Disposition:** the ANA-0.6 clean-process baseline-restore sub-gate is closed for this exercised configuration and fixture. This does not establish cross-version migration, every deployment configuration, learning capability, or permission to activate a developmental checkpoint. The broader WP-20 exit remains open.


## 20. WP-20 exit review — 2026-12-10 (NOT CLOSED)

**Decision: WP-20 does not meet its implementation exit gate.** This review is deliberately non-passing; the checkpoint storage/restore fixtures and CI are green, but the two requested functional continuation capabilities are not implemented.

### Gate A — writable WP-18A/WP-18B continuation: NOT MET

Source inspection confirms:
- `ExperienceLedger` rejects a non-empty journal in its constructor. Its existing verified reader reconstructs typed `LifecycleEvent` values but does not rebuild the mutable encounter projection (task, provenance, evidence seal, prediction, feedback, execution status, completion/review state and identity indexes) needed to continue safely.
- The WP-18A RECEIVED payload currently omits some `ExecutionProvenance` members (architecture/parameter version and optional checkpoint reference), so a complete projection cannot be losslessly reconstructed from the current event schema.
- `ExperienceIntegrationLedger` also rejects non-empty journals. Its verified reader reconstructs typed `IntegrationEvent` values, but the integration bundle and review projections are not deserialized/rebuilt for post-restart review or append.
- Both verification helpers currently read the entire JSONL file into an `ostringstream` before parsing. They do not retain the event vector in verification-only mode, but they are **not streaming-memory verification**. Earlier descriptions claiming streaming verification were too strong and are corrected by this review.

Required before closure: versioned, lossless projection codecs; explicit resume/replay constructors; event/encounter/bundle identity-index reconstruction; safe treatment of incomplete encounters and partial WP-18A/WP-18B commits; single-writer ownership/locking; append-after-restart tests; corruption/truncation and duplicate-ID fail-closed tests. Do not infer atomicity across the two journals.

### Gate B — production scheduler continuation: NOT MET

The current `CheckpointContinuationMetadata` validates a generic scheduler payload and digest, provider/generator/dataset/split identities, next encounter sequence and per-encounter seed records. The WP-20 fixture manually constructs this metadata. Repository inspection did not identify a production ExperimentRunner/task-provider scheduler API that consumes this state to resume task generation and encounter dispatch. Therefore the fixture proves metadata round-trip, not actual scheduler continuation.

Required before closure: define the production scheduler/task-provider cursor contract; bind provider and generator versions plus dataset/split manifests; persist the exact next dispatch position and deterministic seed derivation; restore and execute the next scheduled task in a clean process; compare its task identity/input fingerprint with an uninterrupted control run; reject incompatible provider/config/source identities before dispatch.

### CI and evidence disposition

At head `987e7c59de12fe02ee72c2d3815a18e372ea4b01`, all nine pull-request workflow runs completed successfully, including WP-20, WP-18A, WP-18B, WP-16 and the ANA-0.6 build/hardening workflows. This validates the code currently on that head only; it does not satisfy Gates A or B because those behaviors have no implementation/acceptance tests yet.

The earlier baseline-restore sub-gate remains closed for its exercised ANA-0.6 fixture. The frozen ANA-0.6 learning-disabled baseline remains unchanged. No learner, optimizer update, training run or production checkpoint activation is authorised.

### Bounded limitations that do not independently block this developmental exit

Manual orphan-pin retirement, no automatic orphan/temp cleanup, no atomic transaction across separate WP-16/WP-20 or WP-18 journals, unauthenticated caller-supplied activation decision IDs, no production-scale resource budget/per-operation peak RSS evidence, and no cross-version migration remain explicit limitations. They must remain visible in release/activation policy and must not be represented as passed production-readiness gates.

**Final disposition:** retain PR #17 open; WP-20 status remains IMPLEMENTATION IN PROGRESS / EXIT NOT MET. Do not advance to WP-19B. Resume implementation with Gate A's versioned event/projection recovery contract, then Gate B's real scheduler cursor and clean-process continuation test. Re-run full CI on the new code head before issuing a passing exit review.

## 21. WP-20 developmental exit review — 2026-12-10 (PASS, bounded scope)

**Decision:** WP-20 meets its bounded developmental implementation exit. The two continuation gaps recorded in section 20 are closed by implementation and acceptance tests; section 20 remains as the historical non-passing review and is superseded by this section.

### Gate A — WP-18A/WP-18B journal continuation: PASS within the declared lifecycle rules

- WP-18A RECEIVED schema v2 persists complete execution provenance, including architecture version, parameter version and optional checkpoint reference. Explicit Resume verifies the journal and reconstructs typed events, task/evidence identity, provenance, prediction, feedback, execution state, review/commit state and identity indexes under a single-writer lock.
- WP-18A appends a distinct next encounter only after a completed and eligibility-reviewed boundary. An incomplete/interrupted encounter is rejected on Resume; schema-v1 journals remain read-only. Tests cover append-after-restart, correction-ID reconstruction, competing writer rejection, default CreateNew rejection and fail-closed incomplete restart.
- WP-18B explicit Resume parses canonical reference-bundle and eligibility-review payloads, rebuilds bundle/review/event indexes, validates source references and commit/review ordering, and supports append-after-restart. Tests cover duplicate identities, competing writer rejection and a bundle committed before review that is reopened and reviewed after restart.
- Cross-journal atomicity is not claimed. The safe fail-closed policy and stranded partial boundary are documented in section 7.

### Gate B — production scheduler continuation: PASS within the current generated-task provider contract

- `ExperimentRunner::run_resumable` consumes the actual `GeneratedTaskProvider` cursor and validates experiment/stream/provider/generator/dataset/split/source/config/condition identity before dispatch.
- Completed task artifacts are flushed and synced before the scheduler cursor is advanced. Continuation metadata is written to a temporary file, synced and atomically renamed; a failed replacement preserves the previous verified continuation.
- The acceptance test launches a fresh child process, reconstructs the provider, and asks the production runner to restore and dispatch the next task. It compares task identity, input fingerprint and deterministic seed against an uninterrupted control schedule.
- Resumed execution currently writes to a fresh output directory; automatic aggregation of run segments is not implemented.

### Exact validation

- Tested source/test code head: `6b734e2db96dd441502b81c3459f43e98161e12d`.
- Final PR/documentation head: `ddf756a2035ea64d82cd567ceaa5c659443f9c87`. The intervening changes after the tested source/test head are documentation and PR-record updates; no source or test code changed after the tested code head.
- WP-20 full validation on the final PR head: [run 48539269833](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48539269833), C++17 Release configuration, all-target build, complete CTest **35/35 PASS**, checkpoint resource measurements, test-registration verification and evidence preservation. Every step in the WP-20 job concluded SUCCESS.
- WP-20 evidence artifact: [16401887839](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48539269833/artifacts/16401887839), SHA-256 `b8bd8c929011218ca408c992e93dc77f245b53e27aa29c2b856aea14e8d5f485`.
- WP-20 fixture metrics: logical payload **26,279 bytes**; unique payload **26,279 bytes** across **9 objects**; manifest **2,325 bytes**; store **6,158 μs**; restore-payload verification **1,042 μs**. These are fixture-only measurements, not production budgets or per-operation peak-memory evidence.
- All **10/10 PR workflows** completed successfully at final PR head `ddf756a2035ea64d82cd567ceaa5c659443f9c87`: WP-20 [48539269833](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48539269833), WP-18A [48539269849](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48539269849), WP-18B [48539269824](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48539269824), WP-16 [48539269906](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48539269906), ANA-0.6 hardening [48539269830](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48539269830), ANA-0.5 contracts/runtime [48539269966](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48539269966), ANA-0.6 experimental infrastructure [48539269863](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48539269863), ground truth/oracle [48539269881](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48539269881), WP-14 resource campaign [48539269929](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48539269929), and WP-11–WP-13 integrated protocol [48539269891](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48539269891). All concluded SUCCESS.

### Final disposition

**WP-20 developmental implementation exit: PASS, bounded scope.** The frozen ANA-0.6 learning-disabled baseline remains unchanged. No optimizer update, training, learning activation or production checkpoint activation occurred. WP-19B remains gated behind WP-21 curriculum/retention readiness and separate explicit authorisation. The limitations in section 7 remain binding.
