#!/usr/bin/env python3
"""Targeted mutation gate: require actual assertion failures for injected defects.

Only temporary copies of tracked repository files are mutated. No broker,
network requests, or production source modifications are involved.
"""
import os
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = "core/finance_kernel/unified_runtime.py"
CONSENSUS = "ailee_finance/domains/finance/sell_governance.py"
CONTEXT = "core/finance_kernel/kernel_context.py"
ADVERSARIAL = "tests/test_v26_adversarial_contracts.py::"
FUZZ = "tests/test_v26_stateful_fuzz.py::"

# Each substitution must match exactly once. A source refactor invalidates the
# mutation definition and fails the gate until the probe is reviewed.
MUTATIONS = (
    ("permissive-missing-authority", RUNTIME,
     'flag("meta_execution_ready", False)', 'flag("meta_execution_ready", True)',
     ADVERSARIAL + "test_combined_faults_never_grant_unearned_authority"),
    ("bypass-hardware-veto", RUNTIME,
     "if kill_switch or hardware_fault or sequence_violation:",
     "if sequence_violation:",
     ADVERSARIAL + "test_safety_veto_dominates_positive_authorization"),
    ("shift-anomaly-threshold", RUNTIME,
     'if input_data["anomaly_severity"] > 80.0:',
     'if input_data["anomaly_severity"] >= 80.0:',
     ADVERSARIAL + "test_combined_faults_never_grant_unearned_authority"),
    ("accept-equal-sequence-replay", RUNTIME,
     'input_data["cycle_sequence_id"] <= self._last_input_sequence',
     'input_data["cycle_sequence_id"] < self._last_input_sequence',
     FUZZ + "test_stateful_governance_fuzz"),
    ("accept-equal-timestamp-replay", RUNTIME,
     'input_data["timestamp_ns"] <= self._last_timestamp',
     'input_data["timestamp_ns"] < self._last_timestamp',
     FUZZ + "test_stateful_governance_fuzz"),
    ("remove-runtime-lock", RUNTIME,
     '        with self._runtime_lock:\n            return self._execute_cycle(input_data)',
     '        return self._execute_cycle(input_data)',
     ADVERSARIAL + "test_concurrent_replay_allows_at_most_one_cycle"),
    ("remove-zero-scale-veto", RUNTIME,
     " and advisory.recommended_execution_scale > 0.0)", ")",
     ADVERSARIAL + "test_combined_faults_never_grant_unearned_authority"),
    ("accept-out-of-range-confidence", CONSENSUS,
     "if not 0.0 <= conf <= 1.0:", "if False:",
     ADVERSARIAL + "test_one_bad_feed_cannot_be_hidden_by_valid_consensus"),
    ("leak-mutable-governance-metadata", CONTEXT,
     "return copy.deepcopy(self.__metadata)", "return self.__metadata",
     "tests/test_finance_kernel_context.py::test_context_metadata_isolated_from_retained_and_returned_references"),
)


def run_tests(worktree, selectors, report):
    env = dict(os.environ, PYTHONPATH=str(worktree),
               PYTHONDONTWRITEBYTECODE="1", PYTEST_ADDOPTS="")
    report.unlink(missing_ok=True)
    result = subprocess.run(
        [current_python(), "-B", "-m", "pytest", "-q", "--tb=short",
         "-p", "no:cacheprovider", "--junitxml", str(report), *selectors],
        cwd=worktree, env=env, capture_output=True, text=True, timeout=120,
    )
    if not report.exists():
        raise RuntimeError(
            f"Missing pytest report (interpreter={current_python()}): "
            f"{result.stdout}\n{result.stderr}"
        )
    cases = ET.parse(report).getroot().findall(".//testcase")
    if not cases or any(case.find("error") is not None or
                        case.find("skipped") is not None for case in cases):
        raise RuntimeError(f"Empty, skipped, or broken test run: {result.stdout}\n{result.stderr}")
    failures = [case for case in cases if case.find("failure") is not None]
    return result, cases, failures


def current_python():
    configured = os.environ.get("PYTHON")
    if configured:
        return configured
    roots = []
    virtual_env = os.environ.get("VIRTUAL_ENV")
    if virtual_env:
        roots.append(Path(virtual_env))
    if sys.prefix != sys.base_prefix:
        roots.append(Path(sys.prefix))
    for root in roots:
        candidates = (
            root / "bin" / "python",
            root / "Scripts" / "python.exe",
        )
        for candidate in candidates:
            if candidate.is_file():
                return str(candidate)
    return sys.executable


def main():
    with tempfile.TemporaryDirectory(prefix="ailee-mutations-") as directory:
        temp = Path(directory)
        worktree = temp / "repo"
        worktree.mkdir()
        archive = temp / "source.tar"
        with archive.open("wb") as output:
            subprocess.run(["git", "archive", "--format=tar", "HEAD"], cwd=ROOT,
                           stdout=output, check=True, timeout=60)
        with tarfile.open(archive) as bundle:
            bundle.extractall(worktree, filter="data")
        report = temp / "pytest.xml"
        selectors = list(dict.fromkeys(m[4] for m in MUTATIONS))
        baseline, _, failures = run_tests(worktree, selectors, report)
        if baseline.returncode != 0 or failures:
            raise RuntimeError("Baseline must pass before mutation testing:\n" +
                               baseline.stdout + baseline.stderr)

        killed = []
        for name, filename, old, new, selector in MUTATIONS:
            path = worktree / filename
            original = path.read_text(encoding="utf-8")
            if original.count(old) != 1:
                raise RuntimeError(f"{name}: mutation anchor must match exactly once")
            path.write_text(original.replace(old, new, 1), encoding="utf-8")
            try:
                result, cases, failures = run_tests(worktree, [selector], report)
                if result.returncode == 0 and not failures:
                    print(f"SURVIVED {name}", flush=True)
                    continue
                if result.returncode != 1 or not failures:
                    raise RuntimeError(f"{name}: infrastructure/test error, not a killed mutant:\n" +
                                       result.stdout + result.stderr)
                # Reject unexpected exceptions masquerading as useful detections.
                for case in failures:
                    failure = case.find("failure")
                    message = (failure.get("message", "") + "\n" + (failure.text or ""))
                    assertion_failure = (
                        failure.get("message", "").startswith("assert ") or
                        "AssertionError" in failure.get("type", "") or
                        "AssertionError" in message or "DID NOT RAISE" in message
                    )
                    if not assertion_failure:
                        raise RuntimeError(f"{name}: non-assertion failure:\n{message}")
                killed.append(name)
                print(f"KILLED {name} ({len(failures)}/{len(cases)} selected cases failed)", flush=True)
            finally:
                path.write_text(original, encoding="utf-8")

        print(f"Targeted mutation score: {len(killed)}/{len(MUTATIONS)}", flush=True)
        if len(killed) != len(MUTATIONS):
            raise SystemExit(1)


if __name__ == "__main__":
    main()
