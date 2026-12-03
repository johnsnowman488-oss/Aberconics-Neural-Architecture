# ANA Semantic-Aware Neural Projection Protocol

**Protocol ID:** ANA-SRP-01  
**Revision:** 0.1  
**Branch:** `ana-0.5.x/semantic-relational-encoding`  
**Status:** implementation and CI pending  
**Execution language:** C++17 only  
**Architecture:** flat SOE; learning disabled

## Research question

Does a deterministic semantic projection of typed relational records create an information pathway that changes the output of ANA's fixed neural processor when relation content changes but the numeric count-summary input remains identical?

This is a representation sensitivity test. It is not a task-accuracy or learned-reasoning experiment.

## Hypotheses

- H1: equal-count relation batches with different directed subjects/predicates/objects produce different semantic projection vectors.
- H2: a semantic-aware fixed MLP responds differently to those vectors under identical numeric inputs and identical fixed parameters.
- H3: the legacy count-only MLP remains invariant to sidecar/projection differences.
- H4: projection is deterministic under record reordering and replay.
- H5: exact temporal metadata differences remain visible for both ordinary and large timestamp magnitudes.

## Conditions

| Condition | Inputs | Processor |
|---|---|---|
| A | Observation + SOE readout + retrieved/active counts | Existing frozen ResidualMlp |
| B | Same numeric inputs + typed semantic sidecar | Same ResidualMlp |
| C | Same numeric inputs + typed sidecar + 128D semantic projection | SemanticAwareResidualMlp with fixed semantic weights |

The relation batches are constructed to have equal counts and controlled differences in direction/roles/predicate. Numeric inputs, observation, SOE state, retrieval count and fixed weights are held constant across the paired comparison.

## Projection specification

The default 128D projection uses 118 signed feature-hash coordinates and ten bounded summary coordinates. Categorical tokens are role-tagged and length-delimited. Tokens cover fact identity, subject, predicate, object, complete directed triple, evidence, event/observation/valid-until timestamps, supersession, activation, availability, retrieval status, schema rules, functional predicates and conflict witnesses. Exact timestamps are canonicalised as categorical tokens as well as contributing to bounded temporal summaries.

The last ten coordinates encode bounded event-time, observation-time and valid-until summaries; active, valid-until, supersession and context availability fractions; overflow and conflict fractions; and a saturating retrieved-count summary. Hash-bucket reuse by distinct tokens is reported. Hash collisions are expected to be possible; the authoritative typed batch is retained alongside the projection.

## Fixed semantic-aware processor

The semantic-aware MLP concatenates the numeric input and semantic projection, then applies the existing residual MLP computation with explicit fixed semantic weights in the hidden and residual paths. An explicit semantic-weight version is required and is included in the neural parameter identity/checkpoint. No optimiser, gradient update, online adaptation or training is enabled.

The reference implementation's numeric weights are kept separate from semantic weights so the count-only baseline remains unchanged. The controlled fixture uses deterministic fixed semantic weights to verify information flow. These are not learned embeddings.

## Measures and artifact

The C++ test emits `ana_semantic_encoding_ab.csv` with:
- retrieved and encoded record counts;
- overflow;
- hashed token count and collision count;
- projection distance from the reference graph;
- first relation subject/predicate/object for fixture audit;
- legacy and semantic-aware neural outputs.

Runtime tests verify that the orchestrator constructs the projection, traces it, serializes it into checkpoints and deterministically replays the same output/checkpoint.

## Acceptance criteria

1. H1–H5 tests pass.
2. A and B outputs are identical for the same numeric input, including when the semantic sidecar differs.
3. C outputs differ for the controlled equal-count graph pair under the same fixed parameters.
4. Projection is finite, dimensionally exact, canonical under record reordering and rejects invalid temporal values.
5. Semantic-aware processing rejects missing/wrong-sized projection input.
6. Full C++17 build, full CTest, ASan/UBSan, install/package and CI-10 pass.
7. CSV artifact is inspected before the iteration is marked accepted.

## Interpretation and non-claims

A difference in C is evidence that relation features reach the hidden neural computation. It does not establish that the output is semantically correct, that the MLP understands the relation, or that ANA can answer relational tasks. No task accuracy, generalisation, retention, forecasting, learning efficacy or computational advantage claim follows. Those require a later task-facing protocol with held-out examples, suitable baselines, multiple seeds and full resource measurements.

## Boundaries

- The relational store remains authoritative.
- The count-summary remains the A/B baseline.
- Semantic record sidecar is retained for auditability.
- Flat SOE only.
- No hierarchical SOE, adaptive routing, pruning/growth, online operator learning, M0–M3 leptograph operator integration or neural training.
- ANA-0.6 and ANA-E1 remain separately gated.
