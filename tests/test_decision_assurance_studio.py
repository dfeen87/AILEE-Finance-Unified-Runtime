"""Tests for the AILEE Finance Decision Assurance Studio & dashboard determinism."""

from __future__ import annotations

import json
import math
from pathlib import Path
import re
import shutil
import subprocess
import sys

import pytest

from ailee_finance import __version__ as RUNTIME_VERSION
from ailee_finance.assurance import (
    DecisionFlightRecorder,
    DependencyModelSignal,
    FailureProfile,
    FixOrderState,
    GovernedRecoveryWorkbench,
    Mulberry32,
    PROVENANCE_MEASURED,
    PROVENANCE_SIMULATED,
    PROVENANCE_UNAVAILABLE,
    RECOVERY_SCENARIOS,
    STATUS_BOUNDED,
    STATUS_INSUFFICIENT_EVIDENCE,
    SimulatedIntentJournal,
    assert_recovery_invariants,
    build_assurance_bundle,
    compare_policies,
    compute_risk_envelope,
    evaluate_dependency_consensus,
    run_all_recovery_scenarios,
    run_recovery_scenario,
    run_seeded_scenario,
    sha256_canonical,
)

ROOT = Path(__file__).resolve().parents[1]
DASHBOARD_DIR = ROOT / "ailee_plugins" / "plugins" / "dashboard"


def test_dashboard_has_zero_math_random_and_preserves_version():
    js_and_html = list(DASHBOARD_DIR.rglob("*.js")) + list(DASHBOARD_DIR.rglob("*.html"))
    assert js_and_html, "Expected dashboard JS/HTML files"
    offenders = []
    for path in js_and_html:
        text = path.read_text(encoding="utf-8")
        if "Math.random" in text:
            offenders.append(str(path.relative_to(ROOT)))
    assert offenders == [], f"Unexpected Math.random() found in: {offenders}"

    index_html = (DASHBOARD_DIR / "index.html").read_text(encoding="utf-8")
    assert re.search(rf'class="v-tag">V{re.escape(RUNTIME_VERSION)}</span>', index_html)
    assert "js/studio_engine.js" in index_html
    assert "js/studio_fixtures.js" in index_html


def test_deterministic_seeded_replay_byte_identical_and_tamper_evident():
    run1 = run_seeded_scenario(seed=42, policy="baseline_v1", failure_profile=FailureProfile())
    run2 = run_seeded_scenario(seed=42, policy="baseline_v1", failure_profile=FailureProfile())

    assert run1["chain_verified"] is True
    assert run1["head_record_hash"] == run2["head_record_hash"]
    assert run1["canonical_flight_log_json"] == run2["canonical_flight_log_json"]

    required_fields = {
        "decision_id",
        "seed",
        "timestamp_epoch",
        "inputs_digest",
        "source_freshness",
        "policy_version",
        "governance_verdict",
        "binding_constraints",
        "unresolved_uncertainties",
        "telemetry_provenance",
        "record_hash",
    }
    allowed_prov = {PROVENANCE_SIMULATED, PROVENANCE_MEASURED, PROVENANCE_UNAVAILABLE}
    for rec in run1["flight_records"]:
        assert required_fields <= set(rec.keys())
        assert rec["governance_verdict"] in {"ALLOW", "REVIEW", "DENY"}
        assert set(rec["telemetry_provenance"].values()) <= allowed_prov
        assert rec["telemetry_provenance"]["market_prices"] == PROVENANCE_SIMULATED
        assert rec["telemetry_provenance"]["live_broker_execution"] == PROVENANCE_UNAVAILABLE

    tampered = json.loads(json.dumps(run1["flight_records"]))
    tampered[0]["governance_verdict"] = "DENY" if tampered[0]["governance_verdict"] != "DENY" else "ALLOW"
    assert DecisionFlightRecorder.verify_records(tampered) is False

    different_seed = run_seeded_scenario(seed=99, policy="baseline_v1", failure_profile=FailureProfile())
    assert different_seed["head_record_hash"] != run1["head_record_hash"]


