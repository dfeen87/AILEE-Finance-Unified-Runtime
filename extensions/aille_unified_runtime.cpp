#include <limits>
/*
 * AILLE Framework - Unified Cohesive Runtime & Resiliency Engine (Layer 19) Implementation
 * AI-Load Integrity and Layered Evaluation
 *
 * Master deterministic runtime orchestrator tying together all 18 layers into a single
 * allocator-free, cache-aligned master execution cycle with sub-microsecond latency SLAs
 * and fail-closed multi-layer fault escalation.
 *
 * Version Tag: UNIFIED_RUNTIME_V1
 * Copyright (c) Don Michael Feeney Jr.
 * Licensed under the MIT License.
 */

#include "aille_unified_runtime.hpp"
#include "aille_wnfs.hpp"
#include "aille_anomaly.hpp"
#include "aille_stress_regime_override.hpp"
#include "aille_meta_governance.hpp"
#include "aille_sync_adapter.hpp"

namespace AILLE {

[[nodiscard]] UnifiedRuntimeAdvisory evaluate_unified_runtime(
    UnifiedRuntimeState& state,
    UnifiedRuntimeMetrics& metrics,
    const WNFSAdvisory* wnfs_adv,
    const AnomalyAdvisory* anomaly_adv,
    const MarketStabilizerAdvisory* MSGAM_adv,
    const StressPortfolioState* stress_state,
    const MetaGovernanceState* meta_state,
    const UnifiedRuntimeConfig& config,
    const SafetyState* safety,
    const SyncTick* sync_tick
) noexcept {
    UnifiedRuntimeAdvisory advisory;
    state.execution_ready = 0;
    if (state.system_status == UNIFIED_STATUS_META_LOCKED && state.fault_escalated == 0) {
        state.system_status = UNIFIED_STATUS_NOMINAL;
    }

    // Supplied malformed evidence is a fault, never a healthy default. Check
    // before arithmetic and before a bad upper bound can reach std::clamp.
    const auto bounded = [](float value, float maximum) {
        return std::isfinite(value) && value >= 0.0f && value <= maximum;
    };
    const bool invalid_evidence =
        !bounded(config.max_allowed_risk, 1.0f) || !bounded(config.min_stability_threshold, 1.0f) ||
        config.enforce_strict_lock > 1 || config.auto_escalate_faults > 1 ||
        (anomaly_adv && (!bounded(anomaly_adv->anomaly_severity, 100.0f) || anomaly_adv->advisory_active > 1)) ||
        (MSGAM_adv && (!bounded(MSGAM_adv->dynamic_clamp_limit, 1.0f) ||
                       !bounded(MSGAM_adv->stabilization_factor, 1.0f))) ||
        (stress_state && stress_state->stress_level > static_cast<std::uint8_t>(StressMode::CRISIS));

    // 0. Strict Monotonic Sequence & Order Validation
    const auto max_sequence = std::numeric_limits<std::uint64_t>::max();
    bool sequence_violation = state.cycle_sequence_id == max_sequence || metrics.total_cycles_processed == max_sequence;
    if (metrics.total_cycles_processed > 0 && state.cycle_sequence_id < metrics.total_cycles_processed) {
        sequence_violation = true;
    }
    if (sync_tick &&
        ((sync_tick->tick_index > 0 && sync_tick->tick_index <= state.cycle_sequence_id) ||
         (sync_tick->timestamp_ns > 0 && state.timestamp_ns > 0 &&
          sync_tick->timestamp_ns <= state.timestamp_ns))) {
        sequence_violation = true;
    }
    std::uint64_t next_sequence = sequence_violation ? state.cycle_sequence_id :
        std::max(state.cycle_sequence_id + 1, metrics.total_cycles_processed + 1);
    const std::uint64_t expected_cycle_id =
        (sync_tick && sync_tick->tick_index > 0) ? sync_tick->tick_index : next_sequence;
    const bool invalid_meta_authorization = meta_state && meta_state->execution_ready > 1;
    const bool meta_authorized_for_cycle = meta_state && meta_state->execution_ready == 1 &&
        meta_state->authorization_cycle_id != 0 &&
        meta_state->authorization_cycle_id == expected_cycle_id;
    state.cycle_sequence_id = expected_cycle_id;
    state.timestamp_ns = (sync_tick && sync_tick->timestamp_ns > 0) ? sync_tick->timestamp_ns : std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::high_resolution_clock::now().time_since_epoch()
    ).count();

