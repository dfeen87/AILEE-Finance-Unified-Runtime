# Foundational Remediation Phase I — Review Follow-up

## Result

Implemented the bounded corrections for FND-GOV-001 through FND-GOV-005 and
the protective response for FND-EXEC-006, then addressed the confirmed
independent-review findings on the existing PR #130 branch
`fix/foundational-governance-integrity`. No changes were made to `main`.

The implementation preserves advisory results while requiring explicit
governance authorization for routing. It does **not** claim a daily drawdown
protection guarantee: the non-mock daemon is disabled, and the Alpaca adapter
blocks non-mock submissions when a positive drawdown threshold requests
protection the adapter cannot establish.

## Finding-by-finding results

### FND-GOV-001 — Explicit authorization

**Original behavior reproduced.** On the baseline commit, a Python unified
runtime call with no authorization input returned `execution_permitted=True`.
A C++ baseline probe likewise returned permission with a missing meta-state.
The baseline `MetaGovernanceState` defaulted to byte value `255` when
default-constructed over `0xFF` storage, because its authorization byte had no
initializer. A valid C++ `Decision` passed to the baseline
`IExecutionProvider::routeDecision` returned a submitted order without any
governance binding. These probes used the isolated baseline worktree at the
commit above; the route probe used a local stub provider and made no network
request.

**Correction.** Python defaults `meta_execution_ready` to false and rejects
malformed non-boolean values. C++ state/advisory defaults deny, the
meta-governance state is initialized to zero, and permission requires a
present state whose `execution_ready` is exactly `1`. Advisory evaluation
remains available when authorization is absent. `Decision.execution_authorized`
defaults to false and is populated only from explicitly evaluated governance
state. The standard provider router requires the exact value `1`; REST output
reports the authorization bit.

**Regression coverage.** Python tests cover omitted and malformed authorization
and preserve advisory results. Native tests cover absent and malformed state,
a default-constructed state over prefilled storage, decision-cycle binding,
stale/replayed evidence, concurrent reuse, and fresh-cycle recovery. The
installed SDK consumer and REST lifecycle tests verify that ungoverned
advisories remain unauthorized.

**Compatibility.** Python callers must pass an explicit boolean for every
cycle. C++ callers must bind a fresh `MetaGovernanceState` before each engine
decision, including its nonzero `authorization_cycle_id`, and pass it by value
to `makeDecision`; manually constructed `Decision` objects and status-only
routes are no longer permissive. The authorization byte reuses a reserved
byte, so the structure size/layout matched the baseline in the local GNU 13.3
x86_64 comparison (`sizeof(Decision) == 424`, `timestamp_ns` offset `24`);
this is not a cross-platform ABI guarantee. The routing behavior is breaking
and requires release/version review.

**Remaining boundary.** The engine no longer retains a raw governance-state
pointer. A value snapshot is evaluated under the same engine mutex as its
decision; a cycle identifier must match the next runtime evaluation, and
replayed/stale state fails closed. This binds authority to one engine
evaluation cycle, not to a cryptographic identity or authenticated evidence
producer. Callers remain responsible for computing current governance evidence
and supplying it only to its intended decision. The lower-level
`evaluate_unified_runtime` remains a direct API: callers must serialize access
to its mutable state and must not mutate supplied evidence during evaluation.
`Decision` is a public in-process value type, not a cryptographic capability
against code that can construct or alter it.
Replay detection also uses the persisted runtime cycle sequence when optional
metrics are unbound; otherwise a repeated synchronized tick could be accepted
because a temporary metrics object restarts at zero.

### FND-GOV-002 — Immutable governance context

**Original behavior reproduced.** On baseline, mutating a nested list through
`FinanceKernelContext.metadata` changed the context's own metadata.

**Correction.** Context metadata is deep-copied on input and when returned,
stored in a name-mangled slot, and cannot be replaced through normal attribute
assignment. The class uses slots rather than an exposed instance dictionary.
`kill_switch` and `hardware_fault`, when present, must be actual booleans.
Serialization and `with_updates()` continue to produce independent contexts.

**Regression coverage.** Tests mutate retained constructor input and nested
objects returned by the property, validate malformed safety-control and
metadata types, preserve update/serialization behavior, and concurrently read,
mutate detached copies, and spawn updated contexts.

**Compatibility.** Code that previously mutated `context.metadata` to update
the live context must instead create a new context with `with_updates()`.
Python object privacy is an API boundary, not protection from deliberate
reflection or `object.__setattr__` by hostile in-process code.

### FND-GOV-003 — Cross-language anomaly consistency

