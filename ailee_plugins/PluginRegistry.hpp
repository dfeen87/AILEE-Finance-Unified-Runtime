/*
 * AILLE Plugin Registry
 * AI-Load Integrity and Layered Evaluation
 *
 * Copyright (c) Don Michael Feeney Jr.
 * Licensed under the MIT License.
 *
 * Thread-safe singleton registry for AILLE plugins.
 *
 * Plugins are registered by name with a factory callable that returns a
 * std::unique_ptr to the plugin instance. Registration is typically done
 * at program startup before the first call to the AILLE engine.
 *
 * Usage:
 *   // Registration (once at startup)
 *   AILLE::Plugins::PluginRegistry::instance()
 *       .registerMarketData("yahoo", []{ return std::make_unique<YahooMarketData>(); });
 *
 *   // Retrieval (any time after registration)
 *   auto md = AILLE::Plugins::PluginRegistry::instance()
 *                 .createMarketData("yahoo");
 *
 * Design notes:
 *   - No global mutable state outside the singleton instance.
 * - Registry maps are guarded by a std::mutex.
 * - A factory runs only after the registry lock is released; calls to each
 *   registered factory are serialized by its own recursive mutex.
 *   - Factories return std::unique_ptr; the registry retains no ownership
 *     of the constructed plugins.
 */

#ifndef AILEE_PLUGINS_PLUGIN_REGISTRY_HPP
#define AILEE_PLUGINS_PLUGIN_REGISTRY_HPP

#include <functional>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

#include "IMarketDataSource.hpp"
#include "IExecutionProvider.hpp"
#include "IAnalyticsObserver.hpp"
#include "ITradingAlertAdapter.hpp"

namespace AILLE {
namespace Plugins {

// ============================================================================
// FACTORY TYPE ALIASES
// ============================================================================

using MarketDataFactory    = std::function<std::unique_ptr<IMarketDataSource>()>;
using ExecutionFactory     = std::function<std::unique_ptr<IExecutionProvider>()>;
using AnalyticsFactory     = std::function<std::unique_ptr<IAnalyticsObserver>()>;
using TradingAlertFactory  = std::function<std::unique_ptr<ITradingAlertAdapter>()>;

// ============================================================================
// PLUGIN REGISTRY
// ============================================================================

/// Thread-safe singleton registry. All registered plugin names must be unique
/// within each category.
class PluginRegistry {
    template <typename Factory>
    struct FactoryEntry {
        explicit FactoryEntry(Factory value) : factory(std::move(value)) {}

        Factory factory;
        std::recursive_mutex invocation_mutex;
    };

public:
    /// Access the singleton instance.
    static PluginRegistry& instance() {
        static PluginRegistry registry;
        return registry;
    }

    // ---- Registration -------------------------------------------------------

    /// Register a market-data plugin factory.
    ///
    /// @param name     Unique plugin name (e.g. "yahoo", "alpaca").
    /// @param factory  Callable returning std::unique_ptr<IMarketDataSource>.
    /// @throws std::invalid_argument if @p name is already registered or the
    ///         factory is empty.
    void registerMarketData(const std::string& name, MarketDataFactory factory) {
        registerFactory(market_data_, name, std::move(factory), "market-data");
    }

    /// Register an execution provider factory.
    ///
    /// @param name     Unique plugin name (e.g. "alpaca", "ib").
    /// @param factory  Callable returning std::unique_ptr<IExecutionProvider>.
    /// @throws std::invalid_argument if @p name is already registered or the
    ///         factory is empty.
    void registerExecutionProvider(const std::string& name, ExecutionFactory factory) {
        registerFactory(execution_, name, std::move(factory), "execution");
    }

    /// Register an analytics observer factory.
    ///
    /// @param name     Unique plugin name (e.g. "basic-metrics", "prometheus").
    /// @param factory  Callable returning std::unique_ptr<IAnalyticsObserver>.
    /// @throws std::invalid_argument if @p name is already registered or the
    ///         factory is empty.
    void registerAnalyticsObserver(const std::string& name, AnalyticsFactory factory) {
        registerFactory(analytics_, name, std::move(factory), "analytics");
    }

    /// Register a passive trading-alert adapter factory.
    ///
    /// @param name     Unique adapter name (e.g. "robinhood-alerts").
    /// @param factory  Callable returning std::unique_ptr<ITradingAlertAdapter>.
    /// @throws std::invalid_argument if @p name is already registered or the
    ///         factory is empty.
    void registerTradingAlertAdapter(const std::string& name, TradingAlertFactory factory) {
        registerFactory(trading_alerts_, name, std::move(factory), "trading-alert");
    }

