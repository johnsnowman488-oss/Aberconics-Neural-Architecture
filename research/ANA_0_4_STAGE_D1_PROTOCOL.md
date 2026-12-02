# ANA-0.4 Stage D.1 — Coupled Stability Boundary Protocol and Results

- Protocol: ANA-04-D1-v0.3
- Parent: Stage D N-16 high-growth observation
- Branch: research/ana-0-4-numerical-core
- Evidence class: diagnostic/exploratory; not confirmatory
- Implementation: independent C++17 dense-matrix harness; production memory equations unchanged
- Coupling: two levels, D=4,C=4 per level; common pre-step snapshot; c_l=alpha P u_j
- Projections: identity and signed Hadamard/4; symmetric-Hadamard/4 eigenvalues +0.5 (multiplicity 2), -0.5 (multiplicity 2)
- Directions: lower-to-upper, upper-to-lower, bidirectional
- h=0.01, leak=0.4, gamma={0.25,0.5,1,2}, W equally split across four channels
- Both memory modes preserve the established local trace-source and feedback-sign conventions.

## N-18 — full coupled spectral radius and weighted norms

The complete homogeneous map has 40 coordinates (two levels, each with four state features and sixteen traces). Because the projection is symmetric and shares the same local feature dynamics, an orthogonal feature transform decomposes the map into 10x10 modal blocks. Identity uses p=1; signed-Hadamard/4 uses p=+0.5 and -0.5. The complete 40x40 map is assembled for weighted-norm analysis.

Complex shifted QR uses Householder Hessenberg reduction, subdiagonal deflation and exact terminal 2x2 roots. Solver checks cover a known complex-conjugate eigenpair, an orthogonal similarity of a known diagonal spectrum and a 10x10 modal map. Every declared cell must report convergence or fail.

Grid: W={0.8,1.6,2.4,3.2}; alpha={0,0.1,...,0.8}; both projections, all three directions and both modes (432 cells).

Weighted infinity norm is the exact induced norm of T=D^-1 M D for the positive diagonal scaling s: max_i sum_j |M_ij|s_j/s_i. The weighted Euclidean upper bound is sqrt(||T^T T||_infinity), a conservative certified upper bound. A value below one is sufficient contraction; a value >=1 is inconclusive.

## N-19 — boundary trajectories

For both modes and projections, W={1.6,2.4,3.2,4.0}, alpha={0.2,0.4,0.6,0.8,1.0}; zero-forcing direct trajectories from a fixed nonzero mixed initial state run for up to 50,000 steps. Record peak/final magnitude, finite status and log10 peak. No clipping/reset.

## N-20 — refined critical coupling and gain

- Input-driven bidirectional coupling: 36-step bisection of critical alpha over [0,1] at W={0.8,1.6,2.4,3.2,4.0,6.4}, separately for identity and signed-Hadamard projections. At each threshold, run zero-forcing trajectories for 100,000 steps at alpha 0.005 below and above the threshold.
- Input-driven bidirectional gain boundaries: 36-step bisection of critical W over [0,12.8] at alpha={0.05,0.1,0.2,0.4,0.8}, both projections. Endpoint conditions are explicitly recorded.
- Negative-feedback bidirectional mode: spectral-radius grid W={3.2,6.4,12.8,25.6,51.2,102.4,204.8,512}, alpha={0,0.25,0.5,0.75,1}, both projections.

## Analytic +1 crossing condition

For a projection eigenmode p and symmetric two-level state u_0=u_1=u, define beta=alpha*p. In input-driven mode, at eigenvalue z=1:
[
\chi_c=\frac{\beta}{\gamma_c}u,qquad
\lambda=\beta\left(1+\sum_c\frac{w_c}{\gamma_c}\right).
]
Thus
[
\boxed{\alpha_{crit}=\frac{\lambda}{p(1+\sum_cw_c/\gamma_c)}}.
]
For the tested rate set and equal weights, sum(w_c/gamma_c)=1.875W and lambda=0.4. Identity p=1; the destabilising signed-Hadamard mode p=0.5. The negative-feedback symmetric-mode +1 crossing condition is alpha=(lambda+sum(w_c/gamma_c))/p. This is a +1 crossing condition, not a complete stability theorem; the full spectral-radius analysis remains the stability test for each declared map.

## Results — final inspected artifacts

- Final code/protocol head before the evidence-ledger consolidation: `feee83ec86b492f213d2bd382c85fabf201fda70`.
- Push run #54: [46791303750](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/46791303750) — SUCCESS, all nine independent jobs passed.
- PR run #55: [46791310590](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/46791310590) — SUCCESS, all nine independent jobs passed.
- N-18 spectral artifact ID 15560867756; SHA-256 `a2e3fd8f67068406e0c0ad4c5044f942f567f585dcb141664c460bbb27ac7236`.
- N-19 trajectory artifact ID 15560918593; SHA-256 `9f7e0b08fd9e0576daf8dc09239d874fa9823fabc9d91b4471064262ee532775`.
- N-20 refinement artifact ID 15560738762; SHA-256 `2318eca97e1fdb07d14f097ea53d333a810782fd576df9317bd41a21fb5708cb`.
- All three push artifacts were downloaded and inspected.

### N-18 observations

