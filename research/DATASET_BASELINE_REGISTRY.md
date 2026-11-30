# ANA Dataset and Baseline Registry

**Status:** Candidate registry; no external dataset or baseline is yet approved for a confirmatory campaign.

## Dataset candidates

| Candidate | Intended capability | Initial treatment | Checks before adoption |
|---|---|---|---|
| Controlled C++-generated relational worlds | Retrieval, composition, revision, generalisation | Preferred for E1 task control | Generator version, topology independence, seed/split separation, hidden-state isolation |
| bAbI | Synthetic question answering and reasoning | Candidate external comparison | Task selection, original split, licence, baseline comparability, leakage |
| CLUTRR | Relational reasoning/generalisation | Candidate | Relation-depth split, topology overlap, data licence and evaluation protocol |
| HotpotQA / MuSiQue | Multi-hop evidence reasoning | Later candidate | Retrieval access parity, evidence provenance, licence and contamination |
| LongBench / RULER / LongMemEval / LoCoMo | Long-context/memory | Later candidate | Task suitability, scoring protocol, licensing, data exposure and context budget |
| TimeQA / TORQUE | Temporal reasoning | Later candidate | Temporal leakage, answer-time assumptions, split integrity and task fit |

External candidates are not endorsed merely by appearing in this list. Dataset licences and current benchmark protocols must be checked before use.

## Baseline candidates

| Baseline family | Purpose | Fairness variables to record |
|---|---|---|
| Relational rule engine / graph query | Structured execution floor | Same facts, rules, query access and evidence |
| Explicit external-memory system | Memory architecture comparator | Same memory budget and update/retrieval opportunities |
| LSTM / GRU | Recurrent neural comparator | Training data, parameter budget, tuning and compute |
| Transformer with KV cache | Strong neural sequence baseline | Pretraining, context, cache and inference settings |
| State-space model (e.g. S4/Mamba family) | Efficient sequence baseline | Model size, training and sequence budget |
| Retrieval-augmented system | Retrieval + neural reasoning comparator | Index construction, retrieval corpus and tool access |

## Registry requirements

For each approved dataset/baseline, add version, URL, licence, checksum or release identifier, preprocessing, split, known contamination risks, resource configuration and the specific claims it can support.
