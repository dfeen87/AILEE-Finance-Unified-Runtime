"""Deterministic primitives, canonical SHA-256 hashing, and telemetry provenance tags."""

from __future__ import annotations

import hashlib
import json
import math
from typing import Any

PROVENANCE_SIMULATED = "SIMULATED"
PROVENANCE_MEASURED = "MEASURED"
PROVENANCE_UNAVAILABLE = "UNAVAILABLE"
VALID_PROVENANCE = frozenset(
    {PROVENANCE_SIMULATED, PROVENANCE_MEASURED, PROVENANCE_UNAVAILABLE}
)


def require_finite(
    value: Any,
    name: str,
    *,
    minimum: float | None = None,
    maximum: float | None = None,
) -> float:
    """Validate that ``value`` is a finite real number (never bool/string/NaN/Inf)."""
    if isinstance(value, (bool, str, bytes, bytearray)):
        raise ValueError(f"{name} must be a finite real number")
    try:
        number = float(value)
    except (TypeError, ValueError, OverflowError) as error:
        raise ValueError(f"{name} must be a finite real number") from error
    if not math.isfinite(number):
        raise ValueError(f"{name} must be finite")
    if minimum is not None and number < minimum:
        raise ValueError(f"{name} must be >= {minimum}")
    if maximum is not None and number > maximum:
        raise ValueError(f"{name} must be <= {maximum}")
    return number


def require_seed(seed: Any) -> int:
    """Validate an explicit integer PRNG seed."""
    if type(seed) is not int:
        raise ValueError("seed must be an integer")
    if seed < 0 or seed > 0xFFFFFFFF:
        raise ValueError("seed must be in [0, 2**32 - 1]")
    return seed


class Mulberry32:
    """Deterministic 32-bit seeded PRNG matching the JavaScript studio engine."""

    def __init__(self, seed: int) -> None:
        self.initial_seed = require_seed(seed)
        self.state = self.initial_seed & 0xFFFFFFFF

    @staticmethod
    def _imul32(a: int, b: int) -> int:
        """Emulate 32-bit signed/unsigned wraparound multiplication (Math.imul)."""
        return ((a & 0xFFFFFFFF) * (b & 0xFFFFFFFF)) & 0xFFFFFFFF

    def next_u32(self) -> int:
        self.state = (self.state + 0x6D2B79F5) & 0xFFFFFFFF
        t = self.state
        t = self._imul32(t ^ (t >> 15), t | 1)
        t = (t ^ ((t + self._imul32(t ^ (t >> 7), t | 61)) & 0xFFFFFFFF)) & 0xFFFFFFFF
        return (t ^ (t >> 14)) & 0xFFFFFFFF

    def next_float(self) -> float:
        return self.next_u32() / 4294967296.0

    def uniform(self, low: float, high: float) -> float:
        lo = require_finite(low, "low")
        hi = require_finite(high, "high")
        if hi < lo:
            raise ValueError("high must be >= low")
        return lo + (hi - lo) * self.next_float()


def validate_canonical_value(value: Any, path: str = "payload") -> None:
    """Reject non-JSON types, non-string dict keys, and non-finite floats."""
    if value is None or type(value) in (str, bool, int):
        return
    if type(value) is float:
        if not math.isfinite(value):
            raise ValueError(f"{path} numeric value must be finite")
        return
    if isinstance(value, (list, tuple)):
        for idx, item in enumerate(value):
            validate_canonical_value(item, f"{path}[{idx}]")
        return
    if isinstance(value, dict):
        for key, item in value.items():
            if type(key) is not str:
                raise ValueError(f"{path} map keys must be strings")
            validate_canonical_value(item, f"{path}.{key}")
        return
    raise ValueError(f"{path} uses unsupported canonical JSON type: {type(value).__name__}")


def canonical_json(value: Any) -> str:
    """Serialize ``value`` into deterministic, sorted-key, compact UTF-8 JSON."""
    validate_canonical_value(value)
    return json.dumps(
        value,
        sort_keys=True,
        separators=(",", ":"),
        ensure_ascii=False,
        allow_nan=False,
    )


def sha256_canonical(value: Any) -> str:
    """Return the lowercase 64-character SHA-256 hex digest of canonical JSON."""
    return hashlib.sha256(canonical_json(value).encode("utf-8")).hexdigest()


def validate_provenance_map(provenance: dict[str, str]) -> dict[str, str]:
    """Validate that every telemetry provenance label is one of the 3 allowed states."""
    if not isinstance(provenance, dict) or not provenance:
        raise ValueError("telemetry_provenance must be a non-empty mapping")
    cleaned: dict[str, str] = {}
    for key, tag in provenance.items():
        if type(key) is not str or not key:
            raise ValueError("telemetry_provenance keys must be non-empty strings")
        if tag not in VALID_PROVENANCE:
            raise ValueError(
                f"Invalid telemetry provenance '{tag}' for '{key}'; "
                f"expected one of {sorted(VALID_PROVENANCE)}"
            )
        cleaned[key] = tag
    return cleaned
