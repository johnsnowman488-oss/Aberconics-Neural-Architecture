# ANA-0.3 — Architecture Specification

**Version:** 0.1  
**Status:** Architecture contract; amended by ANA-0.5 decisions dated 2026-12-02  
**Date:** 2026-11-30  
**Parent:** ANA-0.2 upstream research and component audit  
**Decision gate:** Complete interface and mathematical audits before ANA-0.5 integration

## 1. Purpose and scope

ANA combines three distinct capabilities that must not be collapsed into one component:

1. **Neural processing:** convert raw or noisy observations into useful feature representations and, in later stages, learn transformations or predictions.
2. **Temporal-dynamical memory:** maintain evolving state and time-dependent traces.
3. **Relational organisation:** represent explicit entities, typed relations, evidence, provenance, revisions and compositional paths.

The architecture must make these capabilities interoperable while keeping their state, update rules and evaluation separate. A successful retrieval from explicitly stored facts is not evidence that a neural encoder learned those facts. A correct relational composition is not evidence of temporal prediction. A predictive score is not evidence of generalisation.

ANA-0.3 defines responsibilities, candidate architectures, data contracts, execution order, state ownership, observability and evaluation requirements. It does not select a final architecture, import upstream source, pin a dependency, specify a learning algorithm, or authorise ANA-E1.

## 2. Design constraints inherited from ANA-0.2

- Initial implementation compatibility target: C++17, matching the audited Aberconics build baseline.
- Preferred first temporal-memory candidate: Aberconics `gfe::digital`, subject to a minimal integration and behavior-parity test. It exposes vector state `u[D]` and per-channel traces `chi[C,D]`; it is not a learner or relational store.
- ABERSOE remains a scalar-channel comparator/specialised dynamical engine, not a dimensionally equivalent replacement for vector memory.
- Aberconics persistent `HierarchicalMIN` is a distinct scalar-chain reference. It is not a persistent vector-valued hierarchy.
- No GPU backend is assumed. Initial compute estimates must use the CPU reference implementation and measured overhead.
- HLG evidence may inform independently authored designs. HLG implementation source is not imported into ANA. Repository-level GPL-3.0 alignment is proposed separately in HLG PR #67 and is not yet merged.
- No HJB, TD-error learning, predictive coding, consolidation, pruning/growth or adaptive-depth mechanism is required for the first no-learning architecture baseline.

## 3. System boundary and component responsibilities

### 3.1 Observation and feature interface

**Responsibility:** accept an observation and expose a fixed-dimensional feature vector to downstream components.

Input contract:
- observation payload (opaque to the core architecture);
- observation identifier;
- event time, when supplied by the source;
- observation/arrival time;
- optional source and modality metadata.

Output contract:
- feature vector (x_t ∈ ℝ^(D_x));
- encoder/version identifier;
- validity mask or explicit encoding failure;
- provenance linking the vector to the observation identifier.

In the initial baseline, this may be a deterministic, non-learned adapter from structured input. A learned encoder is a later replaceable implementation of the same contract. The core must not silently treat missing features as zero-valued evidence.

### 3.2 Neural processing interface

**Responsibility:** transform feature and retrieved context into a task-facing representation or output.

The interface accepts:
- current encoded observation;
- selected temporal-memory readout;
- selected relational facts and their evidence references;
- task/query context;
- explicit masks for unavailable or invalid inputs.

It returns:
- neural representation (z_t);
- optional task output or candidate answer;
- optional prediction output, clearly typed separately from retrieval;
- optional diagnostics.

ANA-0.3 does not mandate a particular network family. The first no-learning reference may use a deterministic projection/readout. Later learned implementations must expose parameter version, training-data lineage, update count and inference cost. The neural processor must not own or mutate the canonical relational fact store.

### 3.3 Temporal-dynamical memory

**Responsibility:** evolve vector state and time-dependent channel traces and provide a bounded read interface.

Candidate state:
- feature/state vector (u_t ∈ ℝ^D);
- memory traces (χ_t ∈ ℝ^(C×D));
- channel parameters (decay rates, weights and input/feedback configuration);
- step counter and time metadata.

Candidate update contract:
- one explicit step with validated input, timestep and configuration;
- deterministic behavior for a fixed configuration and input sequence;
- explicit error on invalid dimensions, non-finite values or invalid timestep;
- expose state readback and state capture/restore through the ANA adapter, even if the upstream API itself only offers step/sequence calls.

The exact update equations and numerical domain are subject to ANA-0.4. The specification does not claim stability for arbitrary parameters or timesteps.

