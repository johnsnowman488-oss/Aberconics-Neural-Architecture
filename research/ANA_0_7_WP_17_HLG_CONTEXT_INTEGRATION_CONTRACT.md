# ANA-0.7 WP-17 — HLG Evidence, Context and Trajectory Contract

**Work package:** WP-17  
**Status:** ACCEPTED ENGINEERING CONTRACT BASELINE — WP-17A and WP-17B have `IMPLEMENTATION_PASS` records and exact CI evidence; see `research/ANA_0_7_WP_17A_IMPLEMENTATION_RECORD.md`, `research/ANA_0_7_WP_17B_IMPLEMENTATION_RECORD.md` and `research/BRANCH_EVIDENCE_LEDGER.md`. The bounded engineering acceptance retains the limitations recorded in those artifacts and does not authorise neural learning or checkpoint activation.  
**Depends on:** WP-18A core encounter/event identity; WP-16 reference and retention contract  
**HLG source inspected:** `johnsnowman488-oss/relational-grassmannian-research` main at `2e484b162e00ca2d99a9352093c69ddcd136f5f3`

## 1. Purpose and boundary

WP-17 defines provenance-preserving HLG context and trajectory references that can be associated with ANA experiences. It specifies how source assertions, evidence, revisions, temporal validity, derived context and ambiguity are represented and audited.

WP-17 does not import the HLG Python runtime, implement a new neural learner, or treat a context embedding/centroid as a substitute for evidence. The target is an ANA-owned C++ contract and adapter, with HLG research informing semantics. HLG main at the inspected commit contains a root GNU GPL-3.0 LICENSE; ANA's component-reuse ledger and THIRD_PARTY_NOTICES record scoped GPL-3.0 reuse authorisation for selected HLG semantics. This is not blanket clearance for every file or contributor: preserve notices and verify exact file history/provenance before copying additional source. This WP-17 draft uses HLG as a design reference and copies no HLG source.

## 2. HLG mainline observations and claim boundaries

The following sources were inspected at the HLG main commit above. They inform design questions; they are not evidence that ANA already implements full HLG parity.

| HLG source | Observed contract | WP-17 design implication |
|---|---|---|
| `src/rgm/relations/graph.py` | Append-only `RelationEvent`; optional event ID and direct `supersedes` link; revisions append a replacement rather than overwrite | Preserve assertion identity and append-only revision lineage |
| `src/rgm/relations/temporal.py` | Validity is half-open: event timestamp <= query time < valid_until, when an end exists | Preserve explicit temporal validity and boundary tests |
| `src/rgm/relations/schema.py` | Inverse, composition and functional-predicate semantics are declared in a schema | Store schema/version identity with derived relation/context claims; never infer undeclared composition |
| `src/rgm/leptograph/m0.py` | Closed-form reference traces for memory/history/operator dynamics under stated constant-evidence cases | Distinguish dynamical state evolution from evidence lineage; analytical cases are scoped, not general context semantics |
| `src/rgm/leptograph/m1.py` | Heterogeneous route operators and coordinate/geometric invariance primitives | Any vector/context representation needs declared spaces, dimensions and transform provenance |
| `src/rgm/leptograph/m2.py` | Route composition, cancellation/coalescence, rank/conditioning and feedback diagnostics | Preserve route/path identity and avoid silently summing away distinct supporting paths |
| `src/rgm/leptograph/m3/context.py` | Bounded metric-aware `ContextBank`; explicit ACCEPT/ABSTAIN/NOVEL decisions; ambiguity margin; repeated novelty before slot creation; full-bank abstention by default | Adopt explicit ambiguity/novelty/abstention states and no-silent-eviction as design requirements; do not equate a metric slot with an evidence-complete context |
| `src/rgm/leptograph/m3/revision.py` | Candidate operator kept separate from accepted operator until identifiability and improvement gates pass | Preserve candidate/rejected/accepted state distinctions if later context-operator learning is proposed; this is not a replacement for source-record revision history |

The HLG `ContextBank` is a bounded metric-space memory and its optional operator update is a learning mechanism. It is not, by itself, a provenance-complete HLG fact/event/context store. WP-17 therefore adopts the useful explicit decision and bounded-capacity ideas while defining evidence and lineage independently.

## 3. Core record kinds

WP-17 defines immutable, versioned records with opaque stable IDs:

