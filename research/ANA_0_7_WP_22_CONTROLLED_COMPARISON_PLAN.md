# ANA-0.7 WP-22 — Controlled Learning and Experience Comparison Plan

**Plan ID:** ANA-07-WP22-COMPARE-01  
**Version:** 0.1  
**Status:** PLANNING OUTLINE — accepted scope for protocol drafting only; not a frozen execution protocol and not an execution authorisation  
**Decision:** D-0022  
**Dependencies:** WP-20 bounded checkpoint exit; WP-21 scoped prototype-readiness pass; WP-19A v0.3; WP-19B v0.1 implementation acceptance before experimental entry

## 1. Purpose

WP-22 is intended to investigate whether parameter learning adds measurable value beyond a system that records, retrieves and uses prior experience without changing its learned parameters. It must also separate the contributions of SOE historical retrieval and HLG evidence/context, rather than attribute every improvement to neural learning.

WP-22 retains the resource and retention-governance responsibility already assigned to it. Resource and storage costs are measured across all comparison conditions, not treated as a separate afterthought.

The primary question is not whether parameters can be changed. WP-19B demonstrates bounded readout adaptation at prototype level. WP-22 asks whether that adaptation produces useful, reproducible improvements over matched no-update conditions, and what trade-offs or regressions accompany it.

## 2. Dependency and authority boundary

The current dependency state is:

- **WP-20:** bounded developmental checkpoint implementation exit accepted and merged in PR #17, with limitations retained in its exit review.
- **WP-21:** v0.3 accepted as **SCOPED PROTOTYPE READINESS** under D-0021. It supplies the deterministic curriculum/split baseline and learning-disabled controls; it is not a learning-benefit result.
- **WP-19A:** v0.3 accepted under D-0021 for the bounded WP-19B prototype.
- **WP-19B:** implementation remains in progress on draft PR #18. Live eligible WP-18 Development batch selection, PredictionCommitted evaluator-barrier integration and one frozen Validation receipt remain required for v0.1 acceptance.
- **WP-22:** this document is a planning outline only. A versioned, frozen experiment protocol and separate explicit execution authorisation are required before the comparison campaign starts.

D-0021 authorises only the bounded WP-19B prototype described in its protocol: one Development-only batch update under the declared limits, an isolated child checkpoint and no candidate activation. It does not authorise repeated WP-22 training campaigns, checkpoint activation, HeldOut training or confirmatory execution.

## 3. Operating conditions and factors to separate

The experiment design must distinguish three independent axes wherever the implemented interfaces and resource budget permit:

1. **Parameter-update mode:** updates disabled versus the explicitly authorised learning-enabled readout update.
2. **SOE access:** historical-tail/snapshot retrieval disabled versus enabled under the applicable retrieval policy.
3. **HLG access:** selected evidence/context/trajectory access disabled versus enabled under the applicable context and provenance policy.

A full factorial design would contain the combinations of these axes. If some combinations cannot be implemented or fairly matched, use a predeclared staged ablation and state which main effects or interactions cannot be identified. Do not silently collapse the factors into a single “learning on” condition.

At minimum, the plan must preserve:

- the independently runnable, frozen ANA-0.6 learning-disabled reference;
- one or more learning-disabled ANA-0.7 conditions that may still record and retrieve experience while keeping neural/readout parameters fixed;
- a learning-enabled experimental condition whose permitted inputs and experience access match its no-update comparator, with updates confined to an isolated child checkpoint.

**No-learning does not mean no experience.** A no-update system may record encounters, preserve feedback with provenance, retrieve permitted SOE history and consume permitted HLG context. Its defining restriction is that it does not execute optimiser steps or alter learned parameter state. A separate “no historical retrieval” ablation, when used, must be labelled as such rather than called the no-learning condition.

The initial learning-enabled scope is the isolated task-output readout over the fixed ANA representation processor. Any proposal to update the representation processor or other model parameters is a separate scope and requires a new decision and protocol.

## 4. Curriculum and challenge factors

Use the accepted WP-21 curriculum manifest and its task-family contracts as the starting point. The frozen experiment protocol should predeclare the exact sequence, worlds, seeds, difficulty vectors and replication unit.

