# Foundational Remediation Phase I

## Result

Implemented the bounded corrections for FND-GOV-001 through FND-GOV-005 and
the protective response for FND-EXEC-006. The working branch is
`fix/foundational-governance-integrity`, based on `origin/main` at
`88d554e9611c4f01c675dac238730bb7dffa5cc7`. No changes were made to `main`;
this work has not been committed, pushed, or published as a pull request.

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
present state whose `execution_ready` is exactly `1`. `AILLEEngine` consumes
its bound meta-state at the next runtime evaluation, so a previous affirmative
binding is not reused on a later decision. Advisory evaluation remains
available when authorization is absent. `Decision.execution_authorized`
defaults to false, is populated only from the evaluated governance state, and
the standard provider router accepts only the exact value `1`. REST output
reports the authorization bit.

**Regression coverage.** Python tests cover omitted and malformed authorization
and preserve advisory results. Native tests cover absent and malformed state,
a default-constructed state over prefilled storage, one-shot engine binding,
and recovery only after a fresh binding. The installed SDK consumer and REST
lifecycle tests verify that ungoverned advisories remain unauthorized.

**Compatibility.** Python callers must pass an explicit boolean for every
cycle. C++ callers must bind a fresh `MetaGovernanceState` before each engine
decision; manually constructed `Decision` objects and status-only routes are
no longer permissive. The authorization byte reuses a reserved byte, so the
structure size/layout matched the baseline in the local GNU 13.3 x86_64
comparison (`sizeof(Decision) == 424`, `timestamp_ns` offset `24`); this is
not a cross-platform ABI guarantee. The routing behavior is breaking and
requires release/version review.

**Remaining boundary.** The direct C++ evaluator has no timestamp or
generation field with which to determine whether a caller-supplied state is
semantically fresh. The engine's binding is consumed once, but callers of the
lower-level evaluator remain responsible for supplying current evidence.
`AILLEEngine` retains raw advisory/state pointers and its setter/evaluation API
still requires callers to serialize rebinding with decisions; this change does
not claim concurrent pointer-update safety.
`Decision` is a public in-process value type; this flag is a routing contract,
not a cryptographic capability against code that can construct or alter the
value.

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

## Modified files

- **Governance/runtime:** `aille.hpp`,
  `extensions/aille_unified_runtime.cpp`,
  `extensions/aille_unified_runtime.hpp`,
  `extensions/aille_meta_governance.hpp`,
  `extensions/aille_rest_api.hpp`,
  `ailee_plugins/IExecutionProvider.hpp`,
  `core/finance_kernel/kernel_context.py`,
  `core/finance_kernel/unified_runtime.py`.
- **SELL evidence/audit:** `ailee_finance/domains/finance/sell_governance.py`,
  `ailee_finance/domains/finance/ailee_finance_domain.py`.
- **Drawdown gates:** `ailee_plugins/plugins/execution/alpaca/AlpacaExecution.cpp`,
  `ailee_plugins/plugins/execution/alpaca/AlpacaExecution.hpp`,
  `examples/volume_auto_trader.cpp`.
- **Examples and migration documentation:** `examples/unified_runtime_demo.cpp`,
  `README.md`, `docs/integrations/trading-platforms.md`,
  `docs/releases/execution-integrity-hardening.md`.
- **Regression tests/consumer checks:** `scripts/verify_cmake_consumer.sh`,
  `tests/alpaca_authorization_driver.cpp`,
  `tests/alpaca_integrity_driver.cpp`,
  `tests/alpaca_transport_driver.cpp`,
  `tests/rest_lifecycle.cpp`,
  `tests/test_ailee_finance_sell_governance.py`,
  `tests/test_alpaca_authorization.py`,
  `tests/test_alpaca_integrity.py`,
  `tests/test_finance_kernel_context.py`,
  `tests/test_finance_kernel_unified.py`,
  `tests/test_governance_execution_integrity.py`,
  `tests/test_trust_boundary_hardening.py`,
  `tests/trust_boundary_hardening.cpp`,
  `tests/unit_tests.cpp`.

## Verification