1. **SourceEvidenceRef** — reference to an exact WP-18A permitted evidence item or exact retained source record, including digest, source, availability policy and access class.
2. **AssertionRef** — reference to a typed fact/event assertion, preserving its subject, predicate/type, object/attributes, event time, observation time, validity interval and source evidence.
3. **RevisionRef** — reference to an append-only correction/replacement/retraction/reinstatement event, including target, operation, evidence, observation sequence and effective time.
4. **ContextRecord** — derived, query-scoped bundle of assertion/evidence/revision references and any explicitly versioned computed representation.
5. **TrajectoryRecord** — ordered sequence of context/assertion/event references and typed relation edges, with temporal and provenance information at each step.
6. **ContextDecision** — ACCEPT, ABSTAIN, NOVEL, AMBIGUOUS or CONFLICT as distinct outcomes, with candidate scores/ranks and decision-policy identity where applicable.

Every derived record stores producer/adapter version, source HLG commit/branch used as design reference, ANA source commit, schema version, derivation policy, as-of encounter/event sequence, content digest and lineage to its inputs. HLG source pin is provenance, not a dependency or copied implementation.

## 4. Evidence lineage and semantic distinctions

Every context or trajectory claim must trace to one or more exact source evidence/assertion/revision references. Lineage must be queryable in both directions: from derived claim to supporting sources, and from a source revision to all derived contexts that depend on it.

Keep these categories distinct:
- **observed assertion:** directly present in permitted source evidence;
- **ANA prediction/inference:** generated by ANA, with producer and model/checkpoint provenance;
- **verified outcome:** later outcome explicitly verified by an authorised source;
- **derived relation/context:** computed from source records under a named schema/rule;
- **candidate context/trajectory:** proposed but not accepted under the relevant decision policy.

A prediction must not be upgraded to an observed fact merely because it appears in a context. A derived relation must identify its composition rule and the exact path/evidence supporting it. Multiple supporting paths remain individually addressable; coalescing them into one operator or summary must not erase path-level provenance.

A context assembled for encounter sequence N must not contain observations, revisions or verified outcomes that became available after N. Event time, observation/availability time and encounter sequence are separate coordinates; a fact can describe an earlier event but arrive later.

## 5. Temporal validity and revision semantics

WP-17 follows the ANA world model's stronger typed-time contract and records HLG's half-open validity convention as a compatibility invariant:

- ANA world `LogicalTime` is signed 64-bit; event time and observation time are separate.
- Validity intervals are half-open `[valid_from, valid_until)`, with an omitted end meaning open.
- Late-arriving observations are valid records; event time need not be later than observation time.
- Revision order is append/observation order; effective time may refer to an earlier or later world time.
- Replacement/correction points to the direct predecessor. Retraction does not erase the target; reinstatement is explicit and does not silently resurrect a superseded predecessor.
- A context query declares its as-of encounter sequence and world logical time. If the time mapping is unavailable, the adapter must not silently compare clocks.
- Contradictory assertions remain simultaneously inspectable with source and validity; the context decision may be CONFLICT or ABSTAIN rather than selecting one without a declared policy.

The HLG relation graph's `supersedes` field is a direct lineage edge, not a full adjudication policy. WP-17 must validate cycles, dangling links, record kind and evidence references using ANA's world-model rules.

## 6. Context assembly and decision semantics

Context assembly is a deterministic, bounded transformation over an explicit candidate set. It records:
- request/query identity and as-of sequence/time;
- candidate assertion/evidence/revision IDs;
- schema/composition rules and adapter version;
- included and excluded items with reasons;
- path/trajectory alternatives and supporting evidence for each;
- ambiguity/conflict/novelty diagnostics;
- resource use and a canonical digest.

The decision state must not collapse uncertainty into a false match:
- **ACCEPT:** one context/path satisfies the declared policy and evidence requirements.
- **ABSTAIN:** insufficient, conflicting or ambiguous evidence prevents a safe selection.
- **NOVEL:** no existing context is sufficiently close/compatible; novelty is a candidate signal, not an accepted fact.
- **AMBIGUOUS:** multiple materially different candidates remain within the declared ambiguity margin.
- **CONFLICT:** source assertions or revisions support incompatible claims under the same query scope.

