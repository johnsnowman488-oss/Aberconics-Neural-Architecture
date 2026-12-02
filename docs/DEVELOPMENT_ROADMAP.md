# ANA Development Roadmap

**Snapshot:** 2026-12-02  
**Status:** Active engineering roadmap. Stage claims remain evidence-gated; bounded engineering progression is not blocked by every open research question.

## ANA-0 — Research foundation

- **ANA-0.1 Governance:** research policy, decision register, research register and branch/evidence lineage.
- **ANA-0.2 Upstream audit:** source, branch, provenance and license audit for Aberconics and HLG.
- **ANA-0.3 Architecture specification:** responsibilities, ownership, dimensions, clocks, data flow and competing architecture alternatives.
- **ANA-0.4 Mathematical/numerical foundation:** validated reference equations and bounded operating evidence. Engineering baseline accepted for the tested configurations; unresolved mathematical questions remain explicitly open in the evidence consolidation ledger.
- **ANA-0.5 Integrated architecture foundation:** see [ANA-0.5 implementation plan](../research/ANA_0_5_IMPLEMENTATION_PLAN.md).
- **ANA-0.6 Reproducible experiment harness:** enter only after the ANA-0.5 gate is met; build the runner, task/config schema, seeds and controls, artifacts, metrics, resource accounting and reporting.
- **ANA-E1:** a separate first controlled experiment, requiring a frozen protocol and explicit authorization. ANA-0.6 completion does not automatically authorize E1.

## ANA-0.5 — Integrated architecture foundation

**Objective:** produce a deterministic, inspectable, learning-disabled ANA runtime integrating three first-class subsystems under the hybrid Option C execution model.

- **Relational organisation:** HLG-derived leptograph, reused under the HLG repository's GPL-3.0 license and pinned source revision; preserve typed/directed relations, variable-dimensional composition, context, provenance and revision semantics.
- **Temporal memory:** SOE adapter preserving existing negative-feedback semantics and both memory modes, with state capture/restore and diagnostics.
- **Neural processing:** architecture-independent interface, initially backed by a small deterministic residual MLP; no trainable learning in this stage.
- **Orchestration:** shared execution context coordinates independently owned subsystem state and explicit cycle ordering.
- **Evidence:** component tests, integration tests, observability, matched ablations, resource measurements and nine independent CI campaigns.

Detailed work packages, interfaces, acceptance criteria, CI campaign definitions and the ANA-0.6 entry gate are maintained in [research/ANA_0_5_IMPLEMENTATION_PLAN.md](../research/ANA_0_5_IMPLEMENTATION_PLAN.md).

## ANA-0.6 — Reproducible experiment harness

**Objective:** make ANA experiments repeatable, auditable and comparable.

Deliver:
1. versioned task and configuration schemas;
2. deterministic experiment runner and seed/control management;
3. task fixtures and generators with train/validation/test boundaries where applicable;
4. artifact capture for inputs, outputs, traces, states, configs and build metadata;
5. metrics for task correctness, retrieval, relational composition, retention, determinism and resources;
6. matched-condition comparison and ablation reporting;
7. machine-readable results and human-readable reports;
8. harness repeatability, integrity and failure-recovery CI.

**Entry gate:** ANA-0.5 exit criteria, or explicitly approved non-blocking exceptions, must be satisfied. The integrated runtime must build cleanly, run learning-disabled controlled fixtures, reproduce results under fixed seeds/configuration, restore state, and expose source/provenance and resource records.

**Exit:** the harness reproduces controlled experiments and preserves complete evidence. This does not authorize ANA-E1 or learning.

## ANA-E1 — First controlled experiment

**Status:** NOT_AUTHORISED.

Requires a separately frozen hypothesis, task, baselines, controls, metrics, seeds, compute budget, data-integrity policy, claim boundaries and explicit approval.

## Later architecture and research stages

### ANA-1 — Minimal structured architecture
Establish baseline relational-temporal execution and task-facing capability after the 0.5/0.6 foundations. Preserve flat and hierarchical alternatives where appropriate; do not preselect a scientific winner.

### ANA-2 — Component contribution and architecture comparisons
Compare flat/distributed, recurrent, SOE-conditioned and explicit external-memory alternatives using matched capacity/compute and ablations.

### ANA-3 — Learning necessity and efficiency
Introduce learning in controlled increments; compare frozen/no-learning, selective learning and broader learning.

### ANA-4 — External validation
Select public relational, temporal and long-context tasks only after license, split integrity, contamination, task fit and baseline audits.

### ANA-5 — Hierarchical dynamical-neural architecture
Investigate multiple timescales and cross-level coupling with measured influence, stability checks and matched ablations.

### ANA-6 — Learning and structural adaptation
Investigate prediction, TD-style error, consolidation, pruning and growth separately before combining them.

### ANA-7 — Adaptive architecture and transfer
Investigate adaptive hierarchy, conditional activation, transfer and multimodal inputs when prior evidence supports them.

### ANA-8 — Practical and production comparisons
Compare mature ANA variants with strong conventional systems under controlled and practical conditions.

## Progression and research policy

- Engineering may proceed within the bounded scope recorded in the decision and evidence ledgers; unresolved scientific questions remain visible and are reopened when relevant.
- A failed, valid experiment can complete its question and inform the next decision.
- Never convert implementation success into a universal mathematical, task-accuracy, generalisation or production claim.
- Preserve raw artifacts, failed runs, protocol versions and provenance.
