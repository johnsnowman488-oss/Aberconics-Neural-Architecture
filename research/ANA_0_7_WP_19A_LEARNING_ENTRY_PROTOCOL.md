# ANA-0.7 WP-19A — Learning-Entry Protocol Design

**Protocol ID:** ANA-07-WP19A-DESIGN-01  
**Version:** 0.3  
**Status:** v0.1 accepted historically under D-0019 for WP-20 engineering; v0.2 superseded by scoped v0.3 accepted under D-0021 for WP-19B prototype implementation  
**Scope:** protocol contract and acceptance criteria; no learner implementation, neural parameter update, optimiser execution or checkpoint activation

## 1. Purpose and boundary

WP-19 is split into two independently gated stages:

- **WP-19A:** define and freeze the learning-entry protocol, including what constitutes a learning example, which experience records may be selected, what feedback may be consumed, how a batch is constructed, how a candidate update is evaluated and how failure is rejected.
- **WP-19B:** implement one bounded selective batch-learning mechanism only after the checkpoint and curriculum/retention dependencies have passed their own exit gates and a separate explicit learning authorisation is recorded.

WP-19A does not authorise training. ANA-0.6 remains the frozen learning-disabled reference. Existing experience recording and retrieval remain distinct from parameter learning.

## 2. Normative inputs and precedence

This design is constrained by:

- `research/ANA_0_7_EXPERIENCE_PRESERVATION_AND_CHECKPOINT_POLICY.md` (ANA-07-EXP-PRES-01);
- the accepted WP-18A core experience contract and WP-18B experience integration/eligibility records;
- WP-16 historical retrieval and WP-17 evidence/context contracts and their accepted limitations;
- `docs/DEVELOPMENT_ROADMAP.md`, `research/RESEARCH_REGISTER.md` and `research/BRANCH_EVIDENCE_LEDGER.md`;
- ANA-0.6 task, split, evaluator and baseline contracts.

If a proposed WP-19A choice conflicts with an accepted contract or recorded limitation, the accepted repository contract prevails. WP-19A must not silently reinterpret a missing capability as implemented.

## 3. Learning unit and source identity

The candidate learning unit is a **committed encounter experience**, not a raw task prompt or evaluator answer key.

Every selected unit must resolve to:
- one immutable WP-18A experience identity and committed lifecycle;
- the exact WP-18B reference/eligibility association, where required by the selected experience;
- the task/world/generator or dataset identity and source commit;
- the permitted evidence visible before prediction;
- prediction commitment identity and ordering relative to feedback;
- feedback source, availability and verification metadata, if feedback exists;
- exact SOE/HLG references and lineage used by that encounter, without treating compressed SOE state as an exact transcript or an in-memory HLG payload as restart-durable.

A missing, unresolved or partially integrated cross-journal association is not a valid learning unit. Because WP-18A and WP-18B journals are not atomic, the learner-side selector must require a complete resolvable association and fail closed on partial integration.

## 4. Feedback and information-access boundary

The protocol distinguishes:

1. **Learner-visible evidence:** information legitimately available before prediction, represented by the exact permitted TaskInstance/EvidencePacket and its policy/fingerprint.
2. **Permitted feedback:** explicitly authorised information released only after the prediction has been durably committed.
3. **Evaluator-only truth:** answer keys, hidden witnesses, split labels, generator internals, future observations and scoring-only metadata.

The accepted WP-18A implementation establishes the ordering contract:
- evidence must be sealed before prediction;
- PredictionCommitted is appended and flushed before the evaluator callback is invoked by execute_prediction_barrier;
- append_feedback rejects calls before prediction commitment and requires the explicit_authorised argument;
- FeedbackItem.available_sequence must be greater than or equal to the encounter sequence;
- the append-only journal assigns a later contiguous event_sequence to the feedback event;
- learner_projection exposes only authorised_feedback, never GroundTruth or split membership.