**Original behavior reproduced.** For severity `0.5`, baseline Python applied
a 50% penalty (confidence `0.5`) while baseline C++ applied a 0.5-point
penalty (confidence `0.995`).

**Correction.** Both implementations now use the documented `[0, 100]`
severity unit, divide by 100 for normalization, and escalate above 80.
Python input validation rejects non-finite, negative, and above-100 values
before evaluation.

**Regression coverage.** Python and native tests check `0.5`, `0.9`, `1.0`,
`80.0`, and `80.1`, including both normalized outputs and escalation/
permission behavior.

**Compatibility.** Producers that used `0.9` to represent 90% must now send
`90.0`; `0.9` means 0.9 points. This changes behavior for existing Python
integrations and should be treated as a migration requirement.

### FND-GOV-004 — Evidence validation

**Original behavior reproduced.** Baseline SELL consensus accepted a feed
confidence of `2.0` and returned a positive consensus score (`1.0`).

**Correction.** SELL consensus now neutralizes the result to `0.0` as soon as
a finite confidence is outside the documented `[0, 1]` range. Malformed types
and non-finite values remain non-contributing; valid arithmetic is unchanged.

**Regression coverage.** Tests cover negative and above-one values, strings,
`None`, booleans, NaN/infinities, the exact 0 and 1 boundaries, and extreme
valid finite inputs.

**Compatibility.** Out-of-range values that were previously accepted and
clamped no longer contribute; callers must correct their confidence scale.

### FND-GOV-005 — Audit failure visibility

**Original behavior reproduced.** On baseline, using a directory as the audit
log path caused persistence to fail silently while a SELL decision was still
returned; no failure status was exposed.

**Correction.** `SellGovernanceDecision` now exposes `audit_status`
(`not_attempted`, `persisted`, or `failed`) and `audit_error`. Expected
filesystem/serialization failures are reported on the decision instead of
being discarded. SELL output remains advisory and
`execution_authorized` is always false, including when audit persistence
fails. The persisted audit-record shape is unchanged.

**Regression coverage.** Tests force a deterministic `IsADirectoryError`,
verify the advisory amount remains available, verify the failure status/error
and false authorization, and assert that a successfully persisted audit record
does not acquire the new response-only fields.

**Compatibility.** `to_dict()` now includes the audit status/error and an
explicit false authorization field. Existing on-disk records retain their
previous shape. Unexpected exceptions outside the explicitly handled
filesystem/serialization classes still propagate visibly rather than being
silently treated as success.

### FND-EXEC-006 — Drawdown control integrity

**Original behavior reproduced.** Baseline `max_daily_drawdown` was validated
but not enforced in the Alpaca adapter. The standalone runner derived a peak
equity from in-process state, with no durable session baseline or restart
reconciliation. No real broker was contacted.

**Correction.** A positive `max_daily_drawdown` now blocks non-mock Alpaca
submissions and makes `canSubmit()` false. Zero is accepted only as an
explicit opt-out from that adapter guard; it is not represented as a
protection guarantee. The standalone volume daemon refuses non-mock
auto-execution because its existing peak-equity calculation cannot establish a
reliable daily control. Mock behavior remains available.

**Regression coverage.** Local HTTP/TLS tests verify that positive thresholds
block before a network request, registry-created non-mock configurations fail
closed, and the daemon rejects startup before account/order requests. Existing
tests preserve separate risk-reduction operations. All test servers and
responses were synthetic and loopback-only.

**Required contract before enforcement can be added.** A future authoritative
control must define: (1) account identity and trading-session calendar,
timezone, and boundary; (2) a timestamped authoritative equity source and
maximum accepted age; (3) an atomically durable baseline keyed to account and
session; (4) restart reconciliation against broker orders, fills, and
positions; and (5) fail-closed behavior for missing, stale, inconsistent, or
corrupt state, with a latched lockout that clears only at a verified session
reset or explicit audited operator reset. None of these semantics are
implemented here because the current adapter does not provide the necessary
authoritative evidence.

**Compatibility and limitation.** Existing non-mock adapter users with the
default positive threshold will now be blocked; setting it to zero is an
explicit acknowledgement that the adapter supplies no drawdown protection.
The standalone daemon blocks all non-mock auto-execution. No live brokerage
connectivity or financial transaction was used or added.

## Independent-review follow-up

### REV-GOV-001 — Decision-scoped authorization and concurrency

The original ThreadSanitizer probe races `set_meta_governance_state()` against
`makeDecision()` at reviewed commit
`d0d5fe87179214b78698d0c0983d9348348478e4`. TSAN reported a read in
`extensions/aille_unified_runtime.cpp:214` concurrent with a pointer write in
`aille.hpp:832`.

