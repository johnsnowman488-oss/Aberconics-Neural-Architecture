# ANA Experiment Protocol Template

Copy this file for each experiment. Assign a stable ID and never overwrite a frozen protocol; create a new version for material changes.

## Identity and lineage

- Experiment ID:
- Protocol version:
- Parent objective:
- Parent experiment(s):
- Research branch:
- Base commit:
- Implementation commit:
- Owner:
- Protocol status: DRAFT / FROZEN / SUPERSEDED

## Research question and claim boundary

- Research question:
- Primary hypothesis:
- Null/alternative hypotheses:
- Capability being tested: observed-state / retrieval / reasoning / learning / prediction / adaptation / generalisation / efficiency
- What a positive result would establish:
- What it would not establish:

## Environment and data

- Task/environment:
- Dataset source and licence:
- Generator version and seed:
- Train split identity/checksum:
- Validation split identity/checksum:
- Confirmatory split identity/checksum:
- Input information available to each variant:
- Leakage controls:
- Preprocessing and tokenisation:

## Sequential experience lifecycle

- Encounter definition and independent sequence unit:
- Prediction commit point and required pre-feedback artifacts:
- Permitted feedback types, source and availability timing:
- Learner-visible fields vs evaluator-only fields:
- Experience-record schema/version and required provenance:
- Experience commit rule when feedback is absent:
- Correction/revision and append-only policy:
- Eligibility classes and exclusion/defer rules:
- Retention horizon, quotas and eviction/tombstone policy:
- SOE exact-tail/snapshot selection and reference policy:
- HLG context/trajectory evidence lineage:

## Learning update and checkpoint lineage

- Learning update mode: NONE / IMMEDIATE / BATCH / DEFERRED
- Batch composition, sampling/order and eligibility rule:
- Update trigger and stopping rule:
- Parent checkpoint ID and initial baseline checkpoint:
- Checkpoint schema/version and payload inventory:
- Weight/optimiser/SOE/HLG/experience state captured:
- RNG and deterministic continuation state:
- Content digests and atomic-commit rule:
- Restore/fork compatibility and validation:
- Candidate activation criteria:
- Rollback/rejection policy and active-checkpoint pointer:
- Experience records and batches included in each checkpoint:

## Variants and comparators

| ID | Architecture/configuration | Learning status | Memory/compute budget | Information access |
|---|---|---|---|---|
| A | | | | |
| B | | | | |

- Ablations:
- Conventional baseline(s):
- Hyperparameter selection policy:

## Execution plan

- Independent unit (world, sequence, subject, seed, etc.):
- Number of independent units:
- Random seeds:
- Training/validation/confirmation procedure:
- Repeated-measure handling:
- Stopping rule:
- Failure/retry policy:
- Parallel job matrix:

## Metrics and decision criteria

- Primary metric:
- Secondary metrics:
- Calibration/uncertainty metric if relevant:
- Runtime/latency metrics:
- Peak memory/storage metrics:
- Statistical summary and interval:
- Acceptance criteria (frozen before confirmation):

## Reproducibility and artifacts

- Compiler/runtime/dependency versions:
- Hardware and operating environment:
- Build flags:
- Source commit and dirty state:
- Configuration files:
- Logs and raw predictions:
- Artifact names/IDs:
- Checksums:
- Metric recomputation procedure:

## Results and conclusion (complete after execution)

- Implementation status:
- Scientific status:
- Deviations from protocol:
- Results:
- Uncertainty and limitations:
- Claim supported:
- Claim not supported:
- Follow-up decision:
