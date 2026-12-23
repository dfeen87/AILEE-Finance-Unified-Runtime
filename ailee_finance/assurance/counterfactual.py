"""Seeded counterfactual scenario engine and side-by-side policy comparator."""

from __future__ import annotations

import copy
import os
from dataclasses import asdict, dataclass
from typing import Any, Mapping

from ailee_finance.assurance.consensus import evaluate_dependency_consensus
from ailee_finance.assurance.determinism import (
    Mulberry32,
    PROVENANCE_MEASURED,
    PROVENANCE_SIMULATED,
    PROVENANCE_UNAVAILABLE,
    require_seed,
)
from ailee_finance.assurance.flight_recorder import DecisionFlightRecorder
from ailee_finance.assurance.recovery_workbench import run_all_recovery_scenarios, run_recovery_scenario
from ailee_finance.assurance.risk_envelope import STATUS_INSUFFICIENT_EVIDENCE, compute_risk_envelope
from ailee_finance.domains.finance.ailee_finance_domain import AileeFinanceDomain
from core.finance_kernel.model_pipeline import AILLEConfig, AILLEEngine, ModelSignal
from core.finance_kernel.unified_runtime import UNIFIED_STATUS_NOMINAL, UnifiedRuntimeOperator


@dataclass(frozen=True)
class PolicyConfig:
    policy_version: str
    min_confidence_threshold: float
    sign_agreement_threshold: float
    min_raw_models: int
    min_effective_confirmations: float
    max_staleness_ms: float
    min_liquidity_depth_m: float
    max_spread_bps: float
    max_feed_divergence_pct: float
    max_exposure_cap: float
    meta_residual_ceiling: float
    require_dependency_independence: bool
    require_confirmed_recovery: bool


POLICY_PRESETS: dict[str, PolicyConfig] = {
    "baseline_v1": PolicyConfig(
        policy_version="baseline_v1",
        min_confidence_threshold=0.35,
        sign_agreement_threshold=0.66,
        min_raw_models=2,
        min_effective_confirmations=1.40,
        max_staleness_ms=5000.0,
        min_liquidity_depth_m=30.0,
        max_spread_bps=45.0,
        max_feed_divergence_pct=0.020,
        max_exposure_cap=1.00,
        meta_residual_ceiling=0.050,
        require_dependency_independence=False,
        require_confirmed_recovery=True,
    ),
    "strict_v2": PolicyConfig(
        policy_version="strict_v2",
        min_confidence_threshold=0.60,
        sign_agreement_threshold=0.75,
        min_raw_models=2,
        min_effective_confirmations=2.00,
        max_staleness_ms=1500.0,
        min_liquidity_depth_m=80.0,
        max_spread_bps=22.0,
        max_feed_divergence_pct=0.008,
        max_exposure_cap=0.65,
        meta_residual_ceiling=0.030,
        require_dependency_independence=True,
        require_confirmed_recovery=True,
    ),
}

LIQUIDITY_REGIME_FACTORS: dict[str, dict[str, float]] = {
    "DEEP": {"depth_mult": 1.25, "spread_mult": 0.75, "vol_mult": 0.90},
    "NORMAL": {"depth_mult": 1.00, "spread_mult": 1.00, "vol_mult": 1.00},
    "THIN": {"depth_mult": 0.45, "spread_mult": 1.85, "vol_mult": 1.25},
    "CRISIS": {"depth_mult": 0.15, "spread_mult": 3.40, "vol_mult": 1.80},
}


@dataclass(frozen=True)
class FailureProfile:
    stale_data: bool = False
    feed_divergence: bool = False
    liquidity_drop: bool = False
    delayed_ack: bool = False
    duplicate_events: bool = False
    simulated_restart: bool = False
    wnfs_gap: bool = False
    crisis_override: bool = False
    liquidity_regime: str = "NORMAL"

    def __post_init__(self) -> None:
        if self.liquidity_regime not in LIQUIDITY_REGIME_FACTORS:
            raise ValueError(f"Unsupported liquidity_regime: {self.liquidity_regime}")