WP-19B must verify the exact sealed WP-18A journal, event chain, prediction event and feedback event. It must require both the later event_sequence and a valid availability sequence; timestamps or caller-supplied payload fields alone do not prove ordering. Feedback with an invalid verification status, missing source/policy, or a policy not authorised by the frozen experiment is not a target.

A completed encounter with no authorised feedback is retained as unlabelled experience but is not a supervised training example. A feedback event that is present but was not explicitly authorised is invalid for learning. Evaluator-only truth remains in a separate audit/evaluator projection and must never be copied into learner-visible fields.

Split assignment comes only from the canonical DatasetManifest/world fingerprint. Split labels are evaluator/host-side metadata and must not enter the learner projection. Only Development worlds may supply training records. Validation worlds are reserved for the frozen acceptance role defined in section 7. HeldOut worlds and confirmatory records are sealed from training, tuning and candidate selection.

## 5. Eligibility and exclusion

### 5.1 Preserve the implemented WP-18 source axes

WP-18 does not implement one seven-valued eligibility enum. The accepted source contracts expose separate axes:

- WP-18A IntegrityEligibility: VALID, INVALID, INCOMPLETE.
- WP-18A AccessEligibility for retrieval and learning: ELIGIBLE, DEFERRED, EXCLUDED.
- WP-18B ReferenceIntegrity: VALID, INCOMPLETE.
- WP-18B AccessEligibility for retrieval and learning: ELIGIBLE, DEFERRED, EXCLUDED, with the additional implementation invariant that ReferenceEligibilityReview::validate rejects learning=ELIGIBLE. WP-18B learning status is therefore not a positive learning authorisation.

WP-19B must preserve these fields independently and record the exact source event IDs, policy IDs/versions and journal digests. It must not rewrite WP-18 records or claim that REDUNDANT, AMBIGUOUS or CONTRADICTORY are existing WP-18 enum values.

### 5.2 WP-19 selector disposition is a separate derived axis

The WP-19 selector defines its own versioned disposition vocabulary:
- CANDIDATE_ELIGIBLE — all source, feedback, split, lineage and authorization gates pass; this means eligible for a proposed batch, not active learning or checkpoint activation.
- DEFERRED — a resolvable record is incomplete for a stated, potentially remediable reason; it is not selected.
- REDUNDANT — an exact duplicate under the frozen duplicate-key rule; it is not selected and is linked to the canonical representative.
- AMBIGUOUS — evaluator outcome or target is ambiguous; excluded from supervised batches by default.
- CONTRADICTORY — verified feedback conflicts with the frozen target/evidence or unresolved revision lineage; excluded by default.
- INVALID — source integrity, event order, digest, provenance or schema verification fails.
- EXCLUDED — held-out/validation/confirmatory split, policy prohibition, explicit source exclusion or non-remediable failure.

These selector dispositions are stored in a WP-19 batch-selection record, not written back into WP-18A/WP-18B source journals.

### 5.3 Mandatory source gates

A record may be CANDIDATE_ELIGIBLE only if all of the following are true:

