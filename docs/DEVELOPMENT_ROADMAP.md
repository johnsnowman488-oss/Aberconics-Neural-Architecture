# ANA Development Roadmap

**Status:** Research plan; stages are conditional on evidence, not guaranteed deliverables.

## ANA-0 — Research foundation

1. **0.1 Governance:** policy, decision register, research register, branch evidence ledger.
2. **0.2 Upstream audit:** branch-aware HLG and Aberconics evidence inventory, component provenance and licence review.
3. **0.3 Architecture specification:** define responsibilities, interfaces and competing hypotheses. Proposed flat and hierarchical vector-memory alternatives are documented in [ANA-0.3](../research/ANA_0_3_ARCHITECTURE_SPECIFICATION.md); no winner is selected.
4. **0.4 Mathematical audit:** verify the actual discrete memory update, parameter domain, finite-step behavior and any coupling bounds required by the first prototype.
5. **0.5 Engineering substrate:** minimal C++ build, tests, diagnostics and pinned upstream integration decision.
6. **0.6 Experiment harness:** deterministic task generator, protocol/config schema, artifact capture and CI.
7. **0.7 E1 freeze:** approve a controlled first experiment only after implementation and measurement are ready.

## ANA-1 — Minimal flat architecture

Establish a minimal execution path joining explicit temporal memory, relational organisation and a neural processing interface. Begin with known structured inputs and a deterministic, learning-disabled reference. Use flat vector memory for the first integration spike while preserving a matched hierarchical alternative for later testing. Do not assume either arrangement is scientifically superior.

Candidate tests: temporal association, interruption/recovery, retrieval, multi-hop composition, fact revision and provenance.

## ANA-2 — Component contribution and architecture comparisons

Compare flat/distributed, recurrent, SOE-conditioned and explicit external-memory alternatives. Use ablations to test whether each component changes the outcome it is intended to influence.

## ANA-3 — Learning necessity and efficiency

Introduce learning in controlled increments. Compare frozen/no-learning execution, selective learning and broader learning. Measure the additional capability and computational cost attributable to each mechanism.

## ANA-4 — External validation

Evaluate on selected public relational, temporal and long-context tasks after checking licence, split integrity, contamination risk, task fit and baseline availability.

## ANA-5 — Hierarchical dynamical-neural architecture

Introduce multiple timescales and explicit cross-level coupling. Require measurable upper/lower-level influence, stability checks and ablation evidence before accepting hierarchy claims.

## ANA-6 — Learning and structural adaptation

Investigate predictive learning, TD-style error, consolidation, pruning and growth separately before testing combinations. Distinguish parameter learning from structural adaptation.

## ANA-7 — Adaptive architecture and transfer

Investigate adaptive hierarchy depth, conditional activation, cross-domain transfer and multimodal inputs only when earlier evidence justifies them.

## ANA-8 — Practical and production comparisons

Compare mature ANA variants against strong conventional systems under both controlled and practical operating conditions.

## Progression rule

A stage advances when its predeclared objective is answered well enough to make a decision. A failed hypothesis can still complete a stage if the failure is valid and informs the next design. Do not require every proposed mechanism to succeed.
