# ANA-0.6 — Experimental Infrastructure and Controlled Capability Evaluation

**Status:** ANA-0.6 WP-09–WP-15 accepted within bounded engineering scope; final validation and artifact audit completed at `cf6a83fbeac35a4094efe77445f84b1cf422873b`  
**Baseline:** ANA-0.5 merged to `main` at `70723a5332eae4efc3470365c16982237c5469cf`  
**Architecture freeze for this stage:** one flat vector-valued SOE memory bank; learning disabled  
**Language/runtime:** C++17, CMake, CPU-first; no Python execution or data-preparation dependency

## 1. Purpose and claim boundary

ANA-0.6 converts the validated ANA-0.5 component runtime into a reproducible experimental system. It must make it possible to generate controlled tasks, run named architecture conditions, evaluate outputs independently, retain per-example evidence, reproduce a run and measure the resource cost of each condition.

The stage answers an engineering question first: **can ANA be tested systematically and fairly?** It does not assume that structured memory is sufficient, that SOE improves temporal reasoning, that the neural processor benefits from context, or that ANA is more efficient than conventional systems.

A green CI campaign validates the experiment infrastructure and its fixtures. It is not evidence of task capability or scientific superiority. Task-level capability claims require a separately frozen protocol and approval.

## 2. Fixed baseline and explicit exclusions

### 2.1 Architecture held fixed

- One flat vector SOE temporal-memory bank with (u\in\mathbb{R}^{D}) and (\chi\in\mathbb{R}^{C\times D}).
- Existing input-driven and negative-feedback update modes and their accepted update ordering.
- Existing ANA-owned typed relational store and its bounded semantics.
- Existing frozen residual-MLP interface and fixed parameters.
- Learning-disabled orchestration and read-only relational visibility as implemented in ANA-0.5.
- C++17 CPU-first execution and deterministic seeded experiment generation.

The SOE channel count (C) is not a hierarchy depth. Increasing (C) adds exponential traces within the same flat bank.

### 2.2 Explicitly out of scope

- Hierarchical vector SOE, multiple coupled banks or level-specific stores.
- Adaptive hierarchy, conditional depth, pruning, growth or learned coupling.
- Neural training, backpropagation, optimisers, online learning or consolidation.
- Predictive-learning claims or forecast campaigns.
- Full HLG leptograph M0–M2 operator parity.
- Large external benchmark campaigns before controlled task validation.
- GPU acceleration and distributed execution.
- Requiring Python for runtime, generator, conversion, training, evaluation or experiment orchestration.

A later hierarchy comparison must be a separately scoped stage with matched total trace capacity and compute; it must not be smuggled into the 0.6 flat baseline.

## 3. Design principles

1. **One common experiment substrate, multiple task families.** Generators share identity, evidence, time, revision, seed, ground-truth and evaluator contracts.
2. **Separation of concerns.** World generation, task construction, answer-key generation, ANA execution and scoring are separate modules.
3. **Matched conditions.** Architecture variants receive the same permitted world facts, query, evidence ordering policy, seeds, splits and resource accounting.
4. **Independent ground truth.** The answer-key engine must not call ANA's relational store or reuse the implementation under test.
5. **No hidden leakage.** Answer keys, witness IDs, generator internals and split metadata unavailable to the system are never passed into the runtime input.
6. **Difficulty is multidimensional.** Vary evidence volume, path depth, distractors, ambiguity, temporal complexity and revision depth independently.
7. **Per-example evidence first.** Aggregate metrics must be reconstructable from retained predictions and evaluation records.
8. **Reproducibility is specified, not assumed.** Record source SHA, build environment, configuration, seeds, dataset fingerprints, run identity and artifact digests.
9. **Negative outcomes are retained.** Preserve failed cells, missing predictions, invalid outputs, timeouts and superseded protocols.
10. **C++ native.** All required generator, runner, evaluator and serialization paths are implemented and executed in C++.

## 4. Work packages and acceptance criteria

### WP-09 — Embedded experiment execution engine

**Purpose:** provide a single C++ experiment lifecycle linking the ANA libraries directly, without a separate process controller in the first iteration.

**Interfaces / responsibilities**
- `ExperimentRunner`: validate configuration, instantiate task source and architecture condition, execute examples, collect results and close the run.
- `RunContext`: run ID, source revision, build/environment identity, seed, config fingerprint and dataset fingerprint.
- `ExperimentConfig`: versioned, validated configuration with explicit defaults and rejection of unknown/invalid values.
- `RunLifecycle`: created → validated → running → completed / failed / interrupted; no silent completion.
- `ArtifactSink`: write machine-readable metadata, per-example outputs, metrics, traces and resource records to a run-scoped directory.
- `TaskProvider`, `ArchitectureFactory` and `Evaluator` are injected interfaces; the runner does not contain task-specific logic.

**Acceptance**
- Same executable and configuration run locally and in CI.
- Fixed source/config/seed/dataset gives identical generated inputs and deterministic discrete outputs on the supported toolchain.
- Invalid config, missing task provider, incomplete run and runtime failure have explicit statuses.
- Every run records source SHA, compiler/CMake/build mode, platform, config, seeds, task/generator versions and input fingerprints.
- A run cannot be labelled complete if expected per-example outputs or required artifacts are missing.
- Resource timing separates generation, setup, inference, evaluation and serialization.
- A tiny end-to-end fixture can run without external data or Python.


