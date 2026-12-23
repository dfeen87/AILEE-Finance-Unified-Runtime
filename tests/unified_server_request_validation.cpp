// Copyright (c) Don Michael Feeney Jr.
// Licensed under the MIT License.
#include "../examples/unified_server_request.hpp"

#include <iostream>

namespace {

bool check(bool condition, const char* message) {
    if (!condition) std::cerr << "Unified server request regression: " << message << '\n';
    return condition;
}

}

int main() {
    httplib::Request request;
    std::vector<AILLE::ModelSignal> signals;
    request.params.emplace("value", "0.1");
    request.params.emplace("confidence", "0.9");
    request.params.emplace("model_id", "1");
    if (!check(AILLE::examples::buildSignalsFromRequest(request, signals) && signals.size() == 1,
               "valid legacy query parameters must remain accepted")) return 1;

    request = httplib::Request{};
    signals.clear();
    request.params.emplace("confidence", "0.9");
    if (!check(!AILLE::examples::buildSignalsFromRequest(request, signals) && signals.empty(),
               "missing value must not create default financial evidence")) return 1;

    request = httplib::Request{};
    request.params.emplace("value", "0.1junk");
    request.params.emplace("confidence", "0.9");
    if (!check(!AILLE::examples::buildSignalsFromRequest(request, signals) && signals.empty(),
               "trailing query data must be rejected")) return 1;

    request = httplib::Request{};
    request.params.emplace("value", "0.1");
    request.params.emplace("value", "0.2");
    request.params.emplace("confidence", "0.9");
    if (!check(!AILLE::examples::buildSignalsFromRequest(request, signals) && signals.empty(),
               "duplicate query keys must be rejected")) return 1;

    request = httplib::Request{};
    request.body = R"([{"value":0.1,"confidence":0.9}])";
    if (!check(AILLE::examples::buildSignalsFromRequest(request, signals) && signals.size() == 1,
               "valid strict JSON body must be accepted")) return 1;

    request.body = R"([{"value":0.1,"confidence":0.9}] trailing)";
    if (!check(!AILLE::examples::buildSignalsFromRequest(request, signals) && signals.empty(),
               "malformed JSON body must not become valid evidence")) return 1;

    request = httplib::Request{};
    request.body = R"([{"value":0.1,"confidence":0.9}])";
    request.params.emplace("value", "0.2");
    request.params.emplace("confidence", "0.9");
    if (!check(!AILLE::examples::buildSignalsFromRequest(request, signals) && signals.empty(),
               "body and query input must not be combined ambiguously")) return 1;

    std::cout << "Unified server request validation passed\n";
    return 0;
}
