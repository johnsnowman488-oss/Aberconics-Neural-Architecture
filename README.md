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

**ANA-0.6 WP-09–WP-15 is complete within its bounded engineering and experimental-infrastructure scope.** Its accepted validation head is `cf6a83fbeac35a4094efe77445f84b1cf422873b`, and PR #11 has since been merged to `main` at `4386becf7319a23f0de3ca58aad8ee7196abfaa7`. The final campaign passed CI-16 across F1–F4 and seven registered conditions, with 924 inspected per-cell CSV records covering eleven one-factor axes, a 3×3 temporal horizon grid and a composite reference profile. CI-01/09, CI-12 and integrated CI-13/14/15 also passed on this validation head. Earlier accepted CI-10/11 work remains unchanged and is covered by the final full C++ build/CTest and generator/oracle checks. See the [resource campaign protocol](research/ANA_0_6_RESOURCE_CAMPAIGN_PROTOCOL.md) and [branch evidence ledger](research/BRANCH_EVIDENCE_LEDGER.md). The flat SOE baseline remains fixed throughout this stage.

## Current priorities

1. Preserve the merged ANA-0.6 implementation and complete resource evidence as the frozen learning-disabled baseline.
2. Keep capability, prediction, learning, generalisation and efficiency claims separate from engineering/measurement results.
3. Continue the accepted WP-19A learning-entry protocol and WP-20 developmental-checkpoint implementation on PR #17 until the WP-20 exit gate is evidenced and reviewed; WP-19B learning implementation remains behind WP-20, WP-21 and separate explicit authorisation.
4. Keep ANA-E1, hierarchy, adaptive depth, pruning/growth and ANA-0.8 external datasets separately gated.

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
- [ANA-0.7 experience preservation and checkpoint policy (proposed)](research/ANA_0_7_EXPERIENCE_PRESERVATION_AND_CHECKPOINT_POLICY.md)
- [ANA-0.7 WP-19A learning-entry protocol (design baseline accepted)](research/ANA_0_7_WP_19A_LEARNING_ENTRY_PROTOCOL.md)
- [ANA-0.7 WP-20 developmental checkpoint protocol (implementation in progress)](research/ANA_0_7_WP_20_DEVELOPMENTAL_CHECKPOINT_PROTOCOL.md)
- [ANA-0.7 WP-20 checkpoint store and runtime API](include/ana_checkpoint.hpp)
- [ANA-0.7 WP-18A core experience record contract (accepted engineering baseline)](research/ANA_0_7_WP_18A_CORE_EXPERIENCE_RECORD_CONTRACT.md)
- [ANA-0.7 WP-16 SOE historical retrieval contract (accepted engineering baseline)](research/ANA_0_7_WP_16_SOE_HISTORICAL_RETRIEVAL_CONTRACT.md)
- [ANA-0.7 WP-16 implementation protocol (frozen engineering scope)](research/ANA_0_7_WP_16_IMPLEMENTATION_PROTOCOL.md)
- [ANA-0.7 WP-16 exact SOE snapshot store API](include/ana_history.hpp)
- [ANA-0.7 WP-17 HLG evidence/context integration contract (accepted engineering baseline)](research/ANA_0_7_WP_17_HLG_CONTEXT_INTEGRATION_CONTRACT.md)
- [ANA-0.7 WP-18A implementation protocol (frozen engineering scope)](research/ANA_0_7_WP_18A_IMPLEMENTATION_PROTOCOL.md)
- [ANA-0.7 WP-18A experience lifecycle API](include/ana_experience.hpp)
- [ANA-0.7 WP-18B frozen integration protocol](research/ANA_0_7_WP_18B_IMPLEMENTATION_PROTOCOL.md)
- [ANA-0.7 WP-18B reference integration API](include/ana_experience_integration.hpp)
- [ANA-0.7 WP-18B implementation record](research/ANA_0_7_WP_18B_IMPLEMENTATION_RECORD.md)
- [ANA-0.7 WP-18B exit review](research/ANA_0_7_WP_18B_EXIT_REVIEW.md)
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
| ANA-0.6 | **Complete and merged** | WP-09–WP-15 accepted within bounded scope; PR #11 merged; no capability or learning claim follows |
| ANA-0.7 | WP-18A, WP-16, WP-17 and WP-18B engineering exits merged via PR #15/#16; WP-19A accepted and WP-20 in progress on PR #17 | WP-18A preserves append-only encounter lifecycle and prediction-before-feedback; WP-16 provides exact SOE references, bounded retrieval, receipts and explicit retention; WP-17 provides provenance-linked evidence graphs, contexts and trajectories; WP-18B binds those references to committed experiences and records eligibility. WP-16 limits remain explicit (estimated working-set accounting, trusted-host access assignment, serialized single-writer journal); WP-17 contexts/trajectories are in-memory during live runtime, while WP-20 checkpoint bundle v2 now serializes and clean-process rehydrates them for the exercised fixture; WP-18B uses a separate non-atomic reference journal; WP-20 now clean-process restores the complete HLG bundle, resolves the selected WP-16 SOE snapshot and reconstructs typed read-only WP-18A/WP-18B event sequences. Exact SOE-tail/pin set reconciliation and fail-closed restore are tested; content-verified orphan payload inventory is available for interrupted manifest-last publication. Object and temporary-file cleanup, atomic multi-file recovery, writable journal resume, cross-journal atomicity and authenticated activation remain open. No learning, optimiser updates or production checkpoint activation are authorised |
| ANA-E1 | Not authorised | Requires a separately frozen experiment protocol and explicit approval |
| Hierarchical vector SOE | Deferred | No hierarchy implementation is part of current baseline |

## Upstream research sources

- [Aberconics Framework](https://github.com/johnsnowman488-oss/aberconics-framework)
- [Relational Grassmannian / HLG research](https://github.com/johnsnowman488-oss/relational-grassmannian-research)

HLG-derived relation semantics are reused within the GPL-3.0 scope and attribution recorded in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and the component-reuse ledger. ANA does not import the HLG Python experiment runner.


## Planned progression after ANA-0.6

- **ANA-0.7 — Developmental Experience and Selective Learning (staged engineering active; learning remains gated):** WP-18A, WP-16, WP-17A/WP-17B and WP-18B have accepted engineering records. WP-19A defines the learning-entry contract; WP-20 immutable checkpoint, restore, lineage and recovery engineering is in progress on PR #17. WP-19B learning batches remain gated behind WP-20 acceptance, WP-21 curriculum/retention readiness and separate explicit authorisation. No parameter update or scientific capability claim follows from this engineering sequence.
- **ANA-0.8 — External Data, Transfer and Generalisation:** after cumulative synthetic retention is reproducible, introduce reviewed external datasets and test transfer, generalisation, forgetting and resource cost. Each dataset requires licence, provenance, split, contamination and baseline review.
- These are planned, entry-gated stages, not part of ANA-0.6. The 0.6 flat-SOE and learning-disabled freeze is unchanged. No separate general-purpose Experience Vault is planned.
