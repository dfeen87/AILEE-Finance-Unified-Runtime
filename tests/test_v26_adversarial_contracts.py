"""Deterministic adversarial contracts for v26 governance and SELL evidence.

These tests exercise public interfaces, not private runtime implementation
details. All inputs are synthetic; no broker or network is involved.
"""
import itertools
import math
from concurrent.futures import ThreadPoolExecutor
from threading import Barrier, Event, Lock

import pytest

from ailee_finance.domains.finance.sell_governance import consensus_validation
from core.finance_kernel.kernel_context import FinanceKernelContext
from core.finance_kernel.unified_runtime import UnifiedRuntimeOperator


SEVERITIES = (0.0, math.nextafter(80.0, -math.inf), 80.0,
              math.nextafter(80.0, math.inf), 100.0)


@pytest.mark.parametrize("authority", ["absent", False, True])
@pytest.mark.parametrize("strict", [False, True])
@pytest.mark.parametrize("stress", [0, 1, 2])
@pytest.mark.parametrize("escalate", [False, True])
def test_combined_faults_never_grant_unearned_authority(authority, strict, stress, escalate):
    # Exercise combinations rather than testing each safety layer in isolation.
    for severity, degraded, stream_fault, clamp in itertools.product(
        SEVERITIES, (False, True), (False, True), (0.0, 1.0)
    ):
        frame = {
            "cycle_sequence_id": 0, "timestamp_ns": 1,
            "enforce_strict_lock": strict, "stress_level": stress,
            "auto_escalate_faults": escalate,
            "anomaly_active": True, "anomaly_severity": severity,
            "stream_degraded": degraded, "trigger_stress_escalation": stream_fault,
            "msgam_risk_elevated": True, "msgam_clamp_limit": clamp,
        }
        if authority != "absent":
            frame["meta_execution_ready"] = authority
        result = UnifiedRuntimeOperator().execute(frame)
        crisis = stress == 2 or (escalate and (stream_fault or severity > 80.0))
        eligible = authority is True and not crisis and clamp > 0.0
        assert result["execution_permitted"] is eligible, (frame, result)
        if crisis:
            assert result["fault_escalated"] == 1, (frame, result)
            assert result["recommended_execution_scale"] == 0.0, (frame, result)
        for field in ("system_confidence", "recommended_execution_scale",
                      "aggregate_risk_score", "systemic_stability_index",
                      "resilience_factor"):
            value = result[field]
            assert math.isfinite(value) and 0.0 <= value <= 1.0, (field, frame, result)


@pytest.mark.parametrize("kill,hardware", [(True, False), (False, True), (True, True)])
@pytest.mark.parametrize("strict", [False, True])
def test_safety_veto_dominates_positive_authorization(kill, hardware, strict):
    ctx = FinanceKernelContext("test-ledger", "test-session",
                               metadata={"kill_switch": kill, "hardware_fault": hardware})
    result = UnifiedRuntimeOperator(context=ctx).execute({
        "meta_execution_ready": True, "enforce_strict_lock": strict,
        "cycle_sequence_id": 0, "timestamp_ns": 1,
    })
    assert result["execution_permitted"] is False
    assert result["execution_ready"] == 0
    assert result["recommended_execution_scale"] == 0.0
    assert result["hft_freeze_active"] is True


def test_concurrent_replay_allows_at_most_one_cycle():
    class BlockingMetadataContext:
        def __init__(self):
            self.block_metadata = False
            self.read_count = 0
            self.read_lock = Lock()
            self.concurrent_read = Event()

        @property
        def metadata(self):
            if self.block_metadata:
                with self.read_lock:
                    self.read_count += 1
                    is_first_read = self.read_count == 1
                    if self.read_count == 2:
                        self.concurrent_read.set()
                if is_first_read:
                    self.concurrent_read.wait(timeout=1)
            return {}

    context = BlockingMetadataContext()
    op = UnifiedRuntimeOperator(context=context)
    op.execute({"cycle_sequence_id": 0, "timestamp_ns": 1, "meta_execution_ready": True})
    context.block_metadata = True
    workers = 8
    barrier = Barrier(workers)

    def evaluate():
        barrier.wait(timeout=10)
        try:
            return op.execute({"cycle_sequence_id": 1, "timestamp_ns": 2,
                               "meta_execution_ready": True})["execution_permitted"]
        except ValueError as exc:
            assert "replay" in str(exc)
            return "replay"

    with ThreadPoolExecutor(max_workers=workers) as pool:
        futures = [pool.submit(evaluate) for _ in range(workers)]
        results = [future.result(timeout=15) for future in futures]
    assert results.count(True) == 1, results
    assert results.count("replay") == workers - 1, results
    # Rejected replays cannot poison subsequent valid cycles or latch permission.
    assert op.execute({"cycle_sequence_id": 2, "timestamp_ns": 3})["execution_permitted"] is False
    assert op.execute({"cycle_sequence_id": 3, "timestamp_ns": 4,
                       "meta_execution_ready": True})["execution_permitted"] is True


@pytest.mark.parametrize("bad", [math.nextafter(0.0, -math.inf),
                                math.nextafter(1.0, math.inf),
                                math.nan, math.inf, -math.inf])
def test_one_bad_feed_cannot_be_hidden_by_valid_consensus(bad):
    valid = [{"price": 100.0, "confidence": 1.0}] * 2
    invalid = {"price": 100.0, "confidence": bad}
    for feeds in itertools.permutations([*valid, invalid]):
        assert consensus_validation(feeds) == 0.0


@pytest.mark.parametrize("confidence", [0.0, math.nextafter(0.0, math.inf),
                                       math.nextafter(1.0, -math.inf), 1.0])
def test_confidence_boundary_single_feed(confidence):
    assert consensus_validation([{"price": 100.0, "confidence": confidence}]) == confidence * 0.70


@pytest.mark.parametrize("exponent", [-900, -500, 0, 500, 900])
def test_consensus_is_invariant_to_feed_order_and_exact_binary_rescaling(exponent):
    feeds = [{"price": 1.0, "confidence": 0.75},
             {"price": 1.0 + 1.0 / 128.0, "confidence": 0.5},
             {"price": 1.0 - 1.0 / 128.0, "confidence": 0.875}]
    reference = consensus_validation(feeds)
    assert 0.0 < reference <= 1.0
    scaled = [dict(feed, price=math.ldexp(feed["price"], exponent)) for feed in feeds]
    for permutation in itertools.permutations(scaled):
        assert consensus_validation(permutation) == pytest.approx(reference, abs=1e-14, rel=1e-14)