    // 1. Hardware / Safety State Check
    if ((safety && (safety->kill_switch || safety->hardware_fault)) || sequence_violation ||
        invalid_evidence || invalid_meta_authorization) {
        state.system_status = UNIFIED_STATUS_META_LOCKED;
        state.resiliency_mode = UNIFIED_RESILIENCY_FAIL_CLOSED;
        state.execution_ready = 0;
        state.fault_escalated = 1;
        state.aggregate_risk_score = 1.0f;
        state.systemic_stability_index = 0.0f;

        advisory.system_confidence = 0.0f;
        advisory.recommended_execution_scale = 0.0f;
        advisory.resilience_factor = 0.0f;
        advisory.system_status = UNIFIED_STATUS_META_LOCKED;
        advisory.execution_permitted = 0;
        advisory.hft_freeze_active = 1;

        metrics.meta_lock_active = 1;
        metrics.max_observed_risk = 1.0f;
        metrics.min_observed_stability = 0.0f;
        metrics.total_fault_escalations++;
        if (metrics.total_cycles_processed != max_sequence) metrics.total_cycles_processed++;
        return advisory;
    }

    // 2. Evaluate Streaming Transport Integrity (Layer 18 - WNFS)
    bool wnfs_fault = false;
    if (wnfs_adv) {
        if (wnfs_adv->stream_degraded) {
            metrics.stream_degraded = 1;
            state.system_status = UNIFIED_STATUS_DEGRADED;
            advisory.hft_freeze_active = 1;
            advisory.system_confidence *= 0.5f;
            advisory.recommended_execution_scale *= 0.5f;
        }
        if (wnfs_adv->trigger_stress_escalation || wnfs_adv->hft_freeze_required) {
            wnfs_fault = true;
            advisory.hft_freeze_active = 1;
        }
    }

    // 3. Evaluate Anomaly Detection (Layer 16)
    bool anomaly_fault = false;
    if (anomaly_adv) {
        if (anomaly_adv->advisory_active) {
            state.system_status = UNIFIED_STATUS_DEGRADED;
            float anomaly_penalty = std::clamp(anomaly_adv->anomaly_severity / 100.0f, 0.0f, 0.8f);
            advisory.system_confidence *= (1.0f - anomaly_penalty);
            advisory.recommended_execution_scale *= (1.0f - anomaly_penalty);
            if (anomaly_adv->anomaly_severity > 80.0f) {
                anomaly_fault = true;
            }
        }
    }

    // 4. Evaluate MSGAM Market Stabilizer (Layer 7.9)
    if (MSGAM_adv) {
        if (MSGAM_adv->risk_elevated || MSGAM_adv->governor_active) {
            advisory.recommended_execution_scale *= MSGAM_adv->stabilization_factor;
            advisory.recommended_execution_scale = std::clamp(
                advisory.recommended_execution_scale, 0.0f, MSGAM_adv->dynamic_clamp_limit
            );
        }
    }

    // 5. Evaluate Stress Regime Override (Layer 13) & Fault Escalations
    bool sync_stress = (sync_tick && sync_tick->escalate_stress);
    bool sync_meta_lock = (sync_tick && sync_tick->escalate_meta_lock);

    bool crisis_escalation = (config.auto_escalate_faults && (wnfs_fault || anomaly_fault || sync_stress)) ||
                             (stress_state && stress_state->stress_level == static_cast<std::uint8_t>(StressMode::CRISIS));
    bool stress_mode = (stress_state && stress_state->stress_level == static_cast<std::uint8_t>(StressMode::STRESS));

    if (crisis_escalation) {
        state.system_status = UNIFIED_STATUS_STRESS_OVERRIDE;
        state.resiliency_mode = UNIFIED_RESILIENCY_FAIL_CLOSED;
        state.fault_escalated = 1;
        metrics.stress_override_active = 1;
        metrics.total_fault_escalations++;
        advisory.recommended_execution_scale = 0.0f; // FREEZE EXPOSURE
        advisory.system_confidence = 0.0f;
        advisory.hft_freeze_active = 1;
    } else if (stress_mode) {
        state.system_status = UNIFIED_STATUS_STRESS_OVERRIDE;
        state.resiliency_mode = UNIFIED_RESILIENCY_HIGH_STRESS;
        metrics.stress_override_active = 1;
        advisory.recommended_execution_scale *= 0.30f; // HARD DE-RISK
        advisory.hft_freeze_active = 1;
    }

