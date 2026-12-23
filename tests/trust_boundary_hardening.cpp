// Throwing checks intentionally remain active with -DNDEBUG in Release builds.
#include "aille.hpp"
#include "include/ailee_finance_governor.hpp"
#include "extensions/aille_unified_runtime.hpp"
#include "extensions/aille_meta_governance.hpp"
#include "extensions/aille_anomaly.hpp"
#include "extensions/aille_stabilizer.hpp"
#include "extensions/aille_sync_adapter.hpp"
#include "extensions/aille_portfolio_constraints.hpp"
#include "extensions/aille_temporal_consistency.hpp"
#include "extensions/aille_delta_v.hpp"
#include "extensions/aille_math.hpp"
#include <functional>
#include <iostream>
#include <limits>
#include <atomic>
#include <stdexcept>
#include <string>
#include <filesystem>
#include <fstream>
#include <cstring>
#include <new>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
constexpr float nan = std::numeric_limits<float>::quiet_NaN();
constexpr float inf = std::numeric_limits<float>::infinity();

void engine_config() {
    float AILLE::AILLEConfig::* fields[] = {
        &AILLE::AILLEConfig::min_confidence_threshold,
        &AILLE::AILLEConfig::grace_confidence_threshold,
        &AILLE::AILLEConfig::sign_agreement_threshold,
        &AILLE::AILLEConfig::fallback_position_scale,
        &AILLE::AILLEConfig::fallback_alpha, &AILLE::AILLEConfig::fallback_beta,
        &AILLE::AILLEConfig::contrarian_oversold_aggressiveness,
        &AILLE::AILLEConfig::max_position_abs,
    };
    for (auto field : fields) for (float value : {nan, inf, -inf}) {
        AILLE::AILLEConfig cfg;
        cfg.*field = value;
        AILLE::AILLEEngine engine(cfg);
        AILLE::ModelSignal signals[] = {{0.1f, 0.9f, 0}, {0.1f, 0.9f, 1}};
        auto decision = engine.makeDecision(signals, 2);
        require(decision.status == AILLE::ERROR_NO_MODELS, "invalid numeric config accepted");
        require(std::isfinite(decision.final_value) && decision.final_value == 0, "invalid config output");
    }
    for (int quorum : {0, 11}) {
        AILLE::AILLEConfig cfg;
        cfg.min_models_required = quorum;
        AILLE::AILLEEngine engine(cfg);
        AILLE::ModelSignal signals[] = {{0.1f, 0.9f, 0}, {0.1f, 0.9f, 1}};
        require(engine.makeDecision(signals, 2).status == AILLE::ERROR_NO_MODELS, "impossible quorum accepted");
    }
}

void engine_fallback() {
    for (bool dynamic : {false, true}) for (float sign : {-1.0f, 1.0f}) {
        AILLE::AILLEConfig cfg;
        cfg.max_position_abs = 0.02f;
        cfg.enable_dynamic_fallback = dynamic;
        AILLE::AILLEEngine engine(cfg);
        AILLE::ModelSignal accepted[] = {{sign * 0.1f, 0.9f, 0}, {sign * 0.1f, 0.9f, 1}};
        require(engine.makeDecision(accepted, 2).status == AILLE::DECISION_VALID, "valid setup rejected");
        // Every rejection route must use the same final hard envelope.
        AILLE::ModelSignal rejected[][2] = {
            {{nan, 0.9f, 0}, {0.1f, 0.9f, 1}},
            {{0.1f, -1.0f, 0}, {0.1f, 0.9f, 1}},
            {{0.1f, 0.0f, 0}, {0.1f, 0.0f, 1}},
            {{0.1f, 0.9f, 0}, {-0.1f, 0.9f, 1}},
            {{0.1f, 0.9f, 0}, {0.1f, 0.9f, 0}},
        };
        for (auto& signals : rejected) {
            auto decision = engine.makeDecision(signals, 2);
            require(decision.fallback_used, "expected fallback route");
            require(std::isfinite(decision.final_value) && std::abs(decision.final_value) <= cfg.max_position_abs,
                    "fallback bypasses hard position cap");
        }
        cfg.max_position_abs = 0.01f;
        engine.setConfig(cfg);
        require(std::abs(engine.makeDecision(rejected[0], 2).final_value) <= cfg.max_position_abs,
                "runtime tightened cap ignored by fallback");
    }
}

