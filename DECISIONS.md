# ANA Decision Register

Decisions are append-only records. A superseding decision links to the earlier entry; do not silently rewrite historical decisions.

## D-0001 — Establish research-first foundation

- **Date:** 2026-11-30
- **Status:** Accepted for ANA-0
- **Decision:** Start with a dedicated research foundation branch and explicit governance before architecture implementation.
- **Rationale:** ANA depends on evidence from multiple independently evolving repositories and must distinguish implementation readiness from scientific validation.
- **Consequences:** Research policies, branch evidence, component provenance, mathematical audit, and claim boundaries are first-class repository artifacts.
- **Alternatives considered:** Begin directly with a neural implementation; rejected because component contracts and evidence status are not yet established.

## D-0002 — Treat unmerged HLG work as independent evidence

- **Date:** 2026-11-30
- **Status:** Accepted
- **Decision:** HLG branches and stacked PRs remain independent research sources until their exact dependencies, evidence, and integration status are audited. ANA will not treat them as part of HLG `main`.
- **Rationale:** HLG contains active, stacked and unmerged workstreams. Branch-level findings may be useful without being integrated or universally validated.
- **Consequences:** Record branch commit SHA, PR number, base branch, status, and claim boundary in the branch evidence ledger. Never cite a branch result as a main-branch capability.
- **Alternatives considered:** Use HLG main only; rejected because this would omit important independent research. Treat all HLG branches as available implementation; rejected because it would collapse independent evidence and dependency boundaries.

## D-0003 — Reuse Aberconics through pinned interfaces, not assumed source imports

- **Date:** 2026-11-30
- **Status:** Provisional
- **Decision:** Prefer an adapter or pinned dependency on the existing Aberconics C++ substrate over reimplementing SOE/GFE functionality. No dependency is accepted until API, build, tests, licence, and branch status are verified.
- **Rationale:** The upstream framework already contains GFE, ABERSOE, hierarchical MIN, C ABI and test infrastructure.
- **Consequences:** ANA must record the exact source revision and compatibility contract. Existing C++17 configuration is the initial compatibility baseline; C++20 is not imposed without a demonstrated need.
- **Alternatives considered:** Duplicate a new SOE engine inside ANA; rejected as premature duplication.

## D-0004 — Separate capability claims

- **Date:** 2026-11-30
- **Status:** Accepted
- **Decision:** Evaluate observed-state retrieval, structured reasoning, learning, prediction and generalisation as separate outcomes.
- **Rationale:** HLG's cross-generation evidence demonstrates that high observed-state/query accuracy can coexist with weak learned forecasting.
- **Consequences:** ANA experiments must report capability-specific metrics and cannot infer learning from retrieval accuracy.


## D-0005 — Prefer vector-valued digital memory as the first memory candidate

- **Date:** 2026-11-30
- **Status:** Accepted as a candidate, not as a final dependency selection
- **Decision:** Evaluate Aberconics `gfe::digital` first for ANA's vector-valued per-feature memory primitive. Retain GFE/ABERSOE as a comparator/specialised dynamical substrate.
- **Rationale:** The current Aberconics main branch has vector-valued `chi[channel, feature]` state and C++/C ABI step/sequence functions. ABERSOE's memory feedback is scalar-pooled and injected at one selected state coordinate.
- **Consequences:** ANA-0.5 must test the vector memory interface before pinning it. Do not assume it provides learning, relation storage or a persistent N-level hierarchy.

## D-0006 — Persistent scalar hierarchy is available in Aberconics main

- **Date:** 2026-11-30
- **Status:** Accepted
- **Decision:** Treat the persistent `HierarchicalMIN` C ABI as an existing upstream baseline. Do not treat PR #11's open state as meaning the implementation is absent from main.
- **Rationale:** Current main and the HLG H1 pinned revision contain the opaque-handle API; the open PR's remaining delta is documentation against an older base.
- **Consequences:** Audit its scalar-chain, fixed-timestep, top-down modulation and checkpoint/restore boundaries before reuse. Do not confuse it with the vector-valued digital memory API.

