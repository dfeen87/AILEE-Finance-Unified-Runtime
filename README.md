# AILEE Finance Unified Runtime

## Project Scope and Builder Responsibilities

AILEE Finance Unified Runtime is an **MIT-licensed, open-source research and engineering foundation** for deterministic governance, decision validation, risk evaluation, and auditable algorithmic trading controls. It is **not an out-of-the-box, independently validated autonomous trading agent**.

The repository includes optional reference components, execution adapters, plugins, and trading runners for experimentation and integration. Their inclusion, successful builds, passing tests, or configured safety controls do not establish production readiness or independent validation of an end-to-end trading system.

Cloners and builders are responsible for their own market data, models, brokerage integrations, execution implementation, security, testing, and operational and applicable regulatory validation. This includes validating any bundled components they choose to use in their intended environment before deploying them.

Reliability, safety, determinism, and performance statements below describe design goals, documented component contracts, or results under specified test conditions; they do not guarantee trading outcomes, uninterrupted operation, or regulatory compliance. The software remains provided "AS IS" under the [MIT License](LICENSE).

Historical benchmark and simulation figures are retained as research records.
Their original hardware, compiler, complete workload, and raw measurement
artifacts are not consistently available, and they have not been independently
reproduced as current release results. They are not operating guarantees or
profitability evidence.

Clone: `git clone https://github.com/dfeen87/AILEE-Finance-Unified-Runtime.git && cd AILEE-Finance-Unified-Runtime`
Docker: `docker-compose up --build`
Dockerfile: build with `docker build -t ailee-finance-unified-runtime:26.0.0 .`, then run with `docker run --rm ailee-finance-unified-runtime:26.0.0`.
Without Docker: follow the isolated [Quick Start](QUICKSTART.md). Security reports: see [SECURITY.md](SECURITY.md).

> Mitigating Risk and Sustaining Growth Software

