# Aberconics Neural Architecture (ANA)

ANA is a C++-native research programme combining neural processing, explicit temporal-dynamical memory and structured relational organisation. Its central research question is whether an explicit, grounded substrate can perform useful relational and temporal work while reducing what must be learned or repeatedly recomputed by a neural system.

## Current state

**ANA-0.5 is merged to `main` and complete within its bounded engineering scope.** The validated runtime is deterministic, CPU-first, C++17 and learning-disabled. It combines:

- one **flat vector-valued SOE temporal-memory bank** (state vector (u\in\mathbb{R}^{D}), trace matrix (\chi\in\mathbb{R}^{C\times D})); both input-driven and negative-feedback modes are retained;
- an ANA-owned typed relational store implementing a bounded, HLG-derived subset of relation, composition, provenance, revision and temporal-validity semantics;
- a replaceable, fixed-parameter residual-MLP processor;
- a read-only learning-disabled orchestrator, bounded relation-count context, state snapshots, canonical JSON export, deterministic replay and component-influence diagnostics.

The SOE channels are multiple exponential timescales within one flat memory bank. They are **not hierarchical levels**. A persistent hierarchical vector-memory architecture is not implemented or integrated. Hierarchy, adaptive depth, pruning and growth remain deferred research options.

ANA-0.5 passed CI-01–CI-09 and was merged to `main` at [`70723a5`](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/commit/70723a5332eae4efc3470365c16982237c5469cf). These results establish bounded engineering contracts, not task accuracy, learning, prediction, generalisation or architecture superiority.

**ANA-0.6 WP-09 is complete; WP-10-A shared typed world records and validation are implemented and CI-validated on PR #8. WP-10-B task/evidence/ground-truth separation is next.** Its purpose is to build a reproducible C++ experimental environment: task and dataset contracts, deterministic synthetic worlds, architecture-condition configuration, an embedded experiment runner, common evaluation, per-example evidence, artifact capture/replay and resource-scaling campaigns. The flat SOE baseline remains fixed throughout this stage.

## Current priorities

1. Implement the WP-09 embedded experiment runner and its lifecycle/artifact contracts.
2. Implement shared WP-10 world/task contracts and deterministic generators.
3. Validate the independent WP-12 ground-truth engine before architecture comparisons.
4. Add named conditions, portable artifacts, resource campaigns and CI-10–CI-16.
5. Seek separate approval for any confirmatory ANA-E1 campaign; 0.6 completion does not automatically authorise it.

## Research principles

- A successful build or CI run is implementation evidence, not scientific validation.
- Retrieval, structured reasoning, temporal association, learning, prediction and generalisation are distinct capabilities.
- Keep the task generator, ground-truth engine, architecture under test and evaluator independent.
- Compare architectures on matched worlds, evidence, queries, seeds, splits and resource budgets.
- Preserve negative, superseded and inconclusive results.
- Pin reused source revisions and record provenance, licence and validation status.
- Prefer the smallest experiment that resolves the current research question.
- ANA runtime, experiment generation, evaluation and orchestration remain C++-native; Python is not a required execution dependency.

## Repository guide

- [Research governance](AGENTS.md)
- [Decision register](DECISIONS.md)
- [Development roadmap](docs/DEVELOPMENT_ROADMAP.md)
- [ANA-0.3 architecture specification](research/ANA_0_3_ARCHITECTURE_SPECIFICATION.md)
- [ANA-0.5 integration plan and evidence](research/ANA_0_5_INTEGRATION_PLAN.md)
- [ANA-0.6 accepted design decisions](research/ANA_0_6_DESIGN_DECISIONS.md)
- [ANA-0.6 shared world model contracts (WP-10-A)](research/ANA_0_6_WORLD_MODEL_CONTRACTS.md)
- [ANA-0.6 development plan and acceptance ledger](research/ANA_0_6_DEVELOPMENT_PLAN.md)
- [ANA-0.6 synthetic task specification](research/ANA_0_6_SYNTHETIC_TASK_SPEC.md)
- [Research register](research/RESEARCH_REGISTER.md)
- [Branch evidence ledger](research/BRANCH_EVIDENCE_LEDGER.md)
- [Component reuse ledger](research/COMPONENT_REUSE_LEDGER.md)
- [Dataset and baseline registry](research/DATASET_BASELINE_REGISTRY.md)
- [Experiment protocol template](research/EXPERIMENT_PROTOCOL_TEMPLATE.md)
- [Mathematical audit](research/MATHEMATICAL_AUDIT.md)
- [Claim ledger](research/CLAIM_LEDGER.md)

## Stage status

| Stage | Status | Boundary |
|---|---|---|
| ANA-0.1–0.4 | Completed/reconciled | Research foundation, upstream audit, architecture specification and bounded numerical investigation; open mathematical questions remain recorded |
| ANA-0.5 | **Complete and merged** | Bounded flat SOE + relational + frozen neural runtime; CI-01–CI-09 passed |
| ANA-0.6 | **WP-10-A accepted; WP-10-B next** | Shared world model build, tests, sanitizers and package checks passed; no E1 authorisation |
| ANA-E1 | Not authorised | Requires a separately frozen experiment protocol and explicit approval |
| Hierarchical vector SOE | Deferred | No hierarchy implementation is part of current baseline |

## Upstream research sources

- [Aberconics Framework](https://github.com/johnsnowman488-oss/aberconics-framework)
- [Relational Grassmannian / HLG research](https://github.com/johnsnowman488-oss/relational-grassmannian-research)

HLG-derived relation semantics are reused within the GPL-3.0 scope and attribution recorded in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and the component-reuse ledger. ANA does not import the HLG Python experiment runner.