## D-0007 — HLG source code is not cleared for reuse

- **Date:** 2026-11-30
- **Status:** Accepted
- **Decision:** Do not copy or vendor HLG source code into ANA unless a licence or explicit reuse permission is obtained.
- **Rationale:** HLG repository metadata reports no licence and the inspected root tree contains no LICENSE/COPYING file.
- **Consequences:** HLG research findings may inform independently authored ANA designs with attribution. HLG branch code remains outside ANA's dependency graph.

## D-0008 — No GPU backend is currently available in Aberconics main

- **Date:** 2026-11-30
- **Status:** Accepted
- **Decision:** Treat the current upstream compute path as CPU-reference only until an implemented backend is verified.
- **Rationale:** CPU BLAS, CUDA, HIP and SYCL are declared but reported as scaffolded/unimplemented by the backend selector.
- **Consequences:** ANA scaling projections must use measured CPU performance. Do not forecast GPU speedups from enum names or planned backends.


## D-0009 — Preserve flat and hierarchical vector-memory alternatives

- **Date:** 2026-11-30
- **Status:** Accepted for specification; architecture selection deferred
- **Decision:** Specify both a flat vector-memory architecture and a hierarchical vector-memory architecture under the same component interfaces, state contracts and evaluation rules. Use flat memory as the first integration spike, not as a declaration of scientific superiority.
- **Rationale:** The flat design isolates the vector-valued memory adapter and offers the lowest-complexity starting point. Hierarchy may provide useful timescale/role separation but adds coupling, compute and stability obligations. Upstream evidence does not establish a universal hierarchy advantage.
- **Consequences:** Keep the alternatives comparable under matched information access, total memory capacity and compute accounting. A scalar ABERSOE path remains a distinct comparator, not a dimension-matched vector architecture.

## D-0010 — Keep neural learning and adaptive structure out of the first baseline

- **Date:** 2026-11-30
- **Status:** Accepted for initial prototype planning
- **Decision:** The first reference path is deterministic and learning-disabled. Do not introduce HJB, TD error, predictive coding, consolidation, pruning/growth or adaptive hierarchy until separate evidence shows that each mechanism is needed.
- **Rationale:** ANA must distinguish observed-state retrieval and structured composition from acquisition, prediction and generalisation. Combining mechanisms too early would obscure causal attribution and increase computational demand.
- **Consequences:** The first experiment, if later authorised, measures structured execution without claiming learned capability. Learning and structural adaptation require separate protocols and ablations.


## D-0011 — Preserve temporal-memory semantics and constrain kernel parameters

- **Date:** 2026-11-30
- **Status:** Accepted architectural constraints; numerical envelope remains provisional/open
- **Decision:** Preserve the established Aberconics input-driven and negative-feedback temporal-memory modes, including their update ordering. Enforce non-negative kernel weights and strictly positive decay rates at the parameter boundary. Neural representations may remain signed, but neural transformations may not bypass the constrained kernel-parameter interface. Hold total kernel gain fixed for primary channel/timescale comparisons; test gain variation separately. Begin hierarchy work with bounded additive vector coupling and common pre-step snapshots.
- **Rationale:** This preserves continuity with the established memory behaviour while preventing neural parameter transformations from violating the intended positive-kernel boundary. Separating total gain from channel distribution keeps comparisons interpretable. Bounded vector coupling allows hierarchy to be tested without importing unverified dynamic kernel modulation.
- **Consequences:** The complete operating envelope must still derive and test timestep, decay, gain, state/trace and coupling limits. Positive weights and decay rates do not by themselves guarantee coupled-system stability. Numerical values remain open until the reference simulation-time horizon and actual discrete update have been verified.
- **Detailed record:** `research/ANA_0_4_NUMERICAL_DECISION_LEDGER.md`.
- **Alternatives considered:** Restrict all neural activations to non-negative values; rejected because kernel positivity is a parameter/impulse-response constraint, not a restriction on all signals. Allow unconstrained neural writes to kernel arrays; rejected because it can violate invariants. Change the established memory update into a hybrid; rejected because it would break behavioural continuity.


## D-0012 — Adopt a provisional five-timescale reference horizon

- **Date:** 2026-11-30
- **Status:** Provisional numerical convention; absolute task-time scale remains open
- **Decision:** Define the reference memory-trace observation horizon as \(T_{ref}=5/\gamma_{min}=5\tau_{slow}\). For an isolated unforced exponential trace this corresponds to residual amplitude \(e^{-5}\approx0.0067379\). Treat this as an observation convention, not a guarantee of task-relevant information retention or erasure. Keep the state-leak timescale \(1/\lambda\) separate. Use \(h\gamma_{max}\leq0.1\) only as a conservative initial timestep candidate for numerical refinement, not as a proven coupled-system stability bound.
- **Rationale:** A five-e-fold horizon provides a transparent, reproducible reference for observing slow-channel decay while making the fastest/slowest rate ratio and resulting computational demand explicit.
- **Consequences:** The convention fixes the relationship between horizon and slowest decay rate, but the absolute simulation-time duration, physical units (if any), final decay-rate range and timestep margin remain open until task cadence, source equations and numerical refinement tests justify them. Record \(N_{ref}=\lceil T_{ref}/h\rceil\); under the candidate timestep cap, \(N_{ref}\) scales approximately as \(50\gamma_{max}/\gamma_{min}\).
- **Detailed record:** research/ANA_0_4_NUMERICAL_DECISION_LEDGER.md, section A04-D07.
- **Alternatives considered:** Define \(\gamma_{min}=1/T_{ref}\), which leaves one e-fold (about 36.8% residual) at the nominal horizon; rejected for the reference observation convention because five e-folds gives a clearer near-decay endpoint. Selecting absolute seconds or a task-independent numerical rate now was rejected because no reference task cadence has yet been frozen.


## D-0013 — Prioritise negative-feedback memory and correct SOE fitting evidence

- Date: 2026-12-02
- Status: Accepted for the remaining ANA-0.4 investigation
- Decision: Focus the next numerical campaign on the established negative-feedback memory mode. Retain its update order, non-negative kernel weights and positive decay rates. Correct the SOE fitting path so all reported reconstruction errors are computed from the returned post-pruning parameters, with a separate held-out lag grid. Extend stability diagnostics to timestep refinement, multiple levels, non-normal coupling and deterministic time-varying coupling.
- Rationale: The negative-feedback continuous-time subsystem has a valid strict Lyapunov proof for positive parameters, while the actual discrete and coupled system still requires independent verification. The upstream GFE fitter's pre-pruning reconstruction does not necessarily match its returned parameter set. Negative-feedback prioritisation reduces scope while addressing demonstrated mathematical and fitting gaps.
- Consequences: The new work remains exploratory until raw CI artifacts are inspected and a task-relevant target-kernel family and validation protocol are frozen. No universal stability or fit-error guarantee is inferred. ANA-0.5 entry will be reassessed only after these results and remaining M-001/M-006/task-scale issues are reviewed.
- Alternatives considered: Continue broad input-driven/negative-feedback parity sweeps; rejected for now because the latest evidence identified a specific input-driven reciprocal instability and the user selected negative-feedback as the priority. Treat finite synthetic SOE fit error as a general guarantee; rejected because no target-family approximation theorem exists.


## D-0014 — Freeze ANA-0.6 around flat SOE and controlled C++ experiments

