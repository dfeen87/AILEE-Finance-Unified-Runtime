# AILLE Plugin Guide

**Extending AILLE Without Modifying the Core**

---

## Overview

AILLE is designed to be extended through well-defined interfaces without touching core decision logic. There are four categories of plugin:

| Plugin Type     | Purpose                                 | Hook Point                      |
|-----------------|-----------------------------------------|---------------------------------|
| **Market-Data** | Supply model signals to the engine      | Before `makeDecision()`         |
| **Execution**   | Consume validated decisions for orders  | After `makeDecision()`          |
| **Trading Alerts** | Emit broker/agent alerts without orders | After `makeDecision()` (passive)|
| **Analytics**   | Observe decisions for metrics/alerting  | After `makeDecision()` (passive)|

The AILLE core (`aille.hpp`) exposes three stable data structures that form the plugin contract: `ModelSignal`, `Decision`, and `AILLEConfig`. Plugins depend only on these types — not on internal engine methods.

For Robinhood, Alpaca, local simulation and other broker integrations, see the
[trading-platform flow guide](../integrations/trading-platforms.md). An alert
adapter, an authenticated data adapter and an execution provider have different
permissions and responsibilities.

---

## Installed CMake Plugin SDK

The installed `AILLE` package includes the public plugin interfaces and registry.
It does not install optional brokerage implementations or their dependencies.
The installed extension-header set is an explicit CMake allowlist that preserves
the prior package surface; new headers require deliberate API review rather than
being exported automatically. The plugin registry interfaces are the stable
extension contract; individual layer headers retain their own documented
contracts and are not interchangeable with execution authorization.
After installing AILLE, an external project can link only the core SDK:

```cmake
find_package(AILLE 26.0.0 CONFIG REQUIRED)
add_executable(my_plugin main.cpp)
target_link_libraries(my_plugin PRIVATE AILLE::aille)
```

Include `aille_plugins/PluginRegistry.hpp` to register a factory. Factories run
without the registry-map mutex held; calls to a given registered factory are
serialized, and same-factory reentrant construction is supported. Factory
exceptions propagate to the caller.

```cpp
#include <ailee_plugins/PluginRegistry.hpp>
#include <memory>

class ExampleSource final : public AILLE::Plugins::IMarketDataSource {
public:
    std::string name() const override { return "example-source"; }
    std::vector<AILLE::ModelSignal> getCandles(
        const std::string&, int, int) override { return {}; }
    AILLE::ModelSignal getLatestPrice(const std::string&) override {
        return AILLE::ModelSignal(0.01f, 0.9f, 1);
    }
};

int main() {
    auto& registry = AILLE::Plugins::PluginRegistry::instance();
    registry.registerMarketData("example-source", [] {
        return std::make_unique<ExampleSource>();
    });
    auto source = registry.createMarketData("example-source");
    return source && source->name() == "example-source" ? 0 : 1;
}
```

The installed package consumer check builds this pattern against a relocated
install prefix, without source-tree include paths or brokerage integrations.
For synchronized native audit reads and legacy getter compatibility, see the
[audit access contract](audit.md).

---

## Stable Plugin Contract

The following types are stable across patch releases. Plugins may safely depend on them.

```cpp
// aille.hpp — plugin contract types

namespace AILLE {

struct ModelSignal {
    float value;           // Prediction value (e.g., expected return direction)
    float confidence;      // Finite confidence input in [0.0, 1.0]
    uint64_t timestamp_ns; // Signal generation time (nanoseconds since epoch)
    int model_id;          // Caller-assigned model identifier
};

struct Decision {
    float final_value;
    DecisionStatus status;               // DECISION_VALID is advisory, not permission
    float confidence;
    int models_agreed;
    bool fallback_used;
    std::uint8_t execution_authorized;   // 1 only for explicit governance authorization
    uint64_t timestamp_ns;
    int contributing_models[AILLE_MAX_MODELS];
    std::size_t num_contributing_models;
    char reasoning[128];
};

enum DecisionStatus {
    DECISION_VALID,           // Decision accepted as advisory evidence
    REJECTED_LOW_CONFIDENCE,  // Safety layer rejected all signals
    REJECTED_NO_CONSENSUS,    // Consensus layer found no agreement
    FALLBACK_ACTIVATED,       // Fallback mechanism engaged
    ERROR_NO_MODELS           // No signals provided
};

} // namespace AILLE
```

---

## Market-Data Plugins