void engine_reconfigure() {
    AILLE::AILLEConfig cfg;
    cfg.fallback_window_size = 8;
    cfg.max_signal_age_ns = 0;
    AILLE::AILLEEngine engine(cfg);
    for (int i = 0; i < 7; ++i) {
        const float value = i == 6 ? -0.1f : 0.1f;
        AILLE::ModelSignal signals[] = {{value, 0.9f, 0}, {value, 0.9f, 1}};
        require(engine.makeDecision(signals, 2).status == AILLE::DECISION_VALID, "valid history rejected");
    }
    auto invalid = cfg;
    invalid.fallback_position_scale = inf;
    bool threw = false;
    try { engine.setConfig(invalid); } catch (const std::invalid_argument&) { threw = true; }
    require(threw && engine.getConfig().fallback_position_scale == cfg.fallback_position_scale,
            "invalid config update was not atomic");
    cfg.fallback_window_size = 1;
    engine.setConfig(cfg);
    AILLE::ModelSignal rejected[] = {{nan, 0.9f, 0}};
    require(engine.makeDecision(rejected, 1).final_value < 0, "window shrink lost newest accepted history");
    require(engine.makeDecision(nullptr, 2).status == AILLE::ERROR_NO_MODELS, "null model input not rejected");
}

void sell_governor() {
    ailee::AileeFinanceGovernor governor;
    ailee::RawSellSignals signals;
    signals.position_size = 1000.0;
    signals.trust_score = 0.9;
    signals.feeds = {{"a", 100, 0.95}, {"b", 100, 0.95}};
    for (double value : {double(nan), double(inf), double(-inf), -1.0}) {
        auto bad = signals;
        bad.position_size = value;
        auto decision = governor.evaluateSell(bad);
        require(decision.level == 3 && decision.allowed_sell_amount == 0 && !decision.bullish_mode_active,
                "invalid position became SELL permission");
        bad = signals;
        bad.volatility = value;
        decision = governor.evaluateSell(bad);
        require(decision.level == 3 && std::isfinite(decision.allowed_sell_amount) &&
                decision.allowed_sell_amount <= 100 && !decision.bullish_mode_active,
                "invalid volatility became trusted SELL context");
    }
    auto decision = governor.evaluateSell(signals);
    require(decision.level == 0 && decision.allowed_sell_amount > 799 && decision.allowed_sell_amount < 801,
            "valid SELL changed");

    const double maximum = std::numeric_limits<double>::max();
    for (double confidence : {-maximum, -1e-12, 1.0 + 1e-12, maximum,
                              std::numeric_limits<double>::quiet_NaN(),
                              std::numeric_limits<double>::infinity()}) {
        auto malformed = signals;
        malformed.feeds = {{"a", 100.0, confidence}, {"b", 100.0, confidence}};
        require(governor.evaluateSell(malformed).consensus_score == 0.0,
                "native backend aggregated invalid confidence");
    }

    for (double confidence : {0.0, 1.0}) {
        signals.feeds = {{"a", 100.0, confidence}};
        require(std::abs(governor.evaluateSell(signals).consensus_score - confidence * 0.70) < 1e-12,
                "native single-feed confidence boundary differs from Python contract");
        signals.feeds = {{"a", 100.0, confidence}, {"b", 100.0, confidence}};
        require(governor.evaluateSell(signals).consensus_score == confidence,
                "native multi-feed confidence boundary changed");
    }
}

