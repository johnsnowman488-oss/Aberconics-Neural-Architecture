# ANA-0.7 WP-19A — Learning-Entry Protocol Design

**Protocol ID:** ANA-07-WP19A-DESIGN-01  
**Version:** 0.1  
**Status:** DESIGN BASELINE ACCEPTED FOR WP-20 ENGINEERING DEPENDENCY — does not approve learning, optimiser updates or checkpoint activation  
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

The protocol must distinguish:

1. **Learner-visible evidence:** information legitimately available before the prediction.
2. **Permitted feedback:** information explicitly released under the frozen protocol after prediction commitment.
3. **Evaluator-only truth:** answer keys, hidden witnesses, split labels, generator internals, future observations and scoring-only metadata.

Evaluator-only truth is never learner input by default. Feedback must carry source, availability/observation time, verification status and a policy identity. No feedback may be backdated before the prediction commitment. A completed encounter with no permitted feedback may be retained as unlabelled experience but cannot silently become a supervised target.

Held-out, validation and confirmatory records are excluded from training and tuning. The protocol must use trusted dataset-manifest split assignment; WP-16 access classes are trusted-host inputs, not independent authentication.

## 5. Eligibility and exclusion

The selector must preserve the existing eligibility vocabulary and decision provenance:

- eligible;
- deferred;
- redundant;
- ambiguous;
- contradictory;
- invalid;
- excluded.

Only records explicitly marked eligible under the frozen policy may enter a training batch. Selection must additionally verify source/feedback validity, prediction-before-feedback ordering, allowed split, complete lineage and resolvable experience integration.

The selector must fail closed for:
- missing prediction commitment or invalid event order;
- evaluator-only or held-out data exposure;
- unresolved/partial WP-18A/WP-18B association;
- invalid or unverifiable source/feedback;
- contradictory or ambiguous targets unless a later protocol explicitly defines a safe handling rule;
- stale or incompatible checkpoint ancestry;
- missing provenance or digest verification.

Redundancy handling, duplicate grouping, conflict resolution and any treatment of deferred records must be explicitly specified before WP-19B. WP-19A does not invent thresholds or silently promote ambiguous records.

## 6. Update schedule and batch manifest

The initial WP-19B variant is **reproducible batch update**. No per-task immediate mutation is permitted by this protocol.

A frozen batch manifest must identify:
- batch ID and schema version;
- exact ordered experience IDs and content digests;
- eligibility policy/version and selection rationale;
- sampling method, ordering and any weighting;
- excluded/deferred/redundant record accounting;
- feedback policy and split identity;
- parent checkpoint ID and architecture/schema compatibility;
- learner implementation commit, configuration and optimiser definition;
- all random seeds and deterministic execution settings;
- resource budget and measured resource summary;
- predeclared evaluation protocol and candidate disposition.

The manifest must make a batch reconstructable without copying evaluator-only information into learner-visible fields. Batch construction must be deterministic for a fixed manifest and source set, or explicitly record all nondeterministic inputs.

No numeric batch size, update frequency, learning rate, retention quota or resource ceiling is set here. Such values require evidence-backed protocol decisions and must be frozen before confirmatory execution.

## 7. Candidate evaluation and rejection

An update produces a candidate state; it does not become active by construction.

Before WP-19B execution, the frozen experiment protocol must define:
- the primary learning question and narrow target capability;
- matched learning-disabled and fixed-weight controls;
- training/development/validation/held-out separation and leakage controls;
- prediction-before-feedback audit;
- candidate evaluation order and permitted validation use;
- earlier-task retention, delayed retrieval and forgetting checks;
- correction/contradiction handling;
- resource ceilings and stop conditions;
- acceptance, rejection and rollback criteria.

A failed, incomplete or resource-exceeding candidate remains inspectable as rejected/diagnostic. It must not replace the parent checkpoint or active pointer. Held-out/confirmatory data cannot be used for tuning or candidate selection.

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

WP-19A may exit as **PROTOCOL_DESIGN_PASS** only when repository records contain:

1. A versioned and reviewed learning-entry protocol consistent with the accepted WP-18A/WP-18B contracts and the proposed experience-preservation policy.
2. A precise learning-unit definition and complete source/lineage requirements.
3. Explicit learner-visible, permitted-feedback and evaluator-only information boundaries.
4. Eligibility selection, fail-closed exclusions and unresolved ambiguity/conflict policy.
5. A reproducible batch-manifest schema and declared deterministic inputs.
6. Candidate evaluation, rejection, rollback and baseline comparison criteria.
7. Explicit WP-20 checkpoint and WP-21 curriculum/retention dependencies.
8. Resource metrics and the known measurement/durability limitations.
9. A repository decision identifying the protocol version and whether it is approved for the next engineering stage.

Passing WP-19A is protocol-design evidence only. It does not authorise checkpoint activation, WP-19B training, optimiser updates, external data adoption or scientific claim promotion.

## 12. Required sequence

1. WP-19A protocol design/review and explicit protocol decision.
2. WP-20 immutable checkpoint implementation and exit review.
3. WP-21 curriculum/retention test readiness and baseline fixtures.
4. Separate explicit learning-entry authorisation.
5. WP-19B bounded batch learner implementation and candidate evaluation.
6. WP-22 resource governance throughout, with cumulative evidence retained.

ANA-0.6 remains frozen and independently runnable throughout.


## 13. Design decision — 2026-12-09

**Decision:** D-0019 accepts ANA-07-WP19A-DESIGN-01 v0.1 as the frozen learning-entry protocol design input for the subsequent WP-20 checkpoint engineering stage.

**Authority and boundary:** the user explicitly approved proceeding with the proposed sequence on PR #17. This acceptance is limited to protocol design and engineering dependency. It does not approve the broader ANA-07-EXP-PRES-01 policy, does not authorise WP-19B, neural parameter updates, optimiser execution, active checkpoint movement, external dataset adoption or scientific claim promotion. The WP-20 checkpoint policy remains subject to its own exit gate. ANA-0.6 remains the frozen learning-disabled baseline.

**Change control:** any material change to the learning unit, feedback boundary, eligibility semantics, batch manifest or evaluation/rejection rules requires a versioned WP-19A protocol revision and a new recorded decision.
