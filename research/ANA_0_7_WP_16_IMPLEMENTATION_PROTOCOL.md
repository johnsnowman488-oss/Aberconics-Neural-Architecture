# ANA-0.7 WP-16 Implementation Protocol

**Protocol ID:** ANA-07-WP16-ENG-01  
**Version:** 1.0  
**Status:** FROZEN FOR WP-16 ENGINEERING CONTRACT AND IMPLEMENTATION  
**Depends on:** WP-18A engineering pass (ANA-07-WP18A-ENG-01)  
**Branch/PR:** `ana-0.7/wp-18a-core-experience-contract` / PR #13  
**ANA baseline:** `2b1ce722503d432e4b0161eb93c9140a878181f8`  
**WP-18A tested head:** `8636dec246a6ddc44443177e01998b0efbc0526b`

## 1. Question and evidence class

Can ANA retain and retrieve exact, bounded historical references to SOE snapshots, cycle traces and WP-18A encounter events with deterministic selection, explicit gaps/tombstones, integrity verification and resource accounting, without changing ANA-0.6 SOE update semantics or claiming that a compressed SOE state reconstructs arbitrary history?

Evidence class: **IMPLEMENTATION**. No task-performance, retention-benefit or learning hypothesis is tested.

## 2. Source-of-truth constraints

- `ana::temporal::Snapshot` is exactly `Config + Kernel + State`.
- `Config` fields: dimension, channels, dt, leak and mode.
- `Kernel` fields: gamma and weights.
- `State` fields: u, flattened chi and simulation time. There is no trace-matrix field in the current type.
- `LearningDisabledOrchestrator::Checkpoint` is a current runtime checkpoint containing temporal snapshot, relational store snapshot, neural parameter version and optional last cycle trace. It is not a historical tail.
- `CycleTrace` is one exact runtime trace. It includes a seed and audit/provenance fields; the learner projection must not expose those fields by default.
- The current SOE remains a flat vector-valued bank with multiple exponential timescales.

No additional state fields, hierarchy levels, clocks or retention capabilities may be inferred.

## 3. Reference and snapshot contract

Implement distinct schema-versioned record kinds:
- `SOE_STATE_SNAPSHOT`: exact temporal Snapshot plus stream/encounter/cycle identity, capture point, producer/config identity and SHA-256 digest.
- `SOE_CYCLE_TRACE`: exact CycleTrace plus source experience/cycle identity and digest. Exact retention does not imply learner access to every trace field.
- `EXPERIENCE_EVENT`: reference to an immutable WP-18A event, identified by stream, experience, event ID/sequence and digest.
- `EXACT_TAIL_MANIFEST`: ordered exact references over an inclusive bounded encounter/event range, with explicit gaps and tombstones.

Snapshot serialization must round-trip every field in the actual source structs and reject invalid dimensions, non-finite values, inconsistent vector sizes, unknown enum values and unsupported schema versions. A snapshot is exact only for its capture boundary. Do not call it a transcript or a full history.

## 4. Time and ordering

- Encounter sequence within a stream/fork is the authoritative cross-encounter ordering.
- Event sequence is the within-stream append ordering.
- SOE simulation time and world-model LogicalTime are separate clocks. A conversion requires an explicit versioned mapping; absent mapping means incomparable.
- Capture boundary must identify pre-cycle or post-cycle and the exact cycle ID. Never infer it from the vector contents.
- Retrieval windows are explicit and bounded. Future encounters are excluded.

## 5. Retrieval policy and receipt

A request must identify request ID, current experience/sequence, stream/fork, query identity, temporal range, allowed reference kinds, access policy and caller-supplied limits for candidate count, returned bytes and work/compute.

The selection policy is deterministic and versioned. The receipt records:
- exact request and policy identity/version;
- candidate set or digest-addressable candidate manifest;
- ordered selected refs and selection reasons/tie-breaks;
- excluded refs with explicit reason;
- gaps, missing members, tombstones and expired/evicted payloads;
- bytes inspected/returned, candidate count, work units and truncation;
- receipt digest.

No numeric retention horizon, quota, score weight or compute budget is invented by this protocol. The request must supply explicit limits; absent/zero/invalid limits fail closed. Numeric defaults require measured evidence and a later protocol revision.