Temporal memory stores distributed dynamical traces. It is not the canonical source of entity identity, relation type, evidence provenance or fact revision.

### 3.4 Relational evidence store

**Responsibility:** store explicit, typed and provenance-bearing facts and answer bounded retrieval/composition queries.

Minimum logical record:
- stable fact identifier;
- subject/entity identifier;
- predicate/relation type;
- object/entity identifier or typed literal;
- source evidence identifier(s);
- event time and observation time, when known;
- validity interval or lifecycle status, when applicable;
- revision/supersession link;
- confidence/quality field only when its semantics are explicitly defined.

Required operations:
- insert a fact with provenance;
- retrieve by entity, predicate, time and evidence constraints;
- retrieve exact supporting evidence;
- compose only through declared compatible relation types;
- revise, retract or supersede facts without erasing historical lineage;
- return explicit no-result/ambiguous/conflict states.

The store is ANA-owned and initially minimal. It may use in-memory indexes and deterministic algorithms. It must not be represented as learned knowledge unless a separate acquisition mechanism is tested. HLG typed-relation, provenance, revision and composition semantics may be reused/ported under GPL-3.0 with attribution; HLG Python experiment tooling is not an ANA runtime dependency.

### 3.5 Orchestrator

**Responsibility:** own the cycle order, state boundaries, timestamps, validation and cross-component data movement.

The orchestrator:
- validates and stamps each observation;
- obtains feature output;
- updates temporal memory exactly once per accepted cycle;
- issues relational queries using explicit query parameters;
- constructs a bounded context bundle for neural processing;
- captures diagnostics and state snapshots at configured checkpoints;
- records failures without partially committing a cycle.

A cycle must define whether relational writes occur before or after inference. Initial reference policy: observation-derived facts are staged, validated and committed atomically; inference sees either the pre-cycle committed store or the fully committed new state according to a frozen task policy. Never expose half-written fact sets.

## 4. Shared data and time contracts

### 4.1 Identity and dimensions

- Every observation, entity, fact, evidence item, query and execution cycle has a stable identifier.
- Feature dimension (D_x), memory state dimension (D), and neural hidden dimension (D_z) are independent named quantities. Equality is never assumed.
- Memory channel count (C) is independent of feature and hidden dimensions.
- Every vector/matrix boundary carries an explicit shape and layout contract.
- Matrix layout, ownership, mutability and lifetime are specified at the adapter boundary. No implicit reinterpret-cast or reshape may be treated as semantic conversion.

### 4.2 Time

Keep at least three notions separate:
- **event time:** when the represented event occurred;
- **observation time:** when the system received/observed it;
- **processing step/time:** when ANA executed the update.

Out-of-order events must not silently rewind the dynamical state. The first prototype should either reject out-of-order memory updates or process them under a separately specified replay policy. Event-time queries to the relational store remain distinct from the memory integrator's processing clock.

### 4.3 Ownership and transactions

- The orchestrator owns cycle sequencing and transaction boundaries.
- The temporal-memory adapter owns its mutable numerical state and any upstream handles/buffers.
- The relational store owns canonical fact records, indexes and revision history.
- The neural processor owns its parameters and transient activations.
- Returned views must declare whether they are borrowed or copied and how long they remain valid.
- A failed update must not leave the fact store and temporal memory at inconsistent cycle identifiers. If true cross-component rollback is unavailable, use staged updates and commit ordering with a recoverable checkpoint.

## 5. Competing architecture alternatives

Both alternatives must implement the same task-facing contracts and receive the same observations, facts, query budgets and compute accounting.

### A. Flat vector-memory architecture

One vector-valued temporal-memory bank serves the feature stream. A single ANA-owned relational store supplies typed facts and evidence. A neural processor consumes the current feature, temporal readout and selected relational context.

Logical flow:

Observation → Feature interface → Flat temporal memory  
                                     ↘ Relational evidence store  
Temporal readout + relational context + query → Neural processor → Output

Characteristics:
- one temporal-memory state vector and one channel-by-feature trace matrix;
- no cross-level coupling;
- explicit relation storage is independent of the memory bank;
- simplest ownership, debugging and compute profile;
- preferred first integration spike because it isolates the vector-memory API.

Risks/questions:
- a single memory bank may mix timescales or task roles;
- the relational store may carry most explicit reasoning burden;
- a flat readout may not provide useful abstraction across temporal scales.

### B. Hierarchical vector-memory architecture

