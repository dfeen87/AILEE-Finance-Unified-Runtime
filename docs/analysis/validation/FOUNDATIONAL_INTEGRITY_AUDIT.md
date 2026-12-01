# Foundational Integrity & Developer Independence Audit

- **Repository:** `dfeen87/AILEE-Finance-Unified-Runtime`
- **Audit baseline:** `main` at `88d554e9611c4f01c675dac238730bb7dffa5cc7`
- **Baseline date:** 2026-12-01
**Scope:** Read-only engineering, governance, integration, security, documentation, and verification audit. No production source code was changed. No live brokerage credentials or services were used.

## Executive summary

The repository is a substantial MIT-licensed research and engineering foundation with unusually broad local verification: Python tests in regular and optimized modes, C++ regression tests, native governance tests, a relocated CMake consumer, REST lifecycle checks, and dependency compatibility workflows. The current source commit and latest published release tag `V25.0.2` resolve to the same commit, and both current-main GitHub workflows completed successfully.

That evidence does **not** make every documented control an enforced control. This audit confirmed a small set of material gaps: omitted meta-governance evidence defaults to permission in both runtimes; mutable nested context metadata can change a configured kill switch; Python and C++ interpret low anomaly-severity values differently; the Alpaca `max_daily_drawdown` setting is validated but not enforced; malformed REST request bodies can be accepted; and some audit failures are silently discarded. Public extension packaging, platform support, onboarding, and version identity also need clearer contracts.

**Recommendation:** suitable for local research, deterministic evaluation, and further integration testing; **not yet a fully dependable external integration foundation for governance-sensitive execution**. Keep mathematical evidence, advisory output, and authorization to execute as separate concepts. Correct the fail-closed and evidence-validation gaps before relying on these runtime signals as execution controls. No production changes are made or proposed as part of this audit phase.

## Scope, evidence rules, and baseline

### Evidence rules

- “Confirmed” means reproduced locally or directly established by source and the associated contract.
- “Risk” means a plausible impact whose deployment consequences were not exercised.
- Successful compilation, CI, or a synthetic simulation is not treated as proof of financial correctness, broker safety, profitability, or production readiness.
- The report distinguishes exact-minimum dependency support from resolver-selected dependency support, and distinguishes Python cross-platform checks from native C++ cross-platform checks.
- Source references use repository-relative paths and line numbers at the audited commit.

### Verified repository baseline

| Item | Evidence |
|---|---|
| Branch and commit | `main`, `88d554e9611c4f01c675dac238730bb7dffa5cc7` (`Merge pull request #125 ... cmake-gte-4.4.5`) |
| Latest published release | `V25.0.2`, “Dependency Security & Runtime Maintenance”, published 2026-12-01 12:47:31 UTC; its target commit is the audited `main` commit |
| Previous release | `v25.0.1`, published 2026-11-19 |
| Dependency PRs | PRs #124–#128 are merged. Their combined declared requirements install and pass the current dependency workflow; independent PR success alone was not used as compatibility evidence. |
| Current-main CI | “CI” and “Dependency compatibility endpoints” both completed successfully on the audited commit at 2026-12-01 12:45:56 UTC. [CI run](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/actions/runs/46649393496); [dependency workflow run](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/actions/runs/46649393451). |
| Issue/security inventory | No open issues were returned by the repository query. A GitHub dependency-alert inventory was unavailable to this audit session (API returned 403); this is not evidence that no alerts exist. |
| License | MIT (`LICENSE`; setup metadata also declares MIT). |

The release/source identity is internally unresolved: the published latest tag is `V25.0.2`, while `setup.py`, `CMakeLists.txt`, `release/VERSION`, `update_source.json`, the README badge and current engineering snapshot, and the changelog all say `25.0.1`. In addition, `CHANGELOG.md:8-18` calls `25.0.1` unreleased, while `README.md:37-46` says it was published. This may represent a deliberate distinction between release tag and source/runtime version, but the repository does not explain that distinction.

### Repository structure and architecture

The tracked tree is primarily C++ and Python. Major components are:

- `core/finance_kernel/`: Python runtime orchestration, context/configuration, simulation, and governance adapters.
- `ailee_finance/domains/finance/` and `ailee_finance/math_engine/`: finance-domain decisions, SELL governance, and canonical sampled mathematical evidence.
- `extensions/`: C++ governance and advisory layers, synchronization, unified runtime, REST interface, and reusable headers.
- `ailee_plugins/`: C++ market-data, execution, analytics, and passive alert interfaces, registry, and bundled integrations.
- `aille.hpp`, `aille_audit.cpp`, `include/`, `src/`, `ailee_runtime/`: public engine, audit journal, bridge/runtime components, and installed headers.
- `tests/`, `examples/`, `simulations/`, `scripts/`, `docs/`, and `.github/workflows/`: regression suites, integration examples, deterministic simulations, setup/verification helpers, documentation, and CI.

