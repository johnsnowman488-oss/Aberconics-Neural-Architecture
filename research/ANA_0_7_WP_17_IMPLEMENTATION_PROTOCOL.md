# ANA-0.7 WP-17 Implementation Protocol

**Protocol ID:** `ANA-07-WP17-ENG-01`  
**Version:** 1.0  
**Status:** FROZEN FOR ENGINEERING IMPLEMENTATION  
**Dependency:** WP-18A engineering pass and WP-16 exit review closed  
**Implementation branch:** `ana-0.7/wp-16-exit-wp-17-context`  
**PR:** New stacked PR; base is the WP-18A/WP-16 parent branch `ana-0.7/wp-18a-core-experience-contract`  
**Language/build:** C++17, CMake, CPU-first  
**HLG design-source pin:** `johnsnowman488-oss/relational-grassmannian-research` main `2e484b162e00ca2d99a9352093c69ddcd136f5f3`  
**Evidence class:** Engineering contract/integrity validation only. No reasoning, learning or generalisation claim.

## 1. Purpose and implementation boundary

Implement ANA-owned, provenance-preserving records for source evidence, typed assertions/events, append-only revisions, query-scoped contexts, trajectories and explicit context decisions. Derived context must remain reproducible from exact source references and a named derivation policy.

HLG informs semantics only. This protocol does not import the HLG Python runtime, copy HLG source, add an HLG runtime dependency, or treat metric context slots/embeddings as evidence. Verify the current ANA component-reuse ledger and contributor provenance before any future source reuse. Preserve the existing ANA GPL-3.0 third-party notices where applicable.

WP-17 does not modify ANA-0.6 task/world/relational semantics, WP-16 payloads or access rules, WP-18A lifecycle events, neural parameters, optimiser state or checkpoint activation.

## 2. Source constraints reconciled before implementation

The implementation must use the actual ANA source contracts:

- `ana::world::LogicalTime` is signed 64-bit.
- `EvidenceRecord` has opaque ID, source, provenance, observed content and availability-policy ID.
- `FactRecord` has typed `ObjectValue`, evidence ID, separate event/observed times, optional `ValidityInterval` and optional direct `supersedes` link.
- `EventRecord` has typed attributes, separate event/observed times, evidence ID and optional direct supersession.
- `RevisionRecord` identifies target kind/ID, operation, observed/effective times, evidence and optional replacement ID.
- `ValidityInterval::contains` and the accepted world contract use half-open intervals `[valid_from, valid_until)`.
- Existing `ana::relational::Store` is a constrained runtime adapter with double time fields and a narrower object representation. Do not extend or silently reinterpret it as the canonical WP-17 record store.
- Dataset/task split membership and access classes are assigned only by the trusted host boundary established in WP-16. WP-17 must carry and enforce the supplied access class; it does not authenticate the host.

The canonical world model is the source of typed fact/event/evidence/revision identity. WP-17 may reference its records by stable ID plus world/schema/fingerprint identity; it must not create a second conflicting fact schema.

## 3. Record and reference model

Implement immutable, schema-versioned, opaque-ID records/references for:

1. **SourceEvidenceRef** — world ID/schema/fingerprint, evidence ID, content digest, availability-policy identity and access class.
2. **AssertionRef** — world identity, record kind (fact/event), record ID, exact source evidence reference, content digest and temporal coordinates.
3. **RevisionRef** — immutable revision ID, target kind/ID, operation, direct predecessor/replacement lineage, evidence reference, observation sequence and effective logical time.
4. **ContextRecord** — immutable query-scoped set of assertion/evidence/revision references, named schema/derivation policy, as-of encounter sequence and world logical time, explicit included/excluded members, decision diagnostics, producer identity and digest.
5. **TrajectoryRecord** — ordered context/assertion/event references and typed relation edges. Every path retains its own witness/source lineage; no path coalescing may erase provenance.
6. **ContextDecision** — exactly one of ACCEPT, ABSTAIN, NOVEL, AMBIGUOUS, CONFLICT or CAPACITY_EXCEEDED, with non-empty reason, policy identity/version, candidate references and deterministic diagnostics.

All records include schema version, stable ID, producer/adapter version, ANA source revision, HLG design-source pin, derivation policy, as-of encounter/event sequence, content digest and exact input lineage. HLG source pin is provenance, not a linked dependency.

## 4. Temporal and revision semantics

- Keep event time, observation/availability time, world logical time and encounter sequence as distinct coordinates.
- Use signed 64-bit logical time; do not cast to floating point for canonical comparisons.
- Validity is half-open: `valid_from <= t && (!valid_until || t < valid_until)`.
- Late-arriving evidence is valid: event time may precede observation time.
- A context request must state as-of encounter sequence and world logical time. Any conversion between SOE simulation time, world logical time and encounter sequence requires an explicit versioned mapping; absent mapping means incomparable and must fail closed or return ABSTAIN with a reason.
- A context for encounter N excludes records/revisions whose observation/availability sequence is later than N, even if their event time is earlier.
- Revisions append; they never mutate source facts/events or prior contexts. Replacement/correction points to the direct predecessor. Retraction does not erase the target. Reinstatement is explicit and cannot silently resurrect a superseded predecessor.
- Validate revision target kind, evidence references, direct predecessor links, replacement kind, cycles and dangling links.
- Contradictory assertions remain inspectable. Without an explicit adjudication policy, return CONFLICT or ABSTAIN, never choose one silently.

## 5. Evidence and trust boundaries