def test_side_by_side_policy_comparison_flips_cleanly():
    comp = compare_policies(seed=42, failure_profile=FailureProfile(), policy_a="baseline_v1", policy_b="strict_v2")
    assert comp["flip_count"] >= 1
    flipped_rows = [row for row in comp["comparisons"] if row["flipped"]]
    assert flipped_rows
    for row in flipped_rows:
        assert row["verdict_a"] != row["verdict_b"]
        assert row["flipping_constraints"], f"Flipped decision {row['decision_id']} must expose flipping constraints"

    # Compound failures escalate baseline ALLOW decisions to DENY
    crisis = compare_policies(
        seed=42,
        failure_profile=FailureProfile(stale_data=True, feed_divergence=True, liquidity_drop=True, delayed_ack=True),
        policy_a="baseline_v1",
        policy_b="strict_v2",
    )
    assert all(dec["governance_verdict"] == "DENY" for dec in crisis["run_a"]["decisions"])
    assert all(dec["governance_verdict"] == "DENY" for dec in crisis["run_b"]["decisions"])


def test_dependency_aware_consensus_flags_common_mode_failures():
    independent = [
        DependencyModelSignal(1, 0.01, 0.90, "polygon_sip", "momentum_v1", "ny4"),
        DependencyModelSignal(2, 0.012, 0.88, "cme_direct", "macro_v2", "ch1"),
        DependencyModelSignal(3, 0.009, 0.92, "nasdaq_itch", "stat_v1", "us-east-1a"),
    ]
    res_ind = evaluate_dependency_consensus(independent, min_effective_confirmations=2.0)
    assert res_ind["raw_models_agreed"] == 3
    assert res_ind["effective_confirmations"] == 3.0
    assert res_ind["common_mode_flagged"] is False
    assert res_ind["consensus_passed_independent"] is True

    shared_provider = [
        DependencyModelSignal(1, 0.01, 0.90, "single_feed", "momentum_v1", "ny4"),
        DependencyModelSignal(2, 0.012, 0.88, "single_feed", "macro_v2", "ch1"),
        DependencyModelSignal(3, 0.009, 0.92, "single_feed", "stat_v1", "us-east-1a"),
    ]
    res_prov = evaluate_dependency_consensus(shared_provider, min_effective_confirmations=2.0)
    assert res_prov["raw_models_agreed"] == 3
    assert res_prov["effective_confirmations"] < 1.5
    assert res_prov["common_mode_flagged"] is True
    assert res_prov["consensus_passed_raw"] is True
    assert res_prov["consensus_passed_independent"] is False
    assert "COMMON_MODE_SHARED_DATA_PROVIDER" in res_prov["common_mode_risk_flags"]
    assert "SINGLE_POINT_OF_FAILURE_PROVIDER" in res_prov["common_mode_risk_flags"]

    clones = [
        DependencyModelSignal(1, 0.01, 0.90, "same_feed", "same_arch", "same_zone"),
        DependencyModelSignal(2, 0.01, 0.90, "same_feed", "same_arch", "same_zone"),
        DependencyModelSignal(3, 0.01, 0.90, "same_feed", "same_arch", "same_zone"),
    ]
    res_clones = evaluate_dependency_consensus(clones, min_effective_confirmations=2.0)
    assert res_clones["raw_models_agreed"] == 3
    assert res_clones["effective_confirmations"] == pytest.approx(1.0, abs=1e-6)
    assert "COMMON_MODE_SHARED_MODEL_ANCESTRY" in res_clones["common_mode_risk_flags"]

    missing_meta = [
        {"model_id": 1, "value": 0.01, "confidence": 0.9, "data_provider": "feed_a"},
        {"model_id": 2, "value": 0.01, "confidence": 0.9, "data_provider": "feed_b", "model_ancestry": "a", "infrastructure_zone": "z"},
    ]
    res_missing = evaluate_dependency_consensus(missing_meta)
    assert res_missing["dependency_metadata_complete"] is False
    assert res_missing["consensus_passed_independent"] is False

    with pytest.raises(ValueError):
        evaluate_dependency_consensus([{"model_id": 1, "value": math.nan, "confidence": 0.9, "data_provider": "a", "model_ancestry": "b", "infrastructure_zone": "c"}])


