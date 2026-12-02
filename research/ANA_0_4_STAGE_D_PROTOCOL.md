# ANA-0.4 Stage D — Magnitude, Coupling and Resource Protocol

- Protocol: ANA-04-STAGED-v0.1
- Parent: ANA-0.4 mathematical/numerical operating-envelope audit
- Branch: research/ana-0-4-numerical-core
- Evidence: diagnostic/exploratory, not confirmatory
- Status: Stage D jobs passed in push and PR CI; raw artifacts inspected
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

Stage D dynamics and resource jobs ran independently and concurrently with Stages A, B, B2 and C. Results remain exploratory until a task-relevant operating envelope is separately specified and frozen. No ANA-0.5 or ANA-E1 authorisation follows.


## CI execution and inspected raw results — 2026-12-02

- Branch head: `b3f244778c97a3006566b860981ed5cda81a4b8f`.
- Push run #28: [46787425597](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/46787425597) — SUCCESS; six independent jobs passed.
- PR run #29: [46787434394](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/46787434394) — SUCCESS; six independent jobs passed.
- Push D-dynamics artifact ID 15558904548; SHA-256 `decb7609978c79c7f7b7fe6511180719ea51881b758bbf4fcda88df4d5b57c87`.
- Push D-resources artifact ID 15559453191; SHA-256 `6042d2fe3131e15c116610cef8a6db3be394c0df0a2c7baad2e120eff0215ba5`.
- PR D-dynamics artifact ID 15559373218; SHA-256 `3f580251f87d52ef23bf45ef1929cdf04ea36f1fa48f88f98b68c62868d46a0b`.
- PR D-resources artifact ID 15559702234; SHA-256 `9b2afe7595371abe0ca5c06011a5ec83305c276ee962adf7a99db0314cf47d1a`.
- Both push and PR Stage D CSV artifacts were downloaded and inspected.

### N-13 to N-15: magnitude and gain observations

- D-01 response scaled linearly with input amplitude in the selected linear reference. At amplitude 100, peak absolute state/trace was 621.28 in input-driven mode and 210.449 in negative-feedback mode. These are scale-dependent observations, not limits.
- D-02 initial-condition scaling also produced proportional peaks. At initial scale 100, peak magnitude was 111.784 (input-driven) and 123.456 (negative-feedback); both had much smaller final values after 2,000 zero-input steps, consistent with decay in this selected case.
- D-03 all tested gain values W={0.2,0.8,1.6,3.2,6.4,12.8} remained finite for 5,000 steps. Maximum recorded peaks were 0.106141 (input-driven) and 0.0265407 (negative-feedback). This finite sweep did not locate a gain instability boundary.

### N-16: vector-coupling observations

- All 288 configurations completed; all assembled homogeneous maps matched their direct-update probe to maximum absolute error (5.55112\times10^{-17}). Both projection families had induced infinity norm 1.
- The full map induced infinity norm ranged from 0.997981 to 1.03596. Only 24/288 configurations satisfied q<1, all in the input-driven W=0.2 subset with alpha no greater than 0.2. This is a sufficient contraction certificate only for those specific configurations and the unweighted infinity norm.
- q>=1 in the other cells is inconclusive; it is not itself proof of instability.
- A pronounced finite-horizon growth case occurred for input-driven, identity projection, bidirectional coupling, W=3.2 and alpha=0.8: peak absolute state/trace reached (2.46803\times10^{11}) from initial components of 0.01 over 2,000 steps. Other high-coupling bidirectional cases also showed strong amplification. This is direct empirical evidence that unrestricted positive bidirectional context can destabilise the selected input-driven extension.
- Negative-feedback two-level runs remained finite in all tested cells; their largest recorded peak was 0.802196. This does not prove stability for all parameters. The unweighted infinity-norm bound was conservative and did not certify any of the negative-feedback cells.

### N-17: resource observations

- All 36 C/D/L configurations completed. Maximum current state/trace double payload was 557,056 bytes at D=1024,C=16,L=4.
- Maximum retained-history numeric payload for 80 snapshots was 44,564,500 bytes (about 42.5 MiB), excluding vector/object/allocator overhead.
- Maximum process peak RSS was 47,812 KiB (push run) and 47,828 KiB (PR run). RSS is process-cumulative and runner-specific.
- Observed level-update throughput varied substantially between CI runs (approximately 2.6e4 to 8.6e6 updates/s). Treat this as a noisy microbenchmark of the current C++ step implementation, not a portable performance claim.

### Evidence classification and decisions

- N-13/N-14: diagnostic amplitude-scaling observations.
- N-15: exploratory finite-horizon gain sweep; no general critical gain found.
- N-16: implementation parity for the assembled linear map; sufficient contraction certified in 24 declared cells; empirical high-growth counterexamples in input-driven bidirectional cases.
- N-17: measured engineering microbenchmark and payload accounting.
- No absolute state/trace magnitude ceiling is frozen. No general gain/coupling ceiling is frozen. M-005 remains OPEN; the operating envelope is not complete. ANA-0.4 remains IN_PROGRESS, ANA-0.5 remains BLOCKED, and ANA-E1 remains NOT_AUTHORISED.

