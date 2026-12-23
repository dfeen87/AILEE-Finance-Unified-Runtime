"""Dependency-aware consensus evaluation exposing shared feeds, ancestry, and infra zones."""

from __future__ import annotations

from dataclasses import asdict, dataclass
from typing import Any, Sequence

from ailee_finance.assurance.determinism import require_finite


@dataclass(frozen=True)
class DependencyModelSignal:
    """Model signal enriched with upstream dependency topology metadata."""

    model_id: str | int
    value: float
    confidence: float
    data_provider: str
    model_ancestry: str
    infrastructure_zone: str
    source_age_ms: float = 0.0

    def __post_init__(self) -> None:
        if isinstance(self.model_id, bool) or not isinstance(self.model_id, (int, str)) or self.model_id == "":
            raise ValueError("model_id must be an int or non-empty str")
        require_finite(self.value, "value", minimum=-1.0, maximum=1.0)
        require_finite(self.confidence, "confidence", minimum=0.0, maximum=1.0)
        require_finite(self.source_age_ms, "source_age_ms", minimum=0.0)
        for field_name in ("data_provider", "model_ancestry", "infrastructure_zone"):
            field_val = getattr(self, field_name)
            if type(field_val) is not str or not field_val.strip():
                raise ValueError(f"{field_name} must be a non-empty string")


def _coerce_signal(item: DependencyModelSignal | dict[str, Any], index: int) -> tuple[DependencyModelSignal | None, str | None]:
    if isinstance(item, DependencyModelSignal):
        return item, None
    if not isinstance(item, dict):
        raise ValueError(f"signals[{index}] must be a DependencyModelSignal or dict")
    required = ("model_id", "value", "confidence")
    for field_name in required:
        if field_name not in item:
            raise ValueError(f"signals[{index}] missing required field '{field_name}'")
    missing_meta = [
        k for k in ("data_provider", "model_ancestry", "infrastructure_zone")
        if not isinstance(item.get(k), str) or not item[k].strip() or item[k].strip().upper() == "UNKNOWN"
    ]
    if missing_meta:
        return None, f"signals[{index}] missing dependency metadata: {', '.join(missing_meta)}"
    return (
        DependencyModelSignal(
            model_id=item["model_id"],
            value=float(require_finite(item["value"], f"signals[{index}].value", minimum=-1.0, maximum=1.0)),
            confidence=float(require_finite(item["confidence"], f"signals[{index}].confidence", minimum=0.0, maximum=1.0)),
            data_provider=item["data_provider"].strip(),
            model_ancestry=item["model_ancestry"].strip(),
            infrastructure_zone=item["infrastructure_zone"].strip(),
            source_age_ms=float(require_finite(item.get("source_age_ms", 0.0), f"signals[{index}].source_age_ms", minimum=0.0)),
        ),
        None,
    )


def _pairwise_coupling(a: DependencyModelSignal, b: DependencyModelSignal) -> float:
    """Compute common-mode dependency coupling in [0, 1] between two models."""
    coupling = 0.0
    if a.data_provider == b.data_provider:
        coupling += 0.55
    if a.model_ancestry == b.model_ancestry:
        coupling += 0.35
    if a.infrastructure_zone == b.infrastructure_zone:
        coupling += 0.20
    return min(1.0, coupling)


def _find_clusters(signals: list[DependencyModelSignal], attr: str) -> dict[str, list[str]]:
    buckets: dict[str, list[str]] = {}
    for sig in signals:
        key = getattr(sig, attr)
        buckets.setdefault(key, []).append(str(sig.model_id))
    return {k: v for k, v in sorted(buckets.items()) if len(v) >= 2}


