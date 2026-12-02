# ANA-0.5 Implementation Plan and ANA-0.6 Entry Contract

**Version:** 1.0  
**Date:** 2026-12-02  
**Status:** Approved engineering plan; implementation in progress  
**Branch:** `research/ana-0-5-roadmap-and-runtime`  
**Parent:** ANA-0.4 bounded engineering disposition and ANA-0.3 architecture specification

## 1. Purpose and boundary

ANA-0.5 integrates the three first-class computational subsystems into one deterministic, inspectable, C++17-native, CPU-first runtime:

1. HLG-derived leptograph relational organisation;
2. SOE temporal memory, preserving the established negative-feedback update semantics and both existing memory modes;
3. a replaceable neural processor, initially a small residual MLP.

The integration follows Option C: each subsystem owns its internal state and lifecycle; a shared ANA execution context coordinates cycle order, timestamps, validated data exchange, diagnostics and checkpoints. The orchestrator does not collapse component state into one shared mutable representation.

ANA-0.5 is an engineering stage. It is not an authorization for trainable learning, predictive/TD adaptation, autonomous hierarchy changes, unrestricted time-varying coupling, or ANA-E1. Scientific boundaries retained in ANA-0.4 remain visible and are reopened when a specific implementation or experiment depends on them.

## 2. Work packages

### WP0.5.1 — Core runtime and component contracts

Deliver:
- execution context and cycle identifiers;
- separate event, observation and simulation/processing clocks;
- explicit feature, memory, relational and neural dimensions;
- component ownership, lifecycle, error and update contracts;
- deterministic execution and transaction/checkpoint policy;
- C++17 interfaces with no implicit reshape, aliasing or ownership transfer.

Acceptance:
- compile-time interface checks and unit tests;
- reject invalid dimensions, timestamps and non-finite inputs;
- no partial cycle commit on a failed operation;
- component state remains independently owned.

### WP0.5.2 — SOE temporal subsystem adapter

Deliver:
- ANA adapter around the approved/pinned Aberconics vector-valued SOE implementation where practical;
- preserve input-driven and negative-feedback modes;
- preserve vector state and channel-by-feature trace layout;
- state readout, snapshot/restore, diagnostics and explicit simulation time;
- finite-value rejection and state/trace magnitude monitoring.

Acceptance:
- reference parity for declared configurations;
- both memory modes tested;
- deterministic single-step and sequence behavior;
- snapshot/restore parity;
- invalid kernel/timestep/dimension rejection;
- regression against ANA-0.4 reference tests.

The provisional numerical defaults remain provisional and must not be represented as universal stability guarantees. No silent clipping, reset, or renormalisation.

### WP0.5.3 — HLG-derived leptograph relational subsystem

HLG is an authorized GPL-3.0 source dependency for ANA reuse, following HLG repository PR #67, merged 2026-11-30 (merge commit `2e484b162e00ca2d99a9352093c69ddcd136f5f3`). The HLG repository's core implementation is Python/NumPy; ANA's production/runtime implementation remains C++17-native. Therefore, ANA-0.5 will port/adapt the relevant HLG algorithms and data semantics into C++, using the pinned HLG implementation and its tests as the source of truth. Python is not a runtime, build, training, evaluation or orchestration dependency of ANA. Frozen reference fixtures may be generated from the pinned HLG implementation for C++ parity tests.

The HLG-derived subsystem is substantially richer than a generic graph. The C++ port must map and preserve the following layers:

1. **Typed temporal relation event layer** — relation schema, explicit inverse and composition rules, directed typed events, temporal validity intervals, append-only revisions/supersession, functional-predicate conflict detection and evidence/provenance links. Source modules: `src/rgm/relations/schema.py`, `operations.py`, `temporal.py`, `graph.py`.
2. **Leptograph routing operators (M0)** — directed operators between heterogeneous source/target spaces, factorized encoder/decoder routes, operator routing and the declared history/adaptation semantics. Source: `src/rgm/leptograph/m0.py`.
3. **Heterogeneous geometry (M1)** — dimension-aware route composition, basis covariance, metric transport, rank/nullity and conditioning diagnostics, Grassmannian frames/projectors and principal-angle invariants. Source: `src/rgm/leptograph/m1.py`.
4. **Multi-route organisation (M2)** — distinguish summing parallel routes from retaining separately observed routes; preserve cancellation/stacking semantics, route-erasure diagnostics, heterogeneous network assembly, spectral stability and transient-gain diagnostics. Source: `src/rgm/leptograph/m2.py`.
5. **Metric-aware context organisation (M3)** — bounded context slots, Mahalanobis plus log-volume scoring, explicit ACCEPT/ABSTAIN/NOVEL decisions, ambiguity margins, repeated-novelty confirmation and no silent eviction when capacity is full. Source: `src/rgm/leptograph/m3/context.py`.
6. **Evidence-based pathway activation** — keep predictive evidence, usefulness, sufficiency and activation distinct; preserve hysteretic on/off thresholds and the rule that missing observations are not negative evidence. Source: `src/rgm/leptograph/m3/activation.py`.
7. **Controlled revision** — drift detection and two-phase candidate operator revision; the accepted operator remains unchanged until a candidate passes its declared gates. Source: `src/rgm/leptograph/m3/revision.py`.

