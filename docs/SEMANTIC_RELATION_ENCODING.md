# ANA-0.5.x Semantic Relational Encoding

**Status:** semantic-aware projection and expanded sensitivity/resource experiment validated; PR #9 remains open/draft  
**Branch:** `ana-0.5.x/semantic-relational-encoding`  
**Baseline:** `70723a5332eae4efc3470365c16982237c5469cf`  
**Scope:** flat SOE, learning-disabled ANA, C++17; no hierarchy or learning.

## Purpose

Replace the assumption that a pair of counts is a sufficient relational representation with a typed, auditable semantic sidecar. The authoritative relational store remains the source of truth. The numerical count summary remains available as a matched baseline and diagnostic.

This is an information-preservation/interface experiment. It does not establish that the frozen residual MLP has learned to interpret relations.

## HLG-derived design basis

The C++ port follows the scoped HLG relational semantics inspected at HLG commit `2e484b162e00ca2d99a9352093c69ddcd136f5f3`:

- typed directed relation events with stable identities and append-only history;
- schema-declared inverse and composition rules;
- functional-predicate declarations;
- explicit provenance and revision/supersession lineage;
- half-open temporal validity.

The selected HLG source files and blob identifiers are recorded in `research/COMPONENT_REUSE_LEDGER.md`. No HLG Python runtime or leptograph M0–M2 operator implementation is imported by this change.

## Record contract

Each emitted `SemanticRelationRecord` retains:

| Field | Meaning |
|---|---|
| `fact_id` | Stable identity of the relation event |
| `subject` | Directed source entity |
| `predicate` | Typed relation label |
| `object` | Directed target entity |
| `evidence_id` | Provenance/evidence reference |
| `event_time` | Start of validity under the current Store::valid_at contract |
| `observed_time` | Time the fact was observed |
| `valid_until` + availability flag | Optional exclusive validity endpoint |
| `supersedes` + availability flag | Optional prior fact identity |
| `active` | Store activation state |
| `context_available` | False in v1; no context field exists in RelationFact |

The batch also retains retrieval status, conflict pairs, inverse rules, composition rules, functional predicates, total retrieved count and explicit overflow count.

**Not represented in v1:** a distinct context payload, a separate valid-from field, inferred context, generated composition witnesses, learned operator values, or arbitrary embedding coordinates. Event time is used as the validity lower bound only because that is what the current store's `valid_at` implementation does.

## Determinism and boundedness

- Records are sorted by stable `fact_id` before emission; caller/retrieval ordering does not affect canonical record order.
- Duplicate IDs in one batch are rejected.
- The default capacity is 256 records.
- Overflow is explicit: `total_count`, `overflow_count`, and `overflow` are retained. No silent truncation.
- Identity and predicate values remain typed categorical strings. They are not converted into ordinal floating-point magnitudes or fed to the MLP as arbitrary numeric IDs.
- Optional fields carry explicit availability flags; missing is not silently replaced by a valid value.
- Schema operators are exposed as typed rule records, not interpreted as learned relations.

## Neural interface and honest claim boundary

`NeuralInput` now has two distinct channels:

1. Existing fixed-size numeric values and availability mask. This retains the count-summary condition and preserves the current MLP input dimension.
2. A typed `SemanticRelationBatch` sidecar containing individual relation records and schema metadata.

The current `ResidualMlp` reference consumes the numeric channel only. It receives the typed sidecar through the architecture-independent interface but does not yet learn or project categorical relations into its numeric layers. Therefore a semantic change must change the neural input object and trace, but is not expected to change the current frozen MLP output. A future semantic-aware processor/projection requires its own controlled extension and tests.

Cycle traces and canonical checkpoint JSON include the typed batch, including overflow, provenance, optional-field availability and schema rules.

## Five implementation packages

