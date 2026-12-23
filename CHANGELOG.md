# CHANGELOG

All notable changes to the AILLE project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

Historical performance and simulation statements record prior project claims;
they are not current verified benchmarks, service-level commitments, or
profitability evidence unless a reproducible workload and environment are
explicitly documented.

## [26.1.0] - Unreleased
### Added
- **AILEE Finance Decision Assurance Studio (`ailee_finance.assurance`, `ailee_plugins/plugins/dashboard/`)**:
  - **Decision Flight Recorder**: Portable, SHA-256 hash-chained canonical JSON evidence record per decision (`decision_id`, `seed`, `timestamp_epoch`, `inputs_digest`, `source_freshness`, `policy_version`, `governance_verdict`, `binding_constraints[]`, `unresolved_uncertainties[]`, `telemetry_provenance`, `record_hash`).
  - **Interactive Counterfactual Laboratory**: Deterministic Mulberry32 seeded scenario engine with side-by-side policy comparison (`baseline_v1` vs `strict_v2`) and compound-failure toggles (`stale_data`, `feed_divergence`, `liquidity_drop`, `delayed_ack`, `duplicate_events`, `simulated_restart`, `wnfs_gap`, `crisis_override`).
  - **Dependency-Aware Consensus**: Tracks `data_provider`, `model_ancestry`, and `infrastructure_zone`, reporting both raw agreement and effective independent confirmations while flagging common-mode concentrations.
  - **Uncertainty-Aware Risk Envelopes**: Bounded `[min_exposure, max_exposure]` ranges across admissible states with fail-closed `INSUFFICIENT_EVIDENCE` output when inputs are missing, stale, or contradictory.
  - **Governed Recovery Reconciliation Workbench**: Simulated FIX-aligned reconciliation (`PENDING_NEW`, `NEW`, `PARTIALLY_FILLED`, `FILLED`, `PENDING_CANCEL`, `CANCELED`, `REJECTED`, `UNCONFIRMED_QUARANTINE`) wrapping `AILEE-INTENT-V1` durable journal semantics across 5 fault-injection scenarios with zero phantom confirmed fills.
  - **One-Command Offline Demo (`make studio-demo` / `python3 -m ailee_finance.assurance --demo`)**: Generates canonical JSON bundle plus Markdown and standalone HTML qualification reports with zero brokerage or API keys.

### Changed
- Removed all `Math.random()` synthesis from `ailee_plugins/plugins/dashboard/app.js` and `webgl_renderer.js`, replacing it with deterministic Mulberry32 seeding and explicit `SIMULATED` / `MEASURED` / `UNAVAILABLE` telemetry provenance tags.
- Synchronized authoritative source, CMake, Python SDK, FS-Gateway, diagnostic, updater, container, and Studio dashboard metadata to `26.1.0` (no git tag or live execution certification created).

### Security
- Removed Matplotlib and Pillow from the active simulation dependencies in response to Pillow CVE-2026-137940. Scenario reports now emit dependency-free SVG with the same six series, labels and independent volatility axis. Existing archived PNGs and simulation data remain unchanged; new report metadata selects SVG links. No vulnerability-audit exclusion is used. Added deterministic rendering and export regression tests across the retained dependency compatibility matrix.

## [26.0.0] - Unreleased
### Changed
- Synchronized active source and distribution metadata for the v26.0.0 Foundational Integrity candidate.
- Strengthened explicit cycle-bound execution authorization, replay protection, audit evidence, and advisory/execution separation.
- Hardened financial evidence validation, REST interfaces, native synchronization, and SDK integration.
- Added native sanitizer, differential, seeded fuzz, and targeted mutation verification workflows.
- Retained historical v25 release records and unpublished updater status.
- Documented isolated Python dependency groups and removed the unnecessary CMake 4.4.5 installation floor while retaining the project's declared CMake 3.15 minimum.

## [25.0.2] - 2026-12-01
### Changed
- Updated SimpleJSON, setuptools, CMake, PyYAML, and Matplotlib dependency requirements for the published dependency-maintenance release.
- No intentional changes to financial governance algorithms, execution authority, mathematical contracts, or runtime architecture.