Multiple vector-memory banks operate at distinct declared levels. Each level has its own state, traces, channel configuration and diagnostics. The relational evidence store remains explicit and shared at first; level-scoped indexes are an optional later ablation, not a hidden difference.

Each cycle:
1. all levels read a common pre-step snapshot;
2. bottom-up messages are computed from lower-level state and declared inputs;
3. top-down context is computed from higher-level state;
4. each level receives a bounded, dimension-checked coupling vector;
5. all levels advance once using the same declared cycle boundary;
6. post-step diagnostics and influence measures are recorded.

Coupling requirements:
- vector-valued messages where dimensions permit; do not reduce an entire upper representation to one scalar by default;
- explicit projection matrices when dimensions differ;
- normalized and bounded coupling, with limits declared in configuration;
- no level reads a partially updated state from another level in the same cycle;
- coupling disabled must reduce to independent levels and serve as an ablation;
- every coupling path must be measurable and have a zero-coupling negative control.

The first hierarchy comparison should use a small fixed number of levels and a frozen role assignment. Adaptive level creation, pruning, growth, dynamic role reassignment and learned coupling are out of scope.

Risks/questions:
- extra state and coupling may increase CPU cost without task benefit;
- weak upper-level influence can make nominal depth functionally irrelevant;
- strong coupling may destabilise or dominate lower-level dynamics;
- hierarchical wins must be compared against a flat model with matched total memory capacity and compute.

### C. Scalar ABERSOE comparator (not a third full architecture)

Retain ABERSOE as a targeted comparator where its scalar-channel dynamics are relevant. It must not be described as a dimension-matched vector-memory alternative. Report the exact state dimension, injection coordinate and pooling semantics when used.

## 6. Minimum interface contracts

The following are logical contracts; exact C++ types are an ANA-0.5 implementation decision.

| Interface | Minimum operations | Required invariants |
|---|---|---|
| ObservationEncoder | encode, report version, validate dimensions | stable output shape; explicit invalid/missing status |
| TemporalMemory | initialize, step, read_state, snapshot, restore, reset | finite state; deterministic fixed-sequence behavior; explicit timestep |
| RelationalStore | insert, query, compose, revise/retract, inspect_evidence | provenance retained; typed composition; deterministic query semantics |
| NeuralProcessor | infer, inspect_parameters, reset; later train/update | no hidden writes to fact store; separate prediction from retrieval |
| Orchestrator | process_cycle, checkpoint, restore, diagnostics | single cycle ID; atomic/staged updates; explicit clock policy |

Adapters must translate upstream errors into ANA error categories without discarding original diagnostic information.

## 7. Execution and data-flow policy

Initial no-learning reference cycle:

1. Validate observation envelope and assign cycle ID.
2. Encode observation through deterministic feature adapter.
3. Stage any explicitly observed fact records with provenance.
4. Advance temporal memory once under the frozen timestep policy.
5. Commit validated fact changes at the declared transaction boundary.
6. Build a query context using only facts allowed by the task's information policy.
7. Run deterministic neural/readout processing.
8. Emit output plus separate retrieval, composition and prediction fields.
9. Persist diagnostics, state digest and cycle outcome.

The order of steps 4 and 5 may be swapped only if the task protocol explicitly defines the observation visibility semantics. All variants in one comparison must use the same policy.

## 8. Capability boundaries and metrics

Report these outcomes independently:

| Capability | Example measurement | What it does not establish |
|---|---|---|
| Observed-state retrieval | exact match, coverage, latency | learning or prediction |
| Relational composition | exact answer, path validity, witness recall, false-witness rate | open-world discovery |
| Temporal association | correct retrieval across delays/interference | acquisition of new rules |
| Learning/acquisition | performance on newly acquired facts/rules after controlled exposure | generalisation by itself |
| Prediction | forecast accuracy, coverage and calibration on future/unobserved targets | observed-state retrieval |
| Generalisation | held-out entities, structures, temporal patterns and task variants | universal transfer |
| Efficiency | CPU time, memory, throughput, energy where measurable | scientific superiority without matched tasks |

Every report includes per-seed results, aggregate and dispersion, failed cells, missing outputs, wall time, peak RSS, state sizes, and exact configuration/source revisions.

## 9. Scaling and compute model

For one vector-memory bank with C channels and D state features, the dominant trace/state update is expected to scale on the order of (O(CD)) per step, subject to the exact upstream implementation and adapter overhead.

For L levels, a first-order accounting is:
- memory update: (O(sum_{l=1}^{L} C_l D_l));
- coupling projections: report separately as (O(sum 	ext{projection dimensions})), including matrix multiply costs;
- relational retrieval: report index lookup and candidate/path expansion separately;
- neural processing: report parameter count and measured inference operations/time separately;
- orchestration/bridge: measure copies, allocations, serialization and ABI crossings.

