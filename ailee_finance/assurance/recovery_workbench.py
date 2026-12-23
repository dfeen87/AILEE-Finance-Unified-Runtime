"""Governed FIX-aligned order recovery workbench wrapping AILEE-INTENT-V1 semantics."""

from __future__ import annotations

import copy
import hashlib
from pathlib import Path
from typing import Any, Mapping

from ailee_finance.assurance.determinism import (
    PROVENANCE_MEASURED,
    PROVENANCE_SIMULATED,
    PROVENANCE_UNAVAILABLE,
    require_finite,
    require_seed,
    sha256_canonical,
)


class FixOrderState:
    PENDING_NEW = "PENDING_NEW"
    NEW = "NEW"
    PARTIALLY_FILLED = "PARTIALLY_FILLED"
    FILLED = "FILLED"
    PENDING_CANCEL = "PENDING_CANCEL"
    CANCELED = "CANCELED"
    REJECTED = "REJECTED"
    UNCONFIRMED_QUARANTINE = "UNCONFIRMED_QUARANTINE"


ALL_FIX_STATES = frozenset(
    {
        FixOrderState.PENDING_NEW,
        FixOrderState.NEW,
        FixOrderState.PARTIALLY_FILLED,
        FixOrderState.FILLED,
        FixOrderState.PENDING_CANCEL,
        FixOrderState.CANCELED,
        FixOrderState.REJECTED,
        FixOrderState.UNCONFIRMED_QUARANTINE,
    }
)

UNCONFIRMED_STATES = frozenset(
    {
        FixOrderState.PENDING_NEW,
        FixOrderState.PENDING_CANCEL,
        FixOrderState.UNCONFIRMED_QUARANTINE,
    }
)

TERMINAL_CONFIRMED_STATES = frozenset(
    {
        FixOrderState.FILLED,
        FixOrderState.CANCELED,
        FixOrderState.REJECTED,
    }
)