**Historical implementation checkpoint — 2026-12-03 (first increment only; superseded by the final WP-09 acceptance record below):**
- Added `include/ana_experiment.hpp` and `src/ana_experiment.cpp` with versioned config validation, explicit lifecycle status, injected `TaskProvider`, `ArchitectureAdapter`, `Evaluator` and `ArtifactSink` contracts, and a JSONL file sink.
- Added `apps/ana_experiment_smoke.cpp` and `tests/experiment_runner_tests.cpp`; tests cover deterministic repeat output, invalid configuration, early provider exhaustion, unexpected extra records and retention of completed partial records.
- Run manifest records source/build/config/dataset identifiers and separate generation, setup, inference, evaluation and serialization timings. Runtime predictions and evaluator records are separate JSONL streams.
- Dedicated CI-10 run `47148033112` passed on code-validation commit `03abd09c51bf713ea98dcc23f2e7df6814415e80`; lifecycle/repeatability/failure tests passed, standalone smoke returned `run_status=completed examples=1`, and artifact `15748820653` (`ana-06-wp09-runner-smoke`) was uploaded with SHA-256 `c01d785539098ed6313d9e7756106aae2142bc0adeb490e488f9975f442f7d65`.
- Full ANA-0.5 regression workflow run `47148033277` passed CI-01–CI-09 and the ANA-0.5.x semantic campaign on the same code-validation commit. CI-01 full C++17 build and complete CTest passed; CI-09 ASan/UBSan included `ANA_Experiment_Runner_Lifecycle`, and install/package verification confirmed `ana_experiment.hpp` and `libana_experiment_runner.a` were installed. CI-05 checkpoint/replay, CI-06 runtime, CI-07 ablations, CI-08 resource smoke and semantic encoding/projection tests also passed. Artifact `15748785961` (`ana-05-install-manifest`) digest: `sha256:2d45c6fbf1c3156d29d985fcbe46edf0db20a2732457f39ec2a90b2f3793e882`.
- Follow-on commits `076925ec7fe9d618454ba4763bbbcdb36fa263a8` and `c286e9fd9f6215536c64065b4886b03da984b2e9` are documentation-only clarifications of neural-only versus relational input access; they do not change the validated C++ implementation.
- At this historical checkpoint WP-09 was only partially implemented. The final WP-09 acceptance record below supersedes this status. CI-11–CI-16 remain future WP-10–WP-15 campaigns.

### WP-10 — Task, world and dataset contracts

### WP-10-B — Task, permitted-evidence, ground-truth and partition contracts

**Purpose:** turn the accepted WP-10-A canonical world into a strict task-facing input contract while keeping evaluator truth and split metadata outside runtime-visible records.

**Runtime-facing types**
- `TaskSpec`: versioned family, answer policy, query, optional query time, reasoning-depth bound and evidence-policy identity.
- `EvidencePacket`: world identity plus only the allow-listed evidence records, facts, events, eligible revision records and the entity closure required by those visible records.
- `TaskInstance`: opaque task ID, world ID, TaskSpec, permitted EvidencePacket and explicit permitted evidence IDs. It contains no expected answer, answerability status, witness set, split membership, generator state or canonical hidden-world fingerprint.
- Packet fingerprints depend only on packet-visible records. A hidden fact/entity/revision change must not alter the runtime packet or its fingerprint when permitted evidence is unchanged.

**Evaluator-side types**
- `GroundTruth`: task ID, one of the five canonical answer states, answer elements, alternative sufficient witness sets and evaluator rationale. It is stored and passed only through evaluator-side paths.
- `DatasetManifest`: dataset/version plus world IDs and canonical world fingerprints partitioned into development, validation and held-out groups. It is never passed to TaskInstance or EvidencePacket.
- Dataset validation checks the actual source world's canonical fingerprint against the evaluator-side manifest, rather than exposing that fingerprint through the runtime packet.

**Evidence and revision rules**
- An explicit evidence-ID allow-list is authoritative. Unknown or duplicate IDs are rejected.
- Facts/events are included only when their source evidence is allowed. Entities are closed over only from included fact/event references.
- A revision is included only when its own evidence and its target and replacement records (when applicable) are all present in the permitted packet. This prevents a revision record from disclosing hidden record identities or lineage.
- Fact/event supersession pointers are retained only when the predecessor record is also visible; otherwise the pointer is redacted from the packet so an allowed replacement cannot disclose a hidden predecessor ID.
- Every included evidence record must match the TaskSpec evidence-policy identity.
- `no_match` is valid only under a declared closed-world policy. Open-world absence is not proof of no match; use `insufficient_evidence` when completeness is not established.
- `resolved`, `ambiguous` and `conflict` require answer/candidate elements and at least one permitted witness alternative. `no_match` and `insufficient_evidence` carry neither answers nor witnesses.

**WP-10-B acceptance**
1. C++17 task-contract library builds independently against `ana_world` and is installed with its public header.
2. Task/evidence packets exclude ground truth, split labels, generator state and hidden canonical-world fingerprints.
3. Packet fingerprint is invariant to changes confined to hidden world records when permitted evidence is unchanged.
4. Allow-list validation rejects unknown/duplicate IDs, omitted/altered/extra records, policy mismatches and incorrect entity/revision closure, including hidden supersession-pointer redaction.
5. Ground-truth validation enforces the five canonical statuses, answer/witness requirements, witness permission and closed-world requirement for `no_match`.
6. Dataset manifests reject duplicate world membership, unknown worlds and source-world fingerprint drift without disclosing split/fingerprint metadata to runtime.
7. Hand-authored tests cover resolved, no-match, insufficient, ambiguous, conflict, hidden evidence, revision visibility, split overlap and deterministic fingerprints.
8. Dedicated CI-11 task-contract job and the applicable full regression/sanitizer/package checks pass; artifacts and exact commit are recorded before WP-10-B is marked accepted.

WP-10-B defines contracts only. It does not implement F1–F4 generators, the independent reference solver, architecture adapters or task-capability campaigns; those remain subsequent WP-10-C/D and WP-11/WP-12 work.


**Purpose:** define common C++ interfaces and deterministic generators for controlled synthetic tasks.

**Implementation sequence:** WP-10-A canonical world records/validation/fingerprints; WP-10-B task, permitted-evidence and ground-truth separation plus world-level dataset partitions; WP-10-C F1–F3 generators and independent oracle validation; WP-10-D combined F4 generator only after F1–F3 pass. The WP-10-A contract is specified in [ANA-0.6 Shared World Model Contracts](ANA_0_6_WORLD_MODEL_CONTRACTS.md).

**Core interfaces**
- `SyntheticWorld`: entities, typed facts, events, validity intervals, revisions and provenance.
- `TaskSpec`: family/version, target capability, generation constraints, difficulty dimensions and answer policy.
- `TaskInstance`: instance ID, permitted evidence, query, split/world identity and declared difficulty; no answer key.
- `GroundTruth`: expected answer, answerability status and minimal/acceptable witness sets; stored separately from the instance input.
- `TaskGenerator`: deterministic generation from explicit seed/config.
- `ReferenceSolver`: independent correctness oracle for generator validation, not a competitor or part of ANA.
- `DatasetManifest`: generator version, seed policy, world/instance counts, split fingerprints and schema version.

