# ANA-0.7 WP-16 — SOE Historical Retrieval Contract

**Work package:** WP-16  
**Status:** ACCEPTED ENGINEERING CONTRACT BASELINE — WP-16 implementation exit accepted 2026-12-04; the original design-draft status is superseded by `research/ANA_0_7_WP_16_EXIT_REVIEW.md`. Learning/checkpoint entry remains separately gated.  
**Depends on:** WP-18A core encounter identity and immutable event contract  
**Baseline reviewed:** ANA `main` at `2b1ce722503d432e4b0161eb93c9140a878181f8`

## 1. Purpose and boundary

WP-16 defines how later encounters may request and receive bounded historical SOE state and exact historical records. It does not make the SOE bank a lossless archive and does not define HLG context/trajectory payloads (WP-17).

The central distinction is between:

1. **Exact encounter history:** immutable, addressable task/evidence/prediction/lifecycle events retained under policy.
2. **Exact SOE state snapshot:** a captured copy of the SOE configuration, kernel and state at a declared capture boundary.
3. **SOE-derived summary or compressed state:** a projection/summary useful for temporal context but not an exact reconstruction of the events that produced it.

Only the first two may be described as exact. A state snapshot is exact for the captured state and capture point; it is not a transcript of arbitrary earlier observations.

## 2. ANA-0.6 source constraints

The existing implementation provides a sound state snapshot primitive but not a complete historical retrieval subsystem:

- `ana::State` contains `u`, flattened `chi` and simulation `time` (`include/ana_memory.hpp`).
- `ana::temporal::Snapshot` contains SOE `Config`, `Kernel` and `State`; `TemporalProcessor::snapshot/restore` exposes the current state (`include/ana_temporal.hpp`).
- `LearningDisabledOrchestrator::Checkpoint` contains a temporal snapshot, relational store snapshot, neural parameter version and last cycle trace (`include/ana_orchestrator.hpp`). It is a current runtime checkpoint, not a historical tail index or developmental checkpoint.
- `CycleTrace` records cycle/observation/source identity, a seed, event/observed/processing time, input features, temporal readout, neural input/output, retrieved fact IDs, relation query/status/conflicts and execution flags. It is one cycle trace, not a queryable retained history by itself. Its seed and any audit-only fields must not be exposed through a learner projection merely because the exact trace is retained.
- The current SOE has one flat vector-valued bank with multiple exponential timescales; channels are not hierarchical memory levels.

Therefore WP-16 must add an explicit history-reference and retention layer. It must not claim that the existing SOE state or current runtime checkpoint already provides this capability.

## 3. Reference kinds

WP-16 defines versioned references, not a new generic vault. Every reference resolves to an immutable payload or an explicit tombstone.

| Reference kind | Exact meaning | Required identity |
|---|---|---|
| `SOE_STATE_SNAPSHOT` | Captured SOE config/kernel/state at one declared post/pre-cycle boundary | snapshot ID, schema, encounter/cycle sequence, capture point, digest |
| `SOE_CYCLE_TRACE` | Exact retained cycle trace and its source encounter | trace ID, encounter ID, cycle ID, sequence, digest |
| `EXPERIENCE_EVENT` | Exact WP-18A lifecycle/prediction/feedback event selected as temporal history | event ID, experience ID, event sequence, digest |
| `EXACT_TAIL_MANIFEST` | Ordered manifest of exact retained references over a bounded sequence range | tail ID, stream/fork ID, inclusive range, ordered member refs, digest |

A tail manifest is a bounded index over exact records; it is not a new copy of the records and not a compressed SOE state. A state snapshot and an exact tail are separate objects and must never share a type tag.

Every reference carries schema version, stable opaque ID, source commit/runtime identity, stream/fork identity, encounter sequence or range, capture boundary, content digest, retention class and availability status. Reference resolution must verify digest and identity before exposing content.

## 4. Temporal and capture semantics

- The authoritative ordering key is WP-18A `encounter_sequence` within a named stream/fork, with event sequence as the within-encounter order. Wall-clock timestamps are descriptive provenance only.
- SOE simulation `State.time` remains its own numeric time domain. ANA world-model `LogicalTime` is signed 64-bit task/world time. No implicit conversion or equality between these clocks is permitted.
- Any mapping between simulation time, world logical time and encounter sequence must be explicit, versioned and validated. Missing mapping means the clocks are incomparable.
- A snapshot records whether it was captured immediately before or after a named cycle/encounter transition. The capture point cannot be inferred from the state vector.
- Snapshot payloads preserve exactly the fields present in the ANA-0.6 types: `Config` (dimension, channels, `dt`, leak, mode), `Kernel` (`gamma`, weights) and `State` (`u`, flattened `chi`, simulation time). The current `ana::State` has no trace-matrix field; WP-16 must not invent one or claim to preserve it.
- Historical ranges are explicit and bounded. Open-ended “all history” requests are invalid unless a separate resource policy explicitly bounds them.
- A tail may include exact event/trace references plus a snapshot anchor, but must state gaps and missing/evicted members. It must not silently fill gaps from a compressed state.

