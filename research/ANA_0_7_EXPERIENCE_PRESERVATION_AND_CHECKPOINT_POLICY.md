# ANA-0.7 Experience Preservation and Checkpoint Policy

**Policy ID:** ANA-07-EXP-PRES-01  
**Version:** 0.2  
**Status:** PROPOSED — requires explicit approval at the ANA-0.7 entry gate  
**Implementation status:** Not implemented by ANA-0.6

## 1. Purpose and distinctions

ANA must preserve what happened during a task independently of whether it changes neural parameters.

- **Experience retention** preserves a provenance-linked account of an encounter and its permitted evidence/outcome.
- **Learning** uses eligible experience to update trainable parameters or explicitly versioned associations.
- **Checkpointing** preserves a reproducible snapshot of the complete developmental state.
- **Activation** designates a validated checkpoint for subsequent encounters.

Recording an experience does not imply learning. A checkpoint implementation pass does not establish task capability or learning benefit. This policy does not introduce a separate general-purpose Experience Vault; it uses the existing experiment/artifact and provenance substrate.

## 2. Encounter lifecycle and commit point

1. **RECEIVED:** record task identity/family, generator or dataset version, seed/source identity and encounter sequence.
2. **EVIDENCE_SEALED:** record exactly what ANA could see, including permitted-evidence packet identity/fingerprint and policy identity.
3. **PREDICTION_COMMITTED:** persist answer, abstention/uncertainty, confidence where defined, witnesses/provenance and model/checkpoint identity **before feedback is exposed**.
4. **FEEDBACK_RECORDED:** append only feedback permitted by the frozen protocol, with source, availability time and verification status. Evaluator-only truth is not automatically learner feedback.
5. **EXPERIENCE_COMMITTED:** seal an immutable record linking task, visible evidence, prediction and available feedback/outcome. Without feedback, retain as unverified/unlabelled experience; do not invent a target.
6. **ELIGIBILITY_REVIEW:** classify eligible, deferred, redundant, ambiguous, contradictory, invalid or excluded, with reason and policy version.
7. **UPDATE_PROPOSED:** if authorised, construct a reproducible batch from eligible records; otherwise retain experience without changing weights.
8. **UPDATE_EVALUATED:** compare candidate and parent states using predeclared validation/retention checks.
9. **CHECKPOINT_COMMITTED or UPDATE_REJECTED:** preserve candidate and evaluation either way. Activate only a candidate meeting frozen criteria.

Prediction-before-feedback is mandatory for learning/prediction claims. Hidden answer keys, witness sets, split labels, generator internals and future observations must never enter learner inputs merely because they exist in evaluator artifacts.

## 3. Experience record contract

Use a versioned, append-only schema. At minimum record:

- record ID, schema version, encounter sequence and lifecycle status;
- task ID/family, task-spec version, generator/dataset version and source commit;
- permitted evidence packet ID/fingerprint and evidence-policy identity;
- architecture version, active checkpoint ID and runtime configuration;
- prediction/answer, abstention/uncertainty, confidence where supported and cited witnesses;
- prediction order/time and the model state that produced it;
- feedback/outcome, source, availability time and verification status, if any;
- provenance links to facts, events, revisions and selected SOE/HLG context;
- eligibility decision/reason, policy version and batch membership;
- content digest and parent/revision links.

Corrections append a new revision/event referencing the superseded record. Never silently rewrite the original prediction, feedback or experience. Preserve the distinction between observation, inference, prediction and verified outcome. Learner-visible fields must remain separate from evaluator-only truth, hidden witnesses and split metadata.

## 4. Retention and SOE/HLG boundaries

Do not treat compressed SOE state as an exact archive of arbitrary history.

- Preserve compact encounter metadata and provenance within the declared retention horizon.
- Preserve exact evidence payloads only under an explicit, versioned retention policy and storage budget.
- Retain selected exact SOE tails/snapshots by stable reference, with selection reason, encounter range, capture point, schema version, digest and retention class.
- Record SOE state separately from exact historical tails. A SOE snapshot is a state snapshot, not a lossless transcript.
- HLG context/trajectory records must reference supporting evidence and revisions; derived context cannot replace source evidence.
- Corrections/retractions append history. Supersession may change current reasoning without erasing historical assertions.
- Retention/eviction must be deterministic under a frozen policy, auditable and measured. Leave a tombstone/manifest entry explaining what was evicted and why.

Retention horizon, quotas, prioritisation and eviction are protocol parameters to decide before confirmatory use. This policy invents no numeric limits.

## 5. Learning-update policy

Experience recording is unconditional for completed encounters; parameter updates are not. The proposed first 0.7 implementation should default to **batch updates**. Immediate and deferred updates may be tested only as separately declared variants.

A record may enter a learning batch only when its source/feedback are valid, prediction preceded feedback, its split permits training, and its status is not invalid, unresolved or contradictory unless a frozen protocol explicitly handles that class. Held-out/confirmatory records are excluded from training and tuning.

Conflicts remain explicit, not arbitrary targets. Redundancy handling follows a predeclared rule. Every update records exact input record IDs/digests, batch manifest, sampling/order, training configuration, seeds, parent checkpoint, code commit, optimiser transition and resource use. No silent weight mutation between encounters.

