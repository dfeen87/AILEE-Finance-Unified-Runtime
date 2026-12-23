"""Uncertainty-aware bounded risk envelopes with explicit INSUFFICIENT_EVIDENCE gating."""

from __future__ import annotations

from typing import Any, Mapping

from ailee_finance.assurance.determinism import (
    PROVENANCE_MEASURED,
    PROVENANCE_SIMULATED,
    PROVENANCE_UNAVAILABLE,
    require_finite,
)

STATUS_BOUNDED = "BOUNDED"
STATUS_INSUFFICIENT_EVIDENCE = "INSUFFICIENT_EVIDENCE"


def compute_risk_envelope(
    *,
    signal_strength: float | None,
    confidence: float | None,
    effective_confirmations: float | None,
    required_confirmations: float,
    source_freshness_ms: Mapping[str, float | None] | None,
    max_staleness_ms: float,
    liquidity_depth_m: float | None,
    min_liquidity_depth_m: float,
    bid_ask_spread_bps: float | None,
    max_spread_bps: float,
    volatility_pct: float | None,
    dependency_metadata_complete: bool,
    feed_divergence_pct: float | None = 0.0,
    max_feed_divergence_pct: float = 0.015,
    contradictory_signals: bool = False,
    policy_max_exposure: float = 1.0,
    stress_scale: float = 1.0,
    evidence_provenance: str = PROVENANCE_SIMULATED,
) -> dict[str, Any]:
    """Compute bounded [min_exposure, max_exposure] over admissible states.

    Fails closed with ``status = 'INSUFFICIENT_EVIDENCE'`` and ``[0.0, 0.0]``
    bounds whenever required freshness, depth, spread, volatility, or
    dependency inputs are missing, stale, or contradictory.
    """
    require_finite(required_confirmations, "required_confirmations", minimum=0.0001)
    require_finite(max_staleness_ms, "max_staleness_ms", minimum=1.0)
    require_finite(min_liquidity_depth_m, "min_liquidity_depth_m", minimum=0.0001)
    require_finite(max_spread_bps, "max_spread_bps", minimum=0.0001)
    require_finite(max_feed_divergence_pct, "max_feed_divergence_pct", minimum=0.0)
    require_finite(policy_max_exposure, "policy_max_exposure", minimum=0.0, maximum=1.0)
    require_finite(stress_scale, "stress_scale", minimum=0.0, maximum=1.0)

    insufficiency_reasons: list[str] = []

    if signal_strength is None:
        insufficiency_reasons.append("MISSING_SIGNAL_STRENGTH")
    else:
        signal_strength = require_finite(signal_strength, "signal_strength", minimum=-1.0, maximum=1.0)

    if confidence is None:
        insufficiency_reasons.append("MISSING_CONFIDENCE")
    else:
        confidence = require_finite(confidence, "confidence", minimum=0.0, maximum=1.0)

    if effective_confirmations is None:
        insufficiency_reasons.append("MISSING_EFFECTIVE_CONFIRMATIONS")
    else:
        effective_confirmations = require_finite(effective_confirmations, "effective_confirmations", minimum=0.0)

    if liquidity_depth_m is None:
        insufficiency_reasons.append("MISSING_LIQUIDITY_DEPTH")
    else:
        liquidity_depth_m = require_finite(liquidity_depth_m, "liquidity_depth_m", minimum=0.0)

    if bid_ask_spread_bps is None:
        insufficiency_reasons.append("MISSING_BID_ASK_SPREAD")
    else:
        bid_ask_spread_bps = require_finite(bid_ask_spread_bps, "bid_ask_spread_bps", minimum=0.0)

    if volatility_pct is None:
        insufficiency_reasons.append("MISSING_VOLATILITY")
    else:
        volatility_pct = require_finite(volatility_pct, "volatility_pct", minimum=0.0)

    if feed_divergence_pct is None:
        insufficiency_reasons.append("MISSING_FEED_DIVERGENCE")
    else:
        feed_divergence_pct = require_finite(feed_divergence_pct, "feed_divergence_pct", minimum=0.0)

    if not dependency_metadata_complete:
        insufficiency_reasons.append("INCOMPLETE_DEPENDENCY_METADATA")

    stale_sources: list[str] = []
    if not isinstance(source_freshness_ms, Mapping) or len(source_freshness_ms) == 0:
        insufficiency_reasons.append("MISSING_SOURCE_FRESHNESS")
    else:
        for source_name, age in sorted(source_freshness_ms.items()):
            if age is None:
                insufficiency_reasons.append(f"MISSING_SOURCE_AGE:{source_name}")
            else:
                age_val = require_finite(age, f"source_freshness_ms.{source_name}", minimum=0.0)
                if age_val > max_staleness_ms:
                    stale_sources.append(f"{source_name}({age_val:.0f}ms>{max_staleness_ms:.0f}ms)")
    if stale_sources:
        insufficiency_reasons.append(f"STALE_SOURCES_EXCEED_POLICY:{','.join(stale_sources)}")

    if feed_divergence_pct is not None and feed_divergence_pct > max_feed_divergence_pct:
        insufficiency_reasons.append(
            f"CONTRADICTORY_FEEDS:divergence={feed_divergence_pct:.4f}>max={max_feed_divergence_pct:.4f}"
        )

    if contradictory_signals:
        insufficiency_reasons.append("CONTRADICTORY_MODEL_SIGNALS")

    if effective_confirmations is not None and effective_confirmations <= 0.0:
        insufficiency_reasons.append("ZERO_EFFECTIVE_CONFIRMATIONS")

    if insufficiency_reasons:
        return {
            "status": STATUS_INSUFFICIENT_EVIDENCE,
            "min_exposure": 0.0,
            "max_exposure": 0.0,
            "nominal_exposure": None,
            "envelope_width": 0.0,
            "insufficiency_reasons": insufficiency_reasons,
            "admissible_states": [],
            "telemetry_provenance": {
                "exposure_envelope": PROVENANCE_UNAVAILABLE,
                "market_inputs": PROVENANCE_UNAVAILABLE if any(r.startswith("MISSING_") for r in insufficiency_reasons) else evidence_provenance,
                "risk_gate": PROVENANCE_MEASURED,
            },
        }

    assert signal_strength is not None
    assert confidence is not None
    assert effective_confirmations is not None
    assert liquidity_depth_m is not None
    assert bid_ask_spread_bps is not None
    assert volatility_pct is not None
    assert feed_divergence_pct is not None

    # Evaluate admissible market & execution uncertainty states.
    confirmation_factor = min(1.0, effective_confirmations / required_confirmations)
    base_magnitude = abs(signal_strength) * confidence * confirmation_factor * stress_scale

    state_specs = [
        ("ADVERSE_EXECUTION_STATE", 0.65, 1.45, 1.35),   # depth haircut, spread widen, vol expansion
        ("NOMINAL_STATE", 1.00, 1.00, 1.00),
        ("FAVORABLE_DEPTH_STATE", 1.15, 0.80, 0.85),
    ]

    admissible_states: list[dict[str, Any]] = []
    exposures: list[float] = []

    for label, depth_mult, spread_mult, vol_mult in state_specs:
        adj_depth = liquidity_depth_m * depth_mult
        adj_spread = bid_ask_spread_bps * spread_mult
        adj_vol = volatility_pct * vol_mult

        depth_ratio = min(1.0, adj_depth / min_liquidity_depth_m)
        spread_penalty = max(0.0, 1.0 - max(0.0, adj_spread - max_spread_bps * 0.5) / (max_spread_bps * 1.5))
        vol_dampener = max(0.15, 1.0 - (adj_vol / 100.0) * 0.85)
        divergence_penalty = max(0.25, 1.0 - (feed_divergence_pct / max(max_feed_divergence_pct, 1e-6)) * 0.35)

        raw_exp = base_magnitude * depth_ratio * spread_penalty * vol_dampener * divergence_penalty
        bounded_exp = round(max(0.0, min(policy_max_exposure, raw_exp)), 6)
        exposures.append(bounded_exp)
        admissible_states.append(
            {
                "state_name": label,
                "adjusted_depth_m": round(adj_depth, 4),
                "adjusted_spread_bps": round(adj_spread, 4),
                "adjusted_volatility_pct": round(adj_vol, 4),
                "admissible_exposure": bounded_exp,
            }
        )

    min_exp = min(exposures)
    max_exp = max(exposures)
    nominal_exp = exposures[1]

    return {
        "status": STATUS_BOUNDED,
        "min_exposure": min_exp,
        "max_exposure": max_exp,
        "nominal_exposure": nominal_exp,
        "envelope_width": round(max_exp - min_exp, 6),
        "insufficiency_reasons": [],
        "admissible_states": admissible_states,
        "telemetry_provenance": {
            "exposure_envelope": evidence_provenance,
            "market_inputs": evidence_provenance,
            "risk_gate": PROVENANCE_MEASURED,
        },
    }
