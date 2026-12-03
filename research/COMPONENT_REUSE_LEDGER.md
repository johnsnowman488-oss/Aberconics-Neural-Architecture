# ANA Component Reuse and Provenance Ledger

**Version:** 0.1  
**Status:** Mixed disposition. HLG relational semantics are authorised for scoped GPL-3.0 reuse; Aberconics vector-memory source has been audited and ANA maintains an independently authored/reference-equivalent implementation. No external runtime library is currently linked.

| Component/source | Candidate capability | Source snapshot | Current assessment | Required before reuse |
|---|---|---|---|---|
| Aberconics GFE | SOE kernel fitting, approximation and diagnostics | Framework main `48228f8c326c0e8546855eb898d374453d705b77` | Strong candidate for numerical substrate | API audit, mathematical tests, build integration, licence/dependency review |
| Aberconics ABERSOE | Augmented SOE memory state and stepping | Same | Strong candidate for flat temporal substrate | State semantics, determinism, numerical stability, checkpoint contract |
| Aberconics hierarchical MIN | Multiple timescales, hierarchy and coupling | Same | Candidate for later ANA hierarchy; not required for initial flat prototype | Cross-level influence, stability, ablation, resource profile |
| Aberconics C ABI | Stable integration boundary | Same | Candidate integration surface | ABI ownership/lifetime, error handling, versioning, thread safety |
| Aberconics M4 persistent hierarchy | Persistent hierarchy handles, multi-level forcing, checkpoint/restore | Branch `m4/persistent-hierarchy-abi-contract`, `93bb57259500cac9c76d954cc233ca60af1cab7f`, PR #11 | Unmerged branch; claims not accepted | Review full diff, CI, tests, benchmark protocol, ABI lifecycle and branch merge status |
| HLG leptograph/relational structures | Typed relational organisation, identity, context, composition, provenance | HLG main licence merge 2e484b162e00ca2d99a9352093c69ddcd136f5f3 | Scoped GPL-3.0 reuse authorised; first ANA C++ semantics port is in progress | Preserve notices; verify selected contributors' authority; pin exact source commit for copied implementation |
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

Investigate GFE and ABERSOE first. Define a minimal temporal-memory adapter and test it against upstream behavior. Treat HLG as the source for a relational contract and evidence review, not yet as a code dependency. Defer hierarchical MIN, M4 persistent hierarchy and H1 learning mechanisms until the flat architecture has a clear need for them.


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
- HLG: no source licence found; code reuse prohibited pending permission.

**Initial reuse choice:** evaluate `gfe::digital` first, compare against ABERSOE, and keep the persistent scalar hierarchy as a separate reference. No dependency is pinned until ANA-0.3 defines the interface contract and ANA-0.5 passes the integration spike.


---

## ANA-0.3 architecture disposition — 2026-11-30

The architecture contract is documented in `research/ANA_0_3_ARCHITECTURE_SPECIFICATION.md`.

- **First integration spike:** a narrow ANA-owned adapter around Aberconics `gfe::digital`, pending ANA-0.4 numerical review and ANA-0.5 build/API validation.
- **Flat alternative:** one vector-valued temporal-memory bank, explicit ANA-owned relational evidence store and replaceable neural-processing interface.
- **Hierarchical alternative:** multiple vector-memory banks with common pre-step snapshots, explicit bounded vector coupling and measurable cross-level influence. This is an architecture proposal; no unified persistent vector hierarchy is claimed to exist upstream.
- **Relational layer:** ANA-owned minimal typed/provenance-bearing store. HLG informs requirements only; no HLG source imported.
- **ABERSOE:** retained as a scalar-channel comparator, not treated as a dimension-matched vector-memory alternative.
- **Learning/adaptation:** excluded from the initial deterministic baseline.

No dependency is pinned and no benchmark has been run. HLG GPL-3.0 alignment is proposed in HLG PR #67; licence status remains pending merge and contributor-rights review.


---

## ANA-0.5 reuse authorisation update — 2026-12-02

### HLG leptograph: reuse authorised

HLG PR #67 merged on 2026-11-30 as 2e484b162e00ca2d99a9352093c69ddcd136f5f3. HLG main now declares GNU GPL-3.0 and contains the canonical root LICENSE. ANA also declares GPL-3.0. The earlier "no licence / do not copy" disposition is superseded for HLG material covered by the repository licence. This is not a blanket guarantee over third-party contributions: preserve original notices and verify contributor rights/attribution for selected source.

Initial reuse scope:
- HLG src/rgm/relations/graph.py: append-only typed relation events, stable event IDs, supersession links and temporal validity.
- HLG src/rgm/relations/schema.py: explicit inverse/composition rules and functional-predicate declarations.
- HLG src/rgm/relations/temporal.py: half-open validity interval semantics.
- HLG src/rgm/leptograph/m0.py–m2.py: directed routing/composition and operator diagnostics are relevant later; not required in the first relational-store spike.