**Initial task families**
1. Relational composition and retrieval.
2. Temporal validity and event ordering.
3. Revision, supersession, provenance and contradiction handling.
4. Combined temporal-relational multi-hop reasoning.

**Acceptance**
- All task families use shared identity/evidence/time/validity/provenance conventions.
- Generator and ground-truth code do not depend on ANA runtime implementation.
- Same seed and generator version reproduce identical world, instances, answer keys and fingerprints.
- Hand-authored edge fixtures cover empty/no-result, unique, ambiguous, conflict, interval boundary, out-of-order observation, revision and unanswerable cases.
- An independent reference solver agrees with the ground-truth engine on exhaustive small worlds and generated validation samples.
- Train/validation/test-like partitions are world-separated; test worlds and answer keys are not used for configuration tuning.
- Randomised IDs and evidence order prevent positional/name shortcuts.
- Each task family has positive, negative, ambiguous and unanswerable cases where semantically appropriate.

### WP-10-C — Bounded F1–F3 generator/oracle acceptance

**Disposition:** accepted for the bounded implementation scope; broader task-family breadth remains a future extension, not a blocker to WP-10-D.

- F1 deterministic typed two-hop relation path with two-edge evidence witness.
- F2 point-in-time relation query using half-open validity and distinct event/observation ticks.
- F3 explicit Replace, Correct, Retract and Reinstate histories; retraction uses a declared closed-world policy.
- Independent reference routines inspect canonical world records and do not call the ANA Store/orchestrator.
- Validation includes 256 seeds per family; 64 exhaustive F1 graph subsets; 24 F2 interval/query-boundary combinations; F3 revision-chain depths 1–4; all four revision operations; deterministic fingerprints; witness checks; and world-level development/validation/held-out isolation.
- Validation commit `4bc33ce41bf4734e78c8ca67ad1ba3019b587627`: dedicated generator CI-11 run `47183963231` passed. Latest reconciled-branch confirmation on `e90fdf7b144d88fb898d087931b643b0079b4d93`: run `47184414947` passed all steps. The full CI-01–CI-09 regression and WP-09/WP-10-A/WP-10-B campaigns also passed on the corresponding validation commits.
- Broader F1 distractor/multiple-path/no-result breadth, F2 out-of-order and overlap/gap cases, and F3 multi-source conflict/late-arrival cases remain explicitly deferred to later task-suite expansion and evaluator work. Their deferral does not invalidate the bounded generator/oracle contract already tested.

### WP-10-D — Combined F4 temporal-relational-revision generator

**Purpose:** generate a deterministic task that requires revision resolution, temporal filtering and typed multi-hop composition in one answer.

**Required execution order:** resolve eligible revision history first; apply the resulting current fact set and effective-time corrections; filter facts by the query tick using half-open validity; then compose the typed path. The independent oracle must implement this from canonical world records and must not call the ANA Store/orchestrator or reuse the generator's answer construction.

**Acceptance**
1. A seeded C++17 F4 generator produces the same world, task, answer key and fingerprints for the same seed/world identity.
2. The positive fixture combines a time-qualified employment edge, a corrected ownership edge, and a time-qualified management edge.
3. The correction is backdated and observed later than its effective time; the query must use the corrected effective history.
4. Ground truth contains all required answer slots and a sufficient witness set containing the path evidence plus the revision evidence needed to justify the corrected edge.
5. An independent oracle agrees with answer slots and witness set, resolving revisions before temporal filtering and then composing the path.
6. Tests cover a query outside the path's valid time, a competing valid path that must produce ambiguity, and deterministic generation across a seeded sweep.
7. Task/evidence validation and world-level split contracts remain enforced; hidden truth and witnesses stay evaluator-only.
8. Dedicated CI-11 F4 job and the applicable full regression/sanitizer/package campaigns pass. Record the exact validation commit and run IDs before marking WP-10-D accepted.

**Implementation/validation checkpoint — 2026-12-03**
- Added `make_f4_combined` and the independent `oracle_f4_combined` in the C++17 generator library.
- The oracle resolves revision history before time filtering, then composes the employment → ownership → management path. The generated correction is observed after its effective tick; the query uses the corrected temporal history.
- Added deterministic 256-seed tests, answer-slot and witness agreement, an out-of-window insufficient-evidence case, and a competing-management ambiguity case.
- Dedicated WP-10-D CI-11 run `47185939080` passed, including configure, target build and all F4 oracle tests. Validation commit: `f27a32df4b10a6fd349eb3eb3548e29bf1f02018`.
- On the same commit, WP-10-C generator CI run `47185938839`, WP-10-A world-model run `47185938873`, WP-10-B task/evidence run `47185938860`, and WP-09 runner run `47185938872` passed. Full ANA-0.5 CI-01–CI-09 regression run `47185938869` and ANA-0.4 numerical validation run `47185938863` subsequently passed all jobs on the same validation commit. WP-10-D is accepted for the bounded generator/oracle scope.

**Boundaries:** F4 validates generator/oracle infrastructure only. It does not authorise ANA-E1, task-capability claims, learning, hierarchy, external benchmarks or changes to the flat learning-disabled ANA-0.6 architecture.

### WP-11 — Configuration and baseline registry

**Purpose:** declare architecture conditions as named, versioned configurations and enforce matched information access.

**Initial no-learning conditions**
- Relational-only structured execution.
- Flat SOE-only temporal path.
- Frozen neural-only path with explicitly declared input access.
- SOE + relational, without neural processing.
- Neural + SOE.
- Neural + relational.
- Full learning-disabled ANA.

The seven ANA-0.5 subsystem combinations are retained as the component-availability vocabulary. However, each task family must specify which conditions are meaningful and what information each condition receives. A condition that cannot answer a task due to missing capability is recorded as not applicable only with rationale; it is not silently dropped.

