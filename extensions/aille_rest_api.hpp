/*
 * AILLE Framework - REST API Extension
 * Provides HTTP/REST interface for AILLE decision-making
 * 
 * Copyright (c) Don Michael Feeney Jr.
 * Licensed under the MIT License.
 * 
 * USAGE:
 * ------
 * #include "aille.hpp"
 * #include "extensions/aille_rest_api.hpp"
 * 
 * AILLE::AILLEEngine engine;
 * AILLE::RestAPIServer server(engine, 8080);
 * server.start(); // Binds to 127.0.0.1; external exposure requires operator-managed controls.
 * 
 * NOTE: This requires cpp-httplib (single-header library)
 * Download from: https://github.com/yhirose/cpp-httplib
 * Or use the bundled version if available
 */

#ifndef AILLE_REST_API_HPP
#define AILLE_REST_API_HPP

#include "../aille.hpp"
#include <string>
#include <sstream>
#include <memory>
#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <limits>
#include <system_error>
#include <vector>

// Forward declaration - httplib will be included separately
namespace httplib {
    class Server;
}

namespace AILLE {

// REST API JSON builder (safe, deterministic, engine-compatible)
class SimpleJSON {
public:
    static std::string buildDecisionResponse(const Decision& decision) {
        std::ostringstream json;
        json << "{\n";
        json << "  \"status\": \"" << statusToString(decision.status) << "\",\n";
        json << "  \"final_value\": " << decision.final_value << ",\n";
        json << "  \"confidence\": " << decision.confidence << ",\n";
        json << "  \"models_agreed\": " << decision.models_agreed << ",\n";
        json << "  \"fallback_used\": " << (decision.fallback_used ? "true" : "false") << ",\n";
        json << "  \"execution_authorized\": " << (decision.execution_authorized == 1 ? "true" : "false") << ",\n";
        json << "  \"timestamp_ns\": " << decision.timestamp_ns << ",\n";
        json << "  \"reasoning\": \"" << escapeJSON(decision.reasoning) << "\",\n";

        json << "  \"contributing_models\": [";
        for (size_t i = 0; i < decision.num_contributing_models; ++i) {
            json << decision.contributing_models[i];
            if (i + 1 < decision.num_contributing_models) json << ", ";
        }
        json << "]\n";
        json << "}";
        return json.str();
    }

    static std::string buildHealthResponse(bool healthy) {
        std::ostringstream json;
        json << "{\n";
        json << "  \"status\": \"" << (healthy ? "healthy" : "unhealthy") << "\",\n";
        json << "  \"service\": \"AILLE Framework REST API\",\n";
        json << "  \"timestamp\": " << getCurrentTimestampNS() << "\n";
        json << "}";
        return json.str();
    }

    static std::string buildErrorResponse(const std::string& error) {
        std::ostringstream json;
        json << "{\n";
        json << "  \"error\": \"" << escapeJSON(error) << "\"\n";
        json << "}";
        return json.str();
    }

private:
    static std::string statusToString(DecisionStatus status) {
        switch (status) {
            case DECISION_VALID: return "valid";
            case REJECTED_LOW_CONFIDENCE: return "rejected_low_confidence";
            case REJECTED_NO_CONSENSUS: return "rejected_no_consensus";
            case FALLBACK_ACTIVATED: return "fallback_activated";
            case ERROR_NO_MODELS: return "error_no_models";
            default: return "unknown";
        }
    }

    static std::string escapeJSON(const std::string& str) {
        std::string result;
        result.reserve(str.length());
        for (char c : str) {
            switch (c) {
                case '"': result += "\\\""; break;
                case '\\': result += "\\\\"; break;
                case '\n': result += "\\n"; break;
                case '\r': result += "\\r"; break;
                case '\t': result += "\\t"; break;
                default:
                    if (static_cast<unsigned char>(c) < 0x20) {
                        char buf[8];
                        std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(c));
                        result += buf;
                    } else {
                        result += c;
                    }
                    break;
            }
        }
        return result;
    }

    static uint64_t getCurrentTimestampNS() {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()
        ).count();
    }
};

// Simple JSON parser for input
class SimpleJSONParser {
public:
    static constexpr size_t MAX_REQUEST_BYTES = 64 * 1024;
    static constexpr size_t MAX_SIGNALS = AILLE_MAX_MODELS;

