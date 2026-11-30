# ANA-0.2 — Upstream Research and Component Audit

**Audit date:** 2026-11-30  
**Status:** Completed as a source/evidence review; no upstream code imported and no runtime benchmark executed  
**Purpose:** Decide what ANA may safely learn from, reuse, or keep independent from HLG and Aberconics Framework.

## 1. Executive decision

ANA has a viable upstream temporal-memory substrate, but no single upstream component currently supplies the complete ANA architecture.

The strongest candidate for ANA's first vector-valued memory primitive is Aberconics Framework's `gfe::digital` memory API. It stores a vector state and a vector trace for every memory channel, and is available in the current C++ `main` together with a C ABI. The existing GFE/ABERSOE runtime remains a complementary candidate where general dynamical operators, SOE fitting, diagnostics or its scalar-channel memory formulation are required.

The persistent `HierarchicalMIN` runtime is also present in current Aberconics `main`. It supplies native-owned scalar-chain hierarchy state and multi-level feedback, but it is not the same thing as a persistent vector-valued digital hierarchy. The two memory APIs and their orchestration surfaces must not be conflated.

HLG provides important architectural and experimental evidence for typed relational storage, evidence provenance, witness-preserving composition, observed-state retrieval and the separation of retrieval from learning. Its relevant H0/H1/Task 11 branches remain independent, unmerged workstreams. HLG has no repository licence declaration or root licence file in the inspected snapshot; ANA must not copy HLG source code unless explicit reuse permission or a licence is supplied. Design lessons may be independently implemented with attribution.

**No primary ANA architecture is selected by this audit.** The next stage must specify and test the minimum interfaces before committing to a combined implementation.

## 2. Repository and licence snapshots

| Repository | Snapshot | Licence | Reuse position |
|---|---|---|---|
| ANA | Initial `main` at audit start: `3812e636a0c2077ae2a7036c06563be28e4f8a3b`; foundation merged as `1192acbccc8c1834fd41b0cb095db978a0b0597f` | GPL-3.0 | ANA foundation PR #1 merged before this follow-up PR |
| Aberconics Framework | `main`: `48228f8c326c0e8546855eb898d374453d705b77` | GPL-3.0 | Licence-compatible candidate; preserve notices and GPL-3.0 obligations |
| HLG / Relational Grassmannian Research | `main`: `1d0197253cb1c0215d6094a27be82ab04a88541d` | No licence declared; no root LICENSE/COPYING file found | Do not copy or vendor source code without permission |

ANA and Aberconics both declare GPL-3.0, so reuse can be considered under the same copyleft licence, subject to preserving notices and complying with its terms. This is a repository-level compatibility finding, not legal advice.

HLG's public availability does not itself grant a code-reuse licence. Keep HLG implementation out of ANA until permission/licensing is resolved.

## 3. HLG research evidence audit

### 3.1 Main-branch E-series evidence

The HLG main experiment register records E00 implementation validation as accepted, E01-A through E01-C as complete, and E02-A through E02-C as complete. The E-series is useful for identifying what temporal and relational primitives have actually contributed under controlled synthetic tasks.

Key claim boundaries recorded by HLG:

- E01 supports a task-specific slow-timescale contribution in the tested retrieval/composition task. It does **not** show that a four-channel SOE bank universally beats a slow-only bank.
- E01-B found no aggregate composition advantage from a larger SOE channel bank over the tested capacity/interference frontier.
- E01-C identified duplicate-event accumulation and false-path competition as important failure mechanisms.
- E02-B/C passed their 54-cell campaigns, but the graph is built from explicitly observed events. Its traversal is a retrieval reference, not evidence of open-world relation discovery.
- E02-C corrupts the observation stream before both graph and memory receive it. It is not a clean-memory-then-outage recovery test.
- HLG explicitly records that its E01/E02 results are synthetic and do not establish a general Grassmannian advantage.

**ANA implication:** treat SOE channel count, persistence, and explicit relation storage as hypotheses to compare, not automatic sources of performance gain. Use targeted ablations and matched information access.

### 3.2 M4 relational evidence

The HLG M4 confirmatory ledger records typed relational evidence, witness-preserving composition, lifecycle/revision handling and first-failure diagnostics. It records a frozen 120-world confirmatory partition and corrects earlier development claims where different random seeds reused the same structural topology.

The supportable conclusion is bounded: structured relational systems can retain, select and compose typed evidence with explicit provenance on the tested synthetic task families and depths. It does not establish open-world discovery, arbitrary composition depth, broad domain transfer, language understanding or general geometric superiority.

