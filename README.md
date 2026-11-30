# Aberconics Neural Architecture (ANA)

ANA is a research programme for a C++-native computational architecture combining learned neural processing, explicit temporal-dynamical memory, and structured relational organisation.

The project has completed its initial research foundation and upstream audit. ANA-0.3 now specifies the competing architecture contracts; no complete architecture or learning system is claimed to exist yet.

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
- [ANA-0.3 architecture specification](research/ANA_0_3_ARCHITECTURE_SPECIFICATION.md)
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
| Repository foundation | Established; ANA-0.1 merged |
| Research governance | v0.1 established |
| Upstream evidence audit | ANA-0.2 complete and merged |
| Formal architecture specification | ANA-0.3 proposed; alternatives and contracts documented |
| Mathematical audit | ANA-0.4 next |
| C++ integration | Not started; no dependency pinned |
| Experiment harness | Not started |
| ANA-E1 | Not authorised |

## Upstream research sources

- [Aberconics Framework](https://github.com/johnsnowman488-oss/aberconics-framework)
- [Relational Grassmannian / HLG research](https://github.com/johnsnowman488-oss/relational-grassmannian-research)

See the [branch evidence ledger](research/BRANCH_EVIDENCE_LEDGER.md) for pinned snapshots and limitations, and the [ANA-0.2 upstream audit](research/ANA_0_2_UPSTREAM_AUDIT.md) for the detailed evidence and component reuse decisions. These upstream repositories remain independently governed. HLG PR #67 proposes GPL-3.0 licensing alignment; until merged, treat the HLG licence status as pending and do not import HLG source.
