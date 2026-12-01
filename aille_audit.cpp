/*
 * AILLE Audit & Compliance Layer
 * Cryptographic logging and regulatory reporting
 *
 * Copyright (c) Don Michael Feeney Jr.
 * Licensed under the MIT License.
 *
 * Provides immutable audit trail for all AILLE decisions
 * Compatible with SEC, EU AI Act, and MiFID II requirements
 */

#include "aille.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <cstring>   // Required for std::memcpy, std::memset, strnlen
#include <algorithm> // Required for std::min
#include <filesystem>
#include <locale>
#if !defined(_WIN32)
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace AILLE {

// ============================================================================
// HELPERS FOR ARRAY/STRING CONVERSION & CRYPTO
// ============================================================================
namespace {

// Packed audit records reserve 32 bytes for the full SHA-256 digest, not
// a truncated, NUL-terminated copy of its 64-character hexadecimal text.
template <size_t N>
std::string digestToHex(const uint8_t (&src)[N]) {
    static_assert(N == 32);
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (uint8_t byte : src) out << std::setw(2) << static_cast<unsigned int>(byte);
    return out.str();
}

template <size_t N>
void copyDigestToBuffer(uint8_t (&dest)[N], const std::string& hex) {
    static_assert(N == 32);
    if (hex.size() != N * 2) throw std::runtime_error("Invalid SHA-256 digest length");
    for (size_t i = 0; i < N; ++i) {
        dest[i] = static_cast<uint8_t>(std::stoul(hex.substr(i * 2, 2), nullptr, 16));
    }
}

std::string previousDigestToString(const AuditRecord& record) {
    // Keep the established CSV/canonical genesis marker. All later links use
    // full digest text, including any zero bytes in the binary representation.
    if (record.decision_id == 1 &&
        std::all_of(std::begin(record.prev_hash), std::end(record.prev_hash),
                    [](uint8_t byte) { return byte == 0; })) {
        return "0000000000000000";
    }
    return digestToHex(record.prev_hash);
}

// Convert raw buffer back to a std::string for easy comparison and streaming
template <size_t N>
std::string bufferToString(const uint8_t (&src)[N]) {
    return std::string(reinterpret_cast<const char*>(src), ::strnlen(reinterpret_cast<const char*>(src), N));
}

template <size_t N>
std::string bufferToString(const char (&src)[N]) {
    return std::string(src, ::strnlen(src, N));
}

// Safely copy a std::string into a raw uint8_t or char array
template <size_t N>
void copyStringToBuffer(uint8_t (&dest)[N], const std::string& src) {
    std::memset(dest, 0, N);
    std::memcpy(dest, src.data(), std::min(N - 1, src.size()));
}

template <size_t N>
void copyStringToBuffer(char (&dest)[N], const std::string& src) {
    std::memset(dest, 0, N);
    std::memcpy(dest, src.data(), std::min(N - 1, src.size()));
}

// Safely copy one raw array buffer directly to another raw array buffer
template <size_t N, size_t M>
void copyBufferToBuffer(uint8_t (&dest)[N], const uint8_t (&src)[M]) {
    std::memset(dest, 0, N);
    std::memcpy(dest, src, std::min(N, M));
}

template <size_t N, size_t M>
void copyBufferToBuffer(char (&dest)[N], const char (&src)[M]) {
    std::memset(dest, 0, N);
    std::memcpy(dest, src, std::min(N, M));
}

// Internal cryptographic rotation helper
inline uint32_t internalRotateRight(uint32_t value, uint32_t bits) {
    return (value >> bits) | (value << (32 - bits));
}

// Internal cryptographic SHA-256 implementation
std::string internalSha256(const std::string& input) {
    static constexpr std::array<uint32_t, 64> k = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
        0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
        0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
        0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
        0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
        0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
        0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
        0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
        0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
    };

    std::array<uint32_t, 8> h = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };

    std::vector<uint8_t> data(input.begin(), input.end());
    uint64_t bit_len = static_cast<uint64_t>(data.size()) * 8;
    data.push_back(0x80);
    while ((data.size() % 64) != 56) {
        data.push_back(0);
    }
    for (int i = 7; i >= 0; --i) {
        data.push_back(static_cast<uint8_t>((bit_len >> (i * 8)) & 0xff));
    }

    for (size_t chunk = 0; chunk < data.size(); chunk += 64) {
        std::array<uint32_t, 64> w{};
        for (size_t i = 0; i < 16; ++i) {
            size_t idx = chunk + i * 4;
            w[i] = (static_cast<uint32_t>(data[idx]) << 24)
                | (static_cast<uint32_t>(data[idx + 1]) << 16)
                | (static_cast<uint32_t>(data[idx + 2]) << 8)
                | static_cast<uint32_t>(data[idx + 3]);
        }
        for (size_t i = 16; i < 64; ++i) {
            uint32_t s0 = internalRotateRight(w[i - 15], 7) ^
                          internalRotateRight(w[i - 15], 18) ^
                          (w[i - 15] >> 3);
            uint32_t s1 = internalRotateRight(w[i - 2], 17) ^
                          internalRotateRight(w[i - 2], 19) ^
                          (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }

        uint32_t a = h[0];
        uint32_t b = h[1];
        uint32_t c = h[2];
        uint32_t d = h[3];
        uint32_t e = h[4];
        uint32_t f = h[5];
        uint32_t g = h[6];
        uint32_t hh = h[7];

        for (size_t i = 0; i < 64; ++i) {
            uint32_t s1 = internalRotateRight(e, 6) ^ internalRotateRight(e, 11) ^ internalRotateRight(e, 25);
            uint32_t ch = (e & f) ^ (~e & g);
            uint32_t temp1 = hh + s1 + ch + k[i] + w[i];
            uint32_t s0 = internalRotateRight(a, 2) ^ internalRotateRight(a, 13) ^ internalRotateRight(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t temp2 = s0 + maj;

            hh = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }

        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
        h[5] += f;
        h[6] += g;
        h[7] += hh;
    }

    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (uint32_t value : h) {
        out << std::setw(8) << value;
    }
    return out.str();
}

} // anonymous namespace

// ============================================================================
// AUDIT LOGGER METHOD IMPLEMENTATIONS
// ============================================================================

// Implementation matches header's non-const declaration to keep build passing
uint32_t AuditLogger::rotateRight(uint32_t value, uint32_t bits) {
    return internalRotateRight(value, bits);
}

// Implementation matches header's non-const declaration to keep build passing
std::string AuditLogger::sha256(const std::string& input) {
    return internalSha256(input);
}

std::string AuditLogger::serializeRecord(const AuditRecord& record) const {
    if (record.schema_version != AUDIT_RECORD_SCHEMA_LEGACY &&
        record.schema_version != AUDIT_RECORD_SCHEMA_AUTHORIZATION) {
        throw std::invalid_argument("Unsupported audit record schema");
    }
    if ((record.schema_version == AUDIT_RECORD_SCHEMA_LEGACY && record.execution_authorized != 0) ||
        (record.schema_version == AUDIT_RECORD_SCHEMA_AUTHORIZATION && record.execution_authorized > 1)) {
        throw std::invalid_argument("Invalid audit authorization evidence");
    }
    const auto safe_text = [](const char* text, std::size_t size) {
        for (std::size_t i=0; i<strnlen(text,size); ++i) {
            const auto value=static_cast<unsigned char>(text[i]);
            if (value<32 || value==127) throw std::invalid_argument("Control character in canonical audit evidence");
        }
    };
    safe_text(record.reasoning,sizeof(record.reasoning)); safe_text(record.symbol,sizeof(record.symbol));
    safe_text(record.strategy_id,sizeof(record.strategy_id)); safe_text(record.user_id,sizeof(record.user_id));
    std::ostringstream ss;
    ss.imbue(std::locale::classic());
    ss << "timestamp_ns=" << record.timestamp_ns << '\x1f'
       << "decision_id=" << record.decision_id << '\x1f'
       << "status=" << static_cast<int>(record.status) << '\x1f'
       << "final_value=" << std::setprecision(10) << record.final_value << '\x1f'
       << "confidence=" << std::setprecision(10) << record.confidence << '\x1f'
       << "models_agreed=" << record.models_agreed << '\x1f'
       << "fallback_used=" << (record.fallback_used ? "1" : "0") << '\x1f';
    if (record.schema_version == AUDIT_RECORD_SCHEMA_AUTHORIZATION) {
        ss << "record_schema=2\x1f"
           << "execution_authorized=" << static_cast<unsigned int>(record.execution_authorized) << '\x1f';
    }
    ss << "reasoning=" << std::string(record.reasoning, strnlen(record.reasoning, sizeof(record.reasoning))) << '\x1f'
       << "symbol=" << std::string(record.symbol, strnlen(record.symbol, sizeof(record.symbol))) << '\x1f'
       << "strategy_id=" << std::string(record.strategy_id, strnlen(record.strategy_id, sizeof(record.strategy_id))) << '\x1f'
       << "user_id=" << std::string(record.user_id, strnlen(record.user_id, sizeof(record.user_id))) << '\x1f'
       << "prev_hash=" << previousDigestToString(record) << '\x1f'
       << "contributing_models=";
       
    for (size_t i = 0; i < 10; ++i) {
        if (i > 0) ss << ",";
        ss << record.contributing_models[i];
    }
    return ss.str();
}

// Uses the internal SHA-256 logic so we don't violate const-guarantees
std::string AuditLogger::computeHash(const AuditRecord& record) const {
    return internalSha256(serializeRecord(record));
}

std::string AuditLogger::getTimestamp(uint64_t ns) const {
    time_t seconds = ns / 1000000000ULL;
    struct tm timeinfo;
#if defined(_WIN32)
    gmtime_s(&timeinfo, &seconds);
#else
    gmtime_r(&seconds, &timeinfo);
#endif
    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
    return std::string(buffer);
}

std::string AuditLogger::csvEscape(const std::string& value) const {
    std::string escaped = "\"";
    for (char c : value) {
        if (c == '"') {
            escaped += "\"\"";
        } else {
            escaped += c;
        }
    }
    escaped += "\"";
    return escaped;
}

std::string AuditLogger::statusToString(DecisionStatus status) const {
    switch (status) {
        case DECISION_VALID: return "VALID";
        case REJECTED_LOW_CONFIDENCE: return "REJECTED_CONFIDENCE";
        case REJECTED_NO_CONSENSUS: return "REJECTED_CONSENSUS";
        case FALLBACK_ACTIVATED: return "FALLBACK";
        case ERROR_NO_MODELS: return "ERROR_NO_MODELS";
        default: return "UNKNOWN";
    }
}

void AuditLogger::writeCsvRecord(const AuditRecord& record) {
    std::ostringstream model_list;
    model_list << "[";
    for (size_t i = 0; i < 10; ++i) {
        if (i > 0) model_list << ",";
        model_list << record.contributing_models[i];
    }
    model_list << "]";

    log_file << getTimestamp(record.timestamp_ns) << ","
             << record.decision_id << ","
             << statusToString(record.status) << ","
             << record.final_value << ","
             << record.confidence << ","
             << record.models_agreed << ","
             << (record.fallback_used ? "true" : "false") << ","
             << csvEscape(record.reasoning) << ","
             << csvEscape(model_list.str()) << ","
             << csvEscape(record.symbol) << ","
             << csvEscape(record.strategy_id) << ","
             << csvEscape(record.user_id) << ","
             << digestToHex(record.hash) << ","
             << previousDigestToString(record) << ","
             << static_cast<unsigned int>(record.schema_version) << ","
             << (record.schema_version == AUDIT_RECORD_SCHEMA_LEGACY
                     ? "unknown"
                     : (record.execution_authorized == 1 ? "true" : "false"))
             << "\n";
}

// Constructors & Destructors
AuditLogger::AuditLogger() : next_decision_id(1) {
    std::memset(last_hash, 0, sizeof(last_hash));
}

AuditLogger::AuditLogger(const std::string& log_filename) 
    : next_decision_id(1) {
    std::memset(last_hash, 0, sizeof(last_hash));
    if (!open(log_filename)) throw std::runtime_error("Cannot open verified durable audit journal");
}

AuditLogger::~AuditLogger() {
    close();
}

bool AuditLogger::open(const std::string& filename) {
    std::lock_guard<std::recursive_mutex> lock(audit_mtx_);
    persistence_required_ = true;
    if (log_file.is_open() || audit_fd_ >= 0 || !audit_trail.empty()) return false;
#if defined(_WIN32)
    (void)filename;
    return false;
#else
    const auto path = filename + ".journal";
    const bool existed = std::filesystem::exists(path);
    if (std::filesystem::is_symlink(filename) ||
        (std::filesystem::exists(filename) && !std::filesystem::is_regular_file(filename))) return false;
    int fd = ::open(path.c_str(), O_RDWR|O_CREAT|O_CLOEXEC|O_NOFOLLOW, 0600);
    if (fd < 0) return false;
    struct Descriptor { int fd; ~Descriptor() { if(fd>=0) ::close(fd); } } owned{fd};
    struct stat info{};
    const auto fail = [&]() { audit_trail.clear(); next_decision_id=1; std::memset(last_hash,0,sizeof(last_hash)); return false; };
    if (::fstat(fd,&info) || !S_ISREG(info.st_mode) || info.st_uid != ::geteuid() ||
        (info.st_mode & 0077) || info.st_nlink != 1 || ::flock(fd,LOCK_EX|LOCK_NB)) return fail();
    if (info.st_size > 64*1024*1024) return fail();
    constexpr char header[] = "AILEE-AUDIT-256-V1\n";
    if (info.st_size == 0) {
        // Legacy CSV is lossy and cannot reconstruct canonical evidence.
        if (std::filesystem::exists(filename) && std::filesystem::file_size(filename)) return fail();
        if (::write(fd,header,sizeof(header)-1) != sizeof(header)-1 || ::fsync(fd)) return fail();
        if (!existed) {
            auto parent=std::filesystem::path(path).parent_path();
            int dir=::open((parent.empty()?std::filesystem::path("."):parent).c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC);
            if (dir<0) return fail();
            const int result=::fsync(dir); ::close(dir);
            if (result) return fail();
        }
    } else {
        char actual[sizeof(header)-1];
        if (::read(fd,actual,sizeof(actual)) != sizeof(actual) || std::memcmp(actual,header,sizeof(actual))) return fail();
        while (true) {
            AuditRecord record;
            const auto bytes=::read(fd,&record,sizeof(record));
            if (bytes==0) break;
            if (bytes!=sizeof(record)) return fail();
            const auto* raw=reinterpret_cast<const unsigned char*>(&record);
            int status=0; std::memcpy(&status,raw+offsetof(AuditRecord,status),sizeof(status));
            if (status<DECISION_VALID || status>ERROR_NO_MODELS || raw[offsetof(AuditRecord,fallback_used)]>1 ||
                !std::isfinite(record.final_value) || !std::isfinite(record.confidence) ||
                record.decision_id!=audit_trail.size()+1) return fail();
            if (record.schema_version == AUDIT_RECORD_SCHEMA_LEGACY) {
                if (record.execution_authorized != 0 ||
                    !std::all_of(std::begin(record._reserved_padding), std::end(record._reserved_padding),
                                 [](std::uint8_t value) { return value == 0; })) return fail();
            } else if (record.schema_version == AUDIT_RECORD_SCHEMA_AUTHORIZATION) {
                if (record.execution_authorized > 1 ||
                    ((record.status != DECISION_VALID || record.fallback_used) &&
                     record.execution_authorized != 0) ||
                    !std::all_of(std::begin(record._reserved_padding), std::end(record._reserved_padding),
                                 [](std::uint8_t value) { return value == 0; })) return fail();
            } else {
                return fail();
            }
            audit_trail.push_back(record);
        }
        if (!verifyIntegrity()) return fail();
        next_decision_id=audit_trail.size()+1;
        if (!audit_trail.empty()) copyBufferToBuffer(last_hash,audit_trail.back().hash);
    }
    constexpr char legacy_csv_header[] =
        "timestamp,decision_id,status,final_value,confidence,models_agreed,fallback_used,reasoning,contributing_models,symbol,strategy_id,user_id,hash,prev_hash";
    constexpr char current_csv_header[] =
        "timestamp,decision_id,status,final_value,confidence,models_agreed,fallback_used,reasoning,contributing_models,symbol,strategy_id,user_id,hash,prev_hash,record_schema,execution_authorized";
    std::string csv_path = filename;
    if (std::filesystem::exists(filename) && std::filesystem::file_size(filename) > 0) {
        std::ifstream existing_csv(filename);
        std::string existing_header;
        if (!existing_csv.is_open() || !std::getline(existing_csv, existing_header)) return fail();
        if (existing_header == legacy_csv_header) {
            csv_path = filename + ".v2.csv";
        } else if (existing_header != current_csv_header) {
            return fail();
        }
    }
    if (std::filesystem::is_symlink(csv_path) ||
        (std::filesystem::exists(csv_path) && !std::filesystem::is_regular_file(csv_path))) return fail();
    log_file.open(csv_path, std::ios::trunc);
    if (!log_file.is_open()) return fail();
    log_file << current_csv_header << "\n";
    for (const auto& record : audit_trail) writeCsvRecord(record);
    log_file.flush();
    if (!log_file) {
        log_file.close();
        return fail();
    }
    log_file.close();
    log_file.open(csv_path, std::ios::app);
    if (!log_file.is_open()) return fail();
    audit_fd_=fd;
    owned.fd=-1;
    return true;
#endif
}

void AuditLogger::close() {
    std::lock_guard<std::recursive_mutex> lock(audit_mtx_);
    if (log_file.is_open()) log_file.close();
#if !defined(_WIN32)
    if (audit_fd_>=0) ::close(audit_fd_);
#endif
    audit_fd_=-1;
}

void AuditLogger::logDecision(const Decision& decision,
                             const std::string& symbol,
                             const std::string& strategy_id,
                             const std::string& user_id) {
    std::lock_guard<std::recursive_mutex> lock(audit_mtx_);
    if (persistence_required_ && audit_fd_ < 0) throw std::runtime_error("Durable audit unavailable");
    if (!std::isfinite(decision.final_value) || !std::isfinite(decision.confidence) ||
        decision.confidence < 0 || decision.confidence > 1 || decision.models_agreed < 0 ||
        decision.models_agreed > AILLE_MAX_MODELS || decision.num_contributing_models > 10 ||
        decision.status < DECISION_VALID || decision.status > ERROR_NO_MODELS ||
        decision.execution_authorized > 1 ||
        ((decision.status != DECISION_VALID || decision.fallback_used) && decision.execution_authorized != 0))
        throw std::invalid_argument("Invalid numeric audit evidence");
    if (audit_fd_ >= 0 && next_decision_id > (64*1024*1024-32)/sizeof(AuditRecord))
        throw std::runtime_error("Audit journal capacity reached; archive and rotate explicitly");
    
    AuditRecord record;
    record.timestamp_ns = decision.timestamp_ns;
    record.decision_id = next_decision_id;
    record.status = decision.status;
    record.final_value = decision.final_value;
    record.confidence = decision.confidence;
    record.models_agreed = decision.models_agreed;
    record.fallback_used = decision.fallback_used;
    record.schema_version = AUDIT_RECORD_SCHEMA_AUTHORIZATION;
    record.execution_authorized = decision.execution_authorized;
    
    std::memset(record.reasoning, 0, sizeof(record.reasoning));
    std::memcpy(record.reasoning, decision.reasoning, std::min(strnlen(decision.reasoning, sizeof(decision.reasoning)), sizeof(record.reasoning) - 1));

    std::memset(record.symbol, 0, sizeof(record.symbol));
    std::memcpy(record.symbol, symbol.c_str(), std::min(symbol.size(), sizeof(record.symbol) - 1));

    std::memset(record.strategy_id, 0, sizeof(record.strategy_id));
    std::memcpy(record.strategy_id, strategy_id.c_str(), std::min(strategy_id.size(), sizeof(record.strategy_id) - 1));

    std::memset(record.user_id, 0, sizeof(record.user_id));
    std::memcpy(record.user_id, user_id.c_str(), std::min(user_id.size(), sizeof(record.user_id) - 1));

    std::memcpy(record.contributing_models, decision.contributing_models, sizeof(record.contributing_models));
    
    copyBufferToBuffer(record.prev_hash, last_hash);
    copyDigestToBuffer(record.hash, computeHash(record));
    audit_trail.reserve(audit_trail.size()+1);
#if !defined(_WIN32)
    if (audit_fd_ >= 0 && (::write(audit_fd_, &record, sizeof(record)) != sizeof(record) || ::fsync(audit_fd_) != 0)) {
        close();
        throw std::runtime_error("Audit persistence failed; reopen and reconcile");
    }
#endif
    audit_trail.push_back(record);
    ++next_decision_id;
    copyBufferToBuffer(last_hash, record.hash);
    
    if (log_file.is_open()) {
        writeCsvRecord(record);
        
        log_file.flush();
        if (!log_file) throw std::runtime_error("Audit CSV export failed; journal is authoritative");
    }
}

bool AuditLogger::verifyIntegrity() const {
    std::lock_guard<std::recursive_mutex> lock(audit_mtx_);
    if (audit_trail.empty()) return true;

    std::string expected_prev_hash = "0000000000000000";

    for (const auto& record : audit_trail) {
        if ((record.schema_version == AUDIT_RECORD_SCHEMA_AUTHORIZATION &&
             (record.execution_authorized > 1 ||
              ((record.status != DECISION_VALID || record.fallback_used) && record.execution_authorized != 0))) ||
            (record.schema_version == AUDIT_RECORD_SCHEMA_LEGACY && record.execution_authorized != 0)) {
            return false;
        }
        if (previousDigestToString(record) != expected_prev_hash) {
            return false;
        }
        try {
            if (digestToHex(record.hash) != computeHash(record)) return false;
        } catch (const std::exception&) { return false; }
        expected_prev_hash = digestToHex(record.hash);
    }

    return true;
}

void AuditLogger::generateReport(const std::string& output_file,
                                uint64_t start_ns, uint64_t end_ns) const {
    std::lock_guard<std::recursive_mutex> lock(audit_mtx_);
    
    std::ofstream report(output_file);
    if (!report.is_open()) return;
    
    report << "AILLE Framework - Regulatory Compliance Report\n";
    report << "==============================================\n\n";
    report << "Report Period: " << getTimestamp(start_ns) 
           << " to " << getTimestamp(end_ns) << "\n\n";
    
    int total_decisions = 0;
    int valid_decisions = 0;
    int fallback_activations = 0;
    int rejected_confidence = 0;
    int rejected_consensus = 0;
    
    for (const auto& record : audit_trail) {
        if (record.timestamp_ns >= start_ns && record.timestamp_ns <= end_ns) {
            total_decisions++;
            
            if (record.status == DECISION_VALID) valid_decisions++;
            if (record.fallback_used) fallback_activations++;
            if (record.status == REJECTED_LOW_CONFIDENCE) rejected_confidence++;
            if (record.status == REJECTED_NO_CONSENSUS) rejected_consensus++;
        }
    }
    
    report << "Total Decisions: " << total_decisions << "\n";
    report << "Valid Decisions: " << valid_decisions << " ("
           << (total_decisions > 0 ? (100.0f * valid_decisions / total_decisions) : 0.0f)
           << "%)\n";
    report << "Fallback Activations: " << fallback_activations << " ("
           << (total_decisions > 0 ? (100.0f * fallback_activations / total_decisions) : 0.0f)
           << "%)\n";
    report << "Rejected (Confidence): " << rejected_confidence << "\n";
    report << "Rejected (Consensus): " << rejected_consensus << "\n\n";
    
    report << "Audit Trail Integrity: " 
           << (verifyIntegrity() ? "VERIFIED" : "COMPROMISED") << "\n\n";
    
    report << "Detailed Log:\n";
    report << "-------------\n";
    for (const auto& record : audit_trail) {
        if (record.timestamp_ns >= start_ns && record.timestamp_ns <= end_ns) {
            report << getTimestamp(record.timestamp_ns) << " | "
                   << "ID:" << record.decision_id << " | "
                   << statusToString(record.status) << " | "
                   << "Value:" << record.final_value << " | "
                   << "Conf:" << record.confidence << " | "
                   << "Execution authorized:"
                   << (record.schema_version == AUDIT_RECORD_SCHEMA_LEGACY
                           ? "unknown"
                           : (record.execution_authorized == 1 ? "true" : "false"))
                   << " | "
                   << record.reasoning << "\n";
        }
    }
    
    report.close();
}

size_t AuditLogger::getAuditTrailSize() const {
    std::lock_guard<std::recursive_mutex> lock(audit_mtx_);
    return audit_trail.size();
}

const std::vector<AuditRecord>& AuditLogger::getAuditTrail() const {
    return audit_trail;
}

std::vector<AuditRecord> AuditLogger::getAuditTrailSnapshot() const {
    std::lock_guard<std::recursive_mutex> lock(audit_mtx_);
    return audit_trail;
}

} // namespace AILLE
