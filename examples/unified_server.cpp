/*
 * AILLE Unified Server
 * REST + WebSocket + Metrics + Telemetry + Advisory + Hotpath
 *
 * Compatible with AILLE 3.3.1 (header-only engine)
 */

#include "aille.hpp"
#include "unified_server_request.hpp"
#include <algorithm>
#include <iostream>
#include <atomic>
#include <thread>
#include <chrono>
#include <csignal>
#include <random>
#include <mutex>
#include <vector>
#include <string>
#include <sstream>

// httplib (expected in external/)
#include "httplib.h"

// If you have a MetricsCollector header, include it here.
// Otherwise, this is a simple stub you can replace.
namespace AILLE {
class MetricsCollector {
public:
    void recordDecision(const Decision& d) {
        // Extend with real metrics logic
        (void)d;
    }
};
}

// Simple WebSocket broadcast wrapper
class WebSocketHub {
public:
    using WebSocket = httplib::ws::WebSocket;

    void addClient(WebSocket* ws) {
        std::lock_guard<std::mutex> lock(mtx_);
        clients_.push_back(ws);
    }

    void removeClient(WebSocket* ws) {
        std::lock_guard<std::mutex> lock(mtx_);
        clients_.erase(
            std::remove(clients_.begin(), clients_.end(), ws),
            clients_.end()
        );
    }

    void broadcast(const std::string& msg) {
        std::lock_guard<std::mutex> lock(mtx_);
        for (auto* ws : clients_) {
            if (ws) {
                ws->send(msg);
            }
        }
    }

private:
    std::mutex mtx_;
    std::vector<WebSocket*> clients_;
};

class WebSocketClientRegistration {
public:
    WebSocketClientRegistration(WebSocketHub& hub, WebSocketHub::WebSocket& socket)
        : hub_(hub), socket_(socket) {
        hub_.addClient(&socket_);
    }

    ~WebSocketClientRegistration() {
        hub_.removeClient(&socket_);
    }

    WebSocketClientRegistration(const WebSocketClientRegistration&) = delete;
    WebSocketClientRegistration& operator=(const WebSocketClientRegistration&) = delete;

private:
    WebSocketHub& hub_;
    WebSocketHub::WebSocket& socket_;
};

// Global control flags
std::atomic<bool> keep_running(true);
std::atomic<bool> notifier_running(true);

void signal_handler(int sig) {
    if (sig == SIGINT || sig == SIGTERM) {
        std::cout << "\nReceived shutdown signal...\n";
        keep_running = false;
        notifier_running = false;
    }
}

void heartbeat_loop() {
    while (notifier_running.load()) {
        auto now = std::chrono::system_clock::now();
        std::time_t t = std::chrono::system_clock::to_time_t(now);
        std::cout << "[AILLE Unified Server] Heartbeat at "
                  << std::ctime(&t);
        std::this_thread::sleep_for(std::chrono::seconds(5));
    }
}

// Serialize a Decision to JSON-ish string (simple)
std::string decision_to_json(const AILLE::Decision& d) {
    std::ostringstream oss;
    oss << "{";
    oss << "\"status\":" << d.status << ",";
    oss << "\"final_value\":" << d.final_value << ",";
    oss << "\"confidence\":" << d.confidence << ",";
    oss << "\"execution_authorized\":" << (d.execution_authorized == 1 ? "true" : "false") << ",";
    oss << "\"fallback_used\":" << (d.fallback_used ? "true" : "false") << ",";
    oss << "\"num_contributing_models\":" << d.num_contributing_models << ",";
    oss << "\"models_agreed\":" << d.models_agreed << ",";
    oss << "\"reasoning\":\"" << d.reasoning << "\"";
    oss << "}";
    return oss.str();
}

// Hotpath demo: generate synthetic signals and run through engine
AILLE::Decision run_hotpath_demo(AILLE::AILLEEngine& engine) {
    std::mt19937 rng(7);
    std::normal_distribution<float> dist(0.0f, 0.02f);

    std::vector<AILLE::ModelSignal> signals;
    for (int i = 0; i < 4; ++i) {
        float v = dist(rng);
        float c = 0.8f + 0.1f * dist(rng);
        if (c < 0.0f) c = 0.0f;
        if (c > 1.0f) c = 1.0f;
        signals.emplace_back(v, c, i);
    }

    return engine.makeDecision(signals.data(), signals.size());
}

