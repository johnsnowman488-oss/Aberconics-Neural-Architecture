# ANA Upstream Branch Evidence Ledger

**Snapshot date:** 2026-12-03  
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


---

## ANA-0.2 refresh — current component and branch status (2026-11-30)

### Aberconics mainline correction

Current Aberconics main is pinned at `48228f8c326c0e8546855eb898d374453d705b77`. It includes both:
- vector-valued `gfe::digital` memory and its C ABI (`gfe_c_digital_step`, `gfe_c_digital_run_sequence`);
- persistent scalar custom-chain `HierarchicalMIN` handles (`gfe_c_hierarchy_create/step/get_state/restore`).

The HLG H1 campaign's pinned Aberconics commit `2539df6bda7ef3c9dd7c707abe26eff8bdbb59de` already includes the persistent hierarchy handle API. Current main is four commits ahead of that pin; the comparison changes are in `hierarchical_min.cpp` and its unit tests.

PR #11 remains open/draft, but it is based on an older main SHA. A current main-to-PR-head comparison shows the remaining branch-only change is a documentation update; the persistent runtime implementation is already present in main. Do not describe PR #11 as the only source of the implementation.

### Aberconics experimental branches

| Branch | Pinned HEAD | Relation to main | Evidence treatment |
|---|---|---|---|
| `f/vectorized-cpp-digital-abi` | `4076101a304f43c4ccec52bf3242aa3bb0500b48` | 27 commits ahead, 50 behind | Independent/diverged vector-hierarchy orchestration work; not mainline |
| `g4.2/adaptive-hierarchy-depth-sweep` | `698984885e199ed22b5fd12cd24567bc1a888ef7` | 26 ahead, 50 behind | Independent G4.2 branch; not mainline |
| `g42/longer-epoch-candidate-checks` | `1f2adf9f3cca5f279b400d368f7e6aa406e784c2` | 32 ahead, 50 behind; 5 commits ahead of the vectorized branch | Stacked/diverged follow-up; 12-epoch static candidate check, not an accepted mainline component |
| `fix/bounded-top-down-modulation` | `e84fac73eb5f63cd27c940730681e0f450bfc9ad` | 3 ahead, 49 behind | Old divergent fix branch; inspect its exact patch before cherry-pick |
| `m4/persistent-hierarchy-abi-contract` | `93bb57259500cac9c76d954cc233ca60af1cab7f` | PR #11 open/draft; implementation now in main | Remaining PR delta is documentation against stale base |

The G4.2 corrected campaign is reported in its Step_Context as an 18-job concurrent H×C×D validation screen. Its adaptive follow-up recorded 24 births and zero deaths; accuracy was effectively neutral and compute increased. A newer code path has an explicit 1% relative prune-candidate condition, but the recorded campaign did not demonstrate a death. The longer-epoch branch runs three static candidates to 12 epochs and disables prune/grow.

### HLG licence and stacked branch reminder

The HLG repository metadata reports no declared licence, and the inspected root tree has no LICENSE/COPYING file. Do not copy HLG source code into ANA absent permission.

The H0/H1/Task 11 branches remain independent unmerged work. PR #47 → #48 → #49/#50 → #52 is a stacked hierarchy/learning chain; PR #50 currently reports `mergeable=false`. Task 11 PR #62 → #63 → #64 is a separate stacked chain. PR #66 is an open evidence-ledger PR against main. Their results can inform ANA only with branch, commit, protocol and claim boundaries recorded.

### Vector-memory versus hierarchy distinction

The current mainline vector-valued digital memory is a single-level step/sequence API. The persistent hierarchy handle is a separate scalar custom-chain API. The N-level vectorized director and its G4.2 campaign live on diverged branches. ANA must not assume that current main already offers a unified persistent vector-valued hierarchy.


### ANA integration state update

ANA foundation PR #1 has since merged to `main` as `1192acbccc8c1834fd41b0cb095db978a0b0597f`. The ANA-0.2 audit and ledger refinements are carried separately on `research/ana-0-2-upstream-audit`, proposed by draft PR #2. The original merged foundation history is preserved.


---

## ANA-0.3 lineage and licence update — 2026-11-30

### ANA mainline

- ANA-0.2 PR #2 merged to `main` as `20354341d62a1329a45d024c07163e53bf748133`.
- ANA-0.3 architecture specification is proposed on branch `research/ana-0-3-architecture-spec`, initially based on that merge commit.
- ANA-0.3 specification commit: `8226f593db1bdc0baab42777acafce41cfbd9c5c`.
- This branch contains documentation/specification only; no implementation, dependency pin or experiment.

### HLG licence proposal

- HLG `main` snapshot used for the licence change: `1d0197253cb1c0215d6094a27be82ab04a88541d`.
- Branch: `governance/gpl-3.0-license`.
- PR #67 adds the canonical GNU GPL-3.0 text as a one-file governance change.
- PR #67 is open and not merged as of this ledger update. Do not describe HLG as already GPL-3.0 licensed until merge is confirmed.
- Repository-level licence alignment does not by itself prove that every third-party contribution is controlled by the repository owner. Review contribution provenance/authority where relevant.
- Until the licence change is merged and the rights position is clear, do not copy HLG source into ANA. ANA-0.3 does not import HLG code.


---

## ANA-0.5 HLG licence and source update — 2026-12-02

- HLG PR #67 (governance/gpl-3.0-license) merged on 2026-11-30; merge commit 2e484b162e00ca2d99a9352093c69ddcd136f5f3.
- HLG main repository metadata reports GPL-3.0; root LICENSE contains GNU GPL v3. The old entries above are historical snapshots and are superseded on licence status by this update.
- HLG source selected for the first relational port: src/rgm/relations/graph.py, schema.py and temporal.py; concepts include typed directed facts, event IDs, provenance, append-only revisions/supersession, schema-declared composition and half-open temporal validity.
- HLG leptograph/m0.py–m2.py are later routing/operator candidates, not required runtime dependencies for the first flat reference.
- Reuse is authorised under GPL-3.0 for material whose contributors have authority to license it. Preserve attribution and notices; repository-level licensing does not cure third-party provenance issues.
- ANA implementation remains C++17 and CPU-first. The first port does not import HLG Python experiment tooling.
- ANA-0.5 branch research/ana-0-5-contracts-runtime is the active contract/runtime implementation branch, based on research/ana-0-5-integrated-architecture at 09b5e696f0a666e1ea9b2281f72707e4b77d1d79.


## ANA-0.5 runtime branch update — 2026-12-02

- Active branch: research/ana-0-5-contracts-runtime; pre-runtime CI head f09b8dc43cc9a179a4241a14de26a32fb9eee649.
- CI run 46891758538: CI-01, CI-03 and CI-04 all SUCCESS. CI-02 and CI-05–CI-09 have not yet run.
- WP-01/WP-02/WP-05 initial implementation commit: e47c5fc44d1fb15b7ebe889e483708afd853f76e. New tests are pending CI; no acceptance is implied.
- Aberconics gfe::digital source audited at 48228f8c326c0e8546855eb898d374453d705b77; ANA temporal adapter wraps ANA's own ana_memory implementation, not a linked upstream library.
- HLG GPL-3.0 authorisation is current for scoped source; preserve older no-licence entries above as historical snapshots only.


## ANA-0.5 contracts/runtime acceptance evidence — 2026-12-02

- Branch: `research/ana-0-5-contracts-runtime`.
- Acceptance checkpoint SHA: `15869919a08a191995b0097ed9e7a492bb3d8f29`.
- Integrated CI run `46900853301`: CI-01–CI-09 all SUCCESS.
- WP-01/WP-02/WP-05 initial code and tests; WP-06 checkpoint/replay core; WP-07 seven-condition ablation; WP-08 resource/sanitizer/package evidence.
- Sanitizer-discovered relational fix: predecessor facts remain superseded after a later revision is deactivated. Tests no longer rely on `assert`, so Release builds execute the checks.
- Resource artifact covers D={1,4,16}, C={1,2,4}, 20,000 SOE steps/cell.
- CI-09 targeted ASan/UBSan component/runtime tests and CMake install smoke passed. HLG contributor provenance and exact source pin remain open; no blanket legal or capability claim is made.
- ANA-0.6 is not authorised: WP-03 full semantics, WP-05 richer relational context contract, WP-06 complete trace/hash contract and remaining acceptance reviews remain open.


## ANA-0.5 current branch evidence — 2026-12-02

- PR #7: `https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/7`; open, draft, mergeable, base `main`.
- Actual PR head branch: `research/ana-0-5-contracts-runtime`; final PR head `0d2a79b81931f7d86b7eb9511e60a5aee1be8449`; implementation commit `18f26c856df9ccc15b5bf7762a0ff33ffef781ab`.
- `research/ana-0-5-roadmap-and-runtime` is a separate branch and is not PR #7's head. `research/ana-0-5-integrated-architecture` is also a distinct branch in the development lineage.
- Push run #67 (`46911413033`) and PR run #68 (`46911429699`) both completed all nine ANA-0.5 campaigns successfully.
- Final retained artifact set is listed in the ANA-0.5 integration plan section 8.3.
- PR remains draft; no merge was performed. ANA-0.6 has not been started.


---

## ANA-0.5 merged-mainline and ANA-0.6 planning correction — 2026-12-03

The authoritative current ANA mainline is `70723a5332eae4efc3470365c16982237c5469cf`. ANA-0.5 PR #7 has been squash-merged and closed. Its final merged implementation and documentation were revalidated by push run #71 (`46913435095`) and PR run #72 (`46913460426`), with CI-01–CI-09 successful; additional PR workflow #121 (`46913460676`) passed.

Earlier entries in this ledger that state PR #7 is open/draft/unmerged, that ANA-0.5 is still on a working branch, or that the runtime has not been accepted are historical snapshots and are superseded by the merged mainline. The bounded acceptance and artifact limitations are recorded in `research/ANA_0_5_INTEGRATION_PLAN.md`.

ANA-0.6 is now in planning/design review only. Its proposed work and task design are documented in `research/ANA_0_6_DEVELOPMENT_PLAN.md` and `research/ANA_0_6_SYNTHETIC_TASK_SPEC.md`. The architecture is frozen to one flat vector SOE bank for 0.6. The exponential channels are not hierarchy levels. No hierarchical vector SOE, adaptive depth, pruning or growth is implemented or included in this stage. ANA-E1 and learning-enabled campaigns remain separately gated.


## ANA-0.6 accepted design and WP-09 first implementation — 2026-12-03

- PR #9 merged to `main` at `41c77fd3922aaf107fb2ce2f4fc8f6809c7f7a8d`; PR #8 was reconciled as a two-parent merge onto that baseline before further work.
- PR #8 branch: `docs/ana-0-6-planning-ledger`; implementation head at this checkpoint: `63955cb77053c18502708446dfe2140f7c8be326`.
- Accepted design record: `research/ANA_0_6_DESIGN_DECISIONS.md`. Semantic-aware neural input is the only neural pathway; no count-only neural variant/comparison. Fixed projection and typed sidecar are available with the unchanged numeric observation/temporal input; learning remains disabled and Store remains authoritative.
- WP-09 first increment adds C++17 ExperimentRunner, validated config, injected task/architecture/evaluator/artifact-sink interfaces, run manifest, separated JSONL outputs and phase timings.
- CI-10 run `47147134151` SUCCESS on `63955cb77053c18502708446dfe2140f7c8be326`; CTest lifecycle test and standalone smoke passed. Artifact `15746811899` uploaded; digest `sha256:8f5e752c6daa2d44488b6f8af06b64c4ecad5cb19be7873ffa17f5cf3ac82d94`.
- WP-09 is **in progress**, not complete. Full regression, sanitizer/package campaign and further lifecycle/recovery acceptance remain pending. ANA-E1, learning, hierarchy and projector optimisation remain deferred.


## ANA-0.6 WP-09 validation checkpoint — 2026-12-03

