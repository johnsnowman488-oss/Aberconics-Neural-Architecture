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


---

## ANA-0.6 controlled synthetic task plan — 2026-12-03

The preferred initial dataset source is a shared C++-generated world model. The normative task contracts and validation rules are in `research/ANA_0_6_SYNTHETIC_TASK_SPEC.md`.

### Initial synthetic task families

| Family | Primary capability | Main controlled variables | Required oracle checks |
|---|---|---|---|
| Relational retrieval/composition | Typed fact retrieval and multi-hop paths | Entity/fact count, path depth, branching, distractors, ambiguity | Path continuity, relation compatibility, witness sufficiency |
| Temporal validity/event ordering | Point-in-time and historical reasoning | Interval count/overlap, horizon, boundary proximity, out-of-order observations | Half-open boundaries, event vs observation time, ordering |
| Revision/supersession/conflict | Current vs historical/corrected knowledge | Revision depth, source conflict, late arrivals, retraction/reinstatement | Lineage, no predecessor resurrection, conflict/abstention |
| Combined temporal-relational | Joint path, time and revision reasoning | Path depth, temporal transitions, revision depth, distractors | Revision resolution, temporal consistency, path/witness validity |

All four families share a world/evidence/task schema. Derive matched queries and controls from the same generated world. Keep ground truth and witness sets separate from architecture inputs. Use deterministic C++ generation, opaque randomized IDs and world-separated development/validation/test partitions. Vary difficulty axes independently.

### Initial no-learning conditions

Relational-only, flat SOE-only, frozen neural-only, SOE+relational, neural+SOE, neural+relational and full learning-disabled ANA are candidate conditions, not a promise that every condition is meaningful for every task. The per-family protocol must declare information access, component availability, update/query opportunities, memory/parameter budget and applicability rationale. The accepted ANA-0.6 neural path receives the declared numerical observation/temporal feature vector plus the typed semantic relation sidecar and deterministic fixed semantic projection merged in PR #9. There is no count-only neural variant or count-only comparison. The semantic pathway does not imply learned relation understanding; the relational Store remains authoritative.

No external dataset is approved for a confirmatory campaign by this addition. bAbI, CLUTRR, HotpotQA, MuSiQue, LongBench, RULER, LongMemEval, LoCoMo, TimeQA and TORQUE remain candidates subject to task fit, licence, split integrity, contamination and baseline review.

ANA-E1 remains separately unauthorised until a frozen protocol and explicit approval.


### ANA-0.6 accepted partition and data policy

Initial infrastructure-validation partitions are 32 development, 16 validation and 16 held-out worlds, with world-level separation. These values are not an ANA-E1 statistical sample-size decision. Use deterministic C++17 generation and hand-authored JSON fixtures against the same schema. The five answer states are resolved, no_match, insufficient_evidence, ambiguous and conflict, with an explicit open/closed-world policy per task. See `ANA_0_6_DESIGN_DECISIONS.md`.
