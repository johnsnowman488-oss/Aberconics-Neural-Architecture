# Aberconics Neural Architecture (ANA)

ANA is a C++17 research architecture combining neural processing, explicit temporal-dynamical memory and structured relational organisation. The current engineering baseline is a deterministic, learning-disabled, flat SOE runtime with an authoritative typed relational store and replaceable neural-processing interface.

## Current development state

- ANA-0.5 bounded integration baseline is established.
- The semantic relational encoding and deterministic semantic-aware neural projection are being iterated on `ana-0.5.x/semantic-relational-encoding` within PR #9; expanded CI is pending.
- The correction exposes typed relation records alongside the existing numerical count-summary input.
- The flat vector-valued SOE substrate remains the only active architecture in this track.
- Neural parameters remain fixed; no training, online learning, adaptive routing or structural growth is enabled.
- ANA-0.6 remains gated pending semantic-correction review, full CI and formal entry-gate reconciliation.
- ANA-E1 remains unauthorised.

## Research principles

- A successful build or CI run is implementation evidence, not scientific validation.
- Retrieval, structured reasoning, learned interpretation, prediction and generalisation are distinct capabilities.
- Preserve negative, superseded and inconclusive results.
- Pin reused source revisions and record licence, provenance and validation status.
- Keep unsupported context or temporal fields explicitly unavailable; do not infer them.
- Compare semantic exposure against matched count-summary baselines before making capability claims.

## Repository guide

- [Research governance](AGENTS.md)
- [Decision register](DECISIONS.md)
- [Development roadmap](docs/DEVELOPMENT_ROADMAP.md)
- [Semantic relation encoding contract](docs/SEMANTIC_RELATION_ENCODING.md)
- [Research register](research/RESEARCH_REGISTER.md)
- [Branch evidence ledger](research/BRANCH_EVIDENCE_LEDGER.md)
- [Component reuse ledger](research/COMPONENT_REUSE_LEDGER.md)
- [Experiment protocol template](research/EXPERIMENT_PROTOCOL_TEMPLATE.md)
- [Mathematical audit](research/MATHEMATICAL_AUDIT.md)
- [Claim ledger](research/CLAIM_LEDGER.md)
- [Dataset and baseline registry](research/DATASET_BASELINE_REGISTRY.md)

## Architecture boundary

The active runtime contains one flat SOE memory bank, an explicit relational store and replaceable neural processors. The legacy frozen residual MLP remains the count-summary control; a deterministic semantic-aware residual MLP consumes a signed-hash projection of typed relation content. Its weights are fixed, not trained. Hierarchical SOE, adaptive hierarchy, pruning/growth, online operator learning, neural training and HLG leptograph M0–M3 operator integration remain outside the current correction.

## Upstream research sources

- [Aberconics Framework](https://github.com/johnsnowman488-oss/aberconics-framework)
- [Relational Grassmannian / HLG research](https://github.com/johnsnowman488-oss/relational-grassmannian-research)

HLG reuse is authorised at repository level under GPL-3.0 following HLG merge commit `2e484b162e00ca2d99a9352093c69ddcd136f5f3`. Preserve notices and selected-source provenance; see the component reuse ledger. ANA uses a C++ semantic port and does not introduce an HLG Python runtime.
