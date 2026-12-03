# ANA-0.6 Synthetic Task Specification

**Status:** Accepted implementation contract; see [ANA-0.6 Design Decisions](ANA_0_6_DESIGN_DECISIONS.md)  
**Parent:** [ANA-0.6 Development Plan](ANA_0_6_DEVELOPMENT_PLAN.md)  
**Execution language:** C++17; deterministic generation and evaluation  
**Shared record contract:** [ANA-0.6 World Model Contracts](ANA_0_6_WORLD_MODEL_CONTRACTS.md)

## 1. Purpose

Synthetic tasks provide controlled environments for isolating relational, temporal and revision capabilities. They are not intended to stand in for real-world benchmark validation. Their value is that the generator controls the underlying truth, evidence availability, distractors, difficulty and exact supporting witnesses.

The task suite must answer two separate questions:

1. Is each generated instance valid, answerable under its declared evidence policy, and correctly scored?
2. Given a valid task, what does a particular architecture condition actually do?

The first question is validated before the second is used to support research claims.

## 2. Shared world model

A generated world is the source of truth from which one or more task instances are derived.

### 2.1 Core records

**Entity**
- stable opaque entity ID;
- entity type;
- optional generated display label;
- world ID.

**Fact / relation**
- stable fact ID;
- subject ID;
- typed predicate;
- object entity ID or typed literal;
- source evidence ID(s);
- event time and observation time where applicable;
- optional validity interval;
- revision/supersession status and lineage.

**Event**
- stable event ID;
- event type and payload;
- event time;
- observation/arrival time;
- source/evidence ID.

**Evidence**
- stable evidence ID;
- source identity and provenance;
- observed content;
- reliability/authority only where semantics are explicitly declared;
- availability policy controlling which task instances may expose it.

**Revision**
- stable revision ID;
- target fact/event;
- replacement, correction, retraction or reinstatement operation;
- observation time and stated effective/event time;
- explicit supersession lineage.

Temporal intervals use one declared convention consistently. For the initial relational validity contract, use half-open intervals ([t_{start},t_{end})), with an omitted end representing an open interval. A query exactly at the end boundary must not treat the interval as active.

### 2.2 World and task separation

A world contains canonical generated truth and evidence history. A task instance contains only the evidence permitted by its information policy plus a query. The evaluator-only ground truth contains the expected answer, answerability class and supporting witness set.

The task input must not include:
- expected answer or answerability label;
- witness IDs or minimal proof path;
- generator random state;
- hidden world truth not exposed as evidence;
- split labels that could be used as shortcuts;
- internal generator ordering or entity-role indices.

The architecture may receive stable opaque evidence IDs if the task protocol permits them, but IDs must be randomised/opaque and must not encode answer, type, role or ordering.

## 3. Task-family catalogue

### F1 — Relational retrieval and composition

**Capability:** retrieve typed facts and compose declared relation paths.

**Instance types**
- direct typed relation lookup;
- two-or-more-hop composition;
- multiple valid paths to the same answer;
- competing candidate paths;
- irrelevant facts and distractors;
- ambiguous or no-result queries;
- relation-type compatibility and inverse-rule cases.

**Example world**
- Kora works for Meridian Labs.
- Meridian Labs is located in Accra.
- Accra is in Ghana.
- Kora manages the Atlas project.
- Atlas belongs to Meridian Labs.

**Example questions**
- Which country is Kora's employer located in?
- Which organisation owns the project Kora manages?
- Which evidence supports the answer?

**Independent difficulty controls**
- entity count;
- fact count and relation density;
- path length;
- branching factor;
- number of alternative paths;
- distractor count;
- predicate vocabulary size;
- ambiguity and conflict rate.

**Required checks**
- answer correctness;
- relation-type correctness at each edge;
- path continuity;
- supporting-witness recall;
- false-witness rate;
- correct no-result/ambiguous response.

### F2 — Temporal validity and event ordering

**Capability:** answer questions using event time and validity intervals rather than latest-observation order alone.

**Instance types**
- point-in-time fact query;
- before/after/during relations;
- overlapping and adjacent intervals;
- gaps and expired facts;
- out-of-order observations;
- event time versus observation time;
- historical state reconstruction.

**Example**
- Kora works at Meridian Labs during January–June.
- Kora works at Northstar Systems from July onward.
- Kora manages Atlas during March–September.

**Example questions**
- Where did Kora work in April?
- Where did Kora work in August?
- Was Kora managing Atlas when she joined Northstar?
- What is Kora's employment history?

**Independent difficulty controls**
- number of events;
- timeline horizon;
- number of intervals per entity/predicate;
- overlap density;
- boundary proximity;
- out-of-order observation rate;
- number of historical query points;
- temporal distractor count.

**Required checks**
- point-in-time validity;
- interval-boundary correctness;
- correct ordering;
- correct separation of event and observation time;
- witness/evidence recall;
- explicit unknown where the available timeline is insufficient.