    static bool parseModelSignals(const std::string& json, std::vector<ModelSignal>& signals) {
        signals.clear();
        if (json.size() > MAX_REQUEST_BYTES) return false;

        Parser parser(json);
        std::vector<ModelSignal> parsed;
        if (!parser.parse(parsed) || parsed.empty()) return false;
        signals.swap(parsed);
        return true;
    }

private:
    class Parser {
    public:
        explicit Parser(const std::string& input) : input_(input) {}

        bool parse(std::vector<ModelSignal>& signals) {
            skipWhitespace();
            if (!consume('[')) return false;
            skipWhitespace();
            if (consume(']')) {
                skipWhitespace();
                return position_ == input_.size();
            }

            while (true) {
                if (signals.size() == MAX_SIGNALS) return false;
                ModelSignal signal{};
                if (!parseSignal(signal)) return false;
                signals.push_back(signal);
                skipWhitespace();
                if (consume(']')) break;
                if (!consume(',')) return false;
                skipWhitespace();
            }

            skipWhitespace();
            return position_ == input_.size();
        }

    private:
        const std::string& input_;
        size_t position_ = 0;

        bool parseSignal(ModelSignal& signal) {
            if (!consume('{')) return false;
            skipWhitespace();

            double value = 0.0;
            double confidence = 0.0;
            int model_id = 0;
            bool have_value = false;
            bool have_confidence = false;
            bool have_model_id = false;

            while (true) {
                std::string key;
                if (!parseString(key)) return false;
                skipWhitespace();
                if (!consume(':')) return false;
                skipWhitespace();

                if (key == "value") {
                    if (have_value || !parseNumber(value, false, nullptr)) return false;
                    have_value = true;
                } else if (key == "confidence") {
                    if (have_confidence || !parseNumber(confidence, false, nullptr)) return false;
                    have_confidence = true;
                } else if (key == "model_id") {
                    double parsed_id = 0.0;
                    if (have_model_id || !parseNumber(parsed_id, true, &model_id)) return false;
                    have_model_id = true;
                } else {
                    return false;
                }

                skipWhitespace();
                if (consume('}')) break;
                if (!consume(',')) return false;
                skipWhitespace();
            }

            if (!have_value || !have_confidence ||
                value < -static_cast<double>(AILLE_MAX_SIGNAL_VALUE) ||
                value > static_cast<double>(AILLE_MAX_SIGNAL_VALUE) ||
                confidence < 0.0 || confidence > 1.0) {
                return false;
            }

            signal = ModelSignal(static_cast<float>(value),
                                 static_cast<float>(confidence), model_id);
            return true;
        }

        bool parseNumber(double& value, bool integer_only, int* integer_value) {
            const size_t start = position_;
            consume('-');
            if (position_ == input_.size()) return false;

            if (input_[position_] == '0') {
                ++position_;
                if (position_ < input_.size() && isDigit(input_[position_])) return false;
            } else {
                if (input_[position_] < '1' || input_[position_] > '9') return false;
                while (position_ < input_.size() && isDigit(input_[position_])) ++position_;
            }

            if (!integer_only && consume('.')) {
                const size_t fraction_start = position_;
                while (position_ < input_.size() && isDigit(input_[position_])) ++position_;
                if (fraction_start == position_) return false;
            } else if (integer_only && position_ < input_.size() &&
                       (input_[position_] == '.' || input_[position_] == 'e' ||
                        input_[position_] == 'E')) {
                return false;
            }

            if (!integer_only && position_ < input_.size() &&
                (input_[position_] == 'e' || input_[position_] == 'E')) {
                ++position_;
                if (position_ < input_.size() &&
                    (input_[position_] == '+' || input_[position_] == '-')) {
                    ++position_;
                }
                const size_t exponent_start = position_;
                while (position_ < input_.size() && isDigit(input_[position_])) ++position_;
                if (exponent_start == position_) return false;
            }

            const char* first = input_.data() + start;
            const char* last = input_.data() + position_;
            const auto parsed = std::from_chars(first, last, value, std::chars_format::general);
            if (parsed.ec != std::errc{} || parsed.ptr != last || !std::isfinite(value)) {
                return false;
            }
            if (integer_only) {
                int parsed_integer = 0;
                const auto integer_result = std::from_chars(first, last, parsed_integer);
                if (integer_result.ec != std::errc{} || integer_result.ptr != last) return false;
                *integer_value = parsed_integer;
                value = static_cast<double>(parsed_integer);
            }
            return true;
        }

