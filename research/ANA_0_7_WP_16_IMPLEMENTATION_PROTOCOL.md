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

**Stop condition:** WP-16 passes all declared tests and records its evidence entry. Only then proceed to WP-17. WP-18B follows WP-17. The broader learning/checkpoint gate remains separate.