1. WP-18A journal is fully verified; the encounter has one complete RECEIVED → EVIDENCE_SEALED → PREDICTION_COMMITTED → EXPERIENCE_COMMITTED → ELIGIBILITY_REVIEW lifecycle (or a separately specified, non-training failure disposition).
2. WP-18A integrity is VALID and WP-18A learning access is ELIGIBLE under the exact recorded policy version.
3. Prediction is present and committed before any feedback. Each feedback item is explicitly authorised, has an accepted verification status/source/policy, and appears after the prediction in the contiguous journal event_sequence.
4. The encounter belongs to a Development world in the frozen DatasetManifest. Validation and HeldOut records are never in a training batch.
5. Every required WP-18B bundle is committed and reviewed; its exact experience-commit ID/digest and encounter identity match WP-18A; reference integrity is VALID; every WP-16/WP-17 reference actually included in the learner projection has retrieval access ELIGIBLE and resolves under its access policy; WP-18B learning access is not EXCLUDED. WP-18B DEFERRED remains non-authorising and does not override any WP-18A or WP-19 selector gate. A required reference with retrieval DEFERRED is not selected until resolved; retrieval EXCLUDED is a hard exclusion.
6. If the encounter genuinely requires no WP-16/WP-17 references, the WP-19 selection record must contain an explicit NO_REFERENCES_REQUIRED declaration with reason and policy version. Missing bundle/review without that declaration is unresolved and fails closed.
7. WP-19B must consume committed historical experiences through a read-only, verified projection interface. The current WP-18A learner_projection() is available only while an encounter is active; read_verified_journal() returns verified events but not a structured historical learner-projection enumerator. WP-18B exposes verified events but no public typed historical bundle/review lookup. Before batch selection, WP-19B must add/test a read-only enumerator (or equivalent canonical export) that verifies both journal chains, reconstructs complete encounter projections and bundle/review associations, preserves learner/evaluator separation, and rejects partial cross-journal state. It must not use writable Resume as a read path or parse unverified journal bytes ad hoc.
8. A frozen, versioned task-prediction adapter maps only permitted TaskInstance/EvidencePacket inputs and the architecture's NeuralOutput to the WP-18A PredictionData schema (status, answer elements and witness references). It must not read GroundTruth, hidden witnesses, split membership, generator internals, future observations or WP-18B eligibility/review metadata. Its adapter ID/version, decoder/output-schema version, configuration digest and implementation revision are recorded in provenance, EncounterExperienceBinding and the batch manifest. The current WP-21 runtime probe records NeuralOutput diagnostics only; it does not produce task-level PredictionData. Until this adapter contract and a non-learning baseline fixture exist, answer-level supervised batch selection and answer-retention claims are blocked.
9. Task, dataset, generator, evaluator, architecture, configuration, parent checkpoint, source revision and all required content digests are complete and compatible with the frozen experiment.
10. The task has a verified target under the frozen feedback policy. RESOLVED targets may be candidates. NO_MATCH is a candidate only for a task explicitly declared ClosedWorld with a complete evidence policy. AMBIGUOUS, CONFLICT and INSUFFICIENT_EVIDENCE targets are not supervised targets by default. No target is inferred when feedback is absent.

A separate, explicit learning-entry authorisation is still mandatory before any WP-19B training execution. The historical-projection interface in item 7 is an implementation prerequisite; without it the selector cannot safely reconstruct committed experiences and WP-19B must not begin. WP-18A learning=ELIGIBLE and WP-18B learning=DEFERRED are source gates, not that authorisation. WP-18B learning=EXCLUDED is a hard exclusion.

### 5.4 Deterministic duplicate, deferred and conflict handling

The selector computes a duplicate_key_sha256 over a canonical, versioned learner-side tuple: TaskSpec fingerprint, permitted EvidencePacket fingerprint, prediction canonical payload, ordered authorised-feedback canonical payloads, execution status, architecture/parameter/checkpoint identity and relevant policy versions. Encounter IDs, stream IDs and wall-clock timestamps are excluded from the key; the source encounter IDs and commit digests remain recorded in the duplicate-group evidence.

Only byte-identical canonical tuples share a duplicate key. Do not infer semantic redundancy from similar text, overlapping evidence or a model embedding. Within each duplicate group, select the earliest encounter_sequence, then lexicographically smallest experience_id as the canonical representative; classify all other members REDUNDANT and retain their IDs/digests in the batch manifest. If predictions or feedback differ, the records are not duplicates.

DEFERRED records never enter a batch. They may be reconsidered only after a new source event or a new versioned eligibility policy/review; no automatic promotion or retroactive feedback is permitted. AMBIGUOUS and CONTRADICTORY records are excluded from supervised batches unless a later protocol version explicitly defines a safe target representation and a separate acceptance test. INVALID and EXCLUDED records cannot be overridden by batch selection.