The engine no longer retains or mutates a shared governance-state pointer.
Callers pass an owned `MetaGovernanceState` value to `makeDecision`; one engine
mutex covers advisory evaluation, governance-cycle verification, and decision
evaluation. A nonzero cycle ID must match the next runtime cycle. Sequential
reuse, replay and stale cycle IDs do not authorize a later decision, and
concurrent calls sharing the same cycle cannot both consume it. This is cycle
freshness, not authenticated provenance: callers must compute current facts
and supply the evidence only to the intended decision. `nextGovernanceCycleId`
is a snapshot hint, not a reservation; if another evaluation advances first,
the evidence is rejected. Direct callers of `evaluate_unified_runtime` remain
responsible for synchronizing its mutable state and evidence.

### REV-EXEC-002 — Revoking authorization at safety boundaries

Enclave, HAL and observability safety paths clear the authorization bit when
producing a fallback, rejected or otherwise non-valid decision. The standard
provider router also rejects `fallback_used`, including the malformed
combination of a valid status and a fallback flag. Regression cases assert
status and authorization independently for applicable safety transformations;
provider tests separately assert that authorized fallback-flagged decisions
are not submitted.

### REV-GOV-003 — Native/Python SELL confidence parity

The native fallback now neutralizes any non-finite or out-of-range confidence
before aggregation and uses the Python contract's single-feed 70% weighting.
Native and Python tests cover negative, above-one, extreme finite, NaN,
infinity, exact-zero, exact-one, single-feed and multi-feed cases. The native
extreme-intermediate test now expects neutral consensus because its prior
expectation depended on invalid confidence contributing.

### REV-AUDIT-004 — Authorization serialization and legacy compatibility

New native audit records use schema 2; the authorization bit is included in
the canonical hash, CSV, and generated report. Existing schema-0 records keep
their prior canonical representation and hashes; their authorization remains
`unknown`, not false or true. A legacy CSV is left intact and a separate
`.v2.csv` is rebuilt from the verified journal. Recovery tests cover a known
legacy digest, mixed old/new records, authorization hashing, export, and
reporting.

REST responses and the unified-server JSON serializer expose the explicit
field. The REST endpoint does not accept caller-asserted governance authority
and remains advisory-only. Maintained README, plugin, REST, metrics and C++
example guidance now requires both `DECISION_VALID` and
`execution_authorized == 1`; fallback output is never described as executable.

### REV-EXEC-005 — Direct provider submission and drawdown

`submitOrder(OrderRequest)` remains a low-level transport method without a
Decision or governance evidence. Direct callers own authorization and
provider-specific risk checks; it is not represented as governed execution.
`routeDecision()` is the convenience path that enforces the decision veto.
The existing drawdown opt-out remains explicit: zero does not provide
protection, and positive unsupported protection blocks non-mock submissions.
No execution architecture or live connectivity was added.

## Modified files

- **Runtime and audit:** `aille.hpp`, `aille_audit.cpp`,
  `extensions/aille_unified_runtime.cpp`,
  `extensions/aille_meta_governance.hpp`,
  `extensions/aille_meta_governance.cpp`,
  `extensions/aille_enclave.hpp`, `extensions/aille_hal.hpp`,
  `extensions/aille_observability.hpp`.
- **Interfaces and maintained guidance:** `ailee_plugins/IExecutionProvider.hpp`,
  `README.md`, `docs/api/REST_API.md`, `docs/api/plugin_guide.md`,
  `docs/metrics/metrics_extension.md`,
  `docs/releases/execution-integrity-hardening.md`,
  `docs/analysis/validation/FOUNDATIONAL_REMEDIATION_PHASE_I.md`,
  `examples/example.cpp`, `examples/metrics_integration.cpp`,
  `examples/unified_server.cpp`.
- **Regression coverage:** `CMakeLists.txt`,
  `src/ailee_finance_governor.cpp`,
  `tests/alpaca_integrity_driver.cpp`,
  `tests/test_alpaca_integrity.py`,
  `tests/test_ailee_finance_sell_governance.py`,
  `tests/trust_boundary_hardening.cpp`, `tests/unit_tests.cpp`.

## Verification

Environment: Ubuntu 24.04 container, Python 3.12.3, GCC 13.3.0, CMake 4.5.1
from `/tmp/ailee-phase1-venv`. Brokerage-facing checks used local synthetic
servers only; no live credentials, accounts or transactions were used.

