"""
AILEE Finance Domain Module - Version 26.0.0
Implements SELL Governance evaluation pipeline, decision structure, governance level thresholds,
and audit logging.
"""

import os
import json
import datetime
import math
from copy import deepcopy
from ailee_finance.math_engine.evidence import validate_delta_v_evidence
from ailee_finance.domains.finance.sell_governance import (
    validate_sell_intent,
    compute_sell_ceiling,
    _validated_sell_manipulation,
    grace_layer_sell_adjustment,
    consensus_validation,
    _finite_nonnegative,
)
from core.finance_kernel.hft_bias import is_bullish_mode_allowed
from core.finance_kernel.kernel_config import validate_hft_bias_config


class SellGovernanceDecision:
    """
    SELL Governance Decision Data Structure
    """
    def __init__(self, level, allowed_sell_amount, trust_score,
                 manipulation_score, consensus_score, reason,
                 bullish_mode_active=False, bullish_multiplier_price=1.05,
                 bullish_multiplier_volume=1.05, bullish_execution_scale=1.10,
                 bullish_sell_ceiling_factor=0.80, mathematical_evidence=None):
        self.level = int(level)
        self.allowed_sell_amount = float(allowed_sell_amount)
        self.trust_score = float(trust_score)
        self.manipulation_score = float(manipulation_score)
        self.consensus_score = float(consensus_score)
        self.reason = str(reason)
        self.bullish_mode_active = bool(bullish_mode_active)
        self.bullish_multiplier_price = float(bullish_multiplier_price)
        self.bullish_multiplier_volume = float(bullish_multiplier_volume)
        self.bullish_execution_scale = float(bullish_execution_scale)
        self.bullish_sell_ceiling_factor = float(bullish_sell_ceiling_factor)
        self.mathematical_evidence = (None if mathematical_evidence is None else
                                      deepcopy(validate_delta_v_evidence(mathematical_evidence)))
        self.audit_status = "not_attempted"
        self.audit_error = None
        self.validate()

    @property
    def execution_authorized(self):
        """SELL governance output is advisory and never grants execution permission."""
        return False

    def validate(self):
        """Recheck mutable decisions at the final pipeline boundary."""
        numeric_evidence = (self.allowed_sell_amount, self.trust_score, self.manipulation_score,
                            self.consensus_score, self.bullish_multiplier_price,
                            self.bullish_multiplier_volume, self.bullish_execution_scale,
                            self.bullish_sell_ceiling_factor)
        if not all(math.isfinite(value) for value in numeric_evidence) or self.allowed_sell_amount < 0.0:
            raise ValueError("SELL decision must contain finite evidence and a non-negative quantity")
        if type(self.level) is not int or self.level not in (0, 1, 2, 3):
            raise ValueError("SELL governance level must be in [0, 3]")
        if self.mathematical_evidence is not None:
            validate_delta_v_evidence(self.mathematical_evidence)

    def to_dict(self):
        result = {
            "level": self.level,
            "allowed_sell_amount": self.allowed_sell_amount,
            "trust_score": self.trust_score,
            "manipulation_score": self.manipulation_score,
            "consensus_score": self.consensus_score,
            "reason": self.reason,
            "bullish_mode_active": self.bullish_mode_active,
            "bullish_multiplier_price": self.bullish_multiplier_price,
            "bullish_multiplier_volume": self.bullish_multiplier_volume,
            "bullish_execution_scale": self.bullish_execution_scale,
            "bullish_sell_ceiling_factor": self.bullish_sell_ceiling_factor,
            "audit_status": self.audit_status,
            "audit_error": self.audit_error,
            "execution_authorized": self.execution_authorized,
        }
        if self.mathematical_evidence is not None:
            result["mathematical_evidence"] = deepcopy(self.mathematical_evidence)
        return result

    def __repr__(self):
        return (f"<SellGovernanceDecision level={self.level} "
                f"allowed_sell_amount={self.allowed_sell_amount:.4f} "
                f"trust_score={self.trust_score:.2f} "
                f"manipulation_score={self.manipulation_score:.2f} "
                f"consensus_score={self.consensus_score:.2f} "
                f"reason='{self.reason}'>")