M3 learning/adaptation operations are not automatically enabled by the port. ANA-0.5 may expose and validate their state/contracts, but any online operator learning, predictive activation updates or automatic revision must remain disabled in the initial deterministic baseline unless separately authorized. The M3 integrated smoke experiment is not held-out task validation.

Deliver:
- a C++17 port/adaptation of the source layers required by the initial integrated path;
- a source-to-port mapping table with pinned upstream file paths and immutable commit;
- a narrow ANA adapter that preserves native HLG structures and does not flatten them into a generic edge list;
- frozen parity fixtures for selected HLG reference cases;
- explicit separation between static relational operations and deferred adaptive/learning operations;
- provenance, revision and operation diagnostics.

Acceptance:
- source commit and every imported/ported source file recorded;
- license/copyright notices retained; third-party material individually checked;
- C++ tests match frozen HLG reference fixtures within declared numerical tolerances;
- heterogeneous dimensions and typed composition are enforced;
- metric/context decisions include explicit abstention and capacity behaviour;
- provenance, temporal validity and revision lineage are preserved;
- multi-route sum-versus-stack behaviour is tested separately;
- Grassmannian/metric invariants are tested where included in the port;
- adaptive M3 mechanisms remain off in the initial baseline and have explicit negative tests;
- deterministic replay of fixed relational operations.

Do not reduce the leptograph to a generic pairwise graph or replace its semantics with a generic database. Do not assume all HLG research claims are proven by ANA integration.

### WP0.5.4 — Neural processing interface and initial MLP

Deliver:
- architecture-independent `NeuralProcessor` contract;
- deterministic, small residual MLP as the first implementation;
- explicit input/output dimensions, parameter version and diagnostics;
- fixed/deterministically initialized parameters for ANA-0.5;
- no training/update operation in the initial runtime contract.

Acceptance:
- forward-pass reference tests;
- shape and non-finite input rejection;
- deterministic output for identical inputs and parameters;
- residual-path and activation tests;
- resource measurement;
- proof that neural inference cannot mutate canonical relational or SOE state.

GRU/LSTM, GNN, Transformer and neural state-space models remain later comparison candidates, not dependencies of ANA-0.5.

### WP0.5.5 — Integrated learning-disabled execution

Deliver:
- shared execution context;
- component adapters and explicit execution order;
- single-cycle and multi-cycle processing;
- task-facing output and structured trace;
- checkpoint/restore of all component-owned states and configuration.

Reference cycle to implement and document:
1. validate input envelope and cycle/time metadata;
2. resolve relational context and evidence;
3. obtain the SOE read view and perform exactly one declared memory update at the cycle boundary;
4. construct typed neural input from observation features, temporal readout and selected relational context;
5. execute neural inference;
6. compose output and commit staged relational changes at the declared transaction boundary;
7. emit trace, diagnostics and checkpoint metadata.

The precise ordering of memory read/update and relational commit must be frozen in the implementation contract and tested; no component may observe another component's partially updated state.

Acceptance:
- end-to-end fixtures complete;
- deterministic single-step and sequence runs;
- no-learning flag is explicit and enforced;
- failed cycles leave state consistent or restore the last valid checkpoint;
- full traces identify the exact data and component operations contributing to each output.

### WP0.5.6 — Observability, state and trace system

Deliver:
- component-level input/output summaries;
- relational operation and provenance traces;
- SOE state/channel diagnostics;
- neural activation/parameter diagnostics;
- execution-order and timing records;
- state/trace payload accounting;
- finite-value and magnitude guards;
- checkpoint metadata.

Acceptance:
- all component state transitions are inspectable;
- no silent clipping/reset/renormalisation;
- trace and snapshot size measured;
- deterministic trace comparison available.

### WP0.5.7 — Component influence and ablation

Run matched configurations:
A relational only; B temporal only; C neural only; D relational+temporal; E relational+neural; F temporal+neural; G full structured ANA.

Acceptance:
- each condition has a versioned configuration and independent output;
- component-off conditions truly disable the component rather than leave hidden state paths;
- task-specific correctness, retention, retrieval/composition, determinism and resource costs are measured;
- results are reported as engineering/capability evidence, not broad generalisation claims.