The intended dependency direction is broadly layered: signals/advisories feed governance and decision evaluation; integration plugins consume decisions; core governance is not required to depend on a broker. The repository does, however, include many historical/versioned layers and overlapping integration examples. This increases the chance that an external developer follows an older path instead of the maintained contract.

### Languages, tools, platforms, and dependency contract

- **C++:** a standalone header-oriented/core surface can compile as C++17; the installed CMake SDK and Makefile build request C++20 (`CMakeLists.txt:2,35`; `Makefile:6`). The README contains both a C++17 badge and a clarification that the installed SDK requires C++20 (`README.md:23,85-86`).
- **Python:** `setup.py` declares Python `>=3.8` (`setup.py:19`), but the complete development requirements include Pillow `>=13.0.0`, whose repository comment states that the development/CI environment requires Python `>=3.11` (`requirements.txt:30-31`). The C++ SDK does not require the full Python simulation stack.
- **CMake:** `CMakeLists.txt` advertises a project minimum of 3.15, while `requirements.txt` installs `cmake>=4.4.5`. These describe different layers (project syntax floor versus the tool installed by the complete development dependency set); the README does not explain the distinction, and the CI/local consumer evidence used a newer CMake.
- **Platforms:** full-dependency Python workflow coverage is Ubuntu Python 3.11–3.14 plus Python 3.12 on macOS and Windows. The native C++ CI workflow runs on Ubuntu. No Windows or macOS native C++ build was performed in this audit.
- **Combined dependencies:** the current full requirement set resolves successfully in a clean Python 3.12 environment. The workflow tests full declared dependencies on the listed interpreters/platforms and separate selected pinned compatibility endpoints. It does not exercise every declared minimum simultaneously as a Cartesian matrix.

### Public interfaces and extension mechanisms

The public C++ surface includes `AILLEEngine`, `Decision`, `ModelSignal`, `AILLEConfig`, and `AuditLogger` in `aille.hpp`; the installed CMake target is `AILLE::aille`. `extensions/` headers and `include/` headers are installed. C++ plugin contracts are `IMarketDataSource`, `IExecutionProvider`, `IAnalyticsObserver`, `ITradingAlertAdapter`, and `PluginRegistry` under `ailee_plugins/`. Python users have package-level runtime and finance-domain interfaces.

The CMake package does **not** install `ailee_plugins/`, even though the plugin documentation instructs consumers to include those interfaces. The consumer relocation test validates core headers and `AILLE::aille`, not the complete plugin extension surface.

## Verification results

### Local environment

| Component | Environment |
|---|---|
| Python | 3.12.3 |
| C++ compiler | GCC 13.3 |
| CMake | System CMake was absent; the isolated Python requirements environment supplied CMake 4.5.1 |
| Docker | 29.1.3; daemon available |
| Docker Compose | Compose plugin unavailable |

### Commands and outcomes

All Python/package commands used the isolated environment `/tmp/ailee-foundational-audit-venv`; no system Python dependency installation was performed.

| Command/check | Result | Limits |
|---|---|---|
| `python -m pip install -r requirements.txt` | Passed in a fresh Python 3.12 virtual environment. Resolved dependency versions included CMake 4.5.1, PyYAML 6.0.4, Matplotlib 3.11.2, SimpleJSON 4.3.0, and setuptools 84.2.1. | Resolver-selected versions, not every minimum-version combination. |
| `PYTHONPATH=. python -m pytest -q tests/` | **979 passed**. | Local Linux/Python 3.12 only. |
| `PYTHONPATH=. python -O -m pytest -q tests/` | **979 passed**. | Pytest emitted its expected warning that ordinary Python `assert` statements can be removed under `-O`; the test suite nevertheless passed. |
| `./scripts/verify_cmake_consumer.sh` | Passed in Debug and Release; installed, relocated, and consumed the CMake SDK. | The script validates core SDK headers, not `ailee_plugins/`. |
| `cmake -S . -B /tmp/ailee-foundational-trust -DCMAKE_BUILD_TYPE=Release -DAILLE_BUILD_TESTS=ON`; build; `ctest --test-dir /tmp/ailee-foundational-trust --output-on-failure` | **14/14** native trust-boundary and synchronization tests passed. | GCC 13.3/Linux; no Windows/macOS native build. |
| `make -j2 test_suite && ./test_suite` | **197 tests, 0 failures**. | Local native regression suite only. |
| `make -j2 rest_api_server rest_lifecycle_test`; `timeout 60 ./rest_lifecycle_test`; `python scripts/verify_rest_lifecycle.py`; `python -O scripts/verify_rest_lifecycle.py` | Passed after compiling the server and lifecycle test. | Running the Python lifecycle script before building its required server binary failed; the script has an undocumented build-artifact prerequisite. |
| `python simulations/aille_simulation.py` | Completed. | Synthetic deterministic simulation; not financial performance evidence. |
| `docker build -t ailee-finance-unified-runtime:audit . && docker run --rm ailee-finance-unified-runtime:audit make test` | Image built; **197 native tests passed** in the container. | `docker compose build` could not be run because the Compose plugin was unavailable. |
| `python -m pip install --no-deps .`, followed by import from `/tmp` | Passed; the installed package imported outside the repository and reported package version `25.0.1`. | Confirms current packaging metadata, not alignment with tag `V25.0.2`. |
| `printf '#include "aille.hpp"\nint main(){ AILLE::AILLEEngine engine; return 0; }\n' \| c++ -std=c++17 -I. -fsyntax-only -x c++ -` | Passed. | Confirms this minimal header use; it does not contradict the SDK target’s C++20 requirement. |
| Loopback REST adversarial request | A body with non-JSON prefix/suffix surrounding a valid-looking signal array returned HTTP 200 and a `valid` decision. | Local synthetic request only; no external host or broker. |
| Python governance probes | Missing `meta_execution_ready` allowed execution; feed confidence `2.0` produced consensus `1.0`; an invalid audit-log path did not stop the decision from being returned. | These are contract probes, not live execution tests. |
| CI dependency audit (`pip-audit --requirement requirements.txt`) | Current-main CI job passed. | Covers declared Python requirements at workflow resolution time, not all supply-chain artifacts, native dependencies, or GitHub alert inventory. |

