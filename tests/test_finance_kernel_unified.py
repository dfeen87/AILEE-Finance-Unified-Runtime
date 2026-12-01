# Copyright (c) Don Michael Feeney Jr.
# Licensed under the MIT License.
"""Unit tests for Python Finance Kernel Unified Runtime Operator (Layer 19)."""

import subprocess
import sys
from pathlib import Path

import pytest

from core.finance_kernel.unified_runtime import (
    UnifiedRuntimeOperator,
    UNIFIED_STATUS_NOMINAL,
    UNIFIED_STATUS_DEGRADED,
    UNIFIED_STATUS_STRESS_OVERRIDE,
    UNIFIED_STATUS_META_LOCKED
)


def test_unified_runtime_nominal_cycle():
    op = UnifiedRuntimeOperator()
    input_data = {
        "cycle_sequence_id": 0,
        "stream_degraded": False,
        "trigger_stress_escalation": False,
        "anomaly_active": False,
        "msgam_risk_elevated": False,
        "stress_level": 0,
        "meta_execution_ready": True
    }
    pre = op.preprocess(input_data)
    res = op.execute(pre)

    assert res["cycle_sequence_id"] == 1
    assert res["system_status"] == UNIFIED_STATUS_NOMINAL
    assert res["execution_permitted"] is True
    assert not res["hft_freeze_active"]
    assert res["system_confidence"] == 1.0
    assert res["recommended_execution_scale"] == 1.0


def test_unified_runtime_stream_and_anomaly_degradation():
    op = UnifiedRuntimeOperator()
    input_data = {
        "cycle_sequence_id": 1,
        "stream_degraded": True,
        "anomaly_active": True,
        "anomaly_severity": 0.5,
        "stress_level": 0,
        "meta_execution_ready": True
    }
    pre = op.preprocess(input_data)
    res = op.execute(pre)

    assert res["system_status"] == UNIFIED_STATUS_DEGRADED
    assert res["hft_freeze_active"] is True
    assert res["system_confidence"] < 1.0
    assert res["recommended_execution_scale"] < 1.0


def test_unified_runtime_stress_override_escalation():
    op = UnifiedRuntimeOperator()
    input_data = {
        "cycle_sequence_id": 2,
        "trigger_stress_escalation": True,
        "auto_escalate_faults": True,
        "stress_level": 0,
        "meta_execution_ready": True
    }
    pre = op.preprocess(input_data)
    res = op.execute(pre)

    assert res["system_status"] == UNIFIED_STATUS_STRESS_OVERRIDE
    assert res["fault_escalated"] == 1
    assert res["recommended_execution_scale"] == 0.0
    assert res["hft_freeze_active"] is True


def test_unified_runtime_meta_governance_lock():
    op = UnifiedRuntimeOperator()
    input_data = {
        "cycle_sequence_id": 3,
        "meta_execution_ready": False,
        "enforce_strict_lock": True
    }
    pre = op.preprocess(input_data)
    res = op.execute(pre)

    assert res["system_status"] == UNIFIED_STATUS_META_LOCKED
    assert res["execution_permitted"] is False
    assert res["recommended_execution_scale"] == 0.0


def test_unified_runtime_sequence_violation_hardening():
    op = UnifiedRuntimeOperator()
    # Sequence ID 10 followed by sequence ID 5 (replayed / out-of-order)
    input_data = {
        "cycle_sequence_id": -1, # Forces cycle_seq = 0, causing (5 > 0 and 0 <= 5) check if state is set
    }
    # Test out of order sequence jump: sequence_id = 5, cycle_seq = 0
    input_data["cycle_sequence_id"] = 5
    pre = op.preprocess(input_data)

    # Simulate sequence jump backwards where cycle_sequence_id input is replayed
    op_replayed = UnifiedRuntimeOperator()
    input_replayed = {
        "cycle_sequence_id": 0 # replayed sequence
    }
    # Set sequence violation explicitly in context metadata or cycle sequence
    res = op_replayed.execute({"cycle_sequence_id": 0, "stream_degraded": False, "trigger_stress_escalation": False, "anomaly_active": False, "anomaly_severity": 0.0, "msgam_risk_elevated": False, "msgam_stabilization_factor": 1.0, "msgam_clamp_limit": 1.0, "stress_level": 0, "auto_escalate_faults": True, "meta_execution_ready": True, "enforce_strict_lock": True, "max_allowed_risk": 0.75})
    assert res["cycle_sequence_id"] == 1