**Controls**
- Remove or mask relevant evidence.
- Disable SOE retrieval while preserving other inputs.
- Shuffle evidence order without changing its content.
- Remove provenance or revision metadata.
- Add plausible distractors or contradictory evidence.
- Replace neural output with declared deterministic passthrough where appropriate.

**Acceptance**
- Configs are schema-versioned and named; no hidden matrix expansion.
- Comparisons use identical worlds, queries, split membership and seeds.
- Information access, update opportunities, query budget, memory capacity and compute budget are declared per condition.
- All unavailable or non-applicable comparisons are recorded.
- Baseline implementations have version, source, parameter count (where relevant), tuning budget and runtime environment recorded.
- No learned baseline is required for 0.6; learned external baselines are deferred until their training/evaluation protocol is separately approved.

### WP-12 — Evaluation and evidence model

**Purpose:** use common, capability-specific scoring across task families.

**Core per-example record**
- run/task/config/instance IDs;
- prediction and structured output status;
- expected answer and answerability status in evaluator-only output;
- exact/partial match and required answer-element coverage;
- supporting witness IDs, witness recall and false-witness count;
- path validity, temporal validity and revision correctness where applicable;
- abstention/ambiguity/conflict handling;
- error, timeout and missing-output status;
- component diagnostics and resource measurements.

**Metrics**
- Exact match and partial answer coverage.
- Supporting-witness recall and false-witness rate.
- Relation-path correctness and composition precision.
- Temporal interval correctness, including half-open boundary tests.
- Revision/supersession and provenance correctness.
- Ambiguity, conflict and abstention precision/recall.
- Runtime, latency distribution, throughput, peak RSS, state/trace payload and operation counters where available.
- Paired per-instance condition differences and uncertainty across independently generated worlds/seeds.

**Acceptance**
- Evaluator is independent of the architecture implementation.
- Metrics are versioned and fully defined, including denominators and missing-output treatment.
- Every aggregate can be reconstructed from per-example records.
- Report per-seed and per-world results, dispersion/uncertainty, failed cells and missing outputs.
- Retrieval, structured reasoning, temporal association, learning, prediction and generalisation remain separate claim categories.
- No single aggregate score hides task-family failures.

### WP-13 — Portable artifacts, checkpoint import and replay

**Purpose:** extend ANA-0.5 typed in-memory snapshots and canonical JSON export into portable experiment artifacts.

**Acceptance**
- Versioned schemas for run manifest, config, dataset manifest, task instance, prediction, trace and checkpoint.
- JSON import with strict schema/version validation, bounds checks and rejection of unknown incompatible required fields.
- Cross-process checkpoint restore test for the supported schema.
- Replay validates source/config/dataset identity and reports incompatibility explicitly.
- Canonical serialization has stable field ordering and number formatting.
- Reproducibility fingerprint is kept distinct from cryptographic artifact-integrity digest. Do not describe FNV-1a as cryptographic.
- Floating-point equivalence policy states where bitwise identity is required and where tolerance-based equivalence is used; cross-toolchain bitwise identity is not assumed.
- Corrupt/truncated artifacts and altered manifests are detected.
- Schema migration policy and backward-compatibility tests are documented.

### WP-14 — Resource and scaling campaigns

**Purpose:** measure cost by subsystem and full task cycle, not only isolated 0.5 microbenchmarks.

**Independent sweep dimensions**
- world entities/facts and relation density;
- relational path depth and branching;
- SOE state dimension (D), channel count (C), sequence length and step count;
- event horizon, delay and retrieval frequency;
- revision count and historical query depth;
- distractor volume and concurrent query count;
- task family and architecture condition.

**Acceptance**
- Separate generation, initialization, temporal update, relational query, neural inference, evaluation and serialization costs.
- Report median and tail latency, throughput, peak RSS, persistent state size, trace/artifact size and per-example cost.
- Record machine/compiler/build mode and repeat count.
- Include small CI-safe smoke sweeps and larger explicitly labelled scheduled/manual campaigns.
- No extrapolation beyond measured ranges without a declared model and uncertainty.
- Flat SOE remains the only temporal-memory architecture in 0.6; C/D sweeps are channel/dimension scaling, not hierarchy tests.

### WP-15 — Integrated CI and experiment campaigns

**Proposed campaigns**
| CI | Campaign | Required evidence |
|---|---|---|
| CI-10 | Experiment runner lifecycle | run manifests, status transitions, deterministic fixture |
| CI-11 | Task contracts and generators | generated worlds, split manifests, seed/fingerprint checks |
| CI-12 | Ground truth and reference validation | hand fixtures, exhaustive small-world comparison, oracle report |
| CI-13 | Configurations and matched baselines | named config manifest, matched-input proof, condition applicability |
| CI-14 | Evaluator and per-example evidence | predictions, witnesses, metric reconstruction report |
| CI-15 | Serialization, import and replay | canonical JSON, schema validation, cross-process replay and corruption tests |
| CI-16 | Integrated synthetic campaign and resources | per-family reports, resource CSV, environment manifest, failure/missing-cell report |

Independent campaigns should run as distinct CI jobs where practical. CI must not hide different configurations inside an opaque aggregate matrix. Larger scaling campaigns may be scheduled/manual, but must use the same versioned runner and artifact contract.

**Acceptance**
- CI-10–CI-16 pass on one frozen commit.
- All required artifacts are uploaded and inspectable.
- CI includes deterministic tiny worlds and edge cases; it does not claim scientific task performance.
- Repeated run checks compare expected deterministic fields.
- Failures preserve logs and partial artifacts.

## 5. Synthetic task design summary

The normative task design is in [ANA-0.6 Synthetic Task Specification](ANA_0_6_SYNTHETIC_TASK_SPEC.md). In brief:

- A shared generated world contains entities, typed relations, events, temporal validity, revisions and evidence provenance.
- Four task families derive matched questions from that world: relational, temporal, revision/contradiction and combined multi-hop.
- Difficulty dimensions are independently controlled, not bundled into one easy/medium/hard score.
- Ground truth and witness paths are generated by an independent oracle and are never exposed to ANA.
- Splits are separated by generated world and include both instance and structural generalisation controls.
- Every generated instance is validated for answerability, ambiguity, conflict and witness correctness.

