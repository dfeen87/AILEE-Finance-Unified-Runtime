"""Differential tests of the shared, positive-price SELL consensus contract.

The standalone C++ driver is compiled without Python headers, so it cannot
silently route the comparison through the Python implementation.
"""
import itertools
import math
import os
from pathlib import Path
import random
import shlex
import shutil
import subprocess
import sys

import pytest

from ailee_finance.domains.finance.sell_governance import consensus_validation

ROOT = Path(__file__).resolve().parents[1]
SEED = 260004


@pytest.fixture(scope="module")
def native_driver(tmp_path_factory):
    compiler = shlex.split(os.environ.get("CXX", "g++"))
    if not compiler or not shutil.which(compiler[0]):
        if os.environ.get("AILEE_REQUIRE_NATIVE_DIFFERENTIAL") == "1":
            pytest.fail("Required native differential compiler is unavailable")
        pytest.skip("Native differential tests need a C++ compiler")
    executable = tmp_path_factory.mktemp("native-consensus") / (
        "consensus.exe" if sys.platform == "win32" else "consensus"
    )
    subprocess.run([
        *compiler, "-std=c++20", "-O2", "-Wall", "-Wextra",
        "-I", str(ROOT / "include"),
        str(ROOT / "tests/v26_native_consensus_driver.cpp"),
        str(ROOT / "src/ailee_finance_governor.cpp"), "-o", str(executable),
    ], check=True, timeout=120, cwd=ROOT)
    return executable


def corpus():
    # Finite positive prices are the common domain. Signed/zero multi-feed
    # semantics intentionally differ in the reviewed baseline.
    cases = [("empty", [], True)]
    price_edges = [math.ulp(0.0), sys.float_info.min, 1.0, sys.float_info.max]
    confidence_edges = [0.0, math.ulp(0.0), math.nextafter(1.0, 0.0), 1.0]
    for p, c in itertools.product(price_edges, confidence_edges):
        cases.append(("single-edge", [(p, c)], False))
        cases.append(("equal-edge", [(p, c), (p, c)], False))
    for bad in [math.nan, math.inf, -math.inf]:
        cases.append(("bad-price", [(100.0, 1.0), (bad, 1.0)], True))
    for bad in [math.nextafter(0.0, -math.inf), math.nextafter(1.0, math.inf),
                math.nan, math.inf, -math.inf, sys.float_info.max]:
        for feeds in itertools.permutations([(100.0, 0.9), (101.0, 0.8), (100.0, bad)]):
            cases.append(("bad-confidence", list(feeds), True))
    rng = random.Random(SEED)
    for index in range(256):
        exponent = rng.choice([-1022, -900, -500, 0, 500, 900, 1022])
        n = rng.randint(1, 16)
        # Keep every price positive and finite even at extreme exponents.
        feeds = [(math.ldexp(1.0 + rng.randrange(512) / 1024, exponent),
                  rng.randrange(1025) / 1024) for _ in range(n)]
        if index % 4 == 0:
            feeds[0] = (math.ulp(0.0), feeds[0][1])
        rng.shuffle(feeds)
        cases.append((f"seed-{SEED}-{index}", feeds, False))
    return cases


def test_native_python_sell_consensus_differential(native_driver):
    cases = corpus()
    # Hexadecimal float text preserves the exact binary64 values, including
    # subnormals; the C++ driver uses strtod rather than throwing on underflow.
    payload = "".join(
        str(len(feeds)) + " " + " ".join(
            f"{p.hex()} {c.hex()}" for p, c in feeds
        ) + "\n" for _, feeds, _ in cases
    )
    result = subprocess.run([str(native_driver)], input=payload, text=True,
                            capture_output=True, check=True, timeout=30)
    lines = result.stdout.splitlines()
    assert len(lines) == len(cases), result.stdout
    for (label, feeds, must_neutralize), line in zip(cases, lines):
        native, allowed, level = map(float, line.split())
        expected = consensus_validation([
            {"price": p, "confidence": c} for p, c in feeds
        ])
        detail = (label, feeds, expected, native)
        assert math.isfinite(native) and 0.0 <= native <= 1.0, detail
        assert math.isfinite(allowed) and 0.0 <= allowed <= 1000.0, detail
        assert level in (0, 1, 2, 3), detail
        if must_neutralize:
            assert native == expected == 0.0, detail
        elif 0.0 < expected < 1e-100:
            # Do not let a large absolute tolerance hide tiny positive values.
            assert native > 0.0, detail
            assert abs(native - expected) <= max(8 * math.ulp(expected), 1e-12 * expected), detail
        else:
            assert math.isclose(native, expected, rel_tol=1e-12, abs_tol=2e-14), detail
