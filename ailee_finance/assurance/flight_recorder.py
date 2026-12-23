"""Portable, hash-chained Decision Flight Recorder for deterministic audit replay."""

from __future__ import annotations

import copy
from typing import Any, Mapping, Sequence

from ailee_finance.assurance.determinism import (
    canonical_json,
    require_finite,
    require_seed,
    sha256_canonical,
    validate_canonical_value,
    validate_provenance_map,
)

GENESIS_HASH = "0" * 64
VALID_VERDICTS = frozenset({"ALLOW", "REVIEW", "DENY"})
FLIGHT_RECORD_SCHEMA_VERSION = "ailee-decision-flight-record/v1"


class DecisionFlightRecorder:
    """Append-only SHA-256 hash-chained recorder for AI decision assurance evidence."""

    def __init__(self) -> None:
        self._records: list[dict[str, Any]] = []

    def __len__(self) -> int:
        return len(self._records)

    @property
    def records(self) -> list[dict[str, Any]]:
        return copy.deepcopy(self._records)

    def record(
        self,
        *,
        decision_id: str,
        seed: int,
        timestamp_epoch: int | float,
        inputs: Mapping[str, Any],
        source_freshness: Mapping[str, Any],
        policy_version: str,
        governance_verdict: str,
        binding_constraints: Sequence[Any],
        unresolved_uncertainties: Sequence[Any],
        telemetry_provenance: Mapping[str, str],
        extra: Mapping[str, Any] | None = None,
    ) -> dict[str, Any]:
        """Validate, hash-chain, and store a portable canonical decision flight record."""
        if not self.verify_chain():
            raise ValueError("Decision flight recorder chain integrity failure")

        if type(decision_id) is not str or not decision_id:
            raise ValueError("decision_id must be a non-empty string")
        seed = require_seed(seed)
        require_finite(timestamp_epoch, "timestamp_epoch", minimum=0.0)
        if type(policy_version) is not str or not policy_version:
            raise ValueError("policy_version must be a non-empty string")
        if governance_verdict not in VALID_VERDICTS:
            raise ValueError(f"governance_verdict must be one of {sorted(VALID_VERDICTS)}")
        if not isinstance(inputs, Mapping):
            raise ValueError("inputs must be a mapping")
        if not isinstance(source_freshness, Mapping):
            raise ValueError("source_freshness must be a mapping")
        if not isinstance(binding_constraints, (list, tuple)):
            raise ValueError("binding_constraints must be a sequence")
        if not isinstance(unresolved_uncertainties, (list, tuple)):
            raise ValueError("unresolved_uncertainties must be a sequence")

        provenance_clean = validate_provenance_map(dict(telemetry_provenance))
        inputs_snapshot = copy.deepcopy(dict(inputs))
        freshness_snapshot = copy.deepcopy(dict(source_freshness))
        constraints_snapshot = copy.deepcopy(list(binding_constraints))
        uncertainties_snapshot = copy.deepcopy(list(unresolved_uncertainties))

        validate_canonical_value(inputs_snapshot, "inputs")
        validate_canonical_value(freshness_snapshot, "source_freshness")
        validate_canonical_value(constraints_snapshot, "binding_constraints")
        validate_canonical_value(uncertainties_snapshot, "unresolved_uncertainties")

        inputs_digest = sha256_canonical(inputs_snapshot)
        previous_hash = self._records[-1]["record_hash"] if self._records else GENESIS_HASH

        body: dict[str, Any] = {
            "schema_version": FLIGHT_RECORD_SCHEMA_VERSION,
            "sequence": len(self._records) + 1,
            "decision_id": decision_id,
            "seed": seed,
            "timestamp_epoch": timestamp_epoch,
            "inputs_digest": inputs_digest,
            "source_freshness": freshness_snapshot,
            "policy_version": policy_version,
            "governance_verdict": governance_verdict,
            "binding_constraints": constraints_snapshot,
            "unresolved_uncertainties": uncertainties_snapshot,
            "telemetry_provenance": provenance_clean,
            "previous_record_hash": previous_hash,
        }
        if extra is not None:
            extra_snapshot = copy.deepcopy(dict(extra))
            validate_canonical_value(extra_snapshot, "extra")
            body["assurance_context"] = extra_snapshot

        record_hash = sha256_canonical(body)
        full_record = dict(body)
        full_record["record_hash"] = record_hash

        self._records.append(copy.deepcopy(full_record))
        return full_record

    @classmethod
    def verify_records(cls, records: Sequence[Mapping[str, Any]]) -> bool:
        """Verify hash linkage and per-record SHA-256 integrity across a sequence."""
        expected_prev = GENESIS_HASH
        try:
            for idx, rec in enumerate(records, 1):
                if rec.get("sequence") != idx:
                    return False
                if rec.get("previous_record_hash") != expected_prev:
                    return False
                if rec.get("governance_verdict") not in VALID_VERDICTS:
                    return False
                unsigned = {k: v for k, v in rec.items() if k != "record_hash"}
                expected_hash = sha256_canonical(unsigned)
                if rec.get("record_hash") != expected_hash:
                    return False
                expected_prev = expected_hash
            return True
        except Exception:
            return False

    def verify_chain(self) -> bool:
        return self.verify_records(self._records)

    def export_canonical_json(self) -> str:
        """Return deterministic, byte-identical canonical JSON for the entire chain."""
        return canonical_json(
            {
                "schema_version": FLIGHT_RECORD_SCHEMA_VERSION,
                "chain_verified": self.verify_chain(),
                "record_count": len(self._records),
                "head_hash": self._records[-1]["record_hash"] if self._records else GENESIS_HASH,
                "records": self._records,
            }
        )