void unified_evidence() {
    for (float value : {nan, inf, -inf, -1.0f, 1.1f}) for (int field = 0; field < 4; ++field) {
        AILLE::UnifiedRuntimeState state;
        AILLE::UnifiedRuntimeMetrics metrics;
        AILLE::UnifiedRuntimeConfig cfg;
        AILLE::AnomalyAdvisory anomaly;
        anomaly.advisory_active = 1;
        AILLE::MarketStabilizerAdvisory stabilizer;
        stabilizer.risk_elevated = true;
        if (field == 0) cfg.max_allowed_risk = value;
        if (field == 1) stabilizer.dynamic_clamp_limit = value;
        if (field == 2) stabilizer.stabilization_factor = value;
        // Anomaly's documented C++ range is [0,100].
        if (field == 3) anomaly.anomaly_severity = value == 1.1f ? 101.0f : value;
        auto result = AILLE::evaluate_unified_runtime(state, metrics, nullptr, &anomaly, &stabilizer,
                                                     nullptr, nullptr, cfg);
        require(!result.execution_permitted && result.hft_freeze_active && result.recommended_execution_scale == 0,
                "malformed evidence did not lock unified execution");
        require(state.system_status == AILLE::UNIFIED_STATUS_META_LOCKED && state.aggregate_risk_score == 1 &&
                state.systemic_stability_index == 0 && metrics.meta_lock_active,
                "invalid evidence not reflected in finite state/metrics");
    }

    AILLE::UnifiedRuntimeState state;
    AILLE::UnifiedRuntimeMetrics metrics;
    auto missing = AILLE::evaluate_unified_runtime(
        state, metrics, nullptr, nullptr, nullptr, nullptr, nullptr
    );
    require(!missing.execution_permitted && state.execution_ready == 0,
            "missing meta-governance authorization defaulted permissive");
    alignas(AILLE::MetaGovernanceState)
        unsigned char meta_storage[sizeof(AILLE::MetaGovernanceState)];
    std::memset(meta_storage, 0xFF, sizeof(meta_storage));
    auto* default_meta = ::new (static_cast<void*>(meta_storage)) AILLE::MetaGovernanceState;
    require(default_meta->execution_ready == 0,
            "default meta-governance authorization was not initialized to deny");
    state = {};
    metrics = {};
    auto defaulted = AILLE::evaluate_unified_runtime(
        state, metrics, nullptr, nullptr, nullptr, nullptr, default_meta
    );
    require(!defaulted.execution_permitted,
            "default-constructed meta-governance state authorized execution");
    default_meta->~MetaGovernanceState();

    AILLE::MetaGovernanceState malformed_meta{};
    malformed_meta.execution_ready = 2;
    state = {};
    metrics = {};
    auto malformed = AILLE::evaluate_unified_runtime(
        state, metrics, nullptr, nullptr, nullptr, nullptr, &malformed_meta
    );
    require(!malformed.execution_permitted && state.system_status == AILLE::UNIFIED_STATUS_META_LOCKED,
            "unknown meta-governance authorization value was accepted");

    AILLE::MetaGovernanceState meta{};
    meta.execution_ready = 1;
    meta.authorization_cycle_id = 1;
    for (float severity : {0.5f, 0.9f, 1.0f, 80.0f, 80.1f}) {
        state = {};
        metrics = {};
        AILLE::AnomalyAdvisory anomaly;
        anomaly.advisory_active = 1;
        anomaly.anomaly_severity = severity;
        auto result = AILLE::evaluate_unified_runtime(
            state, metrics, nullptr, &anomaly, nullptr, nullptr, &meta
        );
        if (severity <= 80.0f) {
            require(std::abs(result.system_confidence - (1.0f - severity / 100.0f)) < 1e-6f,
                    "anomaly percentage normalization differs from contract");
            require(result.execution_permitted, "sub-threshold anomaly unexpectedly denied authorization");
        } else {
            require(!result.execution_permitted &&
                    result.system_status == AILLE::UNIFIED_STATUS_STRESS_OVERRIDE,
                    "anomaly escalation threshold differs from contract");
        }
    }
}