The investigation should measure, where supported by the chosen curriculum:

- entry performance and acquisition across F1 relational, F2 temporal, F3 revision and F4 combined tasks;
- blocked versus interleaved task-family order and the effect of intervening encounters;
- delayed revisits and historical retrieval/reuse;
- correction, retraction, reinstatement, supersession and conflict handling;
- composition and genuinely distinct structural motifs, not merely name/entity randomisation;
- post-sequence retention and forgetting on the same predeclared earlier-task probes.

These are distinct outcome dimensions. A good retrieval score does not establish neural learning; a better answer score on a familiar instance does not establish structural transfer.

## 5. Outcome measures

The frozen protocol should declare primary and secondary metrics before any comparison run. Candidate measures include:

- answer correctness and acceptable-witness/provenance correctness, reported separately;
- abstention and uncertainty behaviour, including invalid or insufficient-evidence cases;
- acquisition curves across encounters and task families;
- delayed retrieval/reuse performance;
- pre/post sequence retention and forgetting deltas on matched earlier-task probes;
- correction/revision responsiveness and preservation of historical evidence;
- composition and structural-transfer performance on structurally distinct probes;
- effects attributable to SOE access, HLG access, parameter updates and their interactions;
- wall time, CPU time, memory/RSS with measurement caveats, record and payload storage, SOE retrieval work, HLG assembly cost, update/training cost, inference cost and checkpoint store/restore cost.

Report each capability separately. Include negative, neutral and inconclusive outcomes; do not change metrics or acceptance thresholds after observing results.

## 6. Fairness, provenance and leakage controls

Matched conditions must use the same declared task/world/evidence identities, permitted information, encounter order, feedback availability, evaluation contract and comparable resource budgets. Where a condition necessarily differs, document the difference and its effect on interpretation.

Every encounter uses a unique encounter and experience identity for each run stream. Prediction must be committed before authorised feedback becomes learner-visible. The learner must not receive evaluator-only ground truth, hidden witness sets, split labels, generator internals or future observations. Development is the only training source under the initial protocol. Validation may be used only for its predeclared frozen pass/fail role. HeldOut/confirmatory material remains sealed unless a separate confirmatory protocol and authorisation explicitly permit its use.

The exact WP-18 source records, feedback, SOE references, HLG references, checkpoint lineage and run configuration must remain reconstructable from the run manifest and receipts.

## 7. Resource and retention governance

WP-22 must account for cumulative costs across the full developmental sequence, not only per-query inference. Report what is measured and what remains an estimate. In particular:

- WP-16 operation-local working-set measurements remain estimates; process RSS is a process-wide high-water sample, not a per-operation peak.
- WP-17 context/trajectory payload availability and durability limitations remain as recorded in its accepted implementation records.
- Do not invent numeric retention horizons, quotas or eviction thresholds. Freeze them only when justified by the selected workload, measurement and explicit policy decision.
- Retention/eviction, where later implemented, must remain deterministic, auditable and provenance-preserving.

## 8. Entry and exit gates

Before WP-22 execution:

1. WP-19B v0.1 must pass its implementation exit: verified live Development batch selection, evaluator barrier, frozen Validation receipt and exact-head CI.
2. The WP-22 experiment protocol must freeze hypotheses, condition matrix, task sequence, splits, seeds, metrics, analysis plan, resource budget, update/feedback limits, stop criteria and rollback/rejection rules.
3. The user must separately authorise the specified WP-22 execution. D-0021 is not that authorisation.
4. HeldOut/confirmatory access, repeated update budgets, candidate activation and any expansion beyond the isolated readout require separate explicit authority.

A WP-22 engineering or execution result must not be promoted automatically to a scientific pass. The report must state what was measured, what the result supports, what it does not support, unresolved confounds and the next decision.

## 9. Claim boundary

This outline does not establish that ANA learns, retains, avoids forgetting, transfers or generalises. It does not authorise a training campaign, candidate activation, external dataset adoption or confirmatory claim. It records the intended comparison questions and the controls that the subsequent frozen protocol must resolve.