## 5.5 Exact WP-21 encounter to WP-18 experience binding

WP-21 curriculum identity and WP-18 experience identity are separate namespaces. WP-19B must not infer one from the other or use task_id alone as a join key.

For every WP-21 encounter, the runner must write exactly one host-side EncounterExperienceBinding containing:
- binding schema ID/version and binding policy ID/version;
- WP-21 protocol ID/version, curriculum manifest ID/fingerprint, condition ID, adapter fingerprint and exact encounter_id/order index;
- task_id, world_id/world fingerprint, task fingerprint, permitted-evidence fingerprint, evaluator fingerprint, split and difficulty schema/vector;
- prediction-adapter ID/version, decoder/output-schema version and configuration digest;
- WP-18A stream_id, unique experience_id, encounter_sequence, EXPERIENCE_COMMITTED event ID and digest;
- either the exact WP-18B bundle ID and REFERENCE_BUNDLE_COMMITTED / REFERENCE_ELIGIBILITY_REVIEWED event IDs and digests, or an explicit NO_REFERENCES_REQUIRED declaration with reason and policy version;
- the binding record digest and source revision.

Binding validation is one-to-one: every curriculum encounter has exactly one binding; no WP-18A experience ID or (stream_id, encounter_sequence) is reused; task/world/evidence identity and the WP-18A committed task projection match the curriculum entry; WP-18B references bind to that exact commit. Delayed-revisit and post-sequence-retention encounters use new encounter IDs and new WP-18A experience IDs even when they intentionally repeat the same task/world. Reusing the original experience record would collapse the temporal evidence being measured and is invalid.

The binding is host/evaluator-side metadata. Split, seed, difficulty vector, evaluator fingerprint, answer key and WP-18B access/review state must never be inserted into LearnerProjection or passed to the architecture adapter. Matched-condition runs share the same curriculum identity and permitted task/evidence fingerprints but use separate run streams and unique experience IDs. A missing, duplicate, conflicting or partial binding is INVALID/DEFERRED and fails closed; it is not repaired by guessing from event order.

## 6. Update schedule and batch manifest

The first WP-19B variant is reproducible batch update. No per-task immediate mutation is permitted. A batch is a proposed update input; it is not itself permission to execute an optimiser.

The versioned batch manifest must identify:
- batch ID, schema version, protocol ID/version and selector-policy ID/version;
- exact ordered selected experience IDs, WP-18A commit event IDs/digests and WP-18B bundle/review IDs/digests or explicit NO_REFERENCES_REQUIRED declarations;
- exact duplicate keys/groups, canonical representatives and REDUNDANT member accounting;
- per-record WP-18 source-axis values and WP-19 selector disposition, reason and policy version;
- all DEFERRED, AMBIGUOUS, CONTRADICTORY, INVALID and EXCLUDED IDs with reason and digest; counts alone are insufficient;
- DatasetManifest ID/fingerprint, Development split identity and explicit exclusion of Validation/HeldOut/confirmatory records;
- exact WP-21 EncounterExperienceBinding IDs/digests for every selected encounter, with unique WP-18A experience/sequence and matching WP-18B bundle/review or no-reference declaration;
- feedback policy/version, feedback IDs/digests, source, availability sequence, verification status and prediction/feedback event IDs/order;
- sampling method, deterministic ordering/weighting and all seeds;
- parent checkpoint ID/digest, architecture/schema compatibility, task-prediction adapter ID/version and decoder configuration digest, implementation commit, configuration and optimiser definition;
- deterministic execution settings, compute/resource budget and stop conditions;
- frozen evaluation protocol ID/version, acceptance/rejection criteria and candidate disposition.

