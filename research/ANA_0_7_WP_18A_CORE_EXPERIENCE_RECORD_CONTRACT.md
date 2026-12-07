# ANA-0.7 WP-18A — Core Experience Record Contract

**Work package:** WP-18A  
**Status:** ACCEPTED ENGINEERING CONTRACT BASELINE — implemented under `ANA-07-WP18A-ENG-01`; exact implementation/CI evidence is recorded in `research/BRANCH_EVIDENCE_LEDGER.md`. This contract does not authorise learning or checkpoint activation.  
**Baseline:** ANA `main` at `2b1ce722503d432e4b0161eb93c9140a878181f8` when this draft was created  
**Policy authority:** `research/ANA_0_7_EXPERIENCE_PRESERVATION_AND_CHECKPOINT_POLICY.md` remains PROPOSED for learning/checkpoint scope; D-0018 and the frozen WP-18A protocol authorise only the bounded engineering implementation.

## 1. Purpose and scope

WP-18A defines the minimum durable identity and event contract for one ANA task encounter. It establishes how task identity, one execution, its permitted input, its prediction, any subsequently authorised feedback, and execution provenance are related.

An **encounter** is one execution of one `TaskInstance` by one declared ANA condition/configuration. Re-running the same task instance under another condition, checkpoint, or run creates a distinct encounter. A generated task is not itself an experience; an execution is.

WP-18A deliberately does **not** define SOE historical-tail/snapshot payloads, retrieval ranking, retention quotas, HLG context/trajectory payloads, neural updates, developmental checkpoint manifests, or checkpoint activation. Those are later packages. The WP-18A contract provides opaque, optional reference slots only where needed to keep the record extensible; WP-16 and WP-17 own the semantics of their references.

This contract is the accepted engineering baseline for the WP-18A lifecycle implementation. Its acceptance is not evidence of learned developmental capability and does not authorise changes to the ANA-0.6 learning-disabled runtime.

## 2. Source-grounded design constraints

The design is constrained by the current ANA repository records and interfaces:

- `include/ana_task.hpp`: `TaskSpec`, `TaskInstance`, `EvidencePacket`, `GroundTruth`, answer status and split types already exist. `TaskInstance` carries the exact permitted evidence packet and allow-list; it does not carry ground truth, split membership or generator seed.
- `include/ana_experiment.hpp` and `src/ana_experiment.cpp`: the runner has run identity, task instance identity, architecture condition, opaque prediction payload, evaluator output and a JSONL sink. The sink flushes a prediction record before the evaluator is invoked and writes evaluation to a separate stream. Interrupted runs preserve completed records; automatic resume is unsupported.
- `include/ana_protocol.hpp`: `ConditionSpec` and matched-input contracts identify architecture condition, information access, budgets and learning-disabled status. These are condition/protocol identities, not developmental checkpoint identities.
- `include/ana_portable.hpp` and the WP-13 portable artifact implementation: typed task/evidence and evaluator-only ground-truth payloads coexist in the portable run-artifact envelope. That envelope is an audit/replay container, not a learner-visible experience projection.
- `include/ana_checkpoint.hpp`: the existing runtime checkpoint belongs to the learning-disabled orchestrator. It is not a WP-20 developmental checkpoint and does not establish optimiser or cumulative developmental-state preservation.
- `research/ANA_0_7_EXPERIENCE_PRESERVATION_AND_CHECKPOINT_POLICY.md`: requires prediction commitment before feedback, append-only correction, separation of learner-visible data from evaluator-only truth, explicit eligibility and separate experience/learning/checkpoint/activation operations.
- `AGENTS.md`, sections 3–5, 8–9 and 12–16: evidence classes, frozen protocols, leakage controls, reproducibility, preservation of failed/superseded evidence, branch/licence boundaries and the proposed ANA-0.7 constraints apply.

**Important implementation observation:** current WP-13 portable artifacts can contain both learner-facing task/evidence and evaluator-only ground truth. A future learner/retriever must receive a deliberately constructed learner projection, never the complete portable artifact by default. The existing prediction JSONL-before-evaluation ordering is a useful implementation precedent, but the present runner is not yet a complete experience lifecycle.

## 3. Identity model

The following identities are distinct and must not be overloaded:

| Identity | Meaning | Source/owner |
|---|---|---|
| `task_instance_id` | One generated task instance | Existing `TaskInstance.id` |
| `task_spec_id` | Versioned task/query contract | Existing `TaskSpec.id` plus schema/fingerprint |
| `experience_id` | One execution/encounter of a task instance | New WP-18A identity |
| `run_id` | Experiment-run container | Existing `ExperimentConfig.run_id` |
| `condition_id` | Declared architecture condition | Existing protocol condition identity |
| `encounter_sequence` | Monotonic sequence within one explicitly named developmental stream/branch | New WP-18A sequencing identity |
| `prediction_id` | Immutable prediction event for this encounter | New WP-18A event identity |
| `feedback_id` | One separately appended, protocol-authorised feedback item | New WP-18A event identity |
| `checkpoint_ref` | Exact model/runtime state reference that produced the prediction | Opaque provenance reference; not interchangeable with condition ID |