def evaluate_dependency_consensus(
    signals: Sequence[DependencyModelSignal | dict[str, Any]],
    *,
    min_confidence: float = 0.35,
    sign_agreement_threshold: float = 0.66,
    min_raw_models: int = 2,
    min_effective_confirmations: float = 1.5,
) -> dict[str, Any]:
    """Evaluate raw agreement alongside effective independent confirmations.

    Shared data providers, shared model ancestries, and shared infrastructure zones
    reduce effective confirmation weight so correlated clones cannot masquerade as
    independent evidence.
    """
    require_finite(min_confidence, "min_confidence", minimum=0.0, maximum=1.0)
    require_finite(sign_agreement_threshold, "sign_agreement_threshold", minimum=0.0, maximum=1.0)
    require_finite(min_effective_confirmations, "min_effective_confirmations", minimum=0.0)
    if type(min_raw_models) is not int or min_raw_models < 1:
        raise ValueError("min_raw_models must be a positive integer")
    if not isinstance(signals, (list, tuple)):
        raise ValueError("signals must be a list or tuple")

    parsed: list[DependencyModelSignal] = []
    metadata_gaps: list[str] = []
    seen_ids: set[str] = set()

    for idx, raw in enumerate(signals):
        coerced, gap = _coerce_signal(raw, idx)
        if gap is not None:
            metadata_gaps.append(gap)
            continue
        assert coerced is not None
        ident = str(coerced.model_id)
        if ident in seen_ids:
            raise ValueError(f"Duplicate model_id '{ident}' in consensus signals")
        seen_ids.add(ident)
        parsed.append(coerced)

    dependency_metadata_complete = len(metadata_gaps) == 0 and len(parsed) == len(signals)
    eligible = [s for s in parsed if s.confidence >= min_confidence]

    if not eligible:
        return {
            "raw_total_models": len(signals),
            "eligible_models": 0,
            "raw_models_agreed": 0,
            "effective_confirmations": 0.0,
            "independence_ratio": 0.0,
            "consensus_value": 0.0,
            "consensus_score": 0.0,
            "consensus_direction": "NONE",
            "consensus_passed_raw": False,
            "consensus_passed_independent": False,
            "common_mode_flagged": not dependency_metadata_complete,
            "common_mode_risk_flags": ["INCOMPLETE_DEPENDENCY_METADATA"] if not dependency_metadata_complete else ["NO_ELIGIBLE_SIGNALS"],
            "shared_data_providers": {},
            "shared_model_ancestries": {},
            "shared_infra_zones": {},
            "dependency_metadata_complete": dependency_metadata_complete,
            "metadata_gaps": metadata_gaps,
            "participants": [asdict(s) for s in parsed],
        }

    ordered_vals = sorted(s.value for s in eligible)
    mid = len(ordered_vals) // 2
    median = ordered_vals[mid] if len(ordered_vals) % 2 else 0.5 * (ordered_vals[mid - 1] + ordered_vals[mid])
    median_sign = 1.0 if median >= 0.0 else -1.0

    agreeing = [s for s in eligible if (1.0 if s.value >= 0.0 else -1.0) == median_sign]
    raw_agreed = len(agreeing)
    agreement_ratio = raw_agreed / len(eligible)

    effective_confirmations = 0.0
    for i, sig_i in enumerate(agreeing):
        coupling_sum = 0.0
        for j, sig_j in enumerate(agreeing):
            if i != j:
                coupling_sum += _pairwise_coupling(sig_i, sig_j)
        effective_confirmations += 1.0 / (1.0 + coupling_sum)
    effective_confirmations = round(effective_confirmations, 6)

    independence_ratio = round(effective_confirmations / raw_agreed, 6) if raw_agreed > 0 else 0.0

    shared_providers = _find_clusters(agreeing, "data_provider")
    shared_ancestries = _find_clusters(agreeing, "model_ancestry")
    shared_zones = _find_clusters(agreeing, "infrastructure_zone")
    distinct_providers = {s.data_provider for s in agreeing}

    risk_flags: list[str] = []
    if not dependency_metadata_complete:
        risk_flags.append("INCOMPLETE_DEPENDENCY_METADATA")
    if shared_providers:
        risk_flags.append("COMMON_MODE_SHARED_DATA_PROVIDER")
    if len(agreeing) >= 2 and len(distinct_providers) == 1:
        risk_flags.append("SINGLE_POINT_OF_FAILURE_PROVIDER")
    if shared_ancestries:
        risk_flags.append("COMMON_MODE_SHARED_MODEL_ANCESTRY")
    if shared_zones:
        risk_flags.append("COMMON_MODE_SHARED_INFRA_ZONE")
    if raw_agreed >= min_raw_models and effective_confirmations < min_effective_confirmations:
        risk_flags.append("EFFECTIVE_CONFIRMATIONS_BELOW_THRESHOLD")

    common_mode_flagged = bool(shared_providers or shared_ancestries or shared_zones or not dependency_metadata_complete)

    consensus_passed_raw = raw_agreed >= min_raw_models and agreement_ratio >= sign_agreement_threshold
    consensus_passed_independent = (
        consensus_passed_raw
        and dependency_metadata_complete
        and effective_confirmations >= min_effective_confirmations
    )

    mean_agree_val = sum(s.value for s in agreeing) / raw_agreed if raw_agreed else 0.0
    mean_agree_conf = sum(s.confidence for s in agreeing) / raw_agreed if raw_agreed else 0.0
    # Effective consensus score scales raw agreement confidence by independence ratio.
    consensus_score = round(max(0.0, min(1.0, mean_agree_conf * agreement_ratio * (0.4 + 0.6 * independence_ratio))), 6)

    return {
        "raw_total_models": len(signals),
        "eligible_models": len(eligible),
        "raw_models_agreed": raw_agreed,
        "effective_confirmations": effective_confirmations,
        "independence_ratio": independence_ratio,
        "consensus_value": round(mean_agree_val, 6),
        "consensus_score": consensus_score,
        "consensus_direction": "BULLISH" if median_sign > 0 else "BEARISH",
        "consensus_passed_raw": consensus_passed_raw,
        "consensus_passed_independent": consensus_passed_independent,
        "common_mode_flagged": common_mode_flagged,
        "common_mode_risk_flags": risk_flags,
        "shared_data_providers": shared_providers,
        "shared_model_ancestries": shared_ancestries,
        "shared_infra_zones": shared_zones,
        "dependency_metadata_complete": dependency_metadata_complete,
        "metadata_gaps": metadata_gaps,
        "participants": [asdict(s) for s in parsed],
    }
