# ANA-0.4 — Mathematical and Numerical Decision Ledger

**Version:** 0.1  
**Date:** 2026-11-30  
**Parent stage:** ANA-0.3 architecture specification  
**Status:** Working decision record; numerical values and implementation freeze remain open  
**Branch:** `research/ana-0-4-numerical-decision-ledger`  
**Scope:** Decisions and proof obligations required to establish a defensible temporal-memory and coupling operating envelope before ANA-0.5 integration.

---

## 1. Purpose and decision discipline

This ledger translates the ANA-0.4 discussion into traceable architectural decisions, candidate rules, unresolved choices and verification obligations.

It distinguishes:

- **ACCEPTED:** an architectural preference or constraint explicitly agreed for ANA.
- **PROVISIONAL:** a recommended design rule accepted as the working direction, but still requiring mathematical or implementation verification.
- **OPEN:** a value or policy that cannot responsibly be fixed until missing information or tests are available.
- **DEFERRED:** deliberately excluded from the initial reference path.

No illustrative value in this ledger is a frozen experimental constant unless it is explicitly marked as such. ANA-0.4 is an audit and specification stage; it does not authorise ANA-E1 or claim scientific performance.

### Decision principles

1. Preserve the established Aberconics temporal-memory behaviour rather than inventing a new hybrid update.
2. Enforce kernel validity at the parameter boundary, not by restricting all neural representations to be positive.
3. Separate mathematical stability conditions from the narrower operating range verified by tests.
4. Keep primary comparisons interpretable by controlling total kernel gain and other resource budgets.
5. Instrument state and coupling magnitudes before introducing clamps that could conceal instability.
6. Preserve flat and hierarchical alternatives; do not declare a scientific winner in ANA-0.4.
7. Record negative, invalid and superseded evidence rather than overwriting it.

## 2. Decision summary

| ID | Topic | Working decision | Status |
|---|---|---|---|
| A04-D01 | Temporal-memory equations | Preserve the established input-driven and negative-feedback modes, including update ordering | ACCEPTED |
| A04-D02 | Kernel weight domain | Enforce non-negative channel weights | ACCEPTED |
| A04-D03 | Decay-rate domain | Enforce finite, strictly positive decay rates within a declared supported range | ACCEPTED |
| A04-D04 | Neural transformations | Neural outputs may be signed, but may not bypass constrained kernel-parameter interfaces | ACCEPTED |
| A04-D05 | Total kernel gain | Hold total gain fixed in primary channel/timescale comparisons; vary it only in a separate controlled study | PROVISIONAL |
| A04-D06 | Timestep | Derive timestep limits from fastest decay and state leakage; test accuracy by refinement | PROVISIONAL |
| A04-D07 | Temporal horizon | Define the reference horizon in simulation time before selecting numerical decay limits | OPEN |
| A04-D08 | State/trace magnitudes | Measure, monitor and validate magnitudes; do not silently clamp the initial dynamics | PROVISIONAL |
| A04-D09 | Hierarchy coupling | Begin with bounded additive vector context, explicit projections and common pre-step snapshots | PROVISIONAL |
| A04-D10 | Dynamic kernel adaptation | Keep learned decay/weight modulation outside the first baseline and initial hierarchy comparison | DEFERRED |
| A04-D11 | Learning and adaptive structure | Initial reference remains deterministic and learning-disabled; HJB, TD-error learning, pruning/growth and adaptive depth are later work | ACCEPTED |
| A04-D12 | Numerical claims | Label claims as derived, numerically verified, empirical, engineering assumption or open hypothesis | ACCEPTED |

## 3. Temporal-memory behaviour and update semantics

### A04-D01 — Preserve established temporal-memory behaviour

**Decision:** ANA should preserve the two established Aberconics `gfe::digital` memory modes as distinct configurations:

- input-driven trace mode;
- negative-feedback trace mode.

Do not introduce an undocumented hybrid or silently change the source term, sign convention, timestep semantics or state/trace update order.

