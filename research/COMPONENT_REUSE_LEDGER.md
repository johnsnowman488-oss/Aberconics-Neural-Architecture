# ANA Component Reuse and Provenance Ledger

**Version:** 0.1  
**Status:** Investigation only; no upstream implementation is yet an accepted dependency.

| Component/source | Candidate capability | Source snapshot | Current assessment | Required before reuse |
|---|---|---|---|---|
| Aberconics GFE | SOE kernel fitting, approximation and diagnostics | Framework main `48228f8c326c0e8546855eb898d374453d705b77` | Strong candidate for numerical substrate | API audit, mathematical tests, build integration, licence/dependency review |
| Aberconics ABERSOE | Augmented SOE memory state and stepping | Same | Strong candidate for flat temporal substrate | State semantics, determinism, numerical stability, checkpoint contract |
| Aberconics hierarchical MIN | Multiple timescales, hierarchy and coupling | Same | Candidate for later ANA hierarchy; not required for initial flat prototype | Cross-level influence, stability, ablation, resource profile |
| Aberconics C ABI | Stable integration boundary | Same | Candidate integration surface | ABI ownership/lifetime, error handling, versioning, thread safety |
| Aberconics M4 persistent hierarchy | Persistent hierarchy handles, multi-level forcing, checkpoint/restore | Branch `m4/persistent-hierarchy-abi-contract`, `93bb57259500cac9c76d954cc233ca60af1cab7f`, PR #11 | Unmerged branch; claims not accepted | Review full diff, CI, tests, benchmark protocol, ABI lifecycle and branch merge status |
| HLG leptograph/relational structures | Typed relational organisation, identity, context, composition, provenance | HLG branches individually pinned in branch ledger | Architecturally relevant; code reuse not cleared | Establish licence; audit representation, mutation semantics, provenance and task evidence |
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
