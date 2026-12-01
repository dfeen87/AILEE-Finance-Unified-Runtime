# Broker execution integrity hardening

This change strengthens the existing Alpaca endpoint/mode/consent boundary. It
uses synthetic loopback servers only; no live account or order was exercised.

## Directional submission contract and migration

Non-mock `submitOrder` requires all of the following:

- A finite positive quantity and an explicit finite positive `limit_price`.
  Quantity-based market orders are rejected: a reference quote cannot enforce a
  hard fill-price ceiling. The adapter does not silently change order type.
- A validated uppercase symbol, BUY side, and a caller-supplied
  `client_ref` of at most 48 safe identifier characters. Fractional quantities
  are preserved instead of truncating to an integer. Non-mock directional SELL
  is rejected until verified holdings can establish that it reduces exposure;
  a SELL limit price only supplies a minimum sale price and cannot cap short
  exposure. Explicit broker-directed close requests remain separate.
- A finite positive configured dollar cap and a notional quantity × limit
  within that cap. A symbol with any durable reserved order remains blocked for
  new identities pending external position/fill reconciliation.
- An explicit `AlpacaConfig.intent_journal_path`, or `ALPACA_INTENT_JOURNAL` when
  using environment configuration. The store must be a regular private file
  owned by the current user, with one exclusive writer. On POSIX, symlinked,
  multiply linked, group/world-accessible, and locked stores are rejected.

The daemon explicitly chooses BUY LIMIT orders at its supplied current price,
clamps allocation to the configured maximum, and provides a unique client ID.
Generic `routeDecision` only routes a valid finite nonzero decision with
`Decision.execution_authorized == true`; valid advisory status alone is not
permission. Fallback, zero direction, absent authorization, and malformed
evidence do not authorize execution. Provider overrides must preserve this
veto. Its default market request remains simulation-only with this adapter;
non-mock callers must construct an explicitly bounded order instead.

This is a behavioral migration for C++ integrations: obtain the next cycle
identifier with `AILLEEngine::nextGovernanceCycleId()`, evaluate the existing
authoritative governance inputs for that cycle, and pass the resulting
`MetaGovernanceState` by value to `makeDecision`. Authorization is accepted
only when its nonzero `authorization_cycle_id` matches that exact evaluation
cycle. The engine serializes decision evaluations; reusing or replaying a
cycle-bound state cannot authorize a later cycle. Cycle matching prevents
accidental stale reuse, but does not authenticate the evidence producer or
prove that a caller supplied current external facts. The caller must not
mutate evidence during a lower-level direct call to
`evaluate_unified_runtime`.

Manually-created `Decision` values default to unauthorized; integrations that
previously treated `DECISION_VALID` as permission must add an authoritative
governance check. The decision structure reuses a formerly reserved byte, but
the routing contract change requires a breaking-release review.

Python unified-runtime inputs likewise default `meta_execution_ready` to
false; integrations must explicitly supply a boolean authorization for each
cycle. Anomaly severity is consistently measured on the documented `[0, 100]`
scale. Producers that encoded a fraction such as `0.9` to mean 90% must migrate
to `90.0`; `0.9` now means 0.9 points. SELL feed confidence is constrained to
`[0, 1]`; out-of-range values now neutralize consensus instead of being
silently clamped.

The Alpaca adapter cannot verify a daily equity baseline, freshness, session
boundary, or restart recovery. Its positive `max_daily_drawdown` setting
therefore blocks non-mock directional submissions; setting it to zero is an
explicit opt-out, not a protection guarantee. The standalone volume daemon
rejects all non-mock auto-execution until durable daily baseline and lockout
semantics are implemented. Mock simulations remain available.

`IExecutionProvider::routeDecision` applies the Decision status and explicit
authorization veto. Its low-level `submitOrder(OrderRequest)` method has no
Decision or governance evidence and is caller-managed transport; direct callers
must enforce authorization and provider-specific risk checks themselves. The
REST and unified-server JSON representations expose `execution_authorized`.
Native audit schema 2 hashes and exports the authorization value. Historical
schema-0 records remain verifiable with their original canonical representation
and report authorization as `unknown`, never as authorized. When a legacy CSV
is present, it is retained and the verified journal is exported to a separate
`.v2.csv` file with explicit schema and authorization columns.