void bound_governance() {
    AILLE::AILLEEngine engine;
    AILLE::UnifiedRuntimeState state;
    AILLE::UnifiedRuntimeMetrics metrics;
    AILLE::UnifiedRuntimeAdvisory advisory;
    AILLE::UnifiedRuntimeConfig cfg;
    cfg.max_allowed_risk = nan;
    engine.set_unified_runtime_state(&state);
    engine.set_unified_runtime_metrics(&metrics);
    engine.set_unified_runtime_advisory(&advisory);
    engine.set_unified_runtime_config(&cfg);
    AILLE::ModelSignal signals[] = {{0.1f, 0.9f, 0}, {0.1f, 0.9f, 1}};
    auto decision = engine.makeDecision(signals, 2);
    require(!advisory.execution_permitted && decision.status == AILLE::DECISION_VALID &&
            !decision.execution_authorized && decision.final_value != 0,
            "advisory evaluation was conflated with execution authorization");
    // A denial cannot seed the positive fallback history.
    engine.set_unified_runtime_advisory(nullptr);
    signals[0].value = nan;
    require(engine.makeDecision(signals, 2).final_value == 0, "denied decision mutated accepted history");
    signals[0].value = 0.1f;
    AILLE::MarketStabilizerAdvisory stabilizer;
    stabilizer.stabilization_risk_score = 90.0f;
    engine.set_stabilizer_advisory(&stabilizer);
    for (float value : {nan, inf, -inf, -2.0f, 2.0f}) {
        stabilizer.dynamic_clamp_limit = value;
        decision = engine.makeDecision(signals, 2);
        require(decision.fallback_used && decision.final_value == 0, "malformed stabilizer bypassed hard envelope");
    }

    engine.set_stabilizer_advisory(nullptr);
    AILLE::UnifiedRuntimeState authorized_state;
    AILLE::UnifiedRuntimeMetrics authorized_metrics;
    AILLE::UnifiedRuntimeAdvisory authorized_advisory;
    AILLE::UnifiedRuntimeConfig authorized_config;
    AILLE::MetaGovernanceState meta{};
    meta.execution_ready = 1;
    engine.set_unified_runtime_state(&authorized_state);
    engine.set_unified_runtime_metrics(&authorized_metrics);
    engine.set_unified_runtime_advisory(&authorized_advisory);
    engine.set_unified_runtime_config(&authorized_config);
    meta.authorization_cycle_id = engine.nextGovernanceCycleId();
    require(meta.authorization_cycle_id == 1, "initial governance cycle id differs");
    decision = engine.makeDecision(signals, 2, meta);
    require(decision.status == AILLE::DECISION_VALID && decision.execution_authorized,
            "fresh explicit governance authorization not propagated");
    decision = engine.makeDecision(signals, 2, meta);
    require(decision.status == AILLE::DECISION_VALID && !decision.execution_authorized,
            "consumed authorization was reused by a later decision");
    meta.authorization_cycle_id = engine.nextGovernanceCycleId();
    decision = engine.makeDecision(signals, 2, meta);
    require(decision.status == AILLE::DECISION_VALID && decision.execution_authorized,
            "fresh authorization did not recover from an unlatched missing-governance lock");

    meta.authorization_cycle_id = 99;
    decision = engine.makeDecision(signals, 2, meta);
    require(decision.status == AILLE::DECISION_VALID && !decision.execution_authorized &&
            authorized_state.system_status == AILLE::UNIFIED_STATUS_META_LOCKED,
            "stale cycle-bound authorization was accepted");
}