A market-data plugin supplies model signals to the engine. Its only requirement is to return a `std::vector<AILLE::ModelSignal>`.

### Minimal Interface

Implement `IMarketDataSource` when using the installed plugin registry. A
standalone callable may also produce signals for an application-managed
integration that does not use the registry:

```cpp
// Function-style
std::vector<AILLE::ModelSignal> mySignalProvider();

// Class-style (preferred for stateful models)
class MyModel {
public:
    std::vector<AILLE::ModelSignal> getSignals();
};
```

### Signal Construction

```cpp
// value    — directional prediction (positive = bullish, negative = bearish)
// confidence — [0.0, 1.0]; signals below min_confidence_threshold are filtered out
// model_id — unique integer for this model; used in audit trail attribution
AILLE::ModelSignal signal(value, confidence, model_id);
```

### Constraints

- `confidence` must be in `[0.0, 1.0]`. Out-of-range values cause the signal to be rejected.
- `value` must be finite and within `±1e6`. NaN/Inf values activate the fallback mechanism.
- `model_id` values are advisory. Assign consistently for meaningful audit attribution.
- Signals below `AILLEConfig::grace_confidence_threshold` are discarded entirely.
- Signals in `[grace_confidence_threshold, min_confidence_threshold)` are admitted with a penalty (confidence × 0.8).

### Example

```cpp
#include "aille.hpp"

class FundamentalPlugin {
    int model_id_;
public:
    explicit FundamentalPlugin(int id) : model_id_(id) {}

    std::vector<AILLE::ModelSignal> getSignals() {
        float prediction = computeFundamentalScore();   // your logic
        float confidence = estimateConfidence();        // your calibration
        return { AILLE::ModelSignal(prediction, confidence, model_id_) };
    }
};

// Integration
FundamentalPlugin fundamental(0);
TechnicalPlugin   technical(1);
SentimentPlugin   sentiment(2);

std::vector<AILLE::ModelSignal> signals;
for (auto& sig : fundamental.getSignals()) signals.push_back(sig);
for (auto& sig : technical.getSignals())   signals.push_back(sig);
for (auto& sig : sentiment.getSignals())   signals.push_back(sig);

AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());
```

---

## Execution Plugins

An execution plugin consumes a validated `AILLE::Decision` and routes it to an order management system, paper-trading simulator, or downstream risk layer.

### Minimal Interface

```cpp
class MyExecutionPlugin {
public:
    void execute(const AILLE::Decision& decision);
};
```

### Decision Routing Pattern

```cpp
void execute(const AILLE::Decision& decision) {
    if (decision.execution_authorized != 1 || decision.fallback_used) {
        // A valid advisory is not execution permission.
        logSkip(decision.reasoning);
        return;
    }

    switch (decision.status) {
        case AILLE::DECISION_VALID:
            // Application hook: apply sizing, account and broker admission checks.
            // This is not an order submission API.
            queueForExecutionReview(decision);
            break;

        case AILLE::FALLBACK_ACTIVATED:
            // Fallback does not authorize an order.
            logSkip(decision.reasoning);
            break;

        case AILLE::REJECTED_LOW_CONFIDENCE:
        case AILLE::REJECTED_NO_CONSENSUS:
            // Engine rejected the signal set — do not trade
            logSkip(decision.reasoning);
            break;

        default:
            logError("Unexpected decision status");
            break;
    }
}
```

### Constraints

- Execution plugins must **not** modify the `Decision` object.
- Route only when `status == DECISION_VALID` and
  `execution_authorized == 1`. Status alone is advisory and never grants
  execution permission. Missing or unknown authorization values fail closed.
- `decision.final_value` reflects the consensus-smoothed position direction after `tanh` normalisation. It is not a raw monetary amount; scaling to position size is the execution plugin's responsibility.
- Fallback, rejected and invalid decisions must not submit orders. Passive
  warning alerts may still describe them. A valid status is a prerequisite;
  the execution provider must also enforce its own bounded request contract.
- `IExecutionProvider::submitOrder(OrderRequest)` is a low-level transport
  method and has no `Decision` to validate. Direct callers are responsible for
  authorization; use `routeDecision()` to apply the standard authorization
  veto. Neither entry point replaces provider-specific risk, sizing, and
  account controls.

---

## Analytics Plugins

An analytics plugin passively observes decisions for monitoring, alerting, and diagnostics. It must never influence the decision path.

The built-in `MetricsCollector` in `extensions/aille_metrics.hpp` is the reference implementation. Third-party analytics plugins follow the same pattern.