- PR #8 remains open/draft on `docs/ana-0-6-planning-ledger`; no merge performed. PR #9 is merged to `main`; PR #8 branch is based on current `main` (compare reports zero commits behind).
- Code-validation commit: `03abd09c51bf713ea98dcc23f2e7df6814415e80`. Subsequent commits `076925ec7fe9d618454ba4763bbbcdb36fa263a8` and `c286e9fd9f6215536c64065b4886b03da984b2e9` clarify matched neural input access in docs only.
- CI-10 run `47148033112`: SUCCESS. Test/build/smoke/artifact steps all passed. The test covers deterministic repeated output, invalid config, early provider exhaustion, unexpected extra tasks, and preservation of a prediction when evaluation throws. Smoke result: `run_status=completed examples=1`. Artifact `15748820653`, digest `sha256:c01d785539098ed6313d9e7756106aae2142bc0adeb490e488f9975f442f7d65`.
- Existing ANA-0.5 regression workflow run `47148033277`: SUCCESS; CI-01–CI-09 and the ANA-0.5.x semantic encoding/projection campaign all passed. Full C++17 build and CTest passed. CI-09 ASan/UBSan ran the new `ANA_Experiment_Runner_Lifecycle` test and package installation verified the new public header/library. Install artifact `15748785961`, digest `sha256:2d45c6fbf1c3156d29d985fcbe46edf0db20a2732457f39ec2a90b2f3793e882`.
- WP-09 remains **in progress**: this validates its first runner increment, not the full WP-09 acceptance list. CI-11–CI-16 and the full 0.6 task/evaluator/persistence/resource campaigns remain unimplemented.


## ANA-0.6 WP-09 completion checkpoint — 2026-12-03

- PR #8 remains open/draft on `docs/ana-0-6-planning-ledger`; no merge performed. Validation commit: `2b3fc4c378940ad8eac1e362b48a54cca99d2a11`; branch remains based on current `main` with zero commits behind.
- WP-09 is complete for the experiment-runner/lifecycle/reproducibility scope. The strict version-1 JSON bootstrap parser, UTF-8/Unicode validation, config/context fingerprint consistency, automatic build provenance, cooperative interruption with explicit no-resume policy, failure injection and resource instrumentation are implemented and tested.
- CI-10 run `47157017598`: SUCCESS. Build, lifecycle/repeatability/error tests, standalone smoke, artifact checks and upload all passed. Artifact `15750614012` (`ana-06-wp09-runner-smoke`), SHA-256 `569bf423e15212c91770ccad155e865698c03f9361088fb8616002d25fd93afa`. Inspected ZIP contains `run_manifest.json`, `predictions.jsonl` and `evaluations.jsonl`; manifest records completed 1/1 example, one prediction, one evaluation, source/build/config/dataset metadata and resource fields.
- Full ANA-0.5 regression run `47157017419`: SUCCESS across CI-01–CI-09 and the semantic encoding/projection campaign. CI-01 full C++17 build/CTest, CI-05 checkpoint/replay, CI-09 ASan/UBSan, package installation, header/library verification and licence checks all passed. Install artifact `15752640347`, SHA-256 `0be385b54dc063ca6ecd6e231356e0ad170a441e1ae62c92ee4edc65971a8719`; inspected contents include `stage/include/ana_experiment.hpp` and `stage/lib/libana_experiment_runner.a`.
- Resource caveat: process peak RSS is a process-lifetime high-water mark, not a per-run isolated peak. Run each condition in a fresh process for comparable per-condition RSS. Dataset fingerprint remains supplied by the task/dataset layer; WP-10 defines that layer.
- WP-10 shared world/task/dataset contracts are now the next authorised implementation package. No task-capability or ANA-E1 claim is made. Neural learning, hierarchy and projector optimisation remain deferred.


## ANA-0.6 WP-10-A shared world model checkpoint — 2026-12-03

- Added `include/ana_world.hpp` and `src/ana_world.cpp` as independent C++17 library `ana_world`; added `tests/world_model_tests.cpp`, CTest `ANA_World_Model_Contracts`, install/export integration and CI-11.
- Records cover opaque entities, typed entity/literal fact objects, one evidence ID per assertion, separate event and observation ticks, optional half-open validity, typed event attributes, evidence provenance/availability policy and append-only fact/event revision lineage.
- Validation enforces global record-ID uniqueness, referential integrity, typed literal validity, interval boundaries, unique event attributes, same-kind supersession links, revision operation/replacement consistency and monotonic revision observation order. Fingerprints are canonical across record insertion order and preserve revision-log order.
- CI-11 run `47159557742`: SUCCESS; independent C++17 world model build and contract tests passed.
- Full regression run `47160156415`: SUCCESS across CI-01–CI-09. CI-01 full build/CTest passed. CI-09 ASan/UBSan included `ANA_World_Model_Contracts`; package/install verification includes `ana_world.hpp` and `libana_world.a`. Install artifact `15753321180`, SHA-256 `b96d328f941de9d92d6d0e0c3dda89ad5d3334e664f6aa15bc9c7294661bc802`.
- CI-10 run `47160155846`: SUCCESS. WP-09 remains closed/accepted. WP-10-A is complete; WP-10-B task/evidence/ground-truth and dataset split contracts are next. No task generators, task capability results or ANA-E1 authorisation are claimed.


## ANA-0.6 final WP-14/WP-15 evidence — 2026-12-03

**Repository:** `johnsnowman488-oss/Aberconics-Neural-Architecture`  
**Branch:** `ana-0.6/wp-14-15-resource-ci-exit`  
**Validation head:** `cf6a83fbeac35a4094efe77445f84b1cf422873b`  
**PR:** #11 (open; not merged)

### Final CI results

- CI-16 full resource/scaling campaign: run `47214857529`, SUCCESS across F1 relational, F2 temporal, F3 revision and F4 combined.
- CI-01 full C++17 build/CTest and CI-09 sanitizer, package/install and licence audit: run `47214870087`, SUCCESS.
- CI-12 independent F1–F4 ground-truth/oracle/witness validation: run `47214869625`, SUCCESS.
- Integrated CI-13/14/15 registry, evaluator, metrics, portable-artifact and runtime replay validation: run `47214869632`, SUCCESS.
- CI-10/11 WP-09/WP-10 acceptance remains carried forward from the previously accepted, unchanged implementation; final full C++17 build/CTest and CI-12 generator/oracle validation passed on this validation head.

### CI-16 artifacts and audit

| Family | Artifact ID | ZIP bytes | SHA-256 | CSV records |
|---|---:|---:|---|---:|
| F1 relational | 15777288945 | 135057 | `bdf3eaebf2bd454fac9f80af65e88788363070ebebd856184a3f7627b1ff7eef` | 231 |
| F2 temporal | 15777792802 | 133834 | `d1375b852d045aa5d5cf0151ad226d733793fa60092a87e23e5f51f6dda8532f` | 231 |
| F3 revision | 15777362755 | 134005 | `ebe892509b204a00684c64c89fe95300bb2e57b63f87c058ccd9ac6bf23bcf40` | 231 |
| F4 combined | 15778062647 | 133673 | `77e2ef30fb8b2d5c0ff69407cbb8e75dbdcc93495b5854751370f439456021d7` | 231 |
| **Total** |  | **536569** |  | **924** |

The audit found 463 measured records and 461 explicit not-applicable records. Every family artifact contains all 13 axes: eleven one-factor axes at small/full levels, a two-level composite profile and nine independent temporal-grid levels. Each record has exactly 32 fields, with no missing or malformed cells. Full path-depth cells use depth-six chains and validate five adjacent composition pairs. Temporal horizons are 0.012, 0.05, 0.06, 0.1, 0.12, 0.25, 0.5 and 1.0 seconds (0.5 seconds occurs at two distinct step/timestep combinations).

Environment recorded in artifacts: Ubuntu x86_64, kernel 7.0.0-1020-azure, CMake 4.5.1 and GCC 15.2.0. Process peak RSS is a process-lifetime high-water mark; persistent-state bytes are estimates. The campaign does not include external architecture baselines, energy or multi-process throughput and does not demonstrate architectural efficiency superiority.

**Disposition:** ANA-0.6 is complete within the bounded C++17, CPU-first, flat-SOE, semantic-aware fixed-neural and learning-disabled scope. ANA-E1 and ANA-0.7 remain separately gated; no hierarchy, adaptive learning, pruning/growth or external-dataset authorisation follows from this engineering acceptance.


---

## ANA-0.7 HLG design-source refresh — 2026-12-04

**Repository:** `johnsnowman488-oss/relational-grassmannian-research`  
**Branch reviewed:** `main`  
**Current main HEAD at review:** `2e484b162e00ca2d99a9352093c69ddcd136f5f3`  
**Root licence:** `LICENSE`, blob `f288702d2fa16d3cdf0035b15a9fcbc552cd88e7`, GNU GPL-3.0

The current HLG main tree contains a root `LICENSE` file. This confirms the later GPL-3.0 licence change already recorded in the component reuse ledger and `THIRD_PARTY_NOTICES.md`; it supersedes the earlier historical statements in this ledger that no root licence was present. Those older statements remain as dated audit history, not current licence status.

### Sources inspected for ANA WP-17 design

| HLG main source | Blob SHA at reviewed HEAD | Use in ANA design |
|---|---|---|
| `src/rgm/relations/graph.py` | `57437e9ff577597beff9fa1002b3a00ca9b54dc0` | Append-only relation events and supersession lineage |
| `src/rgm/relations/schema.py` | `cd8d05dd78cdc981f52cbcdf4dc070393db831a5` | Declared inverse/composition/functionality semantics |
| `src/rgm/relations/temporal.py` | `159bf7ea102611f8352bef9df5ca43ef79a2e217` | Half-open temporal validity |
| `src/rgm/leptograph/m0.py` | `dfbcc774128d813d70f5eb082738fda37daa29dc` | Scoped analytical memory/routing references |
| `src/rgm/leptograph/m1.py` | `9e75d19b54de1d968cd146d8612be20897606356` | Heterogeneous routing and geometric invariance |
| `src/rgm/leptograph/m2.py` | `91ba5c104e394f0e9a6c38fd83463735138593ee` | Multi-route composition, cancellation and stability diagnostics |
| `src/rgm/leptograph/m3/context.py` | `f10261c27f00b651f28aafe01c3c28a0faf41d6d` | Bounded context bank, ambiguity/abstention/novelty decisions |
| `src/rgm/leptograph/m3/revision.py` | `6b286734f57b2a84f134e0d293af1d3d43131966` | Candidate/accepted operator revision separation |
| `LICENSE` | `f288702d2fa16d3cdf0035b15a9fcbc552cd88e7` | GPL-3.0 repository licence |

The reviewed HLG main tree also contains M3 implementation tests. These observations are design-source evidence only; they do not establish that all HLG branches are merged, that ANA implements HLG parity, or that the HLG adaptive-learning claims transfer to ANA. ANA's current reuse authorisation is scoped as recorded in `research/COMPONENT_REUSE_LEDGER.md` and `THIRD_PARTY_NOTICES.md`. Before copying any additional HLG file, verify its exact path history, contributor provenance and notices; preserve GPL-3.0 obligations. No HLG source was copied as part of this WP-17 contract draft.


## ANA-0.6 mainline merge reconciliation — 2026-12-04

PR #11, which completed ANA-0.6 WP-14/WP-15, is **merged**. Its merge commit is `4386becf7319a23f0de3ca58aad8ee7196abfaa7`. The later ANA mainline commit reviewed for this WP-18A/WP-16/WP-17 documentation work is `2b1ce722503d432e4b0161eb93c9140a878181f8` (merge of PR #12). Earlier entries in this ledger that describe PR #11 as open or not merged are time-stamped pre-merge evidence snapshots and are not current status.



## ANA-0.7 WP-18A core experience implementation — 2026-12-04

**Protocol:** `research/ANA_0_7_WP_18A_IMPLEMENTATION_PROTOCOL.md`, ANA-07-WP18A-ENG-01 v1.0.  
**Branch/PR:** `ana-0.7/wp-18a-core-experience-contract`, draft PR #13.  
**Tested commit:** `8636dec246a6ddc44443177e01998b0efbc0526b`.  
**CI:** [WP-18A full build and regression run](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47355596873), successful.  
**Evidence artifact:** [Build and CTest evidence](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47355596873/artifacts/15852006974), artifact ID `15852006974`.

### Implemented