    // 6. Evaluate Meta-Governance Lock (Layer 14)
    if (sync_meta_lock) {
        state.system_status = UNIFIED_STATUS_META_LOCKED;
        state.execution_ready = 0;
        metrics.meta_lock_active = 1;
        advisory.execution_permitted = 0;
        advisory.recommended_execution_scale = 0.0f;
        advisory.system_confidence = 0.0f;
        advisory.hft_freeze_active = 1;
    } else if (meta_authorized_for_cycle) {
        state.execution_ready = 1;
        metrics.meta_lock_active = 0;
    } else {
        state.execution_ready = 0;
        if (config.enforce_strict_lock) {
            state.system_status = UNIFIED_STATUS_META_LOCKED;
            metrics.meta_lock_active = 1;
            advisory.execution_permitted = 0;
            advisory.recommended_execution_scale = 0.0f;
            advisory.system_confidence = 0.0f;
            advisory.hft_freeze_active = 1;
        }
    }

    // Calculate System Stability and Aggregate Risk
    state.aggregate_risk_score = 1.0f - std::clamp(advisory.system_confidence, 0.0f, 1.0f);
    state.systemic_stability_index = std::clamp(advisory.recommended_execution_scale, 0.0f, 1.0f);

    if (state.aggregate_risk_score > config.max_allowed_risk) {
        advisory.recommended_execution_scale *= 0.5f;
    }

    advisory.system_status = state.system_status;
    advisory.execution_permitted = (meta_authorized_for_cycle &&
        state.execution_ready && state.system_status != UNIFIED_STATUS_META_LOCKED &&
        advisory.recommended_execution_scale > 0.0f) ? 1 : 0;
    advisory.resilience_factor = (state.system_status == UNIFIED_STATUS_NOMINAL) ? 1.0f : 0.5f;

    metrics.total_cycles_processed++;
    metrics.max_observed_risk = std::max(metrics.max_observed_risk, state.aggregate_risk_score);
    metrics.min_observed_stability = std::min(metrics.min_observed_stability, state.systemic_stability_index);

    return advisory;
}

bool AILLEEngine::unifiedExecutionPermitted() const noexcept {
    return unified_state_ && unified_advisory_ &&
        unified_state_->execution_ready == 1 && unified_advisory_->execution_permitted == 1;
}

std::uint64_t AILLEEngine::nextGovernanceCycleId() const noexcept {
    std::lock_guard<std::mutex> lock(engine_mtx_);
    if (!unified_state_ || !unified_advisory_) return 0;
    const auto maximum = std::numeric_limits<std::uint64_t>::max();
    const auto processed = unified_metrics_ ? unified_metrics_->total_cycles_processed : 0;
    if (unified_state_->cycle_sequence_id == maximum || processed == maximum) return 0;
    if (sync_tick_ && sync_tick_->tick_index > 0) {
        if (sync_tick_->tick_index <= unified_state_->cycle_sequence_id) return 0;
        return sync_tick_->tick_index;
    }
    return std::max(unified_state_->cycle_sequence_id + 1, processed + 1);
}

void AILLEEngine::evaluate_unified_runtime() {
    std::lock_guard<std::mutex> lock(engine_mtx_);
    evaluate_unified_runtime_unlocked(nullptr);
}

void AILLEEngine::evaluate_unified_runtime_unlocked(const MetaGovernanceState* meta_state) {
    if (!unified_state_ || !unified_advisory_) return;
    UnifiedRuntimeConfig default_cfg;
    const UnifiedRuntimeConfig& cfg = unified_config_ ? *unified_config_ : default_cfg;

    UnifiedRuntimeMetrics default_metrics;
    UnifiedRuntimeMetrics& metrics = unified_metrics_ ? *unified_metrics_ : default_metrics;

    UnifiedRuntimeState mutable_state = *unified_state_;
    *unified_advisory_ = ::AILLE::evaluate_unified_runtime(
        mutable_state,
        metrics,
        wnfs_advisory_,
        anomaly_advisory_,
        stabilizer_advisory_,
        stress_state_,
        meta_state,
        cfg,
        safety_state_,
        sync_tick_
    );
    *unified_state_ = mutable_state;
}

void AILLEEngine::evaluate_unified_advisories_unlocked(const MetaGovernanceState* meta_state) noexcept {
    evaluate_btc_advisory();
    evaluate_eth_advisory();
    evaluate_oil_advisory();
    evaluate_gold_advisory();
    evaluate_silver_advisory();
    evaluate_copper_advisory();
    evaluate_natgas_advisory();
    evaluate_platinum_advisory();
    evaluate_forex_usd_advisory();
    evaluate_volume_advisory();
    evaluate_anomaly_advisory();
    evaluate_wnfs_advisory();
    evaluate_macro_advisory();
    evaluate_stabilizer_advisory();
    evaluate_unified_runtime_unlocked(meta_state);
}

} // namespace AILLE