void concurrent_governance() {
    AILLE::AILLEEngine engine;
    AILLE::UnifiedRuntimeState state;
    AILLE::UnifiedRuntimeMetrics metrics;
    AILLE::UnifiedRuntimeAdvisory advisory;
    AILLE::UnifiedRuntimeConfig config;
    engine.set_unified_runtime_state(&state);
    engine.set_unified_runtime_metrics(&metrics);
    engine.set_unified_runtime_advisory(&advisory);
    engine.set_unified_runtime_config(&config);

    AILLE::MetaGovernanceState authorization{};
    authorization.execution_ready = 1;
    authorization.authorization_cycle_id = engine.nextGovernanceCycleId();
    AILLE::ModelSignal signals[] = {{0.1f, 0.9f, 0}, {0.1f, 0.9f, 1}};
    std::atomic<int> ready{0};
    std::atomic<bool> start{false};
    AILLE::Decision decisions[2];
    std::thread workers[2];
    for (int i = 0; i < 2; ++i) {
        workers[i] = std::thread([&, i] {
            ready.fetch_add(1, std::memory_order_release);
            while (!start.load(std::memory_order_acquire)) std::this_thread::yield();
            decisions[i] = engine.makeDecision(signals, 2, authorization);
        });
    }
    while (ready.load(std::memory_order_acquire) != 2) std::this_thread::yield();
    start.store(true, std::memory_order_release);
    for (auto& worker : workers) worker.join();

    const int authorized = static_cast<int>(decisions[0].execution_authorized) +
                           static_cast<int>(decisions[1].execution_authorized);
    require(authorized == 1, "concurrent reuse authorized more than its bound cycle");
    require(decisions[0].status == AILLE::DECISION_VALID &&
            decisions[1].status == AILLE::DECISION_VALID,
            "concurrent advisory decisions were not preserved");
}

void native_governance() {
    AILLE::AssetAllocations allocations{};
    allocations.count=1;
    allocations.allocations[0].allocation=0.5;
    allocations.allocations[0].risk_score=50;
    AILLE::RiskBudget budget{};
    budget.max_portfolio_risk=nan;
    bool rejected=false;
    try { (void)AILLE::apply_portfolio_constraints(allocations, {}, {}, {}, budget); }
    catch (const std::invalid_argument&) { rejected=true; }
    require(rejected, "nonfinite budget bypassed native constraints");
    allocations.count=AILLE::AssetAllocations::MAX_ASSETS+1;
    budget.max_portfolio_risk=25;
    rejected=false;
    try { (void)AILLE::apply_portfolio_constraints(allocations, {}, {}, {}, budget); }
    catch (const std::invalid_argument&) { rejected=true; }
    require(rejected, "oversized native container not rejected");
    AILLE::TemporalStates current{};
    current.count=1;
    current.states[0].prev_allocation=0.5;
    AILLE::TemporalPortfolioState portfolio{};
    AILLE::TemporalResiduals residual{};
    AILLE::TemporalTraceSteps trace{};
    rejected=false;
    try { AILLE::enforce_temporal_consistency({}, current, {}, portfolio, residual, trace, nan); }
    catch (const std::invalid_argument&) { rejected=true; }
    require(rejected && current.states[0].prev_allocation==0.5 && trace.count==0, "temporal failure mutated state");
}

void unified_replay() {
    AILLE::UnifiedRuntimeState state;
    AILLE::UnifiedRuntimeMetrics metrics;
    AILLE::MetaGovernanceState meta{};
    meta.execution_ready=1;
    AILLE::SyncTick tick;
    tick.tick_index=10; tick.timestamp_ns=10;
    meta.authorization_cycle_id=10;
    auto result=AILLE::evaluate_unified_runtime(state, metrics, nullptr,nullptr,nullptr,nullptr,&meta,{},nullptr,&tick);
    require(result.execution_permitted, "fresh synchronized evidence rejected");
    result=AILLE::evaluate_unified_runtime(state, metrics, nullptr,nullptr,nullptr,nullptr,&meta,{},nullptr,&tick);
    require(!result.execution_permitted && result.hft_freeze_active, "native synchronized replay authorized");
    // Native fault state is latched. Explicit state/metrics reset is required.
    tick.tick_index=11; tick.timestamp_ns=11;
    meta.authorization_cycle_id=11;
    result=AILLE::evaluate_unified_runtime(state, metrics, nullptr,nullptr,nullptr,nullptr,&meta,{},nullptr,&tick);
    require(!result.execution_permitted, "native lock reset implicitly");
    state={}; metrics={};
    result=AILLE::evaluate_unified_runtime(state, metrics, nullptr,nullptr,nullptr,nullptr,&meta,{},nullptr,&tick);
    require(result.execution_permitted, "explicit native reset failed");

    AILLE::AILLEEngine engine;
    AILLE::UnifiedRuntimeState engine_state;
    AILLE::UnifiedRuntimeAdvisory engine_advisory;
    AILLE::UnifiedRuntimeConfig engine_config;
    AILLE::SyncTick engine_tick;
    engine_tick.tick_index = 10;
    engine_tick.timestamp_ns = 10;
    engine.set_unified_runtime_state(&engine_state);
    engine.set_unified_runtime_advisory(&engine_advisory);
    engine.set_unified_runtime_config(&engine_config);
    engine.set_sync_tick(&engine_tick);
    meta.authorization_cycle_id = engine.nextGovernanceCycleId();
    AILLE::ModelSignal signals[] = {{0.1f, 0.9f, 0}, {0.1f, 0.9f, 1}};
    auto decision = engine.makeDecision(signals, 2, meta);
    require(decision.execution_authorized == 1, "synchronized authorization without metrics rejected");
    decision = engine.makeDecision(signals, 2, meta);
    require(decision.execution_authorized == 0,
            "replayed synchronized authorization accepted when metrics are unbound");
}

