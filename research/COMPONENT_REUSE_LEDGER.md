# ANA Component Reuse and Provenance Ledger

**Version:** 0.2  
**Status:** Active provenance and reuse record. HLG reuse is authorized under GPL-3.0; each imported source snapshot remains explicitly pinned.

| Component/source | Candidate capability | Source snapshot | Current assessment | Required before reuse |
|---|---|---|---|---|
| Aberconics GFE | SOE kernel fitting, approximation and diagnostics | Framework main `48228f8c326c0e8546855eb898d374453d705b77` | Strong candidate for numerical substrate | API audit, mathematical tests, build integration, licence/dependency review |
| Aberconics ABERSOE | Augmented SOE memory state and stepping | Same | Strong candidate for flat temporal substrate | State semantics, determinism, numerical stability, checkpoint contract |
| Aberconics hierarchical MIN | Multiple timescales, hierarchy and coupling | Same | Candidate for later ANA hierarchy; not required for initial flat prototype | Cross-level influence, stability, ablation, resource profile |
| Aberconics C ABI | Stable integration boundary | Same | Candidate integration surface | ABI ownership/lifetime, error handling, versioning, thread safety |
| Aberconics M4 persistent hierarchy | Persistent hierarchy handles, multi-level forcing, checkpoint/restore | Branch `m4/persistent-hierarchy-abi-contract`, `93bb57259500cac9c76d954cc233ca60af1cab7f`, PR #11 | Unmerged branch; claims not accepted | Review full diff, CI, tests, benchmark protocol, ABI lifecycle and branch merge status |
| HLG leptograph/relational structures | Typed temporal relation events; operator routing; heterogeneous/Grassmannian geometry; multiroute algebra; metric-aware context; evidence activation; controlled revision | `johnsnowman488-oss/relational-grassmannian-research`, main commit `2e484b162e00ca2d99a9352093c69ddcd136f5f3` | Reuse authorized by user under repository GPL-3.0 (PR #67 merged 2026-11-30); C++17 port/adaptation required because HLG source is Python/NumPy | Preserve notices; inspect per-file/third-party rights; map source semantics to C++ and validate against frozen reference fixtures |
| HLG HLA/HLB | Alternative temporal/relational memory arrangements | Stacked H0/H1 branches | Research hypotheses and branch evidence | Reconstruct full dependency chain; distinguish replay and no-replay conditions |
| HLG learning mechanisms | Prediction, error attribution, SOE eligibility, consolidation | H1 branches | Not required for initial no-learning baseline | Audit mechanism equations, protocol and runtime integration separately |

## Integration principles

1. Do not vendor an entire upstream repository by default.
2. Prefer a narrow adapter around stable, tested APIs.
3. Pin dependencies by immutable commit SHA; never depend on a moving branch name.
4. Record transitive dependencies, build options, compiler standard and licence notices.
5. Keep ANA-owned abstractions separate from upstream types where that reduces coupling.
6. Do not import experimental hierarchy or learning code into the first flat prototype unless the first experiment requires it.
7. Do not duplicate an upstream capability until an interface, performance or licence reason justifies doing so.

## Initial implementation recommendation

Historical ANA-0.2 recommendation (superseded by the current ANA-0.5 disposition below): investigate GFE/ABERSOE first and treat HLG as a requirements source only while licensing was pending. Current plan: HLG is an authorized GPL-3.0 source dependency and the leptograph is a first-class relational subsystem. Defer HLG learning mechanisms and experimental hierarchy until their specific ANA work packages require them.


---

## ANA-0.2 audit disposition — 2026-11-30

### Vector-valued digital memory added to candidate set

Aberconics main provides `gfe::digital`:
- `u` has dimension D;
- `chi` is row-major `[C,D]`;
- each channel has its own decay rate and weight;
- input-driven and negative-feedback forms;
- C++ `step`/`run_sequence` and C ABI step/sequence functions.

**Disposition:** preferred first memory candidate for ANA's vector-valued feature representation, subject to a small integration test. It is not a learner, relation store or persistent hierarchy.

### Clarify separate scalar ABERSOE path

ABERSOE uses scalar `chi[C]` and aggregates `sum(w_i * chi_i)` into one selected state coordinate. Its generic operator callbacks and SOE fitting remain useful, but it is not a drop-in replacement for per-feature vector memory. Optional Oja/Hebbian weight adaptation is not a semantic learning system.

### Persistent hierarchy status correction

Persistent `HierarchicalMIN` C ABI is already in current Aberconics main and was present in the HLG H1 pinned source revision. It provides native-owned scalar-chain state, addressed feedback, state inspection and restore. It has fixed shared `dt`, constrained chain specs, and scalar top-down modulation in the C ABI. It is a baseline/reference, not the final ANA vector hierarchy.

### Compute and adaptation boundaries

- Backend selector: CPU reference available; BLAS/CUDA/HIP/SYCL are scaffolded/unavailable.
- C++ hierarchy renormalisation: kernel convolution/fitting/pruning and diagnostics, not learned structural growth.
- F0: PRUNE/GROW are non-mutating proposals.
- G4.2 branch: vector coupling and adaptive capacity code exist in independent branches; the recorded adaptive campaign produced births but no deaths and no accuracy gain.
- HLG: GPL-3.0 license now present and merged via PR #67; user authorized source reuse under that license. Preserve copyright/license notices and check separately licensed third-party contributions.

**Initial reuse choice:** evaluate `gfe::digital` first, compare against ABERSOE, and keep the persistent scalar hierarchy as a separate reference. No dependency is pinned until ANA-0.3 defines the interface contract and ANA-0.5 passes the integration spike.


---

## ANA-0.3 architecture disposition — 2026-11-30

The architecture contract is documented in `research/ANA_0_3_ARCHITECTURE_SPECIFICATION.md`.

- **First integration spike:** a narrow ANA-owned adapter around Aberconics `gfe::digital`, pending ANA-0.4 numerical review and ANA-0.5 build/API validation.
- **Flat alternative:** one vector-valued temporal-memory bank, explicit ANA-owned relational evidence store and replaceable neural-processing interface.
- **Hierarchical alternative:** multiple vector-memory banks with common pre-step snapshots, explicit bounded vector coupling and measurable cross-level influence. This is an architecture proposal; no unified persistent vector hierarchy is claimed to exist upstream.
- **Relational layer:** HLG-derived leptograph is a first-class ANA subsystem. HLG source reuse is authorized under GPL-3.0 following merged PR #67; use a pinned source snapshot and retain upstream notices. ANA adapters may preserve ANA-specific interfaces without flattening the HLG model.
- **ABERSOE:** retained as a scalar-channel comparator, not treated as a dimension-matched vector-memory alternative.
- **Learning/adaptation:** excluded from the initial deterministic baseline.

At the time of the 2026-11-30 ANA-0.3 entry, HLG PR #67 was still pending. That historical status is superseded: PR #67 merged on 2026-11-30 (merge commit `2e484b162e00ca2d99a9352093c69ddcd136f5f3`), and the user approved HLG reuse under GPL-3.0. No ANA HLG source import or dependency pin is claimed until the integration commit records the exact files and provenance.


---

## Current ANA-0.5 reuse disposition — 2026-12-02

### HLG leptograph — reuse authorized

- Repository: [johnsnowman488-oss/relational-grassmannian-research](https://github.com/johnsnowman488-oss/relational-grassmannian-research).
- License: GNU GPL-3.0, added by PR [#67](https://github.com/johnsnowman488-oss/relational-grassmannian-research/pull/67), merged 2026-11-30.
- Merge/source pin inspected: `2e484b162e00ca2d99a9352093c69ddcd136f5f3`.
- User decision: HLG source reuse is authorized under GPL-3.0. This supersedes the earlier “no source reuse pending licence” disposition.
- Integration requirements: preserve copyright/license notices and attribution; inspect source-file notices and third-party contributions individually; record source file paths, immutable source SHAs, transitive dependencies and modifications. HLG implementation is Python/NumPy, while ANA remains C++17-native, so port/adapt semantics into C++ and use frozen reference fixtures; do not introduce Python as an ANA runtime/build/evaluation dependency.
- The license PR itself notes that repository-level licensing does not retroactively license third-party contributions whose rights are held elsewhere. Do not remove or override such separate notices/terms.

### ANA-0.5 component decisions

- **Relational:** integrate the HLG-derived leptograph as a first-class subsystem, not a generic graph/database substitute. Preserve its native relational semantics and expose an adapter only at the ANA runtime boundary.
- **Temporal:** retain the established SOE update semantics and both memory modes; validate the selected upstream vector-memory implementation against ANA-0.4 references.
- **Neural:** architecture-independent `NeuralProcessor` interface, initially implemented by a small deterministic residual MLP. GRU/LSTM, GNN, Transformer and neural state-space models remain later comparative candidates.
- **Orchestration:** Option C hybrid ownership; component states remain independent, shared execution context coordinates exchanges.
- No claim is made that HLG integration validates all HLG research hypotheses or proves ANA task-level performance.


### HLG source-to-port mapping for ANA-0.5

| HLG source | Semantics to preserve in C++ |
|---|---|
| `src/rgm/relations/schema.py`, `operations.py`, `temporal.py`, `graph.py` | Typed directed events, declared inverse/composition algebra, temporal validity, append-only revisions and functional-predicate conflicts |
| `src/rgm/leptograph/m0.py` | Directed heterogeneous routing operators, factorized maps and declared operator/history laws |
| `src/rgm/leptograph/m1.py` | Basis covariance, metric transport, Grassmannian geometry and operator diagnostics |
| `src/rgm/leptograph/m2.py` | Parallel-route sum/stack distinction, cancellation, route erasure, block network assembly, spectral/transient diagnostics |
| `src/rgm/leptograph/m3/context.py` | Bounded metric-aware context bank, explicit accept/abstain/novel outcomes, repeated novelty and no silent eviction |
| `src/rgm/leptograph/m3/activation.py` | Separate evidence/usefulness/sufficiency and hysteretic activation; missing observation is not negative evidence |
| `src/rgm/leptograph/m3/revision.py` | Drift detection and two-phase candidate promotion with incumbent preservation |

HLG M3 online learning/adaptation remains disabled in ANA-0.5's initial deterministic baseline. The M3 smoke experiment is not task-scale validation.


### HLG port implementation status — 2026-12-02

- First C++17 port slice completed: HLG typed temporal relation-event layer (schema, inverse/composition, temporal validity, append-only events, revision/supersession, functional-predicate conflict detection and read views).
- ANA files: `include/ana_hlg_relations.hpp`, `src/ana_hlg_relations.cpp`; tests: `tests/hlg_relation_port_tests.cpp`.
- Source pin: HLG `2e484b162e00ca2d99a9352093c69ddcd136f5f3`; license: GPL-3.0; CI run #46891305154 SUCCESS.
- This is not the full leptograph port. M0 operator routing, M1 heterogeneous/Grassmannian geometry, M2 multiroute algebra and M3 context/activation/revision remain outstanding. ANA runtime remains C++17-native; no Python runtime dependency.
