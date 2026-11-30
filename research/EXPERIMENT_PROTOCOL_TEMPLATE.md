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