- **Date:** 2026-12-03
- **Status:** Accepted for ANA-0.6 planning; implementation remains subject to design review.
- **Decision:** Keep the ANA-0.5 flat vector-valued SOE bank as the only temporal-memory architecture in ANA-0.6. Its multiple exponential channels remain timescales within one bank, not hierarchical levels. Do not introduce multiple coupled banks, hierarchical vector memory, adaptive depth, pruning or growth in this stage.
- **Decision:** Define ANA-0.6 as an experimental-infrastructure stage: embedded C++ runner, shared task/world/dataset contracts, deterministic synthetic generators, independent ground truth, named architecture conditions, common evaluator, per-example evidence, portable artifact import/replay, resource campaigns and CI-10–CI-16.
- **Decision:** Begin with four synthetic task families built on one shared world model: relational composition/retrieval; temporal validity/event ordering; revision/supersession/provenance/conflict; and combined temporal-relational multi-hop reasoning. Build and validate them in that order.
- **Decision:** Keep generation, ground truth, ANA execution and evaluation independent. Use matched worlds, explicit information-access policies, world-separated partitions, opaque identifiers and hidden answer/witness data.
- **Decision:** Keep C++17/CMake/CPU-first and do not require Python for generation, conversion, execution, evaluation or orchestration.
- **Rationale:** ANA-0.5 establishes a bounded deterministic baseline, but task-level capability and component contribution have not yet been established. Introducing hierarchy or learning while building the experimental substrate would confound attribution and expand the validation surface.
- **Consequences:** The detailed proposed work packages, interfaces, acceptance criteria, implementation order, CI campaigns and entry/exit gates are in `research/ANA_0_6_DEVELOPMENT_PLAN.md`; task-family semantics are in `research/ANA_0_6_SYNTHETIC_TASK_SPEC.md`. ANA-0.6 is in design review, not implementation. ANA-E1, learning-enabled work and hierarchy experiments remain separately gated.
- **Alternatives considered:** Implement hierarchy and adaptive mechanisms concurrently; deferred until a controlled flat baseline and task evidence justify them. Start with unrelated task-specific datasets; rejected in favour of one shared world/evidence contract and matched-world generation. Use a separate experiment-controller process immediately; deferred in favour of an embedded runner with stable interfaces that permit process separation later.


## D-0015 — Resolve ANA-0.6 design and begin WP-09

- **Date:** 2026-12-03
- **Status:** Accepted for implementation on PR #8.
- **Decision:** Adopt the canonical world/evidence model, five-state answer semantics, world-level 32/16/16 initial partition, SHA-256 plus versioned JSON/JSONL artifact policy, split CI/scheduled resource campaigns, C++ generators plus JSON fixtures, and separate runtime/evaluator artifact streams recorded in `research/ANA_0_6_DESIGN_DECISIONS.md`.
- **Decision:** Use only the semantic-aware neural pathway in ANA-0.6. Neural-enabled conditions receive the declared numerical observation/temporal input together with the typed semantic relation sidecar and deterministic fixed semantic projection merged through PR #9 (merge commit `41c77fd3922aaf107fb2ce2f4fc8f6809c7f7a8d`). Do not add a count-only neural variant or count-only comparison. The numeric feature vector remains the same; the semantic sidecar/projection is available to the processor. Weights remain fixed and the relational Store remains authoritative.
- **Decision:** Begin WP-09 on PR #8 with the embedded C++17 runner skeleton. Implement runner lifecycle, strict config validation, injected task/architecture/evaluator interfaces, run metadata, append-safe artifacts and explicit failure/incomplete-run handling before task-specific WP-10 work.
- **Rationale:** PR #9 is merged and its semantic-aware path is now the accepted neural baseline. Duplicating a count-only neural variant would add an unnecessary comparison and split the 0.6 implementation effort without serving the agreed research question. The resolved contracts provide sufficient design clarity to begin infrastructure implementation.
- **Consequences:** ANA-0.6 is in implementation (WP-09 first increment), not merely design review. This does not authorise ANA-E1, neural training, hierarchy, adaptive structure or external benchmark campaigns. Resource guardrails and E1 sample size remain provisional/deferred as specified in the design-decision record.


## D-0016 — Preserve the ANA developmental progression without expanding ANA-0.6