- 432/432 spectral cells converged. Spectral radius range: 0.99642017 to 1.01527382.
- 375 cells had rho<1, 55 had rho>1, and two were within the 1e-8 marginal classification tolerance.
- All 55 unstable cells were input-driven bidirectional cases: 30 identity-projection cells and 25 signed-Hadamard cells. No one-way cell was spectrally unstable in this grid.
- Negative-feedback bidirectional cells: 0/72 unstable; rho range 0.99642017–0.99930467.
- One-way coupling spectra were independent of alpha to numerical precision, as expected for a block-triangular map. This does not rule out transient amplification.
- Weighted infinity norm <1 certified contraction in 154/432 cells. The certified weighted-Euclidean upper bound <1 in 24/432 cells. All such certificates occurred in input-driven cells; neither bound certified the sampled negative-feedback cells, despite their rho<1. Norm bounds >=1 are inconclusive.

### N-19 trajectory observations

- 80 trajectories were run, up to 50,000 steps.
- Input-driven bidirectional: 39/40 configurations had rho>1; 29/40 reached the diagnostic 1e100 stop threshold. This agrees with the spectral classification for the selected initial state.
- Negative-feedback bidirectional: 0/40 had rho>1; all 40 trajectories remained finite. The maximum recorded peak log10 magnitude was approximately -0.4299.
- No clipping or reset was used. A trajectory alone is not the stability criterion; rho(M) is the asymptotic criterion for this linear homogeneous map.

### N-20 refined boundaries

Critical input-driven coupling strength from 36-step bisection:

| W | Identity alpha_crit | Signed-Hadamard/4 alpha_crit |
|---:|---:|---:|
| 0.8 | 0.16000000 | 0.32000000 |
| 1.6 | 0.10000000 | 0.20000000 |
| 2.4 | 0.07272727 | 0.14545455 |
| 3.2 | 0.05714286 | 0.11428571 |
| 4.0 | 0.04705882 | 0.09411765 |
| 6.4 | 0.03076923 | 0.06153846 |

The bisection thresholds agree with alpha_crit=0.4/[p(1+1.875W)] to approximately 1e-11. The Hadamard thresholds are exactly twice identity thresholds because its positive modal eigenvalue is 0.5.

Critical total gain for selected alpha values:

| Projection | alpha | W_crit |
|---|---:|---:|
| Identity | 0.05 | 3.73333333 |
| Identity | 0.10 | 1.60000000 |
| Identity | 0.20 | 0.53333333 |
| Identity | 0.40 | 0 (marginal at zero gain) |
| Signed-Hadamard/4 | 0.05 | 8.00000000 |
| Signed-Hadamard/4 | 0.10 | 3.73333333 |
| Signed-Hadamard/4 | 0.20 | 1.60000000 |
| Signed-Hadamard/4 | 0.40 | 0.53333333 |
| Signed-Hadamard/4 | 0.80 | 0 (marginal at zero gain) |

For alpha=0.8 with identity projection, the system is already unstable at W=0. For alpha=0.4 identity and alpha=0.8 signed-Hadamard, W=0 is marginal. The analytic formula and bisection agree within approximately 1e-10.

At alpha 0.005 below/above the refined thresholds, 100,000-step trajectories showed decay below and growth above the boundary. All 24 trajectories remained finite over the 100,000-step horizon; below-boundary peak log10 magnitudes ranged -0.5036 to 0.0935, while above-boundary peaks ranged 1.0118 to 13.4018.

Negative-feedback extended gain grid:
- 80 cells over W={3.2,6.4,12.8,25.6,51.2,102.4,204.8,512} and alpha={0,0.25,0.5,0.75,1}, both projections.
- All 80 had rho<1; rho range 0.99641637–0.99930008.
- Symmetric-mode +1 crossing alpha=(0.4+1.875W)/p ranges 6.4 to 1920.8 over these W/projections. This is not a complete stability boundary; no unlimited-gain claim is made.

## Numerical-method correction history

Initial Stage D.1 attempts were not accepted as evidence: code review found the first Householder QR implementation had omitted the actual column vector from its reflector. The implementation was corrected, reduced to exact 10x10 feature-modal blocks, upgraded to Hessenberg reduction/deflation, and required to pass known-spectrum checks and converge in every declared cell. An intermediate weighted-2 estimate was replaced with a certified Gershgorin upper bound. A stale output-field reference caused compile-only failures in runs #44/#45 and was corrected. A missing build step in the Stage D resource job was restored. All failed/invalid attempts remain visible in CI history and are not used as evidence.

## Claim boundaries and decision

- rho(M)<1 establishes asymptotic stability only for the exact declared finite-dimensional linear homogeneous map.
- The input-driven bidirectional +1 boundary is derived and numerically matched for this two-level additive coupling convention.
- The negative-feedback sampled grid is stable, but arbitrary gains, projections, hierarchies and nonlinear/time-varying couplings are not certified.
- A weighted norm below one is sufficient contraction for that scaling; a norm at or above one is inconclusive.
- The numerical envelope is sufficiently supported for this declared two-level linear reference family and for rejecting the observed unstable input-driven region. It is not sufficient for a universal ANA hierarchy envelope.
- No universal absolute magnitude, timestep, gain or coupling limit is frozen. Task-time calibration, SOE fitting error and general hierarchy stability remain open.