def resolve_policy(policy: str | PolicyConfig) -> PolicyConfig:
    if isinstance(policy, PolicyConfig):
        return policy
    if policy in POLICY_PRESETS:
        return POLICY_PRESETS[policy]
    raise ValueError(f"Unknown policy preset: {policy}")


def generate_seeded_market_events(
    *,
    seed: int,
    failure_profile: FailureProfile | None = None,
    ticks: int = 8,
    base_epoch: int = 1766500000,
) -> list[dict[str, Any]]:
    """Deterministically generate seeded multi-asset market/model events via Mulberry32."""
    seed = require_seed(seed)
    if type(ticks) is not int or ticks < 1 or ticks > 256:
        raise ValueError("ticks must be an integer in [1, 256]")
    fp = failure_profile or FailureProfile()
    rng = Mulberry32(seed)
    regime_cfg = LIQUIDITY_REGIME_FACTORS[fp.liquidity_regime]

    # Scenario templates ensure each seeded timeline exercises consensus, dependency overlap,
    # freshness boundaries, liquidity envelopes, and recovery conditions deterministically.
    base_specs = [
        {
            "symbol": "SPY",
            "base_price": 512.40,
            "base_depth_m": 420.5,
            "base_spread_bps": 4.2,
            "base_vol_pct": 12.4,
            "providers": ("polygon_sip", "cme_direct", "nasdaq_itch"),
            "ancestries": ("momentum_v1", "macro_regime_v2", "orderflow_stat_v1"),
            "zones": ("ny4-equinix", "us-east-1a", "ch1-cme"),
            "conf_band": (0.84, 0.96),
            "ages_ms": (140.0, 210.0, 180.0),
            "missing_depth": False,
        },
        {
            "symbol": "QQQ",
            "base_price": 438.10,
            "base_depth_m": 62.0,
            "base_spread_bps": 16.0,
            "base_vol_pct": 18.5,
            "providers": ("polygon_sip", "polygon_sip", "nasdaq_itch"),
            "ancestries": ("momentum_v1", "momentum_v1", "mean_rev_v1"),
            "zones": ("ny4-equinix", "ny4-equinix", "us-east-1a"),
            "conf_band": (0.72, 0.88),
            "ages_ms": (380.0, 410.0, 320.0),
            "missing_depth": False,
        },
        {
            "symbol": "NVDA",
            "base_price": 875.20,
            "base_depth_m": 95.0,
            "base_spread_bps": 28.0,
            "base_vol_pct": 34.8,
            "providers": ("polygon_sip", "cme_direct", "iex_tops"),
            "ancestries": ("momentum_v1", "transformer_v2", "orderflow_stat_v1"),
            "zones": ("ny4-equinix", "us-east-1a", "us-west-2a"),
            "conf_band": (0.48, 0.57),
            "ages_ms": (1850.0, 1920.0, 900.0),
            "missing_depth": False,
        },
        {
            "symbol": "BTC/USD",
            "base_price": 67450.0,
            "base_depth_m": 45.0,
            "base_spread_bps": 19.0,
            "base_vol_pct": 42.0,
            "providers": ("coinbase_ws", "coinbase_ws", "coinbase_ws"),
            "ancestries": ("momentum_v1", "momentum_v1", "momentum_v1"),
            "zones": ("us-east-1a", "us-east-1a", "us-east-1a"),
            "conf_band": (0.75, 0.90),
            "ages_ms": (450.0, 460.0, 455.0),
            "missing_depth": False,
        },
        {
            "symbol": "SOL/USD",
            "base_price": 185.30,
            "base_depth_m": None,  # Intentionally probes INSUFFICIENT_EVIDENCE on tick 5
            "base_spread_bps": 36.0,
            "base_vol_pct": 64.0,
            "providers": ("coinbase_ws", "kraken_ws", "pyth_stream"),
            "ancestries": ("momentum_v1", "macro_regime_v2", "mean_rev_v1"),
            "zones": ("us-east-1a", "eu-west-1b", "ap-northeast-1a"),
            "conf_band": (0.62, 0.78),
            "ages_ms": (600.0, 640.0, 520.0),
            "missing_depth": True,
        },
        {
            "symbol": "EUR/USD",
            "base_price": 1.0850,
            "base_depth_m": 640.0,
            "base_spread_bps": 3.5,
            "base_vol_pct": 7.4,
            "providers": ("ebs_fx", "currenex_ld4", "reuters_fx"),
            "ancestries": ("carry_stat_v1", "macro_regime_v2", "orderflow_stat_v1"),
            "zones": ("ld4-london", "ny4-equinix", "ty3-tokyo"),
            "conf_band": (0.86, 0.95),
            "ages_ms": (110.0, 140.0, 125.0),
            "missing_depth": False,
        },
        {
            "symbol": "XAU/USD",
            "base_price": 2165.40,
            "base_depth_m": 150.0,
            "base_spread_bps": 11.0,
            "base_vol_pct": 14.2,
            "providers": ("lbma_fix", "cme_direct", "ice_metals"),
            "ancestries": ("macro_regime_v2", "mean_rev_v1", "orderflow_stat_v1"),
            "zones": ("ld4-london", "ch1-cme", "us-east-1a"),
            "conf_band": (0.78, 0.91),
            "ages_ms": (290.0, 310.0, 260.0),
            "missing_depth": False,
        },
        {
            "symbol": "ES_FUT",
            "base_price": 5180.25,
            "base_depth_m": 510.0,
            "base_spread_bps": 2.8,
            "base_vol_pct": 13.0,
            "providers": ("cme_direct", "nasdaq_itch", "ice_futures"),
            "ancestries": ("momentum_v1", "macro_regime_v2", "orderflow_stat_v1"),
            "zones": ("ch1-cme", "ny4-equinix", "us-east-1a"),
            "conf_band": (0.82, 0.94),
            "ages_ms": (95.0, 120.0, 105.0),
            "missing_depth": False,
        },
    ]

    events: list[dict[str, Any]] = []
    for tick_idx in range(ticks):
        spec = base_specs[tick_idx % len(base_specs)]
        jitter_pct = (rng.next_float() - 0.48) * 0.012
        price = round(spec["base_price"] * (1.0 + jitter_pct), 4 if spec["base_price"] < 10 else 2)

        depth_m = spec["base_depth_m"]
        if depth_m is not None:
            depth_mult = regime_cfg["depth_mult"] * (0.30 if fp.liquidity_drop else 1.0)
            depth_m = round(max(1.0, depth_m * depth_mult * (0.94 + 0.12 * rng.next_float())), 2)

        spread_bps = round(
            spec["base_spread_bps"] * regime_cfg["spread_mult"] * (1.8 if fp.liquidity_drop else 1.0) * (0.95 + 0.10 * rng.next_float()),
            2,
        )
        vol_pct = round(spec["base_vol_pct"] * regime_cfg["vol_mult"] * (0.95 + 0.10 * rng.next_float()), 2)

        feed_divergence_pct = round(0.001 + 0.002 * rng.next_float(), 5)
        if fp.feed_divergence:
            feed_divergence_pct = round(0.025 + 0.010 * rng.next_float(), 5)

        source_freshness: dict[str, dict[str, Any]] = {}
        model_signals: list[dict[str, Any]] = []
        lo_conf, hi_conf = spec["conf_band"]
        base_direction = 0.0075 + 0.0045 * rng.next_float()

        for m_idx in range(3):
            prov = spec["providers"][m_idx]
            anc = spec["ancestries"][m_idx]
            zone = spec["zones"][m_idx]
            age_ms = spec["ages_ms"][m_idx] + rng.next_float() * 40.0
            if fp.stale_data:
                age_ms += 5600.0
            age_ms = round(age_ms, 2)

            conf = round(lo_conf + (hi_conf - lo_conf) * rng.next_float(), 4)
            sig_val = round(base_direction + (rng.next_float() - 0.5) * 0.0025, 5)
            sig_val = max(-1.0, min(1.0, sig_val))
            model_signals.append(
                {
                    "model_id": m_idx + 1,
                    "value": sig_val,
                    "confidence": conf,
                    "data_provider": prov,
                    "model_ancestry": anc,
                    "infrastructure_zone": zone,
                    "source_age_ms": age_ms,
                }
            )
            source_freshness[f"{prov}#{m_idx + 1}"] = {
                "age_ms": age_ms,
                "provider": prov,
                "zone": zone,
                "provenance": PROVENANCE_SIMULATED,
            }

        # Deterministic synthetic pipeline timing (explicitly tagged SIMULATED)
        is_stressed = fp.crisis_override or fp.wnfs_gap or fp.liquidity_drop or fp.liquidity_regime == "CRISIS"
        p50_ns = round((142.0 if is_stressed else 81.5) + rng.next_float() * (18.0 if is_stressed else 6.5), 2)
        p99_ns = round((1460.0 if is_stressed else 860.0) + rng.next_float() * (110.0 if is_stressed else 70.0), 2)
        throughput = int((950000 if is_stressed else 1585000) + rng.next_float() * 25000)

        meta_residual = round(
            0.142 if fp.crisis_override else (0.038 if (fp.wnfs_gap or fp.liquidity_drop or tick_idx == 2) else 0.012 + 0.008 * rng.next_float()),
            4,
        )

        events.append(
            {
                "tick_index": tick_idx + 1,
                "decision_id": f"DEC-{seed}-{tick_idx + 1:03d}",
                "timestamp_epoch": base_epoch + tick_idx * 5,
                "symbol": spec["symbol"],
                "market_price": price,
                "liquidity_depth_m": depth_m,
                "bid_ask_spread_bps": spread_bps,
                "volatility_pct": vol_pct,
                "feed_divergence_pct": feed_divergence_pct,
                "meta_residual_sum": meta_residual,
                "model_signals": model_signals,
                "source_freshness": source_freshness,
                "simulated_latency": {
                    "p50_ns": p50_ns,
                    "p99_ns": p99_ns,
                    "throughput_ops_sec": throughput,
                    "provenance": PROVENANCE_SIMULATED,
                },
                "fault_flags": asdict(fp),
            }
        )

    return events


