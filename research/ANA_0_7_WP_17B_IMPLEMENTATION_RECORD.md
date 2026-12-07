# ANA-0.7 WP-17B implementation and validation record

**Protocol:** `ANA-07-WP17-ENG-01 v1.0`  
**Stage:** WP-17B — immutable context/trajectory derivation and correction invalidation  
**Disposition:** `IMPLEMENTATION_PASS` for the bounded WP-17B engineering scope  
**Branch / PR:** `ana-0.7/wp-16-exit-wp-17-context`, [PR #14](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/14)  
**Tested runtime commit:** `26272953a58b6e41e92729edba28bfe870d33cc2`  
**CI run:** [47864264693](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47864264693)  
**HLG design pin:** `johnsnowman488-oss/relational-grassmannian-research` main `2e484b162e00ca2d99a9352093c69ddcd136f5f3`

## Implemented

- Added `ana::hlg::ContextLedger`, `ContextRecord`, `TrajectoryRecord`, `ContextDecision` and append-only `DerivedInvalidation` records in `include/ana_hlg_derivation.hpp` and `src/ana_hlg_derivation.cpp`.
- Context records bind world identity, query/stream, schema, derivation policy/version, producer, ANA source revision, HLG design pin, as-of encounter sequence, world validity time, candidate-set digest, content digest, selected/excluded references, counters and decision diagnostics.
- Contexts retain exact transitive assertion and revision references plus the corresponding source evidence references. Access-class restrictions and as-of visibility are applied to transitive lineage as well as direct candidates. Incomplete or disallowed lineage yields ABSTAIN or CAPACITY_EXCEEDED rather than a silently incomplete ACCEPT.
- Predicate compatibility is explicit and caller-declared under the named schema/policy: distinct values for declared functional predicates produce CONFLICT; multiple distinct alternatives for declared singular predicates produce AMBIGUOUS. Missing required predicates produce NOVEL only when a novelty policy is explicitly named; otherwise ABSTAIN.
- Added deterministic candidate selection and caller-supplied candidate, byte-accounting and work-unit bounds. Excluded candidates, paths and lineage nodes are recorded with reasons; incomplete evaluation yields CAPACITY_EXCEEDED.
- Added ordered trajectory witness paths with typed edge labels. Multiple witness paths remain separately addressable; trajectory lineage carries exact assertion, revision and evidence references. Paths are caller-supplied and are not inferred, coalesced or learned.
- Added correction-driven invalidation. Given an affected assertion and its source revision, every stored context/trajectory whose transitive assertion lineage contains that assertion receives an append-only invalidation event. Original records are neither mutated nor deleted; a new as-of request creates a distinct derived record.
- Added deterministic replay checks for context and trajectory identities, and new-as-of derivation checks.
- Added full regression target `ANA_WP17B_Context_Derivation`; the dedicated workflow runs both WP-17A and WP-17B tests plus the complete repository suite.

## Validation evidence

- CI run: [47864264693](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47864264693) — SUCCESS.
- C++17 Release configuration and all-target build: passed.
- Complete CTest suite: **32/32 passed**, including `ANA_WP17A_Evidence_Graph`, `ANA_WP17B_Context_Derivation` and all existing ANA regression tests.
- Build/test artifact: [16079718309](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47864264693/artifacts/16079718309), SHA-256 `ca09988c1320f73a6bca5be4514ebdad09a92e7481c54f7e5c64bbe19dae0f14`.
- Final tested source commit: `26272953a58b6e41e92729edba28bfe870d33cc2`. The CI run is tied to this exact commit.
- The final WP-17B build emitted no warnings from the new WP-17 source files. Existing misleading-indentation warnings remain in `ana_checkpoint.cpp` and `ana_protocol.cpp`.

## Explicit limits

- Context and trajectory records plus invalidation events are append-only within the in-memory `ContextLedger`; persistent serialization, restart recovery, cross-process replay and multi-writer merge are not implemented here.
- Replay tests establish deterministic re-derivation from the same immutable world/request, not persistence or recovery across process restarts.
- FNV-1a values are deterministic reproducibility digests, **not cryptographic integrity hashes**. WP-16 SHA-256 artifact verification remains authoritative.
- Byte accounting is a deterministic estimate of reference/payload bytes, not measured memory use or operation-local peak RSS.
- Access classes and observation sequences are trusted-host inputs. The layer checks completeness and enforces the supplied values; it is not authentication or a dataset split-membership oracle.
- World validity time and encounter sequence are used in their own coordinates. Event time is not compared with world time; cross-clock conversion is not implemented and no implicit mapping is inferred.
- Predicate cardinality/compatibility policy is caller-declared and versioned by request metadata; no ontology or automatic functional-predicate discovery is claimed.
- Trajectory paths are explicit witness inputs. No path search, embedding similarity, summarisation, learned trajectory inference or neural update is performed.
- Novelty is a policy-scoped candidate decision, not a scientific claim that a fact is objectively new.

## Gate decision

**WP-17B engineering gate: PASS** for the bounded implementation above. Together with the WP-17A pass record, the WP-17 acceptance evidence required by the frozen protocol is now recorded. The WP-18B dependency gate is therefore satisfied, but WP-18B implementation has **not** been started in this change. No HLG runtime/source was imported, no neural learning or optimiser update was enabled, and no scientific claim was promoted.
