# ANA Semantic-Aware Neural Projection Protocol

**Protocol ID:** ANA-SRP-01  
**Revision:** 0.2  
**Branch:** `ana-0.5.x/semantic-relational-encoding`  
**Status:** expanded experiment validated at PR #9 CI run #113; artifact inspected  
**Execution language:** C++17 only  
**Architecture:** flat SOE; learning disabled

## Research question

Does a deterministic projection of typed relational records provide a robust, measurable information pathway into ANA's fixed neural processor across projection dimensions, controlled relation changes, fixed-weight seeds and explicit multi-relation paths—and at what runtime and memory cost?

This remains a representation-sensitivity and engineering-overhead experiment. It is not a task-accuracy or learned-reasoning experiment.

## Experimental design

### 1. Projection dimension sweep

Compare **128D, 256D and 512D** under the same relation batches and perturbations. The projector retains ten bounded summary coordinates; the remaining coordinates are signed categorical feature-hash buckets. Report for each run:
- projection token count and distinct-token bucket collision count;
- L2 distance from the unperturbed reference projection;
- absolute neural-output change;
- dimension, fixed-weight seed and perturbation label.

The dimension sweep is not assumed to improve monotonically. Larger vectors may reduce hash collisions but increase memory and computation.

### 2. Controlled semantic perturbations

Each pair changes one field family only, holding record count, other relation fields, numeric input and processor parameters constant:
- `direction_only`: swap subject and object in one record;
- `predicate_only`: change only its predicate;
- `subject_only`: change only its subject;
- `object_only`: change only its object;
- `temporal_only`: change only event time.

The fixture uses two relation records. Each dimension is tested with five deterministic fixed-weight seeds: 1, 7, 19, 41 and 97. A valid sensitivity result requires nonzero projection distance and output delta greater than 1e-6 for every controlled pair; per-seed minima and ranges must be inspected rather than relying only on pass/fail. Results are not averaged away: per-seed rows are retained.

### 3. Multiple fixed-weight seeds

Each probe uses a 16-unit hidden layer. Weights are generated deterministically from the integer seed, hidden-unit index and coordinate index using a splitmix-style 64-bit integer mixer mapped to signed floating-point weights. This avoids dependence on implementation-specific random distributions and makes the exact probe reproducible. The seeds are not trained models and are not samples from a learned parameter distribution. They test whether observed sensitivity is an artefact of one hand-picked fixed probe.

### 4. Explicit multi-relation composition/path probe

The connected fixture contains the supplied two-edge chain:
- `alice --parent_of--> bob`
- `bob --located_in--> accra`

Its schema declares `parent_of + located_in -> ancestor_location`. The comparison fixture has the same number of records and the same schema rule, but the second edge's subject is changed so the chain is disconnected. Both batches are explicitly supplied to the projector and neural processor.

This tests whether the content of a supplied multi-relation path affects the representation. It does **not** test that the neural processor independently discovers the path, executes the schema composition, infers `ancestor_location`, or produces a correct answer. No inferred fact is inserted into the authoritative relational Store; the Store remains the source of truth.

### 5. Resource comparison

For each projection dimension, compare:
- count-only frozen MLP processing;
- projector-only time;
- full projector-plus-semantic-aware-MLP time.

Each timing is the median of five trials, each 2,500 iterations, reported as nanoseconds per cycle after warm-up. The same small numeric input and relation batch are used. A checksum consumes outputs to discourage dead-code elimination.

Memory is reported as an **owned payload-capacity estimate**, not process RSS or allocator peak. It includes the NeuralInput object, numeric vectors/mask, typed semantic batch's vector/string capacities and projected vector capacity. The count-only estimate includes the same NeuralInput object plus its numeric values/mask. This is a retained-payload estimate: it excludes temporary token strings/maps created during projection, allocator overhead and process-level RSS. It is not a complete working-set or peak-memory measurement.

## Matched conditions

| Condition | Input | Processor | Purpose |
|---|---|---|---|
| A | Numeric observation/count summary | Legacy frozen MLP | Count-only baseline |
| B | Same numeric values + typed semantic sidecar | Same legacy MLP | Confirms sidecar alone does not change legacy processing |
| C | Same numeric values + typed sidecar + semantic projection | Fixed semantic-aware MLP | Tests content sensitivity |

The new experiment executable extends C with dimensions, five fixed-weight seeds, five isolated perturbations and the connected/disconnected path comparison. A/B remain unchanged controls.

## Acceptance criteria

