# Third-party notices and reuse provenance

## Hybrid Leptograph (HLG) — relational semantics

Repository: https://github.com/johnsnowman488-oss/relational-grassmannian-research  
Licence: GNU General Public License v3.0 (GPL-3.0)  
Licence change: HLG PR #67, merged 2026-11-30 as 2e484b162e00ca2d99a9352093c69ddcd136f5f3.

ANA's initial C++ relational subsystem is a narrow implementation/port of concepts in HLG:
- src/rgm/relations/graph.py — typed directed relation events, stable IDs, append-only revisions and supersession links;
- src/rgm/relations/schema.py — declared inverse/composition rules and functional predicates;
- src/rgm/relations/temporal.py — half-open validity intervals.

The initial ANA spike is independently expressed in C++17 and does not copy HLG Python files or depend on its runtime. Preserve this notice and the GPL-3.0 repository licence for distributed derivative/ported work. Verify contributor provenance and any file-level notices before copying additional HLG source.

See the upstream repository's LICENSE and the ANA research/COMPONENT_REUSE_LEDGER.md for the current reuse scope.