**Audited update form:** for channel (c), feature (d), timestep (h), state (u_d), trace \\(\\chi_{c,d}\\), decay rate \\(\\gamma_c\\), state leakage \\(\\lambda\\), channel weight \\(w_c\\), and external input \\(x_d\\):

```text
chi[c,d]_(n+1) = chi[c,d]_n
                 + h * (-gamma[c] * chi[c,d]_n + source[d]_n)

u[d]_(n+1) = u[d]_n
             + h * (-lambda * u[d]_n + x[d]_n
                    + sigma * sum_c(w[c] * chi[c,d]_(n+1)))
```

The source and sign are mode-specific:

- input-driven: `source = x`, positive memory contribution;
- negative-feedback: `source = u`, negative memory contribution.

The state update consumes the **newly updated traces**. This is part of the compatibility contract and must be checked against the exact pinned upstream source during ANA-0.5.

**Required verification:**
- source-level equation transcription with immutable upstream commit and file/line references;
- one-step hand-calculated tests for both modes;
- parity tests against the upstream implementation;
- tests confirming the new-trace ordering;
- dimension, finite-value and invalid-parameter tests.

**Boundary:** this decision preserves existing behaviour; it does not claim that every permitted parameter combination is stable.

## 4. Kernel positivity and neural parameter boundaries

### A04-D02 — Non-negative kernel weights

The intended exponential-sum kernel is:

[
K(t)=sum_{c=1}^{C}w_c e^{-gamma_c t}
]

with:

[
w_cgeq 0,qquad gamma_c>0
]

For non-negative weights and positive decay rates, each term and therefore the represented kernel is non-negative for (tgeq0).

**Decision:** non-negativity is an architectural invariant for kernel weights. Validate it at configuration loading, parameter update, checkpoint restore and runtime adapter boundaries.

A neural representation, observation, feature, state or output may remain signed. Kernel positivity does **not** mean all signals or activations must be non-negative.

### A04-D03 — Positive decay rates

Decay rates must be finite and strictly positive. ANA should additionally declare a supported lower and upper decay-rate bound for each verified configuration. Positivity alone does not establish numerical suitability.

### A04-D04 — Neural transformations cannot bypass kernel constraints

Neural components may produce unconstrained internal logits or candidate parameter updates, but they must not write arbitrary kernel arrays directly.

Candidate constrained parameterisations:

Fixed total gain:

[
w_c=W\,\operatorname{softmax}(a)_c
]

Bounded learnable total gain, for a later controlled experiment:

[
W=W_{\max}\,\operatorname{sigmoid}(g)
]

Bounded decay rate:

[
\gamma_c=\gamma_{\min}
 +(\gamma_{\max}-\gamma_{\min})\operatorname{sigmoid}(b_c)
]

The exact parameterisation remains an implementation choice subject to numerical and gradient tests. Softmax gives strictly positive weights in exact arithmetic and fixes their sum to (W); it does not produce exact zero weights. If exact channel removal is later required, use an explicit non-negative sparse/projected mechanism and test it separately.

**Mandatory rejection conditions:**
- negative or non-finite kernel weights;
- non-positive or non-finite decay rates;
- out-of-range decay rates;
- invalid dimensions or channel count;
- non-finite total gain;
- gain or coupling budget exceeded;
- malformed or incompatible checkpoint parameters.

**Important limitation:** positive weights and rates preserve kernel non-negativity, but do not by themselves guarantee stability of the coupled state/trace system.

## 5. Timestep and decay operating envelope

### A04-D06 — Timestep is derived from the fastest dynamics

For an isolated explicit-Euler trace decay:

[
\chi^{n+1}=(1-h\gamma)\chi^n
]

The isolated asymptotic stability interval is:

[
0<h\gamma<2
]

Within (0<h\gamma\leq1), the isolated decay does not alternate sign. Between 1 and 2 it is stable but alternates sign. At or above 2 it is marginal or unstable.

For isolated state leakage, the analogous condition is:

[
0<h\lambda<2
]

**Working operating rule:**