The HLG M3 ContextBank illustrates ACCEPT/ABSTAIN/NOVEL and a configurable ambiguity margin. WP-17 adds AMBIGUOUS/CONFLICT as explicit semantic/evidence outcomes; metric similarity alone cannot decide factual truth. A full context store must not silently evict source records when capacity is reached. If bounded context slots are full, return an explicit capacity/abstention outcome or a separately declared reuse policy with lineage; never overwrite an accepted context invisibly.

## 7. Correction and derived-context invalidation

Corrections append new revision records. They do not rewrite the original evidence, assertion, prediction or prior context.

When a source assertion is corrected, retracted or reinstated:
- identify all derived contexts/trajectories that cite the affected assertion or revision lineage;
- append a supersession/invalidation event for each affected derived object;
- preserve the prior derived object and its original as-of view;
- recompute a new context only under a named derivation policy and new as-of sequence;
- retain both old and new results and record why the decision changed.

This is necessary to reproduce what ANA could have concluded before a correction arrived. “Current truth” must not erase historical knowledge state.

## 8. Relation to WP-18A and WP-16

- WP-18A owns the encounter identity, immutable lifecycle events, prediction-before-feedback barrier and learner/audit separation.
- WP-16 owns exact SOE snapshots/tails, temporal retrieval receipts, retention and resource boundaries.
- WP-17 owns the semantic HLG context/trajectory references and their evidence/revision lineage.
- The WP-18B experience commit may associate these three reference families, but it must not duplicate their payloads or override their owners' validation rules.

A context reference in an experience record is an address plus digest/schema/lineage identity, not an embedded unrestricted copy of all HLG or evaluator data.

## 9. Acceptance criteria

WP-17 contract/implementation acceptance requires:
1. Every derived context/trajectory resolves to exact source evidence, assertion and revision lineage.
2. Forward and reverse lineage queries return complete, deterministic reference sets.
3. Event time, observation time, world logical time and encounter sequence remain distinct; unavailable clock mappings fail closed.
4. Half-open validity boundaries and late-arriving observations are covered by tests.
5. Corrections, retractions and reinstatements append history and preserve prior as-of contexts.
6. Contradiction, ambiguity, novelty, abstention and capacity exhaustion are explicit and never silently coerced to ACCEPT.
7. Distinct supporting paths remain separately addressable even when a summary/operator is computed.
8. Future evidence is excluded from earlier as-of contexts.
9. Corrupt/dangling/cyclic references and unverified derived claims are rejected.
10. Resource/capacity limits and all selection decisions are recorded.
11. ANA-0.6 typed world/task/evidence and fixed relational runtime contracts remain unchanged.

Acceptance establishes provenance/context engineering correctness only. It does not establish semantic reasoning quality, learned relation operators, improved prediction or generalisation.

## 10. Explicit non-goals and gates

- No HLG source-code copying or runtime dependency without licence/permission review.
- No assumption that every HLG branch is merged into HLG main.
- No neural/context-operator learning, candidate promotion or self-modification.
- No replacement of exact source evidence by embeddings, centroids, relation summaries or compressed SOE state.
- No numerical context thresholds, novelty repeats, quotas or eviction parameters frozen by this draft; those require a measured protocol decision.
- No ANA-0.6 runtime mutation or scientific claim promotion.

## 11. Source references

ANA: `include/ana_world.hpp`, `include/ana_task.hpp`, `include/ana_relational.hpp`, `research/ANA_0_6_WORLD_MODEL_CONTRACTS.md`, `research/ANA_0_7_WP_18A_CORE_EXPERIENCE_RECORD_CONTRACT.md`, `research/ANA_0_7_WP_16_SOE_HISTORICAL_RETRIEVAL_CONTRACT.md`, `research/BRANCH_EVIDENCE_LEDGER.md`, `research/COMPONENT_REUSE_LEDGER.md`, `DECISIONS.md`.

HLG (all inspected at main commit `2e484b162e00ca2d99a9352093c69ddcd136f5f3`):
- `src/rgm/relations/graph.py`
- `src/rgm/relations/temporal.py`
- `src/rgm/relations/schema.py`
- `src/rgm/leptograph/m0.py`
- `src/rgm/leptograph/m1.py`
- `src/rgm/leptograph/m2.py`
- `src/rgm/leptograph/m3/context.py`
- `src/rgm/leptograph/m3/revision.py`
- `tests/test_leptograph_m3_implementation.py`