### Release status
- Published as GitHub release `V25.0.2`; publication does not establish a published updater payload or production certification.

## [25.0.1] - 2026-11-19
### Fixed
- Seed native standalone synchronization from the system clock's Unix epoch, rejecting invalid or unrepresentable initial timestamps.
- Reject ambiguous JSON object members and non-finite audit representations before logging or appending, preserving valid audit records and existing rollback behavior.

### Tests
- Added isolated native clock-boundary and synthetic Python audit-serialization regressions.

### Release status
- Published as GitHub release `v25.0.1`; publication does not establish an updater artifact or deployment certification.

## [25.0.0] - 2026-11-03
### Changed — breaking contracts
- Hardened numerical evidence, bounded SELL ceilings and fallback behavior across Python and native governance.
- Required durable, private intent journaling and bounded BUY LIMIT evidence for non-mock broker requests. Unknown outcomes stay reserved; broker acceptance does not imply a fill.
- Added recoverable native audit chains, strict evidence validation, and replay-cursor preservation.
- Introduced the versioned canonical `ailee-delta-v/v1` mathematical evidence contract in Python and C++; math evidence does not confer execution authority.
- Strengthened dependency auditing, immutable third-party downloads, pinned CI actions, and loopback telemetry defaults.
- Synchronized active Python, C++, CMake, container, gateway, dashboard, diagnostic, packaging, updater and validation metadata at 25.0.0.

### Migration / release status
- Breaking restrictions intentionally reject previously tolerated malformed or unsupported execution inputs and legacy lossy audit recovery; see `docs/releases/execution-integrity-hardening.md`.
- The v25.0.0 source release was tagged and published on November 3, 2026. Publication does not establish an updater artifact, production approval or live-broker certification.
- Independent integration and deployment validation remain required.

## [24.0.0] - 2026-10-03
### Changed
- Established the BEDROCK engineering baseline while preserving the layered runtime architecture.
- Made configuration updates atomic and rejected non-finite, non-positive, mistyped, or unsupported safety configuration.
- Changed bullish-mode trust evaluation to fail closed for malformed and non-finite evidence.
- Synchronized active release metadata at 24.0.0 and documented compatibility and external-validation boundaries.

### Tests
- Added regression coverage for configuration domains, rollback, typed booleans, fail-closed HFT evidence, and version consistency.
- Expanded CI to execute the complete Python and C++ regression suites before the deterministic simulation.

## [23.2.0] - 2026-09-28
### Changed
- Updated project, package, runtime, dashboard, diagnostics, release, container, and updater version metadata to 23.2.0.
- Added concise Dockerfile build and run directions to the README.

## [23.1.0] - 2026-09-27
### Changed
- Updated project, package, runtime, dashboard, diagnostics, release, and updater version metadata to 23.1.0.

## [23.0.0] - 2026-12-30
### Added
- **Deterministic Sync Adapter (SYNC_ADAPTER_V1)**: Integrated authoritative temporal clock binding AILEE Finance to the AILEE Runtime Protocol clock in C++ (`extensions/aille_sync_adapter.hpp/.cpp`) and Python (`core/finance_kernel/sync_adapter.py`).
- **Mainnet Temporal Alignment**: Bound all advisory evaluations (Layer 17 Chart Intelligence, Volume Advisory Module / VAM, Fibonacci Overlay, WNFS, Safety Locks, and Layer 19 Unified Runtime Evaluation) to canonical `SyncTick` snapshots (`tick_index`, `timestamp_ns`, `wave_phase`, `drift_ns`, `confidence`, `alignment_flags`).
- **AF-WSX Telemetry Stream Sync**: Embedded `sync_tick` JSON metadata in FS-Gateway WebSocket server frames (`ailee_runtime/fs_gateway/fs_gateway.cpp`).
- **Fail-Closed Escalation Path**: Configured automatic escalation to Layer 13 Stress Override and Layer 14 Meta-Governance Lock on clock drift or sequence gap breaches.

