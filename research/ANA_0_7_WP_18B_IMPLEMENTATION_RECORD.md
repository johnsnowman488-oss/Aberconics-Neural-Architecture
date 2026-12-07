# ANA-0.7 WP-18B Implementation Record

**Protocol:** `ANA-07-WP18B-ENG-01 v1.0`  
**Disposition:** `IMPLEMENTATION_PASS`  
**Tested commit:** `170d5832128703014626b2a3da26fe111fd45bda`  
**Branch:** `ana-0.7/wp-18b-experience-integration`  
**PR:** [#15](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/pull/15)  
**Dependency base:** WP-17 merge commit `4a5aa22e23f1b193067f6c173dda35ff1a9c64f8`

## 1. Implemented scope

WP-18B adds an append-only reference/eligibility integration layer without rewriting the accepted WP-18A lifecycle schema.

- `ana::experience::ExperienceReferenceBundle` binds a WP-18A experience ID, stream, encounter sequence, exact `EXPERIENCE_COMMITTED` event ID and its SHA-256 digest.
- WP-16 SOE snapshot/cycle-trace references are checked against the canonical `HistoryIndex` at commit and review time. Identity, stream, experience, encounter sequence, access-policy ID, retention class and payload SHA-256 are retained. Missing, mismatched and tombstoned references fail closed; recursive WP-18A experience-event references are rejected.
- WP-17 context and trajectory references are matched against the supplied immutable context/trajectory source-record view. References preserve source world/schema/fingerprint, as-of sequence, content digest, decision, derivation policy/version, source revision, HLG source pin and exact assertion/revision/evidence lineage IDs.
- Every HLG reference requires a versioned `EncounterSequenceMapping` from the exact experience stream/encounter sequence to the HLG stream/as-of sequence. No comparison or conversion between those independent clocks is performed.
- HLG outcomes are retained verbatim: `ACCEPT`, `ABSTAIN`, `NOVEL`, `AMBIGUOUS`, `CONFLICT`, and `CAPACITY_EXCEEDED`. The integration layer does not adjudicate or promote them.
- Zero WP-16/WP-17 references remain valid optional absence, consistent with WP-18A. Record integrity, retrieval eligibility and learning eligibility remain separate review axes.
- `ReferenceEligibilityReview` is appended separately. Learning eligibility `ELIGIBLE` is rejected under the current engineering-only authorisation.
- `ExperienceIntegrationLedger` writes a separate SHA-256-sealed, append-only journal. Each event links to the exact WP-18A commit event/digest. POSIX file/directory sync and Windows durable commit are used; unsupported platforms fail closed. A read-only verifier checks canonical JSON, event digest, sequence, previous-event chain, event IDs and bundle/review order.

## 2. Validation evidence

<badge color="success">Final validation passed</badge>

- CI run: [47872409190](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47872409190)
- Tested commit: `170d5832128703014626b2a3da26fe111fd45bda`
- C++17 Release configure: passed
- All-target build: passed
- Complete CTest suite: **33/33 passed**
- WP-18B test: `ANA_WP18B_Experience_Integration` passed
- Existing WP-18A, WP-16, WP-17A and WP-17B regression tests passed in the same run.
- Artifact ID: `16084116529`
- Artifact SHA-256: `5cb10a6c5d050c152f237ea79037b216306ee2561b1773e7c273255a16a90d2d`

The WP-18B test covers exact WP-18A commit binding; WP-16 identity mismatch and tombstone rejection; forged/missing WP-17 source reference rejection; mismatched HLG sequence mapping rejection; all six HLG decision outcomes; optional reference absence; separate eligibility axes; learning-eligible rejection; duplicate bundle/review/event IDs; durable append and read-only verification; altered payload, broken chain and truncated journal rejection.

The final run reports no compiler warnings in `src/ana_experience_integration.cpp` or `tests/experience_integration_tests.cpp`. Existing unrelated misleading-indentation warnings remain at `src/ana_protocol.cpp:485` and `src/ana_checkpoint.cpp:123,131`.

An earlier run (`47871495914`, head `60a5bc4`) failed the new integration test because its fixture omitted the newly added HLG source records. The source-resolution check correctly rejected the incomplete fixture; the fixture was corrected and the final full run above passed. Earlier passes on superseded commits are not used as WP-18B exit evidence.

## 3. Explicit limitations

1. **Separate journals, not an atomic transaction.** The WP-18A core journal remains unchanged. The WP-18B sidecar references the exact core commit by event ID and SHA-256, but the two files are not a distributed atomic commit. A crash between writes leaves an incomplete integration; it must not be treated as reviewed or eligible.
2. **No automatic runner hook.** The caller must append the WP-18B bundle and review before the WP-18A overall eligibility review. This package does not automatically wrap every generic `ExperimentRunner` or every call to `ExperienceLedger::review_eligibility`.
3. **WP-17 payload persistence remains outside scope.** WP-17 context/trajectory records are currently in-memory. WP-18B durably stores exact references, source lineage IDs and content-digest metadata, not copies of context/trajectory payloads. Restart-time payload recovery requires deterministic WP-17 re-derivation or a separately authorised persistence layer.
4. HLG source-record views are trusted host-supplied immutable records; matching is exact, but this is not a cryptographic attestation of the source process. WP-17 FNV-1a content digests remain reproducibility digests, not cryptographic integrity hashes.
5. The WP-18B journal is fresh-create/append only. Existing non-empty journals are read-only verified; automatic restart append/resume, multi-writer merge, fork and recovery are not implemented.
6. Retrieval/learning policy decisions are recorded, not inferred. No split-membership oracle, access-class authentication or automatic policy engine is introduced.
7. No learner projection dereference, retrieval ranking, neural training, optimiser update, parameter mutation, developmental checkpoint activation, external dataset adoption or scientific claim promotion is implemented.

## 4. Exit statement

The bounded WP-18B engineering scope in `ANA-07-WP18B-ENG-01 v1.0` passed its acceptance tests on the exact commit above. This is an engineering implementation result only. It does not close the separate ANA-0.7 learning/checkpoint entry gate and does not authorise a learning-enabled runtime.
