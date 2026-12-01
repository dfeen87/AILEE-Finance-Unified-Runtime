// Copyright (c) Don Michael Feeney Jr.
// Licensed under the MIT License.
#ifndef AILLE_UNIFIED_SERVER_REQUEST_HPP
#define AILLE_UNIFIED_SERVER_REQUEST_HPP

#include "../extensions/aille_rest_api.hpp"
#include "../external/httplib.h"

namespace AILLE::examples {

inline bool buildSignalsFromRequest(
    const httplib::Request& req,
    std::vector<AILLE::ModelSignal>& signals) {
    signals.clear();
    if (!req.body.empty()) {
        return req.params.empty() &&
               AILLE::SimpleJSONParser::parseModelSignals(req.body, signals);
    }

    if (req.params.empty() ||
        req.params.count("value") != 1 ||
        req.params.count("confidence") != 1 ||
        req.params.size() > 3 ||
        (req.params.count("model_id") != 0 && req.params.count("model_id") != 1)) {
        return false;
    }
    for (const auto& parameter : req.params) {
        if (parameter.first != "value" && parameter.first != "confidence" &&
            parameter.first != "model_id") return false;
    }

    std::string json = "[{\"value\":" + req.get_param_value("value") +
                       ",\"confidence\":" + req.get_param_value("confidence");
    if (req.has_param("model_id")) {
        json += ",\"model_id\":" + req.get_param_value("model_id");
    }
    json += "}]";
    return AILLE::SimpleJSONParser::parseModelSignals(json, signals);
}

}

#endif