An `experience_id` must be globally unique within its declared record namespace and stable after creation. It must not encode the answer, status, split, generator seed, world contents, or task order. Do not derive identity from a non-cryptographic fingerprint. A deterministic ID allocator may be used only if its namespace and collision handling are specified; otherwise use an opaque collision-resistant identifier.

The encounter identity is bound to exactly one task instance, run, condition, and encounter sequence. A retry that actually invokes the architecture again is a new encounter; a transport/storage retry of the same already committed event is an idempotent replay of that event, not a second execution.

The sequence namespace must be explicit (for example, a named developmental stream or fork). Sequence numbers are unique and strictly increasing within that namespace; forks must not silently share a writable sequence. Wall-clock time is provenance, not the ordering authority.

## 4. Record domains and access boundary

The canonical record envelope has three separately governed domains. A serialized audit bundle may package them together, but access control must preserve the separation.

### 4.1 Learner projection

This is the only projection that future ANA processing may be given as prior experience, subject to later WP-16/WP-17 policies. It may contain:

- experience ID, schema version, encounter sequence and lifecycle status;
- task instance/spec identity, task family, query contract and answer policy;
- exact permitted evidence packet identity, fingerprint and evidence-policy identity;
- prediction identity, structured answer/status, cited permitted witnesses and declared uncertainty/confidence only when the prediction interface actually supplies them;
- producing condition, architecture/code identity, parameter version and exact checkpoint reference where available;
- explicitly authorised feedback items, each with its source, availability sequence/time, verification state and policy identity;
- opaque optional WP-16 SOE and WP-17 HLG reference slots, left absent until those packages define their contracts.

The projection must not invent confidence, witness provenance, checkpoint identity, or feedback when the existing producer did not provide it. Opaque references are not permission to dereference the underlying payload.

### 4.2 Evaluator/audit-only domain

The following remain outside the learner projection unless a separately frozen protocol explicitly transforms and authorises a derived feedback item:

- `GroundTruth`, required answers and acceptable witness sets;
- evaluator rationale, scoring details, metrics and oracle/reference-solver outputs;
- dataset split membership and held-out/confirmatory labels;
- generator root seed, hidden world state, generator internals and hidden records;
- future observations or outcomes unavailable at prediction time.

Evaluation is a measurement of a prediction, not automatically feedback. Even when an evaluator output is stored beside an experience for audit, it must remain inaccessible to the learner projection by default. A permitted feedback item must be created as a separate, provenance-linked object after prediction commitment.

### 4.3 Operational provenance domain

Record, where applicable:

- repository commit and dirty-tree/build identity;
- compiler, build type, runtime/platform and relevant dependency versions;
- run/configuration fingerprint, dataset/generator version and dataset fingerprint;
- task-provider, architecture-condition and evaluator identities/versions;
- model architecture/version, parameter version and checkpoint reference;
- event sequence, wall-clock timestamp (if available), monotonic duration and terminal execution status;
- serialization schema and canonical content digest.

Existing FNV-1a fingerprints are reproducibility keys only. Integrity of sealed records/artifacts requires a cryptographic digest (SHA-256 in the current ANA portable-artifact contract). A digest does not replace schema validation, access control or referential-integrity checks.

## 5. Prediction contract and feedback barrier

The encounter must obey this ordering:

1. **RECEIVED** — bind the encounter to its task instance, run, condition and sequence.
2. **EVIDENCE_SEALED** — persist the exact permitted input identity/fingerprint and evidence-policy identity. This is the evidence boundary seen by the architecture.
3. **PREDICTION_COMMITTED** — persist the complete prediction payload and producing-state provenance durably. Flush/commit must succeed before any evaluator result, answer key, witness set or other authorised feedback is made available to learner-facing code.
4. **FEEDBACK_RECORDED** — append zero or more feedback items only after prediction commitment and only where the frozen protocol permits them.
5. **EXPERIENCE_COMMITTED** — seal the encounter envelope and references to the events above. An encounter without feedback is a valid unlabelled experience; no target may be inferred merely from absence of feedback.
6. **ELIGIBILITY_REVIEW** — record an explicit decision and reason under a named policy version. Eligibility is not implied by successful serialization.