The batch must be reconstructable from exact source records and manifest without copying evaluator-only truth into learner-visible fields. Canonical serialization, ordering, duplicate-key computation and all selection decisions must be deterministic. Any nondeterministic input must be recorded. A batch with a missing source digest, unresolved cross-journal reference, invalid split, or unknown selector disposition is rejected in full; do not silently drop the bad record and continue with a changed batch.

No numeric batch size, update frequency, learning rate or resource ceiling is set by this design. These are experiment-specific values that must be justified, frozen and separately approved before any learning-enabled execution.

## 7. Candidate evaluation and rejection

An update produces a diagnostic candidate state; it does not become active by construction. The initial protocol permits one predeclared candidate configuration per frozen experiment. Repeated hyperparameter search or selecting among multiple candidates using validation outcomes is prohibited under this baseline.

Data roles are:
- **Development:** training-batch source and implementation/debugging. Any training/tuning use must be declared in the frozen experiment.
- **Validation:** reserved for one predeclared, frozen pass/fail acceptance assessment of the single candidate against fixed criteria. Validation is never gradient/update input, hyperparameter or threshold tuning input, curriculum/generator selection input, or a basis for choosing among candidate variants.
- **HeldOut/confirmatory:** sealed until the candidate, analysis plan and acceptance decision are frozen. Never use for training, tuning, debugging-driven redesign or candidate selection. Any access is a separately authorised confirmatory evaluation, not a tuning loop.

Before WP-19B execution, the frozen experiment protocol must define the primary learning question, target capability, candidate architecture/update, batch size, learning rate, optimiser, update budget, random seeds, resource budget, matched learning-disabled/fixed-weight controls, prediction-before-feedback audit, validation pass/fail rules, earlier-task retention and delayed-retrieval metrics, correction/contradiction rules, stop conditions and rollback criteria.

A failed, incomplete or resource-exceeding candidate remains inspectable as rejected/diagnostic and must not replace the parent checkpoint or active pointer. The parent checkpoint and ANA-0.6 baseline remain unchanged. No active-pointer movement is authorised by WP-19A or WP-21.

## 8. Checkpoint dependency and lifecycle

WP-19B depends on WP-20. Before any candidate update can be produced or activated, WP-20 must establish:
- immutable content-verified manifests and complete payload verification;
- exact parent/child checkpoint lineage;
- restore and continuation checks under declared deterministic guarantees;
- fork isolation;
- rollback that leaves the prior active checkpoint unchanged after candidate failure;
- independent preservation and restore of the ANA-0.6 learning-disabled baseline.

The checkpoint contract must represent all state needed to reproduce the update and continue the learner, including weights, optimiser state, SOE state and selected tails, HLG context/trajectory references and payload availability limits, experience/batch lineage, RNG/continuation metadata, code/configuration and validation/resource evidence.

No partial checkpoint may be activated. WP-19A defines requirements only; WP-20 supplies the implementation evidence.

## 9. WP-21 curriculum and retention dependency

Before WP-19B, WP-21 must establish the sequential task curriculum and baseline evaluation fixtures needed to measure:
- acquisition on later encounters;
- delayed retrieval and reuse of earlier experience;
- retention and forgetting on earlier task families;
- correction, revision and contradiction handling;
- composition and transfer under controlled task order;
- matched learning-disabled and fixed-weight baselines.

WP-21 readiness before WP-19B means the task sequence, split boundaries, metrics, baseline fixtures and analysis rules are frozen. It does not mean learning-enabled comparisons are run before WP-19B is separately authorised.

## 10. Resource governance

WP-22 resource governance applies throughout. At minimum, report record storage, selected-tail storage, HLG payload/reference availability, retrieval work, batch construction, update/training cost, inference cost and checkpoint storage/restore cost.

Existing measurement limitations remain explicit: WP-16 operation-local working-set values are estimates and RSS is a process-wide high-water sample, not per-operation peak RSS. WP-17 byte accounting is estimated and its context/trajectory payload store is in-memory. No protocol may report these as measured per-operation peak memory or durable HLG payload recovery.

