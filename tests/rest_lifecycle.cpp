// Copyright (c) Don Michael Feeney Jr.
// Licensed under the MIT License.
#include "extensions/aille_rest_api.hpp"
#include "external/httplib.h"
#include <cstdlib>
#include <iostream>

static void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "REST lifecycle regression: " << message << std::endl;
        std::_Exit(EXIT_FAILURE);
    }
}

static void strict_json_regressions() {
    std::vector<AILLE::ModelSignal> signals;
    require(AILLE::SimpleJSONParser::parseModelSignals(
                R"([{"value":0,"confidence":0},{"value":1,"confidence":1,"model_id":1}])",
                signals) &&
                signals.size() == 2 && signals[0].confidence == 0.0f &&
                signals[1].confidence == 1.0f,
            "exact confidence boundaries and optional fields must remain valid");

    const std::string valid_document =
        R"([{"value":1000000,"confidence":1,"model_id":0},{"value":-1000000,"confidence":0,"model_id":1}])";
    require(AILLE::SimpleJSONParser::parseModelSignals(valid_document, signals),
            "exact signal-value and confidence boundaries must remain valid");
    const std::string at_limit = valid_document +
        std::string(AILLE::SimpleJSONParser::MAX_REQUEST_BYTES - valid_document.size(), ' ');
    require(AILLE::SimpleJSONParser::parseModelSignals(at_limit, signals),
            "a complete document at the configured body limit must remain valid");

    const std::vector<std::string> invalid_documents = {
        R"([{"value":0.1,"confidence":0.9}] trailing)",
        R"([{"value":0.1,"confidence":0.9)",
        R"({"signals":[{"value":0.1,"confidence":0.9}]})",
        R"([{"value":0.1,"confidence":0.9,"value":0.2}])",
        R"([{"value":0.1,"\u0076alue":0.2,"confidence":0.9}])",
        R"([{"value":01,"confidence":0.9}])",
        R"([{"value":1.,"confidence":0.9}])",
        R"([{"value":0.1,"confidence":NaN}])",
        R"([{"value":0.1,"confidence":1.0001}])",
        R"([{"value":1e30,"confidence":0.9}])",
        R"([{"value":0.1,"confidence":0.9,"model_id":1.5}])",
        R"([{"value":0.1,"confidence":0.9,"model_id":2147483648}])",
        R"([{"value":0.1,"confidence":1e309}])",
        R"([{"value":0.1,"confidence":0.9,"unexpected":1}])"
    };

    for (const auto& document : invalid_documents) {
        require(!AILLE::SimpleJSONParser::parseModelSignals(document, signals),
                "malformed, ambiguous, or out-of-range JSON must be rejected");
        require(signals.empty(), "rejected JSON must not leave partial financial evidence");
    }

    std::string too_many_signals = "[";
    for (size_t i = 0; i <= AILLE::SimpleJSONParser::MAX_SIGNALS; ++i) {
        if (i != 0) too_many_signals += ',';
        too_many_signals += "{\"value\":0.1,\"confidence\":0.9,\"model_id\":" +
                            std::to_string(i) + "}";
    }
    too_many_signals += ']';
    require(!AILLE::SimpleJSONParser::parseModelSignals(too_many_signals, signals),
            "signal-count resource limit must be enforced");
    require(signals.empty(), "over-count JSON must not leave partial financial evidence");

    const std::string oversized(AILLE::SimpleJSONParser::MAX_REQUEST_BYTES + 1, ' ');
    require(!AILLE::SimpleJSONParser::parseModelSignals(oversized, signals),
            "oversized JSON must be rejected");
    require(signals.empty(), "oversized JSON must not leave partial financial evidence");
}

static void healthy(int port) {
    httplib::Client client("127.0.0.1", port);
    client.set_connection_timeout(2);
    client.set_read_timeout(2);
    auto response = client.Get("/health");
    require(response && response->status == 200, "started server must serve health requests");
}

static void advisory_only_without_governance(int port) {
    httplib::Client client("127.0.0.1", port);
    client.set_connection_timeout(2);
    client.set_read_timeout(2);
    auto response = client.Post("/api/decision",
        R"([{"value":0.1,"confidence":0.9,"model_id":0},{"value":0.1,"confidence":0.9,"model_id":1},{"value":0.1,"confidence":0.9,"model_id":2}])",
        "application/json");
    require(response && response->status == 200, "decision endpoint must return the advisory");
    require(response->body.find("\"execution_authorized\": false") != std::string::npos,
            "REST advisory without governance must not claim execution authorization");
}

