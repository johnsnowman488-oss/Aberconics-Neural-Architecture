# ANA-0.6 Shared World Model Contracts

**Status:** Accepted WP-10-A implementation contract  
**Parent:** ANA-0.6 Development Plan  
**Task semantics:** ANA-0.6 Synthetic Task Specification  
**Execution:** C++17; no Python runtime or data-preparation dependency

## 1. Scope of WP-10-A

WP-10-A establishes the canonical, append-only world record model and its validation/fingerprint contract. It does not yet implement task-family generators, ground-truth solvers, architecture adapters, or task-capability experiments. Those follow as separate WP-10 increments after the base records are tested.

The world model is independent of ANA's runtime libraries. It is a generator/evaluator data contract, not an extension of the relational Store and not a neural input in itself.

## 2. Canonical records

All identifiers are opaque strings, unique across all record kinds within one world. They must not encode answer, entity role, record order, split, or generator position. Human-readable labels are optional display metadata and are not identifiers.

### Entity
- opaque entity ID;
- non-empty entity type;
- optional display label.

### Object value
A fact object is exactly one of:
- an entity reference to an entity in the same world; or
- a typed literal with a non-empty datatype and lexical value.

Typed literals retain their datatype; the world model must not collapse numbers, dates, booleans and strings into an untyped string.

### Fact assertion
- opaque fact ID;
- subject entity ID;
- typed predicate;
- typed object value;
- one evidence ID for this assertion;
- signed 64-bit event time and observation time;
- optional half-open validity interval [valid_from, valid_until); omitted end is open;
- optional direct supersession parent fact ID.

Multiple sources asserting the same proposition are represented as separate fact assertions with separate IDs and evidence records. This preserves the existing ANA relation contract's one-source-evidence-ID-per-fact shape without losing provenance.

### Event
- opaque event ID and non-empty event type;
- typed named attributes;
- event time and observation time;
- one evidence ID;
- optional direct supersession parent event ID.

Events are distinct from fact assertions. A fact can describe a state or relation; an event describes an occurrence.

### Evidence
- opaque evidence ID;
- source identity;
- provenance description;
- observed content;
- availability-policy identifier.

Evidence availability is not inferred from source identity. A task instance later declares the exact evidence IDs it is permitted to expose.

### Revision
- opaque revision ID;
- target kind (fact or event) and target ID;
- operation (replace, correct, retract, reinstate);
- observation time and effective time;
- evidence ID documenting the revision;
- replacement record ID for replace/correct; absent for retract/reinstate.

Revisions are appended, never applied by overwriting historical records. A replacement record's supersedes link identifies its direct predecessor. Retraction or deactivation of a successor must not implicitly resurrect a superseded predecessor; reinstatement must be explicit.

## 3. Time contract

- Time is a signed 64-bit logical tick, not a wall-clock timestamp.
- Event time and observation time are separate fields.
- A validity interval is optional. If present, its start is explicit and its end is optional.
- Validity is half-open: valid_from <= t and (valid_until is absent or t < valid_until).
- Adjacent intervals may meet at one tick without overlapping.
- No ordering assumption is made that event time must be later than observation time; late-arriving and out-of-order observations are valid.
- Revision observation order is append order. Revision records may describe earlier effective/event times.

## 4. Append-only and referential-integrity rules

A world is constructed by appending records. The API exposes read-only record collections and no update/delete operation.

Validation enforces:
- non-empty world ID and generator version; supported schema version;
- globally unique, non-empty record IDs;
- valid entity references for fact subjects and entity-valued objects;
- valid evidence references for facts, events and revisions;
- unique event attribute names;
- valid interval boundaries (valid_until > valid_from);
- valid same-kind supersession references with no self-links or cycles;
- replace/correct revisions have an existing replacement record whose direct predecessor is the target;
- retract/reinstate revisions have no replacement record;
- revision targets and replacement records have the declared record kind;
- revision observation times do not move backwards in append order.

World validation is explicit and is run before fingerprinting, task generation or dataset export. Adding a record rejects immediately detectable local violations; whole-world validation catches cross-record and cycle violations.

## 5. Determinism and fingerprints

The world stores schema version, world ID, root seed and generator version. The reproducibility fingerprint is computed from a canonical representation:
- record collections are ordered by opaque ID for fingerprinting, independent of insertion order;
- event attributes are ordered by attribute name;
- revision-log order is preserved because it is semantically meaningful;
- every typed value, time, interval, evidence link and supersession link contributes;
- the fingerprint uses the existing non-cryptographic FNV-1a convention and is only a reproducibility key.

SHA-256 artifact integrity remains WP-13 and must not be conflated with this fingerprint.

## 6. Relationship to ANA relational runtime

Do not change ana::relational::RelationFact in WP-10-A. Its current fields are a constrained runtime adapter:
- it has one source_evidence_id per assertion;
- its object is a string rather than a typed variant;
- it stores double event/observation times;
- it has event_time and optional valid_until, but no independent valid_from.

The accepted ANA-0.6 mapping treats the world validity lower bound as the existing RelationFact.event_time field for retrieval validity. This is an explicit adapter mapping, not a redefinition of canonical world event time. The canonical world record remains authoritative and retains the distinct event time. Any later adapter must preserve typed-literal identity and provenance and must document this time mapping; it must not invent a context or separate valid_from field in the current ANA relation API.

WP-10-A does not silently flatten or project world facts into the ANA Store. Architecture-specific input adapters and matched evidence access are handled in WP-11.

## 7. Acceptance for WP-10-A

- C++17 world records compile as an independent library with no ANA runtime dependency.
- Construction rejects duplicate IDs and invalid immediate references.
- Whole-world validation rejects dangling references, invalid intervals, duplicate attributes, invalid revisions and supersession cycles.
- Edge fixtures cover empty world, typed entity/literal objects, open and half-open intervals, adjacent intervals, negative logical ticks, late observations, revisions, retraction and explicit reinstatement.
- Canonical fingerprint is stable across repeated calls and record insertion-order permutations, and changes when any semantically relevant field changes.
- Sanitizer and full-build CI pass.
- No task instance exposes ground truth or witness IDs; that separation is introduced and tested in the next WP-10 increment.

## 8. Explicitly deferred

TaskSpec/TaskInstance/GroundTruth schemas, permitted-evidence packets, world-level split manifests, deterministic ID allocation and independent reference solvers are WP-10-B. F1–F4 generators and exhaustive small-world oracle comparisons follow after those contracts. JSON import/export and cryptographic artifact digests remain WP-13.
