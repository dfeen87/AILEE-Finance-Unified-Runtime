# Copyright (c) Don Michael Feeney Jr.
# Licensed under the MIT License.
"""Unit tests for the Finance Runtime Kernel Context."""

from concurrent.futures import ThreadPoolExecutor

import pytest

from core.finance_kernel.kernel_context import FinanceKernelContext
from core.finance_kernel.kernel_errors import KernelContextError

def test_context_creation():
    ctx = FinanceKernelContext(
        ledger_id="test-ledger",
        session_id="test-session",
        user_id="user123",
        environment="test",
        metadata={"source": "api"}
    )
    assert ctx.ledger_id == "test-ledger"
    assert ctx.session_id == "test-session"
    assert ctx.user_id == "user123"
    assert ctx.environment == "test"
    assert ctx.metadata == {"source": "api"}


def test_context_validation():
    # ledger_id cannot be empty
    with pytest.raises(KernelContextError):
        FinanceKernelContext("", "session-123")

    # session_id cannot be empty
    with pytest.raises(KernelContextError):
        FinanceKernelContext("ledger-123", "")


def test_context_immutability():
    ctx = FinanceKernelContext("ledger-1", "session-1")

    with pytest.raises(KernelContextError):
        ctx.ledger_id = "ledger-2"

    with pytest.raises(KernelContextError):
        ctx.environment = "prod"

    with pytest.raises(KernelContextError):
        del ctx.session_id


def test_context_serialization_reconstruction():
    ctx = FinanceKernelContext(
        ledger_id="ledger-1",
        session_id="session-1",
        user_id="user-1",
        environment="prod",
        metadata={"version": 1}
    )

    d = ctx.to_dict()
    assert d["ledger_id"] == "ledger-1"
    assert d["session_id"] == "session-1"
    assert d["user_id"] == "user-1"
    assert d["environment"] == "prod"
    assert d["metadata"] == {"version": 1}

    # Reconstruct
    rebuilt = FinanceKernelContext.from_dict(d)
    assert rebuilt.ledger_id == "ledger-1"
    assert rebuilt.session_id == "session-1"
    assert rebuilt.user_id == "user-1"
    assert rebuilt.environment == "prod"
    assert rebuilt.metadata == {"version": 1}


def test_context_spawn_updates():
    ctx = FinanceKernelContext("ledger-1", "session-1", environment="dev")

    # Spawn updated
    updated = ctx.with_updates(environment="prod", user_id="user-999", metadata={"new": True})

    # Original is unchanged
    assert ctx.environment == "dev"
    assert ctx.user_id is None
    assert ctx.metadata == {}

    # New one has updates
    assert updated.ledger_id == "ledger-1"
    assert updated.session_id == "session-1"
    assert updated.environment == "prod"
    assert updated.user_id == "user-999"
    assert updated.metadata == {"new": True}


def test_context_metadata_isolated_from_retained_and_returned_references():
    supplied = {"kill_switch": True, "nested": {"controls": ["locked"]}}
    ctx = FinanceKernelContext("ledger-1", "session-1", metadata=supplied)

    supplied["kill_switch"] = False
    supplied["nested"]["controls"].append("changed")
    exposed = ctx.metadata
    exposed["kill_switch"] = False
    exposed["nested"]["controls"].append("changed")

    assert ctx.metadata == {"kill_switch": True, "nested": {"controls": ["locked"]}}
    assert not hasattr(ctx, "__dict__")
    assert not hasattr(ctx, "_metadata")

    updated = ctx.with_updates(metadata={"kill_switch": False, "nested": {"controls": []}})
    assert ctx.metadata["kill_switch"] is True
    assert updated.metadata["kill_switch"] is False


@pytest.mark.parametrize("value", [0, 1, None, "false"])
@pytest.mark.parametrize("field", ["kill_switch", "hardware_fault"])
def test_context_rejects_malformed_safety_control_types(field, value):
    with pytest.raises(KernelContextError, match="must be a boolean"):
        FinanceKernelContext("ledger-1", "session-1", metadata={field: value})


def test_context_metadata_concurrent_reads_and_detached_mutations():
    ctx = FinanceKernelContext(
        "ledger-1", "session-1",
        metadata={"hardware_fault": True, "nested": {"items": [1, 2, 3]}},
    )

    def inspect_and_mutate_copy(index):
        copy = ctx.metadata
        copy["nested"]["items"].append(index)
        updated = ctx.with_updates(metadata={
            "hardware_fault": False,
            "nested": {"items": [index]},
        })
        return ctx.to_dict()["metadata"], updated.metadata

    with ThreadPoolExecutor(max_workers=8) as pool:
        results = list(pool.map(inspect_and_mutate_copy, range(64)))

    expected = {"hardware_fault": True, "nested": {"items": [1, 2, 3]}}
    assert all(original == expected for original, _ in results)
    assert all(updated["nested"]["items"] == [index]
               for index, (_, updated) in enumerate(results))
    assert ctx.metadata == expected


@pytest.mark.parametrize("metadata", [[], "invalid", 1])
def test_context_rejects_non_dictionary_metadata(metadata):
    with pytest.raises(KernelContextError, match="metadata must be a dictionary"):
        FinanceKernelContext("ledger-1", "session-1", metadata=metadata)