### Minimal Interface

```cpp
class MyAnalyticsPlugin {
public:
    void observe(const AILLE::Decision& decision);
};
```

### Integration Pattern

```cpp
#include "aille.hpp"
#include "extensions/aille_metrics.hpp"   // optional: built-in collector

AILLE::AILLEEngine    engine;
AILLE::MetricsCollector metrics;           // built-in analytics
MyAnalyticsPlugin     custom;              // your plugin

// Decision loop
AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

// Analytics — always after makeDecision, never before
metrics.observe(decision);   // built-in
custom.observe(decision);    // custom plugin

// No broker call is shown: provider-specific controls remain a separate step.
const bool eligible_for_independent_review =
    decision.status == AILLE::DECISION_VALID &&
    decision.execution_authorized == 1 && !decision.fallback_used;
```

### Built-in MetricsCollector API

| Method | Description |
|--------|-------------|
| `observeDecision(decision)` | Record a decision |
| `getSnapshot()` | Return a thread-safe copy of current metrics |
| `isHealthy(max_fallback_rate)` | Simple health check (default threshold: 10%) |
| `reset()` | Clear all accumulated metrics |

See `docs/metrics/metrics_extension.md` for full documentation.

### Constraints

- Analytics plugins must be read-only with respect to AILLE state.
- Do not call `engine.reset()` or `engine.setConfig()` from an analytics plugin.
- Plugins that require low-latency paths should decouple observation from aggregation using a queue.

---

## Configuration Reference

`AILLEConfig` controls the thresholds that govern which signals pass through each layer. Plugins that supply signals should be designed to produce confidence values that interact sensibly with the active configuration.

| Field | Default | Layer | Effect |
|-------|---------|-------|--------|
| `min_confidence_threshold` | 0.35 | Safety | Signals at or above this pass directly |
| `grace_confidence_threshold` | 0.25 | Safety | Signals in [grace, min) pass with a 20% confidence penalty |
| `min_models_required` | 2 | Consensus | Minimum agreeing models needed for a valid decision |
| `sign_agreement_threshold` | 0.66 | Consensus | Minimum fraction of models that must agree directionally |
| `fallback_window_size` | 50 | Fallback | Rolling window of validated decisions used to compute fallback |
| `fallback_position_scale` | 0.1 | Fallback | Scale factor applied to the fallback direction |
| `max_model_count` | 10 | Input | Signals beyond this count are silently dropped |

---

## Repository Layout for Plugin Authors

```
aille.hpp                        ← Core engine — single-header, no dependencies
extensions/
  aille_metrics.hpp              ← Reference analytics plugin (MetricsCollector)
  aille_rest_api.hpp             ← Reference execution transport (HTTP/REST)
  aille_rest_api.cpp
docs/
  plugin_guide.md                ← This document
  metrics_extension.md           ← Metrics extension reference
  REST_API.md                    ← REST API reference
examples/
  example.cpp                    ← Minimal integration example
  metrics_integration.cpp        ← Analytics plugin integration example
```

### Core Stability Guarantee

`aille.hpp` exposes a stable public API across patch releases:

- `ModelSignal`, `Decision`, `AILLEConfig`, `DecisionStatus` — **stable**
- `AILLEEngine::makeDecision()`, `reset()`, `getConfig()`, `setConfig()` — **stable**
- `AuditLogger::logDecision()`, `verifyIntegrity()`, `generateReport()` — **stable**

Internal methods (e.g., `applySafetyLayer`, `checkConsensus`) are private and subject to change. Plugins must not depend on them. The `aille_framework.cpp` reference file exposes these layers publicly for educational purposes only.

---

---

## Formal Plugin Interfaces (`ailee_plugins/`)

The `ailee_plugins/` directory provides **stable C++ base classes** for each plugin
category. Using these interfaces is optional but recommended: they encode the
Decision Routing pattern, staleness penalties, and thread-safety contract so that
plugin authors do not need to re-implement them.

### IMarketDataSource