### F3 — Revision, supersession and contradiction

**Capability:** distinguish current, historical, corrected, retracted and unresolved conflicting information.

**Instance types**
- simple replacement;
- correction of an observation without changing the underlying event;
- retraction;
- reinstatement;
- late-arriving evidence;
- multiple revision generations;
- unresolved conflict;
- superseded predecessor that must not reappear as current merely because a replacement is deactivated.

**Example**
1. An observation says Kora manages Atlas.
2. A later observation says Mensah manages Atlas.
3. A correction establishes that the second observation was mistaken.
4. The original assignment remains valid.

**Example questions**
- Who currently manages Atlas?
- What did the system previously observe?
- Which observation was corrected?
- Is there an unresolved conflict?
- Which evidence supports the current resolution?

**Independent difficulty controls**
- revision depth;
- number of independent sources;
- correction/retraction frequency;
- observation/event-time skew;
- competing claims;
- provenance completeness;
- late-arrival order.

**Required checks**
- current-state resolution;
- historical trace and lineage;
- retraction/reinstatement semantics;
- contradiction and ambiguity handling;
- provenance correctness;
- no predecessor resurrection.

### F4 — Combined temporal-relational multi-hop reasoning

**Capability:** combine typed path composition, time validity and revision resolution in one answer.

**Instance types**
- relation path with a time-qualified edge;
- corrected ownership/assignment history;
- multi-hop query across an event boundary;
- multiple plausible paths where only one is temporally valid;
- combined conflict and abstention cases.

**Example**
- Kora joins Meridian Labs in January.
- Kora manages Atlas from March to September.
- Atlas is transferred to Northstar Systems in July.
- Kora joins Northstar Systems in August.
- A later correction establishes that the Atlas transfer became effective in June.

**Example question**
Which organisation owned Atlas when Kora joined Northstar, and who managed Atlas at that time?

**Required checks**
- correct revision resolution before temporal filtering;
- valid path composition;
- temporal consistency across all edges;
- complete answer coverage;
- supporting witness set and ordering;
- appropriate abstention if the evidence is insufficient.

Combined tasks are introduced only after F1–F3 generators and evaluators pass their own validity checks.

## 4. Difficulty model

Do not use a single opaque difficulty label. Record a vector of independent parameters:

| Axis | Controlled values |
|---|---|
| Evidence volume | number of facts/events/evidence records |
| Entity count | number of distinct entities |
| Relation density | edges per entity or declared density band |
| Reasoning depth | required path length / number of inference stages |
| Branching | candidate edges or paths per step |
| Distractors | irrelevant or plausible competing evidence |
| Temporal horizon | number of ticks/interval span |
| Interval complexity | gaps, overlaps, adjacency and boundary cases |
| Revision depth | number of supersession/correction operations |
| Observation disorder | amount of event/observation-time reordering |
| Ambiguity/conflict | number and type of unresolved alternatives |

Change one or a small declared subset of axes per controlled sweep. Avoid bundling high fact volume, high path depth, many distractors and deep revisions into a single "hard" split, because a failure would be difficult to diagnose.

For each generated instance, store the exact parameter vector in the evaluator-side manifest. Do not expose hidden answer-correlated parameters to the architecture.

## 5. Matched-world construction

Generate a world once, then derive multiple task instances and controlled conditions from that same world.

A single world can yield:
- a direct relational query;
- a temporal point query;
- a revision-history query;
- a combined multi-hop query;
- evidence-ablation and distractor variants.

For architecture comparisons, preserve:
- same canonical world and permitted evidence;
- same query and answer key;
- same split membership and random seed;
- same ordering policy (or a declared order perturbation applied equally);
- same query and update budget;
- declared memory/parameter/resource budgets.

Do not compare unrelated random worlds and describe the result as a paired architecture comparison. When different conditions legitimately require different input adapters, document the information available to each and prove no condition receives hidden answer information.

## 6. Split and leakage policy

Use world-level partitions, not merely random row-level splits.

- **Development worlds:** used for interface debugging and generator development.
- **Validation worlds:** used for configuration selection and bug discovery.
- **Held-out test worlds:** frozen and not used for tuning or task-generator parameter selection.

Support two separate generalisation probes:

1. **Instance generalisation:** new entity IDs, labels, facts and query instances under familiar relation patterns.
2. **Structural generalisation:** held-out graph motifs, path compositions, temporal patterns or revision combinations not present in development worlds.

The second is not automatically proven by randomising names in familiar templates.

Randomise entity labels and evidence order. Avoid ID ranges or labels that correlate with answer classes. Include adversarial generator checks for position shortcuts, frequency shortcuts and leakage through manifest/config fields. Keep test answer keys separate from runtime inputs and do not expose test truth through logs passed back into the architecture.

## 7. Answer and witness semantics