| Package | Deliverable | Acceptance evidence |
|---|---|---|
| SR-01 Contract | Typed record/batch, field availability, explicit context absence and overflow | Header/API and this contract agree |
| SR-02 Encoder | Deterministic C++17 encoder from store snapshot + retrieved facts | Canonical order, provenance, validity, revision, schema and bounded overflow tests |
| SR-03 Integration | Semantic sidecar delivered through NeuralInput and CycleTrace | Runtime contract test and checkpoint JSON/replay |
| SR-04 Regression | Same-count/different-content, direction, predicate, temporal, provenance and order tests | Dedicated CTest plus runtime regression |
| SR-05 Controlled A/B | Matched numeric count-summary versus typed semantic-sidecar report | Same numeric baseline and frozen weights; report clearly shows MLP remains count-only |

## Controlled comparison

- **A — count-summary baseline:** existing numerical values, including retrieved-fact and active-fact counts; no semantic sidecar.
- **B — semantic-record exposure:** identical numeric values, same observation, temporal state, retrieval, seed and frozen neural parameters; typed semantic sidecar attached.

Primary measures at this checkpoint are representation distinction, coverage, deterministic ordering, overflow accounting, provenance/temporal fidelity and runtime overhead. Since the reference MLP does not consume the sidecar, A/B output equality is expected and is a control, not a failed semantic encoder. No task accuracy, learned interpretation, retention improvement or generalisation claim is authorised.

## HLG leptograph boundary

M0–M2 operator-valued routing/composition, metric-aware transforms, adaptive routing and M3 context/retrieval/ambiguity proposals remain future separate work. They are not prerequisites for this record encoder and must not be smuggled into this patch. The HLG relation subsystem is a design/source basis, not a finished general-purpose semantic encoder.

## Validation result

PR workflow run #74 (`47131410462`) passed all ten campaigns at `4cca58665f883b5c77749accf1bcc8213208a733`: full C++17 build/CTest, SOE, relational, neural, checkpoint/replay, integrated runtime, seven-condition ablation, resources, ASan/UBSan plus package/install/licence checks, and the dedicated semantic A/B test. The semantic A/B artifact (ID `15737560025`) was inspected: both variants retrieved two facts, B encoded two records with no overflow, and the frozen MLP output was 2 in both variants. The separate equal-count/different-graph assertion confirms the typed sidecar distinguishes relation content. This is expected because the reference MLP is still count-only.

Implementation acceptance is established for this bounded representation/interface correction. PR review and merge remain pending. ANA-0.6 remains gated until the correction is merged and the roadmap/register/claim ledgers are reconciled.


---

## Semantic-aware neural projection iteration — PR #9 follow-on

This iteration closes the previous interface gap: semantic records now have a deterministic path into the neural processor's hidden computation.

### Projection

`SemanticFeatureProjector` creates a fixed 128-dimensional vector by default:

- First 118 coordinates: signed feature hashing of role-tagged categorical tokens for fact identity, subject, predicate, object, directed subject-predicate-object tuple, evidence, supersession, activation, optional-field availability, retrieval status, inverse rules, composition rules, functional predicates and conflicts.
- Last ten coordinates: bounded summaries of event time, observation time, valid-until time, activation, validity availability, supersession availability, context availability, overflow fraction, conflict fraction and retrieved-count saturation.
- Exact event/observation/valid-until values are also represented as canonical categorical tokens. This avoids losing all distinctions when timestamps are much larger than the bounded-summary scale.
- Token ordering and record aggregation are canonicalised. Hash bucket reuse between distinct tokens is reported as `collision_count`.
- The feature hash is deterministic signed hashing, not an entity-ID-to-continuous-number conversion, learned embedding, or learned operator.

The projection is bounded by its configured dimension. Hash collisions are possible and are exposed diagnostically; the typed relation batch remains authoritative and is not discarded.

### Neural path

`SemanticAwareResidualMlp` concatenates the unchanged numeric input with the semantic projection before its fixed residual-MLP computation. It has explicit semantic hidden-layer and residual weights. Parameter versioning marks the semantic-aware fixed-projection variant. The existing `ResidualMlp` remains unchanged and ignores the sidecar/projection, preserving the legacy control.

The orchestrator requests the semantic projection only when the selected processor declares a nonzero semantic input dimension. Projection values, token count and collision count are included in the cycle trace and canonical checkpoint. The semantic-aware runtime has a deterministic replay test.

