# ANA Research Register

**Snapshot:** 2026-11-30  
**Register version:** 0.1

| ID | Objective | Current status | Required output | Next decision |
|---|---|---|---|---|
| ANA-0.1 | Establish governance and evidence lineage | IN_PROGRESS | Policy, decision register, branch/evidence registers | Approve operating rules |
| ANA-0.2 | Audit HLG and Aberconics source evidence | IN_PROGRESS | Pinned branch inventory, component reuse and licence status | Select source interfaces |
| ANA-0.3 | Specify architecture responsibilities and interfaces | NOT_STARTED | Architecture specification and alternatives | Freeze minimum interface contract |
| ANA-0.4 | Audit mathematics required by initial implementation | NOT_STARTED | Equation-level audit and tests | Identify safe implementation domain |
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
