# ANA-0.6 Design Decisions — implementation baseline

**Decision date:** 2026-12-03  
**Status:** Accepted for ANA-0.6 implementation  
**Implementation branch:** `docs/ana-0-6-planning-ledger` (PR #8)  
**Architecture baseline:** merged ANA-0.5 plus merged semantic-aware relation pathway from PR #9

This document resolves the design questions that were open in the ANA-0.6 development plan. These decisions define the implementation contract; they do not authorise ANA-E1, learning-enabled experiments, hierarchy, or external benchmark campaigns.

## D-0.6-01 — One canonical world and evidence model

Use one shared typed world model for all task families. It contains opaque-ID entities, typed relation facts, events, evidence/provenance records and append-only revisions. Task-family generators create instances from this model rather than defining incompatible family-specific fact formats.

- Facts retain fact identity, subject, predicate, typed object, evidence identity, event time, observation time, optional validity end and revision/supersession lineage.
- Events are distinct from facts and represent occurrences with event time and observation/arrival time.
- Evidence is a separate provenance record. The initial adapter may retain one evidence ID per fact assertion, consistent with the current ANA relation contract; multiple sources may independently assert the same proposition.
- Revisions are append-only operations (correction, replacement, retraction or reinstatement); historical assertions are not overwritten.
- Synthetic time uses signed 64-bit logical ticks. Validity intervals are half-open `[start,end)`; omitted end means open-ended.
- The current ANA relation adapter maps the validity lower bound to the existing `event_time` field. This is an explicit adapter mapping, not a claim that the existing field has acquired a new general meaning.
- Canonical world truth, task-permitted evidence and evaluator-only ground truth are distinct types and artifact streams.

## D-0.6-02 — Explicit answerability semantics

Use five shared answer states:

1. `resolved`: evidence supports the requested determinate answer;
2. `no_match`: the declared evidence policy is complete for the query and no matching answer exists;
3. `insufficient_evidence`: permitted evidence is incomplete or cannot establish the answer;
4. `ambiguous`: multiple compatible candidates remain where a unique answer is required;
5. `conflict`: mutually incompatible claims remain unresolved.

Each task declares open-world or closed-world answer policy. Multiple required answer elements are valid resolved answers, not ambiguity by default. Ground truth stores answer elements and one or more acceptable witness sets; path witnesses preserve edge order. Scoring separates answer correctness, answer coverage, witness recall, false witnesses, path/time/revision validity and correct abstention.

## D-0.6-03 — One semantic-aware neural pathway; no count-only neural comparison

All 0.6 conditions that include neural processing use the merged semantic-aware processor. Its input consists of the same declared numerical observation/temporal feature vector plus the typed semantic relation sidecar and deterministic fixed semantic projection. The existing numeric input layout is retained as the numerical channel; its relation-count summary is not promoted into a separate neural architecture condition.

There is no count-only neural variant, count-only-versus-semantic neural A/B campaign, or unnecessary neural comparison matrix in ANA-0.6. The semantic pathway is the accepted ANA baseline following PR #9 merge commit `41c77fd3922aaf107fb2ce2f4fc8f6809c7f7a8d`.

Neural weights remain fixed. The projection is deterministic. The relational Store remains authoritative; neural outputs cannot write inferred facts back. This establishes semantic information availability and processing influence, not learned semantic understanding, path discovery or task capability.

Input-access rule: a neural-only condition receives the typed relations and numerical features directly from the permitted task evidence packet, with the deterministic sidecar/projection prepared by its declared adapter; it does not query the relational Store, execute relation composition or access hidden world truth. Neural+relational and full-ANA conditions may use the Store's declared retrieval/composition operations and provide the permitted retrieved facts to the same semantic-aware processor. SOE-only receives no relational sidecar. Every adapter is paired on the same world, query and permitted evidence; differences in operations and access are explicitly recorded.

## D-0.6-04 — Initial world partitions and generalisation controls

Use world-level partitions with an initial engineering allocation of 32 development worlds, 16 validation worlds and 16 held-out worlds. These are infrastructure-validation starting values, not a statistically powered ANA-E1 sample size.

- Keep worlds, not rows, isolated across partitions.
- Provide instance generalisation (new entities/labels/facts under familiar motifs) separately from structural generalisation (withheld path motifs, temporal patterns and revision combinations).
- Derive deterministic independent random streams from a root seed for topology, entities, evidence, events, revisions, queries and distractors.
- Keep test worlds and evaluator answer keys out of configuration selection.
- Freeze ANA-E1 sample size only after a pilot and separate statistical/replication protocol.

## D-0.6-05 — Portable artifacts and integrity

Use versioned canonical JSON for manifests/configuration/checkpoints and JSON Lines for append-safe per-example records. Keep architecture-facing runtime inputs/predictions separate from evaluator-only answers and witnesses.

- Use SHA-256 for cryptographic artifact integrity, implemented through a vetted library/API (OpenSSL EVP is the preferred candidate, subject to dependency review).
- Keep the existing FNV-1a reproducibility fingerprint separate and never call it cryptographic.
- Store artifact checksums in a separate checksum manifest; avoid recursive self-hashing.
- Replay compatibility reports `exact`, `compatible` or `incompatible`.
- Require bitwise replay only within the explicitly supported deterministic toolchain envelope; cross-toolchain numerical compatibility uses a declared tolerance policy.
- Reject corrupt/truncated artifacts, unsupported required schema versions and incompatible manifests explicitly.

## D-0.6-06 — CI and resource campaign split

Run small deterministic CI-10–CI-16 smoke campaigns on every relevant push/PR. Use scheduled/manual campaigns for broad scaling ranges. Both use the same C++ runner, schemas, metrics and artifact formats.

Initial engineering targets are approximately five minutes per ordinary campaign job, a ten-minute hard timeout and a provisional one-gigabyte synthetic-job memory ceiling. These are provisional operational guardrails and must be measured against the first runner implementation before becoming blocking performance acceptance thresholds.

CI uses small fixtures and limited fact scales (initially 10, 100 and 1,000 where applicable). Scheduled/manual campaigns may extend to 10,000+ facts, deeper paths/revision chains, broader SOE D/C sweeps and repeated runs. Independent conditions/campaigns should remain separately inspectable; do not hide them in an opaque matrix.

## D-0.6-07 — Programmatic generation and readable fixtures

Use both deterministic C++17 programmatic generators and hand-authored JSON fixtures conforming to the same world schema. Hand-authored fixtures provide transparent edge cases; exhaustive small worlds validate the oracle; seeded generators provide scalable campaign data. No separate fixture DSL and no Python execution/data-preparation dependency.

## D-0.6-08 — Per-example artifact format

Use append-safe JSON Lines for predictions, evaluations and resource measurements, with JSON run/config/dataset manifests and aggregate metric summaries. Keep runtime and evaluator streams physically separate. Sequential ordering within a run is the initial determinism policy; independent CI jobs may run concurrently. Interrupted runs preserve completed records and must never be labelled complete.

## Implementation sequencing

The decisions above resolve the design-review blockers. Begin WP-09 with a small embedded C++17 runner and a hand-authored tiny fixture. The initial increment establishes strict configuration validation, lifecycle state transitions, injected task/architecture/evaluator interfaces, run metadata, append-safe artifacts and failure/incomplete-run handling. It does not yet implement the WP-10 world model, task generators, evaluator semantics, JSON import/replay or ANA-E1.

## Explicitly deferred

- ANA-E1 sample-size/power calculation and task-performance protocol;
- production-scale resource ceilings beyond initial operational guardrails;
- cross-toolchain bitwise identity;
- semantic projection performance optimisation and larger relation-batch scaling, retained as separate future experiments;
- learning-enabled processing, hierarchical SOE, adaptive depth/pruning/growth, HLG operator parity and external benchmark campaigns.


### WP-09 lifecycle policy clarification

The runner's external bootstrap configuration is a strict version-1 JSON object with exactly the declared fields; unknown, duplicate, missing, malformed and out-of-range values are rejected. The parser is intentionally scoped to the flat runner-config schema; full portable artifact import and schema compatibility remain WP-13.

Interruption is cooperative and observed only between complete examples. The runner records Interrupted, retains completed prediction/evaluation pairs and finalizes the manifest. WP-09 does not support automatic resume: partial run directories are immutable and cannot be silently reopened or truncated. A retry uses a new run ID/output directory and records its relationship to the interrupted attempt in the campaign layer when WP-10+ supplies that orchestration.

Build provenance is captured from the Git revision, compiler ID/version, CMake version, build type and target system/processor. The configuration fingerprint is derived from validated settings using FNV-1a (reproducibility only, not cryptographic integrity); run identity and output path are excluded. Dataset fingerprints remain explicit values from the task/dataset layer. Before starting a run, the runner verifies that the context seed and computed configuration fingerprint match the validated ExperimentConfig, and rejects incomplete build provenance. Resource fields include run wall time, run process-CPU time and process peak resident set size where supported; RSS is the process-lifetime high-water mark, not an isolated per-run peak. Campaigns requiring comparable per-condition RSS must execute each condition in a fresh process. Unsupported measurements are reported as zero and must be interpreted as unavailable, not as zero resource use.