### Controlled conditions

| Condition | Neural input | Processor | Purpose |
|---|---|---|---|
| A | Numeric count summary | Legacy frozen MLP | Original baseline |
| B | Same numeric values + typed sidecar | Same legacy frozen MLP | Confirms sidecar alone does not affect old processor |
| C | Same numeric values + typed sidecar + 128D projection | Fixed semantic-aware MLP | Tests whether relation content can influence neural representation |

The test uses two equal-count relation graphs with changed direction/subject/predicate content. A and B should remain equal across those graphs. C should produce different representations under the same fixed semantic-aware parameters. The CSV artifact reports projection token count, collision count, projection distance and outputs for both graphs.

### Interpretation boundary

A changed C output demonstrates semantic sensitivity of the engineered projection-plus-MLP path. It does **not** demonstrate that the model has learned relation meaning, that the output is correct, that multi-hop reasoning works, or that task accuracy/retention/generalisation improves. The weights are fixed and deterministic; no optimiser, training data or online learning is introduced. The test is a synthetic information-flow probe, not an ANA-E1 task evaluation.

### New acceptance checks

- Same-count/different-content graphs produce different semantic projections.
- The semantic-aware MLP output responds to those projection differences.
- Record reordering leaves the projection unchanged.
- Exact temporal differences remain visible even at large timestamp magnitudes.
- Missing projection or wrong dimensions are rejected.
- The orchestrator includes projection diagnostics and replay reproduces the same checkpoint.
- Full C++17 build, CTest, sanitizers, install/package and the expanded CI-10 campaign pass before this iteration is accepted.


## Expanded semantic projection experiment — ANA-SRP-01 revision 0.2

A separate C++17 executable, `ana_semantic_projection_experiment`, extends the initial 128D probe with:
- projection dimensions 128D, 256D and 512D;
- isolated direction, predicate, subject, object and event-time perturbations;
- five deterministic fixed-weight seeds (1, 7, 19, 41, 97) per dimension/perturbation;
- a connected two-edge path versus a same-size disconnected chain, retaining the same declared composition rule;
- count-only MLP, projector-only and full semantic-path timing, plus owned-payload memory estimates.

The CSV is emitted as `ana_semantic_projection_experiment.csv` and uploaded by CI-10 as `ana-05-semantic-projection-experiment`. The existing `ana_semantic_encoding_ab.csv` remains the A/B/C matched baseline artifact.

The path probe supplies records explicitly to the projector and neural processor. It tests representation sensitivity to path connectivity; it does not claim that the neural processor performs path search, executes composition, infers new facts or writes to the store. The store remains authoritative.

Resource memory values are capacity-based payload estimates, not RSS. Timing is a small runner-specific microbenchmark. Acceptance and claim limits are specified in [ANA-SRP-01](../research/SEMANTIC_AWARE_PROJECTION_PROTOCOL.md), revision 0.2.


### Expanded experiment validation — 2026-12-03

PR run #113 (`47140919196`) passed CI-01–CI-10 at validated code commit `cb411bb42ba5d3e33209a18efa05315e644e2992`. Full CTest passed 20/20, targeted ASan/UBSan passed 7/7, and CI-10 passed all 3 semantic tests. The 93-row experiment artifact (`15743238044`) was downloaded and inspected.

All 75 controlled perturbations and 15 path comparisons passed across 128D/256D/512D and five deterministic 16-hidden-unit fixed-weight seeds. Mean collisions per perturbation were 4.6/4.0/3.0; mean neural output deltas were 0.007395/0.007340/0.006739. The connected/disconnected path output changed at every tested seed and dimension.

Median timing was approximately 76 ns/cycle for count-only, 9.02–9.51 µs for projection alone, and 11.63–18.59 µs for projection plus semantic-aware MLP. Retained payload estimates were 330 B count-only versus 2,329/3,353/5,401 B. These are tiny-fixture CI-runner measures, not production RSS or performance claims. 128D is the provisional economical reference; no dimension is accepted as optimal. See ANA-SRP-01 revision 0.2 for full tables and limitations.