Learning-disabled and fixed-weight modes remain runnable. Retaining/retrieving experience without neural retraining is an independent valid condition.

## 6. Developmental checkpoint contract

A checkpoint is an immutable, content-addressed snapshot. Its manifest/payloads must cover:

- checkpoint ID, schema version, sequence/time and status;
- parent checkpoint and branch/fork identity;
- architecture/code commit, compiler/runtime/configuration and compatibility declaration;
- neural weights and parameter version;
- optimiser state, update count and learning configuration when applicable;
- SOE state/dimensions/mode and selected exact tail/snapshot references;
- HLG contexts, trajectories, selection metadata and evidence/revision references;
- committed experience IDs/ranges and included batch manifests;
- RNG states and deterministic continuation metadata where supported;
- dataset/generator/task sequence and split policy identities;
- resource summary, validation report references and cryptographic digests.

Commit atomically at the manifest level: a checkpoint is complete only when every required payload is present, schema-valid and digest-verified. Partial artifacts cannot be active.

Create a baseline checkpoint before developmental encounters. After each accepted learning batch, create a new checkpoint. A no-update encounter may advance experience state without changing weights; the protocol must specify whether this creates a full developmental-state checkpoint or an experience-only commit. Preserve pre/post-update diagnostic snapshots when needed.

## 7. Fork, restore, activation and rollback

- Never overwrite checkpoint payloads. Training creates a child checkpoint or named experimental fork.
- Preserve the accepted ANA-0.6 learning-disabled reference and fixed-weight conditions independently of developmental branches.
- Restore validates schema, digests, architecture compatibility and payload completeness before execution.
- Test restore/continuation against declared deterministic fields; do not assume cross-platform bitwise determinism.
- Keep the active-checkpoint pointer as separate mutable metadata. Move it only after frozen candidate acceptance criteria pass.
- If a candidate fails retention/regression criteria, preserve it as rejected/diagnostic and leave the previous active checkpoint unchanged.
- Forks record parent checkpoint and cannot silently merge experience or optimiser state from another branch.

## 8. Protocol and acceptance requirements

Before confirmatory use, freeze the experience unit/sequence, permitted feedback and timing, split/leakage rules, eligibility and batch selection, update schedule, retention horizon/quotas/eviction, checkpoint schema/restore guarantees, activation/rollback criteria, baselines and resource budgets.

Measure prediction-before-feedback compliance, provenance completeness, append-only corrections, experience retrieval, later-task benefit, earlier-task retention/forgetting, correction/conflict handling, checkpoint integrity/restore/rollback, and cumulative storage/retrieval/update/training/inference cost.

A lifecycle/checkpoint implementation pass is engineering evidence only. Claim-ledger statuses remain unchanged until separate task-level protocols provide evidence.

## 9. Proposed ANA-0.7 implementation order

1. **WP-18A — Core contract:** define/test encounter identity, task identity, prediction commitment, feedback separation, provenance and immutable lifecycle events. Do not finalise SOE-tail or HLG-context payload formats in this step.
2. **WP-16 — SOE historical retrieval:** define selected exact SOE-tail/snapshot references, temporal selection, bounded retention/eviction, retrieval receipts and resource limits.
3. **WP-17 — HLG evidence/context integration:** define context/trajectory references, source evidence and revision lineage, temporal validity, ambiguity/abstention, novelty and correction semantics.
4. **WP-18B — Experience integration:** implement append-only experience commit and eligibility review, associating the now-defined WP-16/WP-17 references without neural learning.
5. **WP-19A — Learning-entry protocol design:** freeze the learning unit, eligibility and feedback boundary, batch manifest, update/evaluation rules, reproducibility requirements, baselines, resource limits and rejection criteria. This is a design/freeze stage only; it does not authorise parameter updates.
6. **WP-20 — Developmental checkpointing:** implement and validate immutable checkpoint manifests, payload integrity, restore, fork and rollback before any trainable candidate can be created or activated.
7. **WP-21 — Curriculum/retention readiness:** establish sequential curriculum, delayed retrieval and retention/forgetting test protocols and baseline fixtures before enabling a learner. Learning-disabled/fixed-weight measurements remain the only active conditions at this stage.
8. **WP-19B — Selective learner implementation:** introduce one narrow reproducible batch-learning mechanism only after WP-20 and WP-21 acceptance and separate explicit learning authorisation.
9. **WP-22 — Resource governance:** operate throughout WP-19A/WP-20/WP-21/WP-19B; measure cumulative record storage, retrieval, update, training and inference cost.

This tests preservation independently of learning and avoids conflating “stored” with “learned.”

## 10. Change note for version 0.2

Version 0.2 makes the WP-19 design/implementation split explicit and sequences the first learning implementation after checkpoint integrity and curriculum/retention readiness. This is a planning dependency clarification; it does not change the proposed status, grant approval, or authorise learning, optimiser updates or checkpoint activation.

## 11. Approval and change control

This is a proposed design contract, not implementation authorisation. Approval requires an explicit repository decision and alignment with a frozen ANA-0.7 experiment protocol. Material changes after protocol freeze require a new protocol version and run lineage. The accepted ANA-0.6 baseline remains unchanged.
