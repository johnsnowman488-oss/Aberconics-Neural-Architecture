# ANA Research Operating Policy

**Policy version:** 0.1  
**Status:** Initial operating policy; amend through a recorded decision  
**Applies to:** All ANA research, implementation, benchmarks, and CI campaigns

## 1. Objective-driven work

Every workstream must identify the research or engineering question it resolves, the evidence motivating it, and the decision that its result can inform. Avoid work that does not advance an active objective or remove a demonstrated blocker.

## 2. Research lineage

Every experiment has a stable identifier, parent objective, protocol version, source commit, configuration, dataset identity, seeds, outputs, and conclusion. Dependent branches must record their parent branch and base commit. A branch must not silently rely on changes that exist only in another unmerged branch.

## 3. Evidence classes

Classify evidence as one or more of:
- **Implementation:** build, API, test, numerical or runtime correctness.
- **Diagnostic:** mechanism inspection, profiling, failure analysis or ablation.
- **Exploratory:** hypothesis-generating observations; not confirmatory.
- **Confirmatory:** evidence from a frozen protocol and designated independent evaluation data.
- **External replication:** independently reproduced evidence, with environment and deviations recorded.

A CI pass alone does not establish a scientific claim.

## 4. Frozen protocols and changes

Before confirmatory execution, freeze the research question, hypotheses, variants, dataset and split identities, seeds, metrics, acceptance criteria, resource budget, and analysis plan. Any material post-freeze change creates a new protocol version and a new run lineage. Do not retrospectively change acceptance criteria to fit observed results.

Exploratory work may iterate, but must be labelled exploratory and must not be reported as confirmatory.

## 5. Data integrity and leakage

Record data provenance, licence, generation procedure, split construction, transformations, and checksums where practical. Keep training, validation, and confirmatory/test partitions distinct. Hidden labels, generator state, future observations, and answer keys must not leak into model inputs or selection decisions. Confirmatory data must not be used for tuning.

## 6. Capability separation

Report observed-state retention/retrieval, structured reasoning, representation learning, prediction, adaptation, and out-of-distribution generalisation separately. Success on known structured facts does not establish the ability to learn facts from raw or noisy observations. Prediction performance must use genuinely future or otherwise held-out targets.

## 7. Fair comparisons

Comparators must receive equivalent information and evaluation opportunities. State differences in pretraining, parameter count, data access, memory budget, compute, tuning effort, and external tools. Report both controlled comparisons and practical-system comparisons separately; do not conflate them.

## 8. Reproducibility and artifacts

Record source commit, dirty-tree status where relevant, compiler and dependency versions, build flags, hardware/runtime environment, configuration, random seeds, run IDs, logs, raw predictions, metrics, and artifact identifiers. Preserve sufficient artifacts to independently recompute reported metrics.

## 9. Negative and superseded evidence

Never erase failed, invalid, partial, or superseded experiments. Record why a run is invalid or superseded and link its replacement. Distinguish a scientific failure from an implementation failure and from an invalid execution.

## 10. Mathematical and numerical honesty

Classify claims as formally derived/proved, numerically verified under stated conditions, empirically observed, engineering assumption, or open hypothesis. State parameter domains and assumptions. Do not generalise a stability or positivity result beyond the equations and conditions actually checked.

## 11. Computational accounting

Measure research execution cost separately from deployed/operational cost. Where relevant report wall time, CPU/GPU time, peak RAM/VRAM, storage, throughput, latency distribution, energy/cost if available, and scaling with workload size. Include failed/retried compute in campaign accounting.

## 12. Branch independence and upstream reuse

An unmerged HLG or Aberconics branch is not part of upstream `main` and is not an accepted ANA dependency. Record exact commit, branch, PR/base relationship, validation evidence, known limitations, licence status, and integration decision. Use immutable commit pins for dependencies. Do not copy upstream implementation code until its licence and attribution requirements are verified.

## 13. Parallel work