## [22.1.0] - 2026-12-28
### Changed
- **Structural Efficiency Pass**: Cleaned up module boundaries, cross-module couplings, and header includes across Layer 17, VAM, Fibonacci, Safety, and Runtime Config.
- **Fibonacci Signal Consolidation**: Consolidated all Fibonacci-related advisory outputs (`fib_zone_active`, `fib_buy_signal`, `fib_sell_signal`, `hyper_fib_breakout`, `contrarian_fib_buy_zone`) into a single canonical `FibAdvisory` struct passed into VAM and chart intelligence across C++ and Python.
- **Runtime Path Simplification**: Consolidated the sequential sub-advisory evaluation calls inside `AILLEEngine::makeDecision` into a single `evaluate_unified_advisories()` function per tick, reducing hot-loop branching and centralizing tick evaluations.
- **Safety Lock Priority Enforcement**: Reordered execution entry points to evaluate top-level fail-closed safety locks (`hardware_fault`, `kill_switch`) with strict top priority prior to running advisory logic.
- **Internal Documentation Alignment**: Synchronized in-code comments, docstrings, and function/header annotations across C++ and Python sources to reflect tightened module boundaries while leaving external Markdown documentation untouched.

## [21.0.0] - 2026-12-21
### Added
- **Global Bullish/Contrarian Mode Architecture Hardening**: Standardized `STANDARD`, `CONSERVATIVE`, `HYPER`, and `CONTRARIAN` modes as first-class runtime and configuration concepts across C++, Python, FS-Gateway, and Dashboard UI.
- **Backend Contrarian Analytics Modulation**: Scale VAM oversold weights (1.20x–1.30x), lowered oversold buy thresholds (0.65), increased HF-AT impulse scaling (1.25x), raised dynamic SELL ceilings (0.85–0.90), and enabled secondary `CONTRARIAN_BUY_ZONE` pattern advisories.
- **FS-Gateway AF-WSX Telemetry Expansion**: Extended `buildRuntimeJSON` and `buildDeskJSON` with active `bullishness_mode` and `contrarian_analytics` segments.
- **Dashboard Terminal UI Hardening**: Integrated deep emerald/gold contrarian corridors, glowing governance layers, and active mode indicators badge.
- **Validation Target**: Added `make test_v21` aggregate test target.

## [20.0.0] - 2026-12-20
### Added
- FS-Gateway networking subsystem hardening with expanded trading desk stream segments (order intent, desk state, reconciliation threshold, liquidity depth, volatility pressure, anomaly detection) and RFC3339 UTC timestamping.
- UI-level Bullishness Mode Selector (`Standard`, `Conservative Bullishness`, `Hyper Bullish Mode`) operating with zero runtime mutation and localStorage persistence.
- Dedicated Makefile testing targets (`make fs_gateway_test`, `make test_v20`) and complete Python V20 test suite (`test_fs_gateway_schema.py`, `test_desk_stream_correctness.py`, `test_bullishness_mode_weighting.py`, `test_connection_resilience.py`).

## [19.0.0] - 2026-12-15
### Added
- **AILEE Finance Unified WebSocket Runtime Stream (AF-WSX)** and **FS-Gateway Networking Subsystem** (`ailee_runtime/fs_gateway/`).
- Real-time trading desk buy/sell execution surface stream integration across Equities, FX, Crypto, Commodities, Derivatives, and Synthetics.
- Live AF-WSX WebSocket client (`wsx_client.js`) driving 60fps WebGL visualizers, dynamic trading desk panels, and cross-asset execution matrix.
- Standalone C++ gateway daemon `bin/ailee_fs_gateway` listening on port 9002 (`ws://<host>:9002/ailee/finance/runtime`).
- Schema validation, strict sequence ordering, and connection resilience test coverage.

## [18.0.0] - 2026-12-01
### Added
- Institutional-grade UI/UX Terminal Dashboard (`ailee_plugins/plugins/dashboard/`) featuring Bloomberg-style multi-panel layout, Cross-Asset Evaluation Matrix (Equities, FX, Crypto, Commodities, Derivatives, Synthetics), 19-layer governance stack monitoring, 60 FPS real-time Canvas visualizers, and Developer Integration Lab.