No live broker account, credentials, paper-trading endpoint, or financial transaction was used. No external deployment, network security boundary, real fills, or production recovery scenario was validated.

## Architectural, governance, and mathematical assessment

### Strengths supported by evidence

- Python and C++ contain finite-value and domain checks in critical evidence paths; the suites include regression coverage for malformed numeric evidence, replay, configuration rollback, and fallback behavior.
- Configuration changes in the tested kernel/engine paths validate before commit, and regression tests exercise rejected changes without losing prior valid state.
- The native broker adapter defaults to paper mode, requires explicit live authorization, validates a narrow broker origin, requires bounded BUY LIMIT evidence plus a client reference and durable journal for non-mock directional submission, and locks out on unconfirmed outcomes (`ailee_plugins/plugins/execution/alpaca/AlpacaExecution.cpp:101-142,176-205`).
- Native audit persistence uses a private journal on supported Unix-like systems and validates integrity/recovery paths; the CMake trust suite exercises durable audit and canonical math cases.
- Canonical `ailee-delta-v/v1` mathematical evidence is explicitly described as non-authorizing (`README.md:81-83`; `docs/MATHEMATICAL_ENGINE.md`).
- The REST server’s compiled example defaults to loopback, and the Alpaca adapter’s default URL is the paper endpoint. These reduce accidental network/broker exposure but do not replace integration-specific controls.

### Confirmed gaps and prioritized findings

#### FND-GOV-001 — Missing meta-governance input is permissive

**Severity:** High · **Class:** Confirmed governance contract defect · **Locations:** `core/finance_kernel/unified_runtime.py:126-131,167,267`; `extensions/aille_unified_runtime.hpp:61,113`; `extensions/aille_unified_runtime.cpp:164-194`

- **Evidence / observed:** Python defaults `meta_execution_ready` to `True` and initializes `execution_ready` to 1. In C++, both `UnifiedRuntimeState` and `UnifiedRuntimeAdvisory` default their readiness/permission fields to 1. The evaluator only applies the meta lock inside `if (meta_state)`, so a null meta-state leaves the default readiness intact. A Python call that omits `meta_execution_ready` returns `execution_permitted=True`; a native call with no meta-state follows the same default path.
- **Expected:** Under a fail-closed governance contract, missing authorization evidence is unknown and must not become permission.
- **Impact:** A caller can mistake omitted governance evidence for positive authorization. Downstream adapters add independent restrictions, but they do not make this signal itself fail closed.
- **Reproduction:** Instantiate the Python unified runtime and call `execute` with only a cycle identifier; for C++, evaluate with a fresh state and a null `meta_state`. Both paths report permission absent any other fault.
- **Corrective action:** Make absent authorization explicit and non-authorizing, or require callers to provide an affirmative governance state. Keep advisory confidence/scale distinct from execution permission.
- **Regression coverage:** Missing Python field, null native pointer, default-constructed state/advisory, and caller integration tests must all prove that no permission is produced until explicit authorization is supplied.

#### FND-GOV-002 — “Immutable” context exposes a mutable kill-switch map

**Severity:** High · **Class:** Confirmed governance and synchronization gap · **Locations:** `core/finance_kernel/kernel_context.py:8-23`; `core/finance_kernel/unified_runtime.py:154-171`