```cpp
// ailee_plugins/IMarketDataSource.hpp

class IMarketDataSource {
public:
    virtual ~IMarketDataSource() = default;
    virtual std::string name() const = 0;

    // Returns one ModelSignal per candle, oldest → newest.
    // Confidence penalties for stale bars are applied via applyStalenessPenalty().
    virtual std::vector<ModelSignal> getCandles(const std::string& symbol,
                                                int timeframe,
                                                int count) = 0;

    // Returns a single ModelSignal representing the latest price.
    // confidence should reflect data-feed quality (e.g. 0.70 for a delayed feed).
    virtual ModelSignal getLatestPrice(const std::string& symbol) = 0;

protected:
    // Helper: reduces confidence by 10 % for bars 60 s–5 min old,
    // and by 20 % for bars older than 5 minutes.
    static float applyStalenessPenalty(float base_confidence,
                                       uint64_t bar_timestamp_ns);
};
```

See the bundled example: `ailee_plugins/plugins/market_data/yahoo/YahooMarketData.cpp`

---

### IExecutionProvider

```cpp
// ailee_plugins/IExecutionProvider.hpp

class IExecutionProvider {
public:
    virtual ~IExecutionProvider() = default;
    virtual std::string name() const = 0;

    // Submit a fully-specified order. Returns a broker order ID, or "" on failure.
    virtual std::string submitOrder(const OrderRequest& request) = 0;

    // Cancel an order by its broker-assigned ID. Returns true on success.
    virtual bool cancelOrder(const std::string& order_id) = 0;

    // Default Decision Routing implementation.
    // Override to add broker-specific logging or pre-submission checks.
    virtual std::string routeDecision(const Decision& decision,
                                      const std::string& symbol,
                                      float base_qty);
};
```

The default `routeDecision()` applies the standard pattern:

| Status                    | Action                              |
|---------------------------|-------------------------------------|
| `DECISION_VALID` and `execution_authorized == 1` | Validate finite nonzero direction, confidence and size; submit only if the provider accepts the constructed request |
| `DECISION_VALID` without authorization | Advisory only; no order placed |
| `FALLBACK_ACTIVATED`      | No order placed; fallback is not authorization |
| `REJECTED_LOW_CONFIDENCE` | No order placed                     |
| `REJECTED_NO_CONSENSUS`   | No order placed                     |

See the bundled example: `ailee_plugins/plugins/execution/alpaca/AlpacaExecution.cpp`

The generic helper constructs a market request without a client reference.
That is insufficient for non-mock Alpaca directional submission, which requires
an explicitly bounded BUY LIMIT request, client identity and durable reservation.
See the [execution migration contract](../releases/execution-integrity-hardening.md).

---

### IAnalyticsObserver

```cpp
// ailee_plugins/IAnalyticsObserver.hpp

class IAnalyticsObserver {
public:
    virtual ~IAnalyticsObserver() = default;
    virtual std::string name() const = 0;

    // Called with the raw signal vector before the safety layer filters it.
    // Must not block for more than 1 ms.
    virtual void onSignalEvaluated(const std::vector<ModelSignal>& signals) = 0;

    // Called with the completed Decision after makeDecision() returns.
    // Must not block for more than 1 ms. Treat decision as read-only.
    virtual void onDecisionRouted(const Decision& decision) = 0;
};
```

See the bundled example: `ailee_plugins/plugins/analytics/basic/BasicMetricsObserver.cpp`

---

## Plugin Registry

The `PluginRegistry` singleton maps string names to plugin factories:

```cpp
#include "ailee_plugins/PluginRegistry.hpp"

using namespace AILLE::Plugins;

// ── Registration (once at startup) ──────────────────────────────────────────
PluginRegistry::instance().registerMarketData(
    "yahoo",
    []() -> std::unique_ptr<IMarketDataSource> {
        return std::make_unique<Yahoo::YahooMarketData>("AAPL", /*model_id=*/0);
    }
);

PluginRegistry::instance().registerExecutionProvider(
    "alpaca",
    []() -> std::unique_ptr<IExecutionProvider> {
        Alpaca::AlpacaConfig config;
        config.mock_mode = true; // Local mock, not a hosted paper account.
        return std::make_unique<Alpaca::AlpacaExecution>(config);
    }
);

PluginRegistry::instance().registerAnalyticsObserver(
    "basic-metrics",
    []() -> std::unique_ptr<IAnalyticsObserver> {
        return std::make_unique<Basic::BasicMetricsObserver>();
    }
);

// ── Retrieval (any time after registration) ──────────────────────────────────
auto md   = PluginRegistry::instance().createMarketData("yahoo");
auto exec = PluginRegistry::instance().createExecutionProvider("alpaca");
auto obs  = PluginRegistry::instance().createAnalyticsObserver("basic-metrics");

// ── Decision loop ────────────────────────────────────────────────────────────
AILLE::AILLEEngine engine;

auto signals = md->getCandles("AAPL", 60, 5);
signals.push_back(md->getLatestPrice("AAPL"));

obs->onSignalEvaluated(signals);

AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

obs->onDecisionRouted(decision);
exec->routeDecision(decision, "AAPL", 100.0f);
```