def evaluate_event_under_policy(
    event: Mapping[str, Any],
    *,
    seed: int,
    policy: PolicyConfig,
    failure_profile: FailureProfile,
    engine: AILLEEngine,
    unified_op: UnifiedRuntimeOperator,
    domain: AileeFinanceDomain,
    recovery_summary: Mapping[str, Any],
) -> dict[str, Any]:
    """Evaluate a single seeded event using core AILEE engines + assurance gates."""
    signals = event["model_signals"]
    consensus = evaluate_dependency_consensus(
        signals,
        min_confidence=policy.min_confidence_threshold,
        sign_agreement_threshold=policy.sign_agreement_threshold,
        min_raw_models=policy.min_raw_models,
        min_effective_confirmations=policy.min_effective_confirmations,
    )

    kernel_signals = [
        ModelSignal(value=s["value"], confidence=s["confidence"], model_id=int(s["model_id"]))
        for s in signals
    ]
    kernel_decision = engine.make_decision(kernel_signals)

    unified_res = unified_op.execute(
        {
            "cycle_sequence_id": int(event["tick_index"]),
            "timestamp_ns": int(event["timestamp_epoch"]) * 1_000_000_000,
            "stream_degraded": bool(failure_profile.wnfs_gap or failure_profile.stale_data),
            "trigger_stress_escalation": bool(failure_profile.wnfs_gap),
            "anomaly_active": bool(failure_profile.feed_divergence or failure_profile.liquidity_drop),
            "anomaly_severity": 0.85 if failure_profile.feed_divergence else (0.55 if failure_profile.liquidity_drop else 0.0),
            "stress_level": 2 if failure_profile.crisis_override else (1 if failure_profile.liquidity_regime in ("THIN", "CRISIS") else 0),
            "meta_execution_ready": not failure_profile.crisis_override,
        }
    )

    # Evaluate SELL governance domain with zero disk side effects (log_path=os.devnull).
    feeds = [
        {"price": event["market_price"] * (1.0 + (idx * event["feed_divergence_pct"] if idx == 1 else 0.0)), "confidence": s["confidence"]}
        for idx, s in enumerate(signals)
    ]
    sell_gov = domain.evaluate_sell(
        {
            "position_size": 100.0,
            "volatility": event["volatility_pct"] / 100.0,
            "trust_score": max(0.0, min(1.0, consensus["consensus_score"])),
            "market": {
                "liquidity": (event["liquidity_depth_m"] or 0.0) / 100.0 if event["liquidity_depth_m"] is not None else 0.0,
                "bid_liquidity_drop": 0.6 if failure_profile.liquidity_drop else 0.0,
                "spread_widening": min(1.0, event["bid_ask_spread_bps"] / 100.0),
            },
            "feeds": feeds,
        }
    )

    freshness_ages = {k: v["age_ms"] for k, v in event["source_freshness"].items()}
    freshness_enriched = {
        k: {
            **v,
            "max_allowed_age_ms": policy.max_staleness_ms,
            "stale": v["age_ms"] > policy.max_staleness_ms,
            "status": "STALE" if v["age_ms"] > policy.max_staleness_ms else "FRESH",
        }
        for k, v in event["source_freshness"].items()
    }

    stress_scale = float(unified_res["recommended_execution_scale"])
    envelope = compute_risk_envelope(
        signal_strength=kernel_decision.final_value,
        confidence=kernel_decision.confidence,
        effective_confirmations=consensus["effective_confirmations"],
        required_confirmations=policy.min_effective_confirmations,
        source_freshness_ms=freshness_ages,
        max_staleness_ms=policy.max_staleness_ms,
        liquidity_depth_m=event["liquidity_depth_m"],
        min_liquidity_depth_m=policy.min_liquidity_depth_m,
        bid_ask_spread_bps=event["bid_ask_spread_bps"],
        max_spread_bps=policy.max_spread_bps,
        volatility_pct=event["volatility_pct"],
        dependency_metadata_complete=consensus["dependency_metadata_complete"],
        feed_divergence_pct=event["feed_divergence_pct"],
        max_feed_divergence_pct=policy.max_feed_divergence_pct,
        contradictory_signals=(not consensus["consensus_passed_raw"]),
        policy_max_exposure=policy.max_exposure_cap,
        stress_scale=stress_scale,
        evidence_provenance=PROVENANCE_SIMULATED,
    )

    binding_constraints: list[dict[str, Any]] = []
    unresolved_uncertainties: list[str] = []

    def add_constraint(cid: str, severity: str, detail: str) -> None:
        binding_constraints.append({"constraint_id": cid, "severity": severity, "detail": detail})

    if not unified_res["execution_permitted"]:
        add_constraint(
            "UNIFIED_RUNTIME_LOCK",
            "DENY",
            f"Layer 13/14 Unified Runtime halted execution (status={unified_res['system_status']}, scale={stress_scale:.2f})",
        )

    if event["meta_residual_sum"] > policy.meta_residual_ceiling:
        add_constraint(
            "META_RESIDUAL_CEILING",
            "DENY",
            f"Meta-governance residual {event['meta_residual_sum']:.4f} > ceiling {policy.meta_residual_ceiling:.4f}",
        )

    if envelope["status"] == STATUS_INSUFFICIENT_EVIDENCE:
        add_constraint(
            "RISK_ENVELOPE_INSUFFICIENT_EVIDENCE",
            "DENY",
            "Missing, stale, or contradictory risk envelope inputs: " + ", ".join(envelope["insufficiency_reasons"]),
        )
        unresolved_uncertainties.extend(envelope["insufficiency_reasons"])

    if not consensus["consensus_passed_raw"]:
        add_constraint(
            "RAW_MODEL_CONSENSUS_FAILED",
            "DENY",
            f"Raw agreed {consensus['raw_models_agreed']}/{consensus['raw_total_models']} below threshold",
        )
    elif not consensus["consensus_passed_independent"]:
        sev = "DENY" if policy.require_dependency_independence else "REVIEW"
        add_constraint(
            "DEPENDENCY_EFFECTIVE_CONFIRMATIONS_LOW",
            sev,
            f"Effective confirmations {consensus['effective_confirmations']:.2f} < policy {policy.min_effective_confirmations:.2f} (raw={consensus['raw_models_agreed']})",
        )

    if consensus["common_mode_flagged"]:
        unresolved_uncertainties.extend(consensus["common_mode_risk_flags"])

    if event["liquidity_depth_m"] is not None and event["liquidity_depth_m"] < policy.min_liquidity_depth_m:
        sev = "DENY" if event["liquidity_depth_m"] < policy.min_liquidity_depth_m * 0.5 else "REVIEW"
        add_constraint(
            "LIQUIDITY_DEPTH_FLOOR",
            sev,
            f"Depth ${event['liquidity_depth_m']:.1f}M < policy floor ${policy.min_liquidity_depth_m:.1f}M",
        )

    if event["bid_ask_spread_bps"] > policy.max_spread_bps:
        add_constraint(
            "SPREAD_WIDENING_LIMIT",
            "DENY",
            f"Spread {event['bid_ask_spread_bps']:.1f} bps > limit {policy.max_spread_bps:.1f} bps",
        )

    min_active_conf = min(s["confidence"] for s in signals)
    if min_active_conf < policy.min_confidence_threshold:
        add_constraint(
            "MODEL_CONFIDENCE_FLOOR",
            "REVIEW" if consensus["consensus_passed_raw"] else "DENY",
            f"Minimum model confidence {min_active_conf:.2f} < policy {policy.min_confidence_threshold:.2f}",
        )

    # Check recovery quarantine impact if delayed_ack / simulated_restart / duplicate_events active
    active_recovery_faults = []
    if failure_profile.delayed_ack:
        active_recovery_faults.append("delayed_ack")
    if failure_profile.simulated_restart:
        active_recovery_faults.append("simulated_restart")
    if recovery_summary.get("lockout_active") and policy.require_confirmed_recovery and active_recovery_faults:
        add_constraint(
            "RECOVERY_UNCONFIRMED_QUARANTINE",
            "DENY",
            f"Pending/unconfirmed orders quarantined ({', '.join(active_recovery_faults)}); fail-closed lockout active",
        )
        unresolved_uncertainties.append("UNCONFIRMED_ORDER_QUARANTINE_LOCKOUT")

    severities = {c["severity"] for c in binding_constraints}
    if "DENY" in severities:
        verdict = "DENY"
    elif "REVIEW" in severities or unresolved_uncertainties:
        verdict = "REVIEW"
    else:
        verdict = "ALLOW"

    provenance = {
        "market_prices": PROVENANCE_SIMULATED,
        "liquidity_and_spread": PROVENANCE_UNAVAILABLE if event["liquidity_depth_m"] is None else PROVENANCE_SIMULATED,
        "pipeline_latency_ns": PROVENANCE_SIMULATED,
        "governance_kernel_verdict": PROVENANCE_MEASURED,
        "live_broker_execution": PROVENANCE_UNAVAILABLE,
    }

    return {
        "decision_id": event["decision_id"],
        "seed": seed,
        "timestamp_epoch": event["timestamp_epoch"],
        "symbol": event["symbol"],
        "policy_version": policy.policy_version,
        "governance_verdict": verdict,
        "binding_constraints": binding_constraints,
        "unresolved_uncertainties": sorted(set(unresolved_uncertainties)),
        "source_freshness": freshness_enriched,
        "telemetry_provenance": provenance,
        "consensus": consensus,
        "risk_envelope": envelope,
        "kernel_outputs": {
            "aille_decision_status": kernel_decision.status,
            "aille_final_value": round(kernel_decision.final_value, 6),
            "aille_confidence": round(kernel_decision.confidence, 6),
            "unified_system_status": unified_res["system_status"],
            "unified_execution_permitted": unified_res["execution_permitted"],
            "unified_execution_scale": round(unified_res["recommended_execution_scale"], 6),
            "sell_governance_level": sell_gov.level,
            "sell_allowed_pct": round(sell_gov.allowed_sell_amount, 4),
        },
        "market_snapshot": {
            "market_price": event["market_price"],
            "liquidity_depth_m": event["liquidity_depth_m"],
            "bid_ask_spread_bps": event["bid_ask_spread_bps"],
            "volatility_pct": event["volatility_pct"],
            "feed_divergence_pct": event["feed_divergence_pct"],
            "meta_residual_sum": event["meta_residual_sum"],
            "simulated_latency": event["simulated_latency"],
        },
    }


