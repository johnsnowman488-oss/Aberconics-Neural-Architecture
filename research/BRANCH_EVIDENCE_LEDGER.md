# ANA Upstream Branch Evidence Ledger

**Snapshot date:** 2026-11-30  
**Purpose:** Preserve branch-level evidence and integration lineage. This is an inventory, not an endorsement of every branch or claim.

## Governance rule

HLG branch work is independent of HLG `main` until merged. A PR's base branch matters: stacked PRs must be evaluated with their parent branch and dependency chain. ANA may cite branch evidence with an explicit branch+SHA, but must not describe it as an integrated main-branch capability.

## Repository snapshots

| Repository | Default branch | Pinned snapshot | Notes |
|---|---|---|---|
| [ANA](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture) | main | `3812e636a0c2077ae2a7036c06563be28e4f8a3b` | Initial repository contained LICENSE only before ANA foundation branch |
| [HLG](https://github.com/johnsnowman488-oss/relational-grassmannian-research) | main | `1d0197253cb1c0215d6094a27be82ab04a88541d` | 67 branches visible in snapshot |
| [Aberconics Framework](https://github.com/johnsnowman488-oss/aberconics-framework) | main | `48228f8c326c0e8546855eb898d374453d705b77` | 26 branches visible in snapshot |

## HLG branches and stacked work

| Workstream | Branch | Pinned HEAD | PR/status at snapshot | Evidence treatment |
|---|---|---|---|---|
| Lineage policy | `policy/experiment-lineage-guardrails` | `024f5ee1d31fb78409b4b9b91ef3c31e7786e010` | PR #30 open, base main | Policy proposal; not merged |
| Cross-generation evidence | `research/cross-generation-evidence-ledger-v1` | `7524c3c3e2f7f35520962817baec47653e70bca6` | PR #66 open, base main | Evidence synthesis; branch-only |
| Task 11 runtime profiling | `research/task11-runtime-profiling-v1` | `fd46c8ac2bf0cc0add91c367467e6ffa6b374d02` | PR #63 open, base `research/task11-wave1-protocol-v1-1` | Stacked; preserve base dependency |
| Task 11 Wave 1 protocol | `research/task11-wave1-protocol-v1-1` | `21756a82a619e58b7573d3576f7bff2815b9de3f` | PR #62 open, base `research/task11-campaign-execution-v1` | Stacked protocol |
| Task 11 Wave 2 observed-state | `research/task11-wave2-observed-state-v1` | `ed4fd314a6c5bd072b91f000b81789ac92d1f0f0` | PR #64 open, base `research/task11-runtime-profiling-v1` | Stacked; not standalone main diff |
| H0 shared hierarchy/SOE bridge | `research/h0-shared-hierarchy-contract-soe-bridge` | `cb7315cbe7381ab05c071c3255058c061aeb453d` | PR #47 open, base M4 ledger branch | Stacked implementation contract |
| H1 HLA/HLB workstreams | `research/h1-hla-hlb-five-workstreams` | `e0a2be4bb3c80b42efd993cad4955adc3e8b579a` | PR #48 open, base H0 | Stacked architecture work |
| H1 learning mechanisms | `research/h1-learning-mechanisms` | `84ac60a8bfbf0c527efd59325ccbeefcce14511c` | PR #49 open, base H1 workstreams | Learning implementation proposal |
| H1 learning runtime | `research/h1-learning-runtime-integration` | `ff95c8d3f222a85b5d45a234f69c3922625032fc` | PR #50 open, base H1 workstreams | Runtime integration proposal |
| H1 bAbI learning campaign | `research/h1-babi-learning-campaign-v1-1` | `350bef69403325c3432cbaae3ec98c9b490b7961` | PR #52 open, base H1 runtime | Stacked campaign; inspect protocol/results separately |
| M4 preimplementation ledger | `research/hlg-m4-preimplementation-ledger` | `6341610c49e6cdef85f7a884bf4e1a5192df8aae` | PR #32 open, base main | Preimplementation ledger; not accepted main |
| M4 Job 1 | `m4/job1-p0-p1-implementation` | `db4f98463059f564f3679721ca836793164539fa` | PR #37 open, base M4 ledger | Stacked implementation |
| M4 Job 2 | `m4/job2-p5-architecture-implementation` | `e297b449528ff803017b586277e27abdadc26174` | PR #38 open, base M4 ledger | Stacked implementation |
| M4 Job 3 | `m4/job3-p6-stability-implementation` | `efe43695086a9d38985325ad01f948a10ca14ce4` | PR #39 open, base M4 ledger | Stacked implementation |

## Other HLG branches to triage

The snapshot also contains E-series branches (`e00-foundations`, E01 diagnostics/replication/capacity, E02 event-graph variants), LGDH/LG01 branches, M3 adaptation/benchmark branches, and multiple bAbI protocol/preflight/campaign branches. They are not exhaustively classified here. Their presence is not evidence that each branch is active, valid, or ready for reuse.

## Aberconics Framework source inventory

| Source | Pinned HEAD | Status | ANA treatment |
|---|---|---|---|
| `main` | `48228f8c326c0e8546855eb898d374453d705b77` | Default branch | Primary candidate for API/build audit |
| `m4/persistent-hierarchy-abi-contract` | `93bb57259500cac9c76d954cc233ca60af1cab7f` | PR #11 open against main | Independent branch; not accepted dependency |
| `fix/bounded-top-down-modulation` | `e84fac73eb5f63cd27c940730681e0f450bfc9ad` | Branch visible | Needs separate evidence/status audit |

The upstream C++ core describes GFE, ABERSOE, hierarchical MIN, C ABI, tests and benchmarks. The inspected CMake configuration uses C++17. This is an observation from the pinned main snapshot, not a requirement that ANA must use C++17 forever.

## Evidence limits and follow-up

- This inventory is a snapshot dated 2026-11-30; branch heads and PR states can change.
- PR state does not establish scientific validity.
- Some branches are stacked. Their cumulative diff must not be mistaken for the head branch's independent contribution.
- HLG code-reuse licence status was not established in this inspection. Do not copy HLG implementation code until verified.
- Aberconics M4 branch-reported benchmark claims require independent audit before adoption.
- Next audit: read branch-specific ledgers, protocol freezes, CI artifacts and relevant implementation diffs for only the components ANA may need in ANA-1.