- **Date:** 2026-12-03
- **Status:** Accepted for roadmap planning; later implementation remains entry-gated.
- **Decision:** Keep ANA-0.6 strictly bounded to the flat-SOE, semantic-aware, fixed-neural-parameter, learning-disabled experimental foundation: runner, task/world/evidence contracts, deterministic synthetic generators, independent ground truth/evaluation, matched conditions, portable artifacts/replay, resource campaigns and CI-10–CI-16.
- **Decision:** Plan ANA-0.7 as Developmental Experience and Selective Learning. Its intended work includes query-conditioned SOE historical-tail retrieval, HLG selected neural evidence and SOE-tail/context/trajectory integration, a prequential experience lifecycle, selective online learning, independently versioned developmental checkpoints, sequential synthetic curriculum and resource/retention governance.
- **Decision:** Plan ANA-0.8 as External Data, Transfer and Generalisation, entered only after ANA-0.7 demonstrates reproducible cumulative retention/reuse and each external dataset passes licence, provenance, task-fit, split, contamination, baseline and resource review.
- **Invariant:** For each task, first establish the strongest valid learning-disabled SOE/HLG result. A task is both an evaluation and a potential cumulative experience; solving without retaining/reusing experience is not evidence of developmental learning. Predictions are recorded before feedback, evaluator-only truth remains isolated, and learning updates occur only under an explicit permitted-feedback policy.
- **Storage responsibility:** Do not create a duplicate general-purpose Experience Vault. SOE owns temporal retention and selected historical tails; HLG organises selected evidence, context and trajectories; neural parameters retain learned adaptations. Exact historical observations are retained only through explicitly bounded snapshots/tails, not assumed recoverable from compressed SOE state.
- **Versioning:** Architecture revisions and developmental state/checkpoint lineage are independently identifiable. A new architecture must not silently overwrite established learner state; migration/forking preserves the original checkpoint.
- **Rationale:** ANA must become a cumulative learner without confusing structured execution with learning, discarding earlier experience during architectural development, or allowing retention/training costs to grow without measurement.
- **Consequences:** The ANA-0.6 boundaries and exit gate remain unchanged. ANA-0.7 requires 0.6 exit plus a separately approved learning/retention protocol; ANA-0.8 requires 0.7 cumulative-retention evidence and dataset-specific adoption review. This decision does not authorise ANA-E1, neural training or external benchmark campaigns.
- **Alternatives considered:** Add online learning and external data directly to 0.6; rejected because it would confound validation of the experiment infrastructure. Add a separate general-purpose experience store; rejected because it duplicates SOE temporal retention and HLG contextual organisation. Restart the learner after architecture changes; rejected because it discards developmental continuity.


## D-0017 — Stage ANA-0.7 experience work by dependency, not WP number

- **Date:** 2026-12-04
- **Status:** Accepted for ANA-0.7 roadmap/design sequencing only; runtime implementation remains entry-gated.
- **Decision:** Use the staged dependency order **WP-18A core experience contract → WP-16 SOE historical retrieval → WP-17 HLG evidence/context integration → WP-18B complete experience association/commit**. WP-18 is split into foundational contract and final integration; work-package numbers remain unchanged.
- **Rationale:** WP-18A must establish encounter identity, task identity, prediction-before-feedback ordering, learner/audit separation, provenance and immutable lifecycle events before SOE and HLG references can be specified. WP-16 and WP-17 then define their own exact reference/payload and retention/lineage semantics. WP-18B can integrate those references without inventing their contracts or duplicating their payloads.
- **Evidence basis:** ANA-0.7 experience-preservation policy; current ANA-0.6 task, experiment, protocol, portable-artifact, temporal snapshot and checkpoint interfaces; HLG main design-source review pinned at 2e484b162e00ca2d99a9352093c69ddcd136f5f3 and recorded in the branch evidence ledger.
- **Consequences:** The WP-18A, WP-16 and WP-17 documents are design drafts. This decision does not approve the proposed ANA-0.7 policy, authorise runtime implementation, alter ANA-0.6, enable neural learning, or promote scientific claims. Explicit ANA-0.7 entry approval and a frozen protocol remain required.
- **Alternatives considered:** Implement all of WP-18 before WP-16/17; rejected because it would either prematurely freeze SOE/HLG payload formats or require a second incompatible integration pass. Strictly follow numerical WP order as implementation dependency; rejected because package numbering is not the actual reference dependency graph.


## D-0018 — Authorise staged ANA-0.7 engineering work on PR #13