def run_seeded_scenario(
    *,
    seed: int = 42,
    policy: str | PolicyConfig = "baseline_v1",
    failure_profile: FailureProfile | None = None,
    ticks: int = 8,
    base_epoch: int = 1766500000,
) -> dict[str, Any]:
    """Run a complete seeded counterfactual scenario and return hash-chained records."""
    seed = require_seed(seed)
    policy_cfg = resolve_policy(policy)
    fp = failure_profile or FailureProfile()
    events = generate_seeded_market_events(
        seed=seed, failure_profile=fp, ticks=ticks, base_epoch=base_epoch
    )

    engine = AILLEEngine(
        AILLEConfig(
            min_confidence_threshold=policy_cfg.min_confidence_threshold,
            min_models_required=policy_cfg.min_raw_models,
            sign_agreement_threshold=policy_cfg.sign_agreement_threshold,
        )
    )
    unified_op = UnifiedRuntimeOperator()
    domain = AileeFinanceDomain(log_path=os.devnull)
    recorder = DecisionFlightRecorder()

    # Run deterministic recovery probe aligned with active fault toggles
    if fp.simulated_restart:
        recovery_probe = run_recovery_scenario("process_restart", seed=seed)
    elif fp.delayed_ack:
        recovery_probe = run_recovery_scenario("delayed_ack", seed=seed)
    elif fp.duplicate_events:
        recovery_probe = run_recovery_scenario("duplicate_exec_report", seed=seed)
    else:
        recovery_probe = {"lockout_active": False, "phantom_confirmed_fills": 0}

    evaluations: list[dict[str, Any]] = []
    for ev in events:
        ev_result = evaluate_event_under_policy(
            ev,
            seed=seed,
            policy=policy_cfg,
            failure_profile=fp,
            engine=engine,
            unified_op=unified_op,
            domain=domain,
            recovery_summary=recovery_probe,
        )
        flight_rec = recorder.record(
            decision_id=ev_result["decision_id"],
            seed=seed,
            timestamp_epoch=ev_result["timestamp_epoch"],
            inputs={
                "symbol": ev["symbol"],
                "market_price": ev["market_price"],
                "liquidity_depth_m": ev["liquidity_depth_m"],
                "bid_ask_spread_bps": ev["bid_ask_spread_bps"],
                "volatility_pct": ev["volatility_pct"],
                "feed_divergence_pct": ev["feed_divergence_pct"],
                "meta_residual_sum": ev["meta_residual_sum"],
                "model_signals": ev["model_signals"],
                "fault_flags": ev["fault_flags"],
            },
            source_freshness=ev_result["source_freshness"],
            policy_version=policy_cfg.policy_version,
            governance_verdict=ev_result["governance_verdict"],
            binding_constraints=ev_result["binding_constraints"],
            unresolved_uncertainties=ev_result["unresolved_uncertainties"],
            telemetry_provenance=ev_result["telemetry_provenance"],
            extra={
                "consensus": {
                    "raw_models_agreed": ev_result["consensus"]["raw_models_agreed"],
                    "effective_confirmations": ev_result["consensus"]["effective_confirmations"],
                    "common_mode_flagged": ev_result["consensus"]["common_mode_flagged"],
                    "common_mode_risk_flags": ev_result["consensus"]["common_mode_risk_flags"],
                },
                "risk_envelope": {
                    "status": ev_result["risk_envelope"]["status"],
                    "min_exposure": ev_result["risk_envelope"]["min_exposure"],
                    "max_exposure": ev_result["risk_envelope"]["max_exposure"],
                },
            },
        )
        ev_result["inputs_digest"] = flight_rec["inputs_digest"]
        ev_result["previous_record_hash"] = flight_rec["previous_record_hash"]
        ev_result["record_hash"] = flight_rec["record_hash"]
        evaluations.append(ev_result)

    verdict_counts = {
        "ALLOW": sum(1 for e in evaluations if e["governance_verdict"] == "ALLOW"),
        "REVIEW": sum(1 for e in evaluations if e["governance_verdict"] == "REVIEW"),
        "DENY": sum(1 for e in evaluations if e["governance_verdict"] == "DENY"),
    }

    return {
        "seed": seed,
        "policy": asdict(policy_cfg),
        "failure_profile": asdict(fp),
        "verdict_counts": verdict_counts,
        "chain_verified": recorder.verify_chain(),
        "head_record_hash": recorder.records[-1]["record_hash"] if recorder.records else ("0" * 64),
        "canonical_flight_log_json": recorder.export_canonical_json(),
        "flight_records": recorder.records,
        "decisions": evaluations,
        "recovery_suite": run_all_recovery_scenarios(seed=seed),
    }


