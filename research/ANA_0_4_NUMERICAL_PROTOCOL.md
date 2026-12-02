# ANA-0.4 Numerical Core — Stages A–C Protocol

- **Protocol:** ANA-04-NUMCORE-v0.3
- **Parent objective:** ANA-0.4 mathematical/numerical audit
- **Branch:** research/ana-0-4-numerical-core
- **Evidence:** implementation, diagnostic and exploratory; not confirmatory
- **Status:** Stages A, B, B2 and C completed successfully on the current branch head in both push and pull-request CI (2026-12-02).

## Question

Does an independently authored C++17 reference reproduce the audited vector-memory discrete equations and update order, and do isolated Euler regimes and the one-feature negative-feedback augmented map behave as derived over the declared cases?

## Pinned source contract

Equation source is Aberconics Framework commit 48228f8c326c0e8546855eb898d374453d705b77:
- code/c++ core/src/gfe_digital_memory.cpp
- code/c++ core/include/gfe/gfe_digital_memory.hpp
- docs/VECTORIZED_DIGITAL_ABI.md

The pinned source confirms: input-driven traces use forcing; negative-feedback traces use the previous state; state feedback is computed from updated traces; input-driven adds feedback and negative-feedback subtracts it. ANA code is independently authored; no upstream source is copied. The source repository declares GPL-3.0; this campaign does not introduce it as a dependency.

## Update equations

`chi_next[c,d] = chi[c,d] + h*(-gamma[c]*chi[c,d] + source[d])`

Source is forcing in input-driven mode and previous state in negative-feedback mode.

`feedback[d] = sum_c weights[c] * chi_next[c,d]`

`u_next[d] = u[d] + h*(-leak*u[d] + forcing[d] +/- feedback[d])`

The positive sign is input-driven; the negative sign is negative-feedback. ANA additionally enforces finite non-negative kernel weights and finite positive decay rates; state, trace and forcing may be signed.

## Stage A — isolated dynamics (N-01 to N-06)

- N-01: hand-calculated one-step results for both modes.
- N-02: isolated trace Euler regimes h*gamma = 0.5, 1.5, 2.1, observed over nine steps.
- N-03: isolated state leakage regimes h*lambda = 0.25, 1.25, 2.05, observed over nine steps.
- N-04: h, h/2, h/4 refinement over equal duration against the analytic exponential; first-order convergence.
- N-05: kernel positivity for t >= 0 and K(0) = sum(weights).
- N-06: reject zero timestep/rate, negative weight, non-finite state and malformed kernel shape.

## Stage B — coupled dynamics (N-07 to N-08)

For one feature and one channel in homogeneous negative-feedback mode, define A = 1 - h*gamma:

`M = [[1-h*lambda-h^2*w, -h*w*A], [h, A]]`

- N-07: compare direct implementation step with multiplication by this matrix.
- N-08: exploratory gain sweep w = [0, 0.05, 0.2, 0.5, 1, 2, 4, 8, 16, 32, 64, 128, 512, 1024, 2048, 4096], recording spectral radius rho(M) and whether rho(M) < 1. No universal gain limit is implied.

## Extended coupled validation — Stage B2 (N-09)

The next campaign adds 72 deterministic cells: channel counts C={1,2,4,8}, feature dimensions D={1,4,16}, three decay-rate layouts (geometric, linear and endpoint-alternating), and both preserved memory modes. Each cell holds total kernel gain W=0.8 fixed while distributing it equally across channels. A direct implementation step is checked against an independently assembled component-wise augmented update for every feature and trace. This is an implementation-parity test, not a multi-channel spectral-radius calculation or stability proof. The geometric/linear/alternating rate layouts share the same configured minimum and maximum rates for C>1; C=1 is the degenerate single-rate case.

## Stage C — horizon, coupled refinement and long-run diagnostics (N-10 to N-12)

- N-10 records T_ref=5/gamma_min and exp(-5), explicitly as the isolated unforced trace convention. The configured example uses gamma_min=0.25, gamma_max=2.0 and T_ref=20 simulation-time units; this is not a task-calibrated physical horizon.
- N-11 compares both modes of the four-channel/four-feature coupled Euler update at h={0.05,0.025,0.0125}, over the same T_ref, against an independent RK4 integration of the corresponding continuous-time ODE. The reference RK4 step is h_ref=0.05/128. Error reduction is a numerical convergence diagnostic, not a coupled stability proof.
- N-12 runs both modes for 16,000 Euler steps at h=0.05 (800 time units, 40 T_ref), recording peak/final state and trace magnitudes. A diagnostic bound of 100 catches gross divergence in this selected configuration; no clipping or state reset is performed. A pass does not establish global boundedness.