## 11. WP-19A exit criteria

WP-19A may exit as PROTOCOL_DESIGN_PASS only when repository records contain:

1. A versioned and reviewed learning-entry protocol consistent with the accepted WP-18A/WP-18B contracts and with the explicitly PROPOSED status of ANA-07-EXP-PRES-01.
2. A precise committed-encounter learning unit and complete source/lineage requirements.
3. Explicit learner-visible, authorised-feedback and evaluator-only information boundaries, with prediction-before-feedback verified by journal event sequence.
4. A selector contract that preserves WP-18 source axes and defines separate deterministic WP-19 dispositions, duplicate grouping, deferred handling and fail-closed ambiguity/conflict rules.
5. A canonical batch-manifest schema sufficient to reconstruct the exact ordered batch, duplicate groups, exclusions, feedback, split, checkpoint ancestry and deterministic settings.
6. A frozen Development/Validation/HeldOut policy: Development may supply training; Validation is a single frozen pass/fail acceptance role only; HeldOut/confirmatory remains sealed and is never used for tuning or candidate selection.
7. Candidate evaluation, rejection, rollback and matched-baseline criteria, plus explicit WP-20 checkpoint and WP-21 curriculum/retention dependencies.
8. Resource metrics and known WP-16/WP-17 measurement/durability limitations; experiment-specific numeric limits remain a separately approved pre-execution decision.
9. A frozen task-prediction adapter contract that maps permitted inputs and NeuralOutput to WP-18A PredictionData without evaluator/hidden-label access, plus a non-learning fixture proving its output schema and provenance. If answer-level predictions are not in scope, a versioned decision must explicitly redefine the learning target as representation-level.
10. A repository decision identifying the exact accepted protocol version and its scope. That decision must explicitly state that it does not authorise WP-19B training or checkpoint activation.

Passing WP-19A is protocol-design evidence only. It does not authorise checkpoint activation, WP-19B training, optimiser updates, external data adoption or scientific claim promotion.

## 12. Required sequence

1. WP-19A protocol design/review and explicit protocol decision.
2. WP-20 immutable checkpoint implementation and exit review.
3. WP-21 curriculum/retention test readiness and baseline fixtures.
4. Separate explicit learning-entry authorisation.
5. WP-19B bounded batch learner implementation and candidate evaluation.
6. WP-22 resource governance throughout, with cumulative evidence retained.

ANA-0.6 remains frozen and independently runnable throughout.


## 13. Historical design decision — 2026-12-09

**Decision:** D-0019 accepts ANA-07-WP19A-DESIGN-01 v0.1 as the frozen learning-entry protocol design input for the subsequent WP-20 checkpoint engineering stage.

**Authority and boundary:** the user explicitly approved proceeding with the proposed sequence on PR #17. This acceptance is limited to protocol design and engineering dependency. It does not approve the broader ANA-07-EXP-PRES-01 policy, does not authorise WP-19B, neural parameter updates, optimiser execution, active checkpoint movement, external dataset adoption or scientific claim promotion. The WP-20 checkpoint policy remains subject to its own exit gate. ANA-0.6 remains the frozen learning-disabled baseline.

**Change control:** any material change to the learning unit, feedback boundary, eligibility semantics, batch manifest or evaluation/rejection rules requires a versioned WP-19A protocol revision and a new recorded decision.


## 14. Cross-check amendment — 2026-12-10

**Version:** ANA-07-WP19A-DESIGN-01 v0.2.  
**Status:** PROPOSED — replaces v0.1 only after explicit review/acceptance for WP-19B design use. D-0019 remains the historical acceptance of v0.1 as the WP-20 engineering input; it is not retroactively changed.

