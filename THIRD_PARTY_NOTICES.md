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


## HLG-derived semantic reference snapshot — 2026-12-02

ANA's C++ relational implementation is a semantic port of selected HLG relation/schema/temporal concepts. Reference repository: \`johnsnowman488-oss/relational-grassmannian-research\`; licence: GPL-3.0; pinned commit: \`2e484b162e00ca2d99a9352093c69ddcd136f5f3\`.

Selected source blobs at that commit:
- \`src/rgm/relations/graph.py\`: \`57437e9ff577597beff9fa1002b3a00ca9b54dc0\`
- \`src/rgm/relations/schema.py\`: \`cd8d05dd78cdc981f52cbcdf4dc070393db831a5\`
- \`src/rgm/relations/temporal.py\`: \`159bf7ea102611f8352bef9df5ca43ef79a2e217\`
- \`LICENSE\`: \`f288702d2fa16d3cdf0035b15a9fcbc552cd88e7\`

The selected file histories attribute the relevant source commits to \`johnsnowman488-oss\`. These hashes and histories provide a reproducible source reference; they are not a legal opinion or a claim that all HLG repository files have identical authorship. ANA does not import or link the HLG Python runtime.