[
h\gamma_{\max}\leq\eta_\gamma,
\qquad
h\lambda\leq\eta_\lambda
]

where the margins are selected conservatively and validated for accuracy as well as stability.

The discussion proposed testing candidate margins around 0.1–0.2 as an initial numerical exploration. This is **not** an accepted universal constant, proof, or frozen operating limit. The final margins must be justified by refinement tests and actual implementation behaviour.

**Required controls:**
- use the fastest configured decay rate when calculating the timestep bound;
- keep trace and state-leakage margins separately named;
- reject non-finite, zero or negative timesteps;
- test the complete discrete update, not only isolated decay;
- for hierarchy comparisons, use a common declared cycle boundary and timestep unless a separately justified protocol says otherwise.

### A04-D07 — Reference horizon remains open

The slowest rate is to be derived from a declared target temporal horizon, not chosen arbitrarily.

For a channel with characteristic timescale \\(\\tau_c\\):

[
\tau_c=\frac{1}{\gamma_c}
]

A candidate slowest rate may be related to a target horizon (T_{ref}) by:

[
\gamma_{\min}\approx\frac{1}{T_{ref}}
]

This is a timescale convention, not a guarantee of exact fact retention for (T_{ref}). Effective retention depends on the complete update, input, state leakage, mode, channel weights and interference.

**Open decision:** define the reference horizon in simulation time (e.g. a specified number of update steps or an equivalent simulated duration), then define shorter and longer comparison horizons.

**Required evidence:**
- show the chosen horizon and its interpretation;
- ensure experiments run long enough to observe meaningful change in the slowest channel;
- test retention and decay over the declared horizon;
- avoid selecting a \\(\\gamma_{min}\\) so small that the experiment cannot distinguish its behaviour from a nearly constant trace.

## 6. Total kernel gain

### A04-D05 — Fixed total gain for primary comparisons

Define:

[
W=\sum_{c=1}^{C}w_c=K(0)
]

**Working decision:** hold (W) fixed when comparing channel counts, decay distributions or flat/hierarchical variants in the primary controlled comparison. This prevents channel-count changes from being confounded with a change in overall memory amplitude.

Separate follow-up study may vary (W) under a declared sweep to measure memory contribution and stability.

**Required controls:**
- record (W), every (w_c), and the decay distribution;
- use the same total gain across matched primary variants;
- report any normalisation or parameterisation used;
- distinguish fixed-gain comparisons from gain-sweep experiments.

**No universal maximum gain is declared here.** The acceptable gain range depends on the exact memory mode and, especially for negative feedback, the coupled discrete update. It must be derived and tested rather than inferred from kernel positivity.

### Negative-feedback linear stability obligation

For one feature dimension, with homogeneous external forcing removed, let:

[
A=\operatorname{diag}(1-h\gamma_c)
]

For the audited negative-feedback update where traces are updated from the previous state and the state consumes the newly updated traces, the augmented linear map is:

[
M=
\begin{bmatrix}
1-h\lambda-h^2\sum_c w_c & -h\mathbf{w}^{\mathsf T}A\\
h\mathbf{1} & A
\end{bmatrix}
]

For this specific linear, single-feature, uncoupled-level case, asymptotic discrete stability requires:

[
\rho(M)<1
]

This derivation must be independently rechecked against the pinned implementation and verified with a minimal numerical test before it is used as an implementation acceptance test.

**Limitations:** this matrix does not certify arbitrary nonlinear neural transformations, hierarchical coupling, time-varying parameters or all multi-feature interactions. Input-driven mode has a different homogeneous map and must be analysed separately.

## 7. State and trace magnitude envelope

### A04-D08 — Monitor first; do not hide instability with clamps

The initial reference path should preserve signed state and trace values. It should not apply arbitrary clipping merely to keep runs finite.

Track at minimum:

- input norm and maximum absolute component;
- state norm and maximum absolute component;
- per-channel trace norms and aggregate trace norm;
- neural representation norm;
- finite-value status at each update;
- maximum and distribution of these values over the run.

