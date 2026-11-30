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