## [17.0.0] - 2026-12-01
### Added
- **Layer 19 — Unified Cohesive Runtime & Resiliency Engine (UNIFIED_RUNTIME_V1)** master orchestration cycle tying together all 18 layers into a single allocator-free, cache-aligned runtime loop.
- Sub-microsecond latency SLAs (< 70 ns p50 / p99) and fail-closed multi-layer fault escalation (WNFS streaming gaps and Anomaly spikes automatically cascading into Layer 13 Stress Override CRISIS mode and Layer 14 Meta-Governance Lock).
- Zero-allocation C++ extension (`extensions/aille_unified_runtime.hpp/.cpp`) with strictly `alignas(64)` cache-aligned structs (`UnifiedRuntimeState`, `UnifiedRuntimeMetrics`, `UnifiedRuntimeTraceStep`, `UnifiedRuntimeAdvisory`, `UnifiedRuntimeConfig`).
- Python Finance Runtime Kernel operator (`core/finance_kernel/unified_runtime.py`) and default operator registry integration (`unified_runtime_operator`).
- Spire interface integration (`aillee_spire::get_unified_runtime_advisory()`, `aillee_spire::get_unified_runtime_metrics()`).
- C++ benchmarking tool (`examples/unified_runtime_demo.cpp`) and Python simulation harness (`simulations/run_unified_simulation.py`).
- Architecture documentation (`docs/architecture/17.0.0_unified_cohesive_runtime.md`).
- Comprehensive unit test coverage in C++ (`tests/unit_tests.cpp`) and Python (`tests/test_finance_kernel_unified.py`).

## [16.0.0] - 2026-11-15
### Added
- **Layer 18 — WaveNativeFinanceStream (WNFS)** real-time streaming data ingestion and wave synchronization transport layer under version tag `WAVE_NATIVE_FINANCE_STREAM_V1`.
- Direct binary zero-copy struct mapping (`WNFSFrame`) and lock-free wave channel ring-buffers (`WNFSChannel`).
- Sub-microsecond latency SLAs (< 350 ns p50 / < 900 ns p99) verified under 250k–1M+ ticks/sec bursts.
- Fail-closed multi-clone escalation on sequence gaps, out-of-order frames, or corruption triggering Layer 13 Stress Override and Layer 14 Meta-Governance Lock.
- Zero-allocation C++ extension (`extensions/aille_wnfs.hpp/.cpp`) with strictly `alignas(64)` cache-aligned structs (`WNFSFrame`, `WNFSState`, `WNFSAdvisory`, `WNFSObservabilityMetrics`, `WNFSTraceStep`, `WNFSConfig`).
- Python Finance Runtime Kernel operator (`core/finance_kernel/wnfs.py`) and default operator registry integration (`wnfs_operator`).
- Spire interface integration (`aillee_spire::get_wnfs_advisory()`).
- C++ benchmarking tool (`examples/wnfs_demo.cpp`) and Python simulation harness (`simulations/run_wnfs_simulation.py`).
- Comprehensive unit test coverage in C++ (`tests/unit_tests.cpp`) and Python (`tests/test_finance_kernel_wnfs.py`).

## [15.0.0] - 2026-11-01
### Added
- **Version 15 Expansion**: Structural-Stress Indicators, Regime Diagnostics & StressRegimePayload.
- 5 allocator-free structural-stress indicators: `VolatilityInstability`, `LiquidityErosion`, `CorrelationBreakdown`, `BaselineDeterioration`, `StructuralFatigue`.
- Grouped stress condition state band inside `ChartConditionState` (`StateStable`, `StateUnstable`, `StateChaotic`, `StatePreserved`, `StateEroding`, `StateDepleted`, `StateWeakening`, `StateDeteriorating`, `StateLowFatigue`, `StateMediumFatigue`, `StateHighFatigue`).
- Centralized `RegimeModifier` computing Volatility, Liquidity, and Correlation regimes once per cycle and scaling indicator evaluation thresholds dynamically.
- 32-byte cache-aligned (`alignas(32)`) `StressRegimePayload` bridging stress indicator scores and regime codes with future-proof reserved fields.
- Expanded pattern diagnostic engine with `PatternHintGroup` (`ExpansionGroup`, `StressGroup`) and weakening environment hints (`BreakdownLike`, `ExhaustionLike`, `StressConsolidationLike`).
- `SharedRegimeRingBuffer` maintaining regime-adaptive ring buffer stability without dynamic memory allocations.
- Comprehensive unit test suites in C++ (`tests/unit_tests.cpp`) and Python (`tests/test_finance_kernel_chart_intelligence.py`).