- **Evidence / observed:** `FinanceKernelContext` prevents attribute rebinding and deep-copies metadata at construction, but exposes the resulting mutable dictionary directly as `context.metadata`. The unified runtime reads `kill_switch` and `hardware_fault` from that dictionary.
- **Expected:** An immutable governance context should not permit mutation of its nested control state after validation.
- **Impact:** Code holding the context can change a configured `kill_switch=True` to `False` without `with_updates()`, concurrently with evaluation, or without an auditable update boundary.
- **Reproduction:** Create a context with `metadata={"kill_switch": True}`, then assign `context.metadata["kill_switch"] = False`; the assignment succeeds and subsequent runtime evaluation sees the new value.
- **Corrective action:** Freeze/encapsulate nested metadata and define a synchronized, validated update path. Avoid exposing authorization-bearing mutable objects.
- **Regression coverage:** Mutations of top-level and nested metadata must be rejected or isolated; a previously asserted kill switch must stay effective across concurrent evaluations.

#### FND-GOV-003 — Python and C++ assign different units to anomaly severity

**Severity:** Moderate · **Class:** Confirmed cross-language contract inconsistency · **Locations:** `core/finance_kernel/unified_runtime.py:126,214,217`; `extensions/aille_unified_runtime.cpp:46,115,118`; `tests/test_finance_kernel_unified.py:43-52`

- **Evidence / observed:** Both implementations accept severity in `[0,100]`. C++ always treats the value as a percentage (`severity / 100`). Python treats values `<=1` as a fraction and values above 1 as a percentage; it also uses both `>0.80` and `>80.0` fault thresholds.
- **Expected:** The same input severity must have the same meaning and produce equivalent risk scaling/escalation in both language implementations.
- **Impact:** A value such as `0.5` produces a 50% Python penalty but a 0.5% native penalty; `0.9` can escalate Python while remaining a low native severity.
- **Reproduction:** Evaluate equivalent Python and C++ cycles with `anomaly_active`/`advisory_active` and severity `0.5`, `0.9`, `1`, `80`, and `80.1`.
- **Corrective action:** Choose one documented unit and normalize identically in both runtimes.
- **Regression coverage:** Cross-language table-driven tests must compare confidence, execution scale, fault escalation, and permission at unit boundaries.

#### FND-GOV-004 — Out-of-range feed confidence can raise consensus to full scale

**Severity:** Moderate · **Class:** Confirmed evidence-validation defect · **Location:** `ailee_finance/domains/finance/sell_governance.py:171-228`

- **Evidence / observed:** `consensus_validation` rejects non-finite confidence but does not reject values outside `[0,1]`; it clamps only the final consensus. The single-feed formula is `clamp(confidence * 0.70, 0, 1)`. A synthetic feed with confidence `2.0` returns consensus `1.0`, versus at most `0.70` for a valid confidence of `1.0`.
- **Expected:** Confidence is a bounded evidence field and should be validated before it contributes to governance.
- **Impact:** Malformed upstream confidence can elevate the governance level and make invalid evidence look like the strongest possible agreement.
- **Reproduction:** Call `consensus_validation([{"price": 100, "confidence": 2.0}])`; observed result: `1.0`.
- **Corrective action:** Reject or conservatively neutralize confidence outside `[0,1]` rather than allowing final clamping to convert it into maximum evidence.
- **Regression coverage:** Test negative, greater-than-one, boolean, string, NaN, infinity, and boundary values in one-feed and multi-feed cases.

#### FND-GOV-005 — SELL decision audit write failures are silently discarded

**Severity:** Moderate · **Class:** Confirmed audit-policy gap · **Location:** `ailee_finance/domains/finance/ailee_finance_domain.py:147-177`

- **Evidence / observed:** `log_sell_audit` catches every `Exception` and executes `pass`; the evaluation path returns the decision regardless of whether the audit record was persisted. A directory used as the log-file path reproduced this behavior.
- **Expected:** The system should make audit failure visible and apply an explicit policy where audit is mandatory.
- **Impact:** Callers receive a normal decision without being able to distinguish an audited result from an unlogged result. This weakens traceability and can undermine downstream governance assumptions.
- **Reproduction:** Point `AileeFinanceDomain.log_path` at a directory and evaluate a valid SELL; the decision is returned with no surfaced persistence error.
- **Corrective action:** Replace the blanket silent catch with a visible audit-health result/error and a documented configurable policy. If the audit is a prerequisite to execution, fail closed at that boundary.
- **Regression coverage:** Unwritable path, full/failed storage, serialization error, and recovery cases must assert both decision result and audit status.

#### FND-EXEC-006 — Alpaca drawdown threshold is stored but not enforced

**Severity:** High · **Class:** Confirmed execution-control gap · **Locations:** `ailee_plugins/plugins/execution/alpaca/AlpacaExecution.hpp:25-40`; `ailee_plugins/plugins/execution/alpaca/AlpacaExecution.cpp:101-105,176-205`