This amendment is based on direct inspection of the accepted WP-18A/WP-18B source contracts and the WP-21 curriculum schema. It resolves the following v0.1 ambiguities:
- the seven-value eligibility vocabulary is a WP-19 selector disposition, not a WP-18 enum; source integrity/access axes are preserved exactly;
- WP-18B's learning axis cannot be ELIGIBLE in the current implementation, so it is a non-authorising reference gate; a separate explicit learning-entry decision remains mandatory;
- duplicate grouping is exact canonical-content equality, not semantic similarity; canonical representative and redundant accounting are deterministic;
- DEFERRED records are never auto-promoted; ambiguity, contradiction, invalidity and exclusion fail closed;
- Development alone supplies training records; Validation is a frozen one-candidate pass/fail acceptance role only; HeldOut/confirmatory records are sealed and not used for tuning or selection;
- prediction-before-feedback is checked against the append-only WP-18A event sequence as well as the feedback availability sequence;
- a complete batch manifest records every selected and non-selected record, source digest, reference association, split, feedback, task-prediction adapter and checkpoint lineage;
- the missing read-only historical projection/enumeration API is an explicit WP-19B implementation prerequisite, not an assumed WP-18 capability;
- task-level PredictionData must come from a frozen adapter that consumes permitted inputs only; the current runtime diagnostic is not an answer-producing adapter.

**Proposed decision D-0020:** accept v0.2 as the corrected WP-19A protocol design baseline for WP-19B planning, while keeping the separate learning-entry authorisation, numeric experiment budgets, optimiser execution, candidate activation and confirmatory execution closed. This proposed decision is not yet accepted. No WP-19B implementation or learning execution may begin until the user accepts the v0.2 design and separately authorises the learning-entry experiment.


## 15. Scoped prototype amendment — 2026-12-10

**Version:** ANA-07-WP19A-DESIGN-01 v0.3.  
**Status:** ACCEPTED under D-0021 for the bounded WP-19B prototype only. The historical D-0019 acceptance of v0.1 for WP-20 engineering remains unchanged. The v0.2/D-0020 cross-check is retained as historical design evidence and is superseded where this section states otherwise.

This amendment preserves the source-axis, feedback-order, duplicate, exclusion, split and candidate-lineage corrections introduced in v0.2. It narrows two implementation prerequisites to avoid duplicating mechanisms or blocking a prototype on future durability work:

1. **Historical projection access:** a durable read-only historical projection enumerator is deferred for WP-19B v0.1. The prototype must capture the current encounter's WP-18A learner projection, verified lifecycle event IDs/digests and corresponding WP-18B bundle/review (or explicit no-reference declaration) from the live in-process ledgers before advancing to the next encounter. It must fail closed on partial, missing or unresolved associations. It must not parse raw journal bytes, bypass verification, or train from a reconstructed unverified payload. Cross-process/resumed historical batch selection remains out of scope.
2. **Task prediction adapter:** the adapter is part of the WP-19B trainable readout, not a separate frozen non-learning component. It maps only the current permitted NeuralOutput representation to WP-18A PredictionData using a frozen decoder schema and a Development-only label vocabulary derived from explicitly authorised post-prediction feedback. The readout weights are the only trainable parameters in v0.1. The base ANA-0.6 representation processor remains fixed. The adapter must not access GroundTruth, hidden witnesses, split labels, generator internals, future observations or WP-18B eligibility/review metadata. Unknown output labels must abstain; witness prediction is out of scope in v0.1.

The WP-19B protocol freezes the one-candidate update budget, Development-only training, single frozen Validation pass, HeldOut exclusion, bounded gradient/parameter deltas, immutable child checkpoint and rollback behavior before execution. The user has explicitly authorised actual bounded parameter updates only within this isolated experimental scope. No ANA-0.6 mutation, candidate activation, production deployment, confirmatory campaign or broad scientific claim is authorised.

These amendments supersede WP-19A v0.2 items 7 and 8 of section 5.3, criterion 9 of section 11, and any statement that the historical enumerator or a separate non-learning adapter must exist before WP-19B v0.1 can begin. All other v0.2 selector and information-boundary rules remain in force.
