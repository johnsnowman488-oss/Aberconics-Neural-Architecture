# ANA-0.5 Integrated Architecture — Work Packages and Acceptance Plan

**Version:** 0.1  
**Date:** 2026-12-02  
**Status:** Completed bounded engineering scope; authoritative plan and implementation evidence record  
**Parent:** ANA-0.3 architecture specification and ANA-0.4 bounded engineering disposition  
**Merged mainline:** 70723a5332eae4efc3470365c16982237c5469cf

## 1. Objective and claim boundary

Build a deterministic, learning-disabled, CPU-first C++17 runtime that composes three independently owned subsystems: vector-valued SOE temporal memory, HLG-derived typed relational organisation, and a replaceable neural processor. Establish component influence, observability and reproducibility before ANA-0.6 builds the experiment harness.

ANA-0.5 does not establish task accuracy, learned knowledge acquisition, prediction, generalisation, universal memory stability or an optimal neural architecture. A CI pass is implementation evidence.

## 2. Agreed architecture decisions

- Keep temporal memory, relational evidence and neural parameters/state separate.
- Preserve input-driven and negative-feedback SOE modes and their established update ordering.
- Use a small residual MLP as the first neural processor. GRU/LSTM, GNN, Transformer and neural state-space implementations remain later comparators.
- Fix neural parameters for ANA-0.5; no training, optimiser, gradient update or online adaptation.
- Keep neural input/hidden/output dimensions independent of SOE D and relational-store size.
- Reuse/port HLG typed relations, schema-governed composition, event provenance, append-only revisions and lineage semantics under GPL-3.0. Do not import the Python research runner.
- Begin with flat vector memory. Preserve the hierarchical alternative for later controlled testing; do not imply upstream already provides a unified persistent vector hierarchy.
- No silent clipping/reset. Reject invalid/non-finite values. Stability limits are configuration-specific; h*gamma_max<=0.1 and T_ref=5/gamma_min remain provisional.

## 3. Work packages

### WP-01 — Shared contracts and runtime skeleton
Define IDs, event/observation/processing clocks, vector dimensions, typed errors, config identity, component ownership and a cycle transaction boundary.
Acceptance: compile-time API tests; invalid dimension/time rejection; no ambiguous clock reuse; a failed cycle leaves committed component state unchanged.

### WP-02 — SOE temporal adapter
Wrap the existing ANA memory step behind a TemporalProcessor. Preserve both modes, kernel positivity/rate checks, exact update order and deterministic step semantics. Add snapshot/restore and state validation.
Acceptance: parity against the established reference equations; fixed-sequence determinism; capture/restore continuation equality; invalid config/state/input rejection; no clipping/reset.

### WP-03 — HLG-derived relational processor
Implement typed directed facts with stable IDs, source evidence, event time, observation time, optional half-open validity interval and supersession lineage. Schema explicitly declares inverse/composition rules and functional predicates. Operations: Resolve, Compose, Retrieve, Revise, Trace, Activate and Inspect.
Acceptance: exact retrieval; declared composition only; no composition across incompatible predicates; revision preserves original event and points to superseded ID; temporal expiry is half-open; trace returns ancestry/descendants; activation does not erase history; ambiguity/conflict/no-result are explicit; deterministic canonical inspection.
Attribution: design/semantics informed by HLG src/rgm/relations/graph.py, schema.py and temporal.py. HLG PR #67 merged GPL-3.0 on 2026-11-30 (merge 2e484b162e00ca2d99a9352093c69ddcd136f5f3). Preserve applicable notices and verify contribution provenance before copying specific source.

### WP-04 — Neural processor interface and residual MLP
Define NeuralProcessor::process with explicit input, mask, dimensions, output and parameter-version diagnostics. Implement a small residual MLP with fixed parameters, deterministic activation and explicit residual projection when dimensions differ.
Acceptance: deterministic repeatability; shape and finite-value validation; identity/zero-weight residual-path test; parameter version exposed; no parameter mutation; no learning code in baseline.

### WP-05 — Learning-disabled orchestrator
Implement observation -> encoding -> temporal step/read -> relational retrieval/composition -> bounded neural context -> output. Each component receives immutable inputs and returns explicit outputs; orchestrator owns ordering and cycle commit.
Acceptance: full-cycle smoke test; deterministic outputs/traces; a rejected cycle has no partial commit; relational facts are not silently created from neural output; neural component cannot mutate SOE or relational state.

### WP-06 — Observability, checkpoint and replay
Define canonical serialisation for config, SOE state, relational facts/activation events, neural parameter version and cycle trace. Record event, observation and processing times distinctly.
Acceptance: snapshot round-trip; replay identical state/output; trace includes component inputs/outputs and errors without leaking hidden labels; deterministic hash stable across repeated runs on supported toolchain.

### WP-07 — Component influence and ablation
Predeclare the seven subsystem configurations: relational only, temporal only, neural only, relational+temporal, relational+neural, temporal+neural, and full ANA. Add controlled probes: remove temporal readout, suppress relational context, replace neural output with deterministic passthrough, and perturb each component independently.
Acceptance: each intended pathway has a measurable, directionally interpretable effect on its dependent output; unrelated state remains unchanged; no component is credited for an effect it does not mediate. These are mechanism diagnostics, not task-level capability results.

