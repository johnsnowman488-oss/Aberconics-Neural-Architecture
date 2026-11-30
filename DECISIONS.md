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