## [14.0.0] - 2026-10-01
### Added
- Real-Time Chart Intelligence & Environment Diagnostics Subsystem (Layer 17) under version tag `CHART_INTELLIGENCE_V1`.
- Allocator-free, strictly 64-byte cache-aligned `BaselineState`, `ChartConditionPayload`, `PatternEnvironmentState`, and `PatternConditionPayload` structs with `static_assert` guarantees.
- Technical indicators: Volatility Expansion Bands, Liquidity Displacement Zones, Correlation Divergence Index, Baseline Strength Meter.
- Non-predictive `PatternDiagnosticEngine` providing CupHandleLike, PennantLike, and FlagLike environment resemblance scoring.
- Allocator-free `ChartIndicatorRegistry` dispatch table and JSON serialization helpers in C++ and Python.

## [13.0.0] - 2026-09-01

### Added
- **Layer 16 — Deterministic Anomaly Detection & Market Condition Subsystem**:
  - Real-time market condition monitoring evaluating volatility expansion (EWMA), order book depth thinning (L1/L2 liquidity displacement), and cross-asset pair correlation breaks.
  - Strictly non-directive, cautionary advisory messages with zero trading recommendations or accusatory language.
  - C++ low-latency deterministic implementation (`extensions/aille_anomaly.hpp/.cpp`) using strictly 64-byte, cache-aligned, allocator-free structs (`AnomalyState`, `AnomalyAdvisory`, `AnomalyObservabilityMetrics`, `AnomalyTraceStep`, `AnomalyConfig`).
  - Python Finance Runtime Kernel operator (`core/finance_kernel/anomaly_detection.py`) with complete input validation, bounds clamping, and NaN/Inf hardening.
  - Spire interface integration (`aillee_spire::get_anomaly_advisory()`) and WebSocket JSON broadcast payload formatting.
  - Threshold configuration schema exposure in `ailee_hft_config.yaml`.
  - Comprehensive unit test suites in C++ (`tests/unit_tests.cpp`) and Python (`tests/test_finance_kernel_anomaly.py`).

## [12.0.0] - 2026-08-20

### Added
- **Optional Intraday Volume Auto-Trader Execution Plugin**:
  - Alpaca REST API execution adapter (`AlpacaExecution`) supporting `/v2/orders`, `/v2/positions`, and `/v2/account`.
  - Python execution operator (`VolumeExecutionOperator`) in `core/finance_kernel/volume_execution.py`.
  - C++ standalone auto-trader daemon (`examples/volume_auto_trader.cpp`) and Python runner (`simulations/run_volume_trader.py`).
  - Strict safety posture: explicit opt-in execution flag (`--enable-auto-execute`), paper-trading mode default, two-step live confirmation flag (`--confirm-live`), signal hysteresis/debounce filtering, daily drawdown lockout controls, and append-only structured JSON audit logging.

## [11.0.0] - 2026-07-02

### Added
- Implemented optional Intraday Volume Advisory Contrarian Oversold Buy Signal Engine for SPY and QQQ.
- Multi-factor oversold scoring utilizing normalized price change ($\le -1.2\%$), VWAP deviation ($\le -0.8\%$), and volume anomaly ratio ($\ge 2.5x$).
- Index ETF symbol sensitivity (SPY and QQQ thresholds) vs single-name strict criteria.
- Contrarian position weight multiplier (1.15x to 1.30x) with honest baseline risk score transparency.
- Configuration option `enable_contrarian_oversold` and `contrarian_oversold_aggressiveness` across C++ (`AILLEConfig`) and Python (`FinanceKernelConfig`).
- Per-bar runtime override flag `contrarian_override` on `VolumeState` and input payloads.
- Strict safety precedence: Kill switches, hardware faults, and Market Stabilizer (MSGAM) caps unconditionally override contrarian weight adjustments.
- Comprehensive unit tests in C++ (`tests/unit_tests.cpp`) and Python (`tests/test_finance_kernel_volume.py`).

## [10.2.0] - 2026-06-25