void durable_audit() {
    {
        AILLE::AuditLogger audit;
        AILLE::Decision bad;
        bad.status=AILLE::DECISION_VALID;
        bad.setReasoning("A\x1fsymbol=B");
        bool rejected=false;
        try { audit.logDecision(bad,"C","test"); } catch (const std::invalid_argument&) { rejected=true; }
        require(rejected && audit.getAuditTrailSize()==0,"ambiguous canonical audit text accepted");
        bad.setReasoning("valid");
        bad.num_contributing_models=11;
        rejected=false;
        try { audit.logDecision(bad,"C","test"); } catch (const std::invalid_argument&) { rejected=true; }
        require(rejected && audit.getAuditTrailSize()==0,"unrepresentable contributor evidence truncated");
    }
    const auto path = (std::filesystem::temp_directory_path() /
        ("ailee-durable-"+std::to_string(std::chrono::high_resolution_clock::now().time_since_epoch().count())+".csv")).string();
    AILLE::Decision decision;
    decision.status=AILLE::DECISION_VALID;
    decision.confidence=0.9f;
    decision.final_value=0.1f;
    {
        AILLE::AuditLogger audit(path);
        audit.logDecision(decision,"SPY","test");
        bool rejected=false;
        try { AILLE::AuditLogger concurrent(path); } catch (const std::runtime_error&) { rejected=true; }
        require(rejected,"concurrent durable writer allowed");
    }
    {
        AILLE::AuditLogger recovered(path);
        require(recovered.getAuditTrailSize()==1 && recovered.verifyIntegrity(),"audit restart lost chain");
        recovered.logDecision(decision,"SPY","test");
        decision.final_value=nan;
        bool rejected=false;
        try { recovered.logDecision(decision,"SPY","test"); } catch (const std::invalid_argument&) { rejected=true; }
        require(rejected && recovered.getAuditTrailSize()==2,"malformed audit mutated history");
    }
    {
        std::ofstream broken(path+".journal",std::ios::binary|std::ios::app);
        broken.put('x');
    }
    bool rejected=false;
    try { AILLE::AuditLogger corrupted(path); } catch (const std::runtime_error&) { rejected=true; }
    require(rejected,"torn durable record accepted on restart");
    std::filesystem::remove(path); std::filesystem::remove(path+".journal");

    const auto legacy_path = (std::filesystem::temp_directory_path() /
        ("ailee-legacy-audit-"+std::to_string(std::chrono::high_resolution_clock::now().time_since_epoch().count())+".csv")).string();
    {
        AILLE::AuditRecord legacy_record;
        legacy_record.timestamp_ns = 2;
        legacy_record.decision_id = 1;
        legacy_record.schema_version = AILLE::AUDIT_RECORD_SCHEMA_LEGACY;
        const std::uint8_t legacy_hash[32] = {
            0x40, 0x6c, 0x74, 0xf1, 0xf5, 0x9e, 0x09, 0x73,
            0x77, 0x25, 0x5a, 0xf8, 0x00, 0xbe, 0x9a, 0x40,
            0xa3, 0xf8, 0x1d, 0xef, 0x69, 0xba, 0x83, 0x7a,
            0x74, 0xb2, 0xe3, 0xf1, 0x31, 0x87, 0x35, 0xf1
        };
        std::memcpy(legacy_record.hash, legacy_hash, sizeof(legacy_hash));
        std::ofstream journal(legacy_path + ".journal", std::ios::binary);
        journal << "AILEE-AUDIT-256-V1\n";
        journal.write(reinterpret_cast<const char*>(&legacy_record), sizeof(legacy_record));
        journal.close();
        std::filesystem::permissions(legacy_path + ".journal",
            std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);
        std::ofstream legacy_csv(legacy_path);
        legacy_csv << "timestamp,decision_id,status,final_value,confidence,models_agreed,fallback_used,reasoning,contributing_models,symbol,strategy_id,user_id,hash,prev_hash\n";
    }
    AILLE::Decision authorized_decision;
    authorized_decision.status = AILLE::DECISION_VALID;
    authorized_decision.execution_authorized = 1;
    authorized_decision.confidence = 0.9f;
    authorized_decision.final_value = 0.1f;
    {
        AILLE::AuditLogger legacy(legacy_path);
        require(legacy.getAuditTrailSize() == 1 && legacy.verifyIntegrity(),
                "historical V1 audit chain no longer verifies");
        auto records = legacy.getAuditTrailSnapshot();
        require(records[0].schema_version == AILLE::AUDIT_RECORD_SCHEMA_LEGACY,
                "historical authorization was not preserved as unknown");
        legacy.logDecision(authorized_decision, "SPY", "test");
        records = legacy.getAuditTrailSnapshot();
        require(records[1].execution_authorized == 1 && legacy.verifyIntegrity(),
                "V2 authorization evidence was not included in the hash chain");
    }
    {
        AILLE::AuditLogger recovered(legacy_path);
        const auto records = recovered.getAuditTrailSnapshot();
        require(recovered.getAuditTrailSize() == 2 && recovered.verifyIntegrity() &&
                records[0].schema_version == AILLE::AUDIT_RECORD_SCHEMA_LEGACY &&
                records[1].execution_authorized == 1,
                "mixed legacy/V2 audit recovery lost authorization semantics");
    }
    std::ifstream legacy_csv(legacy_path);
    std::string csv_header;
    std::getline(legacy_csv, csv_header);
    require(csv_header.find("execution_authorized") == std::string::npos,
            "legacy CSV was rewritten in place");
    std::ifstream migrated_csv(legacy_path + ".v2.csv");
    std::string csv_contents((std::istreambuf_iterator<char>(migrated_csv)),
                             std::istreambuf_iterator<char>());
    require(csv_contents.find("record_schema,execution_authorized") != std::string::npos &&
            csv_contents.find(",0,unknown") != std::string::npos &&
            csv_contents.find(",2,true") != std::string::npos,
            "versioned CSV migration did not distinguish historical and current authorization");
    const auto report_path = legacy_path + ".report";
    {
        AILLE::AuditLogger recovered(legacy_path);
        recovered.generateReport(report_path, 0, std::numeric_limits<std::uint64_t>::max());
    }
    std::ifstream report_file(report_path);
    const std::string report_contents((std::istreambuf_iterator<char>(report_file)),
                                      std::istreambuf_iterator<char>());
    require(report_contents.find("Execution authorized:unknown") != std::string::npos &&
            report_contents.find("Execution authorized:true") != std::string::npos,
            "audit report lost historical unknown or current authorization evidence");
    std::filesystem::remove(legacy_path);
    std::filesystem::remove(legacy_path + ".v2.csv");
    std::filesystem::remove(legacy_path + ".journal");
    std::filesystem::remove(report_path);
}