- Added `ana::experience::ExperienceLedger`, typed task/execution/prediction/feedback/eligibility/correction records and learner projection in `include/ana_experience.hpp` / `src/ana_experience.cpp`.
- Added per-stream encounter sequencing, globally unique-in-stream event/experience/prediction/feedback/correction IDs, append-only JSONL events, SHA-256 event digests and read-only persisted-journal verification.
- Added POSIX `fsync` / Windows `_commit` before successful append returns; journal creation also syncs the parent directory on POSIX. Unsupported platforms fail closed.
- Added an explicit prediction barrier: the architecture receives only the task instance; the evaluator callback runs only after the prediction event is flushed, closed and durably committed.
- Kept evaluator/dataset/build/generator provenance audit-side. Learner projection contains permitted task/evidence, prediction, condition/config/model identity and explicitly authorised feedback only.
- Added append-only correction events and separate integrity/retrieval/learning eligibility decisions. Feedback remains disabled unless explicit authorisation and policy identity are supplied.
- Added `ANA_WP18A_Experience_Lifecycle` and a dedicated workflow that builds all targets and runs the complete CTest suite.

### Validation

- C++17 release build: **passed**.
- Complete CTest: **29/29 passed**, including `ANA_WP18A_Experience_Lifecycle`, existing ANA-0.6 task/oracle, portable codec, experiment runner, protocol, world-model, SOE and relational tests.
- No warnings were emitted from `src/ana_experience.cpp` in the successful build.
- An earlier build exposed a malformed C++ escape in the canonical event-signature helper; it was corrected before the successful run. The failed attempt is retained in Actions history and is not counted as a passing run.

### Scope limits carried forward

- ANA-0.6 `ExperimentRunner` and its artifact format were not modified; its existing prediction-before-evaluation flush path remains covered by the baseline tests. The new typed experience ledger is an explicit API and is not yet automatically wired into that generic runner. Full task-runner/reference integration remains part of WP-18B after WP-16/WP-17 contracts.
- A non-empty journal is not resumed by WP-18A. It can be verified read-only after restart; stream continuation/fork and cross-process late correction integration remain to be designed in WP-18B. This avoids silently resuming an incomplete encounter.
- SOE-tail payloads/retrieval, HLG context/trajectory payloads, retention quotas and learning updates are not implemented here. WP-16 is next; WP-17 follows WP-16.
- No neural weights, optimiser state, learning-enabled mode, developmental checkpoint activation or scientific claim was changed or validated.

**Disposition:** WP-18A core engineering implementation passes its frozen build/CTest protocol. It is ready for contract review and for the next dependency stage, WP-16. PR #13 remains draft/open; no merge is authorised by this evidence entry.


## ANA-0.7 WP-16 engineering protocol freeze — 2026-12-04

**Protocol:** `research/ANA_0_7_WP_16_IMPLEMENTATION_PROTOCOL.md`, ANA-07-WP16-ENG-01 v1.0.  
**Dependency satisfied:** WP-18A core engineering pass on CI run 47355596873 (29/29 CTest).  
**Next stage:** WP-16 SOE historical retrieval; WP-17 remains behind WP-16.

The WP-16 contract was reconciled against the actual ANA source types before freezing the implementation protocol. In particular, `ana::temporal::Snapshot` contains `Config + Kernel + State`; `State` has `u`, flattened `chi` and simulation time, and **does not contain a trace-matrix field**. The earlier contract wording implying a trace matrix was corrected. `CycleTrace` is an individual orchestrator trace and contains a seed plus audit/provenance fields; exact retention does not imply unrestricted learner exposure.

The frozen protocol fixes exact snapshot fields, explicit capture boundaries, distinct reference kinds, request-supplied candidate/byte/work budgets, deterministic retrieval receipts, future-sequence exclusion, explicit gaps/tombstones and resource accounting. It deliberately does not invent numeric retention horizons, quotas, selection weights or compute budgets. At protocol freeze, no WP-16 runtime code had yet been added; the implementation evidence below records the subsequent engineering pass.


## ANA-0.7 WP-16 implementation pass — 2026-12-04

**Protocol:** `research/ANA_0_7_WP_16_IMPLEMENTATION_PROTOCOL.md`, ANA-07-WP16-ENG-01 v1.0 with implementation mapping addendum.  
**Branch/PR:** `ana-0.7/wp-18a-core-experience-contract`, draft PR #13.  
**Tested commit:** `6fe8f130d8af0eb8f246121217cd70732db6c2d6`.  
**CI:** [WP-16 full build and regression run](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47368768097), SUCCESS.  
**Evidence artifact:** [WP-16 build and CTest evidence](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47368768097/artifacts/15858072146), artifact ID `15858072146`.

### Implemented

- Added `ana::history::SnapshotStore`: versioned exact binary snapshot serialization, SHA-256 content-addressed immutable blobs, stream/snapshot ID binding, capture-point and producer/config provenance, durable storage and round-trip verification.
- Added `HistoryPayloadStore` for exact opaque trace/event blobs, including a complete current `CycleTrace` serializer with audit-only access identity and a verified WP-18A `LifecycleEvent` archival adapter.
- Added durable `HistoryIndex` with `ANAHIDX1` append-only hash-chained journal, sequence verification, restart replay, immutable reference IDs, versioned tombstones and fail-closed truncated/corrupt-journal handling.
- Added a per-stream sequence-ordered index and lower/upper-bound window retrieval; candidate/work budgets stop the scan and partial receipts report uninspected candidates. Incomplete receipts cannot be sealed as exact-tail manifests. Added explicit access-policy matching, candidate-set digest, selected/excluded reasons and tie-breaks, future-exclusion counts, gaps, exact-tail manifests with tombstone references and sealed retrieval receipts.
- Added immutable canonical-JSON receipt/manifest persistence and safe explicit garbage collection. GC requires a verified persistent index and deletes only blobs without any live indexed reference; tombstone and identity lineage remain. Live digest reference counts preserve shared blobs until their final live reference is tombstoned. The index journal now uses OS file locking plus a journal-size fence to reject stale writers.
- Added separate operation metrics for elapsed nanoseconds, processed bytes, work units and estimated working set; added index resource statistics by record kind and retention class, including journal size and indexed/live payload-byte accounting.
- Added `ANA_WP16_Exact_SOE_Snapshots` to the complete build/CTest workflow.

### Validation

- C++17 release build: **passed**.
- Complete CTest: **30/30 passed**, including the new WP-16 exact snapshot/history test, WP-18A lifecycle test and existing ANA-0.6 regression tests.
- Tests cover exact Config/Kernel/State round-trip; malformed dimensions/arrays/non-finite values/mode/schema; immutable ID binding; snapshot capture/provenance identity; CycleTrace and lifecycle-event archival; access-policy isolation; persistent journal replay and truncation rejection; deterministic retrieval; future/tombstone/access exclusions; sequence gaps; candidate/byte/work budgets; receipt/manifest integrity; and safe garbage collection retaining live payloads.

### Remaining exit work

- No automatic orchestrator capture hook yet; exact snapshot and capture identity are supplied by the caller.
- Access-policy IDs are matched but there is no policy registry or independent held-out split enforcement.
- Elapsed-time metrics and working-set estimates are implemented. The working-set/index-memory figures are estimates, not allocator-exact or OS-measured peak RSS; a true per-operation peak-memory measurement remains open.
- The journal assumes a single writer; cross-process locking is not implemented. Retention/GC is explicit, not automatic; no numeric horizons or quotas are invented.

**Disposition:** WP-16 has a passing engineering implementation slice. It is **not yet declared at its full exit gate**; the remaining items above require resolution or explicit disposition in the WP-16 exit review. WP-17 remains gated behind that review. WP-18B follows WP-17. ANA-0.6 remains unchanged; no learning or developmental checkpoint activation was enabled. PR #13 remains draft/open and unmerged.


## ANA-0.7 WP-16 capture integration and split-aware access — 2026-12-04

**Branch/PR:** `ana-0.7/wp-18a-core-experience-contract`, draft PR #13.  
**Validated commit:** `874a6342e1326cde1ba2b9bdb4ed13fc98247559`.  
**CI:** [WP-16 full build and regression run](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47374613887), SUCCESS.  
**Evidence artifact:** [Build and CTest evidence](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47374613887/artifacts/15861387365), artifact ID `15861387365`.

### Implemented in this continuation

- Added the optional `CycleCaptureHook` to `LearningDisabledOrchestrator`. With explicit caller-supplied capture identity it persists the pre-cycle SOE snapshot, post-cycle snapshot and exact success trace; failed cycles retain a separate diagnostic trace. Existing callers remain unchanged unless they opt in.
- Added `HistoryCycleCaptureHook` to bind the orchestrator hook to `SnapshotStore`, `HistoryPayloadStore` and `HistoryIndex`.
- Added `HistoryAccessPolicyRegistry` with versioned request roles and allowed record access classes/kinds. Registered learner retrieval is restricted to development-class records; validation and held-out records map to audit classes; auditor/reviewer roles are explicit.
- Added evaluator-side split mapping helpers from `ana::task::Split` and `DatasetManifest`/task world identity. Split labels are not copied into `TaskInstance`, `EvidencePacket`, `CycleTrace` or learner payloads. Held-out exclusions use a generic access-restriction reason.
- Extended SOE snapshot binary envelope to schema v2 to persist access-class identity while retaining schema-v1 read compatibility. Snapshot references preserve that class through the history index.
- Added policy-aware `HistoryIndex::retrieve`, `read_payload` and `read_snapshot` paths. Legacy exact-string overloads remain compatibility/storage primitives; the registry path is the normal policy-enforced retrieval path.
- Completed process-lifetime RSS high-water sampling across snapshot/payload writes and reads, retrieval and garbage collection. This is a global process high-water observation, not an operation-local peak.

### Validation

- C++17 release build: **passed**.
- Complete CTest suite: **30/30 passed**, including orchestrator success/failure capture, split-derived access mapping, learner exclusion of held-out event/snapshot payloads, auditor resolution, snapshot schema-v2 access-class round trip, and all existing ANA-0.6 regression tests.
- An earlier WP-16 test run exposed a snapshot-reference conversion that overwrote the stored access class with the default class. The override was removed; the final run above validates the corrected path. The failed run remains in Actions history and is not counted as passing evidence.

### Remaining WP-16 exit review

- Capture IDs, stream/experience/encounter/cycle sequence, source commit, config fingerprint and snapshot access class remain explicit caller inputs. The hook does not infer identities or split membership; the trusted harness must validate the task against its dataset manifest before assigning the class.
- `process_peak_resident_bytes` is the process-lifetime OS high-water sample. It is not a per-operation peak; operation-local working-set figures remain estimates. Do not claim operation-specific peak RSS.
- The journal serializes appends with OS locking and an expected-size fence; stale writers are rejected and must reopen/replay. Multi-writer merge and fork/recovery semantics are not implemented.
- Retention remains explicit tombstone plus safe garbage collection. No numeric horizon/quota is invented or automatically activated.

**Disposition:** WP-16 has a passing expanded engineering implementation. This is not yet the WP-16 exit-gate declaration. Complete the resource-measurement/identity-boundary review before WP-17. WP-17 and WP-18B remain gated; no ANA-0.6 behavior, neural weights or learning mode changed. PR #13 remains draft/open and unmerged.


---

## ANA-0.7 WP-16 exit accepted and WP-17 engineering entry — 2026-12-07

**Continuation branch:** `ana-0.7/wp-16-exit-wp-17-context`, created from PR #13 head `3ffd8ae8108a3cb54a3e231b633e9c8f1314930c`.  
**WP-16 exit record:** `research/ANA_0_7_WP_16_EXIT_REVIEW.md`.  
**WP-17 protocol:** `research/ANA_0_7_WP_17_IMPLEMENTATION_PROTOCOL.md`, ANA-07-WP17-ENG-01 v1.0.  
**New PR:** to be opened against parent branch `ana-0.7/wp-18a-core-experience-contract`; it remains stacked on PR #13 and does not target main directly.

### WP-16 exit decision