- **Evidence / observed:** `AlpacaConfig::max_daily_drawdown` is documented as “Max daily drawdown fraction before locking execution.” The constructor validates that it is finite and in `(0,1]`, but adapter code does not read it after validation or compare account equity/P&L against it. The adapter exposes manual `triggerLockout`; no automatic drawdown-monitoring connection was found.
- **Expected:** Either the named limit is enforced by the adapter or documentation clearly states that an external caller must monitor drawdown and trigger lockout.
- **Impact:** An integrator can configure a 5% drawdown limit and incorrectly assume that the adapter will stop accepting orders when that limit is crossed.
- **Reproduction:** Static path inspection: the value is only declared, defaulted, and validated; order submission does not consult it. This audit did not connect to a broker.
- **Corrective action:** Define the authoritative drawdown monitor and its equity/time baseline, or remove/rename the unused setting and explicitly require an external risk controller.
- **Regression coverage:** Synthetic equity/P&L sequences crossing, recovering from, and restarting around the threshold must demonstrate lockout persistence and explicit reset semantics.

#### FND-REST-007 — REST parser accepts malformed JSON as valid signals

**Severity:** Moderate · **Class:** Confirmed input-validation defect · **Locations:** `extensions/aille_rest_api.hpp:137-200`; `extensions/aille_rest_api.cpp:147-159`

- **Evidence / observed:** The parser locates the first `[` and last `]`, then extracts the first `{...}` spans and parses numeric prefixes with `std::stof`; it does not validate the full input as one JSON document or require complete numeric-token consumption. A malformed body with a valid-looking signal array embedded in arbitrary prefix/suffix text returned HTTP 200 and a `valid` decision in a local test.
- **Expected:** The endpoint should accept only a complete, well-formed request matching the documented schema.
- **Impact:** Proxies, clients, and security controls may disagree about what request was accepted; malformed or ambiguous data can pass into decision evaluation.
- **Reproduction:** POST to loopback `/api/decision` a two-signal array surrounded by non-JSON text. The parser extracts the array and the route returns a valid decision.
- **Corrective action:** Use a maintained JSON parser already present in the dependency set, or implement strict full-document/schema validation. Enforce exact numeric token parsing, duplicate-key policy, and a request-size limit.
- **Regression coverage:** Reject prefix/suffix garbage, truncated objects, extra arrays, duplicate keys, malformed exponents, partial numeric tokens, overlong bodies, and unsupported nested values.

#### FND-REST-008 — REST deployment instructions contradict safe server defaults

**Severity:** Moderate · **Class:** Confirmed documentation/security-boundary discrepancy · **Locations:** `examples/rest_api_server.cpp:51-55`; `extensions/aille_rest_api.hpp:13-16,235`; `docs/api/REST_API.md:38-52,281-291,370`

- **Evidence / observed:** The server and REST class default to `127.0.0.1`, but the REST guide says `0.0.0.0` is the default and recommends verifying the server binds to all interfaces. The inspected routes have no authentication/authorization layer.
- **Expected:** Documentation should state the actual loopback default and treat external binding as an explicit deployment decision with an auth/network-control requirement.
- **Impact:** A developer following the guide can expose an unauthenticated decision service unintentionally. The server’s default is safer than the guide, but its explicit global-bind examples still create exposure.
- **Reproduction:** Compare the default `host` in the example with the stated REST guide default; no auth middleware is registered in the route setup.
- **Corrective action:** Correct the default-host instructions, label global binding unsafe without a gateway/authentication control, and document payload/resource limits.
- **Regression coverage:** Verify the default listener is loopback-only and ensure deployment documentation matches it; test remote access only in an isolated local network harness.

#### FND-INT-009 — Installed CMake SDK omits the documented plugin API

**Severity:** Moderate · **Class:** Confirmed integration packaging gap · **Locations:** `CMakeLists.txt:73-78`; `docs/api/plugin_guide.md:291-333,396-430`; `ailee_plugins/PluginRegistry.hpp`

- **Evidence / observed:** CMake installs the library, `aille.hpp`, `extensions/*.hpp`, and `include/*.hpp`, but has no install rule for `ailee_plugins/`. The plugin guide’s external examples include `ailee_plugins/PluginRegistry.hpp` and plugin interface headers.
- **Expected:** An installed SDK should contain the public headers its own integration guide requires, or publish a separate documented plugin package.
- **Impact:** A developer can successfully consume `AILLE::aille` but cannot build the documented external plugin example from the installed package alone.
- **Reproduction:** Run the SDK consumer installation/relocation script and inspect the prefix: `include/ailee_plugins/` is absent.
- **Corrective action:** Install/export the supported plugin headers and their dependencies, or clearly separate core SDK from optional plugin SDK and document how to obtain each.
- **Regression coverage:** Add an installed-and-relocated plugin consumer that includes each supported interface and creates/registers a test plugin.

#### FND-DOC-010 — Standalone Quick Start clones a different repository

**Severity:** Moderate · **Class:** Confirmed onboarding defect · **Locations:** `QUICKSTART.md:7-15,31-45,198-203`; `README.md:13-16`

