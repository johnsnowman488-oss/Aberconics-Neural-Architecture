# Aberconics Neural Architecture (ANA)

ANA is a research programme for a C++-native computational architecture combining learned neural processing, explicit temporal-dynamical memory, and structured relational organisation.

The project is currently in **ANA-0: Research Foundation**. No complete architecture or learning system is claimed to exist yet.

## Current priorities

1. Establish research governance, experiment lineage, and evidence standards.
2. Audit relevant Aberconics and HLG work, including independent unmerged branches.
3. Specify component responsibilities and interfaces before implementation.
4. Verify the mathematical and numerical assumptions required by the first prototype.
5. Build a small, reproducible C++ integration substrate.
6. Freeze and execute a controlled first experiment.

## Research principles

- A successful build or CI run is implementation evidence, not scientific validation.
- Retrieval, structured reasoning, learning, prediction, and generalisation are distinct capabilities.
- Unmerged upstream branches are independent research evidence, not accepted dependencies.
- Preserve negative, superseded, and inconclusive results.
- Pin every reused source revision and record its licence and validation status.
- Prefer the smallest experiment that resolves the current research question.

## Repository guide

- [Research governance](AGENTS.md)
- [Decision register](DECISIONS.md)
- [Development roadmap](docs/DEVELOPMENT_ROADMAP.md)
- [Research register](research/RESEARCH_REGISTER.md)
- [Branch evidence ledger](research/BRANCH_EVIDENCE_LEDGER.md)
- [Component reuse ledger](research/COMPONENT_REUSE_LEDGER.md)
- [Experiment protocol template](research/EXPERIMENT_PROTOCOL_TEMPLATE.md)
- [Mathematical audit](research/MATHEMATICAL_AUDIT.md)
- [Claim ledger](research/CLAIM_LEDGER.md)
- [Dataset and baseline registry](research/DATASET_BASELINE_REGISTRY.md)

## Current status

| Area | Status |
|---|---|
| Repository foundation | In progress |
| Research governance | Initial v0.1 drafted |
| Upstream evidence audit | Partial; branch inventory started |
| Formal architecture specification | Not frozen |
| C++ integration | Not started |
| ANA-E1 | Not authorised |

## Upstream research sources

- [Aberconics Framework](https://github.com/johnsnowman488-oss/aberconics-framework)
- [Relational Grassmannian / HLG research](https://github.com/johnsnowman488-oss/relational-grassmannian-research)

See the [branch evidence ledger](research/BRANCH_EVIDENCE_LEDGER.md) for pinned snapshots and limitations, and the [ANA-0.2 upstream audit](research/ANA_0_2_UPSTREAM_AUDIT.md) for the detailed evidence and component reuse decisions. These upstream repositories remain independently governed; ANA does not merge or modify them.