### WP-08 — Hardening and documentation
Add sanitizers, resource counters, dependency/version manifest, GPL attribution, build/install/package smoke test, build instructions and synchronized research ledgers.
Acceptance: warning-clean supported build; ASan/UBSan pass; report wall time, peak RSS and state/trace payload; exact upstream pins and licence notices; roadmap/register/ledger/interface docs agree.

## 4. Shared interface outline

- Observation: observation_id, source_id, event_time?, observed_time, payload/features, encoder_version.
- Temporal: Config, Kernel, State; step(input, dt), readout(), snapshot(), restore().
- Relational: RelationSchema, Fact, RetrievalQuery, CompositionResult, RevisionResult, LineageTrace, StoreStats.
- Neural: NeuralInput {features, temporal_context, relational_context, query_context, availability_mask}; NeuralOutput {representation, optional task output, diagnostics}; NeuralProcessor::process(input) const.
- Runtime: ExecutionContext carries cycle_id, event_time?, observed_time, processing_time, config_hash and deterministic seed; orchestrator controls transaction and component call order.

## 5. CI campaigns

Each campaign is a distinct named workflow job/test group. Independent campaigns execute concurrently; no monolithic matrix hides variant identity.

| ID | Campaign | Core checks | Required artifacts |
|---|---|---|---|
| CI-01 | Contracts/build | C++17 configure/build, public headers, invalid dimensions/clocks | build log, compiler/CMake versions |
| CI-02 | SOE regression | both modes, parity, timestep and positivity guardrails, restore | CSV diagnostics, state hashes |
| CI-03 | Relational semantics | typed facts, composition, revision, provenance, temporal validity, trace/activation | deterministic relation fixture and report |
| CI-04 | Neural processor | residual MLP determinism, shapes, finite values, residual path, frozen params | input/output vectors, parameter version |
| CI-05 | Replay/checkpoint | serialize/restore/replay, identical continuation | canonical snapshot and hashes |
| CI-06 | Full runtime | end-to-end learning-disabled cycle, transaction rollback | cycle traces and outputs |
| CI-07 | Influence/ablation | component-on/off and one-factor perturbations | per-component influence table |
| CI-08 | Resources | runtime, peak RSS, payload size, scaling over C/D and relation counts | machine-readable resource CSV |
| CI-09 | Reproducibility/licensing | pinned deps, licence/notice audit, clean build, install/package smoke test, sanitizer checks | dependency manifest, notices, install manifest, sanitizer logs |

Initial implementation spike activates CI-01, CI-03 and CI-04. CI-02 extends existing numerical campaigns; CI-05–CI-09 become mandatory before ANA-0.6 entry.

## 6. ANA-0.6 entry gate

All must pass at one commit:
1. WP-01–WP-08 accepted or explicitly scoped as not applicable with rationale.
2. Integrated deterministic learning-disabled C++ runtime passes CI-01–CI-06.
3. Both SOE modes and all declared numerical guardrails preserved.
4. HLG-derived relation semantics and attribution verified.
5. Residual MLP is replaceable and frozen; no learning/adaptation enabled.
6. CI-07 proves component influence and state isolation.
7. CI-08 resource evidence retained; CI-09 build/licence/sanitizer checks pass.
8. Canonical configs, seeds, snapshots, traces, artifacts and environment versions are replayable.
9. Roadmap, register, architecture spec, component reuse ledger and branch evidence ledger point to the same implementation SHA and limitations.

Entry unlocks ANA-0.6 harness development only. ANA-E1 still requires a separate frozen protocol and explicit authorisation.

## 7. Research-policy controls

Keep all runs versioned and attributable. Distinguish implementation, diagnostic, exploratory and confirmatory evidence. No task/test split leakage. Do not silently change frozen criteria. Preserve failures and superseded artifacts. CI success is not a scientific capability claim. Resource cost is measured separately from deployed cost.


## 8.1 Reconciled execution policy and scope clarifications

- Seven-condition ablation set: relational only; temporal only; neural only; relational+temporal; relational+neural; temporal+neural; full ANA. These are distinct named configurations, not a hidden matrix. Add one-factor perturbations within relevant configurations.
- Reference cycle visibility: relational retrieval reads the committed pre-cycle store. The first integrated runtime performs no fact writes. Observation-derived writes, if later required, must be staged and atomically committed under a separately frozen policy.
- Initial relational context boundary: the first orchestrator passes a bounded numeric summary to the frozen neural processor, while retrieval results remain separately exposed with evidence IDs. Counts are not a semantic encoding of relation content; claims about neural relational reasoning require a later explicit typed context encoder and tests.
- WP-03 extension points: entity/context identity and grouping/routing semantics remain in architecture requirements. The first flat typed-fact store is not claimed to implement full leptograph operator parity.
- CI-08/CI-09: packaging/install verification is required alongside resource measurement, dependency pinning, licence review and sanitizer evidence.