## 6. Implementation sequence

The proposed dependency-aware sequence is:

1. **Design freeze:** approve the common data model, run/task/evidence schemas, answer semantics, C++ interfaces and acceptance criteria.
2. **WP-09 skeleton:** runner lifecycle and artifact manifest using a hand-authored tiny fixture.
3. **WP-10 core model:** world, evidence, event, interval and revision contracts; deterministic world generator.
4. **WP-10 family generators:** relational first, then temporal, revision, then combined.
5. **WP-12 oracle/evaluator:** validate each family against hand-authored and exhaustive small-world fixtures before broad generation.
6. **WP-11 conditions:** add named configurations and matched-input enforcement.
7. **WP-13 persistence/replay:** portable manifests, JSON import and cross-process restore.
8. **WP-14 measurements:** instrument the full cycle and controlled scaling sweeps.
9. **WP-15 CI integration:** CI-10–CI-16, artifact audit and final acceptance review.

This order allows generator/evaluator correctness to be established before architecture comparisons are trusted. WP-11 may be developed alongside task interfaces after the shared contracts stabilise, but no campaign is interpreted until its matched-input checks pass.

## 7. ANA-0.6 exit gate

ANA-0.6 is complete only when, at one identifiable commit:

1. WP-09–WP-15 acceptance criteria are met or explicitly waived with rationale.
2. C++ runner, task generators, ground-truth engine and evaluator execute without Python.
3. All four synthetic task families have deterministic generators, validated answer keys and witness sets.
4. Matched-world and split-isolation checks pass.
5. Named architecture conditions have explicit information-access and applicability declarations.
6. Per-example evidence and aggregate metrics are reconstructable.
7. Portable artifacts import, validate and replay across processes under the supported compatibility policy.
8. Resource measurements cover task and component costs with machine/build metadata.
9. CI-10–CI-16 pass and required artifacts are retained.
10. README, roadmap, research register, task specification, dataset/baseline registry, architecture docs and claim ledger agree on the freeze SHA and limitations.

Passing this gate means the experimental infrastructure is ready. It does **not** mean that ANA has demonstrated task capability, learning benefit, predictive ability, generalisation or efficiency advantage.

## 8. Separate authorisation gates

- **ANA-E1:** requires a separately frozen protocol specifying task instances, splits, baselines, metrics, resource ceilings, statistical/replication policy and explicit user approval.
- **Learning-enabled ANA:** requires a separate research question, training protocol, leakage controls, learned baseline, compute budget and explicit approval.
- **Hierarchical vector SOE:** requires a separately approved matched-capacity comparison against the flat baseline. It is not part of ANA-0.6.
- **External benchmarks:** require per-dataset licence, split, contamination, task-fit and baseline review.

## 9. Resolved design decisions

The decisions listed below are resolved and recorded normatively in [ANA-0.6 Design Decisions](ANA_0_6_DESIGN_DECISIONS.md):

1. **World/evidence:** shared typed model; opaque IDs; logical time ticks; half-open intervals; append-only revisions.
2. **Answer semantics:** five answerability states and alternative witness sets; open/closed-world policy declared per task.
3. **Neural pathway:** semantic-aware only, using the merged PR #9 sidecar and fixed projection; no count-only neural variant or count-only comparison.
4. **Partitions:** initial 32/16/16 development/validation/held-out worlds; ANA-E1 sample size remains separately open.
5. **Artifacts:** versioned canonical JSON, JSONL per-example streams, SHA-256 integrity and explicit replay compatibility.
6. **Resources:** small per-push CI smoke suite and broad scheduled/manual scaling campaigns; initial time/memory guardrails are provisional.
7. **Fixtures:** deterministic C++17 generators plus schema-matched hand-authored JSON fixtures.
8. **Streaming:** append-safe JSONL, with runtime and evaluator-only records isolated.

The accepted decisions and rationale are specified in `research/ANA_0_6_DESIGN_DECISIONS.md`. WP-09 implementation is authorised on PR #8; ANA-E1 and learning-enabled work remain separately gated.


**WP-09 lifecycle/reproducibility increment — implementation and acceptance validated:**
- Added a strict external version-1 JSON configuration loader for the eight declared fields. It rejects unknown, duplicate, missing, empty and malformed values, integer overflow, invalid UTF-8, malformed escapes and unpaired Unicode surrogates. The dependency-free parser accepts the flat runner-config schema only; full portable artifact import, cross-artifact schema validation and migration remain WP-13.
- Added CMake-captured source revision, compiler ID/version, CMake version, build type and target platform/processor metadata through RunContext::capture. The runner rejects a context whose seed or computed configuration fingerprint does not match the validated ExperimentConfig, and rejects unknown/incomplete provenance. The canonical runner-config fingerprint is computed from the validated versioned settings using the existing FNV-1a reproducibility hash (not a cryptographic digest); run ID and output path are excluded so identical settings across repeated runs share a fingerprint. Dataset fingerprints remain explicit inputs supplied by the task/dataset layer.
- Added cooperative interruption checks at example boundaries. An interrupted run is terminal, persists status and retains completed prediction/evaluation pairs. Automatic resume is explicitly unsupported in WP-09: use a new run identity and fresh output directory. The sink refuses to overwrite an existing run's manifest or JSONL streams.
- Added wall-clock, process-CPU and peak-RSS fields to the run manifest alongside phase timings. Peak RSS is a process-lifetime high-water mark, not an isolated per-run peak; campaigns requiring comparable per-condition RSS must run each condition in a fresh process. Unsupported platforms report zero rather than fabricating a value.
- Expanded failure injection to architecture and artifact-sink exceptions, and added tests for external config rejection, interruption boundary accounting, output immutability, build metadata and resource fields.
- **Acceptance passed on PR validation commit `2b3fc4c378940ad8eac1e362b48a54cca99d2a11`.** CI-10 run `47157017598` passed build, lifecycle tests, standalone fixture and artifact checks. Artifact `15750614012` (`ana-06-wp09-runner-smoke`) digest: `sha256:569bf423e15212c91770ccad155e865698c03f9361088fb8616002d25fd93afa`; inspected manifest records `completed`, 1/1 examples, one prediction and one evaluation with full build/config/dataset provenance and resource fields. Full ANA-0.5 regression run `47157017419` passed all CI-01–CI-09 and the semantic encoding/projection campaign. CI-01 full build/CTest, CI-05 replay, CI-09 sanitizer/package/licence checks all passed. Install artifact `15752640347` digest: `sha256:0be385b54dc063ca6ecd6e231356e0ad170a441e1ae62c92ee4edc65971a8719`; inspected contents include `stage/include/ana_experiment.hpp` and `stage/lib/libana_experiment_runner.a`. **WP-09 is complete for the runner/lifecycle/reproducibility scope. WP-10 may now begin.**