Bundled plugins support **link-time self-registration**: linking a plugin `.cpp`
file into the application automatically calls `registerMarketData()` /
`registerExecutionProvider()` / `registerAnalyticsObserver()` at static-init time,
before `main()` runs.

The explicit Alpaca factory above selects local mock execution. Broker-hosted
paper mode requires its own credentials, destination and admission checks.

See [plugin_registry.md](plugin_registry.md) for the full registry reference.

---

### Optional Breaking-News Alert Enrichment

The optional `breaking-news-alerts` adapter decorates passive BUY/SELL/HOLD
alerts with cached headline context from a caller-provided `IBreakingNewsProvider`.
It is intended for licensed feeds, RSS bridges, or webhook-fed caches from major
outlets such as the Wall Street Journal, Reuters, Bloomberg, or comparable
sources. A provider can be linked only in deployments that need news-aware alert
messages; the AILLE engine and core alert contract do not require it.

```cpp
#include "ailee_plugins/PluginRegistry.hpp"
#include "ailee_plugins/plugins/alerts/news/BreakingNewsAlertAdapter.cpp"

using namespace AILLE::Plugins;
using namespace AILLE::Plugins::News;

std::vector<BreakingNewsItem> headlines = {
    BreakingNewsItem(
        "Wall Street Journal",
        "Company announces major supply agreement",
        "https://www.wsj.com/",
        "bullish",
        /*published_ns=*/1)
};

auto provider = std::make_shared<StaticBreakingNewsProvider>(headlines);
BreakingNewsAlertAdapter alerts(provider, /*max_headlines=*/3);
alerts.alertDecision(decision, "AAPL", "decision-456");
```

News context is appended to the human-readable alert message. If an
informational BUY alert includes bearish news, or an informational SELL alert
includes bullish news, the adapter raises the alert severity to `warning` so an
operator can review the conflict. HOLD alerts remain passive monitoring events.
The adapter is registered as `breaking-news-alerts` only when its `.cpp` file is
linked, and it deliberately does not register as an execution provider.

## See Also

- [README.md](../../README.md) — Framework overview and architecture
- [QUICKSTART.md](../../QUICKSTART.md) — Get running in 60 seconds
- [metrics_extension.md](../metrics/metrics_extension.md) — Analytics extension reference
- [REST_API.md](REST_API.md) — REST API integration
- [plugin_registry.md](plugin_registry.md) — Plugin discovery and registry reference

---

## Trading Alert Adapters

Trading alert adapters are passive integrations for brokerage-adjacent agents,
watchlists, notification bridges, or tools such as Robinhood. They consume
validated `AILLE::Decision` objects and emit human/operator-facing alerts only.
They do **not** expose order submission or cancellation methods, and they must
never place trades.

### Stable Interface

```cpp
#include "ailee_plugins/ITradingAlertAdapter.hpp"

class MyAlertAdapter : public AILLE::Plugins::ITradingAlertAdapter {
public:
    std::string name() const override { return "my-alerts"; }

    bool sendAlert(const AILLE::Plugins::TradingAlert& alert) override {
        // Send to a notification sink, webhook, queue, or log.
        // Do not call broker execution endpoints here.
        return true;
    }
};
```

### Alert Routing Pattern

- `DECISION_VALID` creates an informational BUY/SELL/HOLD alert.
- `FALLBACK_ACTIVATED` creates a warning BUY/SELL/HOLD alert.
- Rejected or unavailable decisions create warning HOLD alerts so operators can
  see the risk block without receiving executable instructions.

### Robinhood-Style Adapter

The bundled `robinhood-alerts` adapter demonstrates how to bridge AILLE decisions
into passive trading-agent notifications:

```cpp
#include "ailee_plugins/PluginRegistry.hpp"
#include "ailee_plugins/plugins/alerts/robinhood/RobinhoodAlertAdapter.cpp"

auto alerts = AILLE::Plugins::PluginRegistry::instance()
    .createTradingAlertAdapter("robinhood-alerts");

alerts->alertDecision(decision, "HOOD", "decision-123");
```

This adapter logs alert payloads and deliberately does not register as an
`IExecutionProvider`, so it cannot submit or cancel broker orders.
