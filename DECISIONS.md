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