The barrier is a causal and durable ordering guarantee, not merely a timestamp comparison. A later timestamp cannot repair a system that exposed hidden truth before the prediction was durably committed.

The existing runner's prediction-stream flush before evaluator invocation is a useful baseline invariant. WP-18 implementation must additionally prove that evaluator-only data cannot enter the architecture adapter through shared objects, side channels, complete portable artifacts, logs, or error paths.

## 6. Prediction and execution status semantics

Preserve the existing task answer statuses:

- `resolved`
- `ambiguous`
- `conflict`
- `insufficient_evidence`
- `no_match`

These describe the task answer, not whether execution succeeded. A timeout, exception, interrupted process, missing output or serialization failure must not be relabelled as `no_match` or another answer status.

The encounter envelope therefore carries a separate execution/lifecycle status. At minimum distinguish completed prediction, failed-before-prediction, failed-after-prediction, interrupted-before-prediction, interrupted-after-prediction, and invalid/corrupt record. The exact enum spelling is an implementation detail to freeze with the WP-18 schema. If no valid prediction was committed, the record must say so; it must not fabricate an answer payload.

Completed, failed, interrupted, invalid and superseded encounters are retained as appropriate audit events. Invalid records are not eligible for learning; failure does not erase prior committed prediction evidence. Recovery must not silently resume an encounter and mutate its identity.

## 7. Append-only lifecycle and correction model

Lifecycle changes are represented by immutable events, not in-place mutation of the historical record. Each event carries:

- event ID and event schema version;
- experience ID and event type;
- stream/fork identity and strictly increasing event sequence;
- event payload reference or canonical payload;
- source/actor identity and policy/protocol identity;
- prior-event reference where a chain is required;
- cryptographic digest over canonical event content.

A current lifecycle view may be materialised from the event stream, but it is a projection and can be rebuilt. It must never replace the source events.

Corrections, retractions, adjudications and later verification append new events with explicit references to the item being corrected/superseded and a reason/source. The original task, evidence, prediction and feedback remain retrievable as historical facts. A correction does not retroactively make the original prediction correct, nor does it rewrite what the system knew at prediction time.

Idempotent event ingestion must reject an event ID reused with different content. Duplicate event IDs with identical content may be treated as replay and acknowledged without duplicating the event. Referential checks reject dangling experience/event references and illegal event ordering.

## 8. Eligibility is explicit and multidimensional

Do not compress all eligibility into one boolean. WP-18A records separate decisions (or decision references) for:

- **record integrity:** schema, digest, identity and reference validity;
- **retrieval eligibility:** whether a later system may retrieve the learner projection under the applicable split/access policy;
- **learning eligibility:** whether the encounter may be used in a later authorised learning batch.

A record may be intact and retrievable but not learning-eligible (for example, unlabelled or held-out). A held-out/confirmatory record must not become training data by virtue of being present in an audit artifact. A corrupted or incomplete record is not eligible merely because its metadata is readable.

WP-18A records decision, reason, policy ID/version and decision sequence. WP-16 and WP-17 may later apply their own retrieval/context constraints without rewriting the core encounter facts.

## 9. Initial schema outline (normative fields versus later extension points)

The following is a logical contract, not a committed C++ or JSON field layout:

```text
ExperienceRecord
  schema_version
  experience_id
  stream_id
  encounter_sequence
  task_ref
    task_instance_id
    task_spec_id
    task_spec_schema_version
    task_family
    answer_policy
    task_fingerprint
  execution_ref
    run_id
    condition_id
    source_commit
    config_fingerprint
    dataset_fingerprint
    architecture_version
    parameter_version
    checkpoint_ref?          # opaque; exact state if available
  evidence_ref
    evidence_packet_id?      # if/when assigned by implementation
    evidence_fingerprint
    evidence_policy_id
  prediction_ref
    prediction_id
    committed_event_sequence
    answer_status
    answer_payload_ref
    cited_witness_ids[]      # only those actually emitted by ANA
    uncertainty?             # only if producer supports it
    confidence?              # only if producer supports it
  feedback_refs[]            # separately appended, protocol-authorised
  soe_refs[]                 # reserved for WP-16; no payload contract here
  hlg_refs[]                 # reserved for WP-17; no payload contract here
  lifecycle_head_event_id
  eligibility_decisions[]
  integrity_digest
```

The schema must support an encounter with no prediction, no feedback, no SOE reference and no HLG reference. Optional fields are genuinely absent, not populated with fabricated defaults.

## 10. Acceptance criteria for WP-18A

WP-18A design/contract acceptance requires tests or executable contract fixtures to demonstrate:

1. One task instance executed under two conditions produces two distinct experience identities with shared task identity and distinct execution provenance.
2. Task instance, run, condition, sequence and checkpoint identities cannot be conflated.
3. The learner projection contains exactly the permitted evidence and prediction fields and excludes ground truth, hidden witnesses, split labels and generator internals.
4. Prediction is durably committed before evaluator invocation or authorised feedback exposure; injected failure at the commit barrier prevents feedback release.
5. Evaluation remains audit-only unless a separately authorised feedback event is appended.
6. Unlabelled completed encounters are valid and do not acquire an invented target.
7. Task answer status remains separate from timeout, missing output, exception, interruption and serialization failure.
8. Event append order, event identity, digest verification and referential integrity are enforced; altered duplicate IDs and dangling references are rejected.
9. Corrections append a new event and preserve the original prediction/evidence/feedback.
10. Eligibility axes are independent and carry policy/reason provenance; held-out records cannot enter learning batches.
11. Failed/interrupted encounters preserve all previously committed events and are never silently resumed as the same execution.
12. Existing ANA-0.6 task, protocol, artifact, checkpoint and CI tests remain unchanged and pass on the same baseline source revision.

Passing these checks establishes an engineering contract only. It does not demonstrate retrieval benefit, learning, retention, prediction, generalisation or scientific superiority.

## 11. Deferred to the next packages

### WP-16 — SOE historical retrieval

WP-16 will define the exact meaning and versioning of SOE tail/snapshot references, capture point and encounter range, temporal query semantics, bounded retention/eviction, selection rationale, retrieval receipts and resource accounting. WP-18A reserves `soe_refs[]` but deliberately does not define their payload or selection semantics. A compressed SOE state must never be represented as a lossless transcript.

### WP-17 — HLG evidence/context integration

WP-17 will define HLG context and trajectory references, evidence/revision lineage, temporal validity, provenance-preserving derived context, ambiguity/abstention, novelty and correction semantics. WP-18A reserves `hlg_refs[]` but does not define the context payload.

The HLG repository is a research source, not an automatically accepted ANA dependency. The ANA branch evidence ledger and decision register require exact branch/commit/status review and prohibit copying HLG source absent a verified licence or explicit permission. The HLG M3 `ContextBank` implementation illustrates bounded capacity, explicit ACCEPT/ABSTAIN/NOVEL decisions, ambiguity margins, repeated novelty evidence and a no-silent-eviction default. These are useful design questions for WP-17, not semantics to import wholesale: that implementation is a learned metric-space context bank, not by itself a provenance-complete HLG evidence/trajectory store. WP-17 must separately inspect the relevant HLG M0–M2 relation, temporal, revision and provenance contracts and distinguish mainline from branch-only evidence.

## 12. Explicit non-goals and gates

WP-18A does not implement or authorise:

- neural parameter updates, optimisers, training batches or online learning;
- SOE tail selection, retrieval ranking, retention quotas or eviction;
- HLG context construction, trajectory selection or relation learning;
- developmental checkpoint manifests, restore/fork/rollback or activation (WP-20);
- sequential curriculum or retention/forgetting claims (WP-21);
- ANA-E1 or external dataset adoption.

Before runtime implementation or confirmatory use, the repository must record the explicit ANA-0.7 entry decision and freeze the relevant experiment protocol, including feedback permissions/timing, split/leakage policy, sequence semantics, identity allocation, retention/eligibility policy, resource budgets, failure handling and acceptance criteria. This document does not invent numeric quotas or thresholds.

## 13. Source references

ANA:
- `AGENTS.md`
- `research/ANA_0_7_EXPERIENCE_PRESERVATION_AND_CHECKPOINT_POLICY.md`
- `research/BRANCH_EVIDENCE_LEDGER.md`
- `research/COMPONENT_REUSE_LEDGER.md`
- `research/ANA_0_6_PROTOCOL_LAYER.md`
- `research/ANA_0_6_WORLD_MODEL_CONTRACTS.md`
- `include/ana_task.hpp`
- `include/ana_experiment.hpp`
- `src/ana_experiment.cpp`
- `include/ana_protocol.hpp`
- `include/ana_portable.hpp`
- `include/ana_checkpoint.hpp`

HLG design references (inspect at exact commit before implementation; no source copying):
- `relational-grassmannian-research/src/rgm/leptograph/m3/context.py`
- `relational-grassmannian-research/src/rgm/leptograph/m3/revision.py`
- `relational-grassmannian-research/src/rgm/leptograph/m0.py`
- `relational-grassmannian-research/src/rgm/leptograph/m1.py`
- `relational-grassmannian-research/src/rgm/leptograph/m2.py`
- `relational-grassmannian-research/tests/test_leptograph_m3_implementation.py`

HLG findings must be recorded with repository commit, branch, file and claim boundary. No HLG branch result is described as a mainline capability unless verified against HLG main.