These are accounting guides, not benchmark results. The first integration benchmark must report actual CPU time, peak memory, allocations where feasible, throughput and latency distributions. No GPU acceleration is assumed.

For a fair flat-vs-hierarchical comparison, include:
- equal total trace elements (sum C_lD_l) where possible;
- equal input exposure and training budget (when learning is later enabled);
- equal relational facts and query budget;
- identical seeds and task partitions;
- both equal-capacity and equal-wall-clock comparisons where useful.

## 10. Failure handling and observability

Required diagnostics:
- cycle ID, observation ID and all three clocks;
- component/configuration versions;
- dimensions and finite-value checks;
- temporal state norms and per-level activity;
- channel/level contribution summaries;
- coupling norms and ablation state;
- relational query candidate counts, selected paths and evidence IDs;
- transaction/rollback outcome;
- error category and first failing component;
- timing and memory measurements.

A hierarchy is not considered meaningfully active merely because multiple level arrays exist. ANA must quantify level activity, cross-level influence, intervention sensitivity and ablation impact.

## 11. Validation plan and stage gates

### ANA-0.3 completion

- This specification reviewed and versioned.
- Flat and hierarchical alternatives both remain implementable under shared contracts.
- Ownership, dimensions, clocks, transaction boundaries and claim boundaries are explicit.
- No architecture winner declared.

### ANA-0.4 mathematical audit

Prioritise the actual selected discrete memory update, parameter constraints, finite-step behavior and coupling bounds. Derive/test the discrete implementation, not only its continuous analogue. Define a bounded safe operating envelope and property tests before enabling hierarchy coupling.

### ANA-0.5 integration spike

- Build a minimal C++17 ANA adapter against a pinned Aberconics revision.
- Validate vector dimensions, row-major `chi[C,D]`, step/sequence parity, invalid-input behavior and state capture/restore at the ANA layer.
- Compare one matched scalar ABERSOE reference case.
- Measure bridge overhead and CPU scaling.
- Do not pin the dependency permanently until API/build/test/license review passes.

### ANA-0.6 experiment harness

Provide deterministic task generation, immutable partitions, config schema, seed control, artifact checksums, capability-specific metrics, resource measurement and a CI matrix that runs independent variants concurrently.

### ANA-E1 authorisation

E1 remains unauthorised until the implementation substrate, task contract, data policy, baseline, metric definitions and resource ceilings are frozen. Initial E1 should test observed-state retrieval and structured composition with learning disabled. Learning and prediction require separate later questions and protocols.

## 12. Open decisions for the next stage

1. Exact feature representation and whether the first encoder is a structured-input adapter or a small learned encoder.
2. Whether the initial relational store needs revision intervals and temporal indexing from day one, or a narrower append-only fact set.
3. Exact temporal-memory equations, units, timestep and safe parameter envelope (ANA-0.4).
4. Whether hierarchical comparison is included in the first scientific campaign or only after flat integration validates the memory adapter.
5. Exact equal-capacity matching method for flat versus hierarchy.
6. Which first task family best separates temporal association from relational composition without requiring learning.

## 13. Non-claims

This specification does not establish:
- that ANA has been implemented or benchmarked;
- that vector memory is superior to ABERSOE;
- that hierarchy is superior to flat memory;
- that HLG's relational results generalise beyond their tested tasks;
- that any learning mechanism is required or beneficial;
- that adaptive hierarchy, pruning or growth works;
- global numerical stability for arbitrary parameters;
- GPU readiness or production-scale performance.

The next decision must be based on the mathematical audit and the smallest integration spike that can falsify the current interface assumptions.


---

## ANA-0.5 architecture decisions — 2026-12-02

### Neural processor selection

The first concrete neural processor is a small residual multi-layer perceptron (residual MLP), behind the replaceable NeuralProcessor abstraction. It is a conservative, well-understood feed-forward baseline with bounded implementation complexity and deterministic CPU execution. Its hidden width and output width are independent of SOE feature dimension. Initial parameters are fixed and versioned. ANA-0.5 has no training, optimiser, backpropagation or parameter mutation.

GRU/LSTM, GNN, Transformer and neural state-space architectures remain candidate comparators for later controlled studies. Selecting the residual MLP as the first engineering reference does not assert it is the best ANA neural architecture.

### HLG relational reuse