**A Research and Engineering Foundation for Algorithmic Governance and Risk Validation**

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://en.cppreference.com/w/cpp/20)
[![Platform](https://img.shields.io/badge/platform-support%20varies%20by%20component-lightgrey.svg)](#platform-support)

[![Status](https://img.shields.io/badge/status-deployment%20validation%20required-yellow.svg)]()
[![Version](https://img.shields.io/badge/version-26.0.0-blue.svg)]()
[![CI](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/actions/workflows/ci.yml/badge.svg)](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/actions/workflows/ci.yml)

[Release History](#versioning-and-release-notes) • [Quick Start](QUICKSTART.md) • [Examples](#integration-example) • [Research Paper](https://www.linkedin.com/pulse/how-algorithmic-software-improved-aille-don-feeney-6izve/)

<img src="bull/america.jpeg" width="420">


---

## v26.0.0 — Foundational Integrity (release candidate)

This candidate strengthens cycle-bound execution authorization, governance and
replay boundaries, audit evidence, native and Python integration contracts,
and SDK delivery. The expanded CI architecture adds adversarial contracts,
native sanitizers, cross-language differential tests, seeded fuzzing, and
selected mutation checks alongside existing regression and integration tests.
See the [native sanitizer workflow](.github/workflows/native-adversarial.yml)
and [adversarial verification workflow](.github/workflows/adversarial-contracts.yml).

This source candidate is not yet a published release or updater artifact.
Independent integration and deployment validation remain required.

---

## v25.0.2 — Dependency Security & Runtime Maintenance (released December 1, 2026)

This maintenance release updates SimpleJSON, setuptools, CMake, PyYAML, and
Matplotlib dependency requirements. The release description reports no intended
changes to governance algorithms, execution authority, mathematical contracts,
or runtime architecture.

[v25.0.2 was published as a GitHub release](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/releases/tag/V25.0.2).
It does not establish an updater payload, validated broker deployment, or
production certification. Current branch changes remain unpublished.

---

## v25.0.1 — Foundation Integrity (released November 19, 2026)

- Native standalone synchronization seeds its initial timestamp from the system
  clock's Unix epoch. Subsequent ticks retain their existing deterministic cadence;
  an invalid or unrepresentable initial timestamp follows the existing rejection path.
- Python volume-audit records are checked for unambiguous JSON object members and
  finite numeric representations before logging or appending. Valid record bytes
  and the audit schema are unchanged; failures retain the existing rollback and lockout.

[v25.0.1 was published on November 19, 2026](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/releases/tag/v25.0.1). This source release does not by itself establish a published updater artifact, validated broker deployment, or production certification.

---

## v25.0.0 — Trust Layer Integrity

This major version aligns the active distribution and runtime version metadata with
PR #108's intentional execution-contract changes. The Trust Layer comparison and
hardening pass adds finite evidence validation, bounded SELL decisions, replay and
configuration integrity, durable broker intent journaling and recoverable native
audit records. Non-mock execution requires explicit bounded BUY LIMIT orders and
an adequately durable private journal; unknown broker outcomes are not reported
as fills. The canonical [sampled mathematical engine](docs/MATHEMATICAL_ENGINE.md)
produces deterministic evidence but **does not authorize trading**.

Read the [v25 release candidate contract](docs/releases/25.0.0-trust-layer-integrity.md),
[hardening verification report](docs/releases/trust-layer-finance-hardening.md)
and [execution migration guide](docs/releases/execution-integrity-hardening.md).
**v25.0.0 was [published on November 3, 2026](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/releases/tag/v25.0.0).**
Independent integration review and deployment validation are still required;
no live broker, fill reconciliation, regulatory or production certification is claimed.

---

## v24.0.0: BEDROCK Engineering Baseline

Version 24.0.0 preserves the existing layered architecture while making foundational
configuration, atomicity, and trust-evidence guarantees explicit. Configuration
updates are validate-before-commit operations, numerical safety settings must be
finite and within their documented domains, and malformed trust/manipulation evidence
cannot enable bullish execution behavior. CI executes both the complete Python suite
and the compiled C++ regression suite. See the
[24.0.0 BEDROCK release contract](docs/releases/24.0.0-bedrock.md) for compatibility,
failure semantics, and real-world validation boundaries.

[Post-BEDROCK Pass C](docs/releases/24.0.0-post-bedrock-pass-c.md) corrects the
Alpaca adapter's HTTPS transport and verifies certificate rejection using local
simulated adapters. This does not certify live execution: the v24-era Python volume-execution behavior and broker response/replay semantics
required additional validation, while audit recovery still had documented gaps.
Subsequent improvements are described in the v25.0.0, v25.0.1, and v25.0.2
sections above. Maintained native targets and the installed CMake SDK require
C++20. Historical compliance and production-readiness statements below are not
evidence of regulatory approval.

---

## Current Engineering Snapshot (v26.0.0)

AILEE Finance has progressed from an early model-signal and five-stage decision concept into a layered research runtime with native C++, Python, integration interfaces, reproducible tests, and explicit governance boundaries. The **five-stage decision flow** below describes a conceptual entry point, not the full scope of the current layered implementation.

- **Validated decision boundaries:** Finite and typed financial evidence checks, bounded SELL and fallback decisions, and fail-closed responses to malformed inputs. [v25 engineering record](docs/releases/25.0.0-trust-layer-integrity.md).
- **Atomic configuration:** Validate-before-commit updates preserve prior state when proposed configurations are invalid. [BEDROCK contract](docs/releases/24.0.0-bedrock.md).
- **Constrained execution interfaces:** Non-mock adapter requests require explicitly bounded BUY LIMIT intent and durable identity journaling; unknown broker outcomes remain reserved rather than being represented as confirmed fills. These are component contracts, not proof of live execution safety. [Execution-integrity guide](docs/releases/execution-integrity-hardening.md).
- **Auditable evidence:** Native audit-chain recovery, deterministic replay safeguards, and versioned `ailee-delta-v/v1` mathematical evidence, which remains **non-authorizing**. [Mathematical evidence contract](docs/MATHEMATICAL_ENGINE.md).
- **Synchronization and audit-record correctness:** v25.0.1 added checked Unix-epoch initialization for native standalone ticks and strict JSON audit validation before logging or append.
- **Verification and distribution:** CI exercises Python tests (including optimized mode), native/CMake trust-boundary tests, SDK consumer relocation, C++ regression tests, deterministic simulation, and REST lifecycle checks. [Workflow](.github/workflows/ci.yml).

These are documented source-level engineering capabilities and tested behaviors within specified environments. **They do not establish forecasting accuracy, profitability, independent live-broker validation, regulatory compliance, or production readiness.**

---

## Table of Contents

- [Project Scope and Builder Responsibilities](#project-scope-and-builder-responsibilities)
- [Current Engineering Snapshot (v26.0.0)](#current-engineering-snapshot-v2600)
- [The Problem: Algorithmic Fragility](#the-problem-algorithmic-fragility)
- [The Solution: AILLE Framework](#the-solution-aille-framework)
- [Historical Simulation and Benchmark Results](#historical-simulation-and-benchmark-results)
- [Architecture: Five Layers of Safety](#architecture-five-layers-of-safety)
- [v17.0.0: Unified Cohesive Runtime & Resiliency Engine (Layer 19)](#v1700-unified-cohesive-runtime--resiliency-engine-layer-19)
- [v16.0.0: WaveNativeFinanceStream (WNFS) Streaming Ingestion (Layer 18)](#v1600-wavenativefinancestream-wnfs-streaming-ingestion-layer-18)
- [v13.0.0: Real-Time Market Condition Intelligence & Anomaly Detection (Layer 16)](#v1300-real-time-market-condition-intelligence--anomaly-detection-layer-16)
- [v15.0.0: Structural-Stress Indicators, Regime Diagnostics & StressRegimePayload](#v1500-structural-stress-indicators-regime-diagnostics-and-stressregimepayload)
- [v14.0.0: Real-Time Chart Intelligence & Environment Diagnostics Subsystem (Layer 17)](#v1400-real-time-chart-intelligence--environment-diagnostics-subsystem-layer-17)
- [v12.0.0: Optional Autonomous Trade Execution Plugin & Governance](#v1200--optional-autonomous-trade-execution-plugin--governance)
- [v11.0.0: Deterministic Governance Stack (Layers 8–16)](#v1100--deterministic-governance-stack-layers-816)
- [Technical Specifications](#technical-specifications)
- [Optional Performance Layer](#optional-performance-layer)
- [Use Cases](#use-cases)
- [Integration Options](#integration-options)
- [Trading Platforms and Paper Trading](#trading-platforms-and-paper-trading)
- [Integration Example](#integration-example)
- [Plugin Ecosystem](#plugin-ecosystem)
- [Why AILLE Works: The Science](#why-aille-works-the-science)
- [Implications for Financial Markets](#implications-for-financial-markets)
- [Academic Foundation](#academic-foundation)
- [Deployment Guide](#deployment-guide)
- [Test Plan and Benchmarking](#test-plan-and-benchmarking)
- [Continuous Integration](#continuous-integration)
- [Compliance and Regulatory](#compliance-and-regulatory)
- [Configuration Guide](#configuration-guide)
- [Limitations and Disclaimers](#limitations-and-disclaimers)
- [Deterministic Advisory Layer Overview](#deterministic-advisory-layer-overview)
- [Multi-Asset Advisory Architecture Diagram](#multi-asset-advisory-architecture-diagram)
- [Deterministic Engineering Principles](#deterministic-engineering-principles)
- [Why 64 Bytes?](#why-64-bytes)
- [Module Contract Specification](#module-contract-specification)
- [MacroSignal Governance](#macrosignal-governance)
- [Deterministic Test Suite](#deterministic-test-suite)
- [Versioning and Release Notes](#versioning-and-release-notes)
- [Design Philosophy](#design-philosophy)
- [Enterprise Integration](#enterprise-integration)
- [Roadmap](#roadmap)
- [Philosophical Note](#philosophical-note)
- [Citation](#citation)
- [Support and Contact](#support-and-contact)
- [Acknowledgments](#acknowledgments)
- [Enterprise Consulting and Integration](#enterprise-consulting-and-integration)
- [Contributing](#contributing)

---

## The Problem: Algorithmic Fragility

Traditional AI and machine learning systems fail catastrophically under stress:

- ❌ **Flash crashes** from unchecked algorithmic decisions
- ❌ **Brittle failures** when encountering unexpected inputs
- ❌ **No accountability** when systems make errors
- ❌ **Catastrophic outliers** that destroy months of gains in seconds

**In 2025, over 80% of trading volume is algorithmic. Yet most systems have no safety mechanism.**

---

## The Solution: AILLE Framework

AILLE introduces a **five-stage decision architecture** that transforms algorithmic risk from an unpredictable liability into a managed, measurable advantage.

### Core Innovation

```
Traditional Algorithm          AILLE Framework
─────────────────────         ─────────────────────────────────
Model → Output                1. Model Layer (Multiple Sources)
       ↓                               ↓
   [CRASH]                     2. Safety Layer (Confidence Filter)
                                       ↓
                               3. Consensus Layer (Agreement Check)
                                       ↓
                               4. Fallback Mechanism (Stability Controls)
                                       ↓
                               5. Final Decision (Auditable Output)
```

**Design goal:** Controlled fallback during supported model failures and invalid-input conditions; resilience to market events and operational faults requires deployment-specific validation.

---

## Historical Simulation and Benchmark Results

The figures in this section are **historical v4.1–v8.4 simulation and benchmark observations**, retained for project history. They are **not current-release performance measurements**, independently validated live-trading results, expected returns, or guarantees of safety or profitability. The original workload, hardware, compiler, and measurement artifacts are not established here.

### Simulation Results (2000 Timesteps, Seed 7, Optimized Hyperparameters)

| Metric | Naive Algorithm | Baseline AILLE | Optimized AILLE (v4.1.0) | Multiplier / Gain vs. Baseline |
|--------|-----------------|----------------|--------------------------|--------------------------------|
| **Total Return** | 2,167,935,197.93% | 54,591.88% | **255,137.12%** | **4.67x increase** |
| **Annualized Return** | 740.12% | 121.30% | **168.70%** | +47.40pp |
| **Sharpe Ratio** | 11.611 | 6.074 | **7.023** | **+15.6% Sharpe improvement** |
| **Max Drawdown** | 1.40% | 1.63% | **1.24%** | **-0.39pp lower drawdown** |
| **Volatility** | 18.55% | 13.24% | **14.24%** | Controlled risk profile |
| **Worst Daily Loss** | -0.88% | -0.87% | **-0.87%** | Equalized lower tail risk |
| **Turnover** | 1,725.66 | 718.38 | **872.52** | High-efficiency execution |
| **Catastrophic Trades** | 0 | 0 | **0** | Zero failure breaches |

*\*Optimized AILLE achieves a massive 4.67x return expansion over the baseline AILLE implementation while simultaneously lowering maximum drawdown to 1.24% and maintaining superior safety guardrails.*

### Key Findings

1. **Massive 4.67x Return Acceleration**: Under optimized parameters, AILLE Framework's total return escalates from 54,591.88% to 255,137.12% on Seed 7.
2. **Reduced Portfolio Drawdown**: Max drawdown drops from 1.63% to 1.24% (-24% relative reduction), demonstrating robust tail-risk protection.
3. **Sharpe Ratio Optimization**: Risk-adjusted performance increases to 7.023 (a 15.6% improvement over baseline AILLE).
4. **Enhanced Stability & Lower Volatility**: Compared to the Naive algorithm, Optimized AILLE operates with significantly lower volatility (14.24% vs 18.55%) and half the turnover (872.52 vs 1725.66), preserving safety guarantees.

### After V8.4 Release: Performance Summary

🚀 Performance Gains:

Optimized Fallback & Confidence Model
AILEE now uses a dynamic fallback scaling architecture:
fallback_position_scale=α⋅MA(confidence)+β
Clamped to:
0.1≤fallback_position_scale≤0.5

This upgrade dramatically improves AILLE’s ability to capture high‑opportunity regimes while maintaining strict risk controls.

Winning Parameter Set (Simulation Results)
Through static + dynamic optimization and grid‑search tuning:
fallback_position_scale = 0.1
min_confidence_threshold = 0.2
grace_confidence_threshold = 0.1
Measured Gains
- **Total Return Increase**: Total return increased by 4.67× on Seed 7 (from 54,591.88% to 255,137.12%).
- **Drawdown Reduction**: Drawdown reduced from 1.63% to 1.24% (-24% lower maximum drawdown).
- **Average Sharpe Ratio**: Average Sharpe ratio across all representative seeds improved from 5.948 to 7.055 (+18.61% optimization gain).
  - Seed 7: 6.074 → 7.023 (+15.62%)
  - Seed 42: 5.765 → 6.837 (+18.59%)
  - Seed 100: 5.845 → 6.947 (+18.85%)
  - Seed 2026: 6.106 → 7.413 (+21.41%)
- **Zero Catastrophic Breaks**: Retained 0 catastrophic trades across the tested seeds; this observation does not establish absolute protection.

These improvements were confirmed through out‑of‑sample testing, stress scenarios, and multi‑seed robustness checks.

🛡️ Stability Improvements:

C++ Engine Structural Fixes
V8.4 resolves several long‑standing structural issues in aille.hpp:
Empty struct definitions replaced with proper forward declarations
Advisory functions declared for out‑of‑line .cpp implementation
News‑provider plugin header errors resolved
AuditLogger::logDecision default‑parameterized for backward compatibility
Makefile updated to compile and link all required components
Result
100% clean compilation
test_suite passes all unit tests
demo executes without warnings or linkage issues
Runtime Consistency

The optimized simulation logic has been fully ported into the C++ runtime:
Dynamic fallback scaling implemented in AILLEEngine

Updated confidence thresholds
Updated advisory blending logic
Updated noise regularization
Updated tracking buffers for confidence metrics
Updated default‑value checks in unit tests

Configuration Versioning:
AILLE_CONFIG_VERSION = "4.1.0"
This ensures deterministic behavior and traceability across simulation and production.

📊 Verified Improvements:

All gains and stability enhancements were validated through:
Full execution of test_suite (100% pass rate)
Dynamic/optimized simulation runs
Out‑of‑sample segments
High‑volatility and low‑volatility stress tests
Multi‑seed robustness validation
AILEE V8.4 meets and exceeds all targeted improvement thresholds.

Summary:
- **4.67×** total return increase on Seed 7
- **+18.61%** average Sharpe ratio across all seeds (improving to 7.055)
- **Drawdown reduced to 1.24%** (on Seed 7) and lowered across all robust seeds
- Dynamic fallback scaling supported and ready
- Confidence‑weighted exposure control active
- C++ engine fully stabilized
- 100% test suite pass (153/153 tests passing)
- Config version 4.1.0 introduced
- Cross‑runtime consistency achieved

---

## Architecture: Five Layers of Safety

### 1. Model Layer - Multi-Source Prediction
Generate initial signals from multiple independent models:
- Fundamental analysis
- Technical indicators  
- Sentiment analysis
- Liquidity modeling
- Custom ML models

**Each model provides a signal + confidence score.**

### 2. Safety Layer - Confidence-Based Filtering

```cpp
if (confidence < min_threshold) {
    REJECT; // Don't gamble on low-confidence signals
}
else if (confidence < grace_threshold) {
    GRACE_LOGIC; // Extra scrutiny for borderline decisions
}
else {
    PASS_TO_CONSENSUS;
}
```

**Prevents execution of unreliable predictions.**

### 3. Consensus Layer - Agreement Validation

Requires multiple independent models to agree:
- Minimum N models must pass safety (default: 2)
- Directional agreement check (buy vs. sell)
- Weighted averaging of agreeing models

**No single model can force a decision.**

### 4. Fallback Mechanism - Stability Controls

When consensus fails or confidence is insufficient:
- Uses **Rolling Historical Mean** of validated decisions
- Provides conservative, stable position
- Supports continued decision evaluation within documented fallback conditions

**Designed to degrade gracefully under supported model failures; uninterrupted operation is not guaranteed.**

### 5. Final Decision + Audit Trail

Every decision is logged with:
- Timestamp (nanosecond precision)
- Contributing models
- Confidence scores
- Reasoning (human-readable)
- Cryptographic hash (blockchain-style integrity)

**Audit evidence to support accountability and deployment-specific compliance review; regulatory compliance is not certified.**

---

## v17.0.0: Unified Cohesive Runtime & Resiliency Engine (Layer 19)

AILEE Version 17.0.0 introduces **Layer 19: Unified Cohesive Runtime & Resiliency Engine** (`UNIFIED_RUNTIME_V1`), establishing a master orchestration cycle that unifies all 18 layers into a single allocator-free, cache-aligned master execution loop.

### Core Highlights
- **Cohesive Master Execution Cycle**: Deterministically coordinates WNFS streaming transport (Layer 18), Anomaly Detection (Layer 16), Real-Time Chart Intelligence (Layer 17), Cross-Asset Arbitration (Layer 8), Liquidity Routing (Layer 9), Multi-Governor Reconciliation (Layer 10), Portfolio Constraints (Layer 11), Temporal Consistency (Layer 12), Stress Regime Override (Layer 13), Meta-Governance Lock (Layer 14), and Deformable Membrane (Layer 15).
- **Fail-Closed Fault Escalation**: Automatically cascades streaming gaps, out-of-order ticks, or extreme anomaly spikes into Layer 13 Stress Override (CRISIS mode) and Layer 14 Meta-Governance Lock, freezing portfolio exposure and freezing HFT impulses instantly.
- **Historical latency statement (unverified)**: Earlier documentation reported <70 ns p50/p99 native and <7 µs Python measurements. Reproducible workload, hardware, compiler, and raw measurement evidence are not provided; these numbers are not current performance guarantees.
- **Strictly 64-Byte Cache-Aligned Structs**: Zero heap allocations using `alignas(64)` structs (`UnifiedRuntimeState`, `UnifiedRuntimeMetrics`, `UnifiedRuntimeTraceStep`, `UnifiedRuntimeAdvisory`, `UnifiedRuntimeConfig`).
- **Unified Observability & Spire Integration**: Full exposure via `aillee_spire::get_unified_runtime_advisory()`, `aillee_spire::get_unified_runtime_metrics()`, and Python operator `UnifiedRuntimeOperator`.

---

## v16.0.0: WaveNativeFinanceStream (WNFS) Streaming Ingestion (Layer 18)

AILEE Version 18 introduces **Layer 18: WaveNativeFinanceStream (WNFS)** (`WAVE_NATIVE_FINANCE_STREAM_V1`), integrating Wave Native Network (WNN) wave channels as the real-time financial streaming data transport backbone.

### Core Highlights
- **High-Throughput Wave Ingestion**: Direct binary zero-copy struct mapping (`WNFSFrame`), lock-free ring-buffer channels (`WNFSChannel`), and wave phase alignment.
- **Historical latency statement (unverified)**: Earlier documentation reported sub-microsecond latency under high-rate bursts. Reproducible workload, hardware, compiler, and raw measurement evidence are not provided; these numbers are not current performance guarantees.
- **Fail-Closed Multi-Clone Escalation**: Detects sequence gaps, out-of-order frames, and corruption, automatically triggering Layer 13 Stress Override and Layer 14 Meta-Governance Lock.
- **Zero Heap Allocations**: Strictly `alignas(64)` cache-aligned structs (`WNFSFrame`, `WNFSState`, `WNFSAdvisory`, `WNFSObservabilityMetrics`, `WNFSTraceStep`, `WNFSConfig`).

---

## v15.0.0: Structural-Stress Indicators, Regime Diagnostics and StressRegimePayload

AILEE Version 15.0.0 introduces the **Version 15 Expansion** of the AILEE Finance Unified Runtime, introducing allocator-free structural-stress indicators, regime-aware diagnostic modifiers, a 32-byte `StressRegimePayload`, and weakening-environment pattern diagnostic resemblance.

### Core Highlights
- **5 Allocator-Free Structural-Stress Indicators**: `VolatilityInstability`, `LiquidityErosion`, `CorrelationBreakdown`, `BaselineDeterioration`, `StructuralFatigue`.
- **Regime-Aware Diagnostics**: Centralized `RegimeModifier` computing Volatility (Low/Medium/High), Liquidity (Thin/Normal/Deep), and Correlation (Stable/Transitional/Unstable) regimes once per cycle to dynamically scale evaluation thresholds.
- **32-Byte `StressRegimePayload`**: Cache-aligned `alignas(32)` payload bridging stress indicator scores and regime codes with future-proof reserved fields.
- **Weakening Pattern Diagnostic Engine Expansion**: Evaluates `BreakdownLike`, `ExhaustionLike`, and `StressConsolidationLike` structural pattern hints under `PatternHintGroup::StressGroup`.
- **Shared Regime Ring Buffer**: Shared regime-adaptive ring buffers maintaining ring buffer stability across correlated assets without dynamic memory allocation.

---

## v13.0.0: Real-Time Market Condition Intelligence & Anomaly Detection (Layer 16)

AILEE Version 13.0.0 introduces **Layer 16: Real-Time Market Condition Intelligence & Anomaly Detection Subsystem** (`ANOMALY_DETECTION_V1`).

### Core Highlights
- **Multi-Factor Anomaly Detection**: Monitors volatility expansion relative to rolling EWMA baselines, order book L1/L2 depth thinning percentages, and pairwise asset correlation drops (e.g., SPY/QQQ).
- **Strict Non-Directive Safety Posture**: Generates human-readable, cautionary alerts highlighting market conditions (*"Caution: abnormal volatility detected in SPY (3.5x baseline)"*) strictly free from trading recommendations, buy/sell instructions, or allegations of market manipulation.
- **Low-Latency Allocator-Free C++ Core**: Implemented in `extensions/aille_anomaly.hpp/.cpp` using 64-byte cache-aligned structs (`AnomalyState`, `AnomalyAdvisory`, `AnomalyObservabilityMetrics`, `AnomalyTraceStep`, `AnomalyConfig`).
- **Python Kernel Operator**: Implemented in `core/finance_kernel/anomaly_detection.py` with multi-horizon calibration, input validation, and NaN/Inf hardening.
- **Spire Interface & WebSocket Broadcast**: Exposes anomaly state reports via `aillee_spire::get_anomaly_advisory()` and streams live JSON payloads over Spire WebSocket connections.

---

## v12.0.0: Optional Autonomous Trade Execution Plugin & Governance

AILEE Version 12.0.0 introduces an **OPTIONAL** trade execution plugin and autonomous trading daemon designed to translate Volume Advisory Module (VAM) intraday signals on **SPY** and **QQQ** into automated equity trades.

These bundled integration and execution components remain subject to the [project scope and builder responsibilities](#project-scope-and-builder-responsibilities). Paper/live mode options, opt-in flags, and governance checks are component controls, not independent validation of broker behavior, operational reliability, or production readiness. Review the current [execution migration guide](docs/releases/execution-integrity-hardening.md) before using the historical runner examples below.

### Architectural Highlights & Safety Posture
- **Alpaca REST Execution Adapter**: Integrated C++ plugin (`ailee_plugins/plugins/execution/alpaca/AlpacaExecution.cpp/.hpp`) communicating with Alpaca REST v2 endpoints (`/v2/orders`, `/v2/positions`, `/v2/account`) using `cpp-httplib`.
- **Python Execution Operator**: `VolumeExecutionOperator` in `core/finance_kernel/volume_execution.py` following the standard AILEE Finance Runtime Kernel operator pattern.
- **High-Frequency AILEE MATH Impulse Engine**: Continuous micro-tick price action & volume analysis evaluating impulse velocity $\Delta v$ for execution speed through the Governance pipeline:
  $$\Delta v = I_{sp} \cdot \eta \cdot e^{-\alpha v_0^2} \int_0^{t_f} \frac{P_{input}(t) \cdot e^{-\alpha w(t)^2} \cdot e^{2 \alpha v_0} \cdot v(t)}{M(t)} \, dt$$
  where $I_{sp} = 1.0$, efficiency $\eta = 0.95$, attenuation $\alpha = 0.1$, micro-tick interval $dt = 0.001\text{s}$ (1 ms resolution), and dynamic liquidity mass floor $M(t) \ge 10^{-6}$.
- **Fail-Closed Credential Guards**: Requires valid environment variables (`ALPACA_API_KEY_ID`, `ALPACA_SECRET_KEY`). If credentials are missing/malformed and mock mode is not explicitly enabled, execution fails closed and no orders are submitted.
- **Paper Trading Default**: Defaults to Alpaca paper trading (`https://paper-api.alpaca.markets`). Live trading mode (`--mode=live`) requires an explicit CLI flag *and* `--confirm-live` safety confirmation.
- **Controlled Bullish Bias (Enabled / ON by Default)**: Integrates a safety-gated directional acceleration layer across C++ and Python execution kernels. Applies pre-physics signal input multipliers (`1.05x` price/volume inputs), post-$\Delta v$ execution weight scaling (`1.10x`), and dynamic SELL ceiling adjustments (`0.80x`), all strictly gated by safety rules (`trust_score >= 0.70`, `manipulation_score <= 0.30`, and drawdown state checks). Controlled Bullish Bias is **ON by default**, with an optional CLI flag (`--disable-bullish` or `--disable-bullish-bias`) or YAML configuration setting (`enabled: false`) to turn it OFF.
- **Multi-Layer Risk & Lockout Controls**:
  - **Opt-In Flag**: Auto-execution is disabled by default (`--enable-auto-execute` required). High-frequency mode requires explicit opt-in (`--enable-hft`).
  - **Drawdown limitation**: `--max-drawdown-pct` observes only an in-process peak-equity value; it is not a durable daily baseline or restart-safe lockout. Non-mock auto-execution is disabled until those semantics and authoritative equity state are implemented and verified.
  - **Signal Hysteresis / Debouncing**: Requires signals (`CONTRARIAN_BUY`, `GROWTH_BUY`, `RISK_REDUCE`) to persist for $N$ consecutive bars (default `--hysteresis=2`) before placing orders.
  - **Structured JSON Audit Logging**: Writes append-only, schema-stable execution records (`volume_trader_audit.log`) containing timestamp, price, signal breakdown, risk score, HFT impulse $\Delta v$, order details, and broker response IDs.

### Controlled Bullish Bias Layer
The Controlled Bullish Bias layer introduces safety-gated acceleration for upward-trending volume signals:
- **Default Status**: **ON / Enabled by default** across C++ (`ailee::HFTBiasConfig`) and Python (`VolumeExecutionOperator`, `IntradayVolumeAdvisory`, `AileeFinanceDomain`).
- **Gating Safety Rails**:
  - `trust_score >= 0.70`
  - `manipulation_score <= 0.30`
  - Daily drawdown limits not breached or near breach
  - Level 3 protective mode override (restores standard 10% protective sell ceiling)
- **Multipliers & Scaling**:
  - Pre-physics price input multiplier: `1.05x`
  - Pre-physics volume mass multiplier: `1.05x`
  - Post-$\Delta v$ execution weight scaling: `1.10x`
  - SELL ceiling factor: `0.80x`
- **Disabling / Toggling Options**:
  - CLI flag: `--disable-bullish` or `--disable-bullish-bias`
  - Configuration (`ailee_hft_config.yaml`): `hft_bias.enabled: false`
  - Python kwargs: `hft_bias_config={"enabled": False}`

### Standalone Runners
- **C++ Execution Daemon**:
  ```bash
  # Dry-run analysis mode (Controlled Bullish Bias ON by default)
  ./examples/volume_auto_trader --symbol=SPY

  # Paper trading mode with auto-execution
  ./examples/volume_auto_trader --enable-auto-execute --mode=paper --symbol=SPY --max-position-usd=10000

  # High-frequency analysis mode with auto-execution
  ./examples/volume_auto_trader --enable-auto-execute --enable-hft --hft-frequency-hz=1000 --symbol=SPY

  # Option to turn Controlled Bullish Bias OFF
  ./examples/volume_auto_trader --enable-auto-execute --disable-bullish --mode=paper --symbol=SPY
  ```
- **Python Runner**:
  ```bash
  # Python runner (Controlled Bullish Bias ON by default)
  PYTHONPATH=. python3 simulations/run_volume_trader.py --enable-auto-execute --enable-hft --mode=paper --symbol=QQQ

  # Option to turn Controlled Bullish Bias OFF
  PYTHONPATH=. python3 simulations/run_volume_trader.py --enable-auto-execute --disable-bullish --mode=paper --symbol=QQQ
  ```

### v5.0.0 SELL-Side Governance Framework
Complementing existing BUY-side safeguards, AILEE Finance introduces trust-governed, manipulation-resistant SELL operations:
- **SELL Intent Validation**: Validates market context, liquidity levels, and intent flags before processing SELL triggers (`validate_sell_intent`).
- **Dynamic SELL Ceilings**: Restricts allowable position liquidation quantities dynamically according to trust level:
  - **Level 0**: Up to **100%** position size (High Trust, Low Manipulation, High Consensus)
  - **Level 1**: Up to **60%** position size (Moderate High Trust)
  - **Level 2**: Up to **30%** position size (Moderate Trust)
  - **Level 3**: Up to **10%** position size (Protective Mode / Low Trust)
- **Anti-Manipulation SELL Heuristics**: Active detection of spoofed bids, collapsing bid-side liquidity, MEV activity, and abnormal spread widening (`detect_sell_manipulation`).
- **Grace-Layer Volatility Tolerance**: Automatically reduces sell quantities or applies tranche dampening when market volatility is temporarily elevated (`grace_layer_sell_adjustment`).
- **Multi-Feed Consensus Validation**: Validates price agreement and confidence metrics across multiple independent data feeds (`consensus_validation`).
- **Structured SELL Audit Logging**: Writes real-time JSON execution records to `logs/ailee_finance_sell_audit.log`.
- **C++ Governor Adapter**: C++ bridge interface (`include/ailee_finance_governor.hpp` and `src/ailee_finance_governor.cpp`) mapping `RawSellSignals` to Python pipeline evaluations with standalone C++ fallback protection.

## v11.0.0: Deterministic Governance Stack (Layers 8–15)

AILLEE Version 11.0.0 formally introduces the fully deterministic, allocator-free **Deterministic Governance Stack** with Layer 15 UFO Deformable Membrane Governance and Lyapunov reconciliation, as well as the Intraday Volume Advisory Contrarian Oversold Buy Signal Engine for SPY and QQQ.

- **Layer 8 — Deterministic Cross‑Asset Arbitration**
  Fixed-size, allocator-free arbitration engine that reconciles heterogeneous asset advisories down a versioned priority ladder (`LADDER_V1`) and canonical scaling rules (`SCALING_RULESET_V1`) without generating new market beliefs.

- **Layer 9 — Deterministic Liquidity Routing**
  A deterministic 4-stage pipeline (movable liquidity calculation, routing table evaluation, target blockage/fallback resolution, and asset/portfolio-level shock bounds clamping) designed to route asset liquidity under varying stress conditions.

- **Layer 10 — Multi‑Governor Reconciliation Engine**
  A deterministic, allocator-free multi-governor proposal reconciliation engine enhanced with UFO's Lyapunov-style tension/stability principles that resolves conflicting recommendations across a static, versioned priority hierarchy (`GOVERNOR_LADDER_V1`) using override rule matrices.

- **Layer 11 — Deterministic Portfolio‑Wide Constraint Engine**
  The final deterministic, allocator-free guardrail post-governor reconciliation enforcing max-exposure clamping, sector caps, pairwise correlation dampening, and risk-budget limits in a deterministic 4-stage pipeline.

- **Layer 12 — Deterministic Temporal Consistency Guard**
  A time-domain guardrail enforcing portfolio stability across timesteps using a zero-drift expectation baseline, drift clamping, and step-halving oscillation dampening to prevent silent drift and feedback loops.

- **Layer 13 — Deterministic Stress‑Regime Override**
  AILEE's crash-mode governor sitting above Layers 8-12 that applies hard overrides (deterministic exposure freezes, crash dampening scaling, and fallback baseline compression) when entering defined stress regimes (`STRESS` or `CRISIS`).

- **Layer 14 — Deterministic Meta‑Governance Lock**
  The final deterministic meta-guard sealing the entire AILEE Finance Runtime with an allocator-free machine that reconciles and locks all prior normal, constraint, stress, temporal, and routing states, validating consistency to set `EXECUTION_READY`.

- **Layer 15 — Deterministic Deformable Membrane & Compute-Aware Governor**
  UFO-inspired deformable radial membrane modeling allocation as a live polar geometry surface with 12 facet strings. Monitors operational costs (latency, REST/WebSocket load, model cost) and enforces a Bounded Compute Envelope clamp under system stress.

- **Layer 16 — Deterministic Anomaly Detection & Market Condition Layer**
  Real-time, allocator-free market condition monitoring layer evaluating volatility expansion, order book depth thinning, and correlation breakdowns. Emits non-directive cautionary advisories over Spire WebSockets and structured audit logs.

### Deterministic Governance Stack Specifications (Layers 8–16)

To guarantee absolute binary stability, predictable cache locality, and zero heap fragmentation across all platforms, every core algorithm in Layers 8–14 is designed as a pure functional pipeline operating over strictly aligned, fixed-size **64-byte structs** (`alignas(64)` and `static_assert(sizeof(...) == 64)`).

#### 1. Layer 8 — Deterministic Cross-Asset Arbitration
* **Core Function:** `arbitrate(...)` — Pure functional cross-asset resolver mapping advisories to a single decision vector.
* **64-byte Structs:**
  * `Advisory` — Atomic representation of an asset-level advisory input.
  * `AllocationDecision` — Contains the deterministic allocated fraction for a single asset.
  * `ArbitrationTraceStep` — Trace record containing log and weighting details for a ladder stage.

#### 2. Layer 9 — Deterministic Liquidity Routing
* **Core Function:** `route_liquidity(...)` — Resolves and executes step-wise liquidity transfers between assets under varying stress indices.
* **64-byte Structs:**
  * `LiquidityCap` — Max inflow/outflow limits per asset under a given stress level.
  * `RoutingRule` — Describes primary and fallback routing targets and ratios.
  * `ShockBounds` — Caps on step-wise asset-level and portfolio-level shifts.
  * `CrossAssetDecision` — Opaque container holding current and target asset allocation ratios.
  * `StressProfile` — Stores composite volatility, drawdown, and correlation metrics.
  * `LiquidityState` — Asset-level active value and block/freeze flags.
  * `LiquidityFlow` — Specific routed amount from source asset to target asset.
  * `RoutingTraceStep` — Record logging proposed flow, actual flow, and any blockage reasons.
  * `RoutingResult` — Summary containing final total shift value and active flow count.

#### 3. Layer 10 — Multi-Governor Reconciliation Engine
* **Core Function:** `reconcile_governors(...)` — Reconciles diverging proposals across a static hierarchy.
* **64-byte Structs:**
  * `GovernorProposal` — Target allocation proposed by a single specialized governor.
  * `GovernorDecision` — Resolved decision value and active governor category.
  * `ReconciliationTraceStep` — Log step detailing applied clamps, vetos, or passes.
  * `ReconciliationResidual` — Calculated L1 tension distance for a single asset.
  * `ReconciledResultSummary` — Portfolio-level residual sum and total trace count.

#### 4. Layer 11 — Deterministic Portfolio-Wide Constraint Engine
* **Core Function:** `apply_portfolio_constraints(...)` — Ultimate multi-stage constraint guardrail.
* **64-byte Structs:**
  * `ConstraintRule` — Individual asset directional and absolute exposure caps.
  * `SectorDefinition` — Proportional scale cap for defined asset sectors.
  * `CorrelationProfile` — Pairwise correlation coefficient between asset pairs.
  * `RiskBudget` — Portfolio-wide maximum linear risk budget limit.
  * `AssetAllocation` — Contains asset ID, allocated ratio, and individual risk score.
  * `ConstraintTraceStep` — Trace step for exposure, sector, correlation, and risk budget stages.
  * `ConstraintResultSummary` — Captures remaining violations and final portfolio risk.

#### 5. Layer 12 — Deterministic Temporal Consistency Guard
* **Core Function:** `enforce_temporal_consistency(...)` — Prevents sudden allocation shifts, circular loops, and drift.
* **64-byte Structs:**
  * `TemporalState` — Asset tracking history covering consecutive frames.
  * `TemporalResidual` — Deviation of final allocations from zero-drift expectation baseline.
  * `TemporalTraceStep` — Log step detailing drift clamps and oscillation dampening.
  * `TemporalPortfolioState` — Tracks accumulated temporal residual sum and portfolio risk.

#### 6. Layer 13 — Deterministic Stress-Regime Override
* **Core Function:** `apply_stress_regime_override(...)` — Applies de-risking and compression overrides during distress.
* **64-byte Structs:**
  * `StressOverrideRules` — Parameter threshold and scaling factor settings.
  * `SafeBaseline` — Asset baseline allocation targets for crisis overrides.
  * `StressTraceStep` — Record capturing applied freezes, dampening, and fallbacks.
  * `StressPortfolioState` — Composite metric profiles driving stress level escalations.

#### 7. Layer 14 — Deterministic Meta-Governance Lock
* **Core Function:** `apply_meta_governance_lock(...)` — Sealing guard verifying absolute consistency and readiness.
* **64-byte Structs:**
  * `MetaGovernanceState` — Snapshot of risk, residual sum, and execution readiness.
  * `MetaGovernanceTraceStep` — Detailed failure modes (e.g., governor conflict, temporal inconsistency, constraint violation, or missing overrides).

#### 8. Layer 15 — Deterministic Deformable Membrane & Compute-Aware Governor
* **Core Function:** `evaluate_membrane_governance(...)` — Evaluates polar membrane geometry, V-channel routing, Letter-Depth state transition, and compute stress limits.
* **64-byte Structs:**
  * `MembraneState` — 12-facet activation state, base radius, and tension.
  * `MembraneMetrics` — Computed asymmetry, curvature, tension, and Lyapunov energy metrics.
  * `ComputeEnvelopeState` — Input latency, load, model cost, and dynamic exposure clamp.
  * `MembraneTraceStep` — Trace step logging transition symbol (L.D.E.) and details.

#### 9. Layer 16 — Deterministic Anomaly Detection & Market Condition Layer
* **Core Function:** `evaluate_anomaly_advisory(...)` — Evaluates volatility expansion, depth thinning, and correlation breaks.
* **64-byte Structs:**
  * `AnomalyState` — Input price, volume, depth, EWMA/baseline volatility, and correlation.
  * `AnomalyAdvisory` — Non-directive active anomaly flags, expansion ratios, and severity score.
  * `AnomalyObservabilityMetrics` — Observability metrics for export planes.
  * `AnomalyTraceStep` — Trace record containing nanosecond timestamp, symbol ID, and metrics.
  * `AnomalyConfig` — Sensitivity thresholds and multi-bar debounce targets.

---

## Technical Specifications

### Performance Characteristics

| Metric | Value |
|--------|-------|
| **Decision latency** | No repository-wide latency guarantee; results depend on workload, compiler, hardware, and build configuration. |
| **Memory footprint** | No repository-wide measured bound is established. |
| **Thread safety** | Component-specific; consult each public API's synchronization and lifecycle contract. |
| **Native language standard** | C++20 for maintained Make/CMake targets. |
| **Compiler/platform matrix** | Linux is exercised in CI; complete macOS and Windows support is not established. |

### Build Requirements

- C++20-compatible compiler and standard library
- CMake 3.15 or newer for the installed SDK
- Optional networking and simulation components require additional declared dependencies

Use the maintained [Quick Start](QUICKSTART.md) and CMake consumer instructions
instead of the obsolete single-file compilation command.

### Platform support

The Python package and native SDK have different platform boundaries. CI
currently validates Linux; this is not evidence that every optional integration
works on macOS or Windows. In particular, native durable audit persistence is
unsupported on Windows. Do not rely on that capability on Windows or infer
cross-platform persistence parity from a successful compile.

---


## Performance research proposals

The repository does not implement the proposed IPC, SIMD, FPGA, or ASIC
interfaces described in the [performance-layer research note](docs/architecture/performance_layer.md).
They are not integration options or verified acceleration capabilities.
Current performance evidence is workload-specific; no repository-wide latency,
memory, or throughput guarantee is established.

## Use Cases

### Quantitative Trading
- High-frequency trading (HFT)
- Statistical arbitrage
- Market making
- Portfolio optimization

### Risk Management
- Pre-trade risk checks
- Position sizing validation
- Exposure monitoring
- Stress testing

### Algorithmic Execution
- VWAP/TWAP strategies
- Smart order routing
- Dark pool execution
- Liquidity-seeking algorithms

### Research & Development
- ML model validation
- Strategy backtesting
- Parameter optimization
- Performance attribution

---

## Integration Options

### Option 1: Direct C++ Integration

```cpp
#include "aille.hpp"

AILLE::AILLEEngine engine;
std::vector<AILLE::ModelSignal> signals = get_your_model_predictions();
AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());
```

### Option 2: REST API Integration

For multi-language environments or microservices:

**1. Start the REST API server:**
```bash
./setup_rest_api.sh  # Download dependencies
make rest_api_server
./rest_api_server    # Runs on 127.0.0.1:8080 (loopback only)
```

**2. Make HTTP requests from any language:**
```python
import requests

response = requests.post("http://localhost:8080/api/decision",
    json=[
        {"value": 0.05, "confidence": 0.85, "model_id": 0},
        {"value": 0.03, "confidence": 0.72, "model_id": 1}
    ])
decision = response.json()
```

**See [REST API Documentation](docs/api/REST_API.md) for complete details.**

---

## Trading Platforms and Paper Trading

AILEE keeps data access, strategy decisions, simulation, and broker execution
separate. Connecting a brokerage account does not turn on automated trading.

| Platform / path | Available integration | Paper-trading behavior |
| --- | --- | --- |
| **Robinhood** | Bundled passive alert example; authenticated MCP data needs a separate host/adapter | A separate local simulator can use Robinhood data with virtual funds. Its fills stay local; the documented MCP exposes previews and real-account orders, not a paper-account mode. |
| **Alpaca** | Bundled C++ execution adapter, subject to the hardened execution contract | Broker-hosted paper trading uses separate credentials and the paper endpoint. Mock simulation and a broker paper account are different modes. |
| **Other trading platforms** | Market-data and execution interfaces for custom adapters | Confirm the provider's sandbox, authentication, data and fill semantics; compatibility is not automatic. |

For an AILEE-controlled simulator, the flow is **validated market data → selected
AILEE strategy and governance → virtual order intent → local fills and audit**.
Manual virtual orders do not demonstrate that AILEE controls the strategy.
The canonical mathematical engine supplies evidence, not execution permission.

Authenticated Robinhood MCP access and an AILEE-controlled paper runner require
a separately configured host, adapter and simulator; they are **not bundled
installers in this repository**. The bundled robinhood-alerts example emits
passive notifications only.

See the [platform flow and integration guide](docs/integrations/trading-platforms.md)
for diagrams, current availability, mode selection and governance boundaries.

---

## Integration Example

### Step 1: Initialize AILLE Engine

```cpp
#include "aille.hpp"

using namespace AILLE;

// Configure safety parameters
AILLEConfig config;
config.min_confidence_threshold = 0.40f;  // Stricter safety
config.min_models_required = 3;           // Require 3 models
config.fallback_window_size = 100;        // Larger stability window

AILLEEngine engine(config);
AuditLogger logger("trading_audit.csv");
```

### Step 2: Gather Model Predictions

```cpp
// Your existing models provide signals
std::vector<ModelSignal> signals;

// Fundamental model
float fundamental_pred = fundamental_model.predict(market_data);
signals.push_back(ModelSignal(fundamental_pred, 0.85f, 0));

// Technical model
float technical_pred = technical_model.predict(price_history);
signals.push_back(ModelSignal(technical_pred, 0.72f, 1));

// Sentiment model
float sentiment_pred = sentiment_model.predict(news_feed);
signals.push_back(ModelSignal(sentiment_pred, 0.68f, 2));
```

### Step 3: Make Validated Decision

```cpp
// AILLE validates across all layers
Decision decision = engine.makeDecision(signals.data(), signals.size());

// Log for compliance
logger.logDecision(decision, "AAPL", "momentum_v2", "trader_001");

// Application hooks below are illustrative, not broker submission methods.
if (decision.status == DECISION_VALID && decision.execution_authorized == 1 &&
    !decision.fallback_used) {
        // Apply downstream sizing, account, consent and durable-intent checks.
        // final_value is a normalized direction, not a dollar amount.
        queue_for_execution_review(decision);
} else if (decision.status == FALLBACK_ACTIVATED) {
        // Fallback is advisory evidence, not execution authorization.
        skip_trade();
        log_warning("Fallback activated: " + decision.reasoning);
} else {
        // A valid status without explicit authorization is advisory only.
        skip_trade();
        log_info("Decision not authorized: " + decision.reasoning);
}
```

---

## Plugin Ecosystem

AILLE is designed to be extended without modifying its core. Four categories of plugin integrate cleanly with the framework:

| Plugin Type | Hook Point | Contract Type |
|-------------|------------|---------------|
| **Market-Data** | Supply signals before `makeDecision()` | `ModelSignal` |
| **Execution** | Consume decisions after `makeDecision()` | `Decision` |
| **Analytics** | Observe decisions passively | `Decision` (read-only) |
| **Trading Alerts** | Emit passive notifications after a decision | `TradingAlert` |

The built-in `extensions/aille_metrics.hpp` (`MetricsCollector`) is a reference
analytics component. Stable C++ interfaces for all four plugin categories live
in `ailee_plugins/`: `IMarketDataSource`, `IExecutionProvider`,
`IAnalyticsObserver` and `ITradingAlertAdapter`, together with the thread-safe
`PluginRegistry` and bundled examples. The REST API provides a separate
integration path for decision evaluation.

**See [docs/api/plugin_guide.md](docs/api/plugin_guide.md) for the complete plugin authoring reference**, including the stable API contract, per-plugin interface requirements, and configuration guidance.

---

## Why AILLE Works: The Science

### Elimination of Brittle Failure

Traditional algorithms halt or crash when encountering:
- Corrupt input data
- Extreme outliers
- Model divergence
- Network latency spikes

**AILLE's fallback mechanism is designed to continue decision evaluation when model consensus fails.** Fallback uses historical decision values within documented conditions; its suitability and operational reliability require validation in the target environment.

### Safety Through Layered Validation

Each layer acts as an independent check:

1. **Safety Layer** screens out unreliable predictions
2. **Consensus Layer** prevents single-model bias
3. **Fallback Layer** catches edge cases

This provides **defense in depth** intended to reduce failure risk; it cannot rule out poor outputs or shared failure modes.

### Transparency & Auditability

Every decision includes:
- Which models contributed
- Why the decision was made
- What the confidence level was
- Whether fallback was triggered

These audit features can support deployment-specific review of obligations under the following frameworks; they do not establish applicability or compliance:
- EU AI Act
- SEC Algorithmic Trading Rules
- MiFID II Transaction Reporting
- Basel III Risk Management

---

## Implications for Financial Markets

The following are research hypotheses and design goals, not established live-market outcomes or guarantees.

### Reduced Systemic Volatility

The Safety and Fallback layers suppress catastrophic algorithmic failures:
- Flash crashes become rare events
- Market microstructure becomes more stable
- Liquidity remains consistent

### Enhanced Market Confidence

When major institutions adopt independently evaluated algorithmic controls:
- Investor trust increases
- Capital flows more freely
- Market efficiency improves

### Sustainable Alpha Generation

The Consensus Layer evaluates model agreement; potential research goals include:
- Higher quality alpha (excess returns)
- More predictable performance
- Less strategy decay over time

**This creates a market environment that favors steady, aggressive growth over chaotic speculation.**

---

## Academic Foundation

AILLE is grounded in:

- **Control Theory**: Feedback mechanisms and stability analysis
- **Byzantine Fault Tolerance**: Agreement protocols in distributed systems
- **Ensemble Learning**: Combining multiple weak learners into strong predictors
- **Financial Risk Management**: VaR, stress testing, and tail risk hedging

### Published Research

**"How Algorithmic Software is Improved by AILLE—Mitigating Risk and Sustaining Growth"**  
Don Michael Feeney Jr., November 2025

📄 [Read Full Paper on LinkedIn]([https://www.linkedin.com/pulse/how-algorithmic-software-improved-aille-mitigating-risk-feeney-jr-egp5c/](https://www.linkedin.com/pulse/how-algorithmic-software-improved-aille-don-feeney-6izve/))

---

## Deployment Guide

This guide covers building and evaluating the foundation. A successful build or release package does not validate an integrated trading system. Builders must independently validate data, brokerage and execution behavior, security, testing, and operational and applicable regulatory requirements for their intended deployment.

### Dependency Preparation (Required)

Before compiling the runtime servers, you must retrieve the external header dependencies. The build system will fail loudly if these are missing:

```bash
# 1. Fetch REST API dependencies (httplib.h)
./setup_rest_api.sh

# 2. Fetch WebSocket and ASIO dependencies (websocketpp, asio)
./setup_websocket.sh
```

### Release build (deployment validation required)

To compile all runtime components, run the unified test suite, and generate a stamped candidate release package (not a production certification):

```bash
# Compile and package everything
make release
```

This target performs the following actions:
1. Validates that all external dependencies are correctly configured in the `external/` directory.
2. Compiles all core runtime binaries: `demo`, `rest_api_server`, `websocket_server`, `dashboard_server`, `benchmark`, and `test_suite`.
3. Automatically runs the complete unit-test suite to check covered framework invariants (the build will abort if any test fails).
4. Populates a fresh `release/` directory containing all compiled binaries.
2. Stamps the current source baseline in `release/VERSION` (containing `26.0.0`); it does not publish a release.

### For Quantitative Researchers

1. **Clone the repository**
   ```bash
   git clone https://github.com/dfeen87/AILEE-Finance-Unified-Runtime
   cd AILEE-Finance-Unified-Runtime
   ```

2. **Retrieve Dependencies and Build Release Package**
   ```bash
   ./setup_rest_api.sh
   ./setup_websocket.sh
   make release
   ```

3. **Run the Benchmark Harness**
   From the release package:
   ```bash
   ./release/benchmark
   ```
   Or build/run standalone:
   ```bash
   make benchmark
   ./benchmark
   ```

4. **Integrate with your models**
   - Replace your decision layer with AILLE
   - Maintain your existing model infrastructure
   - Add audit logging for compliance

### For Trading Desks

The durations, rollout percentages, and monitoring targets below are illustrative planning examples, not sufficient criteria for production readiness.

1. **Sandbox Testing** (Illustrative: 2-4 weeks)
   - Run AILLE in parallel with existing systems
   - Compare decisions and performance
   - Calibrate thresholds for your risk profile

2. **Paper Trading** (Illustrative: 1-2 months)
   - Deploy with simulated execution
   - Validate audit trail generation
   - Stress test with historical extreme events

3. **Production Deployment (only after independent validation)**
   - Gradual rollout (10% → 50% → 100% of volume)
   - Monitor fallback activation rate (target: <5%)
   - Daily compliance reports
   - Real-time performance dashboards

### For Risk Managers

**Key Monitoring Metrics:**
- Fallback activation frequency (should be rare)
- Consensus failure rate (indicates model divergence)
- Confidence score distribution (should be high)
- Catastrophic trade frequency (should approach zero)

**Red Flags:**
- Fallback activation >10% of decisions
- Consensus failure >20% of decisions
- Average confidence <0.5
- Increasing catastrophic trade frequency

---

## Test Plan and Benchmarking

- **Test plan:** See `docs/analysis/validation/test_plan.md` for build, functional, and cleanup steps.
- **Benchmark harness:** Build with `make benchmark` and run `./benchmark [iterations]` to measure decision throughput.
- **Simulation harness:** Run `python3 simulations/aille_simulation.py` for a reproducible synthetic comparison of AILLE vs a naive baseline. See `docs/analysis/validation/simulation.md` for details.

---

## Continuous Integration

The [GitHub Actions CI workflow](.github/workflows/ci.yml) installs declared dependencies, audits dependencies, exercises Python unit/integration tests in normal and optimized modes, builds and verifies a relocated CMake SDK consumer, runs native trust-boundary and C++ regression suites, executes a deterministic simulation, and checks REST startup and lifecycle behavior. Passing CI supports the covered software contracts; it **does not** establish economic correctness, forecasting accuracy, live-broker safety, or production readiness. 

---

## Compliance and Regulatory

### Audit and Compliance Support Features

✅ **Audit Trail**: Every decision is timestamped and logged  
✅ **Reasoning Transparency**: Human-readable explanation for each output  
✅ **Model Attribution**: Tracks which models contributed to decisions  
✅ **Integrity Verification**: Cryptographic hash chain supports detection of changes to recorded audit data\
✅ **Regulatory Reporting**: Automated report generation

### Deployment-Specific Regulatory Review

The following are reference frameworks for review, not claims of certification or compliance. Builders must determine applicability and independently validate their complete implementation and operations against applicable requirements.

- **SEC Rule 15c3-5** (Market Access Rule)
- **MiFID II** (Transaction Reporting)
- **EU AI Act** (High-Risk AI Systems)
- **Basel III** (Operational Risk Management)
- **FINRA Rule 3110** (Supervision)

### Export Audit Data

```cpp
// Generate monthly compliance report
uint64_t start = get_month_start_ns();
uint64_t end = get_month_end_ns();
logger.generateReport("compliance_report_2025_01.txt", start, end);

// Verify audit trail integrity
if (!logger.verifyIntegrity()) {
    alert_compliance_team("Audit trail compromised");
}
```

---

## Configuration Guide

### Conservative Profile (Risk-Averse)

```cpp
AILLEConfig conservative;
conservative.min_confidence_threshold = 0.50f;  // Higher bar
conservative.min_models_required = 3;            // More agreement
conservative.fallback_position_scale = 0.05f;    // Smaller fallback
```

**Use for:** Regulated funds, pension accounts, conservative strategies

### Balanced Profile (Default)

```cpp
AILLEConfig balanced;
balanced.min_confidence_threshold = 0.35f;
balanced.min_models_required = 2;
balanced.fallback_position_scale = 0.10f;
```

**Use for:** General trading, hedge funds, moderate risk tolerance

### Aggressive Profile (Performance-Focused)

```cpp
AILLEConfig aggressive;
aggressive.min_confidence_threshold = 0.25f;     // Lower threshold
aggressive.min_models_required = 2;              // Flexible consensus
aggressive.fallback_position_scale = 0.15f;      // Larger fallback positions
```

**Use for:** High-frequency trading, institutional desks, alpha generation

---

## Limitations and Disclaimers

### What AILLE Is

✅ An MIT-licensed research and engineering foundation\
✅ A decision validation framework  
✅ A risk mitigation system  
✅ An auditability layer  
✅ A fallback and stability-control mechanism\

### What AILLE Is NOT

❌ An out-of-the-box, independently validated autonomous trading agent\
❌ A trading strategy (you provide the models)  
❌ A guarantee of profitability  
❌ A replacement for human oversight  
❌ A substitute for proper backtesting  

### Important Notes

1. **Parameter Sensitivity**: Performance depends on threshold calibration
2. **Model Quality**: AILLE validates decisions, but cannot fix bad models
3. **Market Regime Changes**: Fallback values are historically-derived and may lag regime shifts
4. **Transaction Costs**: Simulations do not include slippage, commissions, or market impact
5. **Deployment Validation Required**: Paper trading is one evaluation stage; it does not establish live execution reliability or production readiness. Builders remain responsible for independent integration, security, testing, operational and applicable regulatory validation.

---

## Deterministic Advisory Layer Overview

AILLEE Version 6.0.0 introduces a fully deterministic, allocator‑free advisory ecosystem spanning five independent modules:

- **BRGAM** — BTC Risk & Growth Advisory  
- **ERGAM** — ETH Risk & Growth Advisory  
- **CRGAM‑X** — Commodity Advisory Modules (OIL, GOLD, SILVER, COPPER, NATGAS, PLATINUM)  
- **FRGAM** — USD‑FOREX Advisory  
- **MSM** — MacroSignal Advisory (global macro governor)
- **VAM** — Intraday Volume Advisory Module with Contrarian Oversold Buy Signal Engine (SPY & QQQ)

These modules operate strictly in the **advisory domain**, not the execution domain. They never place trades, never predict markets, and never interpret raw news. Their sole purpose is to transform structured numeric inputs into deterministic risk and growth posture outputs.

### **Why advisory‑only modules exist**
AILLEE’s core safety architecture requires a hard separation between:

- **Model signals** (untrusted, potentially volatile)  
- **Advisory modules** (trusted, deterministic, allocator‑free)  
- **Safety / Consensus / Fallback layers** (validated decision pipeline)

Advisory modules provide stable, interpretable risk posture information that the engine can use without exposing itself to model fragility.

### **Why they are allocator‑free**
Allocator‑free modules guarantee:

- No heap fragmentation  
- No runtime allocation failures  
- No nondeterministic memory behavior  
- No hidden performance cliffs  

Every advisory module is a pure function over fixed‑size structs.

### **Why they are 64‑byte ABI‑stable**
All advisory structs (State, Advisory, ObservabilityMetrics) are exactly **64 bytes**, ensuring:

- Single cache‑line residency  
- Predictable memory access  
- Cross‑platform binary stability  
- Deterministic struct layout  
- Zero padding surprises across compilers

### **How they integrate into the engine**
Each module provides:

```
evaluate_<module>_advisory(const State&, const SafetyState*) noexcept
```

The engine stores pointers to each module’s State and Advisory structs and calls their evaluation functions inside `makeDecision()`.  
MacroSignal (MSM) applies global macro influence by adjusting recommended weights **after** module evaluation and **before** consensus.

### **How they differ from the model layer**
Model layer → untrusted predictions  
Advisory layer → deterministic risk posture  
Safety layer → confidence filtering  
Consensus layer → agreement validation  
Fallback layer → stability controls\

Advisory modules never replace models — they **validate and contextualize** them.

---

## 🧩 Multi-Asset Advisory Architecture Diagram

```
Crypto Advisory Modules
    • BRGAM (BTC)
    • ERGAM (ETH)

Commodity Advisory Modules (CRGAM-X)
    • OIL
    • GOLD
    • SILVER
    • COPPER
    • NATGAS
    • PLATINUM

USD-Forex Advisory Module
    • FRGAM

MacroSignal Advisory Module
    • MSM (Global Macro Governor)

                ↓
        Unified Advisory Pipeline
                ↓
AILLEEngine
    Safety → Consensus → Fallback → Decision
```

This diagram anchors the advisory ecosystem and shows how it flows into the core AILLE decision architecture.

---

## Deterministic Engineering Principles

AILLEE enforces strict deterministic engineering rules across all modules:

- **No heap allocations**  
- **No dynamic containers** (`std::vector`, `std::string`, etc.)  
- **No polymorphism or virtual dispatch**  
- **No unpredictable branching**  
- **No variable‑sized structs**  
- **No runtime‑dependent behavior**  
- **No hidden side effects**  
- **No exceptions thrown from advisory modules**

These constraints ensure:

- Predictable performance  
- Reproducible outputs  
- Cross‑platform consistency  
- Zero nondeterministic behavior  
- Traceability to support auditability and safety review\

AILLEE is engineered to behave identically across compilers, machines, and environments.

---

## Why 64 Bytes?

Every advisory module uses **exactly 64‑byte** structs for State, Advisory, and ObservabilityMetrics.

### **Cache‑line alignment**
64 bytes = one modern CPU cache line.  
This ensures:

- Zero cache fragmentation  
- Predictable memory access  
- Maximum throughput in hot paths

### **ABI stability**
Fixed‑size structs eliminate:

- Compiler‑dependent padding  
- Alignment surprises  
- Cross‑platform inconsistencies

### **Deterministic struct layout**
Every field is placed intentionally, with explicit padding, guaranteeing identical binary layout across:

- GCC  
- Clang  
- MSVC  
- ARM / x86_64

### **Cross‑platform binary compatibility**
64‑byte structs allow AILLEE modules to be:

- embedded in hardware  
- streamed across IPC  
- used in shared memory  
- integrated with FPGA/ASIC manifests  

This is a foundational design choice.

---

## Module Contract Specification

Every advisory module must follow this exact contract:

### **Struct Requirements**
- `State` struct — 64 bytes  
- `Advisory` struct — 64 bytes  
- `ObservabilityMetrics` struct — 64 bytes  
- Explicit padding using `std::uint8_t`  
- `static_assert(sizeof(...) == 64)`

### **Function Requirements**
```
Advisory evaluate_<module>_advisory(
    const State& state,
    const SafetyState* safety
) noexcept;
```

### **Behavioral Requirements**
- Deterministic math only  
- No heap allocations  
- No predictions  
- No execution logic  
- No I/O  
- No exceptions  
- No polymorphism  
- No runtime branching based on external state  

This contract ensures all modules behave identically and predictably.

---

## MacroSignal Governance

The MacroSignal Advisory Module (MSM) is the global macro governor of AILLEE.

### **The 7 macro inputs**
MSM consumes normalized numeric signals:

- `usd_strength`  
- `commodity_pressure`  
- `crypto_sentiment`  
- `macro_volatility`  
- `risk_on_score`  
- `inflation_pressure`  
- `recession_pressure`

### **How macro_risk_score is computed**
A deterministic weighted pressure index is computed from the 7 inputs, smoothed using Fibonacci/golden‑ratio smoothing, then mapped to a risk score in \([0, 100]\).

### **How recommended_macro_weight influences other modules**
After MSM evaluation:

```
module.recommended_weight *= macro_advisory.recommended_macro_weight;
```

This adjusts BTC, ETH, Commodity, and USD advisory weights **without modifying consensus logic**.

### **Why macro influence is advisory‑only**
Macro influence must never:

- alter model signals  
- alter consensus logic  
- alter fallback logic  
- alter final decision logic  

It only adjusts advisory weights, preserving AILLEE’s safety guarantees.

### **Why consensus logic remains untouched**
Consensus operates solely on `ModelSignal[]`.  
Advisory modules provide context — not votes.

---

## Deterministic Test Suite

AILLEE’s test suite checks documented deterministic and safety invariants within its covered cases:

### **Struct size asserts**
```
static_assert(sizeof(State) == 64);
static_assert(sizeof(Advisory) == 64);
static_assert(sizeof(ObservabilityMetrics) == 64);
```

### **No‑allocation asserts**
Instrumentation ensures advisory modules never allocate memory.

### **SafetyState invariants**
Tests verify:

- kill‑switch behavior  
- fail‑closed semantics  
- advisory isolation  

### **Deterministic output tests**
Identical inputs must always produce identical outputs across:

- compilers  
- platforms  
- optimization levels  

### **ABI stability tests**
Binary layout is validated across GCC, Clang, and MSVC.

This suite provides evidence for the tested deterministic properties; it does not independently validate an integrated production trading system.

---

## Versioning and Release Notes

| Milestone | Published / historical status | Engineering focus |
|---|---|---|
| [v25.0.2](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/releases/tag/V25.0.2) | December 1, 2026 | Dependency security and runtime maintenance |
| [v25.0.1](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/releases/tag/v25.0.1) | November 19, 2026 | Foundation Integrity: UTC fallback clock correctness, audit JSON validation, synthetic regressions and version alignment |
| [v25.0.0](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/releases/tag/v25.0.0) | November 3, 2026 | Trust-layer evidence, bounded execution contracts, durable intent, audit recovery and mathematical provenance |
| [v24.0.1](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/releases/tag/v24.0.1) | October 13, 2026 | Execution and transport integrity hardening |
| [v24.0.0](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/releases/tag/v24.0.0) | October 3, 2026 | BEDROCK: atomic configuration, explicit numeric domains and regression coverage |
| v17–v23 | Historical releases | Layered runtime integration, streaming, governance, and resiliency |
| v4–v6 | Historical development | Model-signal filtering, deterministic consensus/fallback, and advisory structures |

Earlier milestones remain documented in [CHANGELOG.md](CHANGELOG.md) and [GitHub Releases](https://github.com/dfeen87/AILEE-Finance-Unified-Runtime/releases). A GitHub source release is not certification of a complete deployment.

---

## Design Philosophy

AILLEE is built on six core principles:

- **Determinism** — identical behavior across all environments  
- **Safety** — layered validation aims to reduce catastrophic failure risk\
- **Auditability** — every decision is explainable and logged  
- **Zero trust in models** — models propose, AILLEE validates  
- **Defense‑in‑depth** — layered controls reduce failure risk\
- **Advisory‑only boundaries** — no execution logic inside the engine  

This philosophy is the foundation of AILLEE’s reliability.

---

## Enterprise Integration

AILLEE is designed for institutional deployment:

- Multi‑desk integration  
- Risk oversight hooks  
- Compliance workflows  
- Audit trail ingestion  
- Enterprise plugin architecture  
- REST API and C++ integration paths  
- Deterministic behavior across distributed systems  

These interfaces provide a foundation for institutional integration; production readiness requires independent validation of the complete deployment.

---

## Roadmap

The former 6.x/7.0 milestone list described an earlier stage of development and is retained in repository history. Following the v24 BEDROCK and v25 Trust Layer Integrity releases, the current direction is **evidence-led maintenance and validation** rather than a list of promised version numbers.

### Established engineering baseline

- Layered advisory, consensus, fallback, governance, and integration architecture.
- Atomic configuration and typed, finite validation at documented trust boundaries.
- More restrictive execution-intent, audit-recovery, and mathematical-evidence contracts.
- Tested native synchronization and Python audit serialization in v25.0.1.

### Potential research and maintenance priorities

- Extend adversarial, malformed-input, replay/restart, and failure-recovery regression coverage.
- Improve cross-platform build and interface compatibility evidence, including installed SDK consumers.
- Expand reproducible audit and observability documentation with explicit uncertainty and authorization boundaries.
- Evaluate optional performance and hardware-oriented advisory techniques **separately** from governance and execution authorization; these remain research directions, not deployment claims.
- Maintain clear migration notes, test evidence, and limitations alongside subsequent changes.

These are proposed areas for investigation, **not scheduled releases or claims of completed independent validation**. See [the CI workflow](.github/workflows/ci.yml), [release history](#versioning-and-release-notes), and [limitations](#limitations-and-disclaimers) for the current supported evidence and boundaries.

---

## Philosophical Note

> **“Determinism is not a constraint — it is the foundation of reliability.”**

> **“Safety is not a feature. It is the architecture.”**

These statements capture the ethos of AILLEE:  
In a world of fragile algorithms, AILLEE aims for stability, predictability, and auditability within documented component contracts and validated deployment conditions.

---

## 📖 Citation

If you use AILLE in academic research:

```bibtex
@article{feeney2025aille,
  title={How Algorithmic Software is Improved by AILLE—Mitigating Risk and Sustaining Growth},
  author={Feeney Jr, Don Michael},
  journal={LinkedIn},
  year={2025},
  month={November},
  url={https://www.linkedin.com/pulse/...}
}
```

---

## Support and Contact

- 📧 **Email**: dfeen87@gmail.com
- 💼 **LinkedIn**: [Don Michael Feeney Jr.](www.linkedin.com/in/don-michael-feeney-jr-908a96351)

---

## Acknowledgments

This framework builds upon decades of research in:
- Algorithmic trading (Renaissance Technologies, DE Shaw, Citadel)
- Byzantine fault tolerance (Lamport, Castro, Liskov)
- Ensemble learning (Breiman, Schapire, Freund)
- Financial risk management (Jorion, Hull, Taleb)

Special thanks to the quantitative finance community for their feedback and validation.

Thank you to Peter Thorson (zaphoyd) for his foundational WebSocket work:
https://github.com/zaphoyd/websocketpp?tab=License-1-ov-file

Thank you to Chris Kohlhoff for his contributions to asynchronous networking:
https://github.com/chriskohlhoff/asio

Thank you to Yhi Rose for the lightweight HTTP/HTTPS library:
https://github.com/yhirose/cpp-httplib

Their work directly supports the engineering path that makes Version 6.3 of this software and forward, possible.

I would like to acknowledge **Microsoft Copilot** (sounding boaard for synthesis), **Anthropic Claude** (markdown formatting help), **Google Jules** (coding assistance), and **OpenAI ChatGPT** (validation in AILEE) for their meaningful assistance in refining concepts, improving clarity, and strengthening the overall quality of this work.

---

## Enterprise Consulting and Integration
This architecture is licensed under the MIT License. If your organization requires custom scaling, proprietary integration, or dedicated technical consulting to deploy these models at an enterprise level, please reach out at: dfeen87@gmail.com

---

## Contributing

We welcome contributions from:
- Quantitative researchers
- Risk managers
- Software engineers
- Academic researchers

See `CONTRIBUTING.md` for guidelines (coming soon).

---

**AILLE Framework: Transforming algorithmic risk into algorithmic reliability.**

*"In a world where most algorithms fail under stress, AILLE doesn't just survive—it stabilizes, verifies, and scales performance with integrity."*

---

## ⚖️ License

This project is licensed under the **MIT License**. See the [`LICENSE`](LICENSE) file for full terms.
