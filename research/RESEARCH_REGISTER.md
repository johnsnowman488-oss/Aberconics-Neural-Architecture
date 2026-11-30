# ANA Research Register

**Snapshot:** 2026-11-30  
**Register version:** 0.1

| ID | Objective | Current status | Required output | Next decision |
|---|---|---|---|---|
| ANA-0.1 | Establish governance and evidence lineage | IN_PROGRESS | Policy, decision register, branch/evidence registers | Approve operating rules |
| ANA-0.2 | Audit HLG and Aberconics source evidence | COMPLETE | Detailed audit, pinned branch inventory, component reuse and licence status | Proceed to architecture contracts |
| ANA-0.3 | Specify architecture responsibilities and interfaces | NEXT | Architecture specification and competing alternatives | Freeze minimum interface contract |
| ANA-0.4 | Audit mathematics required by initial implementation | PLANNED | Equation-level audit and tests | Identify safe implementation domain |
| ANA-0.5 | Establish minimal C++ engineering substrate | NOT_STARTED | Build, tests, diagnostics, pinned integration | Authorise prototype |
| ANA-0.6 | Establish reproducible experiment harness | NOT_STARTED | Task/config schema, runner, artifacts, metrics | Authorise E1 protocol |
| ANA-E1 | Evaluate structured execution and capability boundaries | NOT_AUTHORISED | Frozen experiment and report | Decide whether to introduce learning |

## Open research questions

1. Which SOE/GFE operations are needed by the first ANA task, and which can be consumed through stable upstream interfaces?
2. What HLG relational representation and operations are mature enough to define an adapter contract?
3. Which HLG branch results are diagnostic, exploratory or confirmatory, and what dependencies do they rely on?
4. What is the minimum neural capability required for raw/noisy observation encoding, distinct from structured execution?
5. Which mathematical properties are essential for the first flat prototype, and under what parameter assumptions?
6. What are the simplest controlled tasks that separate retrieval, reasoning, learning and prediction?
7. What is the fair compute accounting unit for each task family?

## Entry requirements for a new experiment

Create a unique ID, state the question and claim boundary, cite motivating evidence, identify parent objective, name the owner/branch, and define whether the work is exploratory or confirmatory. Confirmatory work additionally requires a frozen protocol.


## ANA-0.2 completion record — 2026-11-30

- Detailed source/evidence review: `research/ANA_0_2_UPSTREAM_AUDIT.md`.
- Updated branch lineage and licence status: `research/BRANCH_EVIDENCE_LEDGER.md`.
- Updated component disposition: `research/COMPONENT_REUSE_LEDGER.md`.
- Decision: evaluate Aberconics `gfe::digital` vector-valued memory first; retain ABERSOE and persistent Hierarchical MIN as distinct comparators/specialised candidates.
- Decision: HLG code is not reusable absent a licence/permission; its evidence and design lessons remain attributable research inputs.
- No upstream code was imported, no source dependency pinned, and no performance benchmark executed.
- ANA-0.3 is now the next active objective.