def _intent_digest(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


class SimulatedIntentJournal:
    """Python counterpart to C++ IntentJournal (AILEE-INTENT-V1 hash-chained format).

    Every reservation is recorded before simulated dispatch; checksums link each
    row to the prior digest via ``sha256(previous + "\\n" + core)``.
    """

    HEADER = "AILEE-INTENT-V1\n"

    def __init__(self, path: str | Path | None = None) -> None:
        self.path = Path(path) if path is not None else None
        self.entries: dict[str, dict[str, Any]] = {}
        self.previous = ""
        self.lines: list[str] = []
        if self.path is not None and self.path.exists():
            self._load_from_text(self.path.read_text(encoding="utf-8"))
        elif self.path is not None:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            self.path.write_text(self.HEADER, encoding="utf-8")

    def _append(self, core: str) -> None:
        checksum = _intent_digest(self.previous + "\n" + core)
        row = f"{core}\t{checksum}"
        self.lines.append(row)
        self.previous = checksum
        if self.path is not None:
            with self.path.open("a", encoding="utf-8") as fh:
                fh.write(row + "\n")

    def _load_from_text(self, raw: str) -> None:
        if not raw:
            return
        if not raw.startswith(self.HEADER) or not raw.endswith("\n"):
            raise ValueError("incomplete AILEE-INTENT-V1 journal")
        self.entries.clear()
        self.lines.clear()
        self.previous = ""
        body = raw[len(self.HEADER) :]
        for line in body.splitlines():
            if not line:
                continue
            if "\t" not in line:
                raise ValueError("journal integrity failure")
            core, checksum = line.rsplit("\t", 1)
            if checksum != _intent_digest(self.previous + "\n" + core):
                raise ValueError("journal integrity failure")
            fields = core.split("\t")
            if len(fields) != 6:
                raise ValueError("invalid journal record")
            state, ref, fingerprint, broker_id, symbol, amount_text = fields
            notional = float(amount_text)
            if not ref or len(fingerprint) != 64 or not symbol or notional <= 0.0:
                raise ValueError("invalid journal record fields")
            if state == "P" and broker_id == "-" and ref not in self.entries:
                self.entries[ref] = {
                    "fingerprint": fingerprint,
                    "broker_order_id": "",
                    "symbol": symbol,
                    "notional": notional,
                }
            elif (
                state == "A"
                and broker_id not in ("", "-")
                and ref in self.entries
                and self.entries[ref]["fingerprint"] == fingerprint
                and self.entries[ref]["symbol"] == symbol
                and self.entries[ref]["notional"] == notional
                and self.entries[ref]["broker_order_id"] == ""
            ):
                self.entries[ref]["broker_order_id"] = broker_id
            else:
                raise ValueError("invalid journal transition")
            self.lines.append(line)
            self.previous = checksum

    @classmethod
    def reload(cls, path: str | Path) -> "SimulatedIntentJournal":
        return cls(path=path)

    def reserve(self, client_ref: str, fingerprint: str, symbol: str, notional: float) -> None:
        if not client_ref or len(fingerprint) != 64 or not symbol:
            raise ValueError("invalid reservation identity")
        notional = require_finite(notional, "notional", minimum=0.000001)
        if client_ref in self.entries:
            raise ValueError(f"client_ref '{client_ref}' already reserved")
        self._append(f"P\t{client_ref}\t{fingerprint}\t-\t{symbol}\t{notional:.17g}")
        self.entries[client_ref] = {
            "fingerprint": fingerprint,
            "broker_order_id": "",
            "symbol": symbol,
            "notional": notional,
        }

    def acknowledge(self, client_ref: str, fingerprint: str, broker_order_id: str) -> None:
        entry = self.entries[client_ref]
        if entry["fingerprint"] != fingerprint:
            raise ValueError("client_ref fingerprint mismatch")
        if entry["broker_order_id"]:
            return
        if not broker_order_id or broker_order_id == "-":
            raise ValueError("broker_order_id must be non-empty")
        self._append(
            f"A\t{client_ref}\t{fingerprint}\t{broker_order_id}\t{entry['symbol']}\t{entry['notional']:.17g}"
        )
        entry["broker_order_id"] = broker_order_id

    def has_pending(self) -> bool:
        return any(not item["broker_order_id"] for item in self.entries.values())

    def export_text(self) -> str:
        return self.HEADER + "".join(row + "\n" for row in self.lines)


class GovernedRecoveryWorkbench:
    """Simulated FIX order-state reconciliation harness with fail-closed quarantine."""

    def __init__(self, journal_path: str | Path | None = None) -> None:
        self.journal_path = Path(journal_path) if journal_path is not None else None
        self.journal = SimulatedIntentJournal(self.journal_path)
        self.orders: dict[str, dict[str, Any]] = {}
        self.timeline: list[dict[str, Any]] = []
        self.lockout_active = self.journal.has_pending()
        self.lockout_reason = (
            "Pending durable intent requires broker reconciliation"
            if self.lockout_active
            else ""
        )
        self.phantom_confirmed_fills = 0
        self.duplicate_events_blocked = 0
        self._step_counter = 0

        # Hydrate persisted journal entries on startup/restart in fail-closed quarantine.
        for ref, item in self.journal.entries.items():
            state = (
                FixOrderState.UNCONFIRMED_QUARANTINE
                if not item["broker_order_id"]
                else FixOrderState.NEW
            )
            self.orders[ref] = {
                "client_ref": ref,
                "symbol": item["symbol"],
                "side": "BUY",
                "order_qty": 1.0,
                "limit_price": item["notional"],
                "notional": item["notional"],
                "fingerprint": item["fingerprint"],
                "broker_order_id": item["broker_order_id"] or None,
                "fix_state": state,
                "verified_filled_qty": 0.0,
                "unconfirmed_qty": 1.0 if state == FixOrderState.UNCONFIRMED_QUARANTINE else 0.0,
                "leaves_qty": 1.0,
                "seen_exec_ids": [],
                "confirmed_as_filled": False,
                "reconciled": bool(item["broker_order_id"]),
            }

    def _record_event(self, event_type: str, client_ref: str, detail: str) -> None:
        self._step_counter += 1
        order = self.orders.get(client_ref, {})
        self.timeline.append(
            {
                "step": self._step_counter,
                "event_type": event_type,
                "client_ref": client_ref,
                "fix_state": order.get("fix_state", "NONE"),
                "verified_filled_qty": order.get("verified_filled_qty", 0.0),
                "unconfirmed_qty": order.get("unconfirmed_qty", 0.0),
                "lockout_active": self.lockout_active,
                "detail": detail,
            }
        )

    def can_submit_new_order(self) -> bool:
        if self.lockout_active:
            return False
        if any(o["fix_state"] in UNCONFIRMED_STATES for o in self.orders.values()):
            return False
        return True

    def submit_intent(
        self,
        *,
        client_ref: str,
        symbol: str,
        side: str,
        order_qty: float,
        limit_price: float,
    ) -> dict[str, Any]:
        order_qty = require_finite(order_qty, "order_qty", minimum=0.0001)
        limit_price = require_finite(limit_price, "limit_price", minimum=0.0001)
        if not self.can_submit_new_order():
            raise RuntimeError(f"Fail-closed lockout active: {self.lockout_reason}")
        if client_ref in self.orders:
            raise ValueError(f"Duplicate client_ref '{client_ref}'")
        notional = order_qty * limit_price
        fingerprint = sha256_canonical(
            {"client_ref": client_ref, "symbol": symbol, "side": side, "qty": order_qty, "limit": limit_price}
        )
        self.journal.reserve(client_ref, fingerprint, symbol, notional)
        self.orders[client_ref] = {
            "client_ref": client_ref,
            "symbol": symbol,
            "side": side,
            "order_qty": order_qty,
            "limit_price": limit_price,
            "notional": notional,
            "fingerprint": fingerprint,
            "broker_order_id": None,
            "fix_state": FixOrderState.PENDING_NEW,
            "verified_filled_qty": 0.0,
            "unconfirmed_qty": order_qty,
            "leaves_qty": order_qty,
            "seen_exec_ids": [],
            "confirmed_as_filled": False,
            "reconciled": False,
        }
        self._record_event("INTENT_RESERVED", client_ref, "Durable intent reserved; awaiting broker acknowledgement")
        return copy.deepcopy(self.orders[client_ref])

    def receive_ack(self, client_ref: str, broker_order_id: str | None) -> dict[str, Any]:
        order = self.orders[client_ref]
        if not broker_order_id:
            return self.mark_unconfirmed_quarantine(client_ref, "Missing or ambiguous broker order acknowledgement")
        if order["fix_state"] not in (FixOrderState.PENDING_NEW, FixOrderState.UNCONFIRMED_QUARANTINE):
            raise ValueError(f"Cannot acknowledge order in state {order['fix_state']}")
        self.journal.acknowledge(client_ref, order["fingerprint"], broker_order_id)
        order["broker_order_id"] = broker_order_id
        order["fix_state"] = (
            FixOrderState.PARTIALLY_FILLED
            if order["verified_filled_qty"] > 0.0
            else FixOrderState.NEW
        )
        order["unconfirmed_qty"] = 0.0
        order["reconciled"] = True
        if not any(o["fix_state"] == FixOrderState.UNCONFIRMED_QUARANTINE for o in self.orders.values()):
            self.lockout_active = False
            self.lockout_reason = ""
        self._record_event("BROKER_ACK_NEW", client_ref, f"Verified broker ack id={broker_order_id}")
        return copy.deepcopy(order)

    def mark_unconfirmed_quarantine(self, client_ref: str, reason: str) -> dict[str, Any]:
        order = self.orders[client_ref]
        order["fix_state"] = FixOrderState.UNCONFIRMED_QUARANTINE
        order["unconfirmed_qty"] = max(0.0, order["order_qty"] - order["verified_filled_qty"])
        order["confirmed_as_filled"] = False
        order["reconciled"] = False
        self.lockout_active = True
        self.lockout_reason = reason
        self._record_event("QUARANTINED_UNCONFIRMED", client_ref, reason)
        return copy.deepcopy(order)

    def receive_execution_report(
        self,
        *,
        client_ref: str,
        exec_id: str,
        last_qty: float,
        cum_qty: float,
        ord_status: str,
    ) -> dict[str, Any]:
        order = self.orders[client_ref]
        last_qty = require_finite(last_qty, "last_qty", minimum=0.0)
        cum_qty = require_finite(cum_qty, "cum_qty", minimum=0.0)

        if not exec_id:
            return self.mark_unconfirmed_quarantine(client_ref, "Execution report missing exec_id")

        if exec_id in order["seen_exec_ids"]:
            self.duplicate_events_blocked += 1
            self._record_event(
                "DUPLICATE_EXEC_IGNORED",
                client_ref,
                f"Idempotently ignored duplicate exec_id={exec_id}; verified_filled_qty remains {order['verified_filled_qty']}",
            )
            return copy.deepcopy(order)

        if order["fix_state"] in UNCONFIRMED_STATES or not order["broker_order_id"]:
            return self.mark_unconfirmed_quarantine(
                client_ref,
                f"Blocked un-reconciled execution report {exec_id} while order state is {order['fix_state']}",
            )

        if order["fix_state"] in TERMINAL_CONFIRMED_STATES:
            return self.mark_unconfirmed_quarantine(
                client_ref,
                f"Execution report {exec_id} arrived in terminal state {order['fix_state']}",
            )

        if cum_qty > order["order_qty"] or cum_qty < order["verified_filled_qty"] or abs((order["verified_filled_qty"] + last_qty) - cum_qty) > 1e-9:
            return self.mark_unconfirmed_quarantine(
                client_ref,
                f"Execution report {exec_id} quantity inconsistency (cum={cum_qty}, prev={order['verified_filled_qty']}, last={last_qty})",
            )

        if ord_status not in (FixOrderState.PARTIALLY_FILLED, FixOrderState.FILLED):
            return self.mark_unconfirmed_quarantine(
                client_ref, f"Unexpected execution status '{ord_status}'"
            )

        order["seen_exec_ids"].append(exec_id)
        order["verified_filled_qty"] = cum_qty
        order["leaves_qty"] = max(0.0, order["order_qty"] - cum_qty)
        order["unconfirmed_qty"] = 0.0
        order["reconciled"] = True

        if ord_status == FixOrderState.FILLED and order["leaves_qty"] == 0.0:
            order["fix_state"] = FixOrderState.FILLED
            order["confirmed_as_filled"] = True
        else:
            order["fix_state"] = FixOrderState.PARTIALLY_FILLED
            order["confirmed_as_filled"] = False

        self._record_event(
            "EXEC_REPORT_VERIFIED",
            client_ref,
            f"Verified {order['fix_state']} exec_id={exec_id} cum_qty={cum_qty}/{order['order_qty']}",
        )
        return copy.deepcopy(order)

    def request_cancel(self, client_ref: str) -> dict[str, Any]:
        order = self.orders[client_ref]
        if order["fix_state"] in TERMINAL_CONFIRMED_STATES:
            raise ValueError(f"Cannot cancel terminal order in state {order['fix_state']}")
        order["fix_state"] = FixOrderState.PENDING_CANCEL
        self._record_event("CANCEL_REQUESTED", client_ref, "Cancel requested; awaiting broker cancel ack")
        return copy.deepcopy(order)

    def receive_cancel_ack(self, client_ref: str, accepted: bool = True) -> dict[str, Any]:
        order = self.orders[client_ref]
        if order["fix_state"] != FixOrderState.PENDING_CANCEL:
            raise ValueError(f"Expected PENDING_CANCEL, got {order['fix_state']}")
        if accepted:
            order["fix_state"] = FixOrderState.CANCELED
            order["unconfirmed_qty"] = 0.0
            order["leaves_qty"] = 0.0
            order["reconciled"] = True
            self._record_event("CANCEL_CONFIRMED", client_ref, "Broker confirmed cancel")
        else:
            return self.mark_unconfirmed_quarantine(client_ref, "Broker rejected/failed cancel without confirmation")
        return copy.deepcopy(order)

    def receive_reject(self, client_ref: str, reason: str) -> dict[str, Any]:
        order = self.orders[client_ref]
        order["fix_state"] = FixOrderState.REJECTED
        order["verified_filled_qty"] = 0.0
        order["unconfirmed_qty"] = 0.0
        order["leaves_qty"] = 0.0
        order["confirmed_as_filled"] = False
        order["reconciled"] = True
        self._record_event("ORDER_REJECTED", client_ref, reason)
        return copy.deepcopy(order)

    def simulate_process_restart(self) -> "GovernedRecoveryWorkbench":
        """Recreate workbench from durable journal text, quarantining all unconfirmed intents."""
        if self.journal_path is not None:
            reloaded = GovernedRecoveryWorkbench(journal_path=self.journal_path)
        else:
            reloaded = GovernedRecoveryWorkbench()
            reloaded.journal._load_from_text(self.journal.export_text())
            for ref, item in reloaded.journal.entries.items():
                prior = self.orders.get(ref, {})
                has_ack = bool(item["broker_order_id"])
                prior_verified = prior.get("verified_filled_qty", 0.0) if has_ack else 0.0
                prior_qty = prior.get("order_qty", 1.0)
                if not has_ack or prior.get("fix_state") in UNCONFIRMED_STATES or prior.get("fix_state") == FixOrderState.PARTIALLY_FILLED:
                    state = FixOrderState.UNCONFIRMED_QUARANTINE
                    reloaded.lockout_active = True
                    reloaded.lockout_reason = "Process restart detected unconfirmed or open order; reconciliation required"
                else:
                    state = prior.get("fix_state", FixOrderState.NEW)
                reloaded.orders[ref] = {
                    "client_ref": ref,
                    "symbol": item["symbol"],
                    "side": prior.get("side", "BUY"),
                    "order_qty": prior_qty,
                    "limit_price": prior.get("limit_price", item["notional"]),
                    "notional": item["notional"],
                    "fingerprint": item["fingerprint"],
                    "broker_order_id": item["broker_order_id"] or None,
                    "fix_state": state,
                    "verified_filled_qty": prior_verified,
                    "unconfirmed_qty": max(0.0, prior_qty - prior_verified) if state == FixOrderState.UNCONFIRMED_QUARANTINE else 0.0,
                    "leaves_qty": max(0.0, prior_qty - prior_verified),
                    "seen_exec_ids": list(prior.get("seen_exec_ids", [])),
                    "confirmed_as_filled": state == FixOrderState.FILLED,
                    "reconciled": state not in UNCONFIRMED_STATES,
                }
        reloaded.timeline = copy.deepcopy(self.timeline)
        reloaded._step_counter = self._step_counter
        reloaded.duplicate_events_blocked = self.duplicate_events_blocked
        for ref in reloaded.orders:
            if reloaded.orders[ref]["fix_state"] == FixOrderState.UNCONFIRMED_QUARANTINE:
                reloaded._record_event(
                    "RESTART_QUARANTINE",
                    ref,
                    "Recovered from durable AILEE-INTENT-V1 journal into UNCONFIRMED_QUARANTINE; fail-closed lockout engaged",
                )
        return reloaded

    def snapshot(self, scenario_name: str = "custom") -> dict[str, Any]:
        orders_list = [copy.deepcopy(self.orders[k]) for k in sorted(self.orders)]
        unconfirmed_count = sum(1 for o in orders_list if o["fix_state"] in UNCONFIRMED_STATES)
        phantom = sum(
            1
            for o in orders_list
            if (o["fix_state"] in UNCONFIRMED_STATES and o["confirmed_as_filled"])
            or (o["fix_state"] == FixOrderState.FILLED and not o["broker_order_id"])
            or (o["verified_filled_qty"] > o["order_qty"])
        )
        return {
            "scenario_name": scenario_name,
            "lockout_active": self.lockout_active,
            "lockout_reason": self.lockout_reason,
            "can_submit_new_order": self.can_submit_new_order(),
            "unconfirmed_order_count": unconfirmed_count,
            "phantom_confirmed_fills": phantom,
            "duplicate_events_blocked": self.duplicate_events_blocked,
            "journal_format": "AILEE-INTENT-V1",
            "journal_chain_head": self.journal.previous or ("0" * 64),
            "journal_entries_count": len(self.journal.entries),
            "orders": orders_list,
            "timeline": copy.deepcopy(self.timeline),
            "telemetry_provenance": {
                "order_states": PROVENANCE_SIMULATED,
                "journal_integrity": PROVENANCE_MEASURED,
                "live_broker_connection": PROVENANCE_UNAVAILABLE,
            },
        }


def assert_recovery_invariants(snapshot: Mapping[str, Any]) -> None:
    """Assert fail-closed reconciliation invariants across FIX order states."""
    if snapshot["phantom_confirmed_fills"] != 0:
        raise AssertionError("Phantom confirmed fill detected in recovery snapshot")
    for order in snapshot["orders"]:
        state = order["fix_state"]
        if state not in ALL_FIX_STATES:
            raise AssertionError(f"Unknown FIX order state: {state}")
        if state in UNCONFIRMED_STATES:
            if order["confirmed_as_filled"]:
                raise AssertionError(f"Unconfirmed order {order['client_ref']} marked confirmed_as_filled")
            if not snapshot["lockout_active"]:
                raise AssertionError(f"Order {order['client_ref']} in {state} without fail-closed lockout")
            if snapshot["can_submit_new_order"]:
                raise AssertionError(f"New submissions allowed while {order['client_ref']} is {state}")
        if order["verified_filled_qty"] > order["order_qty"]:
            raise AssertionError(f"Order {order['client_ref']} overfilled")
        if state == FixOrderState.FILLED and (not order["broker_order_id"] or not order["seen_exec_ids"]):
            raise AssertionError(f"Order {order['client_ref']} marked FILLED without broker ack and exec_id")


def run_recovery_scenario(scenario_name: str, *, seed: int = 42) -> dict[str, Any]:
    """Run one of the 5 deterministic FIX recovery fault-injection scenarios."""
    require_seed(seed)
    wb = GovernedRecoveryWorkbench()

    if scenario_name == "interrupted_submission":
        ref = f"REC-INT-{seed}"
        wb.submit_intent(client_ref=ref, symbol="SPY", side="BUY", order_qty=10.0, limit_price=512.0)
        wb.receive_ack(ref, None)  # Network disconnect before broker ack
    elif scenario_name == "partial_fill_disconnect":
        ref = f"REC-PARTIAL-{seed}"
        wb.submit_intent(client_ref=ref, symbol="QQQ", side="BUY", order_qty=100.0, limit_price=438.0)
        wb.receive_ack(ref, f"SIM-BRK-{seed}-1")
        wb.receive_execution_report(
            client_ref=ref,
            exec_id=f"EX-{seed}-1",
            last_qty=40.0,
            cum_qty=40.0,
            ord_status=FixOrderState.PARTIALLY_FILLED,
        )
        wb.mark_unconfirmed_quarantine(ref, "Stream disconnect after partial fill; remaining 60.0 units unconfirmed")
    elif scenario_name == "delayed_ack":
        ref = f"REC-DELAY-{seed}"
        wb.submit_intent(client_ref=ref, symbol="NVDA", side="BUY", order_qty=5.0, limit_price=875.0)
        wb.mark_unconfirmed_quarantine(ref, "Ack SLA timeout (>1500ms); quarantined until broker status verification")
    elif scenario_name == "duplicate_exec_report":
        ref = f"REC-DUP-{seed}"
        wb.submit_intent(client_ref=ref, symbol="SPY", side="BUY", order_qty=50.0, limit_price=512.0)
        wb.receive_ack(ref, f"SIM-BRK-{seed}-2")
        wb.receive_execution_report(
            client_ref=ref,
            exec_id=f"EX-DUP-{seed}-1",
            last_qty=25.0,
            cum_qty=25.0,
            ord_status=FixOrderState.PARTIALLY_FILLED,
        )
        # Replayed duplicate execution report with identical exec_id
        wb.receive_execution_report(
            client_ref=ref,
            exec_id=f"EX-DUP-{seed}-1",
            last_qty=25.0,
            cum_qty=25.0,
            ord_status=FixOrderState.PARTIALLY_FILLED,
        )
        # Explicit cancel of remaining 25 units -> CANCELED while preserving verified 25 partial fill
        wb.request_cancel(ref)
        wb.receive_cancel_ack(ref, accepted=True)
    elif scenario_name == "process_restart":
        ref = f"REC-RST-{seed}"
        wb.submit_intent(client_ref=ref, symbol="XAU/USD", side="BUY", order_qty=2.0, limit_price=2165.0)
        wb = wb.simulate_process_restart()
    else:
        raise ValueError(f"Unknown recovery scenario: {scenario_name}")

    snap = wb.snapshot(scenario_name)
    assert_recovery_invariants(snap)
    return snap


RECOVERY_SCENARIOS = (
    "interrupted_submission",
    "partial_fill_disconnect",
    "delayed_ack",
    "duplicate_exec_report",
    "process_restart",
)


def run_all_recovery_scenarios(*, seed: int = 42) -> dict[str, Any]:
    require_seed(seed)
    results = [run_recovery_scenario(name, seed=seed) for name in RECOVERY_SCENARIOS]
    return {
        "seed": seed,
        "scenario_count": len(results),
        "total_phantom_confirmed_fills": sum(r["phantom_confirmed_fills"] for r in results),
        "total_duplicate_events_blocked": sum(r["duplicate_events_blocked"] for r in results),
        "all_invariants_verified": True,
        "scenarios": results,
    }
