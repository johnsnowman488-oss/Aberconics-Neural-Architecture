# ANA-0.4 Stage D — Magnitude, Coupling and Resource Protocol

- Protocol: ANA-04-STAGED-v0.1
- Parent: ANA-0.4 mathematical/numerical operating-envelope audit
- Branch: research/ana-0-4-numerical-core
- Evidence: diagnostic/exploratory, not confirmatory
- Status: implementation submitted; CI and artifact review pending
- Implementation: independent C++17 harness; production memory equations unchanged.

## Claim boundaries and coupling definition

State/trace magnitudes depend on units, feature scaling, initial conditions and coupling conventions. No absolute magnitude is a universal safe limit. No clipping, silent reset or automatic normalization is introduced.

Two levels are indexed 0 (lower) and 1 (upper). From a common pre-step snapshot, a receiving level obtains bounded additive vector context c_l=alpha P_(l<-j)u_j, where P is identity or signed Hadamard/4; both have induced infinity norm one. Effective forcing is x_l+c_l. Input-driven mode uses it for trace source and state forcing. Negative-feedback mode preserves the previous local state as trace source and adds context only to state forcing. The memory-feedback sign is unchanged. This is an experimental coupling convention, not a settled ANA architecture interface.

## N-13 / D-01 — input-amplitude response
C=4, D=4, rates={0.25,0.5,1,2}, W=0.8, h=0.01, leak=0.4. Both modes; constant forcing amplitudes {0.01,0.1,1,10,100}; 2,000 steps. Record peak/final max-absolute state and trace. No magnitude threshold is universal.

## N-14 / D-02 — initial-condition response
Same kernel/timestep/leak; zero forcing; initial state and trace components scaled together by {0.001,0.01,0.1,1,10,100}. Both modes; 2,000 steps. Record peak/final magnitudes.

## N-15 / D-03 — total-gain sweep
W={0.2,0.8,1.6,3.2,6.4,12.8}; equal channel weights; fixed C=4,D=4,rates,h,leak. Both modes; 5,000 steps from nonzero initial state under constant forcing 0.001. Finite-horizon diagnostic, not universal critical gain.

## N-16 / D-04 — vector coupling and map analysis
Two levels, D=4,C=4 per level; rates={0.25,0.5,1,2}, leak=0.4,h=0.01. Projections identity and signed Hadamard/4; directions lower-to-upper, upper-to-lower, bidirectional; alpha={0,0.05,0.1,0.2,0.4,0.8}; W={0.2,0.8,1.6,3.2}; both modes. Assemble exact homogeneous one-step matrix from basis responses; check against independent deterministic probe. Record induced infinity norm q. q<1 is sufficient contraction in this coordinate norm; q>=1 is inconclusive, not proof of instability. Record 2,000-step trajectories without clipping. 288 cells.

## N-17 / D-05 — resource scaling
C={4,8,16},D={16,64,256,1024},L={1,2,4}; 36 configurations. Measure 400 streaming steps per level and 80 retained full snapshots. Record wall-clock throughput, current state/trace payload, kernel/input payload, retained-history numeric payload and process peak RSS where available. Runtime is runner-dependent; RSS is cumulative process peak; payload excludes allocator/object overhead. C++ microbenchmark, not full ANA workload benchmark.

Stage D dynamics and resource jobs run independently and concurrently with Stages A, B, B2 and C. Results remain exploratory until a task-relevant operating envelope is separately specified and frozen. No ANA-0.5 or ANA-E1 authorisation follows.