## 6. Retention and eviction

- Retention policy is versioned and deterministic.
- Exact payloads, snapshots, tail manifests, indexes and tombstones have distinct retention classes.
- Eviction never rewrites source events or surviving manifests to imply continuity.
- Evicted references resolve to explicit tombstones, never stale or fabricated bytes.
- A payload cannot be deleted while a live reference claims it is available.
- No silent eviction of accepted references.
- This stage defines mechanisms and accounting, not production retention quotas.

## 7. Resource accounting

Measure separately:
- bytes by reference kind and retention class;
- snapshot capture and serialization duration;
- bytes and candidates inspected/returned per retrieval;
- retrieval latency, work units and peak working memory;
- index/manifest overhead;
- eviction/tombstone work and cumulative storage.

No performance superiority or SOE compression claim follows from implementation correctness.

## 8. Acceptance tests

1. Snapshot serialization round-trips every actual Config/Kernel/State field, including mode and flattened chi.
2. Invalid dimensions, mismatched arrays, non-finite values and unsupported schemas fail closed.
3. Snapshot capture point and cycle/encounter identity are preserved and verified.
4. Exact-tail manifests resolve only to exact immutable refs and represent gaps/tombstones explicitly.
5. Snapshot refs are never accepted where exact trace/event refs are required.
6. Retrieval excludes future encounters and disallowed streams/forks/access classes.
7. Deterministic policy yields deterministic selection, ordering and tie-breaks.
8. Candidate, byte and compute/work limits are enforced; no unbounded history request is accepted.
9. Corrupt, mismatched, stale, evicted and unavailable refs fail closed with explicit reasons.
10. Retrieval receipts reconstruct selected/excluded/missing refs and resource costs.
11. Eviction is reproducible and never silently erases lineage.
12. Existing ANA-0.6 temporal update ordering, flat-bank semantics, checkpoint/restore behaviour and all prior tests remain unchanged.

## 9. Explicitly deferred

- HLG context/trajectory payloads and semantic revision lineage (WP-17).
- Neural learning, online parameter changes and context-operator updates.
- Developmental checkpoint manifests/activation (WP-20).
- Numeric retention quotas/horizons, novelty weights or confirmatory performance claims.
- WP-18B complete experience association and generic runner integration.

## 10. Implementation mapping and current engineering evidence

The first implementation pass is on the shared ANA-0.7 branch/PR and maps to the contracts above:

- `SnapshotStore` serializes the actual `Config + Kernel + State` snapshot in a versioned `ANASNP01` binary envelope using fixed-width little-endian fields and binary64 values. Schema v2 stores the snapshot access class and retains schema-v1 read compatibility. Schema v2 adds the immutable access-class identity while retaining schema-v1 read compatibility. It round-trips dimension, channels, timestep, leak, mode, gamma, weights, `u`, flattened `chi` and simulation time. SHA-256 content addressing, a length-prefixed stream/snapshot identity index, durable writes and explicit `BEFORE_CYCLE`/`AFTER_CYCLE` plus source-commit/config-fingerprint identity are enforced.
- `HistoryPayloadStore` retains exact trace/event payload bytes as immutable content-addressed blobs. The CycleTrace serializer covers all current trace fields; its writer fixes access policy to `ANA_WP16_AUDIT_ONLY`. The WP-18A lifecycle-event adapter verifies the event digest before storing its canonical JSON.
- `HistoryIndex` persists an `ANAHIDX1` append-only, sequence- and SHA-256 hash-chained journal. Replay verifies the complete chain and rejects truncated, reordered, duplicate or digest-mismatched entries. Journal appends use OS advisory file locking plus an expected-size fence. Concurrent stale writers are rejected and must reopen/replay; this is not multi-writer merge or fork/recovery semantics.
- References carry record kind, immutable identity, digest, payload size, access-policy identity and retention class. Snapshot references additionally carry capture point, source commit and config fingerprint.
- Retrieval uses a per-stream sequence-ordered index and lower/upper bounds to visit only the requested encounter window. Candidate/work budgets stop the scan; partial receipts carry an uninspected count and incomplete-manifest flags, and cannot be sealed as exact-tail manifests. Future encounters are counted separately without scanning their payload descriptors. Selection is deterministic: encounter sequence, item sequence, record kind, then record ID. The receipt seals the complete request/window/policy/budgets, candidate-set digest, ordered selections and selection/tie-break reasons, exclusions, gaps, truncation and resource counters.
- Resource accounting defines one work unit as one candidate check plus `ceil(reference_descriptor_bytes / 64)`; inspected bytes and returned reference bytes are descriptor bytes. Referenced payload bytes are reported separately because retrieval returns references, not payload bodies. Operation metrics are returned separately from the deterministic receipt and include elapsed nanoseconds, bytes/work units, a working-set estimate and the process-lifetime peak resident-set observation sampled at operation completion. The process high-water mark is not attributable to one operation; per-operation peak RSS remains unmeasured. `HistoryIndexResourceStats` reports journal bytes, estimated index memory, counts by record kind/retention class, and indexed versus live payload bytes by retention class. Live digest reference counts make shared-blob GC proportional to indexed digests rather than rescanning every record for every blob.
- Exact-tail manifests and retrieval receipts are persisted as immutable canonical JSON artifacts. Tail manifests preserve selected members, explicit sequence gaps and full tombstone references with retention-policy identity. Versioned tombstone events are appended to the index journal. Explicit garbage collection removes a snapshot/trace/event blob only when the verified index contains no live reference to its digest; identity indexes and tombstone lineage remain.
- Normal payload resolution uses `HistoryIndex` with a versioned `HistoryAccessPolicyRegistry`: request roles are checked against each reference's stored access class and allowed record kinds. Default learner policy can access development-class records only; validation and held-out records map to separate audit classes and are excluded without returning their split labels. Auditor policy can inspect all classes. `history_record_access_class_for_split` maps the evaluator-side `ana::task::Split` to a storage access class; `history_record_access_class_for_task` derives it from a `DatasetManifest` and task world ID. The caller must validate the task against the source world with `DatasetManifest::validate_task` before assigning the access class; split membership is not added to `TaskInstance`, `EvidencePacket`, `CycleTrace` or learner payload. Exact string-match overloads and low-level store reads remain compatibility/storage primitives and are not the registered authorisation path. The registry is an application-supplied trusted policy object, not user authentication.

**Expanded CI evidence:** C++17 release build and complete CTest passed **30/30** on commit `874a6342e1326cde1ba2b9bdb4ed13fc98247559`; [WP-16 CI run](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47374613887), [evidence artifact](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47374613887/artifacts/15861387365). The initial storage/index implementation pass remains recorded in the branch evidence ledger.

### Remaining WP-16 exit work

This is an implementation pass, not a claim that the complete WP-16 exit gate is closed:

- An optional orchestrator `CycleCaptureHook` now persists the pre-cycle snapshot, post-cycle snapshot and exact `CycleTrace` on successful cycles, and a diagnostic trace on failed cycles. The caller must still supply stable stream/experience/encounter/cycle IDs, record IDs, source commit and config fingerprint; no IDs or provenance are inferred. The hook is opt-in to preserve existing 0.6 callers.
- Access-class enforcement is provided by the versioned registry and split-class mapping. The host must still derive the class from its trusted `DatasetManifest`/split context and supply the trusted registry; the library does not authenticate callers or independently reconstruct dataset membership. Policy assignment remains the caller's responsibility.
- Retrieval and storage operations report elapsed time, an estimated working set and the process-lifetime peak RSS sampled at completion. That high-water value cannot be attributed to an individual operation; a true per-operation peak resident-memory measurement remains open.
- The journal uses an OS file lock plus a size fence to reject stale writers; multi-writer merge and fork/recovery semantics are not implemented. The in-memory ordered index scales with the number of retained references, even though each retrieval scan is window- and budget-bounded.
- Retention is explicit: a versioned tombstone followed by safe garbage collection. No automatic retention horizon, quota or score-weighted eviction is introduced.

These limitations remain in the WP-16 exit review. They do not authorise WP-17 before WP-16 acceptance, and do not change ANA-0.6 or enable neural learning.

**Stop condition:** WP-16 passes all declared tests and records its evidence entry. Only then proceed to WP-17. WP-18B follows WP-17. The broader learning/checkpoint gate remains separate.