def test_uncertainty_risk_envelopes_and_insufficient_evidence():
    bounded = compute_risk_envelope(
        signal_strength=0.72,
        confidence=0.90,
        effective_confirmations=2.5,
        required_confirmations=2.0,
        source_freshness_ms={"feed_a": 120.0, "feed_b": 150.0},
        max_staleness_ms=1500.0,
        liquidity_depth_m=200.0,
        min_liquidity_depth_m=50.0,
        bid_ask_spread_bps=6.0,
        max_spread_bps=25.0,
        volatility_pct=14.0,
        dependency_metadata_complete=True,
        feed_divergence_pct=0.002,
        max_feed_divergence_pct=0.015,
        policy_max_exposure=0.80,
        stress_scale=1.0,
    )
    assert bounded["status"] == STATUS_BOUNDED
    assert 0.0 <= bounded["min_exposure"] <= bounded["nominal_exposure"] <= bounded["max_exposure"] <= 0.80
    assert len(bounded["admissible_states"]) == 3

    missing_depth = compute_risk_envelope(
        signal_strength=0.72,
        confidence=0.90,
        effective_confirmations=2.5,
        required_confirmations=2.0,
        source_freshness_ms={"feed_a": 120.0},
        max_staleness_ms=1500.0,
        liquidity_depth_m=None,
        min_liquidity_depth_m=50.0,
        bid_ask_spread_bps=6.0,
        max_spread_bps=25.0,
        volatility_pct=14.0,
        dependency_metadata_complete=True,
    )
    assert missing_depth["status"] == STATUS_INSUFFICIENT_EVIDENCE
    assert missing_depth["min_exposure"] == 0.0
    assert missing_depth["max_exposure"] == 0.0
    assert missing_depth["nominal_exposure"] is None
    assert "MISSING_LIQUIDITY_DEPTH" in missing_depth["insufficiency_reasons"]

    contradictory = compute_risk_envelope(
        signal_strength=0.72,
        confidence=0.90,
        effective_confirmations=2.5,
        required_confirmations=2.0,
        source_freshness_ms={"feed_a": 3200.0},
        max_staleness_ms=1500.0,
        liquidity_depth_m=200.0,
        min_liquidity_depth_m=50.0,
        bid_ask_spread_bps=6.0,
        max_spread_bps=25.0,
        volatility_pct=14.0,
        dependency_metadata_complete=False,
        feed_divergence_pct=0.05,
        max_feed_divergence_pct=0.015,
    )
    assert contradictory["status"] == STATUS_INSUFFICIENT_EVIDENCE
    assert contradictory["min_exposure"] == 0.0 and contradictory["max_exposure"] == 0.0
    assert any(r.startswith("STALE_SOURCES_EXCEED_POLICY") for r in contradictory["insufficiency_reasons"])
    assert any(r.startswith("CONTRADICTORY_FEEDS") for r in contradictory["insufficiency_reasons"])
    assert "INCOMPLETE_DEPENDENCY_METADATA" in contradictory["insufficiency_reasons"]

    split_signals = compute_risk_envelope(
        signal_strength=0.5,
        confidence=0.8,
        effective_confirmations=0.0,
        required_confirmations=2.0,
        source_freshness_ms={"feed_a": 100.0},
        max_staleness_ms=1500.0,
        liquidity_depth_m=200.0,
        min_liquidity_depth_m=50.0,
        bid_ask_spread_bps=6.0,
        max_spread_bps=25.0,
        volatility_pct=14.0,
        dependency_metadata_complete=True,
        contradictory_signals=True,
    )
    assert split_signals["status"] == STATUS_INSUFFICIENT_EVIDENCE
    assert split_signals["min_exposure"] == 0.0 and split_signals["max_exposure"] == 0.0
    assert "CONTRADICTORY_MODEL_SIGNALS" in split_signals["insufficiency_reasons"]
    assert "ZERO_EFFECTIVE_CONFIRMATIONS" in split_signals["insufficiency_reasons"]