WP-16 is **CLOSED — ENGINEERING EXIT ACCEPTED WITH RECORDED LIMITATIONS**. The reviewed validation commit is `874a6342e1326cde1ba2b9bdb4ed13fc98247559`; C++17 release build and complete CTest passed 30/30 on CI run [47374613887](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47374613887), with artifact [15861387365](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47374613887/artifacts/15861387365). The result is tied to that tested commit.

Accepted limitations:
1. Operation-local working-set values are estimates. `process_peak_resident_bytes` is a process-lifetime OS high-water observation, not an operation-local peak. No per-operation peak RSS or memory-efficiency claim is made.
2. The trusted host must validate each task against its source world and trusted `DatasetManifest` before assigning an access class. The registry enforces the supplied class; it is not authentication or independent dataset attestation.
3. Journal locking and an expected-size fence reject stale writers. Multi-writer merge, stream fork and fork/recovery semantics are not implemented. The supported boundary remains serialized single-writer append/replay.

These are explicit engineering limitations accepted for WP-16 exit; they are not silently promoted to implemented capabilities. Explicit tombstone/GC retention remains in force, with no invented quotas or automatic horizon.

### WP-17 entry

WP-17 is now **OPEN — ENGINEERING PROTOCOL FROZEN; RUNTIME IMPLEMENTATION NOT YET VALIDATED**.

The implementation protocol uses the existing ANA world-model types and the WP-17 design contract. HLG main design sources are pinned at `2e484b162e00ca2d99a9352093c69ddcd136f5f3`; HLG is a semantic/design source only, not a runtime dependency. No HLG source was copied.

The implementation is staged:
- WP-17A: canonical evidence/assertion/revision graph, temporal validation and deterministic forward/reverse lineage.
- WP-17B: immutable query-scoped contexts/trajectories, explicit decision outcomes, bounded assembly and correction-driven invalidation.

WP-18B remains gated behind both WP-17 increments and their acceptance evidence. ANA-0.6 remains unchanged and learning-disabled; no neural learning, optimiser update, checkpoint activation or scientific claim is authorised.



## ANA-0.7 WP-17A implementation pass — 2026-12-07

**Protocol:** `research/ANA_0_7_WP_17_IMPLEMENTATION_PROTOCOL.md`, ANA-07-WP17-ENG-01 v1.0.  
**Implementation record:** `research/ANA_0_7_WP_17A_IMPLEMENTATION_RECORD.md`.  
**Branch/PR:** `ana-0.7/wp-16-exit-wp-17-context`, draft PR #14.  
**Tested runtime commit:** `32b07ca80974832223b5fa9ea7420243688f9907`.  
**CI:** [WP-17A full build and regression run](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47861587193), SUCCESS.  
**Evidence artifact:** [WP-17A build and test evidence](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47861587193/artifacts/16078578778), artifact ID `16078578778`, SHA-256 `65fe3b47a089370d011982b397b8404a6e3a9eecfd1b1c74eeaf60ccda9181a4`.

### Implemented and validated

- Added ANA-owned `ana::hlg::EvidenceGraph` over the existing canonical `ana::world` records. No second fact schema and no modification to `ana::world` or `ana::relational::Store`.
- Added world/schema/fingerprint-bound evidence, assertion and revision references, including exact evidence provenance on revisions.
- Required trusted per-evidence access classes and trusted per-record observation sequences. Missing or extra map entries fail closed; neither split membership nor encounter order is inferred.
- Added deterministic forward/reverse lineage for supersession and revision target → revision → replacement edges.
- Added as-of assertion/revision sequence filtering and half-open fact-validity selection. Event time is not implicitly compared with world logical time.
- Added the WP-17A focused test and dedicated C++17 full-build workflow.

### Validation

C++17 Release configuration and all-target build passed. Complete CTest passed **31/31**, including the new `ANA_WP17A_Evidence_Graph` test and all existing regression tests. The final WP-17A source commit is the tested commit above; the artifact is tied to CI run 47861587193.

A preliminary CI attempt at commit `2df988fb3427a6a40a3233d8827c6955e0261346` failed during CMake parsing because the new install target declaration was closed too early. This was corrected before the successful run. A subsequent successful build exposed one unused helper warning in the new source; it was removed before the final tested commit. The final WP-17A source emitted no new warning. Existing warnings in `ana_checkpoint.cpp` and `ana_protocol.cpp` remain outside this WP's changes.

### Limits and disposition

Per-record/world fingerprints in the adapter are deterministic FNV-1a reproducibility digests, not cryptographic integrity hashes; WP-16 SHA-256 artifact verification remains authoritative. The graph is an in-memory index over the immutable canonical world snapshot; it adds no persistent journal or multi-writer recovery semantics. Trusted host access classes and observation sequences are enforced as inputs, not authenticated. Cross-clock conversion is not implemented. Context/trajectory derivation, bounded assembly, explicit decisions and correction-driven invalidation remain WP-17B.

**Disposition: WP-17A IMPLEMENTATION_PASS for its bounded engineering scope. WP-17B is authorised to begin. WP-18B remains gated.** No HLG runtime was imported, no learning/optimiser update was enabled and no scientific claim was promoted.


## ANA-0.7 WP-17B implementation pass — 2026-12-07

**Protocol:** `research/ANA_0_7_WP_17_IMPLEMENTATION_PROTOCOL.md`, ANA-07-WP17-ENG-01 v1.0.  
**Implementation record:** `research/ANA_0_7_WP_17B_IMPLEMENTATION_RECORD.md`.  
**Branch/PR:** `ana-0.7/wp-16-exit-wp-17-context`, draft PR #14.  
**Tested runtime commit:** `26272953a58b6e41e92729edba28bfe870d33cc2`.  
**CI:** [WP-17A/B full build and regression run](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47864264693), SUCCESS.  
**Evidence artifact:** [WP-17A/B build and test evidence](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47864264693/artifacts/16079718309), artifact ID `16079718309`, SHA-256 `ca09988c1320f73a6bca5be4514ebdad09a92e7481c54f7e5c64bbe19dae0f14`.

### Implemented and validated

- Added immutable query-scoped `ContextRecord` and ordered `TrajectoryRecord` derivation through `ana::hlg::ContextLedger`, using WP-17A exact world/evidence/assertion/revision references.
- Every derived record carries world identity, schema, query/stream, derivation policy/version, producer, source revision, HLG design pin, as-of sequence, world validity time, deterministic content digest and decision diagnostics.
- Added transitive source assertion, revision and evidence references; access-class and as-of checks apply to lineage as well as direct candidates.
- Added explicit ACCEPT/ABSTAIN/NOVEL/AMBIGUOUS/CONFLICT/CAPACITY_EXCEEDED decisions. Functional and singular predicate semantics are caller-declared under the named schema/policy; novelty requires a named novelty policy.
- Added deterministic bounded assembly with candidate, byte-accounting and work-unit limits. Selected, excluded and capacity-limited references receive explicit receipts; incomplete assembly cannot return ACCEPT.
- Added separately addressable ordered witness paths and exact transitive lineage. Paths are supplied by the caller; no path inference, embedding substitution or learned trajectory generation.
- Added append-only correction invalidation events for all stored contexts/trajectories depending directly or transitively on an affected assertion. Prior derived records are preserved. New as-of requests create distinct derived records.
- Added deterministic context/trajectory replay and new-as-of derivation tests.

### Validation

C++17 Release configuration and all-target build passed. Complete CTest passed **32/32**, including `ANA_WP17A_Evidence_Graph`, `ANA_WP17B_Context_Derivation` and all existing regressions. The final tested source commit is the commit above; evidence is tied to CI run 47864264693 and artifact 16079718309. The final WP-17 source files emitted no compiler warnings; remaining warnings are in existing `ana_checkpoint.cpp` and `ana_protocol.cpp`.

### Limits and disposition

The `ContextLedger` is append-only in memory only; persistence/restart recovery and multi-writer merge are not implemented. Replay tests are deterministic re-derivation tests, not restart recovery. FNV-1a digests are not cryptographic hashes. Byte accounting is an estimate, not measured RSS. Access classes and observation sequences are trusted-host inputs, not authenticated. No cross-clock mapping is inferred or implemented. Predicate cardinality is caller-declared. Trajectory paths are explicit inputs, not inferred or learned. NOVEL is a policy-scoped candidate decision, not a scientific claim.

**Disposition: WP-17B IMPLEMENTATION_PASS for its bounded engineering scope. Together with WP-17A, WP-17 acceptance evidence is complete. WP-18B gate conditions are satisfied, but WP-18B has not been started in this PR.** No HLG runtime was imported, no neural learning/optimiser update was enabled and no scientific claim was promoted.


---

## 2026-12-07 — WP-18B engineering exit accepted

**Decision:** `IMPLEMENTATION_PASS` — WP-18B engineering exit accepted with recorded limitations.  
**Protocol:** `research/ANA_0_7_WP_18B_IMPLEMENTATION_PROTOCOL.md` (`ANA-07-WP18B-ENG-01 v1.0`).  
**Implementation record:** `research/ANA_0_7_WP_18B_IMPLEMENTATION_RECORD.md`.  
**Exit review:** `research/ANA_0_7_WP_18B_EXIT_REVIEW.md`.

### Exact validation evidence

- Tested commit: `170d5832128703014626b2a3da26fe111fd45bda`
- Workflow run: [47872409190](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47872409190)
- C++17 Release configure: PASS
- All-target build: PASS
- Complete CTest suite: **33/33 PASS**
- WP-18B integration test and WP-18A/WP-16/WP-17 regressions: PASS
- Artifact ID: `16084116529`
- Artifact SHA-256: `5cb10a6c5d050c152f237ea79037b216306ee2561b1773e7c273255a16a90d2d`

### Scope accepted

WP-18B binds the exact WP-18A experience commit to WP-16 historical references and WP-17 context/trajectory references in a separate append-only SHA-256 journal. WP-16 references resolve against `HistoryIndex`; WP-17 references are checked against the supplied immutable context/trajectory source view. Explicit versioned encounter-to-HLG sequence mappings preserve the separation of clock domains. All six HLG decision outcomes are retained without promotion. Optional reference absence remains supported, and integrity/retrieval/learning decisions remain separate. Learning eligibility `ELIGIBLE` is rejected under current authorisation.

### Limitations retained

- WP-18A core journal and WP-18B reference journal are separate files, not an atomic transaction. Partial integration is incomplete and must not be treated as reviewed/eligible.
- No automatic generic ExperimentRunner hook; callers must commit/review WP-18B references before the WP-18A overall eligibility review.
- WP-17 context/trajectory payloads remain in-memory; the WP-18B journal persists references and lineage metadata, not HLG payloads or restart-time recovery.
- HLG source-record view is trusted host input; WP-17 FNV-1a digests are reproducibility digests, not cryptographic hashes.
- No journal resume, multi-writer merge, fork or recovery.
- No neural learning, optimiser update, checkpoint activation, external dataset adoption or scientific claim promotion.

The final run is associated only with tested commit `170d5832128703014626b2a3da26fe111fd45bda`; subsequent record/ledger/documentation commits do not alter tested runtime or test source. Earlier failed/cancelled attempts are not counted as exit evidence.

---

## 2026-12-07 — ANA-0.7 D-0018 sequence integrated on main

