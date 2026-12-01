/*
 * AILLE Metrics Extension – Minimal Integration Example
 *
 * Copyright (c) Don Michael Feeney Jr.
 * Licensed under the MIT License.
 *
 * Demonstrates how to observe AILLE decisions in real time
 * without modifying core decision logic.
 *
 * This example is intentionally simple and suitable for:
 * - trading engines
 * - simulation loops
 * - risk evaluation pipelines
 */

#include <iostream>
#include <vector>

#include "aille.hpp"
#include "extensions/aille_metrics.hpp"

int main() {
    // ------------------------------------------------------------------------
    // Initialize AILLE engine and metrics collector
    // ------------------------------------------------------------------------
    AILLE::AILLEEngine engine;
    AILLE::MetricsCollector metrics;

    // ------------------------------------------------------------------------
    // Simulated model signals (replace with real models)
    // ------------------------------------------------------------------------
    std::vector<AILLE::ModelSignal> signals;
    signals.emplace_back(0.04f, 0.85f, 0);  // Model 0
    signals.emplace_back(0.03f, 0.72f, 1);  // Model 1
    signals.emplace_back(0.02f, 0.68f, 2);  // Model 2

    // ------------------------------------------------------------------------
    // Run several decisions to populate metrics
    // ------------------------------------------------------------------------
    for (int i = 0; i < 10; ++i) {
        AILLE::Decision decision = engine.makeDecision(signals.data(), signals.size());

        // Observe decision (read-only)
        metrics.observeDecision(decision);

        // This demo has no governance binding and remains advisory-only.
        if (decision.status == AILLE::DECISION_VALID &&
            decision.execution_authorized == 1 && !decision.fallback_used) {
            std::cout << "[AUTHORIZED] Eligible for separate provider checks: "
                      << decision.final_value << "\n";
        } else if (decision.fallback_used) {
            std::cout << "[FALLBACK] No order: advisory only\n";
        } else {
            std::cout << "[SKIP] Decision unauthorized or rejected\n";
        }
    }

    // ------------------------------------------------------------------------
    // Retrieve and display metrics snapshot
    // ------------------------------------------------------------------------
    AILLE::MetricsSnapshot snapshot = metrics.getSnapshot();

    std::cout << "\n=== AILLE Metrics Snapshot ===\n";
    std::cout << AILLE::formatMetrics(snapshot) << "\n";

    // ------------------------------------------------------------------------
    // Example health check
    // ------------------------------------------------------------------------
    if (!metrics.isHealthy(0.10f)) {
        std::cout << "WARNING: Fallback rate exceeds threshold\n";
    } else {
        std::cout << "System health: OK\n";
    }

    return 0;
}