### WP0.5.8 — Integration hardening and documentation

Deliver:
- clean CMake build and C++17 CPU-only path;
- independent unit/integration tests;
- pinned source and license/provenance records;
- configuration and state format versioning;
- CI artifacts and reproducible build metadata;
- updated architecture, reuse, roadmap and research records.

Acceptance:
- all required CI campaigns pass or have failures explicitly dispositioned;
- a clean checkout builds and runs the reference fixtures;
- no Python dependency for execution, training, evaluation or orchestration;
- all outputs and evidence are traceable to source/configuration revisions.

## 3. Interface inventory

| Interface | Ownership | Minimum contract |
|---|---|---|
| `ObservationEncoder` | encoder | encode, dimensions, version, provenance, explicit invalid/missing status |
| `RelationalOrganisation` | HLG adapter | resolve, retrieve, compose, revise, trace, inspect |
| `TemporalMemory` | SOE adapter | initialize, step, read, snapshot, restore, diagnostics |
| `NeuralProcessor` | neural module | infer, inspect parameters, reset transient state; no training in 0.5 |
| `ExecutionContext` | ANA runtime | cycle/time metadata, validated cross-component views, trace sink |
| `AnaRuntime` | orchestrator | process cycle/sequence, checkpoint, restore, diagnostics |

State remains owned by each subsystem. Shared context passes validated immutable views or explicit value objects; it is not a global mutable state bag.

## 4. CI campaigns

Each campaign should be a separately visible job/workflow unit; independent campaigns run concurrently where dependencies permit. Preserve raw artifacts and failed history.

| ID | Campaign | Required evidence |
|---|---|---|
| ANA05-CI-01 | Core runtime/contracts | API, dimensions, clock, lifecycle and error tests |
| ANA05-CI-02 | SOE adapter/regression | both modes, parity, sequence and checkpoint tests |
| ANA05-CI-03 | HLG relational adapter | pinned-source parity, identity, composition, provenance and revision |
| ANA05-CI-04 | Neural MLP | forward, shape, determinism and numerical tests |
| ANA05-CI-05 | State/trace/restore | component state and whole-runtime restore parity |
| ANA05-CI-06 | Integrated execution | end-to-end single and multi-cycle fixtures |
| ANA05-CI-07 | Component ablation | seven matched subsystem conditions |
| ANA05-CI-08 | Resource measurements | runtime, memory, state and trace payload |
| ANA05-CI-09 | Build/provenance | clean CMake/CTest, source pins, license notices and dependency manifest |

## 5. ANA-0.5 exit criteria

ANA-0.5 closes only when:
1. all three subsystems build and operate through defined interfaces;
2. HLG-derived leptograph semantics and notices are preserved;
3. both SOE modes pass integration regression;
4. the residual MLP operates through the replaceable neural interface;
5. deterministic learning-disabled single- and multi-cycle execution succeeds;
6. state capture/restore reproduces expected execution;
7. component ablations genuinely isolate each subsystem;
8. invalid/non-finite states are detected without silent repair;
9. resource and trace costs are measured;
10. all dependencies, source revisions, configurations and build metadata are recorded;
11. all nine CI campaigns pass or have an explicit, evidence-backed exception;
12. architecture and research records are current.

## 6. ANA-0.6 entry gate

ANA-0.6 may begin when ANA-0.5 exit criteria are met, or when any narrowly scoped remaining work is explicitly recorded as non-blocking with a rationale. The following are mandatory:
- a clean, reproducible C++17 build and test run from the candidate branch;
- integrated learning-disabled runtime demonstrated on controlled fixtures;
- stable component interfaces and versioned configuration/state contracts;
- deterministic repeatability and checkpoint/restore evidence;
- relational and SOE subsystem provenance/source pins and license notices;
- baseline resource measurements;
- known limitations and open ANA-0.4 mathematical boundaries recorded;
- no unresolved correctness or data-integrity defect in the integrated path.

ANA-0.6 then builds the experiment runner, task/config schema, seed/control management, artifact capture, metrics, resource accounting and reporting. It does not itself authorize ANA-E1. E1 requires a separate frozen protocol and explicit authorization.

## 7. Research-policy boundaries carried forward

- ANA-0.4 accepted engineering baseline is bounded to tested equations/configurations; open mathematical questions remain open.
- M-001 Mori–Zwanzig/projection closure remains open.
- M-002 broader SOE fitting/error-budget and fitter audit remains partially closed.
- M-004 task-calibrated absolute horizon/timestep margin remains partially closed.
- M-005 general multilevel/nonlinear/learned/time-varying coupling stability remains partially closed.
- M-006 convolution/CM-preserving composition remains blocked.
- M-007/M-008 neural/dynamical interfaces and learning horizon remain deferred until those mechanisms are introduced.
- No task-scale accuracy, generalisation, production-capacity or universal stability claim follows from integration success.
- Any change to memory equations, update order, coupling topology, kernel constraints, timestep/rates/gain, state scaling, compression or learning invalidates relevant evidence and requires focused revalidation.