ANA implements the runtime in C++17 rather than introducing a Python runtime dependency. The first implementation uses HLG semantics as a narrow port/design basis and preserves attribution in THIRD_PARTY_NOTICES.md. Pin HLG main licence baseline at merge commit 2e484b162e00ca2d99a9352093c69ddcd136f5f3; record the exact later source commit used if implementation source changes.


## Current ANA-0.5 source disposition — 2026-12-02

| Source | Exact source pin | ANA disposition |
|---|---|---|
| Aberconics gfe::digital | 48228f8c326c0e8546855eb898d374453d705b77 | API/equations audited. ANA's ana_memory is a separately maintained implementation of the same explicit-Euler vector update contract with additional non-negative-weight validation. SoeTemporalAdapter wraps ANA code; no upstream binary/library dependency is linked yet. |
| HLG relational semantics | GPL-3.0 licence merge 2e484b162e00ca2d99a9352093c69ddcd136f5f3; selected relation source requires its own exact source pin before source copying | Scoped reuse authorised. Current relational store is an ANA C++ implementation of selected semantics, not a wholesale HLG import. Preserve attribution and provenance checks. |

Older table rows are historical audit findings. This current disposition governs present work. Licence authorisation does not mean source was copied or that every HLG contributor's rights have been independently verified.


## ANA-0.5 current implementation evidence — 2026-12-02

At ANA branch commit `15869919a08a191995b0097ed9e7a492bb3d8f29`, CI-01–CI-09 passed in run `46900853301`. ANA's SOE adapter wraps ANA's own C++ implementation; it does not link or vendor the Aberconics Framework runtime. The current relational store is an ANA C++ implementation of selected HLG semantics, not a wholesale source import. HLG GPL-3.0 permission is established at repository level; exact copied-file provenance/rights review remains required before copying additional source. No additional HLG source files are copied by this implementation checkpoint.


## HLG source pin and provenance — 2026-12-02

The C++ relational subsystem is a semantic port; the following Python source files were inspected at HLG commit `2e484b162e00ca2d99a9352093c69ddcd136f5f3` (GPL-3.0 repository snapshot):

| Source file | Blob SHA at pinned snapshot | Last path commit |
|---|---|---|
| `src/rgm/relations/graph.py` | `57437e9ff577597beff9fa1002b3a00ca9b54dc0` | `d3b7c015477dd77d4f82864475ceb459fa84d57a` |
| `src/rgm/relations/schema.py` | `cd8d05dd78cdc981f52cbcdf4dc070393db831a5` | `c036613c538c5e16ad49b560e142d5304048ebac` |
| `src/rgm/relations/temporal.py` | `159bf7ea102611f8352bef9df5ca43ef79a2e217` | `8d03a910be9ee1e63aa28872ec4b913ae51eaf92` |
| `LICENSE` | `f288702d2fa16d3cdf0035b15a9fcbc552cd88e7` | snapshot root |

GitHub path history attributes the listed relation-source commits to `johnsnowman488-oss`. This records the provenance evidence available for the selected files; it is not a legal opinion or a blanket claim about every file/contributor in HLG. No HLG Python runtime is linked into ANA.


---

## ANA-0.5 merged implementation and ANA-0.6 architecture freeze — 2026-12-03

### Current implemented temporal memory

ANA currently implements an ANA-owned **flat vector-valued SOE temporal-memory bank**. Its state is a vector (u\in\mathbb{R}^{D}) and channel-by-feature traces (\chi\in\mathbb{R}^{C\times D}). The C channels have separate exponential decay/weight parameters but share one flat bank; they are not separate hierarchy levels. Both input-driven and negative-feedback modes are retained. The adapter wraps ANA's own C++ implementation; it does not link the Aberconics Framework runtime as an external library.

The audited Aberconics `gfe::digital` source pin remains `48228f8c326c0e8546855eb898d374453d705b77`; it is an API/equation reference. The ANA implementation is not represented as a vendored upstream binary.

### Hierarchy disposition

- Persistent Aberconics `HierarchicalMIN` is a distinct scalar-chain reference, not ANA's current vector memory.
- A persistent multi-level vector SOE hierarchy is **not implemented**.
- Cross-level coupling, level-specific vector banks, adaptive depth, conditional activation, pruning and growth are **not part of ANA-0.6**.
- The current decision is to retain flat SOE as the reference while the experimental infrastructure is built. A later hierarchy experiment must have a separate hypothesis and compare against flat SOE with matched total trace elements, information access and compute, plus measurable cross-level influence and stability evidence.

### ANA-0.6 implications

The experiment interfaces should model the temporal processor as a replaceable component with explicit configuration and state dimensions, but the 0.6 baseline instantiates only the current flat bank. C/D sweeps test channel/dimension scaling within that bank; they must not be labelled hierarchy-depth sweeps. The runner and task contracts should not hard-code hierarchy concepts into the common world/task model.

ANA-0.5 merged-mainline evidence is recorded at `70723a5332eae4efc3470365c16982237c5469cf`. This supersedes earlier rows that describe HLG reuse as prohibited/pending or ANA-0.5 runtime as not yet implemented; those rows remain historical audit snapshots. Current HLG reuse remains scoped to the GPL-3.0-authorised semantics and recorded provenance/notice obligations.