**WP-10-A implementation checkpoint — shared world records validated:**

- Added independent C++17 library `ana_world` with append-only entity, evidence, fact, event and revision records; typed entity-reference/literal objects; signed logical ticks; separate event/observation time; half-open validity intervals; supersession lineage; and strict reference validation.
- Added canonical FNV-1a world fingerprints. Entity/fact/event/evidence ordering and event attribute ordering are canonicalised; revision append order is preserved. This fingerprint is reproducibility metadata, not cryptographic integrity.
- The world model has no dependency on ANA runtime libraries and does not modify `ana::relational::RelationFact`. Its typed object and separate event/validity times remain canonical; no lossy Store projection is introduced in WP-10-A. Architecture adapters remain WP-11.
- CI-11 run `47159557742` passed the independent world-model build and contract tests on commit `c6ba50f8054f6a62570407c58d8650d173b1b164`.
- Full ANA-0.5 regression run `47160156415` passed CI-01–CI-09 on commit `f6b5cb978361e9d6e9ae26beb6c81032dfe3cfda`. CI-01 full build/CTest passed. CI-09 ASan/UBSan explicitly ran `ANA_World_Model_Contracts`; package verification and inspected artifact `15753321180` (SHA-256 `b96d328f941de9d92d6d0e0c3dda89ad5d3334e664f6aa15bc9c7294661bc802`) include `stage/include/ana_world.hpp` and `stage/lib/libana_world.a`. CI-10 run `47160155846` also passed.
- WP-10-A is complete. Next is WP-10-B: task/instance/ground-truth separation, permitted-evidence packets and world-level dataset partitions. F1–F4 generators and reference-oracle validation are not yet implemented.


## Developmental progression beyond ANA-0.6 — planning boundary

ANA-0.7 (Developmental Experience and Selective Learning) and ANA-0.8 (External Data, Transfer and Generalisation) are planned, separately gated stages. They are not additions to the 0.6 implementation scope.

- ANA-0.7 is entered only after the complete ANA-0.6 exit gate and a separately approved learning/retention protocol. Its planned work covers SOE historical-tail retrieval, HLG selected evidence/context/trajectory integration, experience lifecycle, selective online learning, developmental checkpointing, sequential synthetic curriculum and resource governance.
- ANA-0.8 is entered only after ANA-0.7 demonstrates reproducible cumulative retention/reuse and after each external dataset passes licence, provenance, task-fit, split, contamination, baseline and resource review.
- Across both stages, each task first establishes the strongest valid learning-disabled SOE/HLG capability. Neural learning is credited only for measured additional benefit. Predictions are recorded before feedback; evaluator-only ground truth never enters runtime inputs.
- Architecture version and developmental state version are independently recorded. No separate general-purpose Experience Vault is planned: SOE retains temporal state/tails, HLG organises selected evidence and trajectories, and neural parameters retain learned adaptations.


## WP-10-B acceptance record — 2026-12-03

**Validation commit:** `3d140fe84b7b871ce7104c0f3c174e54f39560ba` on PR #8.

- Dedicated WP-10-B task/evidence CI-11 run `47179858998`: SUCCESS. C++17 task target built and task/evidence/ground-truth/partition tests passed, including hidden-world packet-fingerprint noninterference and supersession-pointer redaction.
- WP-10-A shared world-model CI-11 run `47179858921`: SUCCESS.
- WP-09 runner CI-10 run `47179859026`: SUCCESS.
- Full ANA-0.5 regression run `47179858879`: SUCCESS across CI-01–CI-09. CI-01 complete C++17 build and full CTest passed; CI-06 integrated learning-disabled runtime passed; CI-09 ASan/UBSan, install/package and licence checks passed.
- Install/package artifact `15762478028` (`ana-05-install-manifest`) SHA-256: `975a915346da27cb24cb12c79d0247650679820e43960df11d44ef367d29ad4c`.
- WP-10-B acceptance criteria are met for the defined contract scope. This is implementation/contract evidence, not task-family capability evidence.
- **WP-10-B status: ACCEPTED. WP-10-C is next.** F1–F3 deterministic generators and independent oracle checks are to be implemented and validated before F4 begins.


## WP-10-C implementation checkpoint — 2026-12-03

**Implementation/test commit:** `4bc33ce41bf4734e78c8ca67ad1ba3019b587627` on PR #8.  
**Validation:** dedicated WP-10-C generator CI-11 run `47183963231` SUCCESS; full CI-01–CI-09 regression run `47183963119` SUCCESS; WP-09 CI-10 run `47183963164` SUCCESS; WP-10-A world-model CI-11 run `47183963168` SUCCESS; WP-10-B task-contract CI-11 run `47183963644` SUCCESS. All runs validate the same commit. Full regression includes complete C++17 build/CTest, integrated learning-disabled runtime, ASan/UBSan, install/package and licence checks. Install manifest artifact `15763607585` is retained.

The first C++17 generator increment now provides:
- F1 two-hop typed relational path generation, opaque seed-derived record IDs and a two-edge acceptable witness.
- F2 point-in-time fact generation with explicit half-open validity and separate event/observation ticks.
- F3 replacement and correction with explicit successor lineage, closed-world retraction/no-match, and retraction followed by reinstatement.
- A specified SplitMix64-style seed stream for stable ID generation; it does not depend on implementation-specific `std::uniform_int_distribution` behavior.
- Independent reference routines over canonical world records; they do not call the ANA relational Store or orchestrator.
- Generator task construction that validates TaskInstance and evaluator-only GroundTruth against the source world before returning the bundle.