## 8.2 Implementation evidence checkpoint — 2026-12-02

Acceptance commit: `15869919a08a191995b0097ed9e7a492bb3d8f29`. Integrated CI run `46900853301` passed CI-01–CI-09.

| Work package | Current implementation evidence | Status |
|---|---|---|
| WP-01 | Shared IDs, clocks, dimension validation, typed errors, deterministic cycle boundary | PASS for bounded runtime contracts; invalid dimension/clock rejection and failed-cycle rollback tested |
| WP-02 | ANA-owned SOE implementation behind TemporalProcessor; both modes parity and restore tests; provisional timestep guardrail | PASS for tested adapter configurations; no universal numerical envelope claim |
| WP-03 | Typed C++ fact store, schema composition, revision lineage, temporal validity, activation, snapshots | PASS for bounded flat relational subset: explicit no-result/unique/ambiguous/conflict, functional contradictions, compatible/incompatible composition, validity and bidirectional lineage; full HLG M0–M2 semantics deferred |
| WP-04 | Frozen deterministic residual MLP and replaceable interface | PASS; Release-mode checks use explicit runtime assertions and evidence vectors are retained |
| WP-05 | Learning-disabled cycle, read-only relation retrieval, bounded numeric summary, temporal rollback on downstream failure | PASS for read-only baseline, including explicit conflict handling and rollback; semantic fact encoding and relational writes deferred |
| WP-06 | Temporal/relational checkpoint capture, restore, canonical serialization and deterministic replay test | PASS for typed in-memory checkpoint/restore, canonical JSON export, successful/conflict/failed traces, FNV-1a fingerprint and replay; JSON import and cross-toolchain guarantees deferred |
| WP-07 | Seven named subsystem configurations and temporal/relational-to-neural influence probes | PASS; seven-condition table and one-factor influence evidence retained; mechanism-only |
| WP-08 | Resource probe, targeted ASan/UBSan, install/package smoke and notice-presence check | PASS for declared engineering scope; build/dependency and install manifests retained, HLG source pin/blob hashes recorded; no formal legal opinion |

### CI acceptance result

Run `46900853301`, commit `15869919a08a191995b0097ed9e7a492bb3d8f29`: all nine jobs passed. CI-09 sanitizes the ANA-0.5 component/runtime subset; it does not rerun every ANA-0.4 numerical campaign under sanitizers. CI-08 uploaded nine D/C measurement cells.

The sanitizer run revealed that the prior relational test relied on `assert`, which Release builds disable. The test now uses explicit checks. It also exposed the predecessor-resurrection issue on deactivation; retrieval now respects immutable supersession history independent of activation state.

ANA-0.6 entry is still withheld until the remaining partial WP acceptance items are closed and all ledgers align on one final freeze commit.


## 8.3 Final integrated evidence checkpoint — 2026-12-02

Final PR head: `0d2a79b81931f7d86b7eb9511e60a5aee1be8449`; implementation commit: `18f26c856df9ccc15b5bf7762a0ff33ffef781ab`.

- CI-01–CI-09 all passed in push run `46911413033` and PR run `46911429699`.
- Artifact outputs: `ana-05-build-environment`, `ana-05-soe-adapter-report`, `ana-05-relational-report`, `ana-05-neural-report`, `ana-05-checkpoint-replay`, `ana-05-integrated-runtime`, `ana-05-ablation-report`, `ana-05-resource-report`, and `ana-05-install-manifest`.
- The resource campaign covers SOE D/C cells and relational fact counts 10/100/1000. Relational payload is an estimate; RSS is process-level.
- The current checkpoint/replay contract is typed in-memory restoration plus canonical JSON export and a non-cryptographic FNV-1a fingerprint. Portable JSON import and cross-toolchain equivalence are deferred.
- WP-01–WP-08 pass within the bounded ANA-0.5 scope described in this plan. Full leptograph routing/operator parity, semantic relation encoding and learning remain explicitly outside that scope.

ANA-0.6 entry is ready for review, not automatically authorized or started. Proposed first scope: reproducible experiment harness, artifact import/replay, environment capture and task/dataset interfaces. Learning-enabled work remains separately gated.


## 8.4 Merged-mainline status correction — 2026-12-03

PR #7 was squash-merged to `main` at `70723a5332eae4efc3470365c16982237c5469cf`. Fresh post-documentation push run #71 (`46913435095`) and PR run #72 (`46913460426`) passed CI-01–CI-09; additional PR workflow #121 (`46913460676`) passed. The merged `main` branch is the authoritative ANA-0.5 baseline. Earlier text in this historical plan describing PR #7 as open/draft, or ANA-0.6 entry as withheld pending acceptance items that were subsequently closed, is superseded by this final reconciliation and the current roadmap.

ANA-0.5 is complete for its bounded engineering scope. The current temporal-memory architecture is one flat vector-valued SOE bank. ANA-0.6 planning is recorded separately in `ANA_0_6_DEVELOPMENT_PLAN.md` and `ANA_0_6_SYNTHETIC_TASK_SPEC.md`; this file remains the evidence record for 0.5, not the active 0.6 implementation plan.