int main(int argc, char* argv[]) {
    int rest_port = 8080;
    int ws_port   = 8081;
    std::string host = "127.0.0.1";

    if (argc > 1) {
        rest_port = std::stoi(argv[1]);
    }
    if (argc > 2) {
        ws_port = std::stoi(argv[2]);
    }
    if (argc > 3) {
        host = argv[3];
    }

    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    std::cout << "=== AILLE Unified Server ===\n\n";

    // Engine config
    AILLE::AILLEConfig config;
    config.min_confidence_threshold = 0.40f;
    config.min_models_required = 2;
    config.fallback_window_size = 100;

    std::cout << "AILLE Configuration:\n";
    std::cout << "  Min Confidence Threshold: " << config.min_confidence_threshold << "\n";
    std::cout << "  Min Models Required: " << config.min_models_required << "\n";
    std::cout << "  Fallback Window Size: " << config.fallback_window_size << "\n\n";

    // Core engine + metrics + audit
    AILLE::AILLEEngine engine(config);
    AILLE::MetricsCollector metrics;
    AILLE::AuditLogger logger("unified_audit.csv");

    WebSocketHub ws_hub;

    // REST server
    httplib::Server rest;
    rest.set_payload_max_length(AILLE::SimpleJSONParser::MAX_REQUEST_BYTES);
    rest.set_error_handler([](const httplib::Request&, httplib::Response& response) {
        if (response.status == 413) {
            response.set_content(
                AILLE::SimpleJSON::buildErrorResponse("Request body exceeds maximum size"),
                "application/json");
        }
    });

    // Decision endpoint
    rest.Post("/decision", [&](const httplib::Request& req, httplib::Response& res) {
        std::vector<AILLE::ModelSignal> signals;
        if (!AILLE::examples::buildSignalsFromRequest(req, signals)) {
            res.status = 400;
            res.set_content(
                AILLE::SimpleJSON::buildErrorResponse(
                    "Expected one complete signal JSON array or value/confidence query parameters"),
                "application/json");
            return;
        }
        auto decision = engine.makeDecision(signals.data(), signals.size());

        // Metrics + audit + telemetry
        metrics.recordDecision(decision);
        logger.logDecision(decision, "UNIFIED", "unified_server");

        auto payload = decision_to_json(decision);
        ws_hub.broadcast(payload); // WebSocket streaming

        res.set_content(payload, "application/json");
    });

    // Advisory endpoints (BTC/ETH/OIL/GOLD/etc.) — stubbed as simple echoes
    rest.Get("/advisory/btc", [&](const httplib::Request& req, httplib::Response& res) {
        (void)req;
        res.set_content("{\"symbol\":\"BTC\",\"status\":\"advisory_only\"}", "application/json");
    });

    rest.Get("/advisory/eth", [&](const httplib::Request& req, httplib::Response& res) {
        (void)req;
        res.set_content("{\"symbol\":\"ETH\",\"status\":\"advisory_only\"}", "application/json");
    });

    rest.Get("/advisory/oil", [&](const httplib::Request& req, httplib::Response& res) {
        (void)req;
        res.set_content("{\"symbol\":\"OIL\",\"status\":\"advisory_only\"}", "application/json");
    });

    rest.Get("/advisory/gold", [&](const httplib::Request& req, httplib::Response& res) {
        (void)req;
        res.set_content("{\"symbol\":\"GOLD\",\"status\":\"advisory_only\"}", "application/json");
    });

    // Hotpath demo endpoint
    rest.Get("/hotpath", [&](const httplib::Request& req, httplib::Response& res) {
        (void)req;
        auto decision = run_hotpath_demo(engine);
        metrics.recordDecision(decision);
        logger.logDecision(decision, "UNIFIED", "unified_server_hotpath");
        auto payload = decision_to_json(decision);
        ws_hub.broadcast(payload);
        res.set_content(payload, "application/json");
    });

    // Simple dashboard endpoint
    rest.Get("/dashboard", [&](const httplib::Request& req, httplib::Response& res) {
        (void)req;
        res.set_content(
            "{ \"message\": \"AILLE Unified Dashboard - REST + WS + Metrics + Hotpath\" }",
            "application/json"
        );
    });

    // WebSocket server (using httplib's built-in WS)
    httplib::Server ws_server;

    ws_server.WebSocket("/stream", [&](const httplib::Request& req,
                                      httplib::ws::WebSocket& ws) {
        (void)req;
        WebSocketClientRegistration registration(ws_hub, ws);
        std::string message;
        while (ws.read(message)) {}
    });

    std::cout << "REST listening on " << host << ":" << rest_port << "\n";
    std::cout << "WebSocket streaming on " << host << ":" << ws_port << " (path: /stream)\n";
    std::cout << "Audit file: unified_audit.csv\n";
    std::cout << "\nPress Ctrl+C to stop the server\n";
    std::cout << "=====================================\n\n";

    // Heartbeat thread
    std::thread heartbeat(heartbeat_loop);

    // REST + WS threads
    std::thread rest_thread([&]() {
        rest.listen(host.c_str(), rest_port);
    });

    std::thread ws_thread([&]() {
        ws_server.listen(host.c_str(), ws_port);
    });

    // Wait for shutdown
    while (keep_running.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }

    // Stop servers
    rest.stop();
    ws_server.stop();

    if (rest_thread.joinable()) rest_thread.join();
    if (ws_thread.joinable()) ws_thread.join();

    notifier_running.store(false);
    if (heartbeat.joinable()) heartbeat.join();

    std::cout << "Unified server stopped. Goodbye.\n";
    return 0;
}
