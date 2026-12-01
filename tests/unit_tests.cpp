/*
 * AILLE Framework - Unit Tests
 *
 * Copyright (c) Don Michael Feeney Jr.
 * Licensed under the MIT License.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <string>
#include <functional>
#include <memory>
#include <limits>
#include <utility>
#include <filesystem>

// Include the library to test
#include "../aille.hpp"
#include "../extensions/aille_hal.hpp"
#include "../extensions/aille_ingest.hpp"
#include "../extensions/v7_3_pipeline.hpp"
#include "../extensions/aille_spire.hpp"
#include "../extensions/aille_crown_walk.hpp"
#include "../extensions/aille_enclave.hpp"
#include "../extensions/v7_2_pipeline.hpp"
#include "../extensions/aille_btc.hpp"
#include "../extensions/aille_observability.hpp"
#include "../extensions/aille_eth.hpp"
#include "../extensions/aille_oil.hpp"
#include "../extensions/aille_gold.hpp"
#include "../extensions/aille_silver.hpp"
#include "../extensions/aille_copper.hpp"
#include "../extensions/aille_natgas.hpp"
#include "../extensions/aille_platinum.hpp"
#include "../extensions/aille_forex_usd.hpp"
#include "../extensions/aille_volume_advisory.hpp"
#include "../extensions/aille_macro.hpp"
#include "../extensions/aille_stabilizer.hpp"
#include "../extensions/aille_lantern.hpp"
#include "../extensions/aille_weathering.hpp"
#include "../extensions/aille_arbitration.hpp"
#include "../extensions/aille_routing.hpp"
#include "../extensions/aille_governor_reconciliation.hpp"
#include "../extensions/aille_portfolio_constraints.hpp"
#include "../extensions/aille_temporal_consistency.hpp"
#include "../extensions/aille_stress_regime_override.hpp"
#include "../extensions/aille_meta_governance.hpp"
#include "../extensions/aille_membrane.hpp"
#include "../extensions/aille_anomaly.hpp"
#include "../extensions/aille_chart_intelligence.hpp"
#include "../extensions/aille_wnfs.hpp"
#include "../ailee_plugins/ITradingAlertAdapter.hpp"
#include "../ailee_plugins/PluginRegistry.hpp"
#include "../ailee_plugins/plugins/alerts/robinhood/RobinhoodAlertAdapter.cpp"
#include "../ailee_plugins/plugins/alerts/news/BreakingNewsAlertAdapter.cpp"
#include "../ailee_plugins/plugins/execution/alpaca/AlpacaExecution.hpp"
#include "ailee_finance_governor.hpp"
#include "../ailee_runtime/fs_gateway/fs_gateway.hpp"

// Simple Test Framework
int tests_run = 0;
int tests_failed = 0;

#define TEST(name) void name()
#define RUN_TEST(name) do { \
    std::cout << "Running " << #name << "... "; \
    try { \
        name(); \
        std::cout << "PASSED" << std::endl; \
    } catch (const std::exception& e) { \
        std::cout << "FAILED: " << e.what() << std::endl; \
        tests_failed++; \
    } catch (...) { \
        std::cout << "FAILED: Unknown exception" << std::endl; \
        tests_failed++; \
    } \
    tests_run++; \
} while(0)

#define ASSERT_EQ(a, b) do { \
    if ((a) != (b)) { \
        throw std::runtime_error("Assertion failed: " + std::to_string(a) + " != " + std::to_string(b)); \
    } \
} while(0)

#define ASSERT_TRUE(condition) do { \
    if (!(condition)) { \
        throw std::runtime_error("Assertion failed: " #condition); \
    } \
} while(0)

#define ASSERT_FALSE(condition) do { \
    if (condition) { \
        throw std::runtime_error("Assertion failed: " #condition " is true"); \
    } \
} while(0)

#define ASSERT_FLOAT_EQ(a, b) do { \
    const auto assert_float_actual = (a); \
    const auto assert_float_expected = (b); \
    if (!std::isfinite(assert_float_actual) || !std::isfinite(assert_float_expected) || \
        std::abs(assert_float_actual - assert_float_expected) > 1e-5) { \
        throw std::runtime_error("Assertion failed: " + std::to_string(assert_float_actual) + " != " + std::to_string(assert_float_expected)); \
    } \
} while(0)


// Test Cases

TEST(TestFloatAssertionsRejectNonFinite) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    const std::pair<double, double> mismatches[] = {
        {nan, 0.0}, {0.0, nan}, {nan, nan},
        {infinity, 0.0}, {-infinity, 0.0},
        {infinity, infinity}, {-infinity, -infinity},
        {infinity, -infinity}, {0.0, infinity},
        {1.0, 1.0001}
    };
    for (const auto& [actual, expected] : mismatches) {
        bool rejected = false;
        try {
            ASSERT_FLOAT_EQ(actual, expected);
        } catch (const std::runtime_error&) {
            rejected = true;
        }
        ASSERT_TRUE(rejected);
    }
}

TEST(TestFloatAssertionsPreserveFiniteCompatibility) {
    ASSERT_FLOAT_EQ(-0.0, 0.0);
    ASSERT_FLOAT_EQ(-123.45, -123.45);
    ASSERT_FLOAT_EQ(std::numeric_limits<float>::max(), std::numeric_limits<float>::max());
    ASSERT_FLOAT_EQ(std::numeric_limits<double>::max(), std::numeric_limits<double>::max());
    ASSERT_FLOAT_EQ(std::numeric_limits<double>::denorm_min(), 0.0);
    ASSERT_FLOAT_EQ(1.0, 1.000001);

    int actual_evaluations = 0;
    int expected_evaluations = 0;
    ASSERT_FLOAT_EQ((++actual_evaluations, 1.0), (++expected_evaluations, 1.0));
    ASSERT_EQ(actual_evaluations, 1);
    ASSERT_EQ(expected_evaluations, 1);
}

class CapturingAlertAdapter : public AILLE::Plugins::ITradingAlertAdapter {
public:
    AILLE::Plugins::TradingAlert last_alert;
    bool called = false;

    std::string name() const override { return "capturing-alerts"; }

    bool sendAlert(const AILLE::Plugins::TradingAlert& alert) override {
        last_alert = alert;
        called = true;
        return true;
    }
};

TEST(TestTradingAlertAdapterBuildsPassiveBuyAlert) {
    CapturingAlertAdapter adapter;
    AILLE::Decision decision;
    decision.status = AILLE::DECISION_VALID;
    decision.final_value = 0.75f;
    decision.confidence = 0.82f;
    decision.setReasoning("consensus passed");

    ASSERT_TRUE(adapter.alertDecision(decision, "AAPL", "decision-1"));
    ASSERT_TRUE(adapter.called);
    ASSERT_TRUE(adapter.last_alert.side == AILLE::Plugins::AlertSide::ALERT_BUY);
    ASSERT_TRUE(adapter.last_alert.symbol == "AAPL");
    ASSERT_TRUE(adapter.last_alert.client_ref == "decision-1");
    ASSERT_FLOAT_EQ(adapter.last_alert.confidence, 0.82f);
    ASSERT_FLOAT_EQ(adapter.last_alert.signal_value, 0.75f);
    ASSERT_TRUE(adapter.last_alert.message.find("no order executed") != std::string::npos);
}

TEST(TestTradingAlertAdapterRejectedDecisionIsHoldAlert) {
    CapturingAlertAdapter adapter;
    AILLE::Decision decision;
    decision.status = AILLE::REJECTED_NO_CONSENSUS;
    decision.final_value = -0.40f;
    decision.confidence = 0.20f;

    ASSERT_TRUE(adapter.alertDecision(decision, "MSFT"));
    ASSERT_TRUE(adapter.called);
    ASSERT_TRUE(adapter.last_alert.side == AILLE::Plugins::AlertSide::ALERT_HOLD);
    ASSERT_TRUE(adapter.last_alert.severity == "warning");
    ASSERT_TRUE(adapter.last_alert.message.find("rejected") != std::string::npos);
}

TEST(TestRobinhoodAlertAdapterRegistersWithoutExecutionProvider) {
    auto& registry = AILLE::Plugins::PluginRegistry::instance();
    ASSERT_TRUE(registry.hasTradingAlertAdapter("robinhood-alerts"));
    ASSERT_FALSE(registry.hasExecutionProvider("robinhood-alerts"));

    auto adapter = registry.createTradingAlertAdapter("robinhood-alerts");
    ASSERT_TRUE(adapter->name() == "robinhood-alerts");

    AILLE::Decision decision;
    decision.status = AILLE::FALLBACK_ACTIVATED;
    decision.final_value = -0.25f;
    decision.confidence = 0.55f;
    ASSERT_TRUE(adapter->alertDecision(decision, "HOOD", "fallback-alert"));
}

TEST(TestBreakingNewsAlertAdapterEnrichesBuySellHoldAlerts) {
    using namespace AILLE::Plugins;
    using namespace AILLE::Plugins::News;

    std::vector<BreakingNewsItem> items;
    items.push_back(BreakingNewsItem(
        "Wall Street Journal",
        "Company announces major supply agreement",
        "https://www.wsj.com/",
        "bullish",
        1));

    auto provider = std::make_shared<StaticBreakingNewsProvider>(items);
    BreakingNewsAlertAdapter adapter(provider);

    TradingAlert alert;
    alert.symbol = "AAPL";
    alert.side = AlertSide::ALERT_BUY;
    alert.confidence = 0.90f;
    alert.signal_value = 0.70f;
    alert.severity = "info";
    alert.message = "Passive trading alert: validated AILLE decision; no order executed.";
    alert.client_ref = "news-alert-1";
    alert.timestamp_ns = 2;

    TradingAlert enriched = adapter.enrichAlert(alert);
    ASSERT_TRUE(enriched.message.find("Breaking news context") != std::string::npos);
    ASSERT_TRUE(enriched.message.find("Wall Street Journal") != std::string::npos);
    ASSERT_TRUE(enriched.side == AlertSide::ALERT_BUY);
    ASSERT_TRUE(enriched.severity == "info");

    alert.side = AlertSide::ALERT_SELL;
    enriched = adapter.enrichAlert(alert);
    ASSERT_TRUE(enriched.side == AlertSide::ALERT_SELL);
    ASSERT_TRUE(enriched.severity == "warning");

    alert.side = AlertSide::ALERT_HOLD;
    alert.severity = "warning";
    enriched = adapter.enrichAlert(alert);
    ASSERT_TRUE(enriched.side == AlertSide::ALERT_HOLD);
    ASSERT_TRUE(enriched.message.find("Company announces") != std::string::npos);
}

TEST(TestAlpacaExecutionPluginMockIntegration) {
    using namespace AILLE::Plugins;
    using namespace AILLE::Plugins::Alpaca;

    AlpacaConfig cfg;
    cfg.mock_mode = true;
    cfg.max_position_usd = 10000.0f;
    cfg.max_daily_drawdown = 0.05f;

    AlpacaExecution exec(cfg);
    ASSERT_TRUE(exec.isEnabled());
    ASSERT_FALSE(exec.isLockedOut());
    ASSERT_TRUE(exec.name() == "alpaca");

    OrderRequest req;
    req.symbol = "SPY";
    req.side = OrderSide::BUY;
    req.quantity = 10.0f;

    std::string order_id = exec.submitOrder(req);
    ASSERT_FALSE(order_id.empty());
    ASSERT_TRUE(order_id.rfind("MOCK-ALPACA-", 0) == 0);

    bool cancelled = exec.cancelOrder(order_id);
    ASSERT_TRUE(cancelled);

    bool flattened = exec.flattenPosition("SPY");
    ASSERT_TRUE(flattened);

    float equity = exec.getAccountEquity();
    ASSERT_FLOAT_EQ(equity, 100000.0f);

    exec.triggerLockout("Test drawdown breach");
    ASSERT_TRUE(exec.isLockedOut());

    std::string rejected_id = exec.submitOrder(req);
    ASSERT_TRUE(rejected_id.empty());
}

TEST(TestBreakingNewsAlertAdapterRegistersAsOptionalAlertOnly) {
    auto& registry = AILLE::Plugins::PluginRegistry::instance();
    ASSERT_TRUE(registry.hasTradingAlertAdapter("breaking-news-alerts"));
    ASSERT_FALSE(registry.hasExecutionProvider("breaking-news-alerts"));

    auto adapter = registry.createTradingAlertAdapter("breaking-news-alerts");
    ASSERT_TRUE(adapter->name() == "breaking-news-alerts");
}

TEST(TestConfigurationDefaults) {
    AILLE::AILLEConfig config;
    ASSERT_FLOAT_EQ(config.min_confidence_threshold, 0.20f);
    ASSERT_EQ(config.min_models_required, 2);
}

TEST(TestSafetyLayer) {
    AILLE::AILLEConfig config;
    config.min_confidence_threshold = 0.5f;
    config.grace_confidence_threshold = 0.45f; // Ensure 0.4f is rejected
    AILLE::AILLEEngine engine(config);

    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.1f, 0.4f, 0)); // Should be rejected
    signals.push_back(AILLE::ModelSignal(0.1f, 0.6f, 1)); // Should pass

    // We can't access private method applySafetyLayer directly, so we test via makeDecision
    // If only one passes, consensus might fail depending on config.
    // Default min_models_required is 2.

    AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

    // With 1 valid signal and min_models_required=2, it should fail consensus
    if (decision.status != AILLE::REJECTED_NO_CONSENSUS && decision.status != AILLE::REJECTED_LOW_CONFIDENCE) {
        std::cout << "  Status was: " << decision.status << " (expected REJECTED)" << std::endl;
    }
    ASSERT_TRUE(decision.status == AILLE::REJECTED_NO_CONSENSUS || decision.status == AILLE::REJECTED_LOW_CONFIDENCE);
}

TEST(TestConsensusLayer) {
    AILLE::AILLEConfig config;
    config.min_models_required = 2;
    config.min_confidence_threshold = 0.5f;
    AILLE::AILLEEngine engine(config);

    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.1f, 0.8f, 0));
    signals.push_back(AILLE::ModelSignal(0.12f, 0.8f, 1));
    signals.push_back(AILLE::ModelSignal(0.11f, 0.8f, 2));

    AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

    ASSERT_EQ(decision.status, AILLE::DECISION_VALID);
    ASSERT_EQ(decision.models_agreed, 3);
    // Consensus value should be average of all 3 since they agree
    // (0.1 + 0.12 + 0.11) / 3 = 0.11
    // But engine applies smoothing: tanh(val * 100)
    // 0.11 * 100 = 11. tanh(11) is approx 1.0
    // Wait, the smoothPosition scale is 100.0f by default.

    float expected_consensus = 0.11f;
    float expected_final = std::tanh(expected_consensus * 100.0f);

    ASSERT_FLOAT_EQ(decision.final_value, expected_final);
}

TEST(TestConsensusFailure) {
    AILLE::AILLEConfig config;
    config.min_models_required = 2;
    config.min_confidence_threshold = 0.5f;
    AILLE::AILLEEngine engine(config);

    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.1f, 0.8f, 0));
    signals.push_back(AILLE::ModelSignal(-0.1f, 0.8f, 1)); // Disagreement

    AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

    // 2 signals, 1 positive, 1 negative. No majority.
    ASSERT_EQ(decision.status, AILLE::REJECTED_NO_CONSENSUS);
    ASSERT_TRUE(decision.fallback_used);
}

TEST(TestAuditLogger) {
    const auto audit_path = (std::filesystem::temp_directory_path() /
        ("ailee-audit-test-" + std::to_string(std::chrono::high_resolution_clock::now().time_since_epoch().count()) + ".csv")).string();
    AILLE::AuditLogger logger(audit_path);

    AILLE::Decision d;
    d.status = AILLE::DECISION_VALID;
    d.final_value = 0.75f;
    d.confidence = 0.90f;
    d.models_agreed = 3;
    d.fallback_used = false;
    d.execution_authorized = 1;
    d.num_contributing_models = 2;
    d.contributing_models[0] = 1;
    d.contributing_models[1] = 2;
    d.setReasoning("Test reasoning");

    logger.logDecision(d, "AAPL", "strat_1");
    logger.logDecision(d, "MSFT", "strat_2");
    ASSERT_TRUE(logger.verifyIntegrity());
    ASSERT_EQ(logger.getAuditTrailSize(), 2ULL);
    const auto audit_snapshot = logger.getAuditTrailSnapshot();
    ASSERT_EQ(audit_snapshot[0].execution_authorized, 1);
    ASSERT_EQ(audit_snapshot[1].schema_version, AILLE::AUDIT_RECORD_SCHEMA_AUTHORIZATION);
    ASSERT_TRUE(std::memcmp(audit_snapshot[0].hash, audit_snapshot[1].prev_hash, 32) == 0);

    std::ifstream file(audit_path);
    ASSERT_TRUE(file.is_open());

    std::string line;
    std::getline(file, line);
    ASSERT_TRUE(line.find("record_schema,execution_authorized") != std::string::npos);
    std::getline(file, line);
    ASSERT_TRUE(line.size() >= 7 && line.substr(line.size() - 7) == ",2,true");
}

TEST(TestAuditLoggerIntegrityFailure) {
    AILLE::AuditLogger logger;
    AILLE::Decision decision;
    decision.status = AILLE::DECISION_VALID;
    decision.final_value = -0.75f;
    decision.confidence = 0.90f;
    logger.logDecision(decision, "AAPL", "integrity-regression");
    logger.logDecision(decision, "MSFT", "integrity-regression");
    ASSERT_TRUE(logger.verifyIntegrity());

    // The logger owns a mutable trail. Corrupt it only in this adversarial test;
    // no production mutation API or persisted-file verification is implied.
    auto& trail = const_cast<std::vector<AILLE::AuditRecord>&>(logger.getAuditTrail());
    ASSERT_EQ(trail.size(), 2);
    const AILLE::AuditRecord original = trail[0];
    trail[0].final_value = 0.75f;
    ASSERT_FALSE(logger.verifyIntegrity());
    trail[0] = original;
    ASSERT_TRUE(logger.verifyIntegrity());

    const AILLE::AuditRecord second = trail[1];
    trail[1].prev_hash[0] ^= 1;
    ASSERT_FALSE(logger.verifyIntegrity());
    trail[1] = second;
    ASSERT_TRUE(logger.verifyIntegrity());

    // Independently calculated SHA-256 of the authorization-schema zero-valued
    // decision at timestamp 2.
    AILLE::AuditLogger binary_logger;
    AILLE::Decision binary_decision;
    binary_decision.status = AILLE::DECISION_VALID;
    binary_decision.timestamp_ns = 2;
    binary_logger.logDecision(binary_decision, "", "", "");
    const uint8_t expected_digest[32] = {
        0xad, 0x12, 0x5b, 0xd9, 0xaa, 0x1b, 0xef, 0xea,
        0x42, 0x20, 0x70, 0x38, 0x4b, 0x15, 0xc9, 0xa6,
        0x8e, 0xf8, 0xb0, 0x4b, 0x36, 0x2c, 0x88, 0xfa,
        0x0d, 0x74, 0x06, 0x6e, 0xde, 0xcd, 0x3f, 0x80
    };
    ASSERT_EQ(sizeof(AILLE::AuditRecord), 256ULL);
    const auto binary_snapshot = binary_logger.getAuditTrailSnapshot();
    ASSERT_TRUE(std::memcmp(binary_snapshot[0].hash, expected_digest, 32) == 0);
    binary_logger.logDecision(binary_decision, "", "", "");
    ASSERT_TRUE(binary_logger.verifyIntegrity());
    const auto extended_binary_snapshot = binary_logger.getAuditTrailSnapshot();
    ASSERT_TRUE(std::memcmp(extended_binary_snapshot[1].prev_hash, expected_digest, 32) == 0);
    auto& binary_trail = const_cast<std::vector<AILLE::AuditRecord>&>(binary_logger.getAuditTrail());
    binary_trail[0].hash[31] ^= 1;
    ASSERT_FALSE(binary_logger.verifyIntegrity());
    binary_trail[0].hash[31] ^= 1;
    ASSERT_TRUE(binary_logger.verifyIntegrity());
}

TEST(TestInvalidInputs) {
    AILLE::AILLEEngine engine;
    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(NAN, 0.8f, 0));

    AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

    ASSERT_EQ(decision.status, AILLE::REJECTED_LOW_CONFIDENCE); // We set it to this in code
    ASSERT_TRUE(std::string(decision.getReasoningString()).find("NaN/Inf") != std::string::npos);
}

TEST(TestNegativeConfidence) {
    AILLE::AILLEEngine engine;
    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.1f, -0.5f, 0));

    AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

    ASSERT_EQ(decision.status, AILLE::REJECTED_LOW_CONFIDENCE);
    ASSERT_TRUE(std::string(decision.getReasoningString()).find("confidence out of range") != std::string::npos);
}

TEST(TestConfidenceAboveOne) {
    AILLE::AILLEEngine engine;
    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.1f, 1.5f, 0));

    AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

    ASSERT_EQ(decision.status, AILLE::REJECTED_LOW_CONFIDENCE);
    ASSERT_TRUE(std::string(decision.getReasoningString()).find("confidence out of range") != std::string::npos);
}

TEST(TestMaxModelCountTruncation) {
    AILLE::AILLEConfig config;
    config.max_model_count = 2;
    config.min_confidence_threshold = 0.5f;
    config.min_models_required = 1;
    AILLE::AILLEEngine engine(config);

    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.1f, 0.8f, 0));
    signals.push_back(AILLE::ModelSignal(0.1f, 0.8f, 1));
    signals.push_back(AILLE::ModelSignal(0.1f, 0.8f, 2));
    signals.push_back(AILLE::ModelSignal(0.1f, 0.8f, 3));
    signals.push_back(AILLE::ModelSignal(0.1f, 0.8f, 4));

    AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

    ASSERT_EQ(decision.status, AILLE::DECISION_VALID);
    // Only 2 models should contribute
    ASSERT_TRUE(decision.num_contributing_models <= 2);
}

TEST(TestRejectsStaleSignalsForHFT) {
    AILLE::AILLEConfig config;
    config.max_signal_age_ns = 1000;
    AILLE::AILLEEngine engine(config);

    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.1f, 0.8f, 0));
    signals.push_back(AILLE::ModelSignal(0.1f, 0.8f, 1));
    signals[0].timestamp_ns = 1;
    signals[1].timestamp_ns = 1;

    AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

    ASSERT_EQ(decision.status, AILLE::REJECTED_LOW_CONFIDENCE);
    ASSERT_TRUE(decision.fallback_used);
    ASSERT_TRUE(std::string(decision.getReasoningString()).find("stale timestamp") != std::string::npos);
}

TEST(TestRejectsDuplicateModelIdsForHFT) {
    AILLE::AILLEEngine engine;

    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.1f, 0.8f, 7));
    signals.push_back(AILLE::ModelSignal(0.1f, 0.8f, 7));

    AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

    ASSERT_EQ(decision.status, AILLE::REJECTED_NO_CONSENSUS);
    ASSERT_TRUE(decision.fallback_used);
    ASSERT_TRUE(std::string(decision.getReasoningString()).find("duplicate model_id") != std::string::npos);
}

TEST(TestMaxPositionClampForHFT) {
    AILLE::AILLEConfig config;
    config.max_position_abs = 0.25f;
    AILLE::AILLEEngine engine(config);

    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(10.0f, 0.8f, 0));
    signals.push_back(AILLE::ModelSignal(10.0f, 0.8f, 1));

    AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

    ASSERT_EQ(decision.status, AILLE::DECISION_VALID);
    ASSERT_FLOAT_EQ(decision.final_value, 0.25f);
}

TEST(TestFallbackBufferAccumulation) {
    AILLE::AILLEConfig config;
    config.min_confidence_threshold = 0.5f;
    config.min_models_required = 3; // Require 3 models so 2 signals fail consensus
    config.fallback_window_size = 10;
    AILLE::AILLEEngine engine(config);

    std::vector<AILLE::ModelSignal> disagreeing;
    disagreeing.push_back(AILLE::ModelSignal(0.1f, 0.8f, 0));
    disagreeing.push_back(AILLE::ModelSignal(-0.1f, 0.8f, 1));

    // Make multiple decisions that trigger fallback
    AILLE::Decision d1 = engine.makeDecision(disagreeing.data(), disagreeing.size());
    ASSERT_TRUE(d1.fallback_used);

    // After several rejections the fallback value stays at 0 (buffer still empty)
    // Now make a valid decision to populate the fallback buffer
    std::vector<AILLE::ModelSignal> valid_signals;
    valid_signals.push_back(AILLE::ModelSignal(0.1f, 0.8f, 0));
    valid_signals.push_back(AILLE::ModelSignal(0.12f, 0.8f, 1));
    valid_signals.push_back(AILLE::ModelSignal(0.11f, 0.8f, 2));

    AILLE::Decision d2 = engine.makeDecision(valid_signals.data(), valid_signals.size());
    ASSERT_EQ(d2.status, AILLE::DECISION_VALID);

    // Now fallback buffer is non-empty; next disagreeing decision uses a non-zero fallback
    AILLE::Decision d3 = engine.makeDecision(disagreeing.data(), disagreeing.size());
    ASSERT_TRUE(d3.fallback_used);
    ASSERT_TRUE(std::abs(d3.final_value) > 0.0f);
}

TEST(TestEmptySignals) {
    AILLE::AILLEEngine engine;
    std::vector<AILLE::ModelSignal> signals;

    AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

    ASSERT_EQ(decision.status, AILLE::ERROR_NO_MODELS);
}


TEST(TestPerformanceLayerPublishesAdvisoryIPCEnvelope) {
    AILLE::PerformanceLayer layer;
    AILLE::ModelSignal signal(0.42f, 0.91f, 7);

    AILLE::IPCSignalEnvelope envelope = layer.publishAdvisorySignal(signal, 123);

    ASSERT_EQ(envelope.sequence, 123);
    ASSERT_TRUE(envelope.advisory_only);
    ASSERT_FLOAT_EQ(envelope.signal.value, 0.42f);
    ASSERT_FLOAT_EQ(envelope.signal.confidence, 0.91f);
    ASSERT_EQ(envelope.signal.model_id, 7);
    ASSERT_TRUE(envelope.published_timestamp_ns >= signal.timestamp_ns);
}

TEST(TestPerformanceLayerSIMDConsensusIsPassiveVectorSummary) {
    AILLE::PerformanceLayer layer;
    const AILLE::ModelSignal signals[] = {
        AILLE::ModelSignal(1.0f, 0.8f, 1),
        AILLE::ModelSignal(-0.5f, 0.6f, 2),
        AILLE::ModelSignal(10.0f, 0.1f, 3),
        AILLE::ModelSignal(std::numeric_limits<float>::quiet_NaN(), 0.9f, 4),
        AILLE::ModelSignal(1.0f, std::numeric_limits<float>::infinity(), 5)
    };
    const auto summary = layer.evaluateConsensusVector(signals, 5, 0.5f);
    ASSERT_TRUE(summary.advisory_only);
    ASSERT_EQ(summary.valid_lanes, 2);
    ASSERT_EQ(summary.positive_votes, 1);
    ASSERT_EQ(summary.negative_votes, 1);
    ASSERT_FLOAT_EQ(summary.weighted_sum, 0.5f);
    ASSERT_FLOAT_EQ(summary.total_weight, 1.4f);
    ASSERT_FLOAT_EQ(signals[0].value, 1.0f);
    ASSERT_FLOAT_EQ(signals[1].value, -0.5f);

    const auto empty = layer.evaluateConsensusVector(nullptr, 0, 0.5f);
    ASSERT_TRUE(empty.advisory_only);
    ASSERT_EQ(empty.valid_lanes, 0);
    ASSERT_FLOAT_EQ(empty.weighted_sum, 0.0f);
    ASSERT_FLOAT_EQ(empty.total_weight, 0.0f);
}

TEST(TestHardwareKernelManifestNeverEmitsOrders) {
    AILLE::PerformanceLayer layer;
    AILLE::HardwareKernelManifest fpga = layer.describeHardwareTarget(AILLE::HardwareTarget::FPGA);
    AILLE::HardwareKernelManifest asic = layer.describeHardwareTarget(AILLE::HardwareTarget::ASIC);

    ASSERT_TRUE(fpga.advisory_only);
    ASSERT_FALSE(fpga.emits_orders);
    ASSERT_TRUE(fpga.supports_fixed_point);
    ASSERT_TRUE(fpga.supports_streaming_ipc);
    ASSERT_TRUE(std::string(fpga.kernel_name).find("fpga") != std::string::npos);

    ASSERT_TRUE(asic.advisory_only);
    ASSERT_FALSE(asic.emits_orders);
    ASSERT_TRUE(asic.supports_fixed_point);
    ASSERT_TRUE(std::string(asic.execution_model).find("advisory") != std::string::npos);
}

TEST(TestVersionConstant) {
    ASSERT_TRUE(AILLE::AILLE_VERSION != nullptr);
    ASSERT_TRUE(std::string(AILLE::AILLE_VERSION).length() > 0);
}

TEST(TestSafetyInvariantsFailClosed) {
    AILLE::SafetyState safety;
    AILLE::AILLEEngine engine;
    engine.setSafetyState(&safety);
    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.8f, 0.9f, 0));
    signals.push_back(AILLE::ModelSignal(0.8f, 0.9f, 1));

    safety.kill_switch = true;
    AILLE::Decision decision_ks = engine.makeDecision(signals.data(), signals.size());
    ASSERT_EQ(decision_ks.status, AILLE::FALLBACK_ACTIVATED);
    ASSERT_FLOAT_EQ(decision_ks.final_value, 0.0f);

    safety.kill_switch = false;
    safety.hardware_fault = true;
    AILLE::Decision decision_hf = engine.makeDecision(signals.data(), signals.size());
    ASSERT_EQ(decision_hf.status, AILLE::FALLBACK_ACTIVATED);
    ASSERT_FLOAT_EQ(decision_hf.final_value, 0.0f);
}

TEST(TestNoExecutionCapabilityAdded) {
    AILLE::AILLEConfig config;
    AILLE::HAL::NICHostRuntime runtime(config);
    ASSERT_TRUE(runtime.isAdvisoryOnly());
    ASSERT_TRUE(runtime.requiresHumanConfirmation());
}

TEST(TestHumanConfirmationBoundary) {
    AILLE::AILLEConfig config;
    AILLE::HAL::NICHostRuntime runtime(config);
    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.5f, 0.9f, 0));
    signals.push_back(AILLE::ModelSignal(0.6f, 0.9f, 1));

    AILLE::Decision d = runtime.processSignals(signals);
    // If it succeeds, it must be because advisory_only is respected
    // We already check this inside NICHostRuntime, if it fails it returns FALLBACK
    ASSERT_EQ(d.status, AILLE::DECISION_VALID);
    ASSERT_EQ(d.execution_authorized, 0);
    // And reasoning contains "[FPGA Accelerated]"
    ASSERT_TRUE(std::string(d.getReasoningString()).find("[FPGA Accelerated]") != std::string::npos);
}

TEST(TestSafetyLayerFinalVeto) {
    AILLE::AILLEConfig config;
    config.min_confidence_threshold = 0.5f;
    config.grace_confidence_threshold = 0.4f;
    AILLE::HAL::NICHostRuntime runtime(config);

    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.5f, 0.1f, 0)); // Very low confidence
    signals.push_back(AILLE::ModelSignal(0.6f, 0.1f, 1));

    AILLE::Decision d = runtime.processSignals(signals);

    // Should be vetoed by safety layer before FPGA processing
    ASSERT_EQ(d.status, AILLE::REJECTED_LOW_CONFIDENCE);
    ASSERT_FLOAT_EQ(d.final_value, 0.0f); // Safe fallback
    ASSERT_EQ(d.execution_authorized, 0);
    ASSERT_TRUE(std::string(d.getReasoningString()).find("Safety layer veto") != std::string::npos);
}

TEST(TestKillSwitchReducesRisk) {    AILLE::SafetyState safety;

    AILLE::AILLEConfig config;
    AILLE::HAL::NICHostRuntime runtime(config);
    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.5f, 0.9f, 0));
    signals.push_back(AILLE::ModelSignal(0.6f, 0.9f, 1));

    runtime.engageKillSwitch();
    AILLE::Decision d = runtime.processSignals(signals);

    ASSERT_EQ(d.status, AILLE::FALLBACK_ACTIVATED);
    ASSERT_FLOAT_EQ(d.final_value, 0.0f); // Zero position
    ASSERT_EQ(d.execution_authorized, 0);
    ASSERT_TRUE(std::string(d.getReasoningString()).find("Kill switch engaged") != std::string::npos);
}

TEST(TestFailClosedHardwareFault) {    AILLE::SafetyState safety;

    AILLE::AILLEConfig config;
    AILLE::HAL::NICHostRuntime runtime(config);
    std::vector<AILLE::ModelSignal> signals;
    signals.push_back(AILLE::ModelSignal(0.5f, 0.9f, 0));
    signals.push_back(AILLE::ModelSignal(0.6f, 0.9f, 1));

    runtime.declareHardwareFault();
    AILLE::Decision d = runtime.processSignals(signals);

    ASSERT_EQ(d.status, AILLE::FALLBACK_ACTIVATED);
    ASSERT_FLOAT_EQ(d.final_value, 0.0f); // Zero position advisory
    ASSERT_EQ(d.execution_authorized, 0);
    ASSERT_TRUE(std::string(d.getReasoningString()).find("Hardware fault detected") != std::string::npos);
}


TEST(TestIngestPacketView) {
    uint8_t data[] = {0x01, 0x02, 0x03};
    AILLE::Ingest::DMARXDescriptor desc;
    desc.physical_addr = 0x1000;
    desc.length = 3;
    desc.status_flags = 0;
    desc.metadata = 0;
    desc.hardware_timestamp = 123456789;

    AILLE::Ingest::PacketView view(data, 3, &desc);

    ASSERT_EQ(view.length(), 3);
    ASSERT_EQ(view.data()[0], 0x01);
    ASSERT_TRUE(view.descriptor() != nullptr);
    ASSERT_EQ(view.descriptor()->hardware_timestamp, 123456789);
    ASSERT_FALSE(view.empty());
}

TEST(TestIngestFIXParser) {
    std::string msg = "48=12345\x01""44=100.5\x01""38=50\x01""54=1\x01";
    AILLE::Ingest::PacketView view(reinterpret_cast<const uint8_t*>(msg.c_str()), msg.length());

    auto event = AILLE::Ingest::FIXParser::parse(view);

    ASSERT_TRUE(event.is_valid);
    ASSERT_EQ(event.symbol_id, 12345);
    ASSERT_FLOAT_EQ(event.price, 100.5f);
    ASSERT_FLOAT_EQ(event.quantity, 50.0f);
    ASSERT_EQ(event.side, 1);
}

TEST(TestIngestNoExecutionCapability) {
    AILLE::AILLEConfig config;
    AILLE::HAL::NICHostRuntime runtime(config);
    AILLE::Ingest::InlineRiskFeedParser<AILLE::Ingest::FIXParser> parser(runtime);

    ASSERT_TRUE(runtime.isAdvisoryOnly());
}

TEST(TestIngestHumanConfirmationBoundary) {
    AILLE::AILLEConfig config;
    AILLE::HAL::NICHostRuntime runtime(config);
    AILLE::Ingest::InlineRiskFeedParser<AILLE::Ingest::FIXParser> parser(runtime);

    ASSERT_TRUE(runtime.requiresHumanConfirmation());
}

TEST(TestIngestSafetyLayerFinalVeto) {
    AILLE::AILLEConfig config;
    config.min_confidence_threshold = 0.99f; // Require very high confidence
    config.grace_confidence_threshold = 0.98f;
    AILLE::HAL::NICHostRuntime runtime(config);
    AILLE::Ingest::InlineRiskFeedParser<AILLE::Ingest::FIXParser> parser(runtime);

    // Mock FIX message: 48=12345|44=100.5|38=50|54=1|
    // The parser assigns 0.95f confidence. This should be vetoed by safety layer.
    std::string msg = "48=12345\x01""44=100.5\x01""38=50\x01""54=1\x01";
    AILLE::Ingest::PacketView view(reinterpret_cast<const uint8_t*>(msg.c_str()), msg.length());

    AILLE::Decision d = parser.processPacket(view);

    ASSERT_EQ(d.status, AILLE::REJECTED_LOW_CONFIDENCE);
    ASSERT_FLOAT_EQ(d.final_value, 0.0f);
}

TEST(TestIngestKillSwitchReducesRisk) {
    AILLE::AILLEConfig config;
    AILLE::HAL::NICHostRuntime runtime(config);
    AILLE::Ingest::InlineRiskFeedParser<AILLE::Ingest::FIXParser> parser(runtime);

    runtime.engageKillSwitch();

    std::string msg = "48=12345\x01""44=100.5\x01""38=50\x01""54=1\x01";
    AILLE::Ingest::PacketView view(reinterpret_cast<const uint8_t*>(msg.c_str()), msg.length());

    AILLE::Decision d = parser.processPacket(view);

    ASSERT_EQ(d.status, AILLE::FALLBACK_ACTIVATED);
    ASSERT_FLOAT_EQ(d.final_value, 0.0f);
}

TEST(TestIngestFailClosedHardwareFault) {
    AILLE::AILLEConfig config;
    AILLE::HAL::NICHostRuntime runtime(config);
    AILLE::Ingest::InlineRiskFeedParser<AILLE::Ingest::FIXParser> parser(runtime);

    runtime.declareHardwareFault();

    std::string msg = "48=12345\x01""44=100.5\x01""38=50\x01""54=1\x01";
    AILLE::Ingest::PacketView view(reinterpret_cast<const uint8_t*>(msg.c_str()), msg.length());

    AILLE::Decision d = parser.processPacket(view);

    ASSERT_EQ(d.status, AILLE::FALLBACK_ACTIVATED);
    ASSERT_FLOAT_EQ(d.final_value, 0.0f);
}

TEST(TestHardwareKillSwitchAdvisoryOnly) {
    AILLE::Enclave::HardwareKillSwitch ks;
    ASSERT_TRUE(ks.isAdvisoryOnly());
    ASSERT_TRUE(ks.requiresHumanConfirmation());
}

TEST(TestHardwareKillSwitchLimits) {
    AILLE::Enclave::RiskLimits limits;
    limits.max_exposure = 100.0f;
    limits.max_loss = 50.0f;
    limits.max_rule_violations = 2;
    AILLE::Enclave::HardwareKillSwitch ks(limits);

    AILLE::Decision d;
    d.status = AILLE::DECISION_VALID;
    d.final_value = 0.5f;
    d.execution_authorized = 1;

    // Normal behavior
    AILLE::Decision out1 = ks.enforce(d);
    ASSERT_EQ(out1.status, AILLE::DECISION_VALID);
    ASSERT_EQ(out1.execution_authorized, 1);
    ASSERT_FLOAT_EQ(out1.final_value, 0.5f);

    AILLE::Decision rejected = d;
    rejected.status = AILLE::REJECTED_LOW_CONFIDENCE;
    AILLE::Decision out_rejected = ks.enforce(rejected);
    ASSERT_EQ(out_rejected.status, AILLE::REJECTED_LOW_CONFIDENCE);
    ASSERT_EQ(out_rejected.execution_authorized, 0);

    AILLE::Decision fallback_flagged = d;
    fallback_flagged.fallback_used = true;
    ASSERT_EQ(ks.enforce(fallback_flagged).execution_authorized, 0);

    // Limit breached (exposure)
    ks.updateExposure(150.0f);
    AILLE::Decision out2 = ks.enforce(d);
    ASSERT_EQ(out2.status, AILLE::FALLBACK_ACTIVATED);
    ASSERT_EQ(out2.execution_authorized, 0);
    ASSERT_FLOAT_EQ(out2.final_value, 0.0f);
    ASSERT_TRUE(std::string(out2.getReasoningString()).find("Risk limits breached") != std::string::npos);

    // Reset and check kill switch engagement
    ks.updateExposure(50.0f);
    ks.engageKillSwitch();
    AILLE::Decision out3 = ks.enforce(d);
    ASSERT_EQ(out3.status, AILLE::FALLBACK_ACTIVATED);
    ASSERT_EQ(out3.execution_authorized, 0);
    ASSERT_FLOAT_EQ(out3.final_value, 0.0f);
    ASSERT_TRUE(std::string(out3.getReasoningString()).find("Kill switch engaged") != std::string::npos);
}

TEST(TestEnclaveHashChain) {
    AILLE::Enclave::EnclaveLogger logger(AILLE::Enclave::EnclaveType::SGX);

    logger.logDecision(12345, "input_digest_1", 0.5f);
    logger.logDecision(12346, "input_digest_2", 0.6f);

    ASSERT_TRUE(logger.verifyIntegrity());

    const auto& log = logger.getLog();
    ASSERT_EQ(log.size(), 2);
    if (log[0].prev_hash != "0000000000000000") {
        throw std::runtime_error("Assertion failed: log[0].prev_hash != \"0000000000000000\"");
    }
    if (log[1].prev_hash != log[0].hash) {
        throw std::runtime_error("Assertion failed: log[1].prev_hash != log[0].hash");
    }

    // Hash chain verification string construction check
    // The computeHash combines: rec.timestamp_ns << "|" << rec.input_digest << "|" << rec.output_value << "|" << rec.prev_hash
    std::hash<std::string> hasher;
    std::stringstream expected_input;
    expected_input << "12345|input_digest_1|0.5|0000000000000000";
    std::stringstream expected_hash;
    expected_hash << std::hex << hasher(expected_input.str());

    if (log[0].hash != expected_hash.str()) {
        throw std::runtime_error("Assertion failed: log[0].hash != expected_hash.str()");
    }
}

TEST(TestEnclaveRemoteAttestation) {
    AILLE::Enclave::EnclaveLogger sgx_logger(AILLE::Enclave::EnclaveType::SGX);
    sgx_logger.logDecision(12345, "digest", 0.5f);
    ASSERT_TRUE(sgx_logger.getLog()[0].signature.find("SGX_SIG") != std::string::npos);

    AILLE::Enclave::EnclaveLogger sev_logger(AILLE::Enclave::EnclaveType::SEV);
    sev_logger.logDecision(12345, "digest", 0.5f);
    ASSERT_TRUE(sev_logger.getLog()[0].signature.find("SEV_SIG") != std::string::npos);

    AILLE::Enclave::EnclaveLogger none_logger(AILLE::Enclave::EnclaveType::NONE);
    none_logger.logDecision(12345, "digest", 0.5f);
    ASSERT_TRUE(none_logger.getLog()[0].signature.find("UNVERIFIED") != std::string::npos);
}

TEST(TestObservabilityHealthStreamRingBuffer) {
    AILLE::Observability::HealthStreamRingBuffer<3> buffer;
    AILLE::Observability::MetricsSnapshot snap1;
    snap1.total_decisions = 1;
    AILLE::Observability::MetricsSnapshot snap2;
    snap2.total_decisions = 2;
    AILLE::Observability::MetricsSnapshot snap3;
    snap3.total_decisions = 3;

    ASSERT_TRUE(buffer.try_push(snap1));
    ASSERT_TRUE(buffer.try_push(snap2));
    ASSERT_FALSE(buffer.try_push(snap3)); // Should be full (capacity 3, but ring buffer drops if next is read)
    // Wait, ring buffer with capacity 3 can only hold 2 elements if we use (write+1)%capacity == read

    AILLE::Observability::MetricsSnapshot out;
    ASSERT_TRUE(buffer.try_pop(out));
    ASSERT_EQ(out.total_decisions, 1);

    // Now we can push snap3
    ASSERT_TRUE(buffer.try_push(snap3));
    ASSERT_TRUE(buffer.try_pop(out));
    ASSERT_EQ(out.total_decisions, 2);
}

TEST(TestObservabilityExportPlanePrometheus) {
    AILLE::Observability::ExportPlane export_plane;

    AILLE::Decision d1;
    d1.status = AILLE::DECISION_VALID;
    export_plane.recordDecision(0, d1);

    AILLE::Decision d2;
    d2.status = AILLE::REJECTED_LOW_CONFIDENCE;
    export_plane.recordDecision(1, d2);

    std::string prom = export_plane.generatePrometheusExport();
    ASSERT_TRUE(prom.find("aille_total_decisions 2") != std::string::npos);
    ASSERT_TRUE(prom.find("aille_valid_decisions 1") != std::string::npos);
    ASSERT_TRUE(prom.find("aille_fallback_activations 1") != std::string::npos);
    ASSERT_TRUE(prom.find("aille_rejected_confidence 1") != std::string::npos);
}

TEST(TestObservabilityNoExecutionCapabilityAdded) {
    AILLE::Observability::ExportPlane export_plane;
    ASSERT_TRUE(export_plane.isAdvisoryOnly());
}

TEST(TestObservabilityHumanConfirmationBoundary) {
    AILLE::Observability::ExportPlane export_plane;
    ASSERT_TRUE(export_plane.requiresHumanConfirmation());
}

TEST(TestObservabilitySafetyLayerFinalVeto) {
    AILLE::Observability::ExportPlane export_plane;
    AILLE::Decision d;
    d.status = AILLE::REJECTED_LOW_CONFIDENCE;
    d.final_value = 0.5f; // Should be vetoed
    d.execution_authorized = 1;

    AILLE::Decision vetoed = export_plane.enforceSafetyLayerVeto(d);
    ASSERT_EQ(vetoed.status, AILLE::REJECTED_LOW_CONFIDENCE);
    ASSERT_EQ(vetoed.execution_authorized, 0);
    ASSERT_FLOAT_EQ(vetoed.final_value, 0.0f);
    ASSERT_TRUE(vetoed.fallback_used);
    ASSERT_TRUE(std::string(vetoed.getReasoningString()).find("Safety layer veto") != std::string::npos);

    AILLE::Decision fallback_flagged;
    fallback_flagged.status = AILLE::DECISION_VALID;
    fallback_flagged.fallback_used = true;
    fallback_flagged.execution_authorized = 1;
    ASSERT_EQ(export_plane.enforceSafetyLayerVeto(fallback_flagged).execution_authorized, 0);
}

TEST(TestObservabilityKillSwitchReducesRisk) {    AILLE::SafetyState safety;

    AILLE::Observability::ExportPlane export_plane(&safety);
    safety.kill_switch = true;

    AILLE::Decision d;
    d.status = AILLE::DECISION_VALID;
    d.final_value = 0.5f;
    d.execution_authorized = 1;

    AILLE::Decision safe_decision = export_plane.enforceSafetyLayerVeto(d);
    ASSERT_EQ(safe_decision.status, AILLE::FALLBACK_ACTIVATED);
    ASSERT_EQ(safe_decision.execution_authorized, 0);
    ASSERT_FLOAT_EQ(safe_decision.final_value, 0.0f);
    ASSERT_TRUE(safe_decision.fallback_used);
    ASSERT_TRUE(std::string(safe_decision.getReasoningString()).find("Kill switch engaged") != std::string::npos);
}

TEST(TestObservabilityFailClosedHardwareFault) {    AILLE::SafetyState safety;

    AILLE::Observability::ExportPlane export_plane(&safety);
    safety.hardware_fault = true;

    AILLE::Decision d;
    d.status = AILLE::DECISION_VALID;
    d.final_value = 0.5f;
    d.execution_authorized = 1;

    AILLE::Decision safe_decision = export_plane.enforceSafetyLayerVeto(d);
    ASSERT_EQ(safe_decision.status, AILLE::FALLBACK_ACTIVATED);
    ASSERT_EQ(safe_decision.execution_authorized, 0);
    ASSERT_FLOAT_EQ(safe_decision.final_value, 0.0f);
    ASSERT_TRUE(safe_decision.fallback_used);
    ASSERT_TRUE(std::string(safe_decision.getReasoningString()).find("Hardware fault detected") != std::string::npos);
}

TEST(V7_2_PipelineRunsWithoutCrash) {
    AILLE::evaluate_v7_pipeline();
    ASSERT_TRUE(true);
}

TEST(V7_5_LanternRuns) {
    auto lantern = aillee_spire::get_lantern();
    ASSERT_TRUE(lantern.pulse >= 0.0);
    ASSERT_TRUE(lantern.pulse <= 1.0);
}

TEST(TestLayer8ArbitrationSizing) {
    ASSERT_EQ(sizeof(AILLE::Advisory), 64ULL);
    ASSERT_EQ(sizeof(AILLE::AllocationDecision), 64ULL);
    ASSERT_EQ(sizeof(AILLE::ArbitrationTraceStep), 64ULL);
}

TEST(TestLayer9RoutingSizing) {
    ASSERT_EQ(sizeof(AILLE::LiquidityCap), 64ULL);
    ASSERT_EQ(sizeof(AILLE::RoutingRule), 64ULL);
    ASSERT_EQ(sizeof(AILLE::ShockBounds), 64ULL);
    ASSERT_EQ(sizeof(AILLE::CrossAssetDecision), 64ULL);
    ASSERT_EQ(sizeof(AILLE::StressProfile), 64ULL);
    ASSERT_EQ(sizeof(AILLE::LiquidityState), 64ULL);
    ASSERT_EQ(sizeof(AILLE::LiquidityFlow), 64ULL);
    ASSERT_EQ(sizeof(AILLE::RoutingTraceStep), 64ULL);
    ASSERT_EQ(sizeof(AILLE::RoutingResult), 64ULL);
}

TEST(TestLayer10GovernorReconciliationSizing) {
    ASSERT_EQ(sizeof(AILLE::GovernorProposal), 64ULL);
    ASSERT_EQ(sizeof(AILLE::GovernorDecision), 64ULL);
    ASSERT_EQ(sizeof(AILLE::ReconciliationTraceStep), 64ULL);
    ASSERT_EQ(sizeof(AILLE::ReconciliationResidual), 64ULL);
    ASSERT_EQ(sizeof(AILLE::ReconciledResultSummary), 64ULL);
}

TEST(TestLayer10GovernorReconciliationWalkthrough) {
    std::vector<AILLE::GovernorProposal> proposals;

    // STRATEGY: Proposed Value = 100.0
    AILLE::GovernorProposal strat_prop{};
    strat_prop.asset_id = AILLE::AssetId::BTC;
    strat_prop.governor_type = static_cast<uint8_t>(AILLE::GovernorType::STRATEGY);
    strat_prop.proposed_value = 100.0;
    proposals.push_back(strat_prop);

    // RETURN: Proposed Value = 120.0
    AILLE::GovernorProposal ret_prop{};
    ret_prop.asset_id = AILLE::AssetId::BTC;
    ret_prop.governor_type = static_cast<uint8_t>(AILLE::GovernorType::RETURN);
    ret_prop.proposed_value = 120.0;
    proposals.push_back(ret_prop);

    // LIQUIDITY: Limit Proposed Value = 80.0
    AILLE::GovernorProposal liq_prop{};
    liq_prop.asset_id = AILLE::AssetId::BTC;
    liq_prop.governor_type = static_cast<uint8_t>(AILLE::GovernorType::LIQUIDITY);
    liq_prop.proposed_value = 80.0;
    proposals.push_back(liq_prop);

    // RISK: Proposed Value = 50.0, risk_score = 80.0
    AILLE::GovernorProposal risk_prop{};
    risk_prop.asset_id = AILLE::AssetId::BTC;
    risk_prop.governor_type = static_cast<uint8_t>(AILLE::GovernorType::RISK);
    risk_prop.proposed_value = 50.0;
    risk_prop.risk_score = 80.0;
    proposals.push_back(risk_prop);

    // COMPLIANCE: Proposed Value = 0.0, flags = ReconciliationFlags::NONE
    AILLE::GovernorProposal comp_prop{};
    comp_prop.asset_id = AILLE::AssetId::BTC;
    comp_prop.governor_type = static_cast<uint8_t>(AILLE::GovernorType::COMPLIANCE);
    comp_prop.proposed_value = 0.0;
    proposals.push_back(comp_prop);

    AILLE::ReconciledResult res = AILLE::reconcile_governors(proposals, AILLE::AssetId::BTC);

    // Walks standard Ladder + Overrides:
    // STRATEGY -> 100.0
    // RETURN -> 120.0
    // LIQUIDITY -> clamps 120.0 to 80.0 (VOL_CLAMP flags applied)
    // RISK -> risk_score is 80.0 (> 75.0), clamps 80.0 to 50.0 (RISK_LIMIT flag applied)
    // COMPLIANCE -> passes (no block)
    // Result should be 50.0 resolved_type = RISK.
    ASSERT_FLOAT_EQ(res.decision.final_value, 50.0);
    ASSERT_EQ(res.decision.resolved_type, static_cast<uint8_t>(AILLE::GovernorType::RISK));

    // Verify correct flags
    uint8_t expected_flags = static_cast<uint8_t>(AILLE::ReconciliationFlags::VOL_CLAMP) |
                             static_cast<uint8_t>(AILLE::ReconciliationFlags::RISK_LIMIT);
    ASSERT_EQ(res.decision.flags_applied, expected_flags);

    // Verify trace steps logged
    ASSERT_TRUE(res.summary.trace_count > 0);

    // Verify exact calculated residual value:
    // COMP: 1.0 * |0.0 - 50.0| = 50.0
    // RISK: 0.8 * |50.0 - 50.0| = 0.0
    // LIQ: 0.6 * |80.0 - 50.0| = 18.0
    // RET: 0.5 * |120.0 - 50.0| = 35.0
    // STRAT: 0.5 * |100.0 - 50.0| = 25.0
    // Sum = 50 + 0 + 18 + 35 + 25 = 128.0
    ASSERT_FLOAT_EQ(res.residual.residual_value, 128.0);
    ASSERT_FLOAT_EQ(res.summary.total_residual, 128.0);
}

TEST(TestLayer10ComplianceHardBlock) {
    std::vector<AILLE::GovernorProposal> proposals;

    AILLE::GovernorProposal strat_prop{};
    strat_prop.asset_id = AILLE::AssetId::BTC;
    strat_prop.governor_type = static_cast<uint8_t>(AILLE::GovernorType::STRATEGY);
    strat_prop.proposed_value = 100.0;
    proposals.push_back(strat_prop);

    AILLE::GovernorProposal comp_prop{};
    comp_prop.asset_id = AILLE::AssetId::BTC;
    comp_prop.governor_type = static_cast<uint8_t>(AILLE::GovernorType::COMPLIANCE);
    comp_prop.proposed_value = 0.0;
    comp_prop.flags = static_cast<uint8_t>(AILLE::ReconciliationFlags::HARD_BLOCK);
    proposals.push_back(comp_prop);

    AILLE::ReconciledResult res = AILLE::reconcile_governors(proposals, AILLE::AssetId::BTC);

    ASSERT_FLOAT_EQ(res.decision.final_value, 0.0);
    ASSERT_EQ(res.decision.resolved_type, static_cast<uint8_t>(AILLE::GovernorType::COMPLIANCE));
    ASSERT_TRUE(res.decision.flags_applied & static_cast<uint8_t>(AILLE::ReconciliationFlags::HARD_BLOCK));
}

TEST(TestLayer11PortfolioConstraintsSizing) {
    ASSERT_EQ(sizeof(AILLE::ConstraintRule), 64ULL);
    ASSERT_EQ(sizeof(AILLE::SectorDefinition), 64ULL);
    ASSERT_EQ(sizeof(AILLE::CorrelationProfile), 64ULL);
    ASSERT_EQ(sizeof(AILLE::RiskBudget), 64ULL);
    ASSERT_EQ(sizeof(AILLE::ConstraintTraceStep), 64ULL);
    ASSERT_EQ(sizeof(AILLE::AssetAllocation), 64ULL);
    ASSERT_EQ(sizeof(AILLE::ConstraintResultSummary), 64ULL);
}

TEST(TestLayer11PortfolioConstraintsDeterministicWalk) {
    AILLE::AssetAllocations proposed;
    proposed.count = 3;

    proposed.allocations[0].asset_id = AILLE::AssetId::BTC;
    proposed.allocations[0].allocation = 0.35;
    proposed.allocations[0].risk_score = 60.0;

    proposed.allocations[1].asset_id = AILLE::AssetId::ETH;
    proposed.allocations[1].allocation = 0.25;
    proposed.allocations[1].risk_score = 80.0;

    proposed.allocations[2].asset_id = AILLE::AssetId::CASH;
    proposed.allocations[2].allocation = 0.40;
    proposed.allocations[2].risk_score = 0.0;

    AILLE::ConstraintRules rules;
    rules.count = 2;

    rules.rules[0].asset_id = AILLE::AssetId::BTC;
    rules.rules[0].is_active = 1;
    rules.rules[0].max_long_exposure = 0.40;
    rules.rules[0].max_short_exposure = 0.0;

    rules.rules[1].asset_id = AILLE::AssetId::ETH;
    rules.rules[1].is_active = 1;
    rules.rules[1].max_long_exposure = 0.30;
    rules.rules[1].max_short_exposure = 0.0;

    AILLE::SectorDefinitions sectors;
    sectors.count = 1;
    sectors.sectors[0].sector_id = static_cast<uint8_t>(AILLE::SectorId::CRYPTO);
    sectors.sectors[0].is_active = 1;
    sectors.sectors[0].max_sector_exposure = 0.50;
    std::strcpy(sectors.sectors[0].sector_name, "CRYPTO");

    AILLE::CorrelationProfiles correlations;
    correlations.count = 1;
    correlations.profiles[0].asset_a = AILLE::AssetId::BTC;
    correlations.profiles[0].asset_b = AILLE::AssetId::ETH;
    correlations.profiles[0].is_active = 1;
    correlations.profiles[0].correlation_score = 0.85;

    AILLE::RiskBudget budget;
    budget.max_portfolio_risk = 25.0;
    budget.is_active = 1;

    AILLE::PortfolioConstraintResult result = AILLE::apply_portfolio_constraints(proposed, rules, sectors, correlations, budget);

    ASSERT_FLOAT_EQ(result.summary.initial_portfolio_risk, 41.0);

    // Initial check on CRYPTO cluster after evaluation
    double btc_alloc = result.allocations.allocations[0].allocation;
    double eth_alloc = result.allocations.allocations[1].allocation;

    ASSERT_FLOAT_EQ(btc_alloc, 0.175);
    ASSERT_FLOAT_EQ(eth_alloc, 0.125);
    ASSERT_FLOAT_EQ(result.summary.final_portfolio_risk, 20.5);
    ASSERT_TRUE(result.summary.trace_count > 0);
}

TEST(TestLayer9RoutingDeterministicWalk) {
    // 1. Setup decisions
    AILLE::CrossAssetDecisions decisions;
    decisions.count = 2;
    // BTC: surplus
    decisions.decisions[0].asset_id = AILLE::AssetId::BTC;
    decisions.decisions[0].target_allocation_ratio = 0.30;
    // GOLD: deficit / target
    decisions.decisions[1].asset_id = AILLE::AssetId::GOLD;
    decisions.decisions[1].target_allocation_ratio = 0.50;

    // 2. Setup stress profile
    AILLE::StressProfile stress{};
    stress.stress_level = static_cast<uint8_t>(AILLE::StressLevel::NORMAL);

    // 3. Setup liquidity states (Portfolio value = 1,000,000)
    AILLE::LiquidityStateSet states;
    states.count = 2;
    // BTC current: 50% allocation (value = 500,000)
    states.states[0].asset_id = AILLE::AssetId::BTC;
    states.states[0].current_liquidity_value = 500000.0;
    states.states[0].current_allocation_ratio = 0.50;
    states.states[0].flags = 0;
    // GOLD current: 10% allocation (value = 100,000)
    states.states[1].asset_id = AILLE::AssetId::GOLD;
    states.states[1].current_liquidity_value = 100000.0;
    states.states[1].current_allocation_ratio = 0.10;
    states.states[1].flags = 0;

    // 4. Setup liquidity caps
    AILLE::LiquidityCaps caps;
    caps.count = 2;
    // BTC max outflow = 15% (i.e. 75,000)
    caps.caps[0].asset_id = AILLE::AssetId::BTC;
    caps.caps[0].stress_level = static_cast<uint8_t>(AILLE::StressLevel::NORMAL);
    caps.caps[0].max_outflow_ratio = 0.15;
    // GOLD max inflow = 50% (i.e. 50,000)
    caps.caps[1].asset_id = AILLE::AssetId::GOLD;
    caps.caps[1].stress_level = static_cast<uint8_t>(AILLE::StressLevel::NORMAL);
    caps.caps[1].max_inflow_ratio = 0.50;

    // 5. Setup routing table
    AILLE::RoutingTable table;
    table.count = 1;
    table.rules[0].source = AILLE::AssetId::BTC;
    table.rules[0].primary_target = AILLE::AssetId::GOLD;
    table.rules[0].fallback_target = AILLE::AssetId::CASH;
    table.rules[0].stress_level = static_cast<uint8_t>(AILLE::StressLevel::NORMAL);
    table.rules[0].preferred_flow_ratio = 1.0; // Move all movable

    // 6. Setup shock bounds
    AILLE::ShockBounds bounds{};
    bounds.max_portfolio_liquidity_shift_per_step = 0.10; // 10% of 600k = 60k
    bounds.max_asset_liquidity_shift_per_step = 0.20;     // 20% of 500k = 100k, 20% of 100k = 20k

    // Surplus value of BTC: (0.50 - 0.30) * 600,000 = 120,000.
    // Cap outflow of BTC: 500,000 * 0.15 = 75,000.
    // Movable: std::min(120k, 75k) = 75,000.
    // Preferred flow: 75,000 * 1.0 = 75,000.
    // GOLD inflow cap: 100,000 * 0.50 = 50,000.
    // Since proposed flow of 75,000 > GOLD inflow cap of 50,000, primary target (GOLD) is blocked!
    // Since we didn't specify CASH in states, CASH doesn't exist so fallback is also blocked.
    // Therefore flow remains at source (0.0 actual flow).
    // Let's verify this!
    AILLE::DetailedRoutingResult res = AILLE::route_liquidity(decisions, stress, states, caps, table, bounds);
    ASSERT_EQ(res.flow_count, 0ULL);

    // Let's modify GOLD max inflow cap to be 0.80 (i.e. 80,000 limit) so primary target is NOT blocked.
    caps.caps[1].max_inflow_ratio = 0.80;
    res = AILLE::route_liquidity(decisions, stress, states, caps, table, bounds);

    // Now, movable is 75,000. Primary target is not blocked.
    // Shock bounds clamping:
    // Net flows proposed: BTC = -75k, GOLD = +75k.
    // Asset Shock bounds:
    // BTC: max_asset_liquidity_shift_per_step (0.20) * 500k = 100k limit. (75k is within limit, scale = 1.0)
    // GOLD: max_asset_liquidity_shift_per_step (0.20) * 100k = 20k limit. (75k exceeds 20k, scale = 20k/75k = 0.266667)
    // So proposed flow gets scaled down by min scale (0.266667) -> 75k * 0.266667 = 20,000.
    // Let's check portfolio-level clamp:
    // Total portfolio value = 600,000.
    // max_portfolio_liquidity_shift_per_step (0.10) * 600k = 60,000 limit.
    // Sum of proposed flows (scaled to asset limit) = 20,000, which is < 60,000.
    // So final flow should be exactly 20,000 from BTC to GOLD!
    ASSERT_EQ(res.flow_count, 1ULL);
    ASSERT_EQ(static_cast<uint16_t>(res.flows[0].source), static_cast<uint16_t>(AILLE::AssetId::BTC));
    ASSERT_EQ(static_cast<uint16_t>(res.flows[0].target), static_cast<uint16_t>(AILLE::AssetId::GOLD));
    ASSERT_FLOAT_EQ(res.flows[0].amount, 20000.0);
    ASSERT_FLOAT_EQ(res.summary.total_shift_value, 20000.0);
    ASSERT_EQ(res.summary.flow_count, 1ULL);
}

TEST(TestLayer8ArbitrationDeterministicWalk) {
    AILLE::Ladder ladder;
    AILLE::ScalingRules rules;

    std::vector<AILLE::Advisory> advisories;

    // 1. BTC (BRGAM)
    AILLE::Advisory btc{};
    btc.asset_id = AILLE::AssetId::BTC;
    btc.risk_score = 45.0;
    btc.safety_level = 0.85;
    btc.liquidity_level = 0.90;
    btc.regulatory_level = 0.50;
    btc.return_score = 0.70;
    btc.confidence = 0.80;
    btc.raw_flags = static_cast<uint32_t>(AILLE::AdvisoryFlags::NONE);
    advisories.push_back(btc);

    // 2. ETH (ERGAM)
    AILLE::Advisory eth{};
    eth.asset_id = AILLE::AssetId::ETH;
    eth.risk_score = 55.0;
    eth.safety_level = 0.50;
    eth.liquidity_level = 0.80;
    eth.regulatory_level = 0.25;
    eth.return_score = 0.60;
    eth.confidence = 0.75;
    eth.raw_flags = static_cast<uint32_t>(AILLE::AdvisoryFlags::NONE);
    advisories.push_back(eth);

    // 3. Gold (CRGAM-X)
    AILLE::Advisory gold{};
    gold.asset_id = AILLE::AssetId::GOLD;
    gold.risk_score = 15.0;
    gold.safety_level = 0.95;
    gold.liquidity_level = 0.60;
    gold.regulatory_level = 0.90;
    gold.return_score = 0.30;
    gold.confidence = 0.85;
    gold.raw_flags = static_cast<uint32_t>(AILLE::AdvisoryFlags::PREFERRED);
    advisories.push_back(gold);

    // 4. Equity High-Risk
    AILLE::Advisory equity{};
    equity.asset_id = AILLE::AssetId::EQUITY_HIGH_RISK;
    equity.risk_score = 90.0;
    equity.safety_level = 0.30;
    equity.liquidity_level = 0.10;
    equity.regulatory_level = 0.40;
    equity.return_score = 0.95;
    equity.confidence = 0.90;
    equity.raw_flags = static_cast<uint32_t>(AILLE::AdvisoryFlags::HARD_BLOCK);
    advisories.push_back(equity);

    AILLE::ArbitrationResult result = AILLE::arbitrate(advisories, ladder, rules);

    ASSERT_EQ(result.decision_count, 4ULL);

    // Verify Equity is 0.0 allocation (Hard Block / Safety Failure)
    ASSERT_FLOAT_EQ(result.decisions[3].recommended_allocation, 0.0f);

    // Verify BTC and Gold have high allocations
    ASSERT_TRUE(result.decisions[0].recommended_allocation > 0.40);
    ASSERT_TRUE(result.decisions[2].recommended_allocation > 0.40);

    // Verify ETH is soft-capped
    ASSERT_TRUE(result.decisions[1].recommended_allocation < 0.05);

    // Verify sum of allocations is 1.0
    double total = 0.0;
    for (size_t i = 0; i < result.decision_count; ++i) {
        total += result.decisions[i].recommended_allocation;
    }
    ASSERT_TRUE(std::abs(total - 1.0) < 1e-6);

    // Verify trace step count is positive
    ASSERT_TRUE(result.trace.step_count > 0ULL);
}

TEST(TestLayer12TemporalConsistencySizing) {
    ASSERT_TRUE(sizeof(AILLE::TemporalState) == 64);
    ASSERT_TRUE(sizeof(AILLE::TemporalResidual) == 64);
    ASSERT_TRUE(sizeof(AILLE::TemporalTraceStep) == 64);
    ASSERT_TRUE(sizeof(AILLE::TemporalPortfolioState) == 64);
}

TEST(TestLayer12TemporalConsistencyWalkthrough) {
    // 1. Setup previous states S_t (which holds historical w_{t} and w_{t-1})
    AILLE::TemporalStates prev_states;
    prev_states.count = 1;
    prev_states.states[0].asset_id = AILLE::AssetId::BTC;
    prev_states.states[0].prev_allocation = 0.35;       // w_{BTC, t}
    prev_states.states[0].prev_risk_score = 60.0;
    prev_states.states[0].prev_prev_allocation = 0.20;  // w_{BTC, t-1}
    prev_states.states[0].flags = 0;

    // 2. Setup proposed current states I_{t+1}
    AILLE::TemporalStates curr_states;
    curr_states.count = 1;
    curr_states.states[0].asset_id = AILLE::AssetId::BTC;
    curr_states.states[0].prev_allocation = 0.15;       // Proposed w_{BTC, t+1}
    curr_states.states[0].prev_risk_score = 60.0;
    curr_states.states[0].prev_prev_allocation = 0.0;   // Unset initially
    curr_states.states[0].flags = 0;

    AILLE::TemporalPortfolioState prev_portfolio{};
    AILLE::TemporalPortfolioState curr_portfolio{};
    AILLE::TemporalResiduals residuals{};
    AILLE::TemporalTraceSteps trace{};

    // Run consistency enforcement with max_drift_threshold = 0.05
    AILLE::enforce_temporal_consistency(
        prev_states,
        curr_states,
        prev_portfolio,
        curr_portfolio,
        residuals,
        trace,
        0.05
    );

    // Initial proposal: 0.15
    // Delta_t = 0.35 - 0.20 = +0.15
    // Delta_{t+1} = 0.15 - 0.35 = -0.20
    // Sign changes -> Oscillation detected!
    // Dampened val = 0.35 + 0.5 * (-0.20) = 0.25
    // Drift = |0.25 - 0.35| = 0.10 > 0.05
    // Clamped val = 0.35 - 0.05 = 0.30

    // Verify resolved allocation
    ASSERT_FLOAT_EQ(curr_states.states[0].prev_allocation, 0.30);
    // Verify historical value was correctly propagated
    ASSERT_FLOAT_EQ(curr_states.states[0].prev_prev_allocation, 0.35);
    // Verify oscillation flag is set (bit 0)
    ASSERT_TRUE((curr_states.states[0].flags & 1) != 0);

    // Verify residual sum: |0.30 - 0.35| = 0.05
    ASSERT_FLOAT_EQ(curr_portfolio.residual_sum, 0.05);
    ASSERT_FLOAT_EQ(curr_portfolio.portfolio_risk, 0.30 * 60.0);

    // Verify trace steps
    ASSERT_TRUE(trace.count == 1);
    ASSERT_TRUE(trace.steps[0].action_taken == static_cast<uint8_t>(AILLE::TemporalAction::OSCILLATED_AND_CLAMPED));
    ASSERT_FLOAT_EQ(trace.steps[0].before_value, 0.15);
    ASSERT_FLOAT_EQ(trace.steps[0].after_value, 0.30);
    ASSERT_FLOAT_EQ(trace.steps[0].residual, 0.05);
    ASSERT_TRUE(std::strcmp(trace.steps[0].log, "Oscillated & clamped") == 0);
}

TEST(TestLayer13StressRegimeOverrideSizing) {
    ASSERT_TRUE(sizeof(AILLE::StressOverrideRules) == 64);
    ASSERT_TRUE(sizeof(AILLE::SafeBaseline) == 64);
    ASSERT_TRUE(sizeof(AILLE::StressTraceStep) == 64);
    ASSERT_TRUE(sizeof(AILLE::StressPortfolioState) == 64);
}

TEST(TestLayer13StressRegimeOverrideWalkthrough) {
    // 1. Setup baseline
    AILLE::SafeBaselineContainer baselines;
    baselines.count = 3;
    baselines.baselines[0].asset_id = AILLE::AssetId::CASH;
    baselines.baselines[0].baseline_allocation = 0.70;
    baselines.baselines[0].flags = 1; // IS_SAFE_SET
    baselines.baselines[1].asset_id = AILLE::AssetId::BTC;
    baselines.baselines[1].baseline_allocation = 0.20;
    baselines.baselines[1].flags = 0;
    baselines.baselines[2].asset_id = AILLE::AssetId::ETH;
    baselines.baselines[2].baseline_allocation = 0.10;
    baselines.baselines[2].flags = 0;

    // 2. Setup previous allocations S_t
    AILLE::AssetAllocations prev_allocs;
    prev_allocs.count = 3;
    prev_allocs.allocations[0].asset_id = AILLE::AssetId::CASH;
    prev_allocs.allocations[0].allocation = 0.55;
    prev_allocs.allocations[0].risk_score = 0.0;
    prev_allocs.allocations[1].asset_id = AILLE::AssetId::BTC;
    prev_allocs.allocations[1].allocation = 0.30;
    prev_allocs.allocations[1].risk_score = 60.0;
    prev_allocs.allocations[2].asset_id = AILLE::AssetId::ETH;
    prev_allocs.allocations[2].allocation = 0.15;
    prev_allocs.allocations[2].risk_score = 80.0;

    // 3. Setup rules
    AILLE::StressOverrideRules rules{};
    rules.volatility_threshold = 0.50;
    rules.drawdown_threshold = 0.10;
    rules.correlation_threshold = 0.80;
    rules.residual_threshold = 0.20;
    rules.crash_dampening_factor = 0.50;
    rules.fallback_lambda = 0.70;
    rules.mode = static_cast<uint8_t>(AILLE::StressMode::NORMAL);

    // 4. Scenario A: NORMAL Flow (no override)
    {
        AILLE::AssetAllocations curr_allocs;
        curr_allocs.count = 3;
        curr_allocs.allocations[0].asset_id = AILLE::AssetId::CASH;
        curr_allocs.allocations[0].allocation = 0.43;
        curr_allocs.allocations[0].risk_score = 0.0;
        curr_allocs.allocations[1].asset_id = AILLE::AssetId::BTC;
        curr_allocs.allocations[1].allocation = 0.45;
        curr_allocs.allocations[1].risk_score = 60.0;
        curr_allocs.allocations[2].asset_id = AILLE::AssetId::ETH;
        curr_allocs.allocations[2].allocation = 0.12;
        curr_allocs.allocations[2].risk_score = 80.0;

        AILLE::StressPortfolioState state{};
        state.stress_level = static_cast<uint8_t>(AILLE::StressMode::NORMAL);
        state.volatility_index = 0.10;
        state.drawdown_index = 0.02;
        state.correlation_index = 0.30;
        state.temporal_residual_sum = 0.05;

        AILLE::StressTraceSteps trace{};

        AILLE::apply_stress_regime_override(rules, state, prev_allocs, curr_allocs, baselines, trace, false);

        // Allocations remain unchanged
        ASSERT_FLOAT_EQ(curr_allocs.allocations[0].allocation, 0.43);
        ASSERT_FLOAT_EQ(curr_allocs.allocations[1].allocation, 0.45);
        ASSERT_FLOAT_EQ(curr_allocs.allocations[2].allocation, 0.12);

        // No trace steps should have flags set
        ASSERT_EQ(trace.count, 3ULL);
        ASSERT_EQ(trace.steps[0].flags, 0);
        ASSERT_EQ(trace.steps[1].flags, 0);
        ASSERT_EQ(trace.steps[2].flags, 0);
    }

    // 5. Scenario B: EXPOSURE FREEZE Active
    {
        AILLE::AssetAllocations curr_allocs;
        curr_allocs.count = 3;
        curr_allocs.allocations[0].asset_id = AILLE::AssetId::CASH;
        curr_allocs.allocations[0].allocation = 0.43;
        curr_allocs.allocations[0].risk_score = 0.0;
        curr_allocs.allocations[1].asset_id = AILLE::AssetId::BTC;
        curr_allocs.allocations[1].allocation = 0.45; // Increase (prev is 0.30) -> Should be frozen to 0.30, then dampened to 0.15
        curr_allocs.allocations[1].risk_score = 60.0;
        curr_allocs.allocations[2].asset_id = AILLE::AssetId::ETH;
        curr_allocs.allocations[2].allocation = 0.12; // Decrease (prev is 0.15) -> NOT frozen, dampened to 0.06
        curr_allocs.allocations[2].risk_score = 80.0;

        AILLE::StressPortfolioState state{};
        state.stress_level = static_cast<uint8_t>(AILLE::StressMode::NORMAL);
        state.volatility_index = 0.40; // Volatility (0.40) > 0.5 * 0.50 (0.25) -> triggers freeze & STRESS mode
        state.drawdown_index = 0.02;
        state.correlation_index = 0.30;
        state.temporal_residual_sum = 0.05;

        AILLE::StressTraceSteps trace{};

        AILLE::apply_stress_regime_override(rules, state, prev_allocs, curr_allocs, baselines, trace, false);

        // CASH: unchanged
        ASSERT_FLOAT_EQ(curr_allocs.allocations[0].allocation, 0.43);
        // BTC: frozen to prev 0.30, then scaled by 0.50 -> 0.15
        ASSERT_FLOAT_EQ(curr_allocs.allocations[1].allocation, 0.15);
        // ETH: scaled by 0.50 -> 0.06 (no freeze)
        ASSERT_FLOAT_EQ(curr_allocs.allocations[2].allocation, 0.06);

        ASSERT_EQ(trace.count, 3ULL);
        // BTC flag has bit 1 (frozen) and bit 0 (dampened) set
        ASSERT_TRUE((trace.steps[1].flags & (1 << 1)) != 0);
        ASSERT_TRUE((trace.steps[1].flags & (1 << 0)) != 0);
        // ETH flag has bit 0 (dampened) but not bit 1 (frozen)
        ASSERT_TRUE((trace.steps[2].flags & (1 << 0)) != 0);
        ASSERT_TRUE((trace.steps[2].flags & (1 << 1)) == 0);
    }

    // 6. Scenario C: STRESS mode (Crash Dampening)
    {
        AILLE::AssetAllocations curr_allocs;
        curr_allocs.count = 3;
        curr_allocs.allocations[0].asset_id = AILLE::AssetId::CASH;
        curr_allocs.allocations[0].allocation = 0.43;
        curr_allocs.allocations[0].risk_score = 0.0;
        curr_allocs.allocations[1].asset_id = AILLE::AssetId::BTC;
        curr_allocs.allocations[1].allocation = 0.40; // No freeze in play (vol below threshold).
        curr_allocs.allocations[1].risk_score = 60.0;
        curr_allocs.allocations[2].asset_id = AILLE::AssetId::ETH;
        curr_allocs.allocations[2].allocation = 0.12;
        curr_allocs.allocations[2].risk_score = 80.0;

        AILLE::StressPortfolioState state{};
        state.stress_level = static_cast<uint8_t>(AILLE::StressMode::STRESS); // effective mode = STRESS
        state.volatility_index = 0.10;
        state.drawdown_index = 0.02;
        state.correlation_index = 0.30;
        state.temporal_residual_sum = 0.05;

        AILLE::StressTraceSteps trace{};

        AILLE::apply_stress_regime_override(rules, state, prev_allocs, curr_allocs, baselines, trace, false);

        // CASH: unchanged (non-risk bearing)
        ASSERT_FLOAT_EQ(curr_allocs.allocations[0].allocation, 0.43);
        // BTC: scaled by 0.50 -> 0.40 * 0.50 = 0.20
        ASSERT_FLOAT_EQ(curr_allocs.allocations[1].allocation, 0.20);
        // ETH: scaled by 0.50 -> 0.12 * 0.50 = 0.06
        ASSERT_FLOAT_EQ(curr_allocs.allocations[2].allocation, 0.06);

        ASSERT_EQ(trace.count, 3ULL);
        // BTC has bit 0 (dampened) set
        ASSERT_TRUE((trace.steps[1].flags & (1 << 0)) != 0);
        // ETH has bit 0 (dampened) set
        ASSERT_TRUE((trace.steps[2].flags & (1 << 0)) != 0);
    }

    // 7. Scenario D: CRISIS mode (Fallback Compression)
    {
        AILLE::AssetAllocations curr_allocs;
        curr_allocs.count = 3;
        curr_allocs.allocations[0].asset_id = AILLE::AssetId::CASH;
        curr_allocs.allocations[0].allocation = 0.43;
        curr_allocs.allocations[0].risk_score = 0.0;
        curr_allocs.allocations[1].asset_id = AILLE::AssetId::BTC;
        curr_allocs.allocations[1].allocation = 0.40;
        curr_allocs.allocations[1].risk_score = 60.0;
        curr_allocs.allocations[2].asset_id = AILLE::AssetId::ETH;
        curr_allocs.allocations[2].allocation = 0.12;
        curr_allocs.allocations[2].risk_score = 80.0;

        AILLE::StressPortfolioState state{};
        state.stress_level = static_cast<uint8_t>(AILLE::StressMode::CRISIS); // triggers CRISIS
        state.volatility_index = 0.10;
        state.drawdown_index = 0.02;
        state.correlation_index = 0.30;
        state.temporal_residual_sum = 0.05;

        AILLE::StressTraceSteps trace{};

        AILLE::apply_stress_regime_override(rules, state, prev_allocs, curr_allocs, baselines, trace, false);

        // Since it is CRISIS:
        // First, crash dampening applies to risk-bearing (BTC, ETH):
        // BTC dampened: 0.40 * 0.5 = 0.20
        // ETH dampened: 0.12 * 0.5 = 0.06
        // Next, fallback compression applies to all:
        // (1 - lambda) * allocation + lambda * baseline
        // lambda = 0.70
        // CASH: (0.30 * 0.43) + (0.70 * 0.70) = 0.129 + 0.490 = 0.619
        // BTC: (0.30 * 0.20) + (0.70 * 0.20) = 0.06 + 0.14 = 0.20
        // ETH: (0.30 * 0.06) + (0.70 * 0.10) = 0.018 + 0.070 = 0.088

        ASSERT_FLOAT_EQ(curr_allocs.allocations[0].allocation, 0.619);
        ASSERT_FLOAT_EQ(curr_allocs.allocations[1].allocation, 0.20);
        ASSERT_FLOAT_EQ(curr_allocs.allocations[2].allocation, 0.088);

        ASSERT_EQ(trace.count, 3ULL);
        // CASH has fallback applied (bit 2) but not dampened
        ASSERT_TRUE((trace.steps[0].flags & (1 << 2)) != 0);
        ASSERT_TRUE((trace.steps[0].flags & (1 << 0)) == 0);

        // BTC has dampened and fallback
        ASSERT_TRUE((trace.steps[1].flags & (1 << 0)) != 0);
        ASSERT_TRUE((trace.steps[1].flags & (1 << 2)) != 0);
    }
}

TEST(TestLayer14MetaGovernanceLockSizing) {
    ASSERT_TRUE(sizeof(AILLE::MetaGovernanceState) == 64);
    ASSERT_TRUE(sizeof(AILLE::MetaGovernanceTraceStep) == 64);
}

TEST(TestLayer14MetaGovernanceLockWalkthrough) {
    // 1. Clean Scenario (All layers verified successfully)
    {
        AILLE::ReconciledResult decision{};
        decision.summary.total_residual = 0.02; // < 0.05

        AILLE::PortfolioConstraintResult constraints{};
        constraints.summary.remaining_violations = 0;
        constraints.summary.final_portfolio_risk = 20.0;
        constraints.summary.max_risk_budget = 25.0; // risk under budget

        AILLE::StressPortfolioState stress_state{};
        stress_state.stress_level = 0; // NORMAL
        AILLE::StressTraceSteps stress_trace{};
        stress_trace.count = 0;

        AILLE::TemporalPortfolioState temporal_state{};
        temporal_state.residual_sum = 0.04; // < 0.10

        AILLE::MetaGovernanceTraceSteps trace{};

        AILLE::MetaGovernanceState result = AILLE::apply_meta_governance_lock(
            decision, constraints, stress_state, stress_trace, temporal_state, trace
        );

        ASSERT_TRUE(result.execution_ready == 1);
        ASSERT_FLOAT_EQ(result.final_portfolio_risk, 20.0);
        ASSERT_FLOAT_EQ(result.final_residual_sum, 0.06); // 0.02 + 0.04
        ASSERT_EQ(result.final_stress_level, 0);

        ASSERT_EQ(trace.count, 1ULL);
        ASSERT_EQ(trace.steps[0].reason_code, 0ULL);
        ASSERT_TRUE(std::strcmp(trace.steps[0].log, "Meta-governance lock verified & ready") == 0);
    }

    // 2. Governor Conflict Scenario
    {
        AILLE::ReconciledResult decision{};
        decision.summary.total_residual = 0.08; // > 0.05 (Conflict!)

        AILLE::PortfolioConstraintResult constraints{};
        constraints.summary.remaining_violations = 0;
        constraints.summary.final_portfolio_risk = 20.0;
        constraints.summary.max_risk_budget = 25.0;

        AILLE::StressPortfolioState stress_state{};
        stress_state.stress_level = 0;
        AILLE::StressTraceSteps stress_trace{};

        AILLE::TemporalPortfolioState temporal_state{};
        temporal_state.residual_sum = 0.04;

        AILLE::MetaGovernanceTraceSteps trace{};

        AILLE::MetaGovernanceState result = AILLE::apply_meta_governance_lock(
            decision, constraints, stress_state, stress_trace, temporal_state, trace
        );

        ASSERT_TRUE(result.execution_ready == 0);
        ASSERT_EQ(trace.count, 1ULL);
        ASSERT_EQ(trace.steps[0].reason_code, static_cast<uint32_t>(AILLE::MetaGovernanceReason::GOVERNOR_CONFLICT));
        ASSERT_TRUE(std::strcmp(trace.steps[0].log, "Governor conflict detected") == 0);
    }

    // 3. Constraint Violation Scenario
    {
        AILLE::ReconciledResult decision{};
        decision.summary.total_residual = 0.02;

        AILLE::PortfolioConstraintResult constraints{};
        constraints.summary.remaining_violations = 0;
        constraints.summary.final_portfolio_risk = 28.0; // > max risk budget of 25.0!
        constraints.summary.max_risk_budget = 25.0;

        AILLE::StressPortfolioState stress_state{};
        stress_state.stress_level = 0;
        AILLE::StressTraceSteps stress_trace{};

        AILLE::TemporalPortfolioState temporal_state{};
        temporal_state.residual_sum = 0.04;

        AILLE::MetaGovernanceTraceSteps trace{};

        AILLE::MetaGovernanceState result = AILLE::apply_meta_governance_lock(
            decision, constraints, stress_state, stress_trace, temporal_state, trace
        );

        ASSERT_TRUE(result.execution_ready == 0);
        ASSERT_EQ(trace.count, 1ULL);
        ASSERT_EQ(trace.steps[0].reason_code, static_cast<uint32_t>(AILLE::MetaGovernanceReason::CONSTRAINT_VIOLATION));
        ASSERT_TRUE(std::strcmp(trace.steps[0].log, "Constraint violation detected") == 0);
    }

    // 4. Missing Stress Override Scenario
    {
        AILLE::ReconciledResult decision{};
        decision.summary.total_residual = 0.02;

        AILLE::PortfolioConstraintResult constraints{};
        constraints.summary.remaining_violations = 0;
        constraints.summary.final_portfolio_risk = 20.0;
        constraints.summary.max_risk_budget = 25.0;

        AILLE::StressPortfolioState stress_state{};
        stress_state.stress_level = 1; // STRESS -> Requires stress override
        AILLE::StressTraceSteps stress_trace{};
        stress_trace.count = 0; // Missing override!

        AILLE::TemporalPortfolioState temporal_state{};
        temporal_state.residual_sum = 0.04;

        AILLE::MetaGovernanceTraceSteps trace{};

        AILLE::MetaGovernanceState result = AILLE::apply_meta_governance_lock(
            decision, constraints, stress_state, stress_trace, temporal_state, trace
        );

        ASSERT_TRUE(result.execution_ready == 0);
        ASSERT_EQ(trace.count, 1ULL);
        ASSERT_EQ(trace.steps[0].reason_code, static_cast<uint32_t>(AILLE::MetaGovernanceReason::STRESS_OVERRIDE_MISSING));
        ASSERT_TRUE(std::strcmp(trace.steps[0].log, "Stress override missing") == 0);
    }

    // 5. Temporal Inconsistency Scenario
    {
        AILLE::ReconciledResult decision{};
        decision.summary.total_residual = 0.02;

        AILLE::PortfolioConstraintResult constraints{};
        constraints.summary.remaining_violations = 0;
        constraints.summary.final_portfolio_risk = 20.0;
        constraints.summary.max_risk_budget = 25.0;

        AILLE::StressPortfolioState stress_state{};
        stress_state.stress_level = 0;
        AILLE::StressTraceSteps stress_trace{};

        AILLE::TemporalPortfolioState temporal_state{};
        temporal_state.residual_sum = 0.15; // > 0.10!

        AILLE::MetaGovernanceTraceSteps trace{};

        AILLE::MetaGovernanceState result = AILLE::apply_meta_governance_lock(
            decision, constraints, stress_state, stress_trace, temporal_state, trace
        );

        ASSERT_TRUE(result.execution_ready == 0);
        ASSERT_EQ(trace.count, 1ULL);
        ASSERT_EQ(trace.steps[0].reason_code, static_cast<uint32_t>(AILLE::MetaGovernanceReason::TEMPORAL_INCONSISTENT));
        ASSERT_TRUE(std::strcmp(trace.steps[0].log, "Temporal residual too high") == 0);
    }
}

TEST(TestLayer8ArbitrationHardening) {
    // 1. Determinism
    AILLE::Ladder ladder;
    AILLE::ScalingRules rules;
    std::vector<AILLE::Advisory> advisories;

    AILLE::Advisory btc{};
    btc.asset_id = AILLE::AssetId::BTC;
    btc.risk_score = 45.0;
    btc.safety_level = 0.85;
    btc.liquidity_level = 0.90;
    btc.regulatory_level = 0.50;
    btc.return_score = 0.70;
    btc.confidence = 0.80;
    btc.raw_flags = 0;
    advisories.push_back(btc);

    AILLE::ArbitrationResult result1 = AILLE::arbitrate(advisories, ladder, rules);
    AILLE::ArbitrationResult result2 = AILLE::arbitrate(advisories, ladder, rules);

    ASSERT_EQ(result1.decision_count, result2.decision_count);
    ASSERT_FLOAT_EQ(result1.decisions[0].recommended_allocation, result2.decisions[0].recommended_allocation);
    ASSERT_EQ(result1.trace.step_count, result2.trace.step_count);

    // 2. Boundary Condition & Failure Mode (All below safety hurdle)
    std::vector<AILLE::Advisory> low_safety_advisories;
    AILLE::Advisory failed_btc = btc;
    failed_btc.safety_level = 0.34; // fails < 0.35 safety hurdle
    low_safety_advisories.push_back(failed_btc);

    AILLE::ArbitrationResult result_fail = AILLE::arbitrate(low_safety_advisories, ladder, rules);
    ASSERT_FLOAT_EQ(result_fail.decisions[0].recommended_allocation, 0.0);
    ASSERT_TRUE(result_fail.trace.step_count > 0);
    ASSERT_TRUE(std::string(result_fail.trace.steps[0].log).find("Safety failure") != std::string::npos);

    // Exact boundary 0.35 (marginal cap)
    std::vector<AILLE::Advisory> boundary_advisories;
    AILLE::Advisory marginal_btc = btc;
    marginal_btc.safety_level = 0.35;
    boundary_advisories.push_back(marginal_btc);
    AILLE::ArbitrationResult result_marginal = AILLE::arbitrate(boundary_advisories, ladder, rules);
    // Should get marginal safety cap (half capacity)
    ASSERT_TRUE(result_marginal.trace.step_count > 0);
    bool found_marginal = false;
    for (size_t i = 0; i < result_marginal.trace.step_count; ++i) {
        if (std::string(result_marginal.trace.steps[i].log).find("Marginal safety cap") != std::string::npos) {
            found_marginal = true;
        }
    }
    ASSERT_TRUE(found_marginal);
}

TEST(TestLayer10GovernorReconciliationHardening) {
    // 1. Determinism
    std::vector<AILLE::GovernorProposal> proposals;
    AILLE::GovernorProposal strat_prop{};
    strat_prop.asset_id = AILLE::AssetId::BTC;
    strat_prop.governor_type = static_cast<uint8_t>(AILLE::GovernorType::STRATEGY);
    strat_prop.proposed_value = 100.0;
    proposals.push_back(strat_prop);

    AILLE::ReconciledResult res1 = AILLE::reconcile_governors(proposals, AILLE::AssetId::BTC);
    AILLE::ReconciledResult res2 = AILLE::reconcile_governors(proposals, AILLE::AssetId::BTC);

    ASSERT_FLOAT_EQ(res1.decision.final_value, res2.decision.final_value);
    ASSERT_FLOAT_EQ(res1.residual.residual_value, res2.residual.residual_value);
    ASSERT_EQ(res1.summary.trace_count, res2.summary.trace_count);

    // 2. Failure Mode (Empty proposal input list)
    std::vector<AILLE::GovernorProposal> empty_proposals;
    AILLE::ReconciledResult res_empty = AILLE::reconcile_governors(empty_proposals, AILLE::AssetId::BTC);
    ASSERT_FLOAT_EQ(res_empty.decision.final_value, 0.0);
    ASSERT_EQ(res_empty.decision.resolved_type, static_cast<uint8_t>(AILLE::GovernorType::STRATEGY));

    // 3. Risk Boundary Condition (Exactly 75.0 vs 75.1)
    std::vector<AILLE::GovernorProposal> boundary_proposals1;
    boundary_proposals1.push_back(strat_prop);
    AILLE::GovernorProposal risk_boundary1{};
    risk_boundary1.asset_id = AILLE::AssetId::BTC;
    risk_boundary1.governor_type = static_cast<uint8_t>(AILLE::GovernorType::RISK);
    risk_boundary1.proposed_value = 50.0;
    risk_boundary1.risk_score = 75.0; // not severe (>75.0 is severe)
    boundary_proposals1.push_back(risk_boundary1);

    AILLE::ReconciledResult res_boundary1 = AILLE::reconcile_governors(boundary_proposals1, AILLE::AssetId::BTC);
    ASSERT_FLOAT_EQ(res_boundary1.decision.final_value, 100.0); // No severe clamp

    std::vector<AILLE::GovernorProposal> boundary_proposals2;
    boundary_proposals2.push_back(strat_prop);
    AILLE::GovernorProposal risk_boundary2 = risk_boundary1;
    risk_boundary2.risk_score = 75.1; // severe
    boundary_proposals2.push_back(risk_boundary2);

    AILLE::ReconciledResult res_boundary2 = AILLE::reconcile_governors(boundary_proposals2, AILLE::AssetId::BTC);
    ASSERT_FLOAT_EQ(res_boundary2.decision.final_value, 50.0); // Severe clamp applied!
}

TEST(TestLayer11PortfolioConstraintsHardening) {
    // 1. Determinism
    AILLE::AssetAllocations proposed;
    proposed.count = 2;
    proposed.allocations[0].asset_id = AILLE::AssetId::BTC;
    proposed.allocations[0].allocation = 0.35;
    proposed.allocations[0].risk_score = 60.0;
    proposed.allocations[1].asset_id = AILLE::AssetId::CASH;
    proposed.allocations[1].allocation = 0.65;
    proposed.allocations[1].risk_score = 0.0;

    AILLE::ConstraintRules rules;
    AILLE::SectorDefinitions sectors;
    AILLE::CorrelationProfiles correlations;
    AILLE::RiskBudget budget;
    budget.is_active = 0;

    AILLE::PortfolioConstraintResult result1 = AILLE::apply_portfolio_constraints(proposed, rules, sectors, correlations, budget);
    AILLE::PortfolioConstraintResult result2 = AILLE::apply_portfolio_constraints(proposed, rules, sectors, correlations, budget);

    ASSERT_FLOAT_EQ(result1.summary.final_portfolio_risk, result2.summary.final_portfolio_risk);
    ASSERT_FLOAT_EQ(result1.allocations.allocations[0].allocation, result2.allocations.allocations[0].allocation);
    ASSERT_EQ(result1.summary.trace_count, result2.summary.trace_count);

    // 2. Boundary Condition (Risk budget exactly met vs breached)
    budget.is_active = 1;
    budget.max_portfolio_risk = 21.0; // BTC risk is 0.35 * 60 = 21.0. Met exactly!
    AILLE::PortfolioConstraintResult result_met = AILLE::apply_portfolio_constraints(proposed, rules, sectors, correlations, budget);
    ASSERT_FLOAT_EQ(result_met.allocations.allocations[0].allocation, 0.35); // No scaling down

    budget.max_portfolio_risk = 20.99; // Breached!
    AILLE::PortfolioConstraintResult result_breached = AILLE::apply_portfolio_constraints(proposed, rules, sectors, correlations, budget);
    ASSERT_TRUE(result_breached.allocations.allocations[0].allocation < 0.35); // Scaled down!
}

TEST(TestLayer12TemporalConsistencyHardening) {
    // 1. Determinism
    AILLE::TemporalStates prev_states;
    prev_states.count = 1;
    prev_states.states[0].asset_id = AILLE::AssetId::BTC;
    prev_states.states[0].prev_allocation = 0.10;
    prev_states.states[0].prev_risk_score = 60.0;
    prev_states.states[0].prev_prev_allocation = 0.08;

    AILLE::TemporalStates curr_states1;
    curr_states1.count = 1;
    curr_states1.states[0].asset_id = AILLE::AssetId::BTC;
    curr_states1.states[0].prev_allocation = 0.12;
    curr_states1.states[0].prev_risk_score = 60.0;

    AILLE::TemporalStates curr_states2 = curr_states1;

    AILLE::TemporalPortfolioState prev_portfolio{};
    AILLE::TemporalPortfolioState curr_portfolio1{};
    AILLE::TemporalPortfolioState curr_portfolio2{};
    AILLE::TemporalResiduals residuals1{};
    AILLE::TemporalResiduals residuals2{};
    AILLE::TemporalTraceSteps trace1{};
    AILLE::TemporalTraceSteps trace2{};

    AILLE::enforce_temporal_consistency(prev_states, curr_states1, prev_portfolio, curr_portfolio1, residuals1, trace1, 0.05);
    AILLE::enforce_temporal_consistency(prev_states, curr_states2, prev_portfolio, curr_portfolio2, residuals2, trace2, 0.05);

    ASSERT_FLOAT_EQ(curr_states1.states[0].prev_allocation, curr_states2.states[0].prev_allocation);
    ASSERT_FLOAT_EQ(curr_portfolio1.residual_sum, curr_portfolio2.residual_sum);
    ASSERT_EQ(trace1.count, trace2.count);

    // 2. Boundary Condition (Drift exactly at max_drift_threshold)
    // prev_allocation is 0.10. max_drift is 0.05. Target is 0.15. Drift is 0.05. Exactly meets threshold!
    AILLE::TemporalStates curr_states_met;
    curr_states_met.count = 1;
    curr_states_met.states[0].asset_id = AILLE::AssetId::BTC;
    curr_states_met.states[0].prev_allocation = 0.15;
    curr_states_met.states[0].prev_risk_score = 60.0;

    AILLE::TemporalPortfolioState curr_portfolio_met{};
    AILLE::TemporalResiduals residuals_met{};
    AILLE::TemporalTraceSteps trace_met{};

    AILLE::enforce_temporal_consistency(prev_states, curr_states_met, prev_portfolio, curr_portfolio_met, residuals_met, trace_met, 0.05);
    ASSERT_FLOAT_EQ(curr_states_met.states[0].prev_allocation, 0.15); // NOT clamped because it's exactly equal
    ASSERT_EQ(trace_met.steps[0].action_taken, static_cast<uint8_t>(AILLE::TemporalAction::NO_CHANGE));

    // Proposed target is 0.1501 -> Drift is 0.0501 > 0.05. Clamped!
    AILLE::TemporalStates curr_states_clamped;
    curr_states_clamped.count = 1;
    curr_states_clamped.states[0].asset_id = AILLE::AssetId::BTC;
    curr_states_clamped.states[0].prev_allocation = 0.1501;
    curr_states_clamped.states[0].prev_risk_score = 60.0;

    AILLE::TemporalPortfolioState curr_portfolio_clamped{};
    AILLE::TemporalResiduals residuals_clamped{};
    AILLE::TemporalTraceSteps trace_clamped{};

    AILLE::enforce_temporal_consistency(prev_states, curr_states_clamped, prev_portfolio, curr_portfolio_clamped, residuals_clamped, trace_clamped, 0.05);
    ASSERT_FLOAT_EQ(curr_states_clamped.states[0].prev_allocation, 0.15); // Clamped back to 0.10 + 0.05
    ASSERT_EQ(trace_clamped.steps[0].action_taken, static_cast<uint8_t>(AILLE::TemporalAction::CLAMPED));
}

TEST(TestLayer13StressRegimeOverrideHardening) {
    // 1. Determinism
    AILLE::SafeBaselineContainer baselines;
    baselines.count = 1;
    baselines.baselines[0].asset_id = AILLE::AssetId::BTC;
    baselines.baselines[0].baseline_allocation = 0.20;
    baselines.baselines[0].flags = 1;

    AILLE::AssetAllocations prev_allocs;
    prev_allocs.count = 1;
    prev_allocs.allocations[0].asset_id = AILLE::AssetId::BTC;
    prev_allocs.allocations[0].allocation = 0.30;
    prev_allocs.allocations[0].risk_score = 60.0;

    AILLE::StressOverrideRules rules{};
    rules.volatility_threshold = 0.50;
    rules.drawdown_threshold = 0.10;
    rules.correlation_threshold = 0.80;
    rules.residual_threshold = 0.20;
    rules.crash_dampening_factor = 0.50;
    rules.fallback_lambda = 0.70;
    rules.mode = static_cast<uint8_t>(AILLE::StressMode::NORMAL);

    AILLE::AssetAllocations curr_allocs1;
    curr_allocs1.count = 1;
    curr_allocs1.allocations[0].asset_id = AILLE::AssetId::BTC;
    curr_allocs1.allocations[0].allocation = 0.40;
    curr_allocs1.allocations[0].risk_score = 60.0;

    AILLE::AssetAllocations curr_allocs2 = curr_allocs1;

    AILLE::StressPortfolioState state{};
    state.stress_level = static_cast<uint8_t>(AILLE::StressMode::STRESS);

    AILLE::StressTraceSteps trace1{};
    AILLE::StressTraceSteps trace2{};

    AILLE::apply_stress_regime_override(rules, state, prev_allocs, curr_allocs1, baselines, trace1, false);
    AILLE::apply_stress_regime_override(rules, state, prev_allocs, curr_allocs2, baselines, trace2, false);

    ASSERT_FLOAT_EQ(curr_allocs1.allocations[0].allocation, curr_allocs2.allocations[0].allocation);
    ASSERT_EQ(trace1.count, trace2.count);
    ASSERT_EQ(trace1.steps[0].flags, trace2.steps[0].flags);

    // 2. Failure Mode (normal_safety_failed forcing CRISIS mode)
    AILLE::AssetAllocations curr_allocs_normal_fail;
    curr_allocs_normal_fail.count = 1;
    curr_allocs_normal_fail.allocations[0].asset_id = AILLE::AssetId::BTC;
    curr_allocs_normal_fail.allocations[0].allocation = 0.40;
    curr_allocs_normal_fail.allocations[0].risk_score = 60.0;

    AILLE::StressPortfolioState state_normal{};
    state_normal.stress_level = static_cast<uint8_t>(AILLE::StressMode::NORMAL);

    AILLE::StressTraceSteps trace_normal_fail{};
    // When normal_safety_failed is true, it forces CRISIS fallback compression even if mode is NORMAL
    AILLE::apply_stress_regime_override(rules, state_normal, prev_allocs, curr_allocs_normal_fail, baselines, trace_normal_fail, true);

    // Not dampened since mode is NORMAL.
    // Compressed target: (1 - 0.70)*0.40 + 0.70*0.20 = 0.30 * 0.40 + 0.14 = 0.12 + 0.14 = 0.26
    ASSERT_FLOAT_EQ(curr_allocs_normal_fail.allocations[0].allocation, 0.26);
    ASSERT_TRUE((trace_normal_fail.steps[0].flags & (1 << 2)) != 0); // fallback_applied bit set
}

TEST(TestLayer15MembraneSizing) {
    ASSERT_EQ(sizeof(AILLE::MembraneState), 64ULL);
    ASSERT_EQ(sizeof(AILLE::MembraneMetrics), 64ULL);
    ASSERT_EQ(sizeof(AILLE::ComputeEnvelopeState), 64ULL);
    ASSERT_EQ(sizeof(AILLE::MembraneTraceStep), 64ULL);
}

TEST(TestLayer16AnomalySizing) {
    ASSERT_EQ(sizeof(AILLE::AnomalyState), 64ULL);
    ASSERT_EQ(sizeof(AILLE::AnomalyAdvisory), 64ULL);
    ASSERT_EQ(sizeof(AILLE::AnomalyObservabilityMetrics), 64ULL);
    ASSERT_EQ(sizeof(AILLE::AnomalyTraceStep), 64ULL);
    ASSERT_EQ(sizeof(AILLE::AnomalyConfig), 64ULL);
}

TEST(TestLayer16AnomalyEvaluation) {
    AILLE::AnomalyState state{};
    state.ewma_volatility = 0.035f;
    state.baseline_volatility = 0.010f; // 3.5x expansion
    state.bid_size = 100.0f;
    state.ask_size = 100.0f;
    state.baseline_depth = 1000.0f; // 80% thinning
    state.rolling_correlation = 0.10f;
    state.expected_correlation = 0.90f; // 0.80 drop
    state.vol_debounce_count = 5;
    state.liq_debounce_count = 5;
    state.corr_debounce_count = 5;

    AILLE::AnomalyConfig config{};

    AILLE::AnomalyAdvisory adv = AILLE::evaluate_anomaly_advisory(state, config);

    ASSERT_EQ(adv.advisory_active, 1);
    ASSERT_EQ(adv.volatility_anomaly, 1);
    ASSERT_EQ(adv.liquidity_anomaly, 1);
    ASSERT_EQ(adv.correlation_break, 1);
    ASSERT_TRUE(adv.anomaly_severity > 50.0f);
    ASSERT_FLOAT_EQ(adv.volatility_expansion_ratio, 3.5f);
    ASSERT_FLOAT_EQ(adv.depth_thinning_pct, 0.80f);
}

TEST(TestLayer16AnomalyHardening) {
    AILLE::AnomalyState state{};
    state.last_price = NAN;
    state.ewma_volatility = 0.05f;
    state.baseline_volatility = 0.01f;

    AILLE::AnomalyAdvisory adv = AILLE::evaluate_anomaly_advisory(state);
    ASSERT_EQ(adv.advisory_active, 0);
    ASSERT_FLOAT_EQ(adv.volatility_expansion_ratio, 1.0f);
}

TEST(TestChartIntelligenceStructSizing) {
    ASSERT_EQ(sizeof(AILLE::BaselineState), 64ULL);
    ASSERT_EQ(sizeof(AILLE::ChartConditionPayload), 64ULL);
    ASSERT_EQ(sizeof(AILLE::PatternEnvironmentState), 64ULL);
    ASSERT_EQ(sizeof(AILLE::PatternConditionPayload), 64ULL);
    ASSERT_EQ(sizeof(AILLE::StressRegimePayload), 32ULL);
    ASSERT_EQ(alignof(AILLE::StressRegimePayload), 32ULL);
}

TEST(TestChartIntelligenceIndicatorsAndSerialization) {
    AILLE::AnomalyState anomaly{};
    anomaly.ewma_volatility = 0.02f;
    anomaly.baseline_volatility = 0.01f;
    anomaly.bid_size = 50.0f;
    anomaly.ask_size = 50.0f;
    anomaly.baseline_depth = 200.0f;
    anomaly.rolling_correlation = 0.20f;
    anomaly.expected_correlation = 0.90f;

    AILLE::VolumeState volume{};
    volume.volume_anomaly_ratio = 2.5f;

    AILLE::BaselineState baseline{};
    baseline.vol_5m = 0.02f;
    baseline.vol_1h = 0.02f;
    baseline.vol_30d = 0.01f;
    baseline.liq_30d = 200.0f;
    baseline.vol_corr_30d = 0.90f;

    AILLE::ChartConditionPayload payloads[4];
    payloads[0] = AILLE::evaluate_volatility_expansion_bands(anomaly, volume, baseline, 100);
    payloads[1] = AILLE::evaluate_liquidity_displacement_zones(anomaly, volume, baseline, 100);
    payloads[2] = AILLE::evaluate_correlation_divergence_index(anomaly, volume, baseline, 100);
    payloads[3] = AILLE::evaluate_baseline_strength_meter(anomaly, volume, baseline, 100);

    ASSERT_EQ(payloads[0].condition_state, static_cast<std::uint8_t>(AILLE::ChartConditionState::Expansion));
    ASSERT_EQ(payloads[1].condition_state, static_cast<std::uint8_t>(AILLE::ChartConditionState::Displaced));
    ASSERT_EQ(payloads[2].condition_state, static_cast<std::uint8_t>(AILLE::ChartConditionState::Broken));

    char buf[512];
    std::size_t n = AILLE::serialize_chart_payload_json(payloads[0], buf, sizeof(buf));
    ASSERT_TRUE(n > 0);
    ASSERT_TRUE(std::string(buf).find("\"indicator\":\"VolatilityExpansionBands\"") != std::string::npos);

    AILLE::PatternConditionPayload pattern = AILLE::evaluate_pattern_diagnostics(payloads, 4, baseline, 100);
    std::size_t pn = AILLE::serialize_pattern_payload_json(pattern, buf, sizeof(buf));
    ASSERT_TRUE(pn > 0);
    ASSERT_TRUE(std::string(buf).find("\"pattern_hint\":") != std::string::npos);
}

TEST(TestV15StructuralStressIndicatorsAndRegimes) {
    AILLE::AnomalyState anomaly{};
    anomaly.ewma_volatility = 0.03f;
    anomaly.baseline_volatility = 0.01f;
    anomaly.bid_size = 20.0f;
    anomaly.ask_size = 20.0f;
    anomaly.baseline_depth = 200.0f;
    anomaly.rolling_correlation = -0.30f;
    anomaly.expected_correlation = 0.85f;

    AILLE::VolumeState volume{};
    volume.volume_anomaly_ratio = 4.0f;

    AILLE::BaselineState baseline{};
    baseline.vol_5m = 0.035f;
    baseline.vol_1h = 0.030f;
    baseline.vol_30d = 0.010f;
    baseline.liq_30d = 200.0f;
    baseline.vol_corr_30d = 0.85f;

    AILLE::RegimeModifier modifier = AILLE::compute_regime_modifier(anomaly, volume, baseline);
    ASSERT_EQ(modifier.volatility_regime, static_cast<std::uint8_t>(AILLE::VolatilityRegime::High));
    ASSERT_EQ(modifier.liquidity_regime, static_cast<std::uint8_t>(AILLE::LiquidityRegime::Thin));
    ASSERT_EQ(modifier.correlation_regime, static_cast<std::uint8_t>(AILLE::CorrelationRegime::Unstable));

    AILLE::ChartConditionPayload payloads[5];
    payloads[0] = AILLE::evaluate_volatility_instability(anomaly, volume, baseline, modifier, 100);
    payloads[1] = AILLE::evaluate_liquidity_erosion(anomaly, volume, baseline, modifier, 100);
    payloads[2] = AILLE::evaluate_correlation_breakdown(anomaly, volume, baseline, modifier, 100);
    payloads[3] = AILLE::evaluate_baseline_deterioration(anomaly, volume, baseline, modifier, 100);
    payloads[4] = AILLE::evaluate_structural_fatigue(payloads[0], payloads[1], payloads[3], modifier, 100);

    ASSERT_EQ(payloads[0].condition_state, static_cast<std::uint8_t>(AILLE::ChartConditionState::StateChaotic));
    ASSERT_EQ(payloads[1].condition_state, static_cast<std::uint8_t>(AILLE::ChartConditionState::StateDepleted));

    AILLE::StressRegimePayload stress = AILLE::evaluate_stress_regime_payload(payloads, 5, modifier, 100);
    ASSERT_TRUE(stress.stress_score > 50.0f);

    char buf[512];
    std::size_t sn = AILLE::serialize_stress_regime_payload_json(stress, buf, sizeof(buf));
    ASSERT_TRUE(sn > 0);
    ASSERT_TRUE(std::string(buf).find("\"volatility_regime\":\"High\"") != std::string::npos);

    AILLE::PatternConditionPayload pattern = AILLE::evaluate_pattern_diagnostics(payloads, 5, baseline, 100);
    ASSERT_EQ(pattern.pattern_group, static_cast<std::uint8_t>(AILLE::PatternHintGroup::StressGroup));

    AILLE::SharedRegimeRingBuffer ring_buffer;
    ring_buffer.push(0.05f, 8);
    ring_buffer.push(0.02f, 8);
    ASSERT_TRUE(ring_buffer.mean() > 0.0f);
}

TEST(TestV15RegimeHysteresisAndRingBufferAdaptivity) {
    AILLE::AnomalyState anomaly{};
    anomaly.ewma_volatility = 0.01f;
    anomaly.baseline_volatility = 0.01f;
    anomaly.bid_size = 100.0f;
    anomaly.ask_size = 100.0f;
    anomaly.baseline_depth = 200.0f;
    anomaly.rolling_correlation = 0.90f;
    anomaly.expected_correlation = 0.90f;

    AILLE::VolumeState volume{};
    AILLE::BaselineState baseline{};
    baseline.vol_30d = 0.01f;
    baseline.liq_30d = 200.0f;

    AILLE::RegimeModifier mod1 = AILLE::compute_regime_modifier(anomaly, volume, baseline, nullptr);
    ASSERT_EQ(mod1.volatility_regime, static_cast<std::uint8_t>(AILLE::VolatilityRegime::Medium));

    anomaly.ewma_volatility = 0.0182f;
    AILLE::RegimeModifier mod2 = AILLE::compute_regime_modifier(anomaly, volume, baseline, &mod1);
    ASSERT_EQ(mod2.volatility_regime, static_cast<std::uint8_t>(AILLE::VolatilityRegime::Medium));

    anomaly.ewma_volatility = 0.0190f;
    AILLE::RegimeModifier mod3 = AILLE::compute_regime_modifier(anomaly, volume, baseline, &mod2);
    ASSERT_EQ(mod3.volatility_regime, static_cast<std::uint8_t>(AILLE::VolatilityRegime::High));

    anomaly.ewma_volatility = 0.0175f;
    AILLE::RegimeModifier mod4 = AILLE::compute_regime_modifier(anomaly, volume, baseline, &mod3);
    ASSERT_EQ(mod4.volatility_regime, static_cast<std::uint8_t>(AILLE::VolatilityRegime::High));
}

TEST(TestUnifiedRuntimeOrchestrationAndEscalation) {
    ASSERT_EQ(sizeof(AILLE::UnifiedRuntimeState), 64ULL);
    ASSERT_EQ(sizeof(AILLE::UnifiedRuntimeMetrics), 64ULL);
    ASSERT_EQ(sizeof(AILLE::UnifiedRuntimeTraceStep), 64ULL);
    ASSERT_EQ(sizeof(AILLE::UnifiedRuntimeAdvisory), 64ULL);
    ASSERT_EQ(sizeof(AILLE::UnifiedRuntimeConfig), 64ULL);

    AILLE::UnifiedRuntimeState state;
    AILLE::UnifiedRuntimeMetrics metrics;
    AILLE::UnifiedRuntimeConfig config;
    AILLE::MetaGovernanceState meta_authorized{};
    meta_authorized.execution_ready = 1;
    meta_authorized.authorization_cycle_id = 1;

    // Nominal conditions
    AILLE::UnifiedRuntimeAdvisory adv_nominal = AILLE::evaluate_unified_runtime(
        state, metrics, nullptr, nullptr, nullptr, nullptr, &meta_authorized, config
    );
    ASSERT_EQ(adv_nominal.system_status, static_cast<std::uint8_t>(AILLE::UNIFIED_STATUS_NOMINAL));
    ASSERT_EQ(adv_nominal.execution_permitted, 1);
    ASSERT_EQ(adv_nominal.hft_freeze_active, 0);

    // Stream degraded test
    AILLE::WNFSAdvisory wnfs_degraded;
    wnfs_degraded.stream_degraded = 1;
    wnfs_degraded.trigger_stress_escalation = 1;
    meta_authorized.authorization_cycle_id = 2;

    AILLE::UnifiedRuntimeAdvisory adv_stream = AILLE::evaluate_unified_runtime(
        state, metrics, &wnfs_degraded, nullptr, nullptr, nullptr, &meta_authorized, config
    );
    ASSERT_EQ(adv_stream.system_status, static_cast<std::uint8_t>(AILLE::UNIFIED_STATUS_STRESS_OVERRIDE));
    ASSERT_EQ(adv_stream.hft_freeze_active, 1);
    ASSERT_FLOAT_EQ(adv_stream.recommended_execution_scale, 0.0f);

    // Meta-Governance lock test
    AILLE::MetaGovernanceState meta_locked;
    meta_locked.execution_ready = 0;

    AILLE::UnifiedRuntimeAdvisory adv_meta = AILLE::evaluate_unified_runtime(
        state, metrics, nullptr, nullptr, nullptr, nullptr, &meta_locked, config
    );
    ASSERT_EQ(adv_meta.system_status, static_cast<std::uint8_t>(AILLE::UNIFIED_STATUS_META_LOCKED));
    ASSERT_EQ(adv_meta.execution_permitted, 0);

    // Spire integration test
    AILLE::UnifiedRuntimeAdvisory spire_adv = aillee_spire::get_unified_runtime_advisory();
    ASSERT_EQ(spire_adv.system_status, static_cast<std::uint8_t>(AILLE::UNIFIED_STATUS_META_LOCKED));
    ASSERT_EQ(spire_adv.execution_permitted, 0);
}

TEST(TestUnifiedRuntimeSequenceViolationHardening) {
    AILLE::UnifiedRuntimeState state;
    AILLE::UnifiedRuntimeMetrics metrics;
    AILLE::UnifiedRuntimeConfig config;
    AILLE::MetaGovernanceState meta_authorized{};
    meta_authorized.execution_ready = 1;
    meta_authorized.authorization_cycle_id = 1;

    // Run cycle 1 and cycle 2 normally
    state.cycle_sequence_id = 0;
    (void)AILLE::evaluate_unified_runtime(state, metrics, nullptr, nullptr, nullptr, nullptr, &meta_authorized, config);
    meta_authorized.authorization_cycle_id = 2;
    (void)AILLE::evaluate_unified_runtime(state, metrics, nullptr, nullptr, nullptr, nullptr, &meta_authorized, config);

    // Force sequence violation: set cycle_sequence_id backwards to 0 (replayed)
    state.cycle_sequence_id = 0;
    meta_authorized.authorization_cycle_id = 3;
    AILLE::UnifiedRuntimeAdvisory adv = AILLE::evaluate_unified_runtime(
        state, metrics, nullptr, nullptr, nullptr, nullptr, &meta_authorized, config
    );

    ASSERT_EQ(adv.system_status, static_cast<std::uint8_t>(AILLE::UNIFIED_STATUS_META_LOCKED));
    ASSERT_EQ(adv.execution_permitted, 0);
    ASSERT_FLOAT_EQ(adv.recommended_execution_scale, 0.0f);
}

TEST(TestFSGatewayUnitValidation) {
    AILEE::FsGateway gateway(9009, "/ailee/finance/runtime");
    ASSERT_EQ(gateway.getPort(), 9009);
    ASSERT_TRUE(gateway.getPath() == "/ailee/finance/runtime");
    ASSERT_FALSE(gateway.isRunning());

    ASSERT_TRUE(gateway.startAsync());
    ASSERT_TRUE(gateway.isRunning());

    gateway.broadcastCycleFrames();

    gateway.stop();
    gateway.join();
    ASSERT_FALSE(gateway.isRunning());
}

TEST(TestFSGatewayResilienceAndDeskSchema) {
    AILEE::FsGateway gateway(9010, "/ailee/finance/runtime");
    ASSERT_TRUE(gateway.startAsync());
    ASSERT_TRUE(gateway.isRunning());

    for (int i = 0; i < 5; ++i) {
        gateway.broadcastCycleFrames();
    }

    gateway.stop();
    gateway.join();
    ASSERT_FALSE(gateway.isRunning());
}

TEST(TestUnifiedRuntimePriorLayerBypassPrevention) {
    AILLE::UnifiedRuntimeState state;
    AILLE::UnifiedRuntimeMetrics metrics;
    AILLE::UnifiedRuntimeConfig config;

    AILLE::WNFSAdvisory wnfs_adv;
    wnfs_adv.trigger_stress_escalation = 1;

    AILLE::AnomalyAdvisory anomaly_adv;
    anomaly_adv.advisory_active = 1;
    anomaly_adv.anomaly_severity = 90.0f; // High anomaly

    AILLE::MetaGovernanceState meta_state;
    meta_state.execution_ready = 0;

    AILLE::UnifiedRuntimeAdvisory adv = AILLE::evaluate_unified_runtime(
        state, metrics, &wnfs_adv, &anomaly_adv, nullptr, nullptr, &meta_state, config
    );

    // Must be locked, fail-closed, zero scale, execution prohibited
    ASSERT_EQ(adv.execution_permitted, 0);
    ASSERT_FLOAT_EQ(adv.recommended_execution_scale, 0.0f);
    ASSERT_EQ(adv.hft_freeze_active, 1);
}

TEST(TestWNFSIngestionAndEscalation) {
    ASSERT_EQ(sizeof(AILLE::WNFSFrame), 64ULL);
    ASSERT_EQ(sizeof(AILLE::WNFSState), 64ULL);
    ASSERT_EQ(sizeof(AILLE::WNFSAdvisory), 64ULL);
    ASSERT_EQ(sizeof(AILLE::WNFSObservabilityMetrics), 64ULL);
    ASSERT_EQ(sizeof(AILLE::WNFSTraceStep), 64ULL);
    ASSERT_EQ(sizeof(AILLE::WNFSConfig), 64ULL);

    AILLE::WNFSChannel channel;
    AILLE::WNFSFrame f1;
    f1.sequence_id = 1;
    f1.symbol_id = 10;
    f1.wave_channel_id = 1;

    ASSERT_TRUE(channel.push_frame(f1));
    ASSERT_EQ(channel.size(), 1ULL);

    AILLE::WNFSFrame popped;
    ASSERT_TRUE(channel.pop_frame(popped));
    ASSERT_EQ(popped.sequence_id, 1ULL);
    ASSERT_EQ(channel.size(), 0ULL);

    AILLE::WNFSState state;
    AILLE::WNFSConfig config;
    AILLE::WNFSAdvisory adv = AILLE::evaluate_wnfs_advisory(f1, state, config);

    ASSERT_FLOAT_EQ(adv.ingestion_confidence, 1.0f);
    ASSERT_EQ(adv.stream_degraded, 0);

    // Multi-Clone Consensus Bitmask Risk-Off Test
    AILLE::WNFSState clone_state = state;
    clone_state.clone_status_mask = 0x02; // Clone 1 degraded
    clone_state.degraded_clone_count = 1;
    AILLE::WNFSAdvisory clone_adv = AILLE::evaluate_wnfs_advisory(f1, clone_state, config);
    ASSERT_FLOAT_EQ(clone_adv.ingestion_confidence, 0.0f);
    ASSERT_EQ(clone_adv.stream_degraded, 1);
    ASSERT_EQ(clone_adv.hft_freeze_required, 1);
    ASSERT_EQ(clone_adv.trigger_stress_escalation, 1);

    // Out of Order Tick Rejection Test
    AILLE::WNFSFrame ooo_frame;
    ooo_frame.sequence_id = 1; // Expected is 2
    AILLE::WNFSAdvisory ooo_adv = AILLE::evaluate_wnfs_advisory(ooo_frame, state, config);
    ASSERT_EQ(ooo_adv.stream_degraded, 1);
    ASSERT_FLOAT_EQ(ooo_adv.ingestion_confidence, 0.0f);

    // Sequence Gap Test
    AILLE::WNFSFrame gap_frame;
    gap_frame.sequence_id = 10;
    gap_frame.wave_channel_id = 1;

    AILLE::WNFSAdvisory gap_adv = AILLE::evaluate_wnfs_advisory(gap_frame, state, config);
    ASSERT_EQ(gap_adv.stream_degraded, 1);
    ASSERT_EQ(gap_adv.hft_freeze_required, 1);

    // Chart Indicator & Spire Observability Dispatch Test
    AILLE::ChartConditionPayload chart_payload = AILLE::evaluate_wnfs_stream_indicator(gap_adv, 100);
    ASSERT_EQ(chart_payload.indicator_type, static_cast<std::uint8_t>(AILLE::ChartIndicatorType::WaveNativeFinanceStream));
    ASSERT_EQ(chart_payload.condition_state, static_cast<std::uint8_t>(AILLE::ChartConditionState::StateChaotic));

    AILLE::WNFSObservabilityMetrics obs = aillee_spire::get_wnfs_observability();
    ASSERT_EQ(obs.channel_status, static_cast<std::uint8_t>(AILLE::WNFS_STATUS_HEALTHY));
}

TEST(TestChartIndicatorRegistryDispatch) {
    AILLE::ChartIndicatorRegistry registry;
    registry.register_indicator(0, AILLE::evaluate_volatility_expansion_bands, true);
    registry.register_indicator(1, AILLE::evaluate_liquidity_displacement_zones, true);

    AILLE::AnomalyState anomaly{};
    anomaly.ewma_volatility = 0.01f;
    anomaly.baseline_volatility = 0.01f;
    AILLE::VolumeState volume{};
    AILLE::BaselineState baseline{};

    AILLE::ChartConditionPayload outputs[4];
    std::size_t count = 0;
    registry.execute_active(anomaly, volume, baseline, outputs, 4, count);

    ASSERT_EQ(count, 2ULL);
}

TEST(TestAileeFinanceGovernorEvaluateSellValid) {
    ailee::AileeFinanceGovernor governor;
    ailee::RawSellSignals signals;
    signals.position_size = 1000.0;
    signals.volatility = 0.10;
    signals.trust_score = 0.90;
    signals.intent_flag = true;

    ailee::FeedDataCpp f1{"f1", 100.0, 0.95};
    ailee::FeedDataCpp f2{"f2", 100.1, 0.95};
    signals.feeds.push_back(f1);
    signals.feeds.push_back(f2);

    ailee::SellGovernanceDecisionCpp decision = governor.evaluateSell(signals);
    ASSERT_EQ(decision.level, 0);
    ASSERT_TRUE(decision.bullish_mode_active);
    // Python uses a double factor; the standalone API stores its factor as a
    // float. Require either documented representation and its exact cap.
    ASSERT_TRUE(decision.bullish_sell_ceiling_factor == 0.8 ||
                decision.bullish_sell_ceiling_factor == static_cast<double>(0.8f));
    ASSERT_FLOAT_EQ(decision.allowed_sell_amount, 1000.0 * decision.bullish_sell_ceiling_factor);
    ASSERT_TRUE(decision.trust_score >= 0.85);
    ASSERT_TRUE(decision.manipulation_score <= 0.20);
    ASSERT_TRUE(decision.consensus_score >= 0.80);
}

TEST(TestAileeFinanceGovernorEvaluateSellManipulated) {
    ailee::AileeFinanceGovernor governor;
    ailee::RawSellSignals signals;
    signals.position_size = 500.0;
    signals.volatility = 0.40;
    signals.trust_score = 0.80;
    signals.spoofed_bids = true;
    signals.bid_liquidity_drop = 0.60;
    signals.mev_detected = true;
    signals.spread_widening = 0.30;
    signals.intent_flag = true;

    ailee::SellGovernanceDecisionCpp decision = governor.evaluateSell(signals);
    ASSERT_TRUE(decision.manipulation_score > 0.60);
    ASSERT_TRUE(decision.level >= 2);
    ASSERT_TRUE(decision.allowed_sell_amount < 500.0);
}

TEST(TestAileeFinanceGovernorEvaluateSellInvalidIntent) {
    ailee::AileeFinanceGovernor governor;
    ailee::RawSellSignals signals;
    signals.position_size = 100.0;
    signals.intent_flag = false;
    signals.intent_reason = "Manual override cancel";

    ailee::SellGovernanceDecisionCpp decision = governor.evaluateSell(signals);
    ASSERT_EQ(decision.level, 3);
    ASSERT_FLOAT_EQ(decision.allowed_sell_amount, 10.0);
    ASSERT_TRUE(decision.reason.find("Manual override cancel") != std::string::npos || decision.reason.find("Invalid") != std::string::npos || decision.reason.find("invalid") != std::string::npos);
}

TEST(TestHFTBiasGatingLogic) {
    ailee::HFTBiasConfig cfg{};
    cfg.enabled = true;
    cfg.trust_threshold_bullish = 0.70f;
    cfg.manipulation_threshold = 0.30f;

    // Allowed
    ASSERT_TRUE(ailee::is_bullish_mode_allowed(0.80f, 0.10f, false, cfg));

    // Disabled
    cfg.enabled = false;
    ASSERT_FALSE(ailee::is_bullish_mode_allowed(0.80f, 0.10f, false, cfg));
    cfg.enabled = true;

    // Low trust
    ASSERT_FALSE(ailee::is_bullish_mode_allowed(0.65f, 0.10f, false, cfg));

    // High manipulation
    ASSERT_FALSE(ailee::is_bullish_mode_allowed(0.80f, 0.35f, false, cfg));

    // Drawdown near breach
    ASSERT_FALSE(ailee::is_bullish_mode_allowed(0.80f, 0.10f, true, cfg));
}

TEST(TestHFTBiasRejectsNonFiniteEvidenceAndConfiguration) {
    const float nonfinite[] = {
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity()
    };
    float ailee::HFTBiasConfig::* const fields[] = {
        &ailee::HFTBiasConfig::trust_threshold_bullish,
        &ailee::HFTBiasConfig::manipulation_threshold,
        &ailee::HFTBiasConfig::bullish_multiplier_price,
        &ailee::HFTBiasConfig::bullish_multiplier_volume,
        &ailee::HFTBiasConfig::bullish_execution_scale,
        &ailee::HFTBiasConfig::bullish_sell_ceiling_factor
    };
    for (float invalid : nonfinite) {
        ASSERT_FALSE(ailee::is_bullish_mode_allowed(invalid, 0.0f, false));
        ASSERT_FALSE(ailee::is_bullish_mode_allowed(0.9f, invalid, false));
        for (auto field : fields) {
            ailee::HFTBiasConfig config;
            config.*field = invalid;
            ASSERT_FALSE(ailee::is_bullish_mode_allowed(0.9f, 0.0f, false, config));
        }
    }
    ailee::HFTBiasConfig config;
    config.trust_threshold_bullish = -0.1f;
    ASSERT_FALSE(ailee::is_bullish_mode_allowed(0.9f, 0.0f, false, config));
    config.trust_threshold_bullish = 0.0f;
    config.manipulation_threshold = 0.0f;
    ASSERT_TRUE(ailee::is_bullish_mode_allowed(-0.0f, -0.0f, false, config));
    ASSERT_TRUE(ailee::is_bullish_mode_allowed(0.9f, -0.1f, false));
    ASSERT_TRUE(ailee::is_bullish_mode_allowed(std::numeric_limits<float>::max(),
                                             -std::numeric_limits<float>::max(), false));
}

TEST(TestAileeFinanceGovernorRejectsNonFiniteProvenance) {
    ailee::AileeFinanceGovernor governor;
    ailee::RawSellSignals signals;
    signals.position_size = 1000.0;
    signals.volatility = 0.1;
    signals.trust_score = 0.9;
    signals.feeds = {{"first", 100.0, 0.95}, {"second", 100.1, 0.95}};
    const double nonfinite[] = {
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity()
    };
    double ailee::RawSellSignals::* const fields[] = {
        &ailee::RawSellSignals::trust_score,
        &ailee::RawSellSignals::bid_liquidity_drop,
        &ailee::RawSellSignals::spread_widening
    };
    for (double invalid : nonfinite) {
        for (auto field : fields) {
            auto malformed = signals;
            malformed.*field = invalid;
            const auto decision = governor.evaluateSell(malformed);
            ASSERT_EQ(decision.level, 3);
            ASSERT_FALSE(decision.bullish_mode_active);
            ASSERT_TRUE(std::isfinite(decision.allowed_sell_amount));
            ASSERT_TRUE(decision.allowed_sell_amount >= 0.0 && decision.allowed_sell_amount <= 100.0);
            ASSERT_TRUE(std::isfinite(decision.trust_score));
            ASSERT_TRUE(std::isfinite(decision.manipulation_score));
        }
    }

    auto invalid_feeds = signals;
    for (auto& feed : invalid_feeds.feeds) {
        feed.price = std::numeric_limits<double>::quiet_NaN();
    }
    const auto invalid_consensus = governor.evaluateSell(invalid_feeds);
    ASSERT_EQ(invalid_consensus.level, 3);
    ASSERT_FLOAT_EQ(invalid_consensus.consensus_score, 0.0);

    signals.bid_liquidity_drop = -0.5;
    signals.spread_widening = -0.25;
    const auto valid_negative = governor.evaluateSell(signals);
    ASSERT_EQ(valid_negative.level, 0);
    ASSERT_TRUE(valid_negative.bullish_mode_active);
    ASSERT_FLOAT_EQ(valid_negative.manipulation_score, 0.0);
    ASSERT_FLOAT_EQ(valid_negative.allowed_sell_amount, 1000.0 * valid_negative.bullish_sell_ceiling_factor);

    // The legacy native invalid-intent response preserves finite raw trust;
    // the Python backend normalizes it. Both must retain the protective cap.
    signals.intent_flag = false;
    signals.intent_reason = "finite trust compatibility";
    for (double finite_trust : {-0.5, std::numeric_limits<double>::max()}) {
        signals.trust_score = finite_trust;
        const auto protective = governor.evaluateSell(signals);
        ASSERT_EQ(protective.level, 3);
        ASSERT_FLOAT_EQ(protective.allowed_sell_amount, 100.0);
        if (protective.reason == signals.intent_reason) {
            ASSERT_FALSE(protective.bullish_mode_active);
            ASSERT_TRUE(protective.trust_score == finite_trust);
        } else {
            ASSERT_FLOAT_EQ(protective.trust_score, finite_trust < 0.0 ? 0.0 : 1.0);
        }
    }
}

TEST(TestAileeFinanceGovernorFiniteConsensusIntermediates) {
    ailee::AileeFinanceGovernor governor;
    ailee::RawSellSignals signals;
    signals.position_size = 1000.0;
    signals.volatility = 0.1;
    signals.trust_score = 0.9;
    for (double price : {100.0, 1e308, std::numeric_limits<double>::max(),
                         std::numeric_limits<double>::denorm_min()}) {
        signals.feeds = {{"a", price, 0.95}, {"b", price, 0.95}};
        const auto decision = governor.evaluateSell(signals);
        ASSERT_FLOAT_EQ(decision.consensus_score, 0.95);
        ASSERT_EQ(decision.level, 0);
    }

    const double maximum = std::numeric_limits<double>::max();
    signals.feeds = {{"a", 100.0, maximum}, {"b", 100.0, maximum},
                     {"c", 100.0, -maximum}, {"d", 100.0, -maximum},
                     {"e", 100.0, 0.5}};
    ASSERT_FLOAT_EQ(governor.evaluateSell(signals).consensus_score, 0.0);
    std::swap(signals.feeds[1], signals.feeds[4]);
    ASSERT_FLOAT_EQ(governor.evaluateSell(signals).consensus_score, 0.0);

    signals.feeds = {{"a", 100.0, -0.25}, {"b", 100.0, 0.5}};
    ASSERT_FLOAT_EQ(governor.evaluateSell(signals).consensus_score, 0.0);
    signals.feeds = {{"a", 100.0, -0.0}, {"b", 100.0, 0.0}};
    ASSERT_FLOAT_EQ(governor.evaluateSell(signals).consensus_score, 0.0);

    // The native backend also accepts signed/zero prices; preserve its
    // established zero-relative-dispersion rule for non-positive means.
    signals.feeds = {{"a", -1.0, 0.5}, {"b", -2.0, 0.5}};
    const auto signed_prices = governor.evaluateSell(signals);
    if (signed_prices.reason.find("via C++ governor") != std::string::npos) {
        ASSERT_FLOAT_EQ(signed_prices.consensus_score, 0.5);
        signals.feeds = {{"a", -0.0, 0.5}, {"b", 0.0, 0.5}};
        ASSERT_FLOAT_EQ(governor.evaluateSell(signals).consensus_score, 0.5);
    }
}

TEST(TestHFTBiasPrePhysicsAndPostDeltaVScaling) {
    AILLE::VolumeState state{};
    state.current_volume = 20000.0f;
    state.avg_volume = 10000.0f;
    state.volume_anomaly_ratio = 2.0f;
    state.price_change = 0.008f;
    state.hft_p_input = 0.08f;
    state.hft_mass = 1.0f;
    state.enable_hft_calc = true;

    AILLE::SafetyState safety{};
    ailee::HFTBiasConfig cfg{};
    cfg.enabled = true;
    cfg.bullish_multiplier_price = 1.05f;
    cfg.bullish_multiplier_volume = 1.05f;
    cfg.bullish_execution_scale = 1.10f;

    AILLE::VolumeAdvisory res_bullish = AILLE::evaluate_volume_state(
        state, &safety, nullptr, true, 1.0f, &cfg, 0.85f, 0.0f, false
    );
    ASSERT_TRUE(res_bullish.hft_active);
    ASSERT_TRUE(res_bullish.hft_delta_v > 0.0f);

    // Disabled bias run
    ailee::HFTBiasConfig disabled_cfg = cfg;
    disabled_cfg.enabled = false;
    AILLE::VolumeAdvisory res_neutral = AILLE::evaluate_volume_state(
        state, &safety, nullptr, true, 1.0f, &disabled_cfg, 0.85f, 0.0f, false
    );

    ASSERT_TRUE(res_bullish.recommended_weight > res_neutral.recommended_weight);
}

TEST(TestHFTBiasSellCeilingAndLevel3Override) {
    ailee::AileeFinanceGovernor governor;

    // Valid Level 0 signal under bullish mode -> 1000.0 * 1.0 * 0.80 = 800.0
    ailee::RawSellSignals sig_level_0;
    sig_level_0.position_size = 1000.0;
    sig_level_0.volatility = 0.10;
    sig_level_0.trust_score = 0.90;
    sig_level_0.intent_flag = true;
    ailee::FeedDataCpp f1{"f1", 100.0, 0.95};
    ailee::FeedDataCpp f2{"f2", 100.1, 0.95};
    sig_level_0.feeds.push_back(f1);
    sig_level_0.feeds.push_back(f2);

    ailee::SellGovernanceDecisionCpp dec_level_0 = governor.evaluateSell(sig_level_0);
    ASSERT_EQ(dec_level_0.level, 0);
    ASSERT_TRUE(dec_level_0.bullish_mode_active);
    ASSERT_TRUE(dec_level_0.bullish_sell_ceiling_factor == 0.8 ||
                dec_level_0.bullish_sell_ceiling_factor == static_cast<double>(0.8f));
    ASSERT_FLOAT_EQ(dec_level_0.allowed_sell_amount, 1000.0 * dec_level_0.bullish_sell_ceiling_factor);

    // Level 3 protective mode -> 1000.0 * 0.10 = 100.0 (Protective mode overrides bullish reduction)
    ailee::RawSellSignals sig_level_3 = sig_level_0;
    sig_level_3.intent_flag = false;
    sig_level_3.intent_reason = "Protective override";

    ailee::SellGovernanceDecisionCpp dec_level_3 = governor.evaluateSell(sig_level_3);
    ASSERT_EQ(dec_level_3.level, 3);
    ASSERT_FLOAT_EQ(dec_level_3.allowed_sell_amount, 100.0);
}

TEST(TestLayer15MembraneWalkthrough) {
    AILLE::MembraneState state{};
    state.base_radius = 1.0f;

    // Activate some facets
    state.activations[0] = 0.5f; // DEPTH (Analytical)
    state.activations[1] = 0.5f; // PRECISION (Analytical)

    AILLE::ComputeEnvelopeState env{};
    env.api_latency = 0.1;
    env.rest_ws_load = 0.2;
    env.model_eval_cost = 0.1;
    env.runtime_stress = 0.0;

    AILLE::MembraneResult res = AILLE::evaluate_membrane_governance(state, env, 42);

    // Tension should be non-zero
    ASSERT_TRUE(res.metrics.tension > 0.0);
    // Asymmetry should be non-zero
    ASSERT_TRUE(res.metrics.asymmetry_index > 0.0);

    // Compute stress = 0.3 * 0.1 + 0.3 * 0.2 + 0.2 * 0.1 + 0.2 * 0.0 = 0.11
    // Clamp factor = 1.0 - 0.11 = 0.89
    ASSERT_FLOAT_EQ(res.metrics.compute_envelope_state, 0.89);
    ASSERT_FLOAT_EQ(res.envelope.clamp_exposure, 0.89);

    // Trace step should contain transition symbol and timestep
    ASSERT_EQ(res.trace.step_count, 1ULL);
    ASSERT_EQ(res.trace.steps[0].timestep, 42ULL);
    ASSERT_TRUE(std::strcmp(res.trace.steps[0].transition_symbol, "LDE:ANALYTICAL") == 0);
}

TEST(TestLayer14MetaGovernanceLockHardening) {
    // 1. Determinism
    AILLE::ReconciledResult decision{};
    decision.summary.total_residual = 0.02;

    AILLE::PortfolioConstraintResult constraints{};
    constraints.summary.remaining_violations = 0;
    constraints.summary.final_portfolio_risk = 20.0;
    constraints.summary.max_risk_budget = 25.0;

    AILLE::StressPortfolioState stress_state{};
    stress_state.stress_level = 0;
    AILLE::StressTraceSteps stress_trace{};

    AILLE::TemporalPortfolioState temporal_state{};
    temporal_state.residual_sum = 0.04;

    AILLE::MetaGovernanceTraceSteps trace1{};
    AILLE::MetaGovernanceTraceSteps trace2{};

    AILLE::MetaGovernanceState res1 = AILLE::apply_meta_governance_lock(decision, constraints, stress_state, stress_trace, temporal_state, trace1);
    AILLE::MetaGovernanceState res2 = AILLE::apply_meta_governance_lock(decision, constraints, stress_state, stress_trace, temporal_state, trace2);

    ASSERT_EQ(res1.execution_ready, res2.execution_ready);
    ASSERT_FLOAT_EQ(res1.final_portfolio_risk, res2.final_portfolio_risk);
    ASSERT_FLOAT_EQ(res1.final_residual_sum, res2.final_residual_sum);
    ASSERT_EQ(trace1.count, trace2.count);

    // 2. Failure Mode (Multiple issues simultaneously)
    decision.summary.total_residual = 0.06; // Conflict! (>0.05)
    constraints.summary.final_portfolio_risk = 26.0; // Violation! (>25.0)
    temporal_state.residual_sum = 0.12; // Inconsistent! (>0.10)

    AILLE::MetaGovernanceTraceSteps trace_multi{};
    AILLE::MetaGovernanceState res_multi = AILLE::apply_meta_governance_lock(decision, constraints, stress_state, stress_trace, temporal_state, trace_multi);

    ASSERT_EQ(res_multi.execution_ready, 0);
    // Should log GOVERNOR_CONFLICT, CONSTRAINT_VIOLATION, and TEMPORAL_INCONSISTENT
    ASSERT_EQ(trace_multi.count, 3ULL);
    ASSERT_EQ(trace_multi.steps[0].reason_code, static_cast<uint32_t>(AILLE::MetaGovernanceReason::GOVERNOR_CONFLICT));
    ASSERT_EQ(trace_multi.steps[1].reason_code, static_cast<uint32_t>(AILLE::MetaGovernanceReason::CONSTRAINT_VIOLATION));
    ASSERT_EQ(trace_multi.steps[2].reason_code, static_cast<uint32_t>(AILLE::MetaGovernanceReason::TEMPORAL_INCONSISTENT));
}

int main() {
    std::cout << "Starting Unit Tests..." << std::endl;

    RUN_TEST(TestFloatAssertionsRejectNonFinite);
    RUN_TEST(TestFloatAssertionsPreserveFiniteCompatibility);
    RUN_TEST(TestTradingAlertAdapterBuildsPassiveBuyAlert);
    RUN_TEST(TestTradingAlertAdapterRejectedDecisionIsHoldAlert);
    RUN_TEST(TestRobinhoodAlertAdapterRegistersWithoutExecutionProvider);
    RUN_TEST(TestBreakingNewsAlertAdapterEnrichesBuySellHoldAlerts);
    RUN_TEST(TestAlpacaExecutionPluginMockIntegration);
    RUN_TEST(TestBreakingNewsAlertAdapterRegistersAsOptionalAlertOnly);
    RUN_TEST(TestConfigurationDefaults);
    RUN_TEST(TestSafetyLayer);
    RUN_TEST(TestConsensusLayer);
    RUN_TEST(TestConsensusFailure);
    RUN_TEST(TestAuditLogger);
    RUN_TEST(TestAuditLoggerIntegrityFailure);
    RUN_TEST(TestInvalidInputs);
    RUN_TEST(TestNegativeConfidence);
    RUN_TEST(TestConfidenceAboveOne);
    RUN_TEST(TestMaxModelCountTruncation);
    RUN_TEST(TestRejectsStaleSignalsForHFT);
    RUN_TEST(TestRejectsDuplicateModelIdsForHFT);
    RUN_TEST(TestMaxPositionClampForHFT);
    RUN_TEST(TestFallbackBufferAccumulation);
    RUN_TEST(TestEmptySignals);
    RUN_TEST(TestPerformanceLayerPublishesAdvisoryIPCEnvelope);
    RUN_TEST(TestPerformanceLayerSIMDConsensusIsPassiveVectorSummary);
    RUN_TEST(TestHardwareKernelManifestNeverEmitsOrders);
    RUN_TEST(TestVersionConstant);
    RUN_TEST(TestSafetyInvariantsFailClosed);
    RUN_TEST(TestNoExecutionCapabilityAdded);
    RUN_TEST(TestHumanConfirmationBoundary);
    RUN_TEST(TestSafetyLayerFinalVeto);
    RUN_TEST(TestKillSwitchReducesRisk);
    RUN_TEST(TestFailClosedHardwareFault);
    RUN_TEST(TestIngestPacketView);
    RUN_TEST(TestIngestFIXParser);
    RUN_TEST(TestIngestNoExecutionCapability);
    RUN_TEST(TestIngestHumanConfirmationBoundary);
    RUN_TEST(TestIngestSafetyLayerFinalVeto);
    RUN_TEST(TestIngestKillSwitchReducesRisk);
    RUN_TEST(TestIngestFailClosedHardwareFault);
    RUN_TEST(TestHardwareKillSwitchAdvisoryOnly);
    RUN_TEST(TestHardwareKillSwitchLimits);
    RUN_TEST(TestEnclaveHashChain);
    RUN_TEST(TestEnclaveRemoteAttestation);

    RUN_TEST(TestObservabilityHealthStreamRingBuffer);
    RUN_TEST(TestObservabilityExportPlanePrometheus);
    RUN_TEST(TestObservabilityNoExecutionCapabilityAdded);
    RUN_TEST(TestObservabilityHumanConfirmationBoundary);
    RUN_TEST(TestObservabilitySafetyLayerFinalVeto);
    RUN_TEST(TestObservabilityKillSwitchReducesRisk);
    RUN_TEST(TestObservabilityFailClosedHardwareFault);
    RUN_TEST(V7_2_PipelineRunsWithoutCrash);
    RUN_TEST(V7_5_LanternRuns);
    RUN_TEST(TestLayer8ArbitrationSizing);
    RUN_TEST(TestLayer8ArbitrationDeterministicWalk);
    RUN_TEST(TestLayer9RoutingSizing);
    RUN_TEST(TestLayer9RoutingDeterministicWalk);
    RUN_TEST(TestLayer10GovernorReconciliationSizing);
    RUN_TEST(TestLayer10GovernorReconciliationWalkthrough);
    RUN_TEST(TestLayer10ComplianceHardBlock);
    RUN_TEST(TestLayer11PortfolioConstraintsSizing);
    RUN_TEST(TestLayer11PortfolioConstraintsDeterministicWalk);
    RUN_TEST(TestLayer12TemporalConsistencySizing);
    RUN_TEST(TestLayer12TemporalConsistencyWalkthrough);
    RUN_TEST(TestLayer13StressRegimeOverrideSizing);
    RUN_TEST(TestLayer13StressRegimeOverrideWalkthrough);
    RUN_TEST(TestLayer14MetaGovernanceLockSizing);
    RUN_TEST(TestLayer14MetaGovernanceLockWalkthrough);
    RUN_TEST(TestLayer8ArbitrationHardening);
    RUN_TEST(TestLayer10GovernorReconciliationHardening);
    RUN_TEST(TestLayer11PortfolioConstraintsHardening);
    RUN_TEST(TestLayer12TemporalConsistencyHardening);
    RUN_TEST(TestLayer13StressRegimeOverrideHardening);
    RUN_TEST(TestLayer14MetaGovernanceLockHardening);
    RUN_TEST(TestLayer15MembraneSizing);
    RUN_TEST(TestLayer15MembraneWalkthrough);
    RUN_TEST(TestLayer16AnomalySizing);
    RUN_TEST(TestLayer16AnomalyEvaluation);
    RUN_TEST(TestLayer16AnomalyHardening);
    RUN_TEST(TestChartIntelligenceStructSizing);
    RUN_TEST(TestChartIntelligenceIndicatorsAndSerialization);
    RUN_TEST(TestV15StructuralStressIndicatorsAndRegimes);
    RUN_TEST(TestV15RegimeHysteresisAndRingBufferAdaptivity);
    RUN_TEST(TestChartIndicatorRegistryDispatch);
    RUN_TEST(TestAileeFinanceGovernorEvaluateSellValid);
    RUN_TEST(TestAileeFinanceGovernorEvaluateSellManipulated);
    RUN_TEST(TestAileeFinanceGovernorEvaluateSellInvalidIntent);
    RUN_TEST(TestHFTBiasGatingLogic);
    RUN_TEST(TestHFTBiasRejectsNonFiniteEvidenceAndConfiguration);
    RUN_TEST(TestAileeFinanceGovernorRejectsNonFiniteProvenance);
    RUN_TEST(TestAileeFinanceGovernorFiniteConsensusIntermediates);
    RUN_TEST(TestHFTBiasPrePhysicsAndPostDeltaVScaling);
    RUN_TEST(TestHFTBiasSellCeilingAndLevel3Override);
    RUN_TEST(TestWNFSIngestionAndEscalation);
    RUN_TEST(TestUnifiedRuntimeOrchestrationAndEscalation);
    RUN_TEST(TestUnifiedRuntimeSequenceViolationHardening);
    RUN_TEST(TestUnifiedRuntimePriorLayerBypassPrevention);
    RUN_TEST(TestFSGatewayUnitValidation);
    RUN_TEST(TestFSGatewayResilienceAndDeskSchema);

    std::cout << "\nRunning BTC Module Tests...\n";

    if (sizeof(AILLE::BTCState) != 64) {
        std::cerr << "FAIL: BTCState is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::BTCAdvisory) != 64) {
        std::cerr << "FAIL: BTCAdvisory is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::BTCObservabilityMetrics) != 64) {
        std::cerr << "FAIL: BTCObservabilityMetrics is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::BTCState btc_state;
    btc_state.realized_vol = 0.05f;
    btc_state.drawdown = 0.10f;
    btc_state.trend_score = -0.2f;
    btc_state.smoothed_vol = 0.06f;

    AILLE::SafetyState safety;
    safety.hardware_fault = false;
    safety.kill_switch = false;

    AILLE::BTCAdvisory adv = AILLE::evaluate_btc_state(btc_state, &safety);

    if (adv.risk_score < 0.0f || adv.risk_score > 100.0f) {
        std::cerr << "FAIL: Risk score out of bounds.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    safety.kill_switch = true;
    AILLE::BTCAdvisory adv_ks = AILLE::evaluate_btc_state(btc_state, &safety);
    if (!adv_ks.risk_elevated || adv_ks.recommended_weight > 0.0f || adv_ks.growth_favorable) {
        std::cerr << "FAIL: BTC Module did not respect safety invariants.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::AILLEConfig config;
    AILLE::AILLEEngine engine(config);
    AILLE::BTCAdvisory engine_adv;
    engine.setSafetyState(&safety);
    engine.set_btc_state(&btc_state);
    engine.set_btc_advisory(&engine_adv);

    std::vector<AILLE::ModelSignal> signals = {
        AILLE::ModelSignal(1.5f, 0.9f, 1),
        AILLE::ModelSignal(1.6f, 0.85f, 2),
        AILLE::ModelSignal(1.4f, 0.95f, 3)
    };
    AILLE::Decision d = engine.makeDecision(signals.data(), signals.size());
    (void)d; // Suppress unused warning

    if (engine_adv.recommended_weight != 0.0f) {
        std::cerr << "FAIL: Engine integration did not correctly update BTCAdvisory under kill switch.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    std::cout << "\nRunning ETH Module Tests...\n";

    if (sizeof(AILLE::ETHState) != 64) {
        std::cerr << "FAIL: ETHState is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::ETHAdvisory) != 64) {
        std::cerr << "FAIL: ETHAdvisory is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::ETHObservabilityMetrics) != 64) {
        std::cerr << "FAIL: ETHObservabilityMetrics is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::ETHState eth_state;
    eth_state.realized_vol = 0.06f;
    eth_state.drawdown = 0.12f;
    eth_state.trend_score = -0.1f;
    eth_state.smoothed_vol = 0.07f;

    safety.hardware_fault = false;
    safety.kill_switch = false;

    AILLE::ETHAdvisory eth_adv = AILLE::evaluate_eth_state(eth_state, &safety);

    if (eth_adv.risk_score < 0.0f || eth_adv.risk_score > 100.0f) {
        std::cerr << "FAIL: ETH Risk score out of bounds.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    safety.kill_switch = true;
    AILLE::ETHAdvisory eth_adv_ks = AILLE::evaluate_eth_state(eth_state, &safety);
    if (!eth_adv_ks.risk_elevated || eth_adv_ks.recommended_weight > 0.0f || eth_adv_ks.growth_favorable) {
        std::cerr << "FAIL: ETH Module did not respect safety invariants.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::ETHAdvisory engine_eth_adv;
    engine.set_eth_state(&eth_state);
    engine.set_eth_advisory(&engine_eth_adv);

    AILLE::Decision eth_d = engine.makeDecision(signals.data(), signals.size());
    (void)eth_d; // Suppress unused warning

    if (engine_eth_adv.recommended_weight != 0.0f) {
        std::cerr << "FAIL: Engine integration did not correctly update ETHAdvisory under kill switch.\n";
        tests_failed++;
    } else {
        tests_run++;
    }


    std::cout << "\nRunning OIL Module Tests...\n";

    if (sizeof(AILLE::OILState) != 64) {
        std::cerr << "FAIL: OILState is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::OILAdvisory) != 64) {
        std::cerr << "FAIL: OILAdvisory is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::OILObservabilityMetrics) != 64) {
        std::cerr << "FAIL: OILObservabilityMetrics is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::OILState oil_state;
    oil_state.realized_vol = 0.05f;
    oil_state.drawdown = 0.10f;
    oil_state.trend_score = -0.2f;
    oil_state.smoothed_vol = 0.06f;

    safety.hardware_fault = false;
    safety.kill_switch = false;

    AILLE::OILAdvisory oil_adv = AILLE::evaluate_oil_state(oil_state, &safety);

    if (oil_adv.risk_score < 0.0f || oil_adv.risk_score > 100.0f) {
        std::cerr << "FAIL: OIL Risk score out of bounds.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    safety.kill_switch = true;
    AILLE::OILAdvisory oil_adv_ks = AILLE::evaluate_oil_state(oil_state, &safety);
    if (!oil_adv_ks.risk_elevated || oil_adv_ks.recommended_weight > 0.0f || oil_adv_ks.growth_favorable) {
        std::cerr << "FAIL: OIL Module did not respect safety invariants.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::OILAdvisory engine_oil_adv;
    engine.set_oil_state(&oil_state);
    engine.set_oil_advisory(&engine_oil_adv);

    AILLE::Decision oil_d = engine.makeDecision(signals.data(), signals.size());
    (void)oil_d; // Suppress unused warning

    if (engine_oil_adv.recommended_weight != 0.0f) {
        std::cerr << "FAIL: Engine integration did not correctly update OILAdvisory under kill switch.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    std::cout << "\nRunning GOLD Module Tests...\n";

    if (sizeof(AILLE::GOLDState) != 64) {
        std::cerr << "FAIL: GOLDState is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::GOLDAdvisory) != 64) {
        std::cerr << "FAIL: GOLDAdvisory is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::GOLDObservabilityMetrics) != 64) {
        std::cerr << "FAIL: GOLDObservabilityMetrics is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::GOLDState gold_state;
    gold_state.realized_vol = 0.05f;
    gold_state.drawdown = 0.10f;
    gold_state.trend_score = -0.2f;
    gold_state.smoothed_vol = 0.06f;

    safety.hardware_fault = false;
    safety.kill_switch = false;

    AILLE::GOLDAdvisory gold_adv = AILLE::evaluate_gold_state(gold_state, &safety);

    if (gold_adv.risk_score < 0.0f || gold_adv.risk_score > 100.0f) {
        std::cerr << "FAIL: GOLD Risk score out of bounds.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    safety.kill_switch = true;
    AILLE::GOLDAdvisory gold_adv_ks = AILLE::evaluate_gold_state(gold_state, &safety);
    if (!gold_adv_ks.risk_elevated || gold_adv_ks.recommended_weight > 0.0f || gold_adv_ks.growth_favorable) {
        std::cerr << "FAIL: GOLD Module did not respect safety invariants.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::GOLDAdvisory engine_gold_adv;
    engine.set_gold_state(&gold_state);
    engine.set_gold_advisory(&engine_gold_adv);

    AILLE::Decision gold_d = engine.makeDecision(signals.data(), signals.size());
    (void)gold_d; // Suppress unused warning

    if (engine_gold_adv.recommended_weight != 0.0f) {
        std::cerr << "FAIL: Engine integration did not correctly update GOLDAdvisory under kill switch.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    std::cout << "\nRunning SILVER Module Tests...\n";

    if (sizeof(AILLE::SILVERState) != 64) {
        std::cerr << "FAIL: SILVERState is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::SILVERAdvisory) != 64) {
        std::cerr << "FAIL: SILVERAdvisory is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::SILVERObservabilityMetrics) != 64) {
        std::cerr << "FAIL: SILVERObservabilityMetrics is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::SILVERState silver_state;
    silver_state.realized_vol = 0.05f;
    silver_state.drawdown = 0.10f;
    silver_state.trend_score = -0.2f;
    silver_state.smoothed_vol = 0.06f;

    safety.hardware_fault = false;
    safety.kill_switch = false;

    AILLE::SILVERAdvisory silver_adv = AILLE::evaluate_silver_state(silver_state, &safety);

    if (silver_adv.risk_score < 0.0f || silver_adv.risk_score > 100.0f) {
        std::cerr << "FAIL: SILVER Risk score out of bounds.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    safety.kill_switch = true;
    AILLE::SILVERAdvisory silver_adv_ks = AILLE::evaluate_silver_state(silver_state, &safety);
    if (!silver_adv_ks.risk_elevated || silver_adv_ks.recommended_weight > 0.0f || silver_adv_ks.growth_favorable) {
        std::cerr << "FAIL: SILVER Module did not respect safety invariants.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::SILVERAdvisory engine_silver_adv;
    engine.set_silver_state(&silver_state);
    engine.set_silver_advisory(&engine_silver_adv);

    AILLE::Decision silver_d = engine.makeDecision(signals.data(), signals.size());
    (void)silver_d; // Suppress unused warning

    if (engine_silver_adv.recommended_weight != 0.0f) {
        std::cerr << "FAIL: Engine integration did not correctly update SILVERAdvisory under kill switch.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    std::cout << "\nRunning COPPER Module Tests...\n";

    if (sizeof(AILLE::COPPERState) != 64) {
        std::cerr << "FAIL: COPPERState is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::COPPERAdvisory) != 64) {
        std::cerr << "FAIL: COPPERAdvisory is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::COPPERObservabilityMetrics) != 64) {
        std::cerr << "FAIL: COPPERObservabilityMetrics is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::COPPERState copper_state;
    copper_state.realized_vol = 0.05f;
    copper_state.drawdown = 0.10f;
    copper_state.trend_score = -0.2f;
    copper_state.smoothed_vol = 0.06f;

    safety.hardware_fault = false;
    safety.kill_switch = false;

    AILLE::COPPERAdvisory copper_adv = AILLE::evaluate_copper_state(copper_state, &safety);

    if (copper_adv.risk_score < 0.0f || copper_adv.risk_score > 100.0f) {
        std::cerr << "FAIL: COPPER Risk score out of bounds.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    safety.kill_switch = true;
    AILLE::COPPERAdvisory copper_adv_ks = AILLE::evaluate_copper_state(copper_state, &safety);
    if (!copper_adv_ks.risk_elevated || copper_adv_ks.recommended_weight > 0.0f || copper_adv_ks.growth_favorable) {
        std::cerr << "FAIL: COPPER Module did not respect safety invariants.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::COPPERAdvisory engine_copper_adv;
    engine.set_copper_state(&copper_state);
    engine.set_copper_advisory(&engine_copper_adv);

    AILLE::Decision copper_d = engine.makeDecision(signals.data(), signals.size());
    (void)copper_d; // Suppress unused warning

    if (engine_copper_adv.recommended_weight != 0.0f) {
        std::cerr << "FAIL: Engine integration did not correctly update COPPERAdvisory under kill switch.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    std::cout << "\nRunning NATGAS Module Tests...\n";

    if (sizeof(AILLE::NATGASState) != 64) {
        std::cerr << "FAIL: NATGASState is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::NATGASAdvisory) != 64) {
        std::cerr << "FAIL: NATGASAdvisory is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::NATGASObservabilityMetrics) != 64) {
        std::cerr << "FAIL: NATGASObservabilityMetrics is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::NATGASState natgas_state;
    natgas_state.realized_vol = 0.05f;
    natgas_state.drawdown = 0.10f;
    natgas_state.trend_score = -0.2f;
    natgas_state.smoothed_vol = 0.06f;

    safety.hardware_fault = false;
    safety.kill_switch = false;

    AILLE::NATGASAdvisory natgas_adv = AILLE::evaluate_natgas_state(natgas_state, &safety);

    if (natgas_adv.risk_score < 0.0f || natgas_adv.risk_score > 100.0f) {
        std::cerr << "FAIL: NATGAS Risk score out of bounds.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    safety.kill_switch = true;
    AILLE::NATGASAdvisory natgas_adv_ks = AILLE::evaluate_natgas_state(natgas_state, &safety);
    if (!natgas_adv_ks.risk_elevated || natgas_adv_ks.recommended_weight > 0.0f || natgas_adv_ks.growth_favorable) {
        std::cerr << "FAIL: NATGAS Module did not respect safety invariants.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::NATGASAdvisory engine_natgas_adv;
    engine.set_natgas_state(&natgas_state);
    engine.set_natgas_advisory(&engine_natgas_adv);

    AILLE::Decision natgas_d = engine.makeDecision(signals.data(), signals.size());
    (void)natgas_d; // Suppress unused warning

    if (engine_natgas_adv.recommended_weight != 0.0f) {
        std::cerr << "FAIL: Engine integration did not correctly update NATGASAdvisory under kill switch.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    std::cout << "\nRunning PLATINUM Module Tests...\n";

    if (sizeof(AILLE::PLATINUMState) != 64) {
        std::cerr << "FAIL: PLATINUMState is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::PLATINUMAdvisory) != 64) {
        std::cerr << "FAIL: PLATINUMAdvisory is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::PLATINUMObservabilityMetrics) != 64) {
        std::cerr << "FAIL: PLATINUMObservabilityMetrics is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::PLATINUMState platinum_state;
    platinum_state.realized_vol = 0.05f;
    platinum_state.drawdown = 0.10f;
    platinum_state.trend_score = -0.2f;
    platinum_state.smoothed_vol = 0.06f;

    safety.hardware_fault = false;
    safety.kill_switch = false;

    AILLE::PLATINUMAdvisory platinum_adv = AILLE::evaluate_platinum_state(platinum_state, &safety);

    if (platinum_adv.risk_score < 0.0f || platinum_adv.risk_score > 100.0f) {
        std::cerr << "FAIL: PLATINUM Risk score out of bounds.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    safety.kill_switch = true;
    AILLE::PLATINUMAdvisory platinum_adv_ks = AILLE::evaluate_platinum_state(platinum_state, &safety);
    if (!platinum_adv_ks.risk_elevated || platinum_adv_ks.recommended_weight > 0.0f || platinum_adv_ks.growth_favorable) {
        std::cerr << "FAIL: PLATINUM Module did not respect safety invariants.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::PLATINUMAdvisory engine_platinum_adv;
    engine.set_platinum_state(&platinum_state);
    engine.set_platinum_advisory(&engine_platinum_adv);

    AILLE::Decision platinum_d = engine.makeDecision(signals.data(), signals.size());
    (void)platinum_d; // Suppress unused warning

    if (engine_platinum_adv.recommended_weight != 0.0f) {
        std::cerr << "FAIL: Engine integration did not correctly update PLATINUMAdvisory under kill switch.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    std::cout << "\nRunning MACRO Module Tests...\n";

    if (sizeof(AILLE::MacroSignalState) != 64) {
        std::cerr << "FAIL: MacroSignalState is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::MacroSignalAdvisory) != 64) {
        std::cerr << "FAIL: MacroSignalAdvisory is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::MacroSignalObservabilityMetrics) != 64) {
        std::cerr << "FAIL: MacroSignalObservabilityMetrics is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::MacroSignalState macro_state;
    macro_state.usd_strength = 0.8f;
    macro_state.commodity_pressure = 0.5f;
    macro_state.crypto_sentiment = 0.3f;
    macro_state.macro_volatility = 0.6f;
    macro_state.risk_on_score = 0.2f;
    macro_state.inflation_pressure = 0.7f;
    macro_state.recession_pressure = 0.6f;
    macro_state.btc_correlation[0] = 0.6f;
    macro_state.btc_correlation[1] = 0.4f;
    macro_state.eth_correlation[0] = 0.55f;
    macro_state.eth_correlation[1] = 0.45f;
    macro_state.com_correlation[0] = 0.3f;
    macro_state.com_correlation[1] = 0.3f;
    macro_state.historical_base = 0.5f;

    safety.hardware_fault = false;
    safety.kill_switch = false;

    AILLE::MacroSignalAdvisory macro_adv = AILLE::evaluate_macro_advisory(macro_state, &safety);

    if (macro_adv.macro_risk_score < 0.0f || macro_adv.macro_risk_score > 100.0f) {
        std::cerr << "FAIL: MACRO Risk score out of bounds.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    safety.kill_switch = true;
    AILLE::MacroSignalAdvisory macro_adv_ks = AILLE::evaluate_macro_advisory(macro_state, &safety);
    if (!macro_adv_ks.risk_elevated || macro_adv_ks.recommended_macro_weight > 0.0f || macro_adv_ks.growth_favorable) {
        std::cerr << "FAIL: MACRO Module did not respect safety invariants.\n";
        tests_failed++;
    } else {
        tests_run++;
    }
    safety.kill_switch = false; // reset

    AILLE::MacroSignalAdvisory engine_macro_adv;
    engine.set_macro_state(&macro_state);
    engine.set_macro_advisory(&engine_macro_adv);

    AILLE::BTCAdvisory engine_btc_adv_for_macro;
    engine_btc_adv_for_macro.recommended_weight = 1.0f; // starting weight
    engine.set_btc_advisory(&engine_btc_adv_for_macro);

    AILLE::Decision macro_d = engine.makeDecision(signals.data(), signals.size());
    (void)macro_d;

    // Inside makeDecision, BTC weight is evaluated (which sets it based on BTC state) and then macro factor is applied.
    // If macro_advisory is correctly set and evaluated, macro_factor will multiply the BTC recommended weight.
    if (engine_macro_adv.recommended_macro_weight < 0.0f || engine_macro_adv.recommended_macro_weight > 1.0f) {
        std::cerr << "FAIL: Engine integration did not correctly evaluate MacroSignalAdvisory.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    std::cout << "\nRunning FOREX-USD Module Tests...\n";

    if (sizeof(AILLE::ForexUSDState) != 64) {
        std::cerr << "FAIL: ForexUSDState is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::ForexUSDAdvisory) != 64) {
        std::cerr << "FAIL: ForexUSDAdvisory is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::ForexUSDObservabilityMetrics) != 64) {
        std::cerr << "FAIL: ForexUSDObservabilityMetrics is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::ForexUSDState forex_usd_state;
    forex_usd_state.usd_index = 104.5f;
    forex_usd_state.realized_vol = 0.05f;
    forex_usd_state.drawdown = 0.10f;
    forex_usd_state.trend_score = -0.2f;
    forex_usd_state.smoothed_vol = 0.06f;

    safety.hardware_fault = false;
    safety.kill_switch = false;

    AILLE::ForexUSDAdvisory forex_usd_adv = AILLE::evaluate_forex_usd_state(forex_usd_state, &safety);

    if (forex_usd_adv.risk_score < 0.0f || forex_usd_adv.risk_score > 100.0f) {
        std::cerr << "FAIL: FOREX-USD Risk score out of bounds.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    safety.kill_switch = true;
    AILLE::ForexUSDAdvisory forex_usd_adv_ks = AILLE::evaluate_forex_usd_state(forex_usd_state, &safety);
    if (!forex_usd_adv_ks.risk_elevated || forex_usd_adv_ks.recommended_weight > 0.0f || forex_usd_adv_ks.growth_favorable) {
        std::cerr << "FAIL: FOREX-USD Module did not respect safety invariants.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::ForexUSDAdvisory engine_forex_usd_adv;
    engine.set_forex_usd_state(&forex_usd_state);
    engine.set_forex_usd_advisory(&engine_forex_usd_adv);

    AILLE::Decision forex_usd_d = engine.makeDecision(signals.data(), signals.size());
    (void)forex_usd_d; // Suppress unused warning

    if (engine_forex_usd_adv.recommended_weight != 0.0f) {
        std::cerr << "FAIL: Engine integration did not correctly update ForexUSDAdvisory under kill switch.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    std::cout << "\nRunning INTRADAY VOLUME ADVISORY MODULE Tests...\n";

    if (sizeof(AILLE::VolumeState) != 64) {
        std::cerr << "FAIL: VolumeState is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::VolumeAdvisory) != 64) {
        std::cerr << "FAIL: VolumeAdvisory is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::VolumeObservabilityMetrics) != 64) {
        std::cerr << "FAIL: VolumeObservabilityMetrics is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::VolumeState vol_state;
    vol_state.current_volume = 1500000.0f;
    vol_state.avg_volume = 1000000.0f;
    vol_state.volume_anomaly_ratio = 1.5f;
    vol_state.price_change = 0.005f;
    vol_state.vwap_deviation = 0.002f;

    safety.hardware_fault = false;
    safety.kill_switch = false;

    AILLE::VolumeAdvisory vol_adv = AILLE::evaluate_volume_state(vol_state, &safety);

    if (vol_adv.risk_score < 0.0f || vol_adv.risk_score > 100.0f) {
        std::cerr << "FAIL: Volume risk score out of bounds.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (!vol_adv.growth_favorable || vol_adv.risk_elevated) {
        std::cerr << "FAIL: Volume advisory did not identify favorable growth trend.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    safety.kill_switch = true;
    AILLE::VolumeAdvisory vol_adv_ks = AILLE::evaluate_volume_state(vol_state, &safety);
    if (!vol_adv_ks.risk_elevated || vol_adv_ks.recommended_weight > 0.0f || vol_adv_ks.growth_favorable) {
        std::cerr << "FAIL: Volume Advisory Module did not respect safety invariants.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    // Reset safety
    safety.kill_switch = false;

    // AILEE MATH HFT Delta-V Unit Tests
    {
        AILLE::Math::HFTSampleTick ticks[2];
        ticks[0].p_input = 0.05f;
        ticks[0].w = 0.2f;
        ticks[0].v = 1.5f;
        ticks[0].M = 1.0f;
        ticks[0].dt = 0.001f;

        ticks[1].p_input = 0.10f;
        ticks[1].w = 0.1f;
        ticks[1].v = 2.0f;
        ticks[1].M = 1e-12f; // Positive mass below the legacy floor; zero mass is rejected separately.
        ticks[1].dt = 0.001f;

        float delta_v = AILLE::Math::calculate_hft_delta_v(1.0f, 0.95f, 0.1f, 0.0f, ticks, 2);
        if (delta_v <= 0.0f) {
            std::cerr << "FAIL: calculate_hft_delta_v returned non-positive value for positive impulse.\n";
            tests_failed++;
        } else {
            tests_run++;
        }

        // Test zero efficiency returns zero
        float zero_eff_v = AILLE::Math::calculate_hft_delta_v(1.0f, 0.0f, 0.1f, 0.0f, ticks, 2);
        if (zero_eff_v != 0.0f) {
            std::cerr << "FAIL: calculate_hft_delta_v did not return 0 for 0 efficiency.\n";
            tests_failed++;
        } else {
            tests_run++;
        }

        // Test null/empty ticks returns zero
        float empty_v = AILLE::Math::calculate_hft_delta_v(1.0f, 0.95f, 0.1f, 0.0f, nullptr, 0);
        if (empty_v != 0.0f) {
            std::cerr << "FAIL: calculate_hft_delta_v did not return 0 for empty ticks.\n";
            tests_failed++;
        } else {
            tests_run++;
        }

        // Test HFT integration in VolumeState / VolumeAdvisory
        AILLE::VolumeState hft_state;
        hft_state.current_volume = 20000.0f;
        hft_state.avg_volume = 10000.0f;
        hft_state.volume_anomaly_ratio = 2.0f;
        hft_state.price_change = 0.008f;
        hft_state.hft_p_input = 0.08f;
        hft_state.hft_mass = 1.0f;
        hft_state.enable_hft_calc = true;

        AILLE::VolumeAdvisory hft_adv = AILLE::evaluate_volume_state(hft_state, &safety);
        if (!hft_adv.hft_active || hft_adv.hft_delta_v <= 0.0f) {
            std::cerr << "FAIL: evaluate_volume_state did not calculate positive hft_delta_v when enable_hft_calc=true.\n";
            tests_failed++;
        } else {
            tests_run++;
        }
    }

    AILLE::VolumeAdvisory engine_vol_adv;
    engine.set_volume_state(&vol_state);
    engine.set_volume_advisory(&engine_vol_adv);

    AILLE::Decision vol_decision = engine.makeDecision(signals.data(), signals.size());
    (void)vol_decision;

    if (engine_vol_adv.recommended_weight != vol_adv.recommended_weight) {
        std::cerr << "FAIL: Engine integration did not correctly evaluate and update VolumeAdvisory.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    // Volume Advisory Stabilization & Smoothing Tests
    AILLE::VolumeState vol_smooth_state;
    vol_smooth_state.current_volume = 1000000.0f;
    vol_smooth_state.avg_volume = 1000000.0f;
    vol_smooth_state.volume_anomaly_ratio = 1.0f;
    vol_smooth_state.prev_volume_anomaly_ratio = 5.0f; // High previous anomaly

    AILLE::VolumeAdvisory vol_smooth_adv = AILLE::evaluate_volume_state(vol_smooth_state, &safety);
    // Smoothed ratio = 0.2 * 1.0 + 0.8 * 5.0 = 4.2
    // vol_risk = 4.2 * 15.0 = 63.0
    if (vol_smooth_adv.risk_score < 60.0f) {
        std::cerr << "FAIL: Volume Advisory did not apply exponential smoothing correctly.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    // MSGAM / Market Stabilizer Coupling Test
    AILLE::MarketStabilizerAdvisory stab_coupling;
    stab_coupling.stabilization_factor = 0.5f;
    stab_coupling.risk_elevated = 1;
    stab_coupling.stabilization_risk_score = 80.0f;

    AILLE::VolumeAdvisory vol_stab_adv = AILLE::evaluate_volume_state(vol_state, &safety, &stab_coupling);
    if (vol_stab_adv.recommended_weight > 0.5f || !vol_stab_adv.risk_elevated) {
        std::cerr << "FAIL: Volume Advisory did not apply Market Stabilizer coupling correctly.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    // Temporal Step Clamping Test
    AILLE::VolumeState vol_clamp_state;
    vol_clamp_state.current_volume = 5000000.0f;
    vol_clamp_state.avg_volume = 1000000.0f;
    vol_clamp_state.volume_anomaly_ratio = 5.0f;
    vol_clamp_state.price_change = -0.02f;
    vol_clamp_state.prev_recommended_weight = 1.0f; // Start at 1.0, raw risk high (~100 -> weight 0.0)

    AILLE::VolumeAdvisory vol_clamp_adv = AILLE::evaluate_volume_state(vol_clamp_state, &safety);
    // Should be clamped to 1.0 - 0.15 = 0.85f
    if (std::abs(vol_clamp_adv.recommended_weight - 0.85f) > 1e-4f) {
        std::cerr << "FAIL: Volume Advisory did not enforce temporal step clamping correctly.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    // Volume Advisory Contrarian Oversold Tests
    AILLE::VolumeState vol_oversold_state;
    vol_oversold_state.current_volume = 3000000.0f;
    vol_oversold_state.avg_volume = 1000000.0f;
    vol_oversold_state.volume_anomaly_ratio = 3.0f;
    vol_oversold_state.price_change = -0.015f;
    vol_oversold_state.vwap_deviation = -0.010f;
    vol_oversold_state.is_index_etf = true;

    AILLE::VolumeAdvisory vol_contrarian_adv = AILLE::evaluate_volume_state(vol_oversold_state, &safety, nullptr, true, 1.0f);
    if (!vol_contrarian_adv.oversold_state || !vol_contrarian_adv.contrarian_buy_signal) {
        std::cerr << "FAIL: Volume Advisory did not trigger contrarian buy signal for index ETF.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    // Contrarian runtime override test
    vol_oversold_state.contrarian_override = -1; // Force disable
    AILLE::VolumeAdvisory vol_override_dis_adv = AILLE::evaluate_volume_state(vol_oversold_state, &safety, nullptr, true, 1.0f);
    if (!vol_override_dis_adv.oversold_state || vol_override_dis_adv.contrarian_buy_signal) {
        std::cerr << "FAIL: Volume Advisory did not respect contrarian force-disable override.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    std::cout << "\nRunning MARKET STABILIZER (MSGAM) Tests...\n";

    if (sizeof(AILLE::MarketStabilizerState) != 64) {
        std::cerr << "FAIL: MarketStabilizerState is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::MarketStabilizerAdvisory) != 64) {
        std::cerr << "FAIL: MarketStabilizerAdvisory is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (sizeof(AILLE::MarketStabilizerObservabilityMetrics) != 64) {
        std::cerr << "FAIL: MarketStabilizerObservabilityMetrics is not 64 bytes.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::MarketStabilizerState stab_state;
    stab_state.systemic_volatility = 0.1f;
    stab_state.bid_ask_spread_deviation = 0.1f;
    stab_state.order_book_depth_deficit = 0.1f;
    stab_state.consecutive_crash_count = 0.0f;
    stab_state.regime_stress_factor = 0.0f;

    safety.hardware_fault = false;
    safety.kill_switch = false;

    AILLE::MarketStabilizerAdvisory stab_adv = AILLE::evaluate_market_stabilizer_advisory(stab_state, &safety);

    if (stab_adv.stabilization_factor != 1.0f || stab_adv.governor_active != 0) {
        std::cerr << "FAIL: MarketStabilizer should be inactive under normal conditions.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    // High stress trigger
    stab_state.systemic_volatility = 0.9f;
    stab_state.bid_ask_spread_deviation = 0.9f;
    stab_state.order_book_depth_deficit = 0.9f;

    AILLE::MarketStabilizerAdvisory stab_adv_stress = AILLE::evaluate_market_stabilizer_advisory(stab_state, &safety);

    if (stab_adv_stress.stabilization_risk_score <= 75.0f || stab_adv_stress.stabilization_factor > 0.20f || stab_adv_stress.dynamic_clamp_limit > 0.25f) {
        std::cerr << "FAIL: MarketStabilizer did not trigger dynamic clamp or stabilization factor correctly.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    AILLE::MarketStabilizerAdvisory engine_stab_adv;
    engine.set_stabilizer_state(&stab_state);
    engine.set_stabilizer_advisory(&engine_stab_adv);

    AILLE::Decision stab_d = engine.makeDecision(signals.data(), signals.size());

    if (engine_stab_adv.stabilization_factor > 0.20f) {
        std::cerr << "FAIL: Engine integration did not correctly update MarketStabilizerAdvisory.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    if (std::abs(stab_d.final_value) > engine_stab_adv.dynamic_clamp_limit) {
        std::cerr << "FAIL: Engine did not dynamically clamp final decision under stress.\n";
        tests_failed++;
    } else {
        tests_run++;
    }

    // Reset for subsequent tests
    engine.set_stabilizer_state(nullptr);
    engine.set_stabilizer_advisory(nullptr);

    std::cout << "\nRunning V7.3 Pipeline Tests...\n";

    // Call evaluate_v7_3_pipeline, if it doesn't crash, the test passes
    try {
        AILLE::evaluate_v7_3_pipeline();
        tests_run++;
    } catch (...) {
        std::cerr << "FAIL: V7.3 Pipeline crashed.\n";
        tests_failed++;
    }

    std::cout << "\nRunning V7.4 Spire Interface Tests...\n";
    try {
        auto snap = aillee_spire::get_snapshot();

        if (snap.resonance_bell < 0.0) {
            std::cerr << "FAIL: Spire snapshot resonance_bell < 0.0\n";
            tests_failed++;
        } else {
            tests_run++;
        }

        if (snap.sync_tick < 0.0) {
            std::cerr << "FAIL: Spire snapshot sync_tick < 0.0\n";
            tests_failed++;
        } else {
            tests_run++;
        }

        if (snap.dampened_state < 0.0) {
            std::cerr << "FAIL: Spire snapshot dampened_state < 0.0\n";
            tests_failed++;
        } else {
            tests_run++;
        }

        if (aillee_spire::get_resonance_bell() < 0.0) {
            std::cerr << "FAIL: Spire get_resonance_bell < 0.0\n";
            tests_failed++;
        } else {
            tests_run++;
        }

        if (aillee_spire::get_sync_tick() < 0.0) {
            std::cerr << "FAIL: Spire get_sync_tick < 0.0\n";
            tests_failed++;
        } else {
            tests_run++;
        }

        if (aillee_spire::get_dampened_state() < 0.0) {
            std::cerr << "FAIL: Spire get_dampened_state < 0.0\n";
            tests_failed++;
        } else {
            tests_run++;
        }

    } catch (...) {
        std::cerr << "FAIL: V7.4 Spire Interface crashed.\n";
        tests_failed++;
    }

    std::cout << "\nRunning V7.5 Lantern Interface Tests...\n";
    try {
        auto lantern = aillee_spire::get_lantern();
        if (lantern.pulse < 0.0 || lantern.pulse > 1.0) {
            std::cerr << "FAIL: Lantern pulse out of bounds\n";
            tests_failed++;
        } else {
            tests_run++;
        }
    } catch (...) {
        std::cerr << "FAIL: V7.5 Lantern Interface crashed.\n";
        tests_failed++;
    }

    std::cout << "\nRunning V7.7 Weathering Tests...\n";
    try {
        auto report = aillee_weathering::evaluate();
        if (report.stress.resilience_score < 0.0 || report.stress.resilience_score > 1.0) {
            std::cerr << "FAIL: Weathering resilience_score out of bounds\n";
            tests_failed++;
        } else {
            tests_run++;
        }
    } catch (...) {
        std::cerr << "FAIL: V7.7 Weathering layer crashed.\n";
        tests_failed++;
    }

    std::cout << "\nRunning V7.6 Crown Walk Tests...\n";
    try {
        auto view = aillee_crown_walk::walk();
        if (view.foundational_stability < 0.0) {
            std::cerr << "FAIL: Crown Walk foundational_stability < 0.0\n";
            tests_failed++;
        } else {
            tests_run++;
        }

        if (view.resonance_bell < 0.0) {
            std::cerr << "FAIL: Crown Walk resonance_bell < 0.0\n";
            tests_failed++;
        } else {
            tests_run++;
        }

        if (view.lantern_pulse < 0.0) {
            std::cerr << "FAIL: Crown Walk lantern_pulse < 0.0\n";
            tests_failed++;
        } else {
            tests_run++;
        }
    } catch (...) {
        std::cerr << "FAIL: V7.6 Crown Walk crashed.\n";
        tests_failed++;
    }

    std::cout << "\nRunning V7.8 Pilgrimage Tests...\n";
    try {
        auto report = aillee_spire::get_pilgrimage();
        if (report.sync.resonance_alignment < 0.0) {
            std::cerr << "FAIL: Pilgrimage resonance_alignment < 0.0\n";
            tests_failed++;
        } else {
            tests_run++;
        }

        if (report.sync.sync_alignment < 0.0) {
            std::cerr << "FAIL: Pilgrimage sync_alignment < 0.0\n";
            tests_failed++;
        } else {
            tests_run++;
        }

        if (report.sync.dampening_alignment < 0.0) {
            std::cerr << "FAIL: Pilgrimage dampening_alignment < 0.0\n";
            tests_failed++;
        } else {
            tests_run++;
        }
    } catch (...) {
        std::cerr << "FAIL: V7.8 Pilgrimage crashed.\n";
        tests_failed++;
    }

    std::cout << "\nTests Run: " << tests_run << std::endl;
    std::cout << "Tests Failed: " << tests_failed << std::endl;

    return (tests_failed == 0) ? 0 : 1;
}