## Durable identity and unknown outcomes

Before any HTTP submission, the adapter appends and fsyncs a reservation that
binds client identity to the canonical request, destination, and account-key
identity. Journal creation also syncs the parent directory on POSIX. The file
is exclusively locked for the lifetime of the adapter; OS locks are released
on process exit. A finite storage limit fails closed rather than discarding old
identities. A chained SHA-256 checksum detects accidental corruption or partial
records; it is not authentication against an attacker who can rewrite the file.

A successful HTTP 200/201 response must contain a nonempty top-level string ID
in a complete valid JSON object. Duplicate keys, malformed JSON, nested IDs,
missing IDs, and explicitly rejected/unsupported statuses never become success.
If status is supplied, supported accepted/new/pending-new/partially-filled/filled
states are recognized. Acknowledged IDs are persisted before being returned.
The same request and client ID return the saved ID without another request,
including after restart. A changed payload using the same ID is denied.

Transport failures, server errors, malformed acknowledgments, or failed
acknowledgment persistence leave the reservation in place and lock submission.
A pending reservation found at startup also locks submission. There is no blind
retry or fabricated `SUBMITTED_SUCCESS`. A fresh client ID cannot bypass a
reserved symbol. The adapter does not automatically free reservations following
cancel or flatten acknowledgments: neither proves a settled position.

There is deliberately no automatic reconciliation or journal-reset API. An
external trusted operator/service must reconcile broker orders, fills, and
positions before authorizing another execution session. Deleting/replacing a
journal without that reconciliation defeats replay protection and is unsupported.
Separate journal paths or independent accounts do not provide a global portfolio
limit; they require an external shared account/position authority.

## Truthful adapter state and validation

A broker ID establishes submission acknowledgment, not a filled position.
Direct adapter acknowledgments do not establish fills or current holdings.
The standalone daemon's non-mock auto-execution path is currently disabled;
its in-process peak-equity check is not a daily or restart-safe control. Mock
fills retain their explicit simulator behavior.

Malformed runtime market/advisory evidence, unknown initial/current equity,
invalid CLI numbers, and invalid risk configuration cannot use a fabricated
healthy baseline to continue execution. Account equity is parsed as a complete
finite non-negative scalar with full-input checking. IDs and symbols cannot
inject JSON fields or HTTP path segments. Connection/read/write timeouts are
bounded. Existing destination, TLS verification, live-consent, and redirect
rejection controls remain in force.

## Verification

`tests/test_alpaca_integrity.py` adds adversarial loopback tests for acknowledgment
shape and status, durable cached replay/unknown outcomes, changed payloads,
private exclusive stores/corruption/symlinks, numeric and notional limits,
serialization, account evidence, explicit generic-routing authorization, and
the non-mock drawdown gate. Existing TLS/authorization test requests now supply a bounded
limit, stable client identity, and isolated journal; their exact request-body
assertion requires those fields.

The new journal's POSIX persistence and locking behavior is tested locally on
macOS. Windows directional submission fails closed because equivalent private-store
ownership/ACL guarantees are not yet verified; mock execution remains available.
No cross-platform durability, filesystem/power-loss certification, actual broker
settlement, price slippage, fees, live trading, or external reconciliation result
is inferred from these software tests.

Actual local evidence (Python 3.12, AppleClang, macOS ARM64):

| Check | Result |
| --- | --- |
| Original HEAD loopback acknowledgment probes | `{}` and a spaced real ID returned fabricated `SUBMITTED_SUCCESS`; an explicitly rejected status returned its ID. |
| Integrity + existing TLS + existing endpoint/consent suites | **189 passed**. |
| New integrity suite alone | **42 passed**. |
| Same 42 cases using the actual driver compiled with ASan/UBSan | **42 passed**, no diagnostics; leak detection disabled on macOS. |
| Relevant `git diff --check` | Passed. |

Sanitizer invocation replaces only the test fixture's executable with the
sanitized build; requests, production sources, and expectations are identical.