The answer schema must support:
- one answer;
- multiple required answer elements;
- no answer / insufficient evidence;
- ambiguity with multiple candidates;
- explicit conflict where evidence is mutually inconsistent;
- historical answer versus current answer.

A witness is a set or ordered path of evidence IDs sufficient to support an answer under the task's declared rules. Some tasks may have multiple acceptable minimal witnesses. The ground-truth representation must support alternatives rather than requiring one arbitrary proof ordering.

Evaluator metrics must distinguish:
- exact answer correctness;
- required answer-element coverage;
- witness recall;
- false-witness inclusion;
- path/interval/revision validity;
- correct abstention or ambiguity reporting.

Do not award full correctness merely because an answer string matches if its required evidence is invalid.

## 8. Ground-truth engine and generator validation

The ground-truth engine must be independently implemented from the ANA relational runtime and must not call its query/composition methods. It may use a deliberately simple reference algorithm suitable for small worlds.

Before generated campaigns:
1. Validate hand-authored fixtures with manually calculated expected answers.
2. Exhaustively enumerate small relational worlds and compare the oracle with an independent exhaustive enumerator.
3. Check interval boundaries, adjacent intervals and open-ended intervals.
4. Check revision chains, correction, retraction and no-predecessor-resurrection cases.
5. Check all ambiguity, conflict, no-result and unanswerable classes.
6. Regenerate from the same seed and compare canonical world/task/answer fingerprints.
7. Mutate or remove evidence and verify that answers/witnesses change as expected.
8. Verify every reported witness is sufficient and every required witness is reachable from permitted evidence.

A reference solver is a generator/evaluator correctness oracle. It is not a competing architecture and its performance is not a baseline result.

## 9. Architecture-condition fairness

The synthetic task suite must support the following no-learning reference conditions, where meaningful:
- relational-only structured execution;
- flat SOE-only;
- frozen neural-only;
- SOE + relational;
- neural + SOE;
- neural + relational;
- full learning-disabled ANA.

The task protocol must explicitly define the input adapter for each condition. In particular, the ANA-0.5 neural input includes observation features, temporal readout and a bounded relation-count summary; that summary is not a semantic relation encoder. Therefore, all 0.6 conditions that include neural processing use the merged semantic-aware pathway: the declared numerical observation/temporal input plus the typed semantic relation sidecar and deterministic fixed semantic projection. There is no count-only neural variant or count-only-versus-semantic comparison campaign. This pathway provides semantic content to a fixed processor; it does not establish learned semantic understanding, path discovery or task capability. The relational Store remains authoritative and receives no inferred neural facts.

A relational-only rule engine may be the natural structured execution floor for F1/F3/F4. SOE-only may be meaningful for delayed temporal association only when the input representation and memory readout can carry the relevant information. Neural-only receives typed facts and numerical features directly from the permitted evidence packet; its adapter may construct the sidecar/projection but must not query the Store or perform relational composition. Neural+relational and full ANA may query the Store under the declared policy and pass permitted retrieved facts to the same semantic-aware processor. SOE-only receives no relation sidecar. Do not force every condition onto every task simply to fill a table.

For each condition record:
- evidence and query visibility;
- temporal update/read opportunities;
- relational query and composition access;
- memory and parameter budgets;
- allowed preprocessing;
- runtime and operation accounting;
- applicability rationale.

## 10. C++ implementation boundaries

All required components are C++17 libraries and executable targets. No Python generator, preprocessing script, evaluator or runner is permitted as a required step.

Suggested logical modules (final paths are an implementation decision):

- `world/`: entities, evidence, facts, events, intervals, revisions;
- `generation/`: seeded world and task-family generators;
- `tasks/`: task specs, instances and answer schemas;
- `oracle/`: independent ground-truth and witness solver;
- `evaluation/`: scoring, metrics and per-example records;
- `datasets/`: split manifests, fingerprints and schema versions;
- `runner/`: lifecycle, config, architecture factory and artifact sink.

Keep world truth and evaluator-only answer keys in separate types and preferably separate artifact streams. Validate that architecture-facing interfaces cannot access the ground-truth object.

## 11. Task-family acceptance checklist

A family is ready for architecture comparisons only when:

- [ ] schema and answer semantics are versioned;
- [ ] deterministic generator exists and has a fixed seed contract;
- [ ] hand-authored edge fixtures pass;
- [ ] independent oracle agrees with exhaustive small-world checks;
- [ ] witness sets are sufficient and evaluator-reconstructable;
- [ ] positive, negative, ambiguous/conflict and unanswerable cases are validated as applicable;
- [ ] split isolation and no-leakage tests pass;
- [ ] difficulty axes vary independently;
- [ ] matched-world pairing is demonstrated;
- [ ] per-example records and fingerprints reproduce;
- [ ] limitations and intended claim categories are documented.

No family is considered validated merely because its generator compiles or emits plausible examples.