def test_governed_recovery_invariants_across_all_fault_scenarios(tmp_path):
    suite = run_all_recovery_scenarios(seed=42)
    assert suite["scenario_count"] == len(RECOVERY_SCENARIOS)
    assert suite["total_phantom_confirmed_fills"] == 0
    assert suite["total_duplicate_events_blocked"] >= 1
    assert suite["all_invariants_verified"] is True

    by_name = {s["scenario_name"]: s for s in suite["scenarios"]}
    assert by_name["interrupted_submission"]["orders"][0]["fix_state"] == FixOrderState.UNCONFIRMED_QUARANTINE
    assert by_name["interrupted_submission"]["lockout_active"] is True

    partial = by_name["partial_fill_disconnect"]["orders"][0]
    assert partial["fix_state"] == FixOrderState.UNCONFIRMED_QUARANTINE
    assert partial["verified_filled_qty"] == 40.0
    assert partial["unconfirmed_qty"] == 60.0
    assert partial["confirmed_as_filled"] is False

    dup = by_name["duplicate_exec_report"]["orders"][0]
    assert dup["fix_state"] == FixOrderState.CANCELED
    assert dup["verified_filled_qty"] == 25.0
    assert by_name["duplicate_exec_report"]["duplicate_events_blocked"] == 1

    # Verify durable file-backed AILEE-INTENT-V1 restart quarantine & tamper detection
    journal_file = tmp_path / "intent.journal"
    wb = GovernedRecoveryWorkbench(journal_path=journal_file)
    wb.submit_intent(client_ref="ORD-RST-1", symbol="SPY", side="BUY", order_qty=10.0, limit_price=500.0)
    with pytest.raises(RuntimeError, match="lockout"):
        wb.submit_intent(client_ref="ORD-RST-2", symbol="QQQ", side="BUY", order_qty=5.0, limit_price=400.0)

    restarted = wb.simulate_process_restart()
    snap = restarted.snapshot("file_restart")
    assert_recovery_invariants(snap)
    assert snap["lockout_active"] is True
    assert snap["can_submit_new_order"] is False
    assert snap["orders"][0]["fix_state"] == FixOrderState.UNCONFIRMED_QUARANTINE

    # Execution reports arriving while an order is quarantined cannot promote it to FILLED
    quarantined_wb = GovernedRecoveryWorkbench()
    quarantined_wb.submit_intent(client_ref="ORD-Q-1", symbol="SPY", side="BUY", order_qty=10.0, limit_price=500.0)
    quarantined_wb.receive_ack("ORD-Q-1", "BRK-Q-1")
    quarantined_wb.mark_unconfirmed_quarantine("ORD-Q-1", "Disconnect before verification")
    after_exec = quarantined_wb.receive_execution_report(
        client_ref="ORD-Q-1", exec_id="EX-Q-1", last_qty=10.0, cum_qty=10.0, ord_status=FixOrderState.FILLED
    )
    assert after_exec["fix_state"] == FixOrderState.UNCONFIRMED_QUARANTINE
    assert after_exec["confirmed_as_filled"] is False
    assert after_exec["verified_filled_qty"] == 0.0

    # Corrupting the durable journal fails closed on reload
    corrupted = journal_file.read_text(encoding="utf-8") + "P\tbad\t" + ("0" * 64) + "\t-\tSPY\t10\tdeadbeef\n"
    journal_file.write_text(corrupted, encoding="utf-8")
    with pytest.raises(ValueError, match="journal integrity"):
        SimulatedIntentJournal.reload(journal_file)