- Every assertion must resolve to exact source evidence permitted under the supplied WP-16 access class/policy.
- Every derived context/trajectory claim must resolve transitively to exact source evidence and assertion/revision inputs.
- Learner-facing context must not include evaluator-only truth, hidden witness sets, split labels, generator root seeds, private source-world state or future observations.
- Preserve observed assertion, ANA prediction/inference, verified outcome and derived relation/context as distinct provenance classes. A prediction is never upgraded to observed fact by inclusion in a context.
- The WP-17 store is not an authentication system. It accepts a trusted access decision from the host and enforces the supplied policy/reference class.
- Exact source evidence is authoritative; embeddings, centroids, similarity scores and summaries are optional derived metadata only and cannot replace evidence.

## 6. Context assembly and bounded decisions

Context assembly is a deterministic transformation over an explicit candidate set. Each request supplies request/query identity, stream/fork identity, as-of encounter sequence, world logical time, allowed record kinds/access classes, schema and derivation-policy identities, plus candidate/byte/work limits.

The result records candidate-set digest, selected and excluded references with reasons, ordered paths, contradictions, ambiguity diagnostics, missing/dangling/expired references, resource counters and canonical digest.

Decision meanings:

- **ACCEPT:** exactly the declared policy's evidence and lineage requirements are met.
- **ABSTAIN:** insufficient or unsafe evidence prevents selection.
- **NOVEL:** no existing context satisfies the declared compatibility policy; novelty is a candidate signal, not a factual conclusion.
- **AMBIGUOUS:** multiple materially distinct candidates remain unresolved.
- **CONFLICT:** source assertions/revisions support incompatible claims in the same query scope.
- **CAPACITY_EXCEEDED:** a caller-supplied bound prevents complete evaluation.

Do not freeze numerical similarity thresholds, novelty-repeat counts, context quotas or eviction scores in this protocol. Missing/zero/invalid resource limits fail closed. Full-capacity conditions must be explicit; accepted source evidence and prior contexts are never silently overwritten or evicted.

## 7. Correction and reverse lineage

The store must support deterministic forward and reverse lineage queries.

When a source assertion is corrected, retracted or reinstated:
- preserve the original source record and all previously derived contexts/trajectories;
- find every derived record that directly or transitively depends on the affected assertion/revision;
- append an invalidation/supersession event for affected derived records;
- preserve each record's original as-of view and digest;
- recompute only under a named policy and new as-of sequence;
- retain both old and new contexts and the reason for any decision change.

A revision must not mutate or delete the prior derived object. A source-to-derived index is rebuildable from immutable lineage records and must be verifiable.

## 8. Initial implementation increments

**WP-17A — canonical evidence/assertion/revision graph**
- Add ANA-owned C++17 types and validation using the existing world record types.
- Add exact evidence/assertion/revision references, append-only revision graph, half-open temporal query and deterministic forward/reverse lineage.
- Validate world identity/schema/fingerprint, access class, evidence references, revision target/replacement kind, cycle/dangling rejection and late observations.
- Add focused tests without modifying `ana::world` or `ana::relational::Store`.

**WP-17B — context/trajectory derivation**
- Add immutable query-scoped ContextRecord and ordered TrajectoryRecord.
- Preserve multiple witness paths and exact lineage; enforce as-of filtering, explicit time mapping and deterministic bounded assembly.
- Add ACCEPT/ABSTAIN/NOVEL/AMBIGUOUS/CONFLICT/CAPACITY_EXCEEDED outcomes and correction-driven derived-record invalidation.
- Add forward/reverse lineage and replay tests.

Do not start WP-18B until WP-17A and WP-17B acceptance evidence is recorded.

## 9. Acceptance tests

1. Every source evidence/assertion/revision reference resolves to the exact world/schema/fingerprint and digest.
2. Every derived context/trajectory resolves to exact source evidence and full assertion/revision lineage.
3. Forward and reverse lineage queries return complete, deterministic reference sets.
4. Event time, observation time, world logical time and encounter sequence remain distinct.
5. Half-open validity boundaries, open intervals, adjacent intervals, negative ticks and late-arriving observations are tested.
6. As-of contexts exclude future-observed evidence/revisions even when event time is earlier.
7. Explicit versioned time mappings are required for cross-clock comparisons; absent mappings fail closed.
8. Corrections, replacements, retractions and reinstatements append history and preserve prior as-of contexts.
9. Supersession/revision cycles, dangling links, wrong-kind links and digest mismatches fail closed.
10. Contradiction, ambiguity, novelty, abstention and capacity exhaustion remain explicit and are never silently coerced to ACCEPT.
11. Distinct supporting paths remain separately addressable; summaries cannot erase path lineage.
12. Candidate/byte/work bounds are enforced and all selection/exclusion/resource decisions are recorded.
13. Access-class enforcement consumes the trusted WP-16 decision and does not infer split membership.
14. Existing ANA-0.6 world/task/relational/temporal tests and WP-16/WP-18A suites remain unchanged and pass.

## 10. Reporting and stop conditions

Record compiler/build/platform, source and HLG pin, commit, tests, candidate and byte/work bounds, context/trajectory counts, lineage counts, rejection reasons and artifact digests.

Permitted disposition labels: `IMPLEMENTATION_PASS`, `PARTIAL`, `INVALID_RUN`, `INCONCLUSIVE`. No semantic reasoning quality, learning benefit, prediction improvement or generalisation claim follows from this engineering protocol.

Stop WP-17 only when WP-17A and WP-17B acceptance tests pass and the evidence ledger records the exact tested commit and CI artifacts. WP-18B remains gated.