    // ---- Construction -------------------------------------------------------

    /// Construct and return a market-data plugin by name.
    ///
    /// @throws std::out_of_range if no plugin with @p name is registered.
    std::unique_ptr<IMarketDataSource> createMarketData(const std::string& name) {
        return invokeFactory<IMarketDataSource>(
            findFactory(market_data_, name, "market-data"));
    }

    /// Construct and return an execution provider by name.
    ///
    /// @throws std::out_of_range if no plugin with @p name is registered.
    std::unique_ptr<IExecutionProvider> createExecutionProvider(const std::string& name) {
        return invokeFactory<IExecutionProvider>(
            findFactory(execution_, name, "execution"));
    }

    /// Construct and return an analytics observer by name.
    ///
    /// @throws std::out_of_range if no plugin with @p name is registered.
    std::unique_ptr<IAnalyticsObserver> createAnalyticsObserver(const std::string& name) {
        return invokeFactory<IAnalyticsObserver>(
            findFactory(analytics_, name, "analytics"));
    }

    /// Construct and return a passive trading-alert adapter by name.
    ///
    /// @throws std::out_of_range if no adapter with @p name is registered.
    std::unique_ptr<ITradingAlertAdapter> createTradingAlertAdapter(const std::string& name) {
        return invokeFactory<ITradingAlertAdapter>(
            findFactory(trading_alerts_, name, "trading-alert"));
    }

    // ---- Introspection ------------------------------------------------------

    /// Return true if a market-data plugin with @p name is registered.
    bool hasMarketData(const std::string& name) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return market_data_.count(name) > 0;
    }

    /// Return true if an execution provider with @p name is registered.
    bool hasExecutionProvider(const std::string& name) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return execution_.count(name) > 0;
    }

    /// Return true if an analytics observer with @p name is registered.
    bool hasAnalyticsObserver(const std::string& name) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return analytics_.count(name) > 0;
    }

    /// Return true if a passive trading-alert adapter with @p name is registered.
    bool hasTradingAlertAdapter(const std::string& name) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return trading_alerts_.count(name) > 0;
    }

    // Singletons must not be copy- or move-constructed.
    PluginRegistry(const PluginRegistry&)            = delete;
    PluginRegistry& operator=(const PluginRegistry&) = delete;

private:
    PluginRegistry() = default;

    template <typename Map, typename Factory>
    void registerFactory(Map& factories, const std::string& name,
                         Factory factory, const char* category) {
        if (!factory) {
            throw std::invalid_argument(
                std::string("PluginRegistry: empty ") + category + " factory");
        }
        auto entry = std::make_shared<FactoryEntry<Factory>>(std::move(factory));
        std::lock_guard<std::mutex> lock(mutex_);
        if (factories.count(name)) {
            throw std::invalid_argument(
                std::string("PluginRegistry: ") + category +
                " plugin already registered: " + name);
        }
        factories.emplace(name, std::move(entry));
    }

    template <typename Map>
    typename Map::mapped_type findFactory(Map& factories, const std::string& name,
                                          const char* category) {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = factories.find(name);
        if (it == factories.end()) {
            throw std::out_of_range(
                std::string("PluginRegistry: ") + category +
                " plugin not found: " + name);
        }
        return it->second;
    }

    template <typename Plugin, typename Entry>
    static std::unique_ptr<Plugin> invokeFactory(
        const std::shared_ptr<Entry>& entry) {
        std::lock_guard<std::recursive_mutex> lock(entry->invocation_mutex);
        return entry->factory();
    }

    mutable std::mutex mutex_;

    std::unordered_map<std::string, std::shared_ptr<FactoryEntry<MarketDataFactory>>> market_data_;
    std::unordered_map<std::string, std::shared_ptr<FactoryEntry<ExecutionFactory>>> execution_;
    std::unordered_map<std::string, std::shared_ptr<FactoryEntry<AnalyticsFactory>>> analytics_;
    std::unordered_map<std::string, std::shared_ptr<FactoryEntry<TradingAlertFactory>>> trading_alerts_;
};

} // namespace Plugins
} // namespace AILLE

#endif // AILEE_PLUGINS_PLUGIN_REGISTRY_HPP