def test_offline_cli_demo_generates_json_md_html_and_zero_deps(tmp_path):
    out_dir = tmp_path / "demo_out"
    res = subprocess.run(
        [sys.executable, "-m", "ailee_finance.assurance", "--demo", "--seed", "42", "--out-dir", str(out_dir)],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=True,
    )
    assert f"v{RUNTIME_VERSION}" in res.stdout
    assert "OFFLINE RESEARCH ONLY" in res.stdout
    bundle_path = out_dir / "decision_assurance_bundle.json"
    md_path = out_dir / "decision_assurance_report.md"
    html_path = out_dir / "decision_assurance_report.html"

    assert bundle_path.is_file()
    assert md_path.is_file()
    assert html_path.is_file()

    bundle = json.loads(bundle_path.read_text(encoding="utf-8"))
    assert bundle["schema_version"] == "ailee-decision-assurance-bundle/v1"
    assert bundle["runtime_version"] == RUNTIME_VERSION
    assert bundle["primary_run"]["chain_verified"] is True
    assert bundle["recovery_workbench"]["total_phantom_confirmed_fills"] == 0
    md_text = md_path.read_text(encoding="utf-8")
    html_text = html_path.read_text(encoding="utf-8")
    assert f"v{RUNTIME_VERSION}" in md_text
    assert "Side-by-Side Counterfactual Policy Comparison" in md_text
    assert f"Decision Assurance Studio v{RUNTIME_VERSION}" in html_text

    # Ensure zero third-party runtime dependencies inside ailee_finance.assurance
    subprocess.run(
        [
            sys.executable,
            "-I",
            "-S",
            "-c",
            (
                f"import sys; sys.path.insert(0, {str(ROOT)!r}); "
                "import ailee_finance.assurance as a; "
                "b = a.build_assurance_bundle(seed=42); "
                "assert b['primary_run']['chain_verified'] and b['policy_comparison']['flip_count'] >= 1"
            ),
        ],
        check=True,
        capture_output=True,
        text=True,
    )


def test_js_engine_parity_and_invariants_with_python():
    node = shutil.which("node")
    if node is None:
        pytest.skip("Node.js not available for JS engine parity verification")
    script = """
    const se = require('./ailee_plugins/plugins/dashboard/js/studio_engine.js');
    const b1 = se.buildStudioBundle(42, {}, 'baseline_v1', 'strict_v2');
    const b2 = se.buildStudioBundle(42, {}, 'baseline_v1', 'strict_v2');
    if (b1.bundle_sha256 !== b2.bundle_sha256) throw new Error('Non-deterministic JS bundle hash');
    if (b1.policy_comparison.flip_count < 1) throw new Error('Expected counterfactual policy flips');
    if (b1.recovery_workbench.total_phantom_confirmed_fills !== 0) throw new Error('Phantom fill detected');
    const rng = se.createMulberry32(42);
    console.log(JSON.stringify({
        u32: rng.nextU32(),
        digest: se.sha256Canonical({b: [2, 3], a: 1}),
        bundleHash: b1.bundle_sha256
    }));
    """
    proc = subprocess.run([node, "-e", script], cwd=ROOT, capture_output=True, text=True, check=True)
    js_out = json.loads(proc.stdout.strip())
    assert js_out["u32"] == Mulberry32(42).next_u32()
    assert js_out["digest"] == sha256_canonical({"b": [2, 3], "a": 1})


def test_strict_decoupling_no_cross_repo_imports():
    targets = list((ROOT / "ailee_finance" / "assurance").rglob("*.py")) + list(DASHBOARD_DIR.rglob("*.js"))
    for path in targets:
        text = path.read_text(encoding="utf-8")
        assert "AILEE-Trust-Layer" not in text
        assert "World-Shard-Continuity" not in text