void canonical_math() {
    using namespace AILLE::MathEvidence;
    const auto result=compute_delta_v({1,1,0.1,0.5}, {{0,1,0,3,1},{1,1,0,3,1}});
    require(std::abs(result.delta_v-3*std::exp(0.075))<1e-12,"canonical numerator changed");
    require(trapezoidal_integral({{0,1e308},{1,1e308}})==1e308,"finite trapezoid mean overflowed");
    bool rejected=false;
    try { (void)compute_delta_v({1,1,0,0},{{0,1,0,1,0},{1,1,0,1,1}}); }
    catch (const MathValidationError&) { rejected=true; }
    require(rejected,"nonpositive canonical mass accepted");
    AILLE::Math::HFTSampleTick tick;
    tick.p_input=1; tick.v=1; tick.M=1; tick.dt=0.0001f;
    bool valid=false;
    const auto short_tick=AILLE::Math::calculate_hft_delta_v(1,1,0,0,&tick,1,1e-6f,&valid);
    require(valid && std::abs(short_tick-0.0001f)<1e-9,"legacy dt parity failed");
    tick.M=0;
    const auto malformed=AILLE::Math::calculate_hft_delta_v(1,1,0,0,&tick,1,1e-6f,&valid);
    require(!valid && malformed==0,"legacy invalid numeric evidence promoted");
}