The generator tests include 256 deterministic seeds per family; all four F3 revision scenarios; exhaustive F1 small-world edge subsets (64 worlds); F2 interval/start/end query combinations (24 cases); F3 revision chains of depths 1–4; semantic checks that witnesses identify the actual supporting edges/facts/revision records; and a three-way world-level development/validation/held-out manifest check including deliberate overlap rejection. The F1/F2/F3 oracle routines remain deliberately small and task-specific; they are validation references, not production ANA solvers.

This is a controlled synthetic-generator contract increment only. It does not establish task capability, architecture superiority, learning efficacy or ANA-E1 readiness. F4 remains gated until F1–F3 generator and oracle acceptance. The dedicated CI run is the current acceptance evidence; full PR regression remains separately required before closing the package.


### WP-10-C bounded acceptance — 2026-12-03

The F1–F3 generator/oracle implementation and its CI acceptance checks pass on commit `4bc33ce41bf4734e78c8ca67ad1ba3019b587627`. Dedicated generator CI-11 run `47183963231` and full CI-01–CI-09 run `47183963119` both succeeded. The existing WP-09, WP-10-A and WP-10-B campaigns also passed on that same commit (CI-10 `47183963164`; world-model CI-11 `47183963168`; task-contract CI-11 `47183963644`). The install manifest artifact from the full regression is `15763607585`.

**Accepted scope:** deterministic positive F1 two-hop path, F2 point-in-time interval lookup, and F3 replace/correct/retract/reinstate histories; independent reference routines; exhaustive bounded small-world checks; witness correctness; task/ground-truth validation; and world-level partition isolation.

**Remaining breadth work:** expand F1 to generated distractors, multiple paths, ambiguous and no-result cases; expand F2 to event ordering, out-of-order observations, overlapping intervals and gaps; expand F3 to multi-source unresolved conflicts, late-arriving evidence and richer historical-trace questions. These are additional family coverage, not failures of the bounded seed/oracle contracts accepted here. Do not begin F4 until the expanded family requirements and acceptance fixtures are reconciled. CI success is not evidence of ANA task capability.


## WP-11/WP-12/WP-13 integrated protocol increment — 2026-12-03

The three work packages are being implemented as one connected C++ protocol layer because condition identity/matched access, evaluator evidence and portable artifact identity must share one contract. Implementation details and explicit boundaries are recorded in [ANA-0.6 Integrated Protocol Layer](ANA_0_6_PROTOCOL_LAYER.md).

**Initial implementation**
- WP-11: seven named learning-disabled conditions, explicit F1–F4 applicability/rationales, source/implementation/parameter/tuning metadata, and matched world/task/query/evidence/split/seed/resource-budget enforcement.
- WP-12: independent structured answer/status and alternative-witness scoring, per-example records, explicit denominators, reconstructable aggregate exact match/answer coverage/witness recall/false-witness rate/status accuracy/missing-output counts.
- WP-13: canonical version-1 JSON run-artifact envelope, source/config/dataset/condition/evaluator replay identity, SHA-256 integrity digest, bounded strict import, corruption/truncation checks and separate-process envelope import.

**Final implementation disposition — accepted after dedicated and regression CI**
- WP-11: frozen registry membership and exact declaration matching are enforced; complete matched sets must contain exactly the registered conditions.
- WP-12: family-specific F1 path, F2/F4 half-open temporal, F3/F4 revision, ambiguity/conflict, timeout/missing-output, paired per-world uncertainty and component-execution metrics are implemented with reconstructable denominators and exact rates.
- WP-13: typed JSON codecs and artifact payloads now cover DatasetManifest, TaskInstance, EvidencePacket and GroundTruth. Portable run artifacts use schema v2 with SHA-256 and v1-to-v2 migration. Runtime checkpoints use schema v1, accept the prior unversioned layout as legacy schema 0, deserialize the complete runtime snapshot/trace and call the orchestrator restore API.
- Cross-toolchain bitwise floating-point equivalence remains an explicit compatibility limitation, not an unimplemented importer.
- Focused regression tests were added for registry forgery/rejection, evaluator metrics and paired-set mismatch, typed data round trips, artifact migration, checkpoint import/migration and actual runtime restore from an imported run artifact.

**Validation passed:** final code head f8813ac50a1b20afa220fdc39b862439170ccb8e; dedicated CI-13/14/15 run 47199896112 SUCCESS (artifact 15770404978); full CI-01–CI-09 run 47199892859 SUCCESS (10 jobs, including ASan/UBSan and package/install/licence); CI-10 run 47199892954 SUCCESS; WP-10-A/B/C/D campaigns 47199892858, 47199892912, 47199892971 and 47199893083 SUCCESS; ANA-0.4 numerical validation run 47199893055 SUCCESS (12 jobs). The protocol artifact SHA-256 is 06a4805ac1efa7890c681efbbc9777fe247fb1643a5965dd722979479c3a325e. WP-11/12/13 are accepted at this scope. WP-14, WP-15 and the overall ANA-0.6 exit gate remain open.

**Validation:** dedicated CI-13/14/15 workflow is added at `.github/workflows/ana-06-wp11-13-protocol.yml`. Validation on commit `6285fc385abd40d8492b224c816059ea2a40cebf`: dedicated CI-13/14/15 run `47189892277` passed; retained artifact `15766887235`, SHA-256 `6525d74de155d0492fa5f10ee104f659a5b1a0f94aa3a3b1d3ab2db07984894f`. Full ANA-0.5 CI-01–CI-09 run `47189892525` passed all ten jobs, including full build/CTest, integrated runtime, ASan/UBSan, package/install and licence audit. ANA-0.4 numerical validation run `47189892596` passed all twelve jobs. WP-10-A/B/C/D runs `47189892492`, `47189892408`, `47189892375`, `47189892412` also passed on the same commit. No capability campaign or ANA-E1 is authorised by these infrastructure tests.


## Final WP-11/WP-12/WP-13 implementation checkpoint — 2026-12-03