- **Evidence / observed:** `QUICKSTART.md` clones and enters `AILEE-Mitigating-Risk-and-Sustaining-Growth-Software`, not this repository. It then tells users to call an undefined `execute_trade` when a decision is valid. Its troubleshooting section says to use C++17, while the maintained Makefile/SDK build uses C++20 (the minimal core header does compile as C++17).
- **Expected:** A new developer should be able to clone this repository and run a tested, non-executing example without repository-owner knowledge.
- **Impact:** The first documented path lands on another source tree and presents an incomplete execution example.
- **Reproduction:** Run the documented `git clone`/`cd` commands and compare the repository name with this project; inspect the `execute_trade` call in the integration example.
- **Corrective action:** Point to this repository, give a tested command and environment setup, and make any execution example explicitly mock-only and complete.
- **Regression coverage:** Validate every Quick Start command in a fresh checkout and compile its code snippets in CI.

#### FND-REL-011 — Release tag and source/package version metadata disagree

**Severity:** Moderate · **Class:** Confirmed release/documentation discrepancy · **Locations:** `setup.py:6`; `CMakeLists.txt:2`; `release/VERSION:1`; `update_source.json:2`; `README.md:27,37-46,91,1395-1406`; `CHANGELOG.md:8-18`

- **Evidence / observed:** GitHub’s latest published tag is `V25.0.2` at the audited `main` commit; all listed source metadata remains `25.0.1`. The changelog says 25.0.1 is unreleased, while README says 25.0.1 was published. A package built from this checkout reports version `25.0.1`.
- **Expected:** A user should be able to identify whether package/runtime version intentionally differs from release tag and which source corresponds to the release.
- **Impact:** Release automation, CMake `find_package`, package consumers, bug reports, and provenance records can assign different versions to the same source commit.
- **Reproduction:** Compare `gh release view V25.0.2` with the listed metadata and install the Python package; it reports 25.0.1.
- **Corrective action:** Choose one explicit policy: align source metadata/changelog with V25.0.2, or document and test a deliberate source-version/release-tag distinction.
- **Regression coverage:** Extend version-consistency checks to compare tag/release metadata, source package, CMake package, Docker tag, and changelog release status.

#### FND-DX-012 — Dependency setup mutates system Python by default

**Severity:** Moderate · **Class:** Confirmed onboarding/environment risk · **Locations:** `README.md:16`; `Makefile:80-84`

- **Evidence / observed:** The README recommends `make deps`; that target installs dependencies through `python3 -m pip install --break-system-packages --requirement requirements.txt` after fetching native dependencies.
- **Expected:** The default external-developer path should isolate Python dependencies or explicitly require an isolated environment.
- **Impact:** Running the advertised command can alter an OS-managed Python environment and bypass PEP 668 protections. This audit installed dependencies only in a virtual environment and did not execute `make deps`.
- **Reproduction:** Inspect the Makefile target invoked by the README command.
- **Corrective action:** Document/require a virtual environment before dependency installation, or make the target use an explicitly selected environment rather than `--break-system-packages`.
- **Regression coverage:** Test the documented bootstrap from a clean venv and confirm it does not modify system Python packages.

#### FND-PLAT-013 — Native durable audit is unsupported on Windows

**Severity:** Moderate · **Class:** Confirmed platform limitation · **Locations:** `aille_audit.cpp:317-324`; `README.md:24`; `setup.py:14-18`; `.github/workflows/dependency-compatibility.yml`

- **Evidence / observed:** `AuditLogger::open()` sets persistence as required and returns `false` unconditionally under `_WIN32`. The README presents Windows as a supported platform; the Windows workflow validates Python dependencies, not native C++ audit or SDK behavior.
- **Expected:** Platform support claims should identify component-specific exclusions, especially for persistence/governance functionality.
- **Impact:** A Windows integration requiring durable native audit cannot use this API as implemented, despite broad platform badges and package classifiers.
- **Reproduction:** Direct source path: `#if defined(_WIN32)` returns false in `AuditLogger::open`; no native Windows regression job covers the behavior.
- **Corrective action:** Implement a Windows durable-journal backend with equivalent permission/locking guarantees, or clearly constrain the native audit feature/platform claim until that exists.
- **Regression coverage:** Windows C++ CI must open, append, recover, reject tampering, and verify private-file/locking behavior.

#### FND-AUD-014 — Public audit-trail reference bypasses synchronization

**Severity:** Moderate · **Class:** Confirmed concurrency/API contract gap · **Locations:** `aille.hpp:1100,1128-1129`; `aille_audit.cpp:386-390,544-550`

- **Evidence / observed:** Mutating `AuditLogger` methods and `getAuditTrailSize()` acquire `audit_mtx_`, but `getAuditTrail()` returns a reference to the internal vector without locking or returning a snapshot.
- **Expected:** A public reader should either receive a synchronized snapshot or have an explicit single-threaded-use contract.
- **Impact:** Concurrent reads through the returned reference while logging mutates the vector can race and invalidate iterators/references.
- **Reproduction:** Call `getAuditTrail()` while another thread calls `logDecision`; the API offers no lock lifetime or snapshot guarantee.
- **Corrective action:** Return a copied snapshot under the mutex, or provide a scoped read API that retains the lock and document its lifecycle.
- **Regression coverage:** Add concurrent append/read tests under ThreadSanitizer and verify stable snapshots.