1. All three dimensions (128/256/512) execute for every perturbation and all five fixed-weight seeds.
2. Every isolated perturbation produces a nonzero projection L2 distance and a nonzero semantic-aware output delta for every tested seed.
3. The connected and disconnected path fixtures have equal record/rule counts but produce distinct projections and neural outputs for every seed.
4. Projection and output values remain finite; the legacy count-only path remains independent of semantic sidecar contents.
5. The resource report contains baseline, projection-only and full semantic-path timing plus baseline/semantic owned-payload byte estimates for each dimension.
6. C++17 full build and CTest, ASan/UBSan semantic tests, package/install and CI-10 pass.
7. The generated CSV artifact is downloaded and inspected before the iteration is accepted.

## Interpretation and non-claims

A nonzero output delta establishes sensitivity of this engineered fixed projection-plus-MLP path to the changed input fields. The path probe establishes sensitivity to the supplied connected versus disconnected record sets. Neither proves relation understanding, correct composition, semantic equivalence, task performance, generalisation, retention, forecasting, learning efficacy or computational advantage.

The timing and payload estimates are runner- and fixture-specific microbenchmarks. They do not establish large-scale throughput, peak RSS, allocator overhead or production suitability. Larger projection dimensions are not presumed better; the result should be judged using collision, sensitivity and resource trade-offs together.

## Boundaries

- Relational Store remains authoritative; neural processing is read-only.
- Numeric count-summary and legacy frozen MLP remain unchanged controls.
- Semantic records remain typed and auditable alongside projection.
- Flat SOE only.
- No hierarchy, adaptive routing, pruning/growth, neural training, online learning, M0–M3 leptograph operator integration, generated relational writes or ANA-E1 task campaign.
- ANA-0.6 remains gated pending separate review and entry-gate decision.


## Validation and observed results — 2026-12-03

**Validated code commit:** `cb411bb42ba5d3e33209a18efa05315e644e2992`  
**CI:** PR run #113 (`47140919196`) completed SUCCESS; CI-01–CI-10 all green. Full CTest recorded 20/20 passing; CI-09 targeted ASan/UBSan recorded 7/7 passing; CI-10 recorded 3/3 passing.  
**Artifact:** `ana-05-semantic-projection-experiment`, ID `15743238044`, downloaded and inspected (93 data rows plus header).

### Sensitivity results

All 75 isolated perturbation pairs (3 dimensions × 5 perturbations × 5 seeds) passed the projection-distance and (10^{-6}) neural-output-delta thresholds. All 15 connected/disconnected path comparisons also passed.

| Dimension | Mean collisions / perturbation | Mean neural output delta | Minimum observed delta |
|---:|---:|---:|---:|
| 128D | 4.6 | 0.007395 | 0.000768 |
| 256D | 4.0 | 0.007340 | 0.000132 |
| 512D | 3.0 | 0.006739 | 0.000099 |

The mean projection L2 distance for the five perturbation classes was the same across dimensions for this fixture (approximately 0.3615). Increasing dimension modestly reduced hash collisions, but did not improve neural sensitivity monotonically. The connected/disconnected path probe had projection L2 distance 0.365148 at each dimension; mean output deltas were 0.006119 (128D), 0.010746 (256D) and 0.005425 (512D).

### Resource results

Median of five timing trials, each 2,500 iterations, on the CI runner:

| Path | 128D | 256D | 512D |
|---|---:|---:|---:|
| Count-only MLP | 76 ns/cycle | 76 ns/cycle | 76 ns/cycle |
| Projector only | 9.02 µs/cycle | 9.36 µs/cycle | 9.51 µs/cycle |
| Projector + semantic-aware MLP | 11.63 µs/cycle | 14.08 µs/cycle | 18.59 µs/cycle |
| Retained payload estimate | 2,329 B | 3,353 B | 5,401 B |

Count-only payload estimate was 330 B. Full semantic path was approximately 152×, 184× and 244× the measured count-only latency, respectively, in this tiny two-fact fixture. These figures are runner-specific and not production benchmarks. Retained payload estimates exclude temporary projector token strings/maps, allocator overhead and process RSS.

### Interpretation

The experiment supports a robust *information-sensitivity pathway* across the tested fixed-weight seeds and controlled input changes. It does not establish semantic correctness or reasoning. Larger dimensions reduced collisions only modestly while increasing retained payload and measured processing cost. 128D is therefore the most economical provisional reference for further testing, not a final dimension selection. The current implementation should not be considered performance-competitive with the count-only path; projector allocation/tokenisation is a clear optimisation target before any hot-path deployment.

The path probe tests sensitivity to an explicitly supplied connected record set versus a disconnected one. It does not show that the neural component discovers paths, executes schema composition or infers new facts. The relational Store remains authoritative.