All new cases use the same C++17 reference and retain raw CSV output. The B2 and C jobs are separate concurrent CI jobs.

## CI and raw artifacts

- Run: 46452198824
- Commit: 94afe5723020d3b58322c46aaf2cc66752d6b0b7
- Workflow: ANA-0.4 Numerical Core — Stage A and B
- Result: both independent jobs completed successfully.
- Stage A artifact: ana-04-stage-a-raw, artifact ID 15394462495, SHA-256 e04229afe622a5a61bcea87ac4a1b7218c85ce2f6da1d6cf0bde5ff052995435.
- Stage B artifact: ana-04-stage-b-raw, artifact ID 15394956299, SHA-256 eff0b625ad417d43c201d8bc7b659ef56a414927063b33551cbb4fd0bcb74aec.

## Results and interpretation

- N-01 matched the hand calculations: input-driven u_next = 0.4504 and negative-feedback u_next = 0.4341 for the declared one-dimensional case.
- N-02/N-03 produced the expected monotone-stable, alternating-stable and unstable Euler regimes.
- N-04 absolute errors were 0.0241084, 0.011777 and 0.00582201 for h = 0.1, 0.05 and 0.025. Each timestep halving approximately halved the error, consistent with first-order Euler convergence.
- N-05 returned non-negative kernel values at all six tested times; K(0) = 1.0, matching total gain.
- N-06 rejected all five declared invalid cases.
- N-07 direct update matched the augmented map for the declared state. The recorded matrix was [[0.964125, -0.016275], [0.05, 0.93]]; resulting state and trace were 0.58173 and -0.156.
- N-08 remained below rho = 1 through gain 1024 (rho = 0.947338 from gain 0.2 through 1024 for this sweep), then crossed into instability by gain 2048 (rho = 2.91738); at gain 4096 rho = 8.23603. The sampled transition is bracketed between 1024 and 2048 for this exact parameter set.
- For this one-channel map, the determinant is independent of w: det(M) = (1-h*gamma)*(1-h*lambda). The trace changes with w. This explains why the complex-conjugate eigenvalue modulus remained constant over much of the sweep before the real-eigenvalue instability boundary was reached.
- Applying the 2x2 Jury boundary to this exact map gives a candidate critical gain w_crit = [4 - 2*h*(lambda+gamma) + h^2*lambda*gamma]/h^2 = 1516.98 for h = 0.05, lambda = 0.7 and gamma = 1.4. This value is derived for this map; the numerical sweep only brackets the transition and does not yet test the exact marginal point.

## Claim boundaries

Passing establishes implementation consistency only for the listed equations and numerical cases. N-02/N-03 are isolated scalar recurrences. N-07/N-08 cover a one-feature, one-channel, linear negative-feedback map only. They do not certify multi-channel, multi-feature, nonlinear, hierarchical or time-varying systems. The gain boundary is parameter-specific.

The provisional horizon T_ref = 5/gamma_min and timestep candidate h*gamma_max <= 0.1 remain provisional; this campaign does not task-calibrate absolute simulation time. No task accuracy, learning, prediction, generalisation, architecture superiority or ANA-E1 claim is in scope.

## Amendment history

- v0.1: initial N-01 to N-08 implementation and sweep ending at gain 8. Run 46451939189 passed, but the first N-08 range did not reach a stability transition and its isolated recurrence labels incorrectly said ten steps.
- v0.2: corrected the recurrence labels/configuration to nine steps and extended N-08 through gain 4096. Run 46452198824 completed successfully. v0.1 artifacts remain retained as historical evidence.


## v0.3 CI execution and inspected raw results — 2026-12-02