Environment: Ubuntu 24.04 container, Python 3.12.3, GCC 13.3.0, CMake 4.5.1
from `/tmp/ailee-phase1-venv`. Brokerage-facing checks used local synthetic
servers only.

| Check | Command | Result |
|---|---|---|
| Full Python suite | `PYTHONPATH=. /tmp/ailee-phase1-venv/bin/python -m pytest -q -p no:cacheprovider tests/` | **1009 passed** |
| Full optimized Python suite | `PYTHONPATH=. /tmp/ailee-phase1-venv/bin/python -O -m pytest -q -p no:cacheprovider tests/` | **1009 passed**; pytest emitted its expected warning that ordinary test `assert` statements are disabled under `-O`. A focused subprocess regression uses explicit runtime checks under optimized Python. |
| Final focused Python governance regressions | `PYTHONPATH=. /tmp/ailee-phase1-venv/bin/python -m pytest -q -p no:cacheprovider tests/test_finance_kernel_context.py tests/test_finance_kernel_unified.py tests/test_ailee_finance_sell_governance.py` | **141 passed** after the concurrent context-update regression was finalized |
| Alpaca authorization/integrity | `PYTHONPATH=. /tmp/ailee-phase1-venv/bin/python -m pytest -q -p no:cacheprovider tests/test_alpaca_authorization.py tests/test_alpaca_integrity.py` | **159 passed** |
| C++ regression harness | `make test_suite && ./test_suite` | **197 passed, 0 failed** |
| Native Release trust-boundary/synchronization tests | `PATH=/tmp/ailee-phase1-venv/bin:$PATH cmake -S . -B /tmp/ailee-phase1-trust -DCMAKE_BUILD_TYPE=Release -DAILLE_BUILD_TESTS=ON && PATH=/tmp/ailee-phase1-venv/bin:$PATH cmake --build /tmp/ailee-phase1-trust --parallel 2 && PATH=/tmp/ailee-phase1-venv/bin:$PATH ctest --test-dir /tmp/ailee-phase1-trust --output-on-failure` | **14/14 passed** |
| Installed/relocated SDK consumers | `PATH=/tmp/ailee-phase1-venv/bin:$PATH ./scripts/verify_cmake_consumer.sh` | Debug and Release consumers passed |
| REST lifecycle | `PATH=/tmp/ailee-phase1-venv/bin:$PATH make -j2 rest_api_server rest_lifecycle_test && timeout 60 ./rest_lifecycle_test && /tmp/ailee-phase1-venv/bin/python scripts/verify_rest_lifecycle.py && /tmp/ailee-phase1-venv/bin/python -O scripts/verify_rest_lifecycle.py` | Native readiness and all lifecycle cases passed; Python lifecycle passed normally and optimized |
| Deterministic simulation | `PYTHONPATH=. /tmp/ailee-phase1-venv/bin/python simulations/aille_simulation.py` | Completed; output is synthetic and is **not** evidence of financial performance or drawdown protection |
| Modified C++ demo translation unit | `g++ -std=c++20 -Wall -Wextra -Wpedantic -I. -Iextensions -fsyntax-only examples/unified_runtime_demo.cpp` | Passed |
| Patch whitespace | `git diff --check` | Passed |

`cmake` was installed only in the isolated validation environment, so initial
commands without that environment on `PATH` stopped with `cmake: not found`;
reruns with the environment's `PATH` passed. The optional Makefile target
`make unified_runtime_demo` did not build in this environment: its command
omits WebSocket++ include flags, and supplying those flags then exposed
C++20-incompatible constructors in the vendored WebSocket++ headers. This
existing target/dependency issue was not changed; the modified translation
unit passed its direct syntax check. The C++ builds also emitted existing
misleading-indentation warnings in `broker_json.hpp`; no unrelated warning
cleanup was included.

## Remaining limitations and disposition

- This work does not establish semantic freshness for a state repeatedly
  supplied directly to the lower-level C++ evaluator.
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
- No Phase II work, release tagging, commit, push, merge, or pull request was
  performed.

Phase I is complete for the requested six findings, subject to the explicit
limitations above. Any future drawdown enforcement requires a separately
reviewed authoritative equity/session contract before implementation.