- Continuation branch: ana-0.6/wp-11-12-13-final-contracts.
- Validated implementation head: f8813ac50a1b20afa220fdc39b862439170ccb8e. The PR merge-test commit was ea95589fc0abe3cc070383742ceff880e75baced.
- All three work packages have implementation and focused-test changes, including typed payload schema versions and retained portable task artifacts. CI was triggered only after the implementation was ready.
- Final validation passed on code head f8813ac50a1b20afa220fdc39b862439170ccb8e: CI-13/14/15 run 47199896112; full CI-01–CI-09 run 47199892859; CI-10 run 47199892954; WP-10-A/B/C/D runs 47199892858, 47199892912, 47199892971 and 47199893083; ANA-0.4 numerical validation run 47199893055. All succeeded. Protocol artifact 15770404978 SHA-256 06a4805ac1efa7890c681efbbc9777fe247fb1643a5965dd722979479c3a325e.
- WP-11/12/13 are accepted at their recorded bounded scope. WP-14 resource/scaling, WP-15 CI integration/final exit review and ANA-0.6 overall completion remain open.


## WP-14/WP-15 coordinated final implementation increment — 2026-12-03

**Branch:** ana-0.6/wp-14-15-resource-ci-exit  
**Base:** merged PR #10 / main commit 670da3054e1fd82b5ab041a7953293a48b3aeb56  
**Status:** implementation authored; CI validation and evidence review pending.

### WP-14 implementation added

- Added a C++17 resource campaign executable using the existing task-family generators, frozen seven-condition registry, SOE adapter, relational Store, fixed semantic-aware processor, independent evaluator and typed portable task/ground-truth serializers.
- CI-16 uses four family-level matrix jobs; each registered family/condition/axis cell executes in its own fresh process and produces a distinct CSV report. Registry-declared non-applicability is emitted as an explicit CSV row.
- Small and manually selected full workloads vary SOE D/C, background relation volume, repetition count, relation path depth/branching and retrieval cadence. Reports include phase median timings, full-cycle median/p95, derived throughput, process high-water RSS, estimated persistent-state bytes and serialized artifact bytes.
- Added ANA-06-RESOURCE-v1 protocol and retained build/compiler/platform metadata with per-cell reports.
- Existing WP-09 phase timing and CI-08 resource probe are reused; the process-lifetime RSS metric is not relabelled as per-subsystem memory.

### WP-14 remaining evidence boundary

The campaign includes controlled revision-chain/lineage queries and concurrent read queries. The validated full CI-16 sweep runs eleven one-factor-at-a-time axes for D, C, relation volume, path depth, branching, distractor volume, sequence horizon, revision depth, concurrent queries, retrieval frequency and SOE timestep. Path-depth cells invoke and validate every adjacent path composition. A separate nine-cell temporal grid crosses 12/50/100 steps with timesteps 0.001/0.005/0.01, while the composite profile remains an end-to-end reference. Full evidence is recorded in the final acceptance entry below. External architecture baselines, energy measurement and multi-process throughput remain outside WP-14; no efficiency-superiority claim follows from these diagnostics.

### WP-15 implementation added

- Added CI-12 as a distinct ground-truth/reference-oracle validation workflow for F1–F4 fixtures, deterministic generation and witnesses.
- Added CI-16 as a separate four-family × seven-condition matrix. Ordinary PR runs use a small smoke profile; a push changing `.github/workflows/ana-06-resource-campaign.yml` on the reserved WP-14/WP-15 exit branch, or manual dispatch, runs the full orthogonal sweep and composite profile.
- Existing CI-10 runner, CI-11 generator/task contracts and integrated CI-13/14/15 protocol workflow are retained rather than duplicated.
- Per-cell CSV and environment metadata are uploaded even when a cell fails, where produced.

### Acceptance state

WP-14 and WP-15 are accepted at validation head `cf6a83fbeac35a4094efe77445f84b1cf422873b`: full CI-16 run `47214857529` passed all four family jobs and its 924 CSV records were inspected; CI-01/09 run `47214870087`, CI-12 run `47214869625` and integrated CI-13/14/15 run `47214869632` all passed on the same head. Earlier CI-10/11 WP-09/WP-10 acceptance is carried forward for unchanged sources and is re-covered by full C++17 build/CTest and CI-12 generator/oracle validation. README, roadmap, research register, protocol and evidence ledger are synchronized to this validation head. ANA-0.6 is complete within the declared infrastructure scope; ANA-0.7 and ANA-E1 remain separately gated.


## ANA-0.6 final acceptance record — 2026-12-03

**Validation head:** `cf6a83fbeac35a4094efe77445f84b1cf422873b`.

- WP-14 full campaign: CI-16 run `47214857529`, all four family jobs SUCCESS; 924 CSV records inspected (231/family), 463 measured and 461 explicit not-applicable records. All rows have exactly the 32-column schema; no missing cells or malformed records.
- Coverage includes eleven orthogonal single-factor axes (D, C, relation volume, path depth, branching, distractor volume, sequence horizon, revision depth, concurrent query workers, retrieval frequency and SOE timestep), a two-level composite profile, and the independent 3×3 temporal grid. Every axis is represented across the four families and seven registered conditions, with explicit not-applicable records where a component is absent.
- Path-depth full cells perform depth−1 adjacent-pair composition calls and fail the cell if any composition fixture does not compose. The temporal grid covers 12/50/100 steps × 0.001/0.005/0.01 timestep (horizons 0.012–1.0 s).
- Same-head CI: CI-01/09 run `47214870087` SUCCESS; CI-12 run `47214869625` SUCCESS; CI-13/14/15 run `47214869632` SUCCESS; CI-16 run `47214857529` SUCCESS. CI-10/11 acceptance is carried forward from the earlier unchanged WP-09/WP-10 sources and covered by full current-head build/CTest plus independent generator/oracle validation.
- Measurement caveats: process high-water RSS is not a component allocation measurement; persistent-state bytes are explicit estimates; single-runner latency and throughput are diagnostic; external architecture baselines, energy and multiprocess throughput are not included.
- **Acceptance:** WP-14 and WP-15 accepted; ANA-0.6 complete within the frozen C++17, CPU-first, flat-SOE, fixed semantic-aware neural and learning-disabled boundary. ANA-E1, ANA-0.7, hierarchy, adaptive learning, pruning/growth and external datasets remain out of scope and separately gated.
