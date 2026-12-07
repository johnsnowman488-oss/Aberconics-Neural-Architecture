# ANA-0.7 WP-18B Implementation Protocol

**Protocol ID:** `ANA-07-WP18B-ENG-01`  
**Version:** 1.0  
**Status:** FROZEN FOR WP-18B ENGINEERING IMPLEMENTATION  
**Evidence class:** IMPLEMENTATION only  
**Base:** WP-17 merged continuation `4a5aa22e23f1b193067f6c173dda35ff1a9c64f8`; PR #15 targets current `main`  
**Dependencies:** accepted WP-18A, WP-16 exit review, WP-17A and WP-17B acceptance records

## 1. Question and scope

Can ANA bind exact WP-16 historical references and WP-17 context/trajectory references to an already durably committed WP-18A encounter, preserve their provenance and separate time coordinates, and record an explicit reference-integrity/retrieval/learning eligibility review without changing the WP-18A event journal or enabling learning?

WP-18B is an integration layer over the accepted WP-18A, WP-16 and WP-17 contracts. It does not redefine any of their payload schemas or selection semantics.

## 2. Authoritative source constraints

- `AGENTS.md`, especially evidence classes, leakage, immutable provenance, branch lineage and claim boundaries.
- `DECISIONS.md`, including D-0018's bounded WP-18A → WP-16 → WP-17 → WP-18B engineering sequence.
- `research/ANA_0_7_WP_18A_CORE_EXPERIENCE_RECORD_CONTRACT.md` and frozen protocol `ANA-07-WP18A-ENG-01 v1.0`.
- `research/ANA_0_7_WP_16_IMPLEMENTATION_PROTOCOL.md` and WP-16 exit review.
- `research/ANA_0_7_WP_17_IMPLEMENTATION_PROTOCOL.md`, WP-17A and WP-17B implementation records.
- Existing `ana::experience::ExperienceLedger`, `ana::history::HistoricalReference`, `ana::hlg::ContextRecord` and `ana::hlg::TrajectoryRecord` APIs.

No source schema is duplicated or mutated. WP-16 references retain their SHA-256 payload digest, access-policy identity and retention class. WP-17 references retain their context/trajectory digest, exact source lineage and explicit decision outcome.

## 3. Reference bundle contract

One immutable `ExperienceReferenceBundle` binds:
- the exact experience ID, stream ID and encounter sequence;
- the exact `EXPERIENCE_COMMITTED` WP-18A event ID and SHA-256 digest;
- zero or more WP-16 `HistoricalReference` records (only SOE snapshots and SOE cycle traces; not recursive experience-event references);
- zero or more WP-17 context and trajectory references, including exact source-world identity, content digest, policy/version, decision and transitive assertion/revision/evidence IDs;
- explicit versioned sequence mappings for every HLG context/trajectory reference.

A WP-16 reference must match the encounter's stream, experience and encounter sequence exactly. An HLG as-of sequence is a separate observation coordinate and must never be compared to the encounter sequence. Each HLG reference therefore requires a named, versioned mapping that binds the experience stream/sequence to the HLG stream/as-of sequence. No mapping means rejection; no implicit clock conversion is allowed.

All references are opaque links, not payload copies. At commit and review time, WP-16 references must resolve by exact immutable identity in the canonical `HistoryIndex`; WP-17 context and trajectory references must match the exact source records supplied from the canonical WP-17 context ledger view. Missing, tombstoned, forged or changed source references fail closed. The bundle must not include evaluator-only ground truth, hidden witnesses, split membership, generator internals or future observations. HLG decisions (ACCEPT, ABSTAIN, NOVEL, AMBIGUOUS, CONFLICT, CAPACITY_EXCEEDED) are preserved exactly; no outcome is silently promoted to ACCEPT.

## 4. Append and review ordering

The WP-18A journal remains the source of truth for encounter lifecycle. WP-18B writes a separately durable, append-only reference journal whose bundle-commit event is cryptographically bound to the exact WP-18A `EXPERIENCE_COMMITTED` event. The separate journal is necessary to avoid changing the accepted WP-18A schema.

Order:
1. WP-18A has durably committed the encounter.
2. Verify the WP-18A journal and locate the exact `EXPERIENCE_COMMITTED` event.
3. Validate and append one immutable WP-16/WP-17 reference bundle.
4. Append one explicit reference eligibility review linked to that bundle.
5. Only then may the caller append the existing WP-18A overall `ELIGIBILITY_REVIEW` event.

A crash between journals leaves a visibly incomplete integration; it must not be treated as eligible or silently repaired by rewriting either journal. The WP-18B journal supports read-only restart verification; automatic append/resume is not introduced.

## 5. Eligibility rules

Reference integrity, retrieval eligibility and learning eligibility remain separate dimensions. Each decision carries a reason and named policy/version. Retrieval eligibility is caller/policy-declared; it is not inferred from the mere presence of references or an HLG ACCEPT. Diagnostic HLG outcomes remain retrievable only if the named policy explicitly permits that use.

**Learning eligibility may not be marked ELIGIBLE in WP-18B.** The current authorisation is engineering-only and does not approve training, optimiser updates, neural parameter mutation, developmental checkpoint activation or scientific claims. A later learning protocol/entry decision is required.

## 6. Bounded acceptance tests

1. Bundle binds to the exact committed WP-18A event, stream, experience and encounter sequence.
2. Wrong, missing, duplicate or altered base event identity/digest is rejected.
3. WP-16 references validate and match exact encounter identity; unsupported/recursive record kinds fail closed.
4. HLG context and trajectory references preserve world/schema/fingerprint, digest, decision, policy and exact transitive lineage.
5. Missing, wrong-version or mismatched HLG sequence mapping fails closed; no cross-clock comparison is performed.
6. HLG ABSTAIN/NOVEL/AMBIGUOUS/CONFLICT/CAPACITY_EXCEEDED outcomes remain unchanged in the committed bundle.
7. Bundle and review are append-only, SHA-256 sealed, ordered, idempotence-safe and read-only verifiable after restart.
8. Duplicate bundle/review identities, dangling references, altered payloads, broken event chains and truncated journals are rejected.
9. Retrieval and learning eligibility are independently recorded; learning ELIGIBLE is rejected.
10. A reference review must precede the WP-18A overall eligibility review for the WP-18B path.
11. Existing WP-18A, WP-16, WP-17 and ANA-0.6 tests remain passing.

## 7. Non-goals and limits

No WP-18A schema rewrite, no history/context payload copying, no retrieval ranking, no new retention/eviction policy, no multi-writer journal merge, no cross-clock conversion, no model training, no optimiser update, no checkpoint activation and no scientific capability claim. The two-journal commit is not a distributed atomic transaction; a partial integration remains incomplete and ineligible. WP-17 context/trajectory records are currently in-memory only, so the WP-18B journal durably preserves their exact references and lineage metadata but does not provide restart-time payload recovery; restart resolution requires deterministic WP-17 re-derivation or a separately authorised persistence layer. This protocol does not approve the proposed experience-preservation/checkpoint policy as a learning protocol.

## 8. Reporting and stop condition

Record exact tested commit, compiler/build, full CTest results, CI run/artifact identifiers and SHA-256, changed files, limitations and documentation audit. Report only `IMPLEMENTATION_PASS`, `PARTIAL`, `INVALID_RUN` or `INCONCLUSIVE`. Stop when the above acceptance tests pass and the exact tested commit/evidence are recorded.