- Branch-head commit: `6284347843ff8281ce83807b7f773807a1183998`.
- Push workflow run #24: [46785495437](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/46785495437) — SUCCESS; all four independent jobs passed.
- Pull-request workflow run #25: [46785503923](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/46785503923) — SUCCESS; all four independent jobs passed.
- Stage A artifact ID 15559905050; SHA-256 `0bb769654c4a95eb615e6047465a9e1f1c89d3c3b18f37bb870bfcf60b5cc9cc`.
- Stage B artifact ID 15558222523; SHA-256 `219ab2aa422ce744d27003c54f004943cc192a55bdb74bcb5be8944553b275ed`.
- Stage B2 artifact ID 15558871460; SHA-256 `1f301f734b771c75df968c44aef5a5fe4ffe61d009dfcd9b5e0f41b0aa416bbb`.
- Stage C artifact ID 15560050079; SHA-256 `1fbdd14d7761f90eafaed1f646730fadb83d8fad09e32b752be5544a73578508`.
- Raw B2 CSV inspection confirmed 72 passed configuration cells across C={1,2,4,8}, D={1,4,16}, three rate layouts and both modes, with W=0.8 held fixed. This is direct-update/component-equation parity; it is not a spectral-radius result.
- N-10 recorded gamma_min=0.25, gamma_max=2.0, T_ref=20 and isolated residual exp(-5)=0.00673795.
- N-11 input-driven errors at h={0.05,0.025,0.0125}: 0.000168629, 0.0000847622, 0.0000424932; error ratios 1.98944 and 1.99472. Negative-feedback errors: 0.0000233303, 0.0000117540, 0.00000589929; ratios 1.98488 and 1.99245. Both show the expected approximately first-order trend against the independent RK4 reference for this case.
- N-12 both modes completed 16,000 steps over 800 simulation-time units (40 T_ref). Input-driven peak absolute state/trace magnitude was 0.48; negative-feedback peak was 0.498701. No clipping or reset was used.
- Evidence classification: N-09 IMPLEMENTATION_PASS for the enumerated parity cells; N-10 horizon arithmetic/diagnostic; N-11 NUMERICALLY_VERIFIED first-order refinement for the declared case; N-12 selected-case long-run diagnostic. No general multi-channel stability proof or global boundedness claim is established. No timestep/gain operating-envelope limit is frozen.


## Stage D campaign — 2026-12-02

See `research/ANA_0_4_STAGE_D_PROTOCOL.md` and `research/ANA_0_4_STAGE_D_CONFIGURATIONS.json` for N-13 through N-17. Stage D adds magnitude, gain, bounded two-level vector coupling and resource investigations. Existing memory equations are unchanged. Two independent CI jobs retain raw CSV artifacts. Status pending CI/artifact review; no numerical limits are frozen.


## Stage D results — 2026-12-02

Stage D protocol and raw-artifact results are recorded in `research/ANA_0_4_STAGE_D_PROTOCOL.md`. Push run #28 (46787425597) and PR run #29 (46787434394) both passed all six independent jobs. The 288-cell vector-coupling map parity check passed; 24 cells satisfied the sufficient q<1 contraction criterion. A high-growth input-driven bidirectional case was observed at W=3.2, alpha=0.8. Resource measurements covered 36 C/D/L configurations. These findings remain diagnostic; M-005 and the general operating envelope remain open.


## Stage D and D.1 consolidated evidence — 2026-12-02

Stage D results are recorded in `research/ANA_0_4_STAGE_D_PROTOCOL.md`; Stage D.1 stability and refined-boundary results are in `research/ANA_0_4_STAGE_D1_PROTOCOL.md`. The full audit decision is in `research/ANA_0_4_EVIDENCE_CONSOLIDATION.md`.

Final Stage D.1 push run #54 (46791303750) and PR run #55 (46791310590) both passed nine independent jobs. N-18 covered 432 spectral cells with all eigensolver runs converged; N-19 covered 80 trajectories; N-20 refined critical alpha/gain boundaries and extended the negative-feedback gain grid. The positive symmetric-mode input-driven threshold agrees with alpha_crit=lambda/[p(1+sum(w_c/gamma_c))]. For the declared gamma set and equal weights this is 0.4/[p(1+1.875W)].

The local two-level linear boundary is now supported. No universal ANA operating envelope is frozen: M-001/M-002 remain open; M-003 is closed for the positive finite SOE representation; M-004/M-005 are partially closed; M-006–M-008 are deferred. ANA-0.4 remains IN_PROGRESS; ANA-0.5 remains BLOCKED; ANA-E1 remains NOT_AUTHORISED.


## Upstream-source audit amendment — 2026-12-02

The pinned D2C/GFE sources were audited against the implemented equations. The D2C negative-feedback condition lambda>sum(w/gamma) is not necessary for its stated Formulation B; the corrected continuous-time Lyapunov function uses coefficients w, and the sequential discrete Euler map remains separately subject to rho(M)<1. GFE NNLS ensures nonnegative iterates but does not provide a general fit-error certificate; the fitter's returned reconstruction is formed before pruning. The MIN_SOE convolution-preserves-CM claim is false in general. Full findings and counterexamples are in `research/ANA_0_4_UPSTREAM_MATH_AUDIT.md`.