### Added
- Implemented Intraday Volume Advisory Module (VAM) stabilization to smooth volume anomalies and prevent rapid, jagged adjustments.
- Added `prev_volume_anomaly_ratio` and `prev_recommended_weight` state elements into `VolumeState` to enable robust, history-aware evaluation.
- Coupled the Volume Advisory Module with the Market Stabilizer (MSGAM), dynamically scaling recommended weight based on systemic volatility and stress factors.
- Enforced a strict temporal weight step-clamp (maximum change of 0.15 per update) to ensure slow and stable adjustments.
- Implemented equivalent Python volume stabilization logic under `core/finance_kernel/volume_advisory.py`.
- Added extensive unit tests in both C++ and Python to verify the new volume stabilization, smoothing, MSGAM coupling, and temporal step-clamping.

## [10.1.0] - 2026-06-18

### Added
- Formally introduced Intraday Volume Advisory Module (VAM) optimized for high-volume stock index trackers (SPY and QQQ).
- Implemented C++ 64-byte aligned, allocator-free structures for VAM (`VolumeState`, `VolumeAdvisory`, `VolumeObservabilityMetrics`).
- Implemented Python equivalent operator module under `core/finance_kernel/volume_advisory.py` and sequential pipeline integration.
- Added comprehensive unit test suites in C++ and Python verifying safety properties, volume anomalies, and deterministic bounds.

## [10.0.0] - 2026-06-12

### Added
- Formally introduced Layer 15 — Deterministic Deformable Membrane & Compute-Aware Governor (UFO Integration).
- Integrated UFO-style Lyapunov reconciliation principles to Layer 10 (Multi-Governor Reconciliation Engine).
- Implemented C++ 64-byte aligned, allocator-free structures for Layer 15 (`MembraneState`, `MembraneMetrics`, `ComputeEnvelopeState`, `MembraneTraceStep`).
- Implemented Python equivalent modules and tests under `core/finance_kernel/membrane.py` and `tests/test_finance_kernel_membrane.py`.
- Exposed Layer 15 metrics (asymmetry, curvature, Lyapunov energy, membrane tension, compute envelope) via new REST API endpoint `/api/membrane` and expanded WebSocket telemetry broadcasts.

## [9.0.0] - 2026-05-20

### Added
- Formally introduced Layer 8 to Layer 14 as the Deterministic Governance Stack.
- Enhanced README documentation with comprehensive, concise, and highly technical descriptions for all deterministic governance layers.

## [8.7.0] - 2026-04-15

### Added
- Created Layer 8 Cross-Asset Deterministic Arbitration to reconcile and arbitrate heterogeneous asset advisories.
- Implemented `Advisory`, `AllocationDecision`, and `ArbitrationTraceStep` structs (strictly 64 bytes each, aligned, allocator-free) inside `extensions/aille_arbitration.hpp/.cpp`.
- Implemented Python equivalents and full arbitration functionality in `core/finance_kernel/arbitration_layer.py`.
- Formally integrated `LADDER_V1` and `SCALING_RULESET_V1` as release-wide official identifiers.
- Added extensive testing validating deterministic tie-breaking, exact struct sizing, non-allocating execution paths, and cross-language output matching.

## [8.5.0] - 2026-03-31

### Added
- Created Layer 7.9 Market Stabilization Governor Advisory Module (MSGAM) to mitigate risk under market stress.
- Implemented `MarketStabilizerState` and `MarketStabilizerAdvisory` (strictly 64 bytes each, aligned, allocator-free) inside `aille.hpp` and `extensions/aille_stabilizer.hpp/.cpp`.
- Integrated automatic recommended weight scaling based on decoupling or high volatility.
- Added 7 robust unit tests asserting the MSGAM properties and correct integration within the engine decision pipeline.
- Enhanced the WebSocket visual observer (`LiveAdvisoryObserver.hpp`/`.cpp`) to stream MSGAM state parameters to the HTML frontend dashboard.
- Integrated Stabilizer Guard glowing widget and state representation in `index.html` frontend dashboard.

## [8.0.0] - 2026-02-15

### Added
- Initial v8.0.0 Release with foundational multi-asset advisory engine.
