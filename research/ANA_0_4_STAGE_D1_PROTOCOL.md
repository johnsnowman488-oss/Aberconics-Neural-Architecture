# ANA-0.4 Stage D.1 — Coupled Stability Boundary Protocol

- Protocol: ANA-04-STAGED-v0.1
- Parent: Stage D N-16 high-growth observation
- Branch: research/ana-0-4-numerical-core
- Evidence class: diagnostic/exploratory; not confirmatory
- Implementation: independent C++17 dense-matrix harness; production equations unchanged
- Coupling: two levels, D=4,C=4 per level; common pre-step snapshot; c_l=alpha P u_j
- Projections: identity and signed Hadamard/4 (||P||_infinity=1)
- Directions: lower-to-upper, upper-to-lower, bidirectional
- h=0.01, leak=0.4, gamma={0.25,0.5,1,2}, W equally split across four channels
- Input-driven and negative-feedback modes retain their Stage D.1 definitions.

## N-18 — full coupled spectral radius and weighted norms
Build the 40x40 homogeneous one-step matrix by basis responses, covering state and trace coordinates at both levels. Compute complex eigenvalues using shifted complex QR iteration and report spectral radius, convergence status and residual lower-triangle ratio. Independently check matrix application against the direct step map at a deterministic probe. Calculate a diagonal Perron scaling from |M| and report induced weighted infinity and weighted Euclidean norms of D^-1 M D. A norm below one is sufficient contraction; a norm >=1 is inconclusive. The |M| scaling can be conservative because it discards signed cancellation.

Campaign grid: W={0.8,1.6,2.4,3.2}; alpha={0,0.1,...,0.8}; both projections, all three directions and both modes. Additionally, input-driven identity-projection one-way cases are retained to compare directionality. Each cell is an exact finite-dimensional linear-map analysis for the declared coupled convention, not a general nonlinear/hierarchical ANA proof.

## N-19 — refined bidirectional boundary and trajectory comparison
For both modes and projections, refine bidirectional alpha={0.2,0.4,0.6,0.8,1.0} and W={1.6,2.4,3.2,4.0}. Compare spectral radius against 50,000-step zero-forcing direct trajectories from a fixed nonzero generic initial state. Record peak/final magnitude, finite status and log10 peak. A trajectory can miss an unstable eigenspace if the initial condition has zero projection; the chosen deterministic mixed initial state reduces but does not eliminate that caveat. No clipping/reset. The trajectory campaign is diagnostic; spectral radius is the asymptotic criterion for this exact linear homogeneous map.

## Analysis rules
- rho(M)<1: asymptotically stable homogeneous discrete-time map.
- rho(M)>1: linearly unstable homogeneous map.
- rho close to one: boundary/marginal; numerical eigenvalue tolerance must be considered.
- Weighted norm <1: sufficient contraction in that particular induced norm.
- Weighted norm >=1: no conclusion.
- A finite forced trajectory is not a stability proof.
- Input-driven mode has no u-to-trace feedback within a level except through cross-level context; negative-feedback has local u-to-trace feedback. Do not transfer conclusions between modes.
- No clipping, hidden resets or adaptive parameter changes.

CI jobs run independently: full spectral/norm campaign and trajectory campaign, alongside preserved Stages A/B/B2/C/D. Raw CSV artifacts must be retained and inspected. No parameter envelope is frozen until results and numerical-method reliability are reviewed.