- **Date:** 2026-12-04
- **Status:** Accepted for scoped engineering implementation under PR #13.
- **Decision:** Continue the agreed sequence on the existing `ana-0.7/wp-18a-core-experience-contract` branch and PR #13 until the staged exit gate. Start with WP-18A, then WP-16, WP-17 and WP-18B. Freeze and satisfy a stage-specific engineering protocol before moving to the next stage.
- **Authority:** User instruction to use the same branch and PR for implementation through the exit gate and to proceed with the agreed sequence.
- **Guardrails:** Preserve ANA-0.6 as the unchanged learning-disabled control. This scoped authorisation does not approve neural learning, optimizer updates, developmental checkpoint activation, confirmatory scientific campaigns, external dataset adoption or claim promotion. The broader ANA-0.7 experience/checkpoint policy remains proposed outside the explicitly authorised engineering scope. WP-18A feedback defaults to disabled unless an independently authorised protocol permits it.
- **Protocol:** `research/ANA_0_7_WP_18A_IMPLEMENTATION_PROTOCOL.md` (ANA-07-WP18A-ENG-01, frozen for WP-18A engineering).
- **Exit:** Each stage must pass its declared implementation acceptance tests, preserve earlier-stage tests and update the evidence ledger before the next stage begins.


## D-0019 — Close WP-16 with bounded limitations and open WP-17 on a stacked PR

- **Date:** 2026-12-07
- **Status:** Accepted for scoped ANA-0.7 engineering.
- **Decision:** Close the WP-16 engineering exit gate with the three limitations documented in `research/ANA_0_7_WP_16_EXIT_REVIEW.md`: operation-local peak RSS is unmeasured; access-class correctness depends on trusted host-side world/manifest validation; journal concurrency is serialized single-writer with stale-writer rejection and no multi-writer merge/fork/recovery.
- **Decision:** Begin WP-17 under frozen protocol `research/ANA_0_7_WP_17_IMPLEMENTATION_PROTOCOL.md` on a new stacked branch/PR whose base is the WP-18A/WP-16 parent branch. Keep PR #13 intact as the parent dependency; do not retarget this continuation directly to main.
- **Authority:** User instruction on 2026-12-07 explicitly accepted the three limitations, requested WP-16 exit closure, and authorised beginning WP-17 on a new PR.
- **Evidence:** WP-16 tested commit `874a6342e1326cde1ba2b9bdb4ed13fc98247559`, CI run 47374613887, 30/30 CTest; current parent PR #13 head at branch creation `3ffd8ae8108a3cb54a3e231b633e9c8f1314930c`.
- **Guardrails:** The WP-16 limitations must remain visible and must not be represented as solved. WP-17 uses ANA-owned C++17 contracts and HLG main as a pinned design source only; no HLG Python runtime or source code is imported. Preserve ANA-0.6, learning-disabled behaviour and all prior tests. No neural learning, optimiser update, developmental checkpoint activation, external dataset adoption or scientific claim promotion is authorised.
- **Sequence:** WP-17A evidence/assertion/revision graph; WP-17B context/trajectory assembly and lineage; only after both pass may WP-18B begin.


## D-0021 — Accept scoped WP-21 readiness and authorise bounded WP-19B prototype

