# ANA-0.7 WP-18A Implementation Protocol

**Protocol ID:** ANA-07-WP18A-ENG-01  
**Version:** 1.0  
**Status:** FROZEN FOR WP-18A ENGINEERING IMPLEMENTATION  
**Scope:** Core experience identity, prediction commitment, learner/audit separation, append-only lifecycle and provenance only  
**Branch/PR:** `ana-0.7/wp-18a-core-experience-contract` / PR #13  
**Baseline:** ANA `main` at `2b1ce722503d432e4b0161eb93c9140a878181f8`

## 1. Question and evidence class

Can ANA preserve an auditable, immutable record of one task execution, with the exact learner-visible input and prediction committed before any evaluator feedback, without changing ANA-0.6 task, protocol, checkpoint or learning-disabled runtime behaviour?

Evidence class: **IMPLEMENTATION**. No task-performance or learning hypothesis is tested by this protocol.

Source constraints: `AGENTS.md`; ANA-0.7 proposed experience policy; WP-18A core contract; `include/ana_task.hpp`; `include/ana_experiment.hpp` and `src/ana_experiment.cpp`; `include/ana_protocol.hpp`; `include/ana_portable.hpp`; existing portable-artifact SHA-256 implementation; ANA-0.6 test suite.

## 2. Unit and identity

- One experience is one actual invocation of one task instance by one condition/configuration in one named stream.
- A retry that invokes the architecture again is a new experience. Replaying an already committed event is idempotent and does not create another encounter.
- `task_instance_id`, `experience_id`, `run_id`, `condition_id`, `stream_id`, `encounter_sequence`, `prediction_id` and `feedback_id` are distinct fields.
- IDs are opaque caller-supplied strings. The store rejects empty IDs and collisions. It does not manufacture IDs from FNV fingerprints, answer content, split, seed or task order.
- Encounter sequence is strictly increasing within one stream. The first sequence is 1; every subsequent encounter sequence is exactly the previous sequence plus one. A fork requires a new stream ID.
- Event sequence is strictly increasing within the stream and append-only. Wall-clock timestamps are provenance only.

## 3. Data-access boundary

- Learner projection contains task specification identity, exact permitted evidence identity/fingerprint/policy, committed prediction, cited witnesses actually emitted, condition/configuration and model-version identity, and explicitly authorised feedback.
- Compiler/build/platform, task-provider and evaluator identity, dataset fingerprint and source commit remain operational audit provenance; they are not copied into the learner projection.
- It excludes `GroundTruth`, expected answers, acceptable witness sets, evaluator rationale/metrics, dataset split membership, generator root seed, hidden world state, future observations and evaluator artifacts.
- Evaluations remain audit-only. WP-18A feedback permission defaults to **disabled**. No evaluation value is promoted to feedback by default.
- The feedback API must reject appends unless a caller supplies a non-empty protocol policy identity and an explicit authorisation flag. Feedback append is legal only after a durable prediction event.
- Optional checkpoint, SOE and HLG references remain opaque and absent unless supplied. WP-18A does not resolve them.

## 4. Lifecycle and execution states

Lifecycle event types, in legal order:
1. `RECEIVED`
2. `EVIDENCE_SEALED`
3. `PREDICTION_COMMITTED` (optional only when execution fails/interruption occurs before prediction)
4. zero or more `FEEDBACK_RECORDED` events after prediction, only under explicit authorisation
5. `EXPERIENCE_COMMITTED` (requires receipt and evidence; may be unlabelled)
6. `ELIGIBILITY_REVIEW` (separate integrity/retrieval/learning decisions)

Failure/interruption events preserve the already committed prefix and carry a distinct execution status. The answer status enum is never used to represent timeout, exception, missing output, interruption or corruption. Automatic resume is unsupported. WP-20 adds an explicit writer reopen mode only at a fully committed and reviewed encounter boundary, to append a distinct next encounter; it does not resume a failed/interrupted encounter under its prior identity.

## 5. Integrity and persistence