Define warning and hard-failure thresholds only after baseline numerical measurements and input bounds are established.

**Hard requirements:**
- reject NaN and infinity;
- detect overflow and non-finite intermediate values;
- stop or mark a run invalid when a declared hard numerical limit is crossed;
- preserve diagnostics and the failure step;
- do not silently reset or clip state in a way that changes the memory dynamics.

If bounded-state dynamics are later justified, introduce them as a separately specified mechanism and compare them against the unclipped reference.

**Open values:** maximum supported input magnitude, state/trace warning thresholds and hard-failure thresholds. These are not to be guessed before the reference task and feature scaling are specified.

## 8. Hierarchical vector coupling envelope

### A04-D09 — Bounded additive vector context

The first hierarchy candidate should use additive vector-valued context with explicit projections, rather than scalarising the entire upper-level representation or dynamically changing kernel rates and weights.

A generic coupling contribution from source level (j) to destination level (l) is:

[
c_{l\leftarrow j}=\alpha_{lj}P_{lj}u_j
]

where (P_{lj}) is a dimension-declared projection and \\(\\alpha_{lj}\\) is a bounded gain.

Bound the contribution using:

[
\|c_{l\leftarrow j}\|
\leq
|\alpha_{lj}|\,\|P_{lj}\|\,\|u_j\|
]

A small scalar gain does not imply weak coupling if the projection operator norm is large.

**Required constraints:**
- explicit source/destination dimensions and projection layout;
- bound or normalise projection operator norms;
- bound individual coupling gains;
- declare a total incoming coupling budget per destination level;
- use common pre-step snapshots so levels do not consume partially updated states from the same cycle;
- retain zero-coupling and independent-level controls;
- record per-edge coupling contribution and its ratio to local activity.

**Initial coupling sequence:**
1. independent levels / zero coupling;
2. bottom-up coupling;
3. bounded bidirectional coupling.

Measure both stability and meaningful cross-level influence. Non-zero upper-level activity alone is not evidence that hierarchy contributes to task behaviour.

**Deferred:** learned/unbounded coupling, dynamic decay-rate modulation, dynamic kernel-weight modulation, adaptive depth and automatic level activation.

**Stability obligation:** analyse the actual coupled map (s^{n+1}=F(s^n,x^n)), its local Jacobian where applicable, and finite-horizon perturbation growth. Local eigenvalues alone must not be presented as a global nonlinear stability proof.

## 9. Numerical verification plan

The following sequence is required before declaring the operating envelope verified.

| Test ID | Test | Required observation | Evidence class |
|---|---|---|---|
| N-01 | Hand-calculated one-step tests for both memory modes | Exact agreement with declared equations and update order | IMPLEMENTATION |
| N-02 | Isolated trace decay sweep | Stable, alternating and unstable Euler regimes match theory | NUMERICALLY_VERIFIED |
| N-03 | Isolated state-leakage sweep | State decay matches the declared Euler condition | NUMERICALLY_VERIFIED |
| N-04 | Timestep refinement at (h,h/2,h/4) over equal simulated duration | Quantify solution sensitivity and numerical error | NUMERICALLY_VERIFIED |
| N-05 | Kernel positivity property tests | (K(t)\geq0) over tested (t\geq0) and valid parameters | IMPLEMENTATION |
| N-06 | Parameter-boundary and checkpoint tests | Invalid parameters cannot bypass constraints | IMPLEMENTATION |
| N-07 | Negative-feedback augmented-map test | Matrix derivation and numerical trajectories agree | NUMERICALLY_VERIFIED |
| N-08 | Total-gain sweep | Identify tested gain range for each mode and timestep | EXPLORATORY |
| N-09 | State/trace magnitude stress test | Warnings, hard failures and diagnostics behave as specified | IMPLEMENTATION |
| N-10 | Coupling ablations and perturbation tests | Cross-level influence and finite-horizon response quantified | DIAGNOSTIC |
| N-11 | Long-sequence resource test | Peak memory, allocations and latency measured under output policies | IMPLEMENTATION |
| N-12 | Reproducibility rerun | Same fixed configuration and seed reproduce declared outputs within tolerance | IMPLEMENTATION |