def test_dashboard_app_initializes_and_renders_all_studio_views_in_node():
    node = shutil.which("node")
    if node is None:
        pytest.skip("Node.js not available for dashboard DOM smoke verification")
    script = r"""
    const fs = require('fs');
    const vm = require('vm');
    const html = fs.readFileSync('ailee_plugins/plugins/dashboard/index.html', 'utf8');
    const ids = Array.from(html.matchAll(/id="([^"]+)"/g)).map(m => m[1]);
    const elements = {};
    const makeEl = (id) => {
        const listeners = {};
        return {
            id,
            value: id === 'studioSeedInput' ? '42' : (id === 'studioPolicyASelect' ? 'baseline_v1' : (id === 'studioPolicyBSelect' ? 'strict_v2' : (id === 'studioLiquidityRegimeSelect' ? 'NORMAL' : (id === 'abiStructSelect' ? 'UnifiedRuntimeState' : 'ALL')))),
            checked: false,
            textContent: '',
            innerHTML: '',
            className: '',
            style: {},
            scrollTop: 0,
            scrollHeight: 100,
            width: 400,
            height: 200,
            parentElement: { getBoundingClientRect: () => ({ width: 400, height: 200 }) },
            classList: {
                _set: new Set(id === 'visCanvasLatency' ? ['active'] : []),
                add(c) { this._set.add(c); },
                remove(c) { this._set.delete(c); },
                contains(c) { return this._set.has(c); }
            },
            attributes: {},
            getAttribute(k) { return this.attributes[k] || null; },
            addEventListener(ev, fn) { (listeners[ev] = listeners[ev] || []).push(fn); },
            dispatchEvent(ev) { (listeners[ev.type] || []).forEach(fn => fn(ev)); },
            appendChild() {},
            querySelectorAll() { return []; },
            getContext() {
                return {
                    clearRect() {}, fillRect() {}, beginPath() {}, moveTo() {}, lineTo() {},
                    closePath() {}, arc() {}, stroke() {}, fill() {}, fillText() {}, setLineDash() {}
                };
            },
            click() {}
        };
    };
    ids.forEach(id => { elements[id] = makeEl(id); });
    const domListeners = {};
    const sandbox = {
        console,
        Math,
        Number,
        String,
        Boolean,
        Array,
        Object,
        Set,
        Map,
        Date,
        JSON,
        URLSearchParams: class { get() { return null; } },
        TextEncoder,
        Uint8Array,
        Uint32Array,
        DataView,
        Blob: class {},
        URL: { createObjectURL: () => 'blob:mock', revokeObjectURL() {} },
        localStorage: { getItem: () => null, setItem() {} },
        setInterval: () => 1,
        clearInterval() {},
        setTimeout: () => 1,
        clearTimeout() {},
        requestAnimationFrame: () => 1,
        location: { search: '', hostname: 'localhost' },
        document: {
            getElementById: (id) => elements[id] || null,
            querySelectorAll: () => [],
            createElement: (tag) => makeEl(tag),
            body: { appendChild() {}, removeChild() {} }
        },
        addEventListener(ev, fn) { (domListeners[ev] = domListeners[ev] || []).push(fn); }
    };
    sandbox.window = sandbox;
    sandbox.globalThis = sandbox;
    const files = [
        'ailee_plugins/plugins/dashboard/js/components/bullishness_selector.js',
        'ailee_plugins/plugins/dashboard/js/studio_engine.js',
        'ailee_plugins/plugins/dashboard/js/studio_fixtures.js',
        'ailee_plugins/plugins/dashboard/webgl_renderer.js',
        'ailee_plugins/plugins/dashboard/app.js'
    ];
    files.forEach(f => vm.runInNewContext(fs.readFileSync(f, 'utf8'), sandbox, { filename: f }));
    (domListeners.DOMContentLoaded || []).forEach(fn => fn());

    const mustBePopulated = [
        'decisionTimelineTrack', 'flightRecordInspector', 'counterfactualMatrixBody',
        'consensusMatrixBody', 'envelopeDetailGrid', 'recoveryWorkbenchBody',
        'assetMatrixBody', 'deskMatrixBody', 'layerStackGrid', 'tickerTrack'
    ];
    mustBePopulated.forEach(id => {
        if (!elements[id].innerHTML || elements[id].innerHTML.trim().length < 20) {
            throw new Error('Element not populated: ' + id);
        }
    });
    if (!elements.headerLatencyProv.textContent.includes('SIMULATED')) {
        throw new Error('Expected SIMULATED provenance tag on header latency');
    }
    if (!elements.headerBrokerProv.textContent.includes('UNAVAILABLE')) {
        throw new Error('Expected UNAVAILABLE provenance tag on live broker');
    }
    // Simulate toggling stale data + delayed ack and replaying
    elements.toggleStaleData.checked = true;
    elements.toggleDelayedAck.checked = true;
    elements.btnReplayScenario.dispatchEvent({ type: 'click' });
    if (!elements.flightRecordInspector.innerHTML.includes('DENY')) {
        throw new Error('Expected compound failure replay to render DENY verdict');
    }
    console.log('DASHBOARD_SMOKE_OK');
    """
    proc = subprocess.run([node, "-e", script], cwd=ROOT, capture_output=True, text=True, check=True)
    assert "DASHBOARD_SMOKE_OK" in proc.stdout

