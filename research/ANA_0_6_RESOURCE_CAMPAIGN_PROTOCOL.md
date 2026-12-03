# ANA-0.6 WP-14 Resource Campaign Protocol

**Protocol ID:** ANA-06-RESOURCE-v1  
**Status:** validated full CI-16 resource campaign; WP-14 evidence accepted at `cf6a83fbeac35a4094efe77445f84b1cf422873b`  
**Architecture freeze:** C++17, CPU-first, flat vector SOE, semantic-aware fixed neural processor, learning disabled  
**Parent:** ANA-0.6 WP-14/WP-15 coordinated completion branch

## Question and claim boundary

What are the measured costs of the current learning-disabled ANA components and task-cycle path as workload size changes across the four registered task families and seven frozen architecture conditions?

This is implementation/diagnostic evidence. It does not test or claim task capability, learning benefit, prediction, generalisation, or efficiency superiority over external architectures.

## Campaign unit and isolation

One campaign cell is one (task_family, registered_condition, scale) tuple. CI-16 runs the family/condition Cartesian product as independent GitHub Actions matrix jobs. Each measured cell therefore runs in a fresh process; Linux getrusage(RUSAGE_SELF).ru_maxrss is reported as that process's high-water RSS. Conditions declared not_applicable by the frozen registry are emitted as explicit rows rather than silently omitted.

The small scale is the ordinary pull-request smoke profile. A push that changes `.github/workflows/ana-06-resource-campaign.yml` on the reserved `ana-0.6/wp-14-15-resource-ci-exit` branch executes the full sweep; `workflow_dispatch` with `scale=full` remains available for reproduction. The full sweep isolates each declared factor in a fresh process and includes a separate 3×3 sequence-step × timestep grid. A composite high-load profile is retained only as an end-to-end reference.

## Workloads and recorded fields

| Dimension | Small | Full |
|---|---:|---:|
| SOE state dimension D | 8 | 32 |
| SOE channels C | 2 | 8 |
| Relational background facts | 100 | 1,000 |
| Measured repetitions / sequence steps | 12 | 100 |
| Revision-chain depth | 1 | 8 |
| SOE timestep | 0.001 | 0.01 |
| Concurrent query workers | 1 | 4 |
| Synthetic relation path depth | 2 | 6 |
| Branching/distractor edges per path node | 2 | 8 |
| Retrieval cadence in full-cycle loop | every cycle | every 4 cycles |

The task-family generator is invoked for F1 relational, F2 temporal, F3 revision and F4 combined tasks. The campaign measures generation, component setup, SOE update, relational retrieval/composition, fixed semantic-aware neural inference, independent evaluation, typed task/ground-truth serialization, and the full measured component cycle.

Reports retain family, condition, scale, repeat/example counts, D/C, sequence steps, relation count, path depth, branching, controlled revision-chain depth, retrieval cadence, temporal horizon (dt × steps), concurrent query worker count and total elapsed time, median phase latency, full-cycle median/p95, derived throughput, process peak RSS, estimated persistent-state bytes, and serialized artifact bytes.

persistent_state_bytes is an explicit payload estimate, not allocator-resident memory. peak_rss_process_bytes is process high-water RSS, not a per-subsystem allocation measurement. The per-cell process isolation makes it comparable between cells on the same runner image, but it is not a portable cross-operating-system memory guarantee.

## Acceptance and limitations

- Every registered family/condition pair produces either a measured row or a registry-derived non-applicability row.
- Build/compiler/platform information and each cell's CSV are retained as CI artifacts.
- Small CI smoke and manually selected full scale use the same executable and output schema.
- The campaign reports measured ranges only; no extrapolation is permitted.
- The validated full campaign includes nine independent temporal-grid cells (12/50/100 steps × 0.001/0.005/0.01 timestep), producing horizons from 0.012 s to 1.0 s.
- External architecture baselines, energy measurement and multi-process throughput are not included. These remain explicit limitations for any later performance claim and are not implied by CI-16 passing.
- No benchmark result authorises ANA-E1, ANA-0.7, online learning, hierarchy, adaptive depth, pruning/growth, or external datasets.

## Reproduction

Configure with CMake in Release mode, build ana_resource_campaign, then run one cell:

    ana_resource_campaign f4_combined full_learning_disabled_ana small resource.csv

For an inspectable per-cell memory measurement, execute each cell in a fresh process. CI-16 uses four independent family-level matrix jobs and emits one CSV per family/condition/axis/level cell. The full run inspected at validation head `cf6a83fbeac35a4094efe77445f84b1cf422873b` is run `47214857529`.


## Orthogonal manual sweep grid

The full CI-16 dispatch no longer relies only on the composite profile. It executes each factor in a separate fresh process, changing only the named factor while holding the other workload dimensions at the small baseline:

- SOE state dimension D
- SOE channel count C
- relational fact volume
- relation path depth
- branching factor
- distractor volume
- sequence horizon (step count)
- revision-chain depth and lineage query depth
- concurrent read-query worker count
- retrieval frequency
- SOE timestep
- Independent temporal grid: 12, 50 and 100 steps crossed with timesteps 0.001, 0.005 and 0.01 (nine cells)

Path-depth cells build a linked chain and invoke/check every adjacent pair composition (depth six executes five adjacent pair compositions) in the relational-query and full-cycle measurements. The composite profile remains as an end-to-end high-load reference, not as evidence for one-factor effects. Conditions without the required component receive explicit not-applicable rows. Ordinary PR smoke runs execute only baseline cells; the reserved exit-branch push and `scale=full` manual dispatch execute the complete orthogonal and composite grid.

The validated full run produced 924 records (231 per family): 463 measured and 461 explicit non-applicability records. All records parsed against the 32-column schema with no missing or malformed cells. Artifact IDs are recorded in `research/RESEARCH_REGISTER.md` and `research/BRANCH_EVIDENCE_LEDGER.md`.

External architecture baselines, energy measurement and multi-process throughput remain outside this ANA-0.6 implementation gate.