#### FND-PLUG-015 — Plugin factories execute while holding registry mutex

**Severity:** Low · **Class:** Confirmed extensibility/resilience risk · **Location:** `ailee_plugins/PluginRegistry.hpp:130-172`

- **Evidence / observed:** Each `create*` method holds the registry’s non-recursive `std::mutex` while invoking the user-supplied factory (`return it->second()`).
- **Expected:** User extension code should not execute under a global registry lock unless reentrancy is forbidden and documented.
- **Impact:** A factory that registers or creates another plugin can deadlock; a slow constructor blocks every registry operation.
- **Reproduction:** Register a factory that calls another registry method, then invoke its `create*`; the inner call attempts to reacquire the same mutex.
- **Corrective action:** Copy the factory while holding the lock, release the lock, then invoke it; document registration and construction thread-safety.
- **Regression coverage:** Include a reentrant factory and concurrent lookup/registration test with a bounded timeout.

#### FND-DOC-016 — Historical and current-looking performance statements are mixed

**Severity:** Low · **Class:** Documentation evidence-quality concern · **Locations:** `README.md:196,366-378,609-617`; `docs/architecture/17.0.0_unified_cohesive_runtime.md:13,51-53`

- **Evidence / observed:** The README clearly labels its v4.1–v8.4 simulation table historical at line 196. Other sections still state sub-70-ns runtime, sub-100-microsecond decision latency, sub-1-MB memory, and broad compiler support without the same local build environment, method, or current-release qualifier. The README’s opening disclaimer is helpful but does not make each figure reproducible.
- **Expected:** Performance claims should identify the exact source version, hardware, compiler/options, workload, repetitions, and whether the measurement was independently repeated at the current baseline.
- **Impact:** Readers can mistake retained historical claims for current validated results or portable service-level guarantees.
- **Reproduction:** Compare the explicit historical disclaimer at line 196 with the separate current-looking figures at lines 366-378 and 609-617.
- **Corrective action:** Keep figures only with reproducible benchmark artifacts and a status/date; otherwise mark them historical/unverified or remove them.
- **Regression coverage:** Documentation review should ensure every benchmark claim links to a reproducible procedure and scoped result.

#### FND-SEC-017 — No repository security reporting instructions were found

**Severity:** Low · **Class:** Governance/process gap · **Locations:** No tracked `SECURITY.md` or vulnerability-reporting instructions were found in the repository; CI performs a declared-Python-dependency `pip-audit` scan (`.github/workflows/ci.yml:29-33`).

- **Evidence / observed:** The repository contains a dependency scan in CI, but the inspected repository documentation does not identify a private vulnerability reporting channel or response expectations. GitHub security-alert status could not be inventoried in this session.
- **Expected:** An open-source security-sensitive foundation should tell researchers how to report suspected vulnerabilities privately.
- **Impact:** A reporter may disclose a vulnerability publicly or be unsure whether the project accepts security reports.
- **Corrective action:** Add a concise security reporting policy and supported-version/response expectations; enable and periodically review repository-native alerts as appropriate.
- **Regression coverage:** Documentation link check and a repository policy check for the security reporting file.

## Public contracts and implementation boundaries

| Surface | Audit result |
|---|---|
| Core decision API | Stable, usable C++ API; minimal `aille.hpp` compiled under C++17. The installed library target is C++20, so users must distinguish header-only/core use from the complete SDK. |
| Mathematical evidence | Versioned and deterministic in the tested cases; explicitly non-authorizing. It must not be used as evidence that an action is permitted. |
| Unified runtime | Tests cover replay, lockout, and synchronized evidence, but defaults and language parity leave the gaps in FND-GOV-001 and FND-GOV-003. Callers must not use a positive advisory as a substitute for an explicit execution authorization boundary. |
| Configuration | Validate-before-commit behavior is tested; nested context metadata is not immutable and bypasses the intended update boundary (FND-GOV-002). |
| Audit | Native Unix-like journal recovery is tested. Python SELL audit failures are silent (FND-GOV-005), Windows native persistence is unsupported (FND-PLAT-013), and the native audit-trail getter is unsynchronized (FND-AUD-014). |
| Execution provider | Bundled non-mock Alpaca path enforces bounded BUY LIMIT intent, client identity, a private journal, and conservative unknown-outcome lockout. `max_daily_drawdown` is not an implemented control (FND-EXEC-006). No live integration was tested. |
| Generic plugin routing | `IExecutionProvider::routeDecision()` constructs a market request with no client reference (`ailee_plugins/IExecutionProvider.hpp:86-124`). The bundled non-mock Alpaca provider rejects that shape; plugin guidance documents this limitation. Third-party providers must implement their own authorization, bounded-order, idempotency, and reconciliation contract. |
| Plugin registry | Names/factories and exception behavior are visible, but factory invocation under the global mutex can deadlock (FND-PLUG-015). Registry headers also are not installed with the CMake SDK (FND-INT-009). |
| REST API | Loopback default is safer than the guide’s stated default, but parser validation and network-exposure guidance need correction (FND-REST-007/008). |

