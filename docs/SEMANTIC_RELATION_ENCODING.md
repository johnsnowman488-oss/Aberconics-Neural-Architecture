# ANA-0.5.x Semantic Relational Encoding

**Status:** CI-01–CI-10 PASS at `4cca58665f883b5c77749accf1bcc8213208a733`; PR review/merge pending  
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