## 8. Initial implementation sequence

1. Refresh architecture/reuse/governance records and freeze this plan.
2. Add the core runtime interface header and contract tests without changing the ANA-0.4 memory implementation.
3. Port the HLG typed temporal relation-event algebra to C++17 and validate it against pinned-source reference fixtures.
4. Port the leptograph M0–M2 routing, heterogeneous geometry and multiroute semantics; then port the M3 metric-aware context and controlled activation/revision contracts with adaptation disabled.
5. Implement the SOE adapter and verify parity against ANA-0.4 references.
6. Implement the deterministic residual MLP behind the replaceable neural interface.
7. Implement orchestration and integrated fixtures.
8. Add observability, ablations, resource campaign and the remaining CI campaigns.


## 9. Initial implementation progress — 2026-12-02

- Branch created from current `main` commit `36c7e7fbe13722a4cc6913c7a15c0a6e18b7d53b`: `research/ana-0-5-roadmap-and-runtime`.
- Refreshed `docs/DEVELOPMENT_ROADMAP.md`, `research/RESEARCH_REGISTER.md`, `research/COMPONENT_REUSE_LEDGER.md` and `research/ANA_0_3_ARCHITECTURE_SPECIFICATION.md` to reflect the approved ANA-0.5 decisions and HLG GPL-3.0 reuse authorization.
- Added initial C++17 runtime contract types in `include/ana_runtime.hpp`: cycle/time metadata, observations, opaque HLG-native relational read view, SOE temporal readout/snapshot, neural input/output and component interfaces.
- Added boundary validation in `src/ana_runtime.cpp` and contract tests in `tests/runtime_contract_tests.cpp`.
- Added the `ana_runtime_core` library and `ANA_05_Runtime_Contracts` CTest target to CMake.
- Added dedicated CI workflow `.github/workflows/ana-05-runtime-contracts.yml`. Runs #46889942843 and #46889969617 were created; the first completed SUCCESS, the second was still running at the time of this record. Both configured and built all targets successfully. Do not claim the second run's test outcome until inspected.
- This is only the first contract scaffold. It does not yet import HLG source, implement the SOE adapter, implement the residual MLP, or provide the complete orchestrator. No ANA-0.5 exit criterion is yet claimed complete.


### CI status correction — 2026-12-02

Run #46889969617, using the Debug configuration with assertions enabled, completed SUCCESS: CMake configuration, all-target build and CTest all passed. Run #46889942843 also completed SUCCESS under the initial Release configuration. The later documentation commits triggered runs #46890226744 and #46890244387; their CMake configuration and all-target builds passed, while CTest was still running at the last inspection. The Debug success is the authoritative first validation of the runtime-contract test slice.


### HLG-to-C++ port scope clarification — 2026-12-02

The pinned HLG source inspected for this plan is Python/NumPy. ANA remains C++17-native. The implementation path is a semantics-preserving C++ port/adaptation with frozen reference fixtures, not a Python runtime bridge. HLG's typed relation event layer, heterogeneous operator geometry, multiroute algebra, metric-aware context bank, evidence activation and two-phase revision are all part of the source-to-port audit. Adaptive/learning operations are not enabled merely by porting their contracts.


### First HLG C++ port slice — 2026-12-02

- Added `include/ana_hlg_relations.hpp` and `src/ana_hlg_relations.cpp`, a C++17 port of the pinned HLG relation-event modules: schema declarations, inverse/composition operations, temporal validity, append-only event insertion, revision/supersession, functional-predicate contradiction detection and immutable read views.
- Added `tests/hlg_relation_port_tests.cpp` covering declared inverse/composition rules, evidence propagation, half-open temporal validity, revision history, contradiction checks, read views, duplicate IDs and invalid schemas.
- Added the `ana_hlg_relations` CMake library and `ANA_05_HLG_Relation_Port` test.
- The port is derived from HLG commit `2e484b162e00ca2d99a9352093c69ddcd136f5f3` under GPL-3.0; source provenance is declared in the C++ header/source. It is a first relation-event layer, not the complete leptograph port.
- CI run #46891305154 completed SUCCESS after the HLG port and schema validation changes: C++17 configure, all-target build and full CTest passed.
- Still outstanding: M0 operator-routing port, M1 heterogeneous/Grassmannian geometry, M2 multiroute algebra, M3 context/activation/revision port, SOE adapter, residual MLP and full orchestrator.