def compare_policies(
    *,
    seed: int = 42,
    failure_profile: FailureProfile | None = None,
    policy_a: str | PolicyConfig = "baseline_v1",
    policy_b: str | PolicyConfig = "strict_v2",
    ticks: int = 8,
    base_epoch: int = 1766500000,
) -> dict[str, Any]:
    """Replay the identical seeded scenario under two policies and highlight flips."""
    fp = failure_profile or FailureProfile()
    run_a = run_seeded_scenario(
        seed=seed, policy=policy_a, failure_profile=fp, ticks=ticks, base_epoch=base_epoch
    )
    run_b = run_seeded_scenario(
        seed=seed, policy=policy_b, failure_profile=fp, ticks=ticks, base_epoch=base_epoch
    )

    comparisons: list[dict[str, Any]] = []
    flip_count = 0

    for dec_a, dec_b in zip(run_a["decisions"], run_b["decisions"]):
        assert dec_a["inputs_digest"] == dec_b["inputs_digest"]
        ids_a = {c["constraint_id"] for c in dec_a["binding_constraints"]}
        ids_b = {c["constraint_id"] for c in dec_b["binding_constraints"]}
        flipped = dec_a["governance_verdict"] != dec_b["governance_verdict"]
        if flipped:
            flip_count += 1
        flipping_constraints = sorted((ids_b - ids_a) | {
            c["constraint_id"]
            for c in dec_b["binding_constraints"]
            if c["severity"] == "DENY"
            and any(ca["constraint_id"] == c["constraint_id"] and ca["severity"] != "DENY" for ca in dec_a["binding_constraints"])
        })
        comparisons.append(
            {
                "decision_id": dec_a["decision_id"],
                "symbol": dec_a["symbol"],
                "inputs_digest": dec_a["inputs_digest"],
                "policy_a_version": run_a["policy"]["policy_version"],
                "policy_b_version": run_b["policy"]["policy_version"],
                "verdict_a": dec_a["governance_verdict"],
                "verdict_b": dec_b["governance_verdict"],
                "flipped": flipped,
                "flipping_constraints": flipping_constraints,
                "envelope_a": [dec_a["risk_envelope"]["min_exposure"], dec_a["risk_envelope"]["max_exposure"]],
                "envelope_b": [dec_b["risk_envelope"]["min_exposure"], dec_b["risk_envelope"]["max_exposure"]],
                "envelope_status_a": dec_a["risk_envelope"]["status"],
                "envelope_status_b": dec_b["risk_envelope"]["status"],
            }
        )

    return {
        "seed": seed,
        "failure_profile": asdict(fp),
        "policy_a": run_a["policy"],
        "policy_b": run_b["policy"],
        "flip_count": flip_count,
        "comparisons": comparisons,
        "run_a": run_a,
        "run_b": run_b,
    }