void concurrent_audit_snapshot() {
    AILLE::AuditLogger logger;
    AILLE::Decision decision;
    decision.status = AILLE::DECISION_VALID;
    decision.final_value = 0.1f;
    decision.confidence = 0.5f;

    constexpr int writer_count = 4;
    constexpr int writes_per_thread = 250;
    std::atomic<int> writers_remaining{writer_count};
    std::atomic<bool> invalid_snapshot{false};
    std::vector<std::thread> writers;
    writers.reserve(writer_count);
    for (int writer = 0; writer < writer_count; ++writer) {
        writers.emplace_back([&]() {
            for (int i = 0; i < writes_per_thread; ++i) {
                logger.logDecision(decision, "TEST", "snapshot");
            }
            writers_remaining.fetch_sub(1, std::memory_order_release);
        });
    }

    std::thread reader([&]() {
        while (writers_remaining.load(std::memory_order_acquire) != 0) {
            const auto snapshot = logger.getAuditTrailSnapshot();
            for (size_t i = 0; i < snapshot.size(); ++i) {
                if (snapshot[i].decision_id != i + 1) {
                    invalid_snapshot.store(true, std::memory_order_relaxed);
                    return;
                }
            }
        }
    });

    for (auto& writer : writers) writer.join();
    reader.join();

    const auto snapshot = logger.getAuditTrailSnapshot();
    require(!invalid_snapshot.load(std::memory_order_relaxed),
            "concurrent audit snapshot observed a partial or reordered trail");
    require(snapshot.size() == writer_count * writes_per_thread &&
            logger.verifyIntegrity(),
            "concurrent audit append/read lost or corrupted records");
}
}

int main(int argc, char** argv) {
    const std::pair<const char*, std::function<void()>> tests[] = {
        {"engine_config", engine_config}, {"engine_fallback", engine_fallback},
        {"engine_reconfigure", engine_reconfigure}, {"sell_governor", sell_governor},
        {"unified_evidence", unified_evidence},
        {"bound_governance", bound_governance},
        {"concurrent_governance", concurrent_governance},
        {"native_governance", native_governance}, {"unified_replay", unified_replay},
        {"durable_audit", durable_audit}, {"audit_snapshot", concurrent_audit_snapshot},
        {"canonical_math", canonical_math},
    };
    int failed = 0;
    for (const auto& [name, run] : tests) if (argc == 1 || std::string(argv[1]) == name) {
        try { run(); std::cout << name << " passed\n"; }
        catch (const std::exception& error) { ++failed; std::cerr << name << ": " << error.what() << '\n'; }
    }
    return failed ? 1 : 0;
}
