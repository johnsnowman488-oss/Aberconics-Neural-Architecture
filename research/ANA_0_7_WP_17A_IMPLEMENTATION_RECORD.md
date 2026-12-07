# ANA-0.7 WP-17A implementation and validation record

**Protocol:** `ANA-07-WP17-ENG-01 v1.0`  
**Stage:** WP-17A — canonical evidence/assertion/revision graph  
**Disposition:** `IMPLEMENTATION_PASS` for the bounded WP-17A engineering scope  
**Branch / PR:** `ana-0.7/wp-16-exit-wp-17-context`, [PR #14](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/14)  
**Tested runtime commit:** `32b07ca80974832223b5fa9ea7420243688f9907`  
**HLG design pin:** `johnsnowman488-oss/relational-grassmannian-research` main `2e484b162e00ca2d99a9352093c69ddcd136f5f3`

## Implemented

- Added `ana::hlg::EvidenceGraph` in `include/ana_hlg_context.hpp` and `src/ana_hlg_context.cpp`, using the canonical `ana::world::SyntheticWorld`, `EvidenceRecord`, `FactRecord`, `EventRecord` and `RevisionRecord` contracts without modifying them.
- Added world/schema/fingerprint-bound evidence, assertion and revision references. Revision references retain their exact source evidence reference, supplied access class and a per-record reproducibility digest.
- Access classes are supplied per evidence record by the trusted host. Missing or extra access-class assignments fail closed. This layer does not authenticate the host or independently establish dataset split membership.
- Encounter observation sequences are supplied by the trusted host for every assertion and revision. Missing or extra sequence entries fail closed; sequence is never inferred from event time, observation time, ID or vector position.
- Added deterministic forward and reverse lineage indexes for direct assertion supersession and revision target → revision → replacement edges. Query results are sorted and stable; the index symmetry verifier checks both directions.
- Added as-of assertion selection by encounter sequence, half-open fact-validity checks, and revision as-of selection. Event time is retained as its own coordinate and is not compared to world time without a declared mapping.
- Existing `SyntheticWorld::validate()` remains authoritative for world schema, evidence references, target/replacement kind, direct supersession and revision integrity. No second fact schema was introduced.
- Added `ANA_WP17A_Evidence_Graph` regression coverage and a dedicated full-build workflow at `.github/workflows/ana-07-wp17a-evidence-graph.yml`.

## Validation evidence

- CI run: [47861587193](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47861587193) — SUCCESS.
- C++17 Release configure and all-target build: passed.
- Complete CTest suite: **31/31 passed**, including the new WP-17A test and existing ANA-0.6/WP-16/WP-18A regressions.
- Build/test artifact: [16078578778](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47861587193/artifacts/16078578778), SHA-256 `65fe3b47a089370d011982b397b8404a6e3a9eecfd1b1c74eeaf60ccda9181a4`.
- The final tested source commit is `32b07ca80974832223b5fa9ea7420243688f9907`. Later documentation-only commits must not be described as the tested runtime commit.

## Limits carried forward

- Per-record and world fingerprints in this adapter use deterministic FNV-1a reproducibility digests; they are **not cryptographic integrity hashes** and do not replace WP-16 SHA-256 artifact verification.
- The graph is a deterministic in-memory index over the immutable canonical world snapshot. It does not add a separate persistent journal or multi-writer merge/recovery protocol.
- Trusted access classes and observation sequences are host inputs; the adapter enforces completeness/consistency but is not an authentication or split-membership oracle.
- Event time, observed time, world validity time and encounter sequence remain separate. No cross-clock mapping is invented.
- Context/trajectory derivation, explicit context decisions, bounded context assembly, contradiction/ambiguity handling and correction-driven invalidation are WP-17B, not WP-17A capabilities.

## Gate decision

**WP-17A engineering gate: PASS.** The evidence above supports the canonical graph/reference/lineage and temporal-selection slice under the frozen protocol. Proceed to WP-17B. WP-18B remains gated until WP-17B acceptance evidence is also recorded. No HLG runtime was imported, no neural learning or optimiser updates were enabled, and no scientific claim was promoted.
