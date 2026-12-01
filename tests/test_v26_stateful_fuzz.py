"""Bounded seeded fuzzing of public governance inputs and state transitions."""
import copy
import math
import random

import pytest

from ailee_finance.domains.finance.sell_governance import consensus_validation
from core.finance_kernel.unified_runtime import UnifiedRuntimeOperator

SEEDS = (260005, 260006, 260007, 260008)
INVALID_FLAGS = (0, 1, "true", "false", None, [], {}, 0.0, math.nan)
INVALID_NUMBERS = (True, False, None, "1", [], {}, math.nan, math.inf,
                   -math.inf, -1.0, 10**400)


@pytest.mark.parametrize("seed", SEEDS)
def test_stateful_governance_fuzz(seed):
    rng = random.Random(seed)
    op = UnifiedRuntimeOperator()
    last_sequence = 0
    last_timestamp = 1
    assert op.execute({"cycle_sequence_id": last_sequence,
                       "timestamp_ns": last_timestamp,
                       "meta_execution_ready": True})["execution_permitted"] is True

    for iteration in range(256):
        sequence = last_sequence + rng.randint(1, 4)
        timestamp = last_timestamp + rng.randint(1, 100)
        frame = {"cycle_sequence_id": sequence, "timestamp_ns": timestamp,
                 "meta_execution_ready": rng.choice([True, False]),
                 "enforce_strict_lock": rng.choice([True, False]),
                 "auto_escalate_faults": rng.choice([True, False]),
                 "anomaly_active": rng.choice([True, False]),
                 "anomaly_severity": rng.choice([0.0, 80.0, math.nextafter(80.0, math.inf), 100.0]),
                 "stream_degraded": rng.choice([True, False]),
                 "trigger_stress_escalation": rng.choice([True, False]),
                 "stress_level": rng.randrange(3)}
        mode = rng.randrange(6)
        detail = f"seed={seed}, iteration={iteration}, mode={mode}, frame={frame!r}"

        if mode in (0, 1, 2, 3):
            malformed = copy.deepcopy(frame)
            if mode == 0:
                malformed["cycle_sequence_id"] = rng.choice([last_sequence, max(0, last_sequence - 1)])
            elif mode == 1:
                malformed["timestamp_ns"] = rng.choice([last_timestamp, max(0, last_timestamp - 1)])
            elif mode == 2:
                field = rng.choice(["meta_execution_ready", "enforce_strict_lock",
                                    "stream_degraded", "anomaly_active", "auto_escalate_faults"])
                malformed[field] = rng.choice(INVALID_FLAGS)
            else:
                field = rng.choice(["anomaly_severity", "max_allowed_risk", "msgam_clamp_limit"])
                malformed[field] = rng.choice(INVALID_NUMBERS)
            # A rejected frame must not consume the fresh sequence/timestamp.
            with pytest.raises(ValueError):
                op.execute(malformed)

        if mode == 4:
            del frame["meta_execution_ready"]
        before = copy.deepcopy(frame)
        result = op.execute(frame)
        assert frame == before, detail
        crisis = frame["stress_level"] == 2 or (
            frame["auto_escalate_faults"] and (
                frame["trigger_stress_escalation"] or
                (frame["anomaly_active"] and frame["anomaly_severity"] > 80.0)))
        expected = frame.get("meta_execution_ready") is True and not crisis
        assert result["execution_permitted"] is expected, (detail, result)
        assert result["cycle_sequence_id"] == sequence + 1, (detail, result)
        if crisis:
            assert result["recommended_execution_scale"] == 0.0, (detail, result)
        for field in ("system_confidence", "aggregate_risk_score",
                      "recommended_execution_scale", "systemic_stability_index"):
            assert math.isfinite(result[field]) and 0 <= result[field] <= 1, (detail, result)
        last_sequence, last_timestamp = sequence, timestamp


@pytest.mark.parametrize("seed", SEEDS)
def test_malformed_feed_fuzz_cannot_hide_in_valid_evidence(seed):
    rng = random.Random(seed)
    invalid_confidences = [*INVALID_NUMBERS, math.nextafter(1.0, math.inf),
                           math.nextafter(0.0, -math.inf)]
    for iteration in range(256):
        feeds = [{"price": 100.0 + rng.random(), "confidence": 0.9}
                 for _ in range(rng.randint(1, 12))]
        if iteration % 2:
            invalid = {"price": rng.choice(INVALID_NUMBERS), "confidence": 0.95}
            # Negative finite prices are filtered rather than invalidating all
            # evidence in Python; this is not the malformed-type contract.
            if invalid["price"] == -1.0:
                invalid["price"] = math.nan
        else:
            invalid = {"price": 100.0, "confidence": rng.choice(invalid_confidences)}
        feeds.insert(rng.randrange(len(feeds) + 1), invalid)
        assert consensus_validation(feeds) == 0.0, (seed, iteration, feeds)