## 5. Query and retrieval receipt

A retrieval request contains:
- request ID and requesting experience/encounter ID;
- stream/fork scope and current encounter sequence;
- query/task identity and the declared temporal question or window;
- permitted reference kinds and access/split policy;
- maximum candidate count, maximum returned bytes and compute budget;
- retrieval-policy ID/version.

Selection must be deterministic under a frozen policy. The receipt records:
- request and policy identity/version;
- exact candidate set or a digest-addressable candidate manifest;
- selected ordered reference IDs and their sequence/capture points;
- selection reasons and tie-break decisions;
- excluded candidates with reason (wrong stream, after-current/future sequence, split/access restriction, corrupt digest, expired/evicted, wrong reference kind, outside temporal window);
- missing ranges/gaps and tombstones encountered;
- bytes inspected/returned, candidates inspected, elapsed time and any truncation;
- receipt digest.

No candidate from a later encounter sequence may be returned to an earlier encounter. Retrieval must not expose evaluator-only truth, held-out labels, hidden witnesses or generator internals merely because an artifact is addressable. WP-18A learner-projection rules continue to govern experience events.

## 6. Retention and deterministic eviction

Retention policy is versioned and frozen before confirmatory use. It defines independent limits for:
- exact event/trace payloads;
- SOE state snapshots;
- tail manifests/indexes;
- metadata/tombstones;
- per-stream and global storage;
- retrieval candidate and response budgets.

No numeric horizon, quota, prioritisation weight or eviction threshold is asserted in this draft. Those are protocol parameters and must be selected from measured storage/retrieval costs and the intended task cadence, not invented retrospectively.

Eviction rules:
- are deterministic for identical policy, stream history and resource state;
- preserve immutable identity and a tombstone containing the evicted reference, reason, sequence/range, policy version and digest of the last retained manifest;
- never rewrite a surviving tail to imply continuity across a gap;
- never evict a referenced payload while leaving a live reference that claims it is resolvable;
- treat exact payload deletion and snapshot retention as separate decisions;
- preserve negative, failed, interrupted and superseded encounter events under the retention class declared by policy.

A compact index may survive after a payload is evicted, but it must resolve to an explicit unavailable/tombstone result, not stale bytes or fabricated content.

## 7. Resource accounting

Measure and report separately:
- persistent bytes by reference kind and retention class;
- index/manifest overhead;
- bytes read and returned per retrieval;
- candidate count and selection operations;
- snapshot capture/serialization time;
- retrieval latency distribution and peak working memory;
- eviction/tombstone work and cumulative storage growth.

Do not infer storage cost from vector dimensions alone; include metadata, serialization, indexes and duplicated payloads. Do not conflate process high-water RSS with per-component allocation.

## 8. Acceptance criteria

WP-16 contract/implementation acceptance requires:
1. Snapshot round-trip preserves all declared SOE config/kernel/state fields and capture boundary.
2. Exact-tail manifests resolve only to exact immutable members and expose explicit gaps/tombstones.
3. State snapshots are never accepted where an exact event/trace is required.
4. Retrieval is bounded by declared candidate, byte and compute budgets.
5. Deterministic policy yields deterministic ordering and tie-breaks.
6. Future encounters, other forks and disallowed split/access classes are excluded.
7. Corrupt, mismatched, stale and evicted references fail closed with explicit reasons.
8. Eviction is reproducible and emits auditable tombstones without rewriting surviving source records.
9. Retrieval receipts reconstruct selected, excluded and missing references plus resource costs.
10. Existing ANA-0.6 SOE update ordering, flat-bank semantics and checkpoint/restore tests remain unchanged.

An implementation pass demonstrates bounded retrieval correctness, not that SOE retrieval improves task performance or that SOE compresses arbitrary history.

## 9. Explicitly deferred

- HLG semantic context, relation/trajectory construction and correction interpretation (WP-17).
- Neural learning, online parameter changes and context-operator updates.
- Developmental checkpoint manifests and activation (WP-20).
- Numeric retention limits, selection weights and confirmatory performance claims until protocol freeze.

## 10. Source references

ANA: `include/ana_memory.hpp`, `include/ana_temporal.hpp`, `include/ana_orchestrator.hpp`, `research/ANA_0_7_EXPERIENCE_PRESERVATION_AND_CHECKPOINT_POLICY.md`, `research/ANA_0_7_WP_18A_CORE_EXPERIENCE_RECORD_CONTRACT.md`, `AGENTS.md`.
