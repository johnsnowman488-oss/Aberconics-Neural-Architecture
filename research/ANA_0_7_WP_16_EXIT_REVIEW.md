# ANA-0.7 WP-16 Exit Review

**Protocol:** `ANA-07-WP16-ENG-01 v1.0`  
**Implementation branch/PR:** `ana-0.7/wp-18a-core-experience-contract` / PR #13  
**Reviewed implementation:** `874a6342e1326cde1ba2b9bdb4ed13fc98247559`  
**Validation:** C++17 release build and complete CTest, 30/30 passed; CI run [47374613887](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47374613887), artifact [15861387365](https://github.com/johnsnowman488-oss/Aberconics-Neural-Architecture/actions/runs/47374613887/artifacts/15861387365).  
**Review disposition:** WP-16 engineering exit accepted with the explicit bounded limitations below. This is not a claim of complete operational hardening or performance superiority.

## 1. Decision

WP-16 is **CLOSED — ENGINEERING EXIT ACCEPTED WITH RECORDED LIMITATIONS**.

The implementation satisfies the core WP-16 contract for exact SOE snapshots, immutable trace/event payloads, bounded historical reference retrieval, deterministic receipts/manifests, access-class filtering, tombstones and safe explicit garbage collection. The optional orchestrator capture hook and split-aware registry path are present. The complete C++17 build and 30-test suite passed on the reviewed validation head.

The exit decision accepts the three remaining boundaries as explicit scope limitations rather than silently claiming capabilities that do not exist. They do not block entry to WP-17 because WP-17 consumes the stable reference and access-class contracts, not unimplemented multi-writer recovery or allocator-exact profiling.

## 2. Exit-gate disposition

### 2.1 Memory measurement — accepted limitation

- Operation-local working-set values remain estimates.
- `process_peak_resident_bytes` is an OS process-lifetime high-water observation sampled at operation completion.
- It is **not** an operation-specific peak and must never be reported as one.
- No per-operation peak RSS claim, memory-efficiency claim or performance superiority claim is authorised by WP-16.
- If operation-local peak memory becomes a requirement, it must be addressed by a separately versioned measurement protocol and instrumented implementation; this exit review does not invent a numeric threshold.

### 2.2 Access-class trust boundary — accepted responsibility boundary

- The host/harness is responsible for validating each task against its source world and trusted `DatasetManifest` before assigning the storage access class.
- `HistoryAccessPolicyRegistry` enforces the supplied class and role/kind policy. It is not caller authentication, dataset attestation or an independent split-membership oracle.
- The library does not infer split membership from learner-visible task/evidence fields.
- An unvalidated or untrusted class assignment is a host integration failure, not a capability supplied by the registry. Consumers must preserve this responsibility in their API and deployment documentation.

### 2.3 Journal concurrency — accepted single-writer boundary

- Journal appends use OS locking and an expected-size fence. A stale writer is rejected and must reopen/replay before retrying.
- The supported contract remains a serialized single-writer append stream with fail-closed stale-writer rejection.
- Multi-writer merge, concurrent branch reconciliation, fork creation and fork/recovery semantics are **not implemented** and are not implied by the lock.
- A fork requires a separately identified stream and an explicit future protocol. No automatic merge or recovery is authorised.
- This limitation is acceptable for the present WP-16 engineering stage; it must remain visible anywhere the journal's concurrency model is described.

## 3. Retention and scope boundaries

- Retention is explicit tombstone plus safe garbage collection. No automatic horizon, quota, score-weighted eviction or production retention schedule is activated.
- The in-memory ordered index scales with retained references even though retrieval scans are bounded by request windows and budgets.
- Capture identities, provenance and access class remain explicit trusted caller inputs.
- WP-16 does not provide a generic experience vault, full transcript reconstruction, HLG semantic context, multi-writer database semantics or neural learning.

## 4. Evidence reviewed

- Frozen protocol: [ANA_0_7_WP_16_IMPLEMENTATION_PROTOCOL.md](ANA_0_7_WP_16_IMPLEMENTATION_PROTOCOL.md).
- SOE retrieval contract: [ANA_0_7_WP_16_SOE_HISTORICAL_RETRIEVAL_CONTRACT.md](ANA_0_7_WP_16_SOE_HISTORICAL_RETRIEVAL_CONTRACT.md).
- Branch evidence ledger: [BRANCH_EVIDENCE_LEDGER.md](BRANCH_EVIDENCE_LEDGER.md).
- Validation commit: `874a6342e1326cde1ba2b9bdb4ed13fc98247559`; CI run 47374613887; 30/30 CTest passed.
- Follow-up repository head at review: PR #13 head `3ffd8ae8108a3cb54a3e231b633e9c8f1314930c`. This is the branch head used as the parent for the WP-16 exit/WP-17 continuation; the 30/30 result above is tied to its explicitly named tested commit, not retroactively attributed to later documentation-only commits.

## 5. Exit conditions and downstream authority

WP-16 is closed for the defined ANA-0.7 engineering scope. Its immutable reference, retrieval receipt, access-class and retention contracts are available to WP-17.

WP-17 may now begin under its own frozen implementation protocol. It must not expand WP-16's guarantees or reinterpret the three accepted limitations.

WP-18B remains downstream of WP-17. It may associate opaque WP-16 and WP-17 references but must not duplicate their payloads or override their access/lineage validation.

ANA-0.6 remains the unchanged flat-SOE, semantic-aware, fixed-parameter, learning-disabled baseline. This exit does not enable neural learning, optimiser updates, checkpoint activation, external data, or scientific claim promotion.

**Final disposition:** WP-16 exit gate CLOSED with explicit limitations accepted.