HLG PR #67 merged the GPL-3.0 licence change on 2026-11-30 (merge commit 2e484b162e00ca2d99a9352093c69ddcd136f5f3). HLG repository metadata and root LICENSE confirm GPL-3.0. ANA may reuse/port the leptograph's typed relation, append-only event, schema composition, revision and provenance/lineage semantics. Preserve source notices and record exact upstream source revision for copied implementation. ANA runtime remains C++17 and does not depend on HLG Python tooling.

### Initial implementation surface

The first C++ spike defines relational operations Resolve, Compose, Retrieve, Revise, Trace, Activate and Inspect, plus deterministic residual-MLP execution behind NeuralProcessor. The full orchestrator, SOE adapter hardening, state capture/restore and influence campaigns remain subsequent ANA-0.5 work packages.


---

## Current ANA-0.5 implementation status — 2026-12-02

This status block supersedes earlier forward-looking statements where they conflict with the implementation checkpoint. The initial C++ relational store and frozen residual MLP exist; the SOE adapter, learning-disabled orchestrator, checkpoint/replay core and ablation switches have been implemented. CI-01–CI-09 passed at ANA branch commit `15869919a08a191995b0097ed9e7a492bb3d8f29` (run `46900853301`). This is bounded engineering evidence only.

The first runtime performs read-only relational retrieval and passes retrieval/activation counts as a bounded numeric summary to the MLP. It does not yet provide a semantic embedding of relation content. Checkpoint/replay core exists, but full per-cycle trace coverage and cross-toolchain stable hashing remain open. Full HLG leptograph operator parity is not claimed. ANA-0.6 remains gated on the detailed integration plan.


## ANA-0.5 implementation amendment — 2026-12-02

The first executable runtime is deliberately narrower than the full architecture vision:

1. The orchestrator is learning-disabled and read-only with respect to the relational store. It advances the SOE temporal processor, retrieves typed relations, and supplies the frozen residual MLP with observation features, temporal readout and a bounded relation-count summary. It does not yet encode relation content semantically or create relational facts from neural outputs.
2. Relational query outcomes are explicit: `NoResult`, `Unique`, `Ambiguous`, and `Conflict`. A functional-predicate conflict aborts the cycle and rolls back the temporal step. Downstream neural failures also roll back temporal state.
3. A cycle trace records cycle/observation/source identity, configuration hash, seed, event/observed/processing clocks, relational query and status, retrieved fact IDs, observation features, temporal readout, neural input/output and error text.
4. The typed checkpoint captures SOE config/kernel/state, relational schema/facts/validity/supersession/activation, neural parameter version, last processing time and last cycle trace. Canonical JSON export is fingerprinted with 64-bit FNV-1a. The fingerprint is not cryptographic.
5. Restore currently consumes the typed in-memory checkpoint object. The canonical JSON is exported and retained as an artifact, but a portable JSON parser/import path is not implemented. Cross-process restore and cross-toolchain hash equivalence are deferred.

The bounded ANA-0.5 implementation does not claim full HLG leptograph M0–M2 operator parity, task accuracy, learned adaptation, large-scale throughput or GPU performance.


---

## ANA-0.5 implementation amendment and ANA-0.6 flat-memory freeze — 2026-12-03

The competing flat and hierarchical vector-memory alternatives in the original ANA-0.3 specification remain a historical design exploration. The implemented ANA-0.5 reference selected the **flat vector-valued SOE bank**, and ANA-0.6 retains that choice.

Current implemented temporal state:
- vector state (u\in\mathbb{R}^{D});
- exponential trace matrix (\chi\in\mathbb{R}^{C\times D});
- C channels with distinct exponential parameters within one shared bank;
- input-driven and negative-feedback modes.

These channels are multiple timescales, not multiple hierarchical levels. There is no implemented persistent multi-level vector memory or cross-level coupling. The separate upstream scalar `HierarchicalMIN` API is not the current ANA temporal architecture.

The hierarchical alternative remains a possible later research direction, not an active 0.6 work package. Any future comparison must state its hypothesis, match total trace capacity and compute against flat SOE, test zero-coupling controls and measurable level influence, and satisfy configuration-specific numerical guardrails. Adaptive depth, pruning and growth require separate evidence and approval.

ANA-0.6 develops the C++ experimental infrastructure around the flat baseline. See `research/ANA_0_6_DEVELOPMENT_PLAN.md` and `research/ANA_0_6_SYNTHETIC_TASK_SPEC.md`. The first runtime's bounded relation-count context is not a semantic relation embedding; architecture-condition input contracts must preserve this limitation.
