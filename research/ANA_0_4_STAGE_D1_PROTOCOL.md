# ANA-0.4 Stage D.1 — Coupled Stability Boundary Protocol

- Protocol: ANA-04-D1-v0.2
- Parent: Stage D N-16 high-growth observation
- Branch: research/ana-0-4-numerical-core
- Evidence class: diagnostic/exploratory; not confirmatory
- Implementation: independent C++17 dense-matrix harness; production equations unchanged
- Coupling: two levels, D=4,C=4 per level; common pre-step snapshot; c_l=alpha P u_j
- Projections: identity and signed Hadamard/4; the latter is symmetric with eigenvalues +0.5 (multiplicity 2) and -0.5 (multiplicity 2)
- Directions: lower-to-upper, upper-to-lower, bidirectional
- h=0.01, leak=0.4, gamma={0.25,0.5,1,2}, W equally split across four channels
- Both memory modes preserve the established local trace-source and feedback-sign conventions.

## N-18 — full coupled spectral radius and weighted norms
The complete 40x40 homogeneous map includes state and trace coordinates at both levels. Because the feature projection is symmetric and shares the same per-feature local dynamics, an orthogonal feature transform decomposes the full map into 10x10 modal blocks. Identity uses modal eigenvalue 1; signed-Hadamard/4 uses +0.5 and -0.5. The full 40x40 matrix is still assembled for weighted-norm analysis. Complex shifted QR uses Householder Hessenberg reduction, subdiagonal deflation and exact 2x2 terminal roots. The solver is sanity-checked against a known complex-conjugate pair and a symmetric matrix with known eigenvalues; every declared cell must converge.

Campaign grid: W={0.8,1.6,2.4,3.2}; alpha={0,0.1,...,0.8}; both projections, all three directions and both modes (432 cells). Report rho(M), convergence and residual.

Weighted infinity norm uses a positive diagonal scaling s and computes the exact induced norm of D^-1 M D: max_i sum_j |M_ij|s_j/s_i. The weighted Euclidean upper bound uses sqrt(||T^T T||_infinity), T=D^-1 M D, which is conservative but certified. A bound below one is sufficient contraction; a bound >=1 is inconclusive.

## N-19 — refined bidirectional boundary and trajectory comparison
For both modes and projections, evaluate W={1.6,2.4,3.2,4.0}, alpha={0.2,0.4,0.6,0.8,1.0}; compare spectral radius against 50,000-step zero-forcing direct trajectories from a fixed nonzero mixed initial state. Record peak/final magnitude, finite status and log10 peak. No clipping/reset.

## N-20 — refined critical coupling and gain
Input-driven bidirectional coupling: 36-step bisection of critical alpha over [0,1] at W={0.8,1.6,2.4,3.2,4.0,6.4}, separately for identity and signed-Hadamard projections. At each bracket, run zero-forcing trajectories for 100,000 steps at alpha just below/above the critical interval (offset 0.005) to check directionally consistent behaviour.

Input-driven bidirectional gain boundaries: 36-step bisection of critical W over [0,12.8] at alpha={0.05,0.1,0.2,0.4,0.8}, separately for both projections. Endpoint conditions are reported explicitly when no crossing is bracketed.

Negative-feedback bidirectional mode: spectral-radius grid W={3.2,6.4,12.8,25.6,51.2,102.4,204.8,512}, alpha={0,0.25,0.5,0.75,1}, both projections. This is a broad diagnostic range, not a proof of unlimited stability.

## Analysis rules
- rho(M)<1: asymptotically stable homogeneous discrete-time map.
- rho(M)>1: linearly unstable homogeneous map.
- rho near one: boundary/marginal; numerical tolerances matter.
- Weighted norm <1: sufficient contraction in that particular induced norm.
- Weighted norm >=1: no conclusion.
- A finite forced trajectory is not a stability proof.
- One-way coupling yields a block-triangular map; its eigenvalues should be independent of one-way coupling strength, although transient response can change.
- Do not transfer conclusions between memory modes or beyond the declared two-level linear coupling convention.
- No clipping, hidden resets or adaptive parameter changes.

CI jobs run independently for Stage D.1 spectral/norm, trajectory and refined-boundary campaigns, alongside Stages A/B/B2/C/D. Raw CSV artifacts are retained and inspected. No parameter envelope is frozen until results and numerical-method reliability are reviewed.