The M4 work is on `research/hlg-m4-preimplementation-ledger` (PR #32, open against main) and dependent implementation branches. It is not an integrated HLG main capability in this snapshot.

### 3.3 H0/H1 architecture evidence

H0 defines a three-level hierarchy with grounding, relational abstraction and context/control roles. It distinguishes event time from observation time, uses a fixed timestep and synchronises levels from a common pre-step snapshot.

Its SOE bridge embeds a Python SOE channel matrix into native `u` by row-major flattening. This embedding is lossless as an encoding operation, but the native hierarchy's evolved `u` is a different dynamical state; reshaping it later does not reconstruct or update the Python SOE bank. The bridge updates Python SOE banks transactionally and sends their candidate values as feedback to the native runtime.

H1 keeps two relational architectures:

- **HLA:** learned upper-level feature readouts, no persistent relation-instance store; exact witnesses are validated against caller-supplied evidence.
- **HLB:** one bounded canonical typed relation store, level-scoped indexes and witness-preserving composition.

The H1 architecture review reports both architectures at 100% on the tested G1 composition conditions. In G2 outage without replay, HLA scored 0% and HLB 100%; with replay, both scored 100%. They matched on the tested late-arrival and negative-control cases. This supports a workload-specific persistence advantage for HLB, not universal HLB superiority.

The H1 P6 campaign supports finite-horizon coupled execution and rollback under its frozen runtime, gains, input bounds and operating envelope. It is not a global stability theorem. The ledger preserves failed P6 v1/v2 runs; the v3 diagnostic also reported a maximum native level-state norm of 1,212.797 where no native-state norm bound had been declared. Later v4 acceptance added a finite native-level envelope. ANA should retain that distinction between a passed declared bound and an unbounded claim.

The H0/H1 work is stacked and unmerged:
- PR #47 H0 is based on the M4 ledger branch.
- PR #48 H1 is based on H0.
- PR #49 learning mechanisms is based on H1.
- PR #50 learning runtime is also based on H1 and currently reports `mergeable=false`.
- PR #52 bAbI campaign is based on the H1 learning-runtime branch.

Do not import any of these branches as if their changes were already in HLG main.

### 3.4 Learning versus observed-state retrieval

HLG's cross-generation ledger explicitly separates:
1. observed-state memory and retrieval;
2. structured reasoning/evidence use;
3. learning and prediction.

Its Task 11 Wave 2 implementation uses a Lane A observed-state retrieval path and a separate Lane B learned temporal-prediction path. The four-unit HLA/HLB × full/no-learning pilot was run with the same seed and frozen partitions. The accepted aggregate reports Lane A at 100% exact match, 100% coverage, 100% support-witness recall and 0% false-witness rate. The best reported Lane B forecast coverage was approximately 3%.

The original four units completed, but their first aggregate acceptance failed because of an acceptance-script NameError. A later aggregate-only reacceptance of the preserved immutable artifacts passed. Subsequent green contract/build workflows skipped the four-unit matrix; they must not be described as fresh pilot executions. An earlier HLB/full-learning resource preflight exceeded its then-frozen Python-allocation and worker-RSS ceilings; later task-solving-first policy deferred that preflight but did not turn the exceedance into a pass.

The H1 hybrid prediction/learning/evidence contract is partly normative design, not proof that all proposed semantic prediction, temporal eligibility, event-role learning and consolidation mechanisms are implemented.

**ANA implication:** high query accuracy over already observed structured information is not evidence of acquisition or forecasting. ANA must score retrieval, composition, learning, prediction and generalisation independently.

## 4. Aberconics Framework component audit

### 4.1 Build and numerical substrate

Current Aberconics main contains an installable C++ `gfe_core` library, C ABI, ABERSOE runtime, vector-valued digital memory, hierarchy, diagnostics, renormalisation and C++ tests. The CMake project requires C++17 and builds the core and its tests. ANA should therefore retain C++17 compatibility initially rather than impose C++20 without a demonstrated requirement.

The backend selector currently reports only `CpuReference` as available. CPU BLAS, CUDA, HIP and SYCL are named but explicitly scaffolded/unimplemented. The current core is not a GPU-accelerated backend. The CPU reference path is a straightforward scalar/vector loop implementation; ANA's computational scaling must be measured rather than inferred from backend enum names.

### 4.2 Vector-valued digital memory — strongest first candidate

The current main source provides `gfe::digital::MemoryConfig`, `MemoryKernel`, `MemoryState`, `step` and `run_sequence`, plus C ABI functions `gfe_c_digital_step` and `gfe_c_digital_run_sequence`.

- State vector `u` has dimension D.
- Memory state `chi` is contiguous row-major `[channel_count, state_dim]`, with C×D values.
- Each channel has a positive decay rate and weight.
- Input-driven and negative-feedback forms are supported.
- The discrete update is explicit Euler; each feature dimension receives its own weighted sum over channel traces.
- Validation checks dimensions, finite values, positive decay rates and valid timestep.
- C++ tests cover both forms, sequence/step parity, C ABI output sizes and undersized-buffer behavior.

This is a much better dimensional fit for ANA's vector-valued neural representations than the scalar-channel ABERSOE interface. It is nevertheless a **memory primitive**, not a neural network, relational store, predictive learner or complete hierarchy. Its C ABI exposes step and sequence calls, not a native persistent vector-hierarchy handle.

### 4.3 GFE/ABERSOE scalar-channel runtime

The GFE/ABERSOE path provides:
- SOE kernel fitting with NNLS projected-gradient and Prony backends;
- spectral summaries and kernel utilities;
- augmented dynamics with operator callbacks;
- deterministic and seeded-stochastic runs;
- formulations A, B and C;
- optional Hebbian/Oja weight adaptation.

In this path, `chi` has one scalar per memory channel. The weighted memory feedback is reduced to a scalar and injected at one configured state coordinate (`coupling_index`). The general operator callbacks make this path more flexible for nonlinear dynamical systems, but the memory-to-state coupling is not a vector-valued per-feature memory interface.

The optional ABERSOE Hebbian/Oja rule changes memory weights during a run. It is disabled by default and is not a general mechanism for semantic association, event prediction or neural representation learning. Do not label this mechanism as the full ANA learning system.

### 4.4 Hierarchical MIN and persistent native runtime

Current Aberconics main contains:
- C++ hierarchy levels with their own ABERSOE state and kernels;
- bottom-up vector forcing;
- top-down positive-kernel modulation;
- per-level spectral diagnostics and renormalisation utilities;
- a persistent C ABI runtime with opaque 64-bit handles, native-owned state, multi-level addressed feedback, per-handle serialisation, state retrieval and validated restore.

The C++ stepper computes couplings from a common pre-step hierarchy state and advances each level once per synchronisation cycle. It currently requires all levels to share the same timestep; different timescales are represented through kernel decay rates, not independent per-level integration clocks. The phase-1 model permits at most one top-down coupling per target level.

Important interface boundaries:

- The persistent C ABI chain is a constrained scalar custom-chain representation; it does not expose arbitrary C++ callbacks.
- The C ABI's custom top-down mapper reduces the source observable to a bounded scalar magnitude before modulating the target kernel. It is not a structured vector-valued top-down context channel.
- The persistent API resets each level's active kernel from the immutable chain specification at the start of each event to preserve the existing D4B numerical contract. Do not assume top-down kernel changes accumulate as a persistent learned parameter.
- The public handle API provides state retrieval and restore arrays, but not a self-contained native checkpoint byte-serialization API. A caller must preserve the immutable specification and capture/restore the relevant state explicitly.

PR #11 remains open/draft, but a fresh comparison shows its implementation is already present in current `main`; the remaining branch difference is a documentation update against an older base. HLG H1's pinned Aberconics revision `2539df6bda7ef3c9dd7c707abe26eff8bdbb59de` already contains the persistent-handle API. Current main is four commits ahead of that pin, with the subsequent comparison changes concentrated in `hierarchical_min.cpp` and its unit tests.

### 4.5 Renormalisation and pruning

The C++ hierarchy renormalisation module can convolve finite SOE kernels, fit a positive SOE approximation, optionally prune by a relative weight threshold, report fit error and spectral drift, and run a plugback check. Its diagnostics identify fit instability, over-pruning and plausible channel merging.

This is a deterministic kernel approximation/compression tool. It is not, by itself, an activity-driven learning policy that proves a neural hierarchy should grow or shrink.

## 5. Aberconics E/F and G4 evidence

### 5.1 F0 runtime boundary

The main-branch E-F0 documentation describes a runtime spine with phase scheduling, persistent session state, checkpoint/restore, trace windows and stability monitoring. It explicitly states that:
- the kernel is frozen in F0;
- prediction error is a last-state diagnostic, not a trained predictive-coding head;
- PRUNE and GROW are observable proposal phases and do not mutate channel count;
- actual channel birth/death belongs to later work.

Therefore ANA must not treat F0 as an already validated self-learning or adaptive-structure system.

### 5.2 G4.2 vector hierarchy evidence

The corrected G4.2 work is on independent branches stacked above the vectorized digital ABI work, not on Aberconics main. The branch uses structured vector messages, tanh plus L2 clipping, previous-event states and simultaneous level stepping. Its corrected static screen ran 18 H×C×D configurations concurrently, then selected a configuration.

The recorded three-seed/three-epoch validation screen found:
- no general QA3/QA5 advantage from greater hierarchy depth;
- H4-C6-D64 as the QA3-first selector winner;
- H2-C4-D64 as a more efficient alternative and H2-C6-D64 as a strong QA5 alternative;
- D=128 did not provide a useful average gain over D=64 in that screen, while increasing compute;
- higher capacity produced only modest average gains relative to cost.

The adaptive follow-up recorded 24 channel births and zero deaths. Accuracy was effectively neutral against the static comparison, while compute increased. The original 5% growth-share threshold was too permissive for the tested channel counts. A newer branch implementation adds a 1% minimum-to-maximum activity pruning test and rebuilds the C++ stepper when topology changes, but the recorded campaign still did not demonstrate a channel death. The longer-epoch branch tests three retained candidates at 12 epochs with checkpoints at epochs 3, 5, 8 and 12; that comparison is static and explicitly disables prune/grow.

These are useful engineering and experimental design lessons, not a validated adaptive hierarchy result. The G4.2 branch is five commits ahead of `f/vectorized-cpp-digital-abi` and both are substantially diverged from main; no matching open PR was found in the current PR inventory.

## 6. Reuse disposition for ANA

| Upstream element | Disposition | Reason |
|---|---|---|
| `gfe::digital` vector-valued memory | **Preferred first memory candidate; test before pinning** | Native C++ vector-valued per-feature traces and C ABI already exist |
| GFE SOE fitting and spectral diagnostics | **Reuse selectively** | Useful where ANA needs kernel fitting/measurement; not a substitute for neural learning |
| ABERSOE scalar-channel dynamics | **Optional comparator / specialised engine** | Rich operator callbacks, but scalar memory feedback is a dimensional limitation for general vector features |
| Persistent Hierarchical MIN C ABI | **Reference implementation and baseline** | Persistent state and feedback are available, but scalar chain, fixed-dt and scalar top-down limits remain |
| C++ hierarchy renormalisation | **Use only for kernel approximation/compression questions** | Not equivalent to learned structural adaptation |
| Aberconics F0 runtime | **Reuse concepts, not as completed autonomy** | F0 freezes kernels and PRUNE/GROW are non-mutating proposals |
| Aberconics G4.2 vector hierarchy | **Independent branch evidence; do not silently vendor** | Stacked, diverged and workload-specific; recorded adaptive campaign did not demonstrate pruning |
| HLG HLA/HLB architecture distinctions | **Use as competing design hypotheses; clean-room ANA implementation** | Strong evidence lessons, but HLG has no declared source licence |
| HLG typed relation store / witness composer code | **Do not copy** | No licence or explicit reuse permission established |
| HLG research protocols and claim boundaries | **Adopt as attributed research lessons** | Evidence policy and distinctions are relevant without importing code |

## 7. Architecture implications and unresolved interface questions

Before ANA-0.3 freezes an architecture, it must decide and document:

1. **Memory state ownership:** which component owns feature state `u`, per-channel traces `chi`, and the event/update clock?
2. **Relational evidence ownership:** are observed facts append-only, mutable, bounded, or externally replayed? How are IDs, time, context, provenance and witnesses retained?
3. **Neural role:** what is learned from raw/noisy observations that cannot be solved by a deterministic relational executor?
4. **Prediction contract:** predictions must be issued before the target is observed, carry a model fingerprint and evidence cutoff, and be scored only against eligible future observations.
5. **Hierarchy coupling:** should ANA begin flat, or is there a measured requirement for a vector-valued N-level runtime? The current scalar persistent hierarchy and G4.2 Python vector hierarchy are not interchangeable.
6. **Clock semantics:** do all levels share a global timestep, or does ANA require independently scheduled timescales?
7. **Adaptation:** separate kernel fitting, kernel compression, activity-driven birth/death, and learned policy selection. They are different mechanisms.
8. **Compute scaling:** current backends are CPU-reference only. Measure O(C×D) memory work, level count, bridge overhead, persistent-state cost and end-to-end task quality before proposing GPU or parallel execution.

## 8. Recommended next sequence

1. Complete ANA-0.3 architecture specification with at least two explicit alternatives:
   - flat vector-valued memory + relational evidence layer + neural readout;
   - hierarchical vector-valued memory + relational evidence layer + neural readout.
2. Define the component contracts and state ownership boundaries before selecting an upstream API.
3. Build a tiny ANA C++ integration spike against the current Aberconics `gfe::digital` API and compare it with a scalar ABERSOE baseline. Keep this as implementation validation, not a performance claim.
4. Add a minimal relational evidence store in ANA-owned code; do not copy HLG source.
5. Only then freeze ANA-E1: observed-state retrieval and structured composition without learning, followed by controlled neural-learning comparisons.

No upstream repository was modified by this audit.