- **Date:** 2026-12-10
- **Status:** Accepted for scoped ANA-0.7 prototype implementation.
- **Authority:** The user explicitly accepted a prototype that permits actual bounded parameter updates on an isolated experimental checkpoint, separate from the validated ANA-0.6 baseline, and instructed execution of the WP-21 → WP-19A → WP-19B sequence.
- **Decision:** Accept WP-21 v0.3 as **SCOPED PROTOTYPE READINESS**. The existing curriculum manifest, world-level split binding, F1-F4 generator/oracle regression baseline, learning-disabled controls, WP-18A/WP-18B lifecycle fixtures and accepted WP-20 checkpoint implementation are sufficient to begin the first bounded learning prototype. Broader adversarial leakage tests, blinded structural holdout, joined full-curriculum experience campaign, durable historical projection enumeration and production resource budgets are deferred until confirmatory or broader claims are pursued.
- **Decision:** Accept WP-19A v0.3 as the learning-entry contract for WP-19B v0.1. It retains v0.2 source-axis, feedback-order, split, duplicate, conflict, provenance and fail-closed rules, while allowing the initial prototype to capture verified live WP-18 projections in-process and to implement the task-prediction adapter as the trainable readout itself.
- **Decision:** Authorise WP-19B v0.1 to implement one deterministic, bounded batch update to a trainable task-output readout over the existing ANA neural representation. The base ANA-0.6 representation processor remains fixed. Updates occur only in an immutable experimental child checkpoint/fork with exact parent lineage, verified restore and rollback. No production activation is authorised.
- **Prototype limits:** Development-only training; maximum 8 examples; one epoch; one stateless-SGD update step; learning rate 0.001; gradient L2 norm cap 1.0; parameter-delta L2 norm cap 0.001; one candidate configuration; at most one frozen Validation pass; HeldOut remains sealed. The exact limits are frozen in research/ANA_0_7_WP_19B_PROTOTYPE_PROTOCOL.md.
- **Guardrails:** Preserve ANA-0.6 parameter bytes/version and independent run path. Prediction must be committed before authorised feedback. Evaluator-only truth, hidden witnesses, split labels, generator internals and future observations must never enter learner inputs. No silent per-task mutation, hyperparameter search, external data adoption, candidate activation, confirmatory execution or scientific claim promotion.
- **Evidence:** WP-21 exact-head full regression run [48555981817](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48555981817): C++17 Release build, CTest 39/39 and all 11/11 applicable PR workflows passed; artifact [16409268891](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48555981817/artifacts/16409268891). WP-21 scoped exit review: research/ANA_0_7_WP_21_EXIT_REVIEW.md.
- **Branch/PR:** Continue on ana-0.7/wp-21-curriculum-readiness, draft PR #18, based on merged WP-20 mainline. Do not merge until WP-19B v0.1 implementation acceptance and exact-head full CI pass.
- **Claim boundary:** This authorises an exploratory/diagnostic learning prototype only. It does not establish learning benefit, retention, forgetting, transfer, generalisation, architecture superiority or production readiness. ANA-0.6 remains frozen and learning-disabled.


## D-0022 — Define WP-22 as the controlled learning/experience comparison stage

- **Date:** 2026-12-10
- **Status:** Accepted for WP-22 planning and protocol drafting only. Execution remains separately gated.
- **Authority:** The user directed that the next investigation compare learning-disabled and learning-enabled behaviour and examine the contribution of the surrounding experience systems, including SOE and HLG.
- **Decision:** WP-22 will combine its existing resource/retention-governance responsibility with a controlled comparison of (a) no-parameter-update conditions and (b) an explicitly authorised learning-enabled condition. The no-learning condition may still record and retrieve experience; it must not be conflated with a no-experience/no-retrieval ablation.
- **Factors:** The frozen WP-22 protocol must distinguish parameter-update mode, SOE historical retrieval and HLG evidence/context access. Use a factorial design where technically valid and resource-feasible, otherwise a predeclared staged ablation that makes unidentified effects explicit. Reuse the WP-21 curriculum dimensions for acquisition, interleaving, delayed revisit, correction/revision, composition/structural transfer and post-sequence retention/forgetting.
- **Comparability:** Matched conditions must preserve task/world/evidence identity, permitted inputs, encounter/feedback order, evaluation and resource accounting. Report task correctness, witness/provenance, abstention, retrieval, retention/forgetting, correction, transfer and cost as distinct outcomes.
- **Dependencies:** WP-19B v0.1 implementation acceptance is required before WP-22 experimental entry. The current WP-19B authorisation under D-0021 is limited to its one bounded Development-only batch update and isolated readout candidate; it does not authorise WP-22 execution or repeated updates.
- **Guardrails:** Preserve ANA-0.6 unchanged. No candidate activation, HeldOut training, external data adoption or confirmatory execution follows from this planning decision. WP-22 requires its own frozen protocol and separate explicit execution authorisation.
- **Plan:** research/ANA_0_7_WP_22_CONTROLLED_COMPARISON_PLAN.md is a planning outline only, not a frozen execution protocol.