A test pass establishes only the property and domain actually tested. It must not be generalized beyond that domain.

## 10. Computational accounting and interface obligations

ANA-0.3's first-order memory-update estimate remains:

[
O(CD)\quad\text{per vector-memory bank per step}
]

For multiple levels:

[
O\left(\sum_l C_lD_l\right)
]

plus projection/coupling cost, adapter overhead, relational retrieval/composition cost and neural processing cost. These components must be measured separately.

For float64 state and traces, the persistent numerical payload for one bank is approximately:

[
8D(C+1)\quad\text{bytes}
]

excluding metadata, temporary buffers, allocator overhead and copies.

**Important implementation risk:** the audited upstream sequence path retains full trajectories for time, state and traces. For long sequences, trajectory retention can dominate persistent state storage. ANA must inspect the exact pinned revision and provide or select an appropriate output policy:

- final state only;
- sampled trajectory;
- full trajectory.

A streaming one-step path is preferred for long-running use if parity and overhead tests support it. Measure C ABI copying and adapter costs rather than treating the arithmetic estimate as end-to-end performance.

**Required reporting:** wall time, latency distribution, throughput, peak RSS, allocation count/bytes where available, sequence length, (C), (D), number of levels, projection dimensions, output policy, compiler/build flags and hardware/runtime environment.

No absolute latency or maximum stream count is promised by ANA-0.4.

## 11. What is deliberately not decided in ANA-0.4

- The numerical value of the reference simulation-time horizon.
- Final (h), \\(\\gamma_{min}\\), \\(\\gamma_{max}\\), \\(\\lambda\\), (W), state/trace limits or coupling gains.
- A universal gain bound or universal nonlinear stability guarantee.
- The final flat-versus-hierarchical architecture selection.
- A neural network family or learned encoder.
- HJB, TD-error learning, predictive coding or consolidation.
- Pruning/growth, adaptive hierarchy depth or automatic level activation.
- GPU acceleration or absolute performance claims.
- Authorisation of ANA-E1.

These remain open or deferred because they require a declared reference task/horizon, exact implementation audit, numerical verification or a separate research question.

## 12. ANA-0.4 exit criteria

ANA-0.4 can be marked complete when:

- [ ] Exact upstream equations, signs, update order and source revision are recorded.
- [ ] Both memory modes have explicit parameter domains and one-step parity tests.
- [ ] Isolated Euler stability and accuracy constraints are derived and numerically checked.
- [ ] Reference simulation-time horizon is declared, or explicitly recorded as a blocker to selecting numerical values.
- [ ] Kernel weight non-negativity and positive decay-rate boundaries are specified and tested.
- [ ] Total-gain comparison policy is specified; any tested gain range is mode-specific.
- [ ] Negative-feedback coupled stability derivation is independently checked.
- [ ] State/trace monitoring and failure semantics are specified.
- [ ] Initial hierarchy coupling equations, budgets and ablations are specified.
- [ ] Sequence output/streaming memory behaviour and adapter overhead are accounted for.
- [ ] Mathematical claims have classifications and limitations.
- [ ] Numerical constants not yet verified remain explicitly provisional.
- [ ] ANA-0.5 integration prerequisites are documented without authorising ANA-E1.

## 13. Relationship to other ANA records

- Architecture contracts: `research/ANA_0_3_ARCHITECTURE_SPECIFICATION.md`
- Mathematical proof obligations: `research/MATHEMATICAL_AUDIT.md`
- Append-only decisions: `DECISIONS.md`
- Stage status: `research/RESEARCH_REGISTER.md`
- Stage sequencing: `docs/DEVELOPMENT_ROADMAP.md`
- Experiment protocol policy: `AGENTS.md`

This ledger is the ANA-0.4 decision companion to the mathematical audit. If a later derivation or test changes a decision, append a superseding decision with its evidence; do not silently rewrite the historical record.