Parallelise independent investigations and experiment variants when they share frozen interfaces and protocols. Define file ownership and branch dependencies first. Avoid parallel edits to the same files and avoid bundling unrelated work into one integration. Parallel CI jobs must represent distinct, identifiable variants—not repeated executions disguised as independent evidence.

## 14. Claim boundaries

Every report states:
1. what was measured;
2. what the result supports;
3. what it does not support;
4. limitations and unresolved confounds;
5. the next decision.

Do not use broad terms such as "learns", "generalises", "adaptive", or "hierarchical reasoning" unless the experiment operationally tests that capability.

## 15. Progress without procedural deadlock

Policies exist to protect evidence, not to create unnecessary gates. Once the predeclared objective and acceptance criteria are met, record the decision and proceed. Do not add new retrospective gates. If a criterion proves irrelevant or impossible to measure, document a protocol amendment and rationale before the next confirmatory run.

## Result vocabulary

Use these labels consistently:
- `IMPLEMENTATION_PASS`
- `DIAGNOSTIC`
- `EXPLORATORY`
- `SCIENTIFIC_PASS`
- `SCIENTIFIC_FAIL`
- `PARTIAL`
- `INCONCLUSIVE`
- `INVALID_RUN`
- `SUPERSEDED`

## Required review before a confirmatory campaign

- [ ] Research question and claim boundary are explicit.
- [ ] Protocol and analysis plan are versioned/frozen.
- [ ] Dataset provenance and split integrity are recorded.
- [ ] Variants and comparator information access are fair.
- [ ] Seeds and replication unit are defined.
- [ ] Metrics and acceptance criteria are predeclared.
- [ ] Resource budget and failure handling are defined.
- [ ] Artifact and raw-output retention are specified.
- [ ] Branch/source dependencies are pinned.


## 16. Developmental experience preservation (ANA-0.7; scoped WP-18A engineering authorised)

- Treat experience retention, parameter learning, checkpointing and activation as separate operations. Recording an encounter does not imply a learning update.
- Persist the model prediction before exposing permitted feedback. Keep evaluator-only ground truth, hidden witnesses, split labels and generator internals outside learner-visible records.
- Experience records and corrections are append-only and provenance-linked. Corrections create new revisions; they do not rewrite the original prediction or evidence.
- Never treat compressed SOE state as a lossless history. Exact selected tails/snapshots require explicit bounded records and retention metadata; HLG-derived context must retain references to supporting evidence.
- Learning updates must be explicit, reproducible and tied to eligible experience batches, a parent checkpoint, code/configuration identity and evaluation results. Batch learning is the proposed initial default; no silent per-task weight mutation.
- Developmental checkpoints are immutable and content-verified. Preserve the learning-disabled reference, support validated restore/fork/rollback, and activate a candidate only under criteria frozen in the experiment protocol.
- Retention horizons, quotas, eligibility rules and acceptance thresholds are protocol parameters; do not invent or tune them retrospectively.
- D-0018 authorises the bounded engineering sequence WP-18A → WP-16 → WP-17 → WP-18B, with a frozen stage-specific engineering protocol and exit evidence for each package. The original WP-18A work began on PR #13; after its merge, WP-16/WP-17 continued on PR #14 and WP-18B on PR #15. This is not blanket approval of the broader proposed learning/checkpoint policy.
- Neural parameter updates, optimiser/training batches, confirmatory developmental campaigns and checkpoint activation remain unauthorised until their own explicit entry decision and frozen protocol. Engineering acceptance does not promote a scientific claim.


### 16.1. Implementation lineage clarification — 2026-12-07

D-0018's WP-18A → WP-16 → WP-17 → WP-18B order is unchanged. The original WP-18A branch/PR #13 and the WP-16/WP-17 continuation PR #14 have since been merged. WP-18B completed its engineering exit on PR #15, based on the WP-17 merge commit and targeting `main`; PR #15 is now the review vehicle. This preserves the merged dependency history and does not rewrite or retarget closed PRs. This branch/PR adjustment does not broaden D-0018 or authorise learning, optimiser updates, checkpoint activation or scientific claims.