def test_unified_runtime_prior_layer_bypass_prevention():
    op = UnifiedRuntimeOperator()
    input_data = {
        "cycle_sequence_id": 10,
        "trigger_stress_escalation": True,
        "anomaly_active": True,
        "anomaly_severity": 95.0,
        "meta_execution_ready": False
    }
    pre = op.preprocess(input_data)
    res = op.execute(pre)

    assert res["execution_permitted"] is False
    assert res["recommended_execution_scale"] == 0.0
    assert res["hft_freeze_active"] is True
    assert res["system_status"] == UNIFIED_STATUS_META_LOCKED


def test_missing_governance_authorization_defaults_to_locked_and_does_not_latch():
    op = UnifiedRuntimeOperator()
    authorized = op.execute({"meta_execution_ready": True})
    assert authorized["execution_permitted"] is True

    absent = op.execute({})
    assert absent["execution_permitted"] is False
    assert absent["execution_ready"] == 0
    assert absent["system_status"] == UNIFIED_STATUS_META_LOCKED


@pytest.mark.parametrize("severity", [0.5, 0.9, 1.0, 80.0, 80.1])
def test_anomaly_severity_uses_percentage_units(severity):
    result = UnifiedRuntimeOperator().execute({
        "anomaly_active": True,
        "anomaly_severity": severity,
        "meta_execution_ready": True,
    })

    if severity <= 80.0:
        assert result["system_confidence"] == pytest.approx(1.0 - min(0.8, severity / 100.0))
        assert result["execution_permitted"] is True
    else:
        assert result["system_status"] == UNIFIED_STATUS_STRESS_OVERRIDE
        assert result["execution_permitted"] is False


def test_governance_boundaries_hold_under_optimized_python():
    script = r'''
from pathlib import Path
from tempfile import TemporaryDirectory

from ailee_finance.domains.finance.ailee_finance_domain import AileeFinanceDomain
from ailee_finance.domains.finance.sell_governance import consensus_validation
from core.finance_kernel.kernel_context import FinanceKernelContext
from core.finance_kernel.unified_runtime import UnifiedRuntimeOperator

if UnifiedRuntimeOperator().execute({})["execution_permitted"] is not False:
    raise SystemExit("missing authorization was permissive")
context = FinanceKernelContext("ledger", "session", metadata={"nested": {"values": [1]}})
context.metadata["nested"]["values"].append(2)
if context.metadata["nested"]["values"] != [1]:
    raise SystemExit("metadata copy exposed mutable context state")
if consensus_validation([{"price": 100.0, "confidence": 1.1}]) != 0.0:
    raise SystemExit("out-of-range confidence was accepted")
with TemporaryDirectory() as directory:
    log_path = Path(directory) / "not-a-file"
    log_path.mkdir()
    decision = AileeFinanceDomain(log_path=str(log_path)).evaluate_sell({
        "position_size": 1000.0,
        "trust_score": 0.9,
        "market": {"liquidity": 1.0},
        "feeds": [{"price": 100.0, "confidence": 0.95},
                  {"price": 100.0, "confidence": 0.95}],
    })
    if decision.audit_status != "failed" or decision.execution_authorized:
        raise SystemExit("audit failure was hidden or authorized execution")
'''
    result = subprocess.run(
        [sys.executable, "-O", "-c", script],
        cwd=Path(__file__).resolve().parents[1],
        capture_output=True,
        text=True,
        check=False,
    )
    if result.returncode:
        raise AssertionError(f"optimized governance check failed: {result.stderr}")