| Check | Command | Result |
|---|---|---|
| Full Python suite | `PYTHONPATH=. /tmp/ailee-phase1-venv/bin/python -m pytest -q -p no:cacheprovider tests/` | **1012 passed** |
| Full optimized Python suite | `PYTHONPATH=. /tmp/ailee-phase1-venv/bin/python -O -m pytest -q -p no:cacheprovider tests/` | **1012 passed**; pytest emitted its expected warning that ordinary test `assert` statements are disabled under `-O`. |
| Synthetic Alpaca authorization/integrity | `PYTHONPATH=. /tmp/ailee-phase1-venv/bin/python -m pytest -q -p no:cacheprovider tests/test_alpaca_authorization.py tests/test_alpaca_integrity.py` | **160 passed** |
| Complete C++ regression harness | `make test_suite CXXFLAGS='-std=c++20 -Wall -Wextra -Wpedantic -O3' && ./test_suite` | **197 passed, 0 failed** |
| Release trust-boundary and synchronization tests | `PATH=/tmp/ailee-phase1-venv/bin:$PATH cmake -S . -B /tmp/ailee-phase1-review-remediation -DCMAKE_BUILD_TYPE=Release -DAILLE_BUILD_TESTS=ON && PATH=/tmp/ailee-phase1-venv/bin:$PATH cmake --build /tmp/ailee-phase1-review-remediation --parallel 2 && PATH=/tmp/ailee-phase1-venv/bin:$PATH ctest --test-dir /tmp/ailee-phase1-review-remediation --output-on-failure` | **15/15 passed**, including cycle reuse, concurrency, replay, audit migration and recovery |
| Baseline TSAN reproduction | Detached worktree at reviewed commit `d0d5fe8`; one thread rebound between two stable meta-state objects while another repeatedly called `makeDecision` (100,000 iterations each), built with `-fsanitize=thread -O1 -g` | **Reproduced data race**: read of shared pointer in `extensions/aille_unified_runtime.cpp:214` versus write in `aille.hpp:832` |
| Corrected TSAN concurrency regression | Corrected CMake tree built with `-fsanitize=thread -O1 -g`; `TSAN_OPTIONS=halt_on_error=1 /tmp/ailee-corrected-tsan/trust_boundary_hardening concurrent_governance` | **Passed**, no TSAN report |
| Installed/relocated SDK consumers | `PATH=/tmp/ailee-phase1-venv/bin:$PATH ./scripts/verify_cmake_consumer.sh` | Debug and Release consumers passed |
| REST lifecycle | `make rest_api_server rest_lifecycle_test`, native lifecycle executable, then `scripts/verify_rest_lifecycle.py` normally and with `-O` | Native HTTP/readiness/restart/bind-collision and Python normal/optimized lifecycle checks passed |
| Deterministic simulation | `PYTHONPATH=. /tmp/ailee-phase1-venv/bin/python simulations/aille_simulation.py` | Completed with synthetic data; output is **not** evidence of financial performance or drawdown protection |
| Updated C++ examples | `g++ -std=c++20 -Wall -Wextra -Wpedantic -I. -Iextensions -fsyntax-only examples/example.cpp examples/metrics_integration.cpp` | Passed |
| Patch whitespace | `git diff --check` | Passed |

The C++ builds emitted the existing ABI note for a 64-byte-aligned by-value
parameter and pre-existing misleading-indentation warnings in
`broker_json.hpp`; no unrelated warning cleanup was included. `examples/unified_server.cpp`
could not be syntax-checked because the repository does not contain its
`httplib.h` dependency. The REST API itself was built and its lifecycle tests
passed. No cross-platform build or filesystem power-loss certification is
claimed.

## Remaining limitations and disposition

- Cycle IDs reject accidental stale and replayed authorization but do not
  authenticate evidence producers or bind financial facts cryptographically.
  Direct lower-level evaluator callers must serialize state access and provide
  intended current evidence.
- The context's immutability contract protects normal API use, not hostile
  reflection inside the same Python process.
- SELL audit status is response-visible; this change does not add a stronger
  crash/power-loss durability guarantee than the existing append-and-close
  behavior.
- Daily drawdown enforcement remains unavailable. The adapter's zero-threshold
  opt-out and the daemon's non-mock block must not be described as equivalent
  controls.
- Verification was local to Linux/GCC and Python 3.12. No cross-platform
  compiler matrix, power-loss test, live account, live order, or external
  broker behavior was exercised.
- No Phase II work, release tagging, merge, or release was performed. The
  existing PR remains the only intended review surface.

Phase I is complete for the requested six findings, subject to the explicit
limitations above. Any future drawdown enforcement requires a separately
reviewed authoritative equity/session contract before implementation.