static void adversarial_requests(int port) {
    AILLE::AILLEEngine engine;
    AILLE::RestAPIServer server(engine, port);
    server.startAsync();
    require(server.isRunning(), "request validation server must start");

    httplib::Client client("127.0.0.1", port);
    client.set_connection_timeout(2);
    client.set_read_timeout(2);
    const auto post = [&](const std::string& body) {
        return client.Post("/api/decision", body, "application/json");
    };

    auto valid = post(R"([{"value":0.1,"confidence":0.9,"model_id":0}])");
    require(valid && valid->status == 200, "valid request behavior must be preserved");

    for (const auto& body : {
             std::string(R"([{"value":0.1,"confidence":0.9}] trailing)"),
             std::string(R"([{"value":0.1,"value":0.2,"confidence":0.9}])"),
             std::string(R"([{"value":0.1,"confidence":1.1}])"),
             std::string(R"([{"value":0.1,"confidence":Infinity}])")}) {
        auto response = post(body);
        require(response && response->status == 400,
                "invalid financial evidence must receive a predictable HTTP 400");
    }

    auto oversized = post(std::string(64 * 1024 + 1, ' '));
    require(oversized && oversized->status == 413,
            "request-size limit must produce HTTP 413");
    server.stop();
    server.join();
}

static int free_port() {
    httplib::Server probe;
    const int port = probe.bind_to_any_port("127.0.0.1");
    require(port > 0, "cannot reserve a local test port");
    std::thread listener([&]() { probe.listen_after_bind(); });
    probe.wait_until_ready();
    probe.stop();
    listener.join();
    return port;
}

static void run_case(const std::string& mode, int port) {
    AILLE::AILLEEngine engine;
    if (mode == "readiness" || mode == "restart") {
        AILLE::RestAPIServer server(engine, port);
        for (int iteration = 0; iteration < 3; ++iteration) {
            server.startAsync();
            require(server.isRunning(), "startAsync must complete startup before returning");
            healthy(port);
            if (mode == "readiness" && iteration == 0) advisory_only_without_governance(port);
            if (mode == "restart") server.startAsync();
            server.stop();
            server.stop();
            server.join();
            server.join();
            require(!server.isRunning(), "stopped server must not remain running");
        }
    } else if (mode == "destructor") {
        {
            AILLE::RestAPIServer server(engine, port);
            server.startAsync();
            // Polling here isolates destructor cleanup from startup handoff.
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
            while (!server.isRunning() && std::chrono::steady_clock::now() < deadline) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            healthy(port);
        }
    } else if (mode == "collision") {
        // httplib enables SO_REUSEPORT by default on Linux, which permits two
        // httplib listeners to share a port. This fixture reserves it exclusively.
        httplib::Server owner;
        owner.set_socket_options([](socket_t) {});
        owner.Get("/health", [](const httplib::Request&, httplib::Response& response) {
            response.status = 200;
        });
        require(owner.bind_to_port("127.0.0.1", port), "cannot reserve collision port");
        std::thread owner_thread([&]() { owner.listen_after_bind(); });
        owner.wait_until_ready();
        healthy(port);
        AILLE::RestAPIServer collision(engine, port);
        collision.startAsync();
        collision.join();
        require(!collision.isRunning(), "bind failure must not publish running state");
        collision.startAsync();
        collision.join();
        collision.stop();
        healthy(port);
        owner.stop();
        owner_thread.join();
    } else if (mode == "blocking") {
        AILLE::RestAPIServer server(engine, port);
        std::thread listener([&]() { require(server.start(), "blocking start must succeed"); });
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        while (!server.isRunning() && std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        healthy(port);
        server.stop();
        listener.join();
        require(!server.isRunning(), "completed blocking listener must clear running state");
    } else if (mode == "requests") {
        adversarial_requests(port);
    } else {
        std::cerr << "unknown lifecycle mode: " << mode << '\n';
        std::_Exit(EXIT_FAILURE);
    }
    std::cout << "REST lifecycle " << mode << " passed\n";
}

int main(int argc, char** argv) {
    strict_json_regressions();
    if (argc == 1) {
        for (const auto* mode : {"readiness", "restart", "destructor", "collision", "blocking", "requests"}) {
            run_case(mode, free_port());
        }
    } else if (argc == 3) {
        run_case(argv[1], std::stoi(argv[2]));
    } else {
        std::cerr << "usage: rest_lifecycle [MODE PORT]\n";
        return EXIT_FAILURE;
    }
}