**Integration:** WP-18A, WP-16, WP-17A, WP-17B and WP-18B engineering exits are integrated by PR [#15](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/15), merge commit `e8944568649955db612668e74e84fef0dba45955`. The merged PR head is `1f9c161da6dd3f084e90c5916da6e3b3abdf25da`. WP-18B's exact implementation validation remains tied to `170d5832128703014626b2a3da26fe111fd45bda`, with 33/33 CTest and artifact SHA-256 `5cb10a6c5d050c152f237ea79037b216306ee2561b1773e7c273255a16a90d2d`.

### Integrated limitations to preserve in future claims and design

- **Resource measurement:** WP-16 working-set values are estimates; RSS is a process-wide high-water sample, not an operation-specific peak. Do not claim per-operation peak memory measurement.
- **Trusted host boundary:** task identity, dataset membership and access-class assignment depend on trusted-host validation; they are not independently authenticated by the retrieval journal.
- **Journal concurrency/recovery:** WP-16 and WP-18B journals are serialized single-writer append/replay designs. Do not claim multi-writer merge, automatic resume, fork or recovery.
- **Cross-journal atomicity:** WP-18A core and WP-18B reference journals are separate and not a distributed atomic transaction. Partial integration is incomplete and must not be treated as reviewed or eligible.
- **Caller ordering:** the caller must commit/review WP-18B references before WP-18A overall eligibility review; no generic automatic `ExperimentRunner` hook is supplied.
- **HLG payload durability:** WP-17 context/trajectory payloads remain in-memory; WP-18B persists opaque references and lineage metadata, not restart-recoverable payloads.
- **Digest trust:** WP-17 FNV-1a digests are reproducibility checks, not cryptographic integrity proofs; HLG source-record views remain trusted host input.
- **Learning boundary:** no neural learning, optimiser update, checkpoint activation, external dataset adoption or scientific claim promotion is authorised. ANA-0.6 remains the frozen learning-disabled baseline.

These are accepted engineering limitations, not evidence of failure in the bounded WPs. Any attempt to remove them requires a separately scoped protocol, implementation, tests and exit review; do not silently broaden WP-18B or the D-0018 acceptance claim.


---

## 2026-12-09 — ANA-0.7 D-0019 / WP-20 bounded checkpoint store evidence

**Decision:** D-0019 accepts the WP-19A learning-entry protocol design as the engineering input for WP-20 only. It does not approve learning, optimiser updates, production checkpoint activation, external datasets or scientific claim promotion.

**Branch/PR:** `ana-0.7/wp-19a-learning-entry-protocol`, PR [#17](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/17).  
**Tested commit:** `c3b9fba89cb330f149a9e1582de166d3a83de5ac`.  
**CI:** [WP-20 developmental checkpoint workflow](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48282484230), SUCCESS.  
**Validation:** C++17 Release configure/build; complete CTest **34/34 PASS**.  
**Artifact:** [16273276764](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48282484230/artifacts/16273276764), SHA-256 `90ff586760922b92a02eca60215f8f3c750b883167ce89a55d54c59f915e3325`.

### Bounded implementation evidence

- Immutable canonical SHA-256 manifest and content-addressed payload objects; manifest publication is the commit marker.
- Strict schema/duplicate-key parsing, object size/digest verification and immutable checkpoint IDs.
- Parent-linked fork; unavailable required sections prevent restore.
- Exact parameter snapshots and reconstruction for the current fixed ResidualMlp and SemanticAwareResidualMlp processors.
- Runtime checkpoint capture/restore verifies neural parameter identity before restoring SOE/relational runtime state.
- Separate active pointer requires explicit decision-record ID and validation receipt digest; incomplete candidates do not replace the active pointer. Rollback is restricted to an ancestor checkpoint and is tested.
- Optimizer state is explicitly NOT_APPLICABLE in the learning-disabled baseline; no optimizer is fabricated or run.

### Overall WP-20 exit remains open

This sub-scope pass does not establish complete developmental checkpointing. Production WP-17 context/trajectory payloads remain in-memory and are not restart-rehydratable. WP-16 tail closure, WP-18A/WP-18B journal-head reconciliation, clean-process ANA-0.6 baseline restore, complete continuation metadata, and authenticated activation-governance integration remain open. Current test fixture payloads prove store mechanics, not production payload availability. WP-21 remains after WP-20 overall acceptance; WP-19B remains separately authorised only.

No neural parameter update, optimiser execution, production checkpoint activation or scientific claim promotion occurred.


### WP-20 HLG checkpoint codec validation — 2026-12-09

- **Tested commit:** `27b484f1b02e1062b0c0cdb90fb99160a7e78964`
- **CI:** [WP-20 developmental checkpoint workflow](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48284139185), SUCCESS.
- **Validation:** C++17 Release configure/build; complete CTest **34/34 PASS**, including WP-20 store/restore and WP-17 HLG context derivation codec round-trip/rehydration.
- **Artifact:** [16271429780](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48284139185/artifacts/16271429780), SHA-256 `237121194aac5d16aab5c97a8fe3f9c6300b465f96d842c3945db98bd7fbbbbd`.
- **Bounded result:** HLG contexts, trajectories and correction invalidations serialize to versioned binary payloads and rehydrate into a fresh ContextLedger when supplied the same verified EvidenceGraph.
- **Remaining boundary:** the underlying SyntheticWorld/EvidenceGraph and trusted host access-class/observation-sequence maps are not independently serialized by this codec. Clean-process reconstruction and the remaining WP-20 exit items in the protocol remain open. This does not close WP-20 overall.


### WP-20 HLG source graph and complete derived bundle — 2026-12-09

- **Tested commit:** `e0d2916b43cbecf0e6f8ab1357b7c6dc79fe6245`
- **CI:** [WP-20 checkpoint workflow](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48407044995), SUCCESS.
- **Validation:** C++17 Release build; complete CTest **34/34 PASS**.
- **Artifact:** [16336715197](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48407044995/artifacts/16336715197), SHA-256 `93543897acd8336acc5dec0c7b8b7b54344dc5ce995c269d81d56cdf8bb31fc8`.
- **Bounded result:** HLG bundle v2 serializes SyntheticWorld, trusted evidence access classes, observation-sequence map, contexts, trajectories and correction invalidations. A separate process reconstructs the EvidenceGraph and rehydrates the ContextLedger.
- **Disposition:** HLG source-graph clean-process sub-gate passes for the exercised fixture. SOE history, experience journal, baseline and governance gates remain open; WP-20 overall is not closed.


### WP-20 WP-16/WP-18 restart-lineage validation — 2026-12-09

- **Tested commit:** `949321c18dec6c6e492db4458c1db3ef4b766345`
- **CI:** [WP-20 checkpoint workflow](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48408483369), SUCCESS.
- **Validation:** C++17 Release build; complete CTest **34/34 PASS**.
- **Artifact:** [16337250919](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48408483369/artifacts/16337250919), SHA-256 `6996739606cf7580319e958f90f766a6e7fb47ae4586036fb5c075e34f1934d8`.
- **WP-16 result:** exact HistoryIndex digest, retrieval receipt and tail manifest are bound into the checkpoint; a separate process reopened the history index and resolved the selected SOE snapshot from SnapshotStore.
- **WP-18 result:** exact WP-18A/WP-18B journal bytes and SHA-256 values are bound into the checkpoint; a separate process restored and chain-verified both journals. WP-18B reference commit/review precedes WP-18A overall eligibility review.
- **Limits:** WP-18 journals are read-only after restore (no non-empty writer resume); cross-journal atomicity is not implemented. Checkpoint-aware SOE retention/GC pinning remains open. WP-20 overall exit remains open.


### WP-20 checkpoint-aware WP-16 retention validation — 2026-12-09

- **Tested commit:** `afc50ac0d1aa3bb59e601ba766f1b39d88fcf1ea`
- **CI:** [WP-20 checkpoint workflow](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48409272270), SUCCESS.
- **Validation:** C++17 Release build; complete CTest **34/34 PASS**.
- **Artifact:** [16338081434](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48409272270/artifacts/16338081434), SHA-256 `5b171aa8fec0f02af04599d339bc32be1502d4e3eab09408d925738bb5908fd2`.
- **Result:** durable HistoryIndex checkpoint pins survive restart, reject tombstones, protect payloads from garbage collection and release only through a decision-record/policy reference. Pin count and pinned payload bytes are included in resource statistics.
- **Boundary:** WP-16 pin and WP-20 manifest publication are separate journals. Pin-before-manifest is safe but can leave orphan pins after a crash; reconciliation remains open. WP-20 overall exit remains open.

---

## 2026-12-10 — WP-20 checkpoint-pin reconciliation and resource evidence

**Branch/PR:** `ana-0.7/wp-19a-learning-entry-protocol`, PR [#17](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/17).  
**Tested commit:** `06783ee099f1f07b14fec7aa1adc97e7a16f3714`.  
**CI:** [WP-20 developmental checkpoint workflow](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48446176299), SUCCESS.  
**Validation:** C++17 Release configure/build; complete CTest **34/34 PASS**.  
**Artifact:** [16354077103](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48446176299/artifacts/16354077103), SHA-256 `635eceb9e543bf33f040c41f189b6ffcf974986da225e97df12a554e143920d1`.

### Bounded result

- Added read-only HistoryIndex checkpoint-pin inventory and validated checkpoint-manifest enumeration.
- Added reconciliation classification for orphan pin IDs and checkpoint manifests without pins. Corrupt manifests fail closed during inventory.
- Tested a committed manifest with its matching pin plus a separate orphan pin. The inventory isolated the orphan; explicit retirement using a decision-record ID and versioned retention policy removed only that pin. No automatic release or cross-journal transaction is implemented.
- Added fixture-level checkpoint storage measurements: logical payload bytes **26,021**; unique content-addressed bytes **26,021** across **9** objects; canonical manifest bytes **2,325**; store elapsed time **4,802 μs**; restore-payload verification elapsed time **718 μs**.
- These timings and byte counts describe one small deterministic fixture only. No production budget or per-operation peak RSS claim is made.

### Remaining WP-20 boundary

Automatic startup recovery, exact SOE-tail-to-pin record-set reconciliation, WP-16/WP-20 cross-journal atomicity, WP-18 writable journal resume and cross-journal commit recovery, complete production scheduler continuation, authenticated activation authority, schema/recovery hardening and production resource budgets remain open. ANA-0.6 remains the frozen learning-disabled baseline; no optimiser update or production checkpoint activation occurred. WP-20 overall exit remains open.

---

## 2026-12-10 — WP-20 typed WP-18 journal recovery

**Branch/PR:** `ana-0.7/wp-19a-learning-entry-protocol`, PR [#17](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/17).  
**Tested commit:** `3f92f5c88d8cab2902d9d901e356a745128ffec8`.  
**CI:** [WP-20 developmental checkpoint workflow](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48447462406), SUCCESS.  
**Validation:** C++17 Release configure/build; complete CTest **34/34 PASS**.  
**Artifact:** [16354622974](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48447462406/artifacts/16354622974), SHA-256 `9df7fc9bcb05a42f63a733e19452ab253f48f9e9e79b084ee48b8a05d2bea96c`.

### Bounded result

- Added explicit read-only typed event readers for WP-18A LifecycleEvent and WP-18B IntegrationEvent journals.
- Clean-process WP-20 restore reconstructs the typed event sequences and verifies event digests, contiguous sequence numbers, stream/encounter identity, previous-event chains, uniqueness and WP-18B commit-before-review ordering.
- Verification-only `verify_journal_file` remains streaming; it does not retain the full event vector.
- The existing exact journal byte digests remain bound to the checkpoint manifest.

### Resource evidence

- Logical payload bytes: **26,021**.
- Unique content-addressed payload bytes: **26,021** across **9** objects.
- Canonical manifest bytes: **2,325**.
- Store time: **6,899 μs**.
- Restore-payload verification time: **1,046 μs**.

These are fixture-only measurements; no production performance or per-operation peak-memory claim is made.

### Remaining boundary

Typed read-only recovery is not writable journal resume or mutable projection reconstruction. WP-18A/WP-18B writers still reject non-empty journal resume; cross-journal commits remain non-atomic and fail closed. Exact SOE-tail-to-pin reconciliation, automatic orphan-pin recovery, authenticated activation authority, production scheduler continuation, compatibility/recovery hardening and production resource budgets remain open. WP-20 overall exit remains open.

---

## 2026-12-10 — WP-20 exact SOE-tail/pin reconciliation and restore gate

**Branch/PR:** `ana-0.7/wp-19a-learning-entry-protocol`, PR [#17](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/17).  
**Tested commit:** `7426a915701cbef79953f423f7c8219d4df66965`.  
**CI:** [WP-20 developmental checkpoint workflow](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48448550617), SUCCESS.  
**Validation:** C++17 Release configure/build; complete CTest **34/34 PASS**.  
**Artifact:** [16355022567](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48448550617/artifacts/16355022567), SHA-256 `ef12fb0dd43f19a9e018e45352fd44b133eb8612dd41e80f9ef01ee5f12f5c96`.

### Bounded result

- Reconciliation parses the checkpoint-bound canonical SOE tail and retrieval receipt, validates both SHA-256 canonical digests and the receipt digest binding, and extracts exact tail member record IDs.
- It compares exact tail record IDs with durable HistoryIndex pins and reports missing and extra IDs separately.
- `restore_learning_disabled` now requires the reopened HistoryIndex and rejects missing/extra pins before applying the runtime snapshot.
- Tests cover exact match, missing pin, extra pin, orphan pin, explicit orphan retirement and preservation of the committed pin.

### Resource evidence

Logical payload bytes **26,021**; unique content-addressed bytes **26,021** across **9** objects; canonical manifest bytes **2,325**; store time **4,614 μs**; restore-payload verification time **855 μs**. These are fixture-only measurements.

### Remaining boundary

Orphan review/retirement remains explicit and caller-driven; WP-16 and WP-20 still use separate journals with no atomic cross-journal transaction. WP-18 writable resume/mutable projection reconstruction, production scheduler continuation, authenticated activation authority, schema/interrupted-publication recovery hardening and production resource budgets remain open. WP-20 overall exit remains open.

---

## 2026-12-10 — WP-20 interrupted-publication orphan-object inventory

**Branch/PR:** `ana-0.7/wp-19a-learning-entry-protocol`, PR [#17](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/17).  
**Tested commit:** `dea95cdc4bc3d4df44a10cb6e605e4e8c01f76ff`.  
**CI:** [WP-20 developmental checkpoint workflow](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449206506), SUCCESS.  
**Validation:** C++17 Release configure/build; complete CTest **34/34 PASS**.  
**Artifact:** [16354144478](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449206506/artifacts/16354144478), SHA-256 `4682275cdf7268c2d034c0d15c449ff96a75f2b729170fb6fe67cdbd88ace42d`.

### Bounded result

- Added a fail-closed inventory for unreferenced content-addressed checkpoint payload objects.
- The inventory verifies all committed manifests and their referenced payloads before scanning objects; validates object path prefixes and content SHA-256; and reports only valid unreferenced object digests.
- The test simulates an object written before its manifest, confirms orphan classification, corrupts the object to confirm digest mismatch rejection, and restores the original bytes.
- The inventory is read-only. It does not delete orphan objects or temporary files.

### Resource evidence

Logical payload bytes **26,021**; unique content-addressed bytes **26,021** across **9** objects; canonical manifest bytes **2,325**; store time **6,487 μs**; restore-payload verification time **1,103 μs**. Fixture-only measurements.

### Remaining boundary

Object deletion/GC, temporary-file reconciliation, automatic interrupted-publication recovery, schema compatibility hardening, writable WP-18 resume, cross-journal atomicity, production scheduler continuation, authenticated activation authority and production resource budgets remain open. WP-20 overall exit remains open.

---

## 2026-12-10 — WP-20 temporary checkpoint-file inventory

**Branch/PR:** `ana-0.7/wp-19a-learning-entry-protocol`, PR [#17](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/17).  
**Tested commit:** `2a102e860457ab528a94befea6db24a48b58d146`.  
**CI:** [WP-20 developmental checkpoint workflow](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449704246), SUCCESS.  
**Validation:** C++17 Release configure/build; complete CTest **34/34 PASS**.  
**Artifact:** [16355884841](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449704246/artifacts/16355884841), SHA-256 `1c992eaf87c16607f8ffe7f7bd8b6f1fa33a34c27273667b56c0f704eeadb637`.

### Bounded result

- Added a separate temporary-file inventory returning relative path, byte size and content SHA-256 for temporary files under the checkpoint root.
- The orphan content-addressed object inventory now excludes temporary-suffix files and handles them through the separate temporary-file inventory.
- Tests simulate partial object, manifest and active-pointer files, and verify all three are reported separately. The content-verified orphan object remains independently classified.
- No automatic cleanup or multi-file recovery is performed.

### Resource evidence

Logical payload bytes **26,021**; unique content-addressed bytes **26,021** across **9** objects; canonical manifest bytes **2,325**; store time **7,491 μs**; restore-payload verification time **992 μs**. Fixture-only measurements.

### Remaining boundary

Temporary-file cleanup, orphan-object garbage collection, atomic multi-file recovery, schema compatibility hardening, writable WP-18 resume, cross-journal atomicity, production scheduler continuation, authenticated activation authority and production resource budgets remain open. WP-20 overall exit remains open.


## WP-20 bounded ANA-0.6 baseline restore — 2026-12-10

The clean-process checkpoint test now exercises the accepted ANA-0.6 semantic-aware fixed-weight processor and learning-disabled runtime, rather than only a synthetic processor fixture. It captures the actual runtime/model state, persists the checkpoint and its required lineage payloads, launches a separate restore process, reconstructs the fixed processor and runtime components, reopens the WP-16 HistoryIndex, and verifies exact neural parameter identity plus restored SOE/orchestrator state. The test also verifies that an incompatible restore is rejected before the fresh runtime state is mutated.

**Exact validation:** tested commit `2a102e860457ab528a94befea6db24a48b58d146`; WP-20 CI run [48449704246](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449704246) SUCCESS; C++17 Release build; complete CTest **34/34 PASS**; artifact [16355884841](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48449704246/artifacts/16355884841), SHA-256 `1c992eaf87c16607f8ffe7fbd8b6f1fa33a34c27273667b56c0f704eeadb637`.

**Disposition:** the ANA-0.6 clean-process baseline-restore sub-gate is closed for this exercised configuration and fixture. This does not establish cross-version migration, every deployment configuration, learning capability, or permission to activate a developmental checkpoint. The broader WP-20 exit remains open.


## WP-20 exit review disposition — 2026-12-10

WP-20 EXIT NOT MET at branch head `987e7c59de12fe02ee72c2d3815a18e372ea4b01`. Nine PR workflows were green at that head, but CI does not establish writable WP-18A/WP-18B restart continuation or production scheduler continuation. The WP-18 writers reject non-empty journals; typed read-only readers do not rebuild mutable projections. The RECEIVED event omits some provenance fields, preventing lossless projection replay. Integration bundle/review projection deserialization is absent. The scheduler continuation payload is fixture-authored; no production ExperimentRunner/task-provider cursor API was found to consume it and dispatch the next task after restart.

Correction: WP-18 verification helpers do not retain event vectors in verification-only mode, but they currently read the full journal into an `ostringstream`; they are not streaming-memory verification. Prior streaming-memory claims are withdrawn.

Required next: versioned/lossless WP-18 event and projection codecs, explicit resume/replay with single-writer protection and fail-closed partial-commit handling; then a real scheduler cursor with clean-process next-task equivalence against uninterrupted execution. No learning or activation authority is granted. ANA-0.6 remains frozen and learning-disabled.


## 2026-12-10 — WP-20 bounded developmental exit evidence

**Tested code head:** `6b734e2db96dd441502b81c3459f43e98161e12d` on `ana-0.7/wp-19a-learning-entry-protocol`, PR [#17](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/17).

**WP-20 full validation:** [workflow run 48538088653](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48538088653), C++17 Release build, complete CTest **35/35 PASS**. Evidence artifact [16401322355](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48538088653/artifacts/16401322355), SHA-256 `ec28d43aade7633a9f263ef4534bcc337f9e2f029250c1f03ab057ba8947d13f`.

**WP-20 fixture measurements:** logical payload **26,279 bytes**; unique payload **26,279 bytes** across **9 objects**; canonical manifest **2,325 bytes**; store time **4,830 μs**; restore-payload verification **669 μs**. These are single-fixture measurements only, not production performance budgets or per-operation peak memory.

### Functional continuation gates

- **WP-18A:** explicit single-writer `JournalOpenMode::Resume` replays schema-v2 RECEIVED data, including full execution provenance, and reconstructs task/evidence, prediction, feedback, execution, completion/review and correction identity projections. Append is allowed only after the prior encounter is committed and eligibility-reviewed. Incomplete encounters fail closed; legacy schema-v1 records remain read-only. Tests cover reviewed-boundary append, reconstructed correction identity, competing writer exclusion, default CreateNew rejection and incomplete-restart rejection.
- **WP-18B:** explicit single-writer Resume rebuilds canonical reference bundle/review projections and event indexes. Tests cover append-after-restart, duplicate identity rejection, competing writer exclusion and a bundle commit without review that is recovered and reviewed after restart.
- **Production scheduler:** `ExperimentRunner::run_resumable` consumes the generated provider cursor and validates stream/provider/generator/dataset/split/source/config/condition identity before dispatch. The clean child-process test compares next task identity, input fingerprint and deterministic seed with the uninterrupted control. Prediction/evaluation records are synced before cursor advancement; continuation replacement uses a synced temporary file and atomic rename, preserving the prior cursor if replacement fails.

### CI disposition

- WP-18A full regression: [48538088688](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48538088688), SUCCESS.
- WP-18B full regression: [48538088675](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48538088675), SUCCESS.
- WP-16 full regression: [48538089163](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48538089163), SUCCESS.
- ANA-0.6/ANA-0.5 integrated, oracle, resource, and baseline workflows were run for the same tested code head; their final results are retained in the PR checks.

### Bounded limitations retained

No atomic transaction spans WP-16/WP-20 or WP-18A/WP-18B journals. Orphan pins, objects and temporary files are inventoried but not automatically cleaned. A WP-18B bundle committed before review can be resumed; a WP-18A encounter interrupted before eligibility review cannot be resumed under the same identity. Resumed scheduler work writes to a fresh output directory; output-segment aggregation is not implemented. Legacy WP-18A schema-v1 resume, cross-version migration, authenticated activation governance, production-scale resource budgets and per-operation peak RSS remain unsupported. ANA-0.6 remains frozen and learning-disabled; no optimizer update, training, learning activation or production checkpoint activation occurred.

**Disposition:** WP-20 developmental implementation exit is accepted within this bounded scope. WP-19B remains gated behind WP-21 curriculum/retention readiness and separate explicit authorisation. This acceptance is not a production-readiness or learning-benefit claim.


---

## 2026-12-10 — WP-21 curriculum readiness implementation (in progress)

**Branch/PR:** `ana-0.7/wp-21-curriculum-readiness`, PR [#18](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/18) (draft), based on merged main commit `9248bc712a8b119155a95474ab3489b688704ce2`.  
**Protocol:** `research/ANA_0_7_WP_21_SYNTHETIC_DEVELOPMENTAL_CURRICULUM_PROTOCOL.md`, ANA-07-WP21-CURRICULUM-01 v0.1 (design draft).  
**Implementation:** evaluator-side ordered curriculum manifest and fingerprint; task/world/evaluator identity validation; world-level split consistency; phase order; delayed and post-sequence revisit identity/distance checks; score summaries and descriptive retention deltas; deterministic F1/F2/F3/F4 fixture; plus a seven-encounter F1/F2/F3/F4/correction/revisit execution through the accepted ANA-0.6 learning-disabled orchestrator with semantic-aware fixed weights. The runtime fixture checks exact parameter-payload/version immutability and deterministic outputs/final checkpoint across two identical runs.  
**Initial tested code head:** `85e333704ce69812abb2e561d8d19fd8ed5c93b5`; WP-21 run [48545995598](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48545995598), SUCCESS; C++17 Release and CTest **36/36 PASS**; artifact [16405917615](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48545995598/artifacts/16405917615), SHA-256 `abf71607bfbcaf6d479002818642d5d9fbc978152883c83e3a79eb5666e4bca9`. **Expanded tested code head:** `ec3b0dab9f245b2d25a64440a1e82f64c51a0ec3`; WP-21 run [48546991606](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48546991606), SUCCESS; C++17 Release all-target build and complete CTest **37/37 PASS**, including CTest #28 curriculum manifest/metrics and #29 fixed-weight runtime sequence. Artifact [16404974623](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48546991606/artifacts/16404974623), SHA-256 `c6777658ac4b12a9e97dac4e97b912ab3af5c8a2111054356ae9364ebe92b1d1`. Later branch commits update research records only; PR-head CI remains required. Earlier failed attempts are retained: run 48544682332 exposed an invalid test placeholder; run 48545201123 exposed a malformed CMake newline; subsequent commits corrected those defects.  
**Current disposition:** PARTIAL — no WP-21 exit claim. The F4 generator currently uses one canonical structural motif, so seed/name variation is not structural generalisation. The initial manifest/metric fixture is complemented by a bounded fixed-weight runtime sequence test. That sequence is a plumbing/stability probe, not task-level scoring or a manifest-driven per-encounter artifact campaign. Full WP-18 experience orchestration and prediction/feedback integration remain open.  
**WP-19A audit:** WP-18's actual typed eligibility axes are integrity VALID/INVALID/INCOMPLETE and access ELIGIBLE/DEFERRED/EXCLUDED; REDUNDANT/AMBIGUOUS/CONTRADICTORY are not existing typed WP-18 dispositions. WP-19A v0.1 also needs an unambiguous validation-set rule separating frozen pass/fail acceptance from tuning and candidate selection. These must be resolved before WP-19B.  
**Boundary:** no training, optimiser updates, learning activation, production checkpoint activation, external dataset adoption or scientific claim promotion. ANA-0.6 remains frozen and learning-disabled.


## 2026-12-10 — WP-21 v0.2 expanded implementation and full CI evidence

**Branch/PR:** `ana-0.7/wp-21-curriculum-readiness`, draft PR [#18](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/18), based on merged main commit `9248bc712a8b119155a95474ab3489b688704ce2`.  
**Exact tested PR head:** `08c4ca147ee53bf48206b2b0cc87ec8d1226dd92`.  
**WP-21 workflow:** [run 48554133568](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48554133568), SUCCESS; C++17 Release all-target build and complete CTest **39/39 PASS** (WP-21 tests: curriculum/metrics #28, structural transfer #29, manifest-driven fixed-weight sequence #30, WP-18A/WP-18B lifecycle #35).  
**Full PR CI:** all **11/11 applicable workflows SUCCESS** at the same head, including ANA-0.6 final build/hardening, F1-F4 generators, oracle validation, WP-16, WP-18A, WP-18B, WP-20 and WP-21.  
**Artifact:** [16410630037](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48554133568/artifacts/16410630037), SHA-256 `141f205b28ebeaf5a783886dc01ddef81fca8e541b7b8f80c631191e60992722`; includes full CTest/build logs and machine-readable curriculum, matched runtime and WP-18 lifecycle diagnostic artifacts.

**WP-21 v0.2 implementation:** canonical DatasetManifest and world-fingerprint/split enforcement; canonical JSON curriculum manifest; five-axis task-complexity descriptor schema; exact matched-condition manifest validation; 128-seed four-hop structural-transfer F4 generator/oracle fixture with a decoy former-parent path; matched ANA-0.6 semantic-aware and numeric-only fixed-weight runtime sequences; real WP-18A/WP-18B journal lifecycle fixture covering prediction-before-feedback, authorised feedback, commit binding, reference review, incomplete deferral, unreviewed partial bundles and rejection of retroactive integration.

**Current disposition:** PARTIAL — **no WP-21 READINESS_PASS and no merge approval**. The runtime probes preserve diagnostic representations and fixed-weight state; they do not produce task-level answer predictions or a complete evaluator scoring campaign. The structural motif is a deterministic synthetic fixture, not a blinded confirmatory holdout. The lifecycle fixture is separate from the manifest-driven runtime campaign; the WP-18 historical read-only learner-projection/bundle-review enumeration API remains missing. Broader adversarial leakage tests, production resource budgets and per-operation peak-memory evidence remain open.

**WP-19A cross-check:** proposed v0.2/D-0020 now defines source-axis preservation, separate selector dispositions, deterministic duplicate/deferred/conflict rules, Development/Validation/HeldOut roles, exact WP-21 encounter-to-WP-18 experience binding, and the read-only historical projection API prerequisite. D-0019 remains historical acceptance of v0.1 for WP-20 engineering only. D-0020 is proposed, not accepted. No learning, optimiser update, candidate activation or confirmatory execution is authorised.


## 2026-12-10 — WP-21 formal exit review

The WP-21 v0.2 implementation has a successful exact-head C++17 Release build and CTest 39/39, with all 11 applicable PR workflows green at documentation head `9efef2663cb04f0f87f2cae14216d8e603ea9eea`. The source/test head is `08c4ca147ee53bf48206b2b0cc87ec8d1226dd92`; the later commit is documentation-only. Full evidence and artifact identities are recorded above and in the research register.

**Formal disposition:** NOT PASSED / PARTIAL IMPLEMENTATION. See [WP-21 Exit Review](ANA_0_7_WP_21_EXIT_REVIEW.md). The remaining blockers are task-level PredictionData adapter and answer scoring, joined curriculum-to-experience binding, historical WP-18 read-only projections, adversarial leakage/blinded holdout controls, and production resource/peak-memory evidence. WP-19A v0.2/D-0020 remains proposed; no WP-19B training or activation authority exists.


## 2026-12-10 — WP-21 scoped prototype exit and WP-19B authorisation

**Branch/PR:** ana-0.7/wp-21-curriculum-readiness, draft PR #18, based on merged WP-20 mainline 9248bc712a8b119155a95474ab3489b688704ce2.  
**WP-21 disposition:** PASS — SCOPED PROTOTYPE READINESS under D-0021. This supersedes the earlier strict-scope NOT PASSED review for the purpose of entering a bounded prototype; it does not erase the deferred findings or establish confirmatory readiness.  
**Evidence:** WP-21 run [48555981817](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48555981817), C++17 Release build, CTest 39/39 and 11/11 applicable PR workflows; artifact [16409268891](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48555981817/artifacts/16409268891), SHA-256 14ebb21e4620231aaf63cfd34dcd3c536498774e3a782a784b373b2825a6e644.  
**WP-19A:** v0.3 accepted under D-0021. It preserves v0.2's source eligibility axes, event-order checks, Development/Validation/HeldOut roles, exact duplicate semantics, conflict exclusion and provenance. The first prototype captures verified current-process encounter projections and WP-18B review associations live; durable historical enumeration is deferred.  
**WP-19B:** ANA-07-WP19B-PROTOTYPE-01 v0.1 accepted for implementation. One deterministic Development-only batch update may train a task-output readout over the fixed ANA representation processor. Bounds: max 8 examples, one epoch, one stateless-SGD step, learning rate 0.001, gradient L2 cap 1.0, parameter-delta L2 cap 0.001. The candidate is an immutable child checkpoint/fork; it is never activated.  
**Deferred limitations:** joined full-curriculum experience campaign, durable historical projection enumerator, broader adversarial leakage tests, blinded structural holdout and production resource/per-operation peak-memory evidence. These remain visible and block confirmatory/broader claims, not prototype entry.  
**Boundary:** no changes to ANA-0.6 weights or parameter version; no HeldOut training, candidate activation, external dataset adoption, confirmatory campaign or claim promotion.


## 2026-12-10 — WP-19B trainable readout and candidate-checkpoint tranche

**Branch/PR:** `ana-0.7/wp-21-curriculum-readiness`, draft PR #18.  
**Implementation:** `include/ana_learning.hpp`, `src/ana_learning.cpp`, `tests/wp19b_readout_checkpoint_tests.cpp`, CMake test target `ANA_WP19B_Readout_Update_Checkpoint`.  
**Readout:** deterministic softmax readout over the fixed `NeuralOutput::representation`; emits WP-18A `PredictionData`, binds to the exact base parameter version and does not fabricate witness references.  
**Update:** actual one-step stateless SGD, 2–8 Development fixture examples, learning rate 0.001, gradient L2 cap 1.0, parameter-delta L2 cap 0.001. Receipt records ordered experience IDs, feedback event IDs/digests, batch digest and before/after parameter digests.  
**Candidate:** immutable child checkpoint with readout/update state persisted in optimizer-state payload; exact parent ID/manifest digest and frozen neural payload digest are bound. Restore verifies lineage and identical parent neural bytes/parameter version. Rollback selects the verified parent without changing active-checkpoint pointer.  
**Validation:** WP-21 workflow [48646139930](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48646139930), exact code head `ae5f67e6bef9da1a2d3f046bc7d10608a7964f55`, C++17 Release build, **40/40 CTest passed**, including WP-19B actual-update/checkpoint test. Artifact [16456552580](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48646139930/artifacts/16456552580), SHA-256 `aecc34c89733308d38aa6f2f948b12348ca1bc830a37ac5115d37c8de1e5b1e5`. WP-21 workflow now uses `set -o pipefail` so CTest failures propagate through the log tee.  
**Still open:** live batch selection from verified WP-18 Development projections and exact authorized feedback/eligibility/reference events; PredictionCommitted evaluator-barrier integration; one frozen Validation receipt; final exact-head full PR workflow pass. The test uses explicit provenance-bearing fixture examples; it is not an end-to-end curriculum learning campaign.  
**Boundary:** readout only is updated in the isolated candidate. ANA-0.6 neural parameter bytes/version remain unchanged. No candidate activation, HeldOut training or retention/forgetting/transfer/generalisation claim.


## 2026-12-10 — WP-19B tranche exact-head full regression closure

**Reviewed branch head:** `79e8908c954e128a954e59120b7af6067da78efd`, draft PR #18. The code tested at `ae5f67e6bef9da1a2d3f046bc7d10608a7964f55` is unchanged; subsequent changes reconciled README, research register and roadmap status.  
**WP-21:** run [48647142792](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48647142792), C++17 Release build, CTest **40/40 PASS**, including `ANA_WP19B_Readout_Update_Checkpoint`. Artifact [16454579383](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48647142792/artifacts/16454579383), SHA-256 `a5c2a333950566b50e96d2a7cb5df57eb8ccc5dcb916bbd3ef68601651d85041`.  
**Full PR regression:** all **11/11 applicable workflows passed** at the reviewed head, including WP-16, WP-18A, WP-18B, WP-20, WP-21, ANA-0.6 F1-F4 generator/oracle suites, WP-11–WP-13, WP-14 and final hardening.  
**Final hardening:** sanitizer build/tests, package build/install, installed header/library verification and dependency/environment manifest all passed.  
**WP-19B disposition:** the trainable readout, bounded one-step update and isolated candidate-checkpoint commit/restore/rollback tranche is implementation-tested and regression-clean. Still open for WP-19B v0.1: verified live WP-18 eligible Development batch selection, evaluator-barrier integration and one frozen Validation receipt. The fixture test proves the actual parameter update and checkpoint isolation only; it does not establish an end-to-end learning campaign or retention/forgetting/transfer/generalisation benefit.  
**Boundary:** ANA-0.6 neural parameter bytes/version unchanged; only the experimental readout changes. Candidate not activated; HeldOut remains sealed.


## 2026-12-10 — WP-21 scoped readiness and current-head CI reconciliation

**Decision/status:** D-0021 accepts WP-21 v0.3 as **PASS — SCOPED PROTOTYPE READINESS**. This is an engineering/prototype-entry disposition, not a scientific pass and not evidence of learning benefit. The earlier WP-21 PARTIAL / NOT PASSED entries above are retained as historical snapshots and are superseded for prototype-entry purposes only.

**Normative records:** DECISIONS.md (D-0021); research/ANA_0_7_WP_21_SYNTHETIC_DEVELOPMENTAL_CURRICULUM_PROTOCOL.md v0.3; research/ANA_0_7_WP_21_EXIT_REVIEW.md; and the corresponding WP-21 entries already present above in this ledger and in research/RESEARCH_REGISTER.md.

**Reviewed readiness evidence:** WP-21 scoped exit review reviewed head 380d30ac6ee3b8f993ea53aec827a42edd3ccd67; C++17 Release CTest **39/39 PASS** and 11/11 applicable PR workflows passed at that reviewed head; artifact [16409268891](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48555981817/artifacts/16409268891). The subsequent WP-19B readout/checkpoint test passed **40/40 CTest** at code head ae5f67e6bef9da1a2d3f046bc7d10608a7964f55 (run [48646139930](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48646139930), artifact [16456552580](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48646139930/artifacts/16456552580)).

**Current PR-head revalidation:** branch ana-0.7/wp-21-curriculum-readiness, draft PR [#18](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/18), head 97d8dd7d3ca2e1b5e4fb499419b669fa7f78a85f. All **11/11 applicable pull-request workflows completed SUCCESS** at this exact head. The WP-21 workflow [48647883256](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48647883256) completed SUCCESS and produced artifact [16455558687](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48647883256/artifacts/16455558687). Final ANA-0.6 hardening [48647883350](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48647883350) also completed SUCCESS, including sanitizer, package/install and licence-audit jobs.

**Disposition:** WP-21 scoped readiness is recorded and the branch CI at the reviewed current head is green. WP-21 readiness execution itself remains learning-disabled. D-0021 separately authorises only the bounded WP-19B prototype; the live WP-18 eligible batch selector, evaluator barrier and frozen Validation receipt remain outstanding. No WP-22 experiment has been run or authorised.

**Forward plan:** D-0022 records WP-22 planning as a controlled comparison of parameter updates disabled/enabled while separating SOE retrieval and HLG context factors, with acquisition, delayed revisit, correction, transfer, retention/forgetting and resource costs reported separately. See research/ANA_0_7_WP_22_CONTROLLED_COMPARISON_PLAN.md. This is protocol-planning scope only; WP-19B v0.1 closure, a frozen WP-22 protocol and separate execution authorisation remain prerequisites.


## 2026-12-10 — WP-19B live selector and Validation receipt implementation submitted for CI

**Status:** IMPLEMENTATION TRANCHE PRESENT — exact-head CI pending; not yet an implementation pass.

The branch now includes:
- `DevelopmentBatchSelector` capturing the current verified WP-18A learner projection and exact lifecycle event identities/digests before the next encounter, with exact WP-21 curriculum and Development split binding.
- Exact authorised feedback-event/policy verification, prediction-before-feedback ordering, WP-18A integrity/learning source axes, WP-18B reference bundle/review checks or explicit no-reference declaration, and deterministic duplicate/disposition accounting.
- A live test that executes the WP-18A prediction barrier (PredictionCommitted append/flush before evaluator callback), appends feedback afterwards, and constructs a Development-only batch from the verified in-process journals.
- A frozen Validation manifest restricted to the DatasetManifest Validation partition, with evaluator targets isolated from the readout input; an inference-only Validation pass produces a receipt bound to parent/candidate, readout digest, Development batch and exact Validation manifest.
- Candidate checkpoint schema v3 persists the Validation receipt in the immutable candidate envelope; restore verifies the receipt binding. The parent neural payload/version and active pointer remain unchanged.

**Tests added/extended:** `ANA_WP19B_Live_Development_Selector` now exercises live encounter capture → Development batch → one update → one Validation receipt → immutable candidate commit/restore/rollback. `ANA_WP19B_Readout_Update_Checkpoint` also checks receipt persistence/restore.

**Current head:** `c72d99ad7e6d28223f35e78ba5368b84dc5309ba`, draft PR #18. The latest source head has not yet produced a workflow-run record; exact-head CI must be triggered and reviewed before implementation acceptance. No CI pass is claimed yet.

**Remaining before WP-19B v0.1 implementation exit:** resolve any exact-head build/test/CI failures; review the resulting test and artifact evidence; verify full regression and hardening at the final head; update the WP-19B exit review and PR description. No candidate activation, HeldOut access, repeated training or WP-22 experiment is authorised.


**2026-12-10 implementation tightening:** candidate commit and Validation evaluation now require the exact `DevelopmentLearningBatch` object, not a free-form batch digest/manifest string. They cross-check canonical manifest, selected experience order, feedback event IDs/digests and DatasetManifest identity against the update receipt. The evaluator consumes a single in-memory Validation allowance, checks the frozen parent has no prior candidate child, and marks restored candidates as having exhausted the Validation allowance. The live test checks second Validation and second candidate rejection. Current source head: `c72d99ad7e6d28223f35e78ba5368b84dc5309ba`; CI evidence remains pending.


## 2026-12-10 — WP-19B live selector and frozen Validation gate implemented; CI outstanding

**Current branch head:** `545f2e5253b58e5aac0f4c7b0e73029cdbe6a11c` on `ana-0.7/wp-21-curriculum-readiness`, draft PR #18.

**Implementation now present:**
- Live in-process WP-18A/WP-18B evidence capture and deterministic Development-only batch selection, with exact source event, feedback, eligibility/reference and duplicate disposition binding.
- PredictionCommitted is appended/flushed before the evaluator callback; feedback is appended after the barrier.
- Candidate update/commit requires the exact validated `DevelopmentLearningBatch`, cross-checking canonical manifest, selected experience order, feedback event IDs/digests and dataset manifest identity against the update receipt. A free-form non-empty batch-manifest string is insufficient.
- Frozen Validation manifest is bound to the DatasetManifest Validation partition. Expected labels remain evaluator-only; readout receives only the representation. Evaluation does not mutate readout parameters and consumes a single Validation allowance.
- Candidate checkpoint stores the content-addressed Validation receipt in its immutable optimizer-state envelope. Restore verifies the receipt and restores the Validation allowance as exhausted. A second candidate child from the same frozen parent is rejected.
- Tests: `ANA_WP19B_Live_Development_Selector` exercises the lifecycle-to-candidate path; `ANA_WP19B_Readout_Update_Checkpoint` exercises update, Validation receipt and checkpoint persistence/restore.

**Validation status:** implementation has not yet passed exact-head CI. The earlier WP-21 workflow run at head `77bbaffdf3d678d63da22b6b30d97548757f2dbd` was cancelled during the build step after subsequent branch updates; no workflow runs are currently recorded for head `545f2e5253b58e5aac0f4c7b0e73029cdbe6a11c`. No CI pass is claimed.

**Remaining v0.1 exit:** obtain exact-head C++17 Release all-target build, complete CTest, all 11 applicable PR workflows and final hardening evidence; inspect logs/artifacts; write and accept the WP-19B exit review. PR #18 remains draft/unmerged. ANA-0.6 is unchanged; no candidate activation, HeldOut use, repeated update or WP-22 experiment is authorised.


## 2026-12-11 — WP-19B v0.1 bounded implementation exit and exact-head evidence

**Disposition:** PASS — BOUNDED IMPLEMENTATION EXIT. The implementation and test gate for ANA-07-WP19B-PROTOTYPE-01 v0.1 is met. This is an engineering acceptance only; it is not a scientific learning-benefit result.

**Reviewed code head:** `630bae6b6da392d88993ea3f945e4b3cc0ad4029` on `ana-0.7/wp-21-curriculum-readiness`, PR #18. Exact-head WP-21 workflow [48682440669](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669) completed SUCCESS across all three jobs:

- **C++17 Release all-target build and complete CTest:** PASS, **41/41**. Both `ANA_WP19B_Readout_Update_Checkpoint` and `ANA_WP19B_Live_Development_Selector` passed. Required WP-21 curriculum readiness, structural transfer, experience lifecycle, learning-disabled sequence and task generator/oracle test registrations were verified.
- **ASan/UBSan:** all targets built; the two WP-19B tests passed **2/2** with address and undefined-behavior sanitizers enabled.
- **LeakSanitizer:** the two WP-19B tests passed **2/2** with leak detection enabled.
- **Release package/install:** all installable targets built; package installed; WP-19B public headers, library and exported CMake targets verified.

**Artifacts and digests:**
- Release/test artifact [16472675874](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669/artifacts/16472675874), SHA-256 `e6448f2eab2ce52bf145ebda6d4e9eda9b5d6bf002b53d87cdd540add0810222`.
- Sanitizer artifact [16473480544](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669/artifacts/16473480544), SHA-256 `8e7aba59d5a588ffd876b261004f368fe85e507c5ef586dbf7077677732177a7`.
- Package/install artifact [16471793177](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669/artifacts/16471793177), SHA-256 `6f65335e9a566e577644160e0dfa106809124359edbc41db0a1d145c4268aa83`.

**Exit criteria review:** deterministic readout and WP-18A PredictionData adapter; exact fixed-base parameter-version binding; verified live WP-18A/WP-18B Development-only selection; prediction append/flush before evaluator callback; authorised feedback/event provenance; bounded one-step SGD and gradient/delta limits; immutable parent and ANA-0.6 neural payload; child checkpoint lineage, persistence, restore and rollback; one Validation-partition-only, evaluator-only, non-mutating pass and content-addressed receipt; Release regression, sanitizer and package/install evidence are all implemented and tested. The test fixtures cover the bounded execution path; they are not a full developmental learning campaign.

**Historical reconciliation:** prior entries stating that live selection, the evaluator barrier or Validation receipt remained open are historical snapshots superseded by this entry and `research/ANA_0_7_WP_19B_EXIT_REVIEW.md`. Earlier failed/cancelled CI attempts and the serializer/fixture/restore defects found during hardening are retained as history; the corrected final code head passes the evidence above.

**Boundary:** ANA-0.6 representation weights, neural payload bytes and parameter version are unchanged. Only the isolated task-output readout is updated inside an experimental child checkpoint. No candidate activation or active-pointer change occurs; HeldOut remains sealed. No retention/forgetting benefit, transfer, generalisation, structural learning or architecture superiority is claimed. Deferred work remains: durable cross-process historical projection enumeration, joined full-curriculum experience campaign, broader adversarial leakage tests, blinded structural holdout, production resource budgets and per-operation peak-memory evidence. WP-22 requires a separate frozen protocol and explicit execution authorisation.

**PR workflow note:** this evidence identifies the successful branch-push workflow at the exact reviewed code head. A separate `pull_request`-event workflow run was not present in the run listing while PR #18 remained draft; required PR checks must be inspected after the PR is marked ready for review and before merge.


## 2026-12-11 — WP-19B repository integration and merge gate

**Implementation disposition:** WP-19B v0.1 bounded implementation exit remains PASS at reviewed code head `630bae6b6da392d88993ea3f945e4b3cc0ad4029`, supported by workflow [48682440669](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669) and the three preserved artifacts recorded above. The exact acceptance and claim boundary are in [WP-19B Exit Review](ANA_0_7_WP_19B_EXIT_REVIEW.md).

**Repository integration:** PR #18 has been marked ready for review; its description and protocol status now reflect the bounded implementation PASS. README, roadmap, protocol, research register, evidence ledger and exit review are reconciled. Branch workflow [48683560971](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48683560971) ran against the documentation-reconciled branch head: C++17 Release build/full CTest and package/install jobs completed SUCCESS; ASan/UBSan/LeakSanitizer hardening was still in progress at the time of this entry. This run is a branch-push workflow, not proof that all PR-required checks have passed.

**Merge gate:** do not merge until sanitizer hardening and all applicable PR checks complete successfully, the final PR head is verified, and GitHub reports the PR mergeable. No source changes are implied by this documentation reconciliation. ANA-0.6 remains frozen; the WP-19B candidate remains unactivated; HeldOut remains sealed; WP-22 execution remains separately unauthorised.


## 2026-12-11 — WP-19B PR merge and final PR-workflow verification

PR [#18](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/18) was merged to `main` at [`f93c2678c6158dacdd85d9424c467ee01e789a63`](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/commit/f93c2678c6158dacdd85d9424c467ee01e789a63). The merged PR head was `8ba1d4043e4521aa8bdb225c5fab48e4e096a381`. All **11/11 applicable pull-request workflow runs** and **17/17 individual check runs** completed SUCCESS on that exact PR head. The passing matrix includes ANA-0.6 final build/hardening, CI-01, CI-09, CI-11, CI-12, CI-13/14/15, CI-16, WP-16, WP-18A, WP-18B, WP-20 and WP-21, together with the WP-19B sanitizer and package/install jobs.

The WP-19B implementation evidence remains exact-head workflow [48682440669](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48682440669), with Release CTest **41/41**, ASan/UBSan **2/2**, LeakSanitizer **2/2**, and package/install interface verification. The documentation/workflow reconciliation run [48683560971](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/48683560971) completed all three jobs SUCCESS. The comparison from the validated code head through the final PR head shows only documentation files changed after the validated code head; no source or test-file changes were introduced after it.

**Post-merge boundary:** WP-19B v0.1 bounded implementation exit is closed and merged. ANA-0.6 remains frozen and learning-disabled; only the isolated readout update is present in the experimental candidate implementation, which is not activated. HeldOut remains sealed. No learning benefit, retention/forgetting benefit, transfer, generalisation or architecture-superiority claim follows. WP-22 execution remains separately gated by a frozen protocol and explicit authorisation.
