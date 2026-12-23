// Copyright (c) Don Michael Feeney Jr.
// Licensed under the MIT License.
#include "ailee_plugins/PluginRegistry.hpp"

#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {

thread_local int factory_reentry_depth = 0;
thread_local bool factory_reentry_tested = false;

class ProbeMarketData final : public AILLE::Plugins::IMarketDataSource {
public:
    explicit ProbeMarketData(int id) : id_(id) {}

    std::string name() const override { return "registry-probe"; }

    std::vector<AILLE::ModelSignal> getCandles(const std::string&, int, int) override {
        return {};
    }

    AILLE::ModelSignal getLatestPrice(const std::string&) override {
        return AILLE::ModelSignal(0.1f, 0.9f, id_);
    }

private:
    int id_;
};

int fail(const char* message) {
    std::cerr << "Plugin registry regression: " << message << '\n';
    return 1;
}

}

int main() {
    using namespace AILLE::Plugins;
    auto& registry = PluginRegistry::instance();
    int factory_calls = 0;

    registry.registerMarketData("phase2-reentrant", [&]() {
        ++factory_calls;
        if (factory_reentry_depth == 0 && !factory_reentry_tested) {
            factory_reentry_tested = true;
            factory_reentry_depth = 1;
            auto nested = registry.createMarketData("phase2-reentrant");
            factory_reentry_depth = 0;
            if (!nested) throw std::runtime_error("nested factory returned null");
        }
        return std::make_unique<ProbeMarketData>(factory_calls);
    });

    if (!registry.createMarketData("phase2-reentrant")) {
        return fail("reentrant factory did not return a plugin");
    }

    constexpr int thread_count = 8;
    constexpr int calls_per_thread = 50;
    std::vector<std::thread> workers;
    workers.reserve(thread_count);
    for (int thread = 0; thread < thread_count; ++thread) {
        workers.emplace_back([&]() {
            for (int call = 0; call < calls_per_thread; ++call) {
                if (!registry.createMarketData("phase2-reentrant")) {
                    std::terminate();
                }
            }
        });
    }
    for (auto& worker : workers) worker.join();

    const int expected_calls =
        2 + thread_count * calls_per_thread + thread_count;
    if (factory_calls != expected_calls) {
        std::cerr << "factory calls: expected " << expected_calls
                  << ", got " << factory_calls << '\n';
        return fail("concurrent factory invocation count was inconsistent");
    }

    std::vector<std::thread> registrars;
    registrars.reserve(thread_count);
    for (int index = 0; index < thread_count; ++index) {
        registrars.emplace_back([&, index]() {
            const auto name = "phase2-concurrent-" + std::to_string(index);
            registry.registerMarketData(name, [index]() {
                return std::make_unique<ProbeMarketData>(index);
            });
        });
    }
    for (auto& registrar : registrars) registrar.join();
    for (int index = 0; index < thread_count; ++index) {
        if (!registry.hasMarketData("phase2-concurrent-" + std::to_string(index))) {
            return fail("concurrent registration lost a unique factory");
        }
    }

    registry.registerMarketData("phase2-throwing", []() -> std::unique_ptr<IMarketDataSource> {
        throw std::runtime_error("factory failure");
    });
    bool exception_propagated = false;
    try {
        (void)registry.createMarketData("phase2-throwing");
    } catch (const std::runtime_error&) {
        exception_propagated = true;
    }
    if (!exception_propagated || !registry.hasMarketData("phase2-throwing")) {
        return fail("factory exceptions must propagate without corrupting registry lookup");
    }

    std::cout << "Plugin registry reentrancy and concurrency passed\n";
    return 0;
}