        bool parseString(std::string& value) {
            if (!consume('"')) return false;
            while (position_ < input_.size()) {
                const unsigned char current =
                    static_cast<unsigned char>(input_[position_++]);
                if (current == '"') return true;
                if (current < 0x20) return false;
                if (current != '\\') {
                    value.push_back(static_cast<char>(current));
                    continue;
                }
                if (position_ == input_.size()) return false;

                const char escape = input_[position_++];
                switch (escape) {
                    case '"': value.push_back('"'); break;
                    case '\\': value.push_back('\\'); break;
                    case '/': value.push_back('/'); break;
                    case 'b': value.push_back('\b'); break;
                    case 'f': value.push_back('\f'); break;
                    case 'n': value.push_back('\n'); break;
                    case 'r': value.push_back('\r'); break;
                    case 't': value.push_back('\t'); break;
                    case 'u': {
                        uint32_t codepoint = 0;
                        if (!parseHexQuad(codepoint)) return false;
                        if (codepoint >= 0xd800 && codepoint <= 0xdbff) {
                            if (position_ + 2 > input_.size() ||
                                input_[position_] != '\\' ||
                                input_[position_ + 1] != 'u') return false;
                            position_ += 2;
                            uint32_t low_surrogate = 0;
                            if (!parseHexQuad(low_surrogate) ||
                                low_surrogate < 0xdc00 || low_surrogate > 0xdfff) return false;
                            codepoint = 0x10000 + ((codepoint - 0xd800) << 10) +
                                        (low_surrogate - 0xdc00);
                        } else if (codepoint >= 0xdc00 && codepoint <= 0xdfff) {
                            return false;
                        }
                        appendUtf8(value, codepoint);
                        break;
                    }
                    default: return false;
                }
            }
            return false;
        }

        bool parseHexQuad(uint32_t& value) {
            if (input_.size() - position_ < 4) return false;
            value = 0;
            for (int digit = 0; digit < 4; ++digit) {
                const char character = input_[position_++];
                value <<= 4;
                if (character >= '0' && character <= '9') value |= character - '0';
                else if (character >= 'a' && character <= 'f') value |= character - 'a' + 10;
                else if (character >= 'A' && character <= 'F') value |= character - 'A' + 10;
                else return false;
            }
            return true;
        }

        static void appendUtf8(std::string& output, uint32_t codepoint) {
            if (codepoint <= 0x7f) {
                output.push_back(static_cast<char>(codepoint));
            } else if (codepoint <= 0x7ff) {
                output.push_back(static_cast<char>(0xc0 | (codepoint >> 6)));
                output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
            } else if (codepoint <= 0xffff) {
                output.push_back(static_cast<char>(0xe0 | (codepoint >> 12)));
                output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
                output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
            } else {
                output.push_back(static_cast<char>(0xf0 | (codepoint >> 18)));
                output.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3f)));
                output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
                output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
            }
        }

        static bool isDigit(char character) {
            return character >= '0' && character <= '9';
        }

        void skipWhitespace() {
            while (position_ < input_.size() &&
                   (input_[position_] == ' ' || input_[position_] == '\t' ||
                    input_[position_] == '\n' || input_[position_] == '\r')) {
                ++position_;
            }
        }

        bool consume(char expected) {
            if (position_ < input_.size() && input_[position_] == expected) {
                ++position_;
                return true;
            }
            return false;
        }
    };
};

// REST API Server class
class RestAPIServer {
public:
    RestAPIServer(AILLEEngine& engine, int port = 8080, const std::string& host = "127.0.0.1")
        : engine_(engine), port_(port), host_(host), running_(false),
          startup_pending_(false), listener_active_(false), server_(nullptr) {
    }
    
    ~RestAPIServer();  // Defined in .cpp to allow proper cleanup
    
    // Start the server (blocking call)
    bool start();
    
    // Start the server in a background thread
    void startAsync();
    
    // Stop the server
    void stop();
    
    // Wait for server to finish (when started async)
    void join() {
        if (server_thread_.joinable()) {
            server_thread_.join();
        }
    }
    
    bool isRunning() const { return running_; }

private:
    AILLEEngine& engine_;
    int port_;
    std::string host_;
    std::atomic<bool> running_;
    std::atomic<bool> startup_pending_;
    std::atomic<bool> listener_active_;
    std::mutex lifecycle_mutex_;
    std::thread server_thread_;
    httplib::Server* server_;  // Raw pointer to avoid incomplete type issues
    
    void setupRoutes(httplib::Server& svr);
    bool prepareStart();
    bool runServer();
};

} // namespace AILLE

// Include httplib here if available
// This is a placeholder - the actual implementation will be in a .cpp file
// or httplib.h should be included before this header

#endif // AILLE_REST_API_HPP