- Canonical event encoding is deterministic UTF-8 JSON with fixed field order and escaped strings.
- Every event is sealed with SHA-256 over canonical event content excluding the digest field.
- Operational provenance records source commit, compiler ID/version, CMake version, build type, platform, task-provider/evaluator IDs, run/condition/config fingerprints, dataset fingerprint, architecture/parameter versions and optional checkpoint reference.
- Event IDs are idempotent only when canonical content and digest match exactly; reuse with different content is rejected.
- Event references must resolve to the same experience and stream; illegal ordering, dangling references, duplicate sequence numbers and digest mismatch fail closed.
- The append-only JSONL journal is the source of truth. A successful append must flush, close and issue an OS-level durable file commit (`fsync` on POSIX, `_commit` on Windows) before returning success. Creation also syncs the containing directory on POSIX. Unsupported platforms fail closed. A partial/truncated final line is invalid and must not be silently discarded.
- No mutable in-place rewrite of committed events. Materialised current state is rebuildable projection only.
- A read-only verifier must validate persisted journals after process restart (canonical schema, SHA-256, stream/event/encounter sequence and previous-event chain). The verifier itself never resumes or appends.
- WP-20's separate JournalOpenMode::Resume writer path is explicit and single-writer locked. It reconstructs event/encounter/prediction/feedback/correction identity indexes from a verified journal and may append only after the final encounter has an ELIGIBILITY_REVIEW. An incomplete or interrupted encounter fails closed at resume; callers must preserve it read-only and start a new stream/fork under the applicable protocol rather than continue the same experience identity. Schema-v1 RECEIVED payloads remain verifiable/read-only but are not losslessly resumable; schema-v2 records include the full architecture/parameter/checkpoint provenance.
- FNV-1a remains a reproducibility fingerprint only and is never used as an integrity digest.

## 6. Eligibility semantics

Three independent decisions are required:
- integrity: `VALID`, `INVALID`, or `INCOMPLETE`;
- retrieval: `ELIGIBLE`, `DEFERRED`, or `EXCLUDED`;
- learning: `ELIGIBLE`, `DEFERRED`, or `EXCLUDED`.

Each decision requires a non-empty reason and policy ID. WP-18A validates and records decisions but does not implement a training batch or update parameters. Held-out/confirmatory split metadata is not part of the learner projection; any future learning eligibility must be enforced by an authorised audit-side policy and must never be inferred from learner-visible fields.

## 7. Explicitly fixed and intentionally unfixed parameters

Fixed now: event order, stream sequence semantics, default feedback-disabled behaviour, ID ownership, learner/audit boundary, SHA-256 integrity, append-only JSONL persistence, failure-state separation and acceptance tests.

Not fixed here: SOE retention horizon/quotas, retrieval budgets, HLG context capacity/thresholds, learning-batch rules, optimiser settings, developmental checkpoint policy, neural update schedule or activation criteria. These belong to WP-16, WP-17, WP-19–WP-22 or separate approved protocols. No numeric retention or performance thresholds are introduced by WP-18A.

## 8. Acceptance tests

1. Same task under two conditions produces distinct experiences while retaining the same task identity.
2. Empty/colliding identities and non-monotonic stream/event sequences are rejected.
3. Learner projection excludes all evaluator-only, split and generator fields.
4. Prediction event is flushed before evaluator/feedback code can be called; injected append failure blocks feedback.
5. Evaluation cannot be appended as feedback unless explicit policy authorisation is supplied.
6. Unlabelled experience can be committed without an invented target.
7. Answer status and execution status remain independent.
8. SHA-256 digest verifies; altered payload, altered digest and same-ID/different-content replay are rejected.
9. Dangling references and illegal lifecycle order are rejected.
10. Corrections/feedback append events without rewriting prior prediction/evidence.
11. Failed/interrupted encounters preserve their committed prefix and cannot be resumed under the same experience identity.
12. A read-only verifier validates a sealed journal after process restart and rejects truncated, altered, duplicate, non-canonical or sequence-broken records without resuming it.
13. Existing ANA-0.6 build, CTest, portable codec, protocol, checkpoint and experiment-runner tests remain unchanged and pass.
14. WP-20 explicit writer reopen reconstructs the identity indexes and appends the next encounter only after a reviewed boundary; it rejects incomplete journals and preserves the no-same-identity-resume rule.

## 9. Reporting and stop conditions

Record build/compiler/platform, commit, test command/results, new test count, journal bytes, event count, serialization/append duration, and failures. Report only `IMPLEMENTATION_PASS`, `PARTIAL`, `INVALID_RUN` or `INCONCLUSIVE` for this work. Do not report learning, retention, prediction or generalisation claims.

Stop WP-18A when every acceptance test passes and the implementation is reviewed against the source constraints. Then proceed to WP-16 on the same branch/PR. Do not begin WP-16 payload implementation until WP-18A is accepted; WP-17 remains behind WP-16.