## Foundational completeness matrix

| Dimension | Status | Basis |
|---|---|---|
| Architectural integrity | **Partially verified** | Clear layers and reusable modules; public SDK/plugin packaging gap and versioned legacy material complicate ownership and extension paths. |
| Governance correctness | **Partially verified** | Strong tested controls coexist with permissive missing authorization, mutable kill-switch metadata, silent audit failures, and unused drawdown configuration. |
| Mathematical integrity | **Substantially verified** | Canonical evidence and numerical boundary suites pass; one Python/C++ anomaly unit mismatch and invalid confidence acceptance remain. |
| Security and resilience | **Partially verified** | Restrictive bundled Alpaca behavior, pinned CI actions, and dependency audit are positives; malformed REST input, unauthenticated global-bind guidance, and unavailable alert inventory limit assurance. |
| Developer onboarding | **Deficient** | `QUICKSTART.md` clones a different repository; root dependency command modifies system Python; platform and minimum-version paths are unclear. |
| Integration readiness | **Partially verified** | Core CMake consumer relocates successfully; documented plugin headers are absent from installed SDK and generic execution contracts require provider-specific enforcement. |
| Public contract clarity | **Deficient** | Permission defaults, drawdown semantics, failure policy, platform scope, and package/release version identity are not consistently explicit. |
| Extensibility | **Partially verified** | Several plugin interfaces and registry exist; installed package omits them and factory reentrancy can deadlock. |
| Documentation accuracy | **Deficient** | Release metadata, REST host default, Quick Start repository, dependency setup, and performance evidence have confirmed discrepancies or ambiguity. |
| Verification and reproducibility | **Substantially verified** | Broad local and CI suites pass, including optimized Python and relocated SDK consumer; exact dependency minima and native cross-platform behavior are not demonstrated. |
| Backward compatibility | **Partially verified** | Relocated core SDK consumer passes; stable plugin/ABI claims lack complete installed-package and cross-platform evidence. |
| Long-term maintainability | **Partially verified** | Strong regression coverage and modular boundaries; duplicated historical onboarding, silent error policy, absent security reporting, and extension packaging gaps increase maintenance cost. |

## Minimal corrective roadmap

This is a bounded recommendation sequence, not authorization to implement changes.

1. **Governance first:** make missing authorization non-permissive; freeze/encapsulate context control metadata; unify anomaly units across Python/C++; validate feed confidence range; define when audit persistence is mandatory; either implement drawdown enforcement or remove the implied adapter guarantee.
2. **Input and integration contracts:** replace permissive REST parsing with strict schema parsing; correct network-binding guidance; install/document the plugin SDK; specify thread/lifecycle/error/version guarantees for public plugin interfaces; invoke plugin factories outside registry locks.
3. **Release and onboarding:** reconcile `V25.0.2` with package/source metadata and changelog; repair Quick Start repository/commands; document isolated Python setup, Python 3.8 core versus Python 3.11+ full development environment, and CMake 3.15 project floor versus installed dependency minimum.
4. **Platform and evidence scope:** either implement/test Windows audit persistence or narrow the Windows native-support claim; add native macOS/Windows checks if those platforms remain supported; label performance claims with reproducible current/historical evidence; add a private security reporting policy.
5. **Regression acceptance:** require tests for omitted governance state, mutation of nested kill-switch state, cross-language anomaly parity, invalid confidence ranges, audit-write failure visibility, drawdown crossing/recovery, malformed REST input, installed plugin integration, registry reentrancy, and native platform audit behavior.

## Validation limitations and final recommendation

- The audit environment was Linux/Python 3.12/GCC 13.3. Native C++ was not built on Windows or macOS; Python dependency CI coverage is not equivalent to native SDK coverage.
- Python 3.8 and exact minimum versions for the full dependency set were not exercised. CI’s full requirements matrix selects compatible resolver versions; its pinned endpoint matrix covers selected historical/upgraded combinations rather than every cross-product.
- Docker image build/run was validated; Docker Compose could not be exercised because the Compose plugin was unavailable.
- No live broker, paper account, credentials, external network exposure, deployment environment, trade fills, or regulatory process was tested.
- The synthetic simulation and historical performance figures are not current profitability, forecast-quality, or deployment-safety evidence.
- GitHub Dependabot/security-alert details were unavailable to the session; the passing CI dependency audit is limited to declared Python requirements.
- This report is the only requested repository change. No production source, build configuration, tests, release metadata, branch, or financial behavior was modified.

**Final recommendation:** retain the current layered research architecture, but do not treat the repository as a stable external execution-governance SDK until the high-severity fail-closed/context/drawdown issues and the REST/plugin contract gaps are resolved and covered by regression tests. The evidence supports a well-tested research foundation, not a fully validated financial execution system.
