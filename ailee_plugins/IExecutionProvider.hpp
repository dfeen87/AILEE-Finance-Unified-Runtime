/*
 * AILLE Plugin Interface — IExecutionProvider
 * AI-Load Integrity and Layered Evaluation
 *
 * Copyright (c) Don Michael Feeney Jr.
 * Licensed under the MIT License.
 *
 * Stable interface for execution plugins. Implementors consume validated
 * AILLE Decision objects and route them to an order management system,
 * paper-trading simulator, or downstream risk layer.
 *
 * Decision Routing pattern (implementors must follow):
 *   DECISION_VALID, authorized, and not fallback_used → eligible for submitOrder()
 *   DECISION_VALID without authorization          → advisory only; do not trade
 *   FALLBACK_ACTIVATED      → do not trade; fallback is not authorization
 *   REJECTED_LOW_CONFIDENCE → cancelOrder() / do not trade
 *   REJECTED_NO_CONSENSUS   → cancelOrder() / do not trade
 *
 * `decision.final_value` is a tanh-normalised direction, not a monetary
 * amount. Scaling to actual position size is the plugin's responsibility.
 *
 * Implementations must not modify the Decision object.
 */

#ifndef AILEE_PLUGINS_IEXECUTION_PROVIDER_HPP
#define AILEE_PLUGINS_IEXECUTION_PROVIDER_HPP

#include <string>
#include <cstdint>

#include "../aille.hpp"

namespace AILLE {
namespace Plugins {

// ============================================================================
// ORDER REQUEST VALUE OBJECT
// ============================================================================

/// Direction of the order submitted to the broker.
enum class OrderSide {
    BUY,
    SELL,
    FLAT  ///< Close / reduce position; no new directional trade
};

/// A fully-specified order ready for submission.
struct OrderRequest {
    std::string  symbol;        ///< Ticker to trade
    OrderSide    side{OrderSide::FLAT};          ///< BUY, SELL, or FLAT
    float        quantity{0.0f};      ///< Quantity in base units (shares, contracts, …)
    float        limit_price{0.0f};   ///< 0.0 = market order; > 0 = limit order
    std::string  client_ref;    ///< Caller-assigned idempotency key
    uint64_t     timestamp_ns{0};  ///< Time of order construction
};

// ============================================================================
// IEXECUTION PROVIDER INTERFACE
// ============================================================================

/// Stable interface for all execution plugins.
///
/// Implementations are responsible for:
///   1. Translating a Decision into an OrderRequest (scaling, side logic).
///   2. Submitting or cancelling the order via the broker API.
///   3. Returning a unique order identifier string, or empty string on error.
///
/// `submitOrder()` is a low-level transport boundary. It receives no Decision
/// and cannot verify governance authorization. Callers that invoke it directly
/// own authorization and provider-specific risk checks. Use `routeDecision()`
/// when the standard Decision authorization veto is required.
///
/// Thread safety: AILLE does not call execution providers concurrently on
/// the same instance. Implementors need not synchronise submitOrder /
/// cancelOrder internally unless they share state across instances.
class IExecutionProvider {
public:
    virtual ~IExecutionProvider() = default;

    /// Return the plugin's human-readable identifier (e.g. "alpaca", "ib").
    virtual std::string name() const = 0;

    /// Submit a fully specified low-level order request.
    ///
    /// This entry point has no Decision or governance token. Direct invocation
    /// is caller-managed execution, not governance-enforced Decision routing.
    ///
    /// @param request  Fully-specified order (see OrderRequest).
    /// @return         Broker-assigned order ID, or empty string on failure.
    virtual std::string submitOrder(const OrderRequest& request) = 0;

    /// Cancel a previously submitted order by its broker-assigned ID.
    ///
    /// @param order_id  The ID returned by a prior submitOrder() call.
    /// @return          true if the cancellation was accepted.
    virtual bool cancelOrder(const std::string& order_id) = 0;

    /// Convenience helper: route a Decision through the standard pattern.
    ///
    /// This default implementation checks status, authorization and numeric
    /// bounds before constructing an order. Overrides must preserve the veto.
    ///
    /// @param decision  Validated AILLE Decision.
    /// @param symbol    Ticker to trade.
    /// @param base_qty  Maximum position quantity (scaled by confidence).
    /// @return          Broker order ID, or empty string if no trade placed.
    virtual std::string routeDecision(const Decision& decision,
                                      const std::string& symbol,
                                      float base_qty) {
        // A fallback/unknown result is not execution authorization. Zero
        // direction is a no-op, never an implicit instruction to liquidate.
        if (decision.status != DECISION_VALID || decision.fallback_used ||
            decision.execution_authorized != 1 ||
            !std::isfinite(decision.final_value) ||
            decision.final_value == 0.0f || std::abs(decision.final_value) > 1.0f ||
            !std::isfinite(decision.confidence) || decision.confidence <= 0.0f || decision.confidence > 1.0f ||
            !std::isfinite(base_qty) || base_qty <= 0.0f) return {};
        auto request = buildRequest(decision, symbol, base_qty, 1.0f);
        if (!std::isfinite(request.quantity) || request.quantity <= 0.0f) return {};
        return submitOrder(request);
    }

protected:
    /// Build an OrderRequest from a Decision, applying a confidence scale.
    static OrderRequest buildRequest(const Decision& decision,
                                     const std::string& symbol,
                                     float base_qty,
                                     float confidence_scale) {
        using namespace std::chrono;
        OrderRequest req;
        req.symbol       = symbol;
        req.quantity     = base_qty * decision.confidence * confidence_scale;
        req.limit_price  = 0.0f;  // market order by default
        req.timestamp_ns = static_cast<uint64_t>(
            duration_cast<nanoseconds>(
                high_resolution_clock::now().time_since_epoch()
            ).count()
        );

        if (decision.final_value > 0.0f)
            req.side = OrderSide::BUY;
        else if (decision.final_value < 0.0f)
            req.side = OrderSide::SELL;
        else
            req.side = OrderSide::FLAT;

        return req;
    }
};

} // namespace Plugins
} // namespace AILLE

#endif // AILEE_PLUGINS_IEXECUTION_PROVIDER_HPP
