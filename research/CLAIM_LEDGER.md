# ANA Claim Ledger

Claims are atomic and tied to specific evidence. A claim may be narrowed, rejected or superseded, but historical entries remain.

| Claim ID | Proposed claim | Capability | Required evidence | Current status |
|---|---|---|---|---|
| C-001 | ANA can retain and retrieve previously supplied structured facts | Observed-state retrieval | Frozen task, held-out query templates, provenance checks, independent sequences | NOT_TESTED |
| C-002 | ANA can compose multi-hop typed relations correctly | Structured reasoning | Controlled relational depth, unseen compositions, witness/path validation | NOT_TESTED |
| C-003 | SOE memory improves delayed retrieval under interruption | Temporal memory contribution | SOE ablation, matched information and compute, delayed/interference conditions | NOT_TESTED |
| C-004 | Neural learning acquires associations unavailable to frozen/structured execution | Learning | Training on observations, held-out associations, no leakage, matched controls | NOT_TESTED |
| C-005 | ANA predicts genuinely future/unseen outcomes | Prediction | Time-respecting split, baseline, forecast metrics and calibration | NOT_TESTED |
| C-006 | ANA generalises to unfamiliar relational structures | Generalisation | Independently generated topologies/compositions, no structural overlap leakage | NOT_TESTED |
| C-007 | A component materially contributes to intended behavior | Component contribution | Removal/perturbation ablation and expected directional effect | NOT_TESTED |
| C-008 | ANA offers a computational advantage | Efficiency | Matched workload, quality-cost frontier, full resource accounting | NOT_TESTED |

## Claim discipline

Do not promote a claim from NOT_TESTED based solely on a successful build, unit test, synthetic example, or one seed. Link every status change to protocol, run, artifact and independent replication where applicable.


## Semantic projection claim boundary — 2026-12-03

| Claim | Evidence currently available | Status |
|---|---|---|
| Typed relation contents can be deterministically projected into a bounded neural feature vector | ANA-SRP-01 implementation and projection invariance/sensitivity tests; CI pending | PENDING_VALIDATION |
| Fixed semantic-aware MLP output responds to changed relation content under matched numeric input | Equal-count synthetic graph pair; same fixed parameters; CI pending | PENDING_VALIDATION |
| ANA understands the meaning of the projected relations or performs correct relational reasoning | No held-out task evaluation or semantic correctness measure | NOT_TESTED |
| Semantic projection improves task accuracy, retention, prediction or generalisation | No task-facing experiment | NOT_TESTED |

A projection-induced output difference is an information-flow/sensitivity result only. It must not be promoted to a reasoning or learning claim.


## Developmental-state evidence boundary — 2026-12-04

The proposed ANA-0.7 experience-preservation/checkpoint policy defines engineering contracts for recording encounters, preserving provenance, creating immutable developmental snapshots and restoring/forking state. Successful implementation would establish preservation/reproducibility behavior only. It would not demonstrate useful retrieval (C-001/C-003), new learned associations (C-004), future prediction (C-005), generalisation (C-006) or efficiency advantage (C-008). All claim statuses above remain unchanged until separate frozen task-level protocols produce qualifying evidence. Experience retention, parameter learning and checkpoint integrity must be reported as distinct outcomes.