class AileeFinanceDomain:
    """
    AILEE Finance Domain logic evaluator
    """
    VERSION = "26.0.0"

    def __init__(self, log_path="logs/ailee_finance_sell_audit.log", hft_bias_config=None):
        self.log_path = log_path
        self.hft_bias_config = validate_hft_bias_config({} if hft_bias_config is None else hft_bias_config)

    def compute_trust_score(self, signals):
        """
        Compute aggregate trust score from signals payload.
        """
        trust = self._validated_trust_score(signals)
        return 0.0 if trust is None else trust

    def _validated_trust_score(self, signals):
        """Keep invalid evidence distinct from a legitimate zero trust score."""
        if not isinstance(signals, dict):
            return None

        try:
            if "trust_score" in signals:
                trust = float(signals["trust_score"])
            else:
                # Preserve the weighted composite before clamping finite scores.
                telemetry_trust = float(signals.get("telemetry_trust", 0.85))
                hardware_integrity = float(signals.get("hardware_integrity", 1.0))
                model_confidence = float(signals.get("model_confidence", 0.80))
                if not all(math.isfinite(value) for value in
                           (telemetry_trust, hardware_integrity, model_confidence)):
                    return None
                trust = (telemetry_trust * 0.4) + (hardware_integrity * 0.3) + (model_confidence * 0.3)
        except (TypeError, ValueError, OverflowError):
            return None

        # Check before clamping: min(1.0, NaN/+Inf) would manufacture full trust.
        if not math.isfinite(trust):
            return None
        return max(0.0, min(1.0, trust))

    def determine_governance_level(self, trust_score, manipulation_score, consensus_score):
        """
        Determine governance level 0..3 based on trust, manipulation, and consensus scores:
        - Level 0: High trust (>=0.85), low manipulation (<=0.20), high consensus (>=0.80) -> 100% position cap
        - Level 1: Moderate high trust (>=0.70), low/mod manipulation (<=0.40), mod consensus (>=0.60) -> 60% cap
        - Level 2: Moderate trust (>=0.50), mod manipulation (<=0.60), lower consensus (>=0.40) -> 30% cap
        - Level 3: Protective mode -> 10% cap
        """
        if trust_score >= 0.85 and manipulation_score <= 0.20 and consensus_score >= 0.80:
            return 0
        elif trust_score >= 0.70 and manipulation_score <= 0.40 and consensus_score >= 0.60:
            return 1
        elif trust_score >= 0.50 and manipulation_score <= 0.60 and consensus_score >= 0.40:
            return 2
        else:
            return 3

    def log_sell_audit(self, decision):
        """
        Write SELL governance decision audit entry to log file in JSON format.
        """
        try:
            log_dir = os.path.dirname(self.log_path)
            if log_dir:
                os.makedirs(log_dir, exist_ok=True)

            log_entry = {
                "timestamp": datetime.datetime.now(datetime.timezone.utc).isoformat(),
                "level": decision.level,
                "allowed_sell_amount": round(decision.allowed_sell_amount, 4),
                "trust_score": round(decision.trust_score, 4),
                "manipulation_score": round(decision.manipulation_score, 4),
                "consensus_score": round(decision.consensus_score, 4),
                "bullish_mode_active": decision.bullish_mode_active,
                "bullish_multiplier_price": decision.bullish_multiplier_price,
                "bullish_multiplier_volume": decision.bullish_multiplier_volume,
                "bullish_execution_scale": decision.bullish_execution_scale,
                "bullish_sell_ceiling_factor": decision.bullish_sell_ceiling_factor,
                "reason": decision.reason
            }
            if decision.mathematical_evidence is not None:
                log_entry["mathematical_evidence"] = deepcopy(decision.mathematical_evidence)

            with open(self.log_path, "a", encoding="utf-8") as f:
                f.write(json.dumps(log_entry, allow_nan=False) + "\n")
        except (OSError, TypeError, ValueError, OverflowError) as error:
            decision.audit_status = "failed"
            decision.audit_error = f"{type(error).__name__}: {error}"
            return False
        decision.audit_status = "persisted"
        decision.audit_error = None
        return True

    def evaluate_sell(self, signals, *, mathematical_evidence=None):
        """
        Main SELL evaluation pipeline:
        1. Validate SELL intent
        2. Compute composite trust score
        3. Detect manipulation heuristics
        4. Validate multi-feed consensus
        5. Determine governance level
        6. Compute ceiling cap
        7. Apply volatility grace adjustment
        8. Audit log and return decision
        """
        if not isinstance(signals, dict):
            signals = {}

        # Malformed market context cannot be normalized into a healthy market.
        # The outer pipeline supplies the bounded protective fallback on error.
        position_size = _finite_nonnegative(signals.get("position_size", 0.0), "position_size")
        volatility = _finite_nonnegative(signals.get("volatility", 0.0), "volatility")
        market = signals.get("market", {})
        if not isinstance(market, dict):
            raise ValueError("market must be a dictionary")
        _finite_nonnegative(market.get("liquidity", signals.get("liquidity", 1.0)), "liquidity")
        intent = validate_sell_intent(signals)
        trust_evidence = self._validated_trust_score(signals)
        trust_score = 0.0 if trust_evidence is None else trust_evidence
        feeds = signals.get("feeds", []) if isinstance(signals.get("feeds"), (list, tuple)) else []

        manipulation_evidence = _validated_sell_manipulation(market)
        manipulation_score = 1.0 if manipulation_evidence is None else manipulation_evidence
        consensus_score = consensus_validation(feeds)

        if not intent.get("intent_valid", True):
            level = 3
            reason = f"Invalid sell intent: {intent.get('reason', 'Unknown reason')}"
        else:
            level = self.determine_governance_level(
                trust_score, manipulation_score, consensus_score
            )
            reason = intent.get("reason", "SELL intent evaluated successfully")

        drawdown_state = signals.get("drawdown_state", False)
        hft_cfg = signals.get("hft_bias_config", self.hft_bias_config)
        hft_cfg = validate_hft_bias_config({} if hft_cfg is None else hft_cfg)

        bullish_active = intent["intent_valid"] and is_bullish_mode_allowed(
            trust_score=trust_evidence,
            manipulation_score=manipulation_evidence,
            drawdown_state=drawdown_state,
            hft_bias_config=hft_cfg
        )

        sell_ceiling_factor = float(hft_cfg.get("bullish_sell_ceiling_factor", 0.80)) if hft_cfg else 0.80

        allowed_sell_amount = compute_sell_ceiling(
            level, position_size, bullish_active=bullish_active, bullish_sell_ceiling_factor=sell_ceiling_factor
        )

        allowed_sell_amount = grace_layer_sell_adjustment(
            volatility, allowed_sell_amount
        )

        # Increased SELL sensitivity to downward manipulation
        if manipulation_score > 0.0:
            allowed_sell_amount *= max(0.0, 1.0 - 0.5 * manipulation_score)
            if allowed_sell_amount > (position_size * 0.3) and consensus_score < 0.70:
                allowed_sell_amount *= max(0.1, consensus_score)

        allowed_sell_amount = max(0.0, min(position_size, allowed_sell_amount))

        p_mult = float(hft_cfg.get("bullish_multiplier_price", 1.05)) if hft_cfg else 1.05
        v_mult = float(hft_cfg.get("bullish_multiplier_volume", 1.05)) if hft_cfg else 1.05
        e_scale = float(hft_cfg.get("bullish_execution_scale", 1.10)) if hft_cfg else 1.10

        decision = SellGovernanceDecision(
            level=level,
            allowed_sell_amount=allowed_sell_amount,
            trust_score=trust_score,
            manipulation_score=manipulation_score,
            consensus_score=consensus_score,
            reason=reason,
            bullish_mode_active=bullish_active,
            bullish_multiplier_price=p_mult,
            bullish_multiplier_volume=v_mult,
            bullish_execution_scale=e_scale,
            bullish_sell_ceiling_factor=sell_ceiling_factor,
            mathematical_evidence=mathematical_evidence
        )

        self.log_sell_audit(decision)

        return decision
