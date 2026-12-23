"""Canonical JSON bundle, Markdown, and standalone HTML qualification report exporters."""

from __future__ import annotations

import html
from typing import Any, Mapping

from ailee_finance import __version__ as RUNTIME_VERSION
from ailee_finance.assurance.counterfactual import FailureProfile, compare_policies
from ailee_finance.assurance.determinism import (
    PROVENANCE_MEASURED,
    PROVENANCE_SIMULATED,
    PROVENANCE_UNAVAILABLE,
    canonical_json,
    sha256_canonical,
)

ASSURANCE_BUNDLE_SCHEMA = "ailee-decision-assurance-bundle/v1"


def build_assurance_bundle(
    *,
    seed: int = 42,
    failure_profile: FailureProfile | None = None,
    policy_a: str = "baseline_v1",
    policy_b: str = "strict_v2",
    ticks: int = 8,
    base_epoch: int = 1766500000,
) -> dict[str, Any]:
    """Build the complete canonical JSON bundle across all 5 studio capabilities."""
    comparison = compare_policies(
        seed=seed,
        failure_profile=failure_profile,
        policy_a=policy_a,
        policy_b=policy_b,
        ticks=ticks,
        base_epoch=base_epoch,
    )
    bundle_body = {
        "schema_version": ASSURANCE_BUNDLE_SCHEMA,
        "runtime_version": RUNTIME_VERSION,
        "research_only_notice": (
            "Offline deterministic engineering research bundle. Zero brokerage connectivity, "
            "no API keys, no real order execution, and no profitability or production claims."
        ),
        "seed": seed,
        "base_epoch": base_epoch,
        "telemetry_provenance_legend": {
            PROVENANCE_SIMULATED: "Deterministically synthesized via seeded Mulberry32 scenario model",
            PROVENANCE_MEASURED: "Measured directly by Python runtime kernel evaluation or SHA-256 verification",
            PROVENANCE_UNAVAILABLE: "Live brokerage / hardware telemetry unavailable in offline research mode",
        },
        "failure_profile": comparison["failure_profile"],
        "policy_comparison": {
            "policy_a": comparison["policy_a"],
            "policy_b": comparison["policy_b"],
            "flip_count": comparison["flip_count"],
            "comparisons": comparison["comparisons"],
        },
        "primary_run": {
            "policy_version": comparison["run_a"]["policy"]["policy_version"],
            "verdict_counts": comparison["run_a"]["verdict_counts"],
            "chain_verified": comparison["run_a"]["chain_verified"],
            "head_record_hash": comparison["run_a"]["head_record_hash"],
            "decisions": comparison["run_a"]["decisions"],
            "flight_records": comparison["run_a"]["flight_records"],
        },
        "counterfactual_run": {
            "policy_version": comparison["run_b"]["policy"]["policy_version"],
            "verdict_counts": comparison["run_b"]["verdict_counts"],
            "chain_verified": comparison["run_b"]["chain_verified"],
            "head_record_hash": comparison["run_b"]["head_record_hash"],
            "decisions": comparison["run_b"]["decisions"],
            "flight_records": comparison["run_b"]["flight_records"],
        },
        "recovery_workbench": comparison["run_a"]["recovery_suite"],
    }
    bundle_hash = sha256_canonical(bundle_body)
    return {**bundle_body, "bundle_sha256": bundle_hash}


def render_markdown_report(bundle: Mapping[str, Any]) -> str:
    """Render a human-readable Markdown qualification report from a studio bundle."""
    primary = bundle["primary_run"]
    counter = bundle["counterfactual_run"]
    comp = bundle["policy_comparison"]
    rec = bundle["recovery_workbench"]

    ver = bundle.get("runtime_version", RUNTIME_VERSION)
    lines = [
        f"# AILEE Finance Decision Assurance Studio v{ver} — Qualification Report",
        "",
        "> **Scope Notice:** Offline deterministic research & engineering artifact only. "
        "Zero brokerage connectivity, zero live execution authority, and no profitability claims.",
        "",
        f"- **Runtime Version:** `v{ver}` | **Bundle Schema:** `{bundle['schema_version']}`",
        f"- **Bundle SHA-256:** `{bundle['bundle_sha256']}`",
        f"- **Seed:** `{bundle['seed']}` | **Base Epoch:** `{bundle['base_epoch']}`",
        f"- **Primary Policy (`{primary['policy_version']}`):** "
        f"ALLOW={primary['verdict_counts']['ALLOW']}, REVIEW={primary['verdict_counts']['REVIEW']}, "
        f"DENY={primary['verdict_counts']['DENY']} | Chain Verified=`{primary['chain_verified']}` (`{primary['head_record_hash'][:16]}...`)",
        f"- **Counterfactual Policy (`{counter['policy_version']}`):** "
        f"ALLOW={counter['verdict_counts']['ALLOW']}, REVIEW={counter['verdict_counts']['REVIEW']}, "
        f"DENY={counter['verdict_counts']['DENY']} | Chain Verified=`{counter['chain_verified']}` (`{counter['head_record_hash'][:16]}...`)",
        f"- **Policy Outcome Flips:** `{comp['flip_count']}` across `{len(comp['comparisons'])}` seeded decisions",
        "",
        "## 1. Telemetry Provenance Summary",
        "",
        "| Category | Provenance | Description |",
        "| :--- | :--- | :--- |",
    ]
    for tag, desc in bundle["telemetry_provenance_legend"].items():
        lines.append(f"| `{tag}` | `{tag}` | {desc} |")

    lines.extend(
        [
            "",
            "## 2. Side-by-Side Counterfactual Policy Comparison",
            "",
            f"| Decision | Symbol | {primary['policy_version']} | {counter['policy_version']} | Flipped | Flipping Constraints | Envelope A | Envelope B |",
            "| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |",
        ]
    )
    for row in comp["comparisons"]:
        flips = ", ".join(row["flipping_constraints"]) if row["flipping_constraints"] else "—"
        env_a = row["envelope_status_a"] if row["envelope_status_a"] == "INSUFFICIENT_EVIDENCE" else f"[{row['envelope_a'][0]:.3f}, {row['envelope_a'][1]:.3f}]"
        env_b = row["envelope_status_b"] if row["envelope_status_b"] == "INSUFFICIENT_EVIDENCE" else f"[{row['envelope_b'][0]:.3f}, {row['envelope_b'][1]:.3f}]"
        lines.append(
            f"| `{row['decision_id']}` | `{row['symbol']}` | **{row['verdict_a']}** | **{row['verdict_b']}** | "
            f"`{row['flipped']}` | {flips} | `{env_a}` | `{env_b}` |"
        )

    lines.extend(
        [
            "",
            "## 3. Dependency-Aware Consensus & Risk Envelopes (Primary Run)",
            "",
            "| Decision | Symbol | Raw Agreed | Effective Confirmations | Common-Mode Flags | Risk Envelope | Provenance |",
            "| :--- | :--- | :--- | :--- | :--- | :--- | :--- |",
        ]
    )
    for dec in primary["decisions"]:
        cons = dec["consensus"]
        env = dec["risk_envelope"]
        flags = ", ".join(cons["common_mode_risk_flags"]) if cons["common_mode_risk_flags"] else "NONE"
        env_str = (
            "INSUFFICIENT_EVIDENCE"
            if env["status"] == "INSUFFICIENT_EVIDENCE"
            else f"[{env['min_exposure']:.3f}, {env['max_exposure']:.3f}]"
        )
        prov_summary = (
            f"prices={dec['telemetry_provenance']['market_prices']}, "
            f"depth={dec['telemetry_provenance']['liquidity_and_spread']}, "
            f"kernel={dec['telemetry_provenance']['governance_kernel_verdict']}, "
            f"broker={dec['telemetry_provenance']['live_broker_execution']}"
        )
        lines.append(
            f"| `{dec['decision_id']}` | `{dec['symbol']}` | "
            f"{cons['raw_models_agreed']}/{cons['raw_total_models']} | "
            f"{cons['effective_confirmations']:.2f} | {flags} | `{env_str}` | "
            f"`{prov_summary}` |"
        )

    lines.extend(
        [
            "",
            "## 4. Governed Recovery Reconciliation Workbench (FIX Order States)",
            "",
            f"- **Scenarios Executed:** `{rec['scenario_count']}`",
            f"- **Total Phantom Confirmed Fills:** `{rec['total_phantom_confirmed_fills']}`",
            f"- **Duplicate Execution Reports Blocked:** `{rec['total_duplicate_events_blocked']}`",
            f"- **Invariants Verified:** `{rec['all_invariants_verified']}`",
            "",
            "| Scenario | Final FIX State(s) | Lockout Active | Verified Filled Qty | Unconfirmed Qty | Phantom Fills |",
            "| :--- | :--- | :--- | :--- | :--- | :--- |",
        ]
    )
    for scen in rec["scenarios"]:
        order = scen["orders"][0]
        lines.append(
            f"| `{scen['scenario_name']}` | `{order['fix_state']}` | `{scen['lockout_active']}` | "
            f"`{order['verified_filled_qty']}` | `{order['unconfirmed_qty']}` | `{scen['phantom_confirmed_fills']}` |"
        )

    lines.append("")
    return "\n".join(lines)


def render_html_report(bundle: Mapping[str, Any]) -> str:
    """Render a self-contained standalone HTML qualification report."""
    primary = bundle["primary_run"]
    counter = bundle["counterfactual_run"]
    comp = bundle["policy_comparison"]
    rec = bundle["recovery_workbench"]

    comp_rows = []
    for row in comp["comparisons"]:
        flips = html.escape(", ".join(row["flipping_constraints"]) if row["flipping_constraints"] else "—")
        env_a = "INSUFFICIENT_EVIDENCE" if row["envelope_status_a"] == "INSUFFICIENT_EVIDENCE" else f"[{row['envelope_a'][0]:.3f}, {row['envelope_a'][1]:.3f}]"
        env_b = "INSUFFICIENT_EVIDENCE" if row["envelope_status_b"] == "INSUFFICIENT_EVIDENCE" else f"[{row['envelope_b'][0]:.3f}, {row['envelope_b'][1]:.3f}]"
        cls = ' class="flip-row"' if row["flipped"] else ""
        comp_rows.append(
            f"<tr{cls}><td>{html.escape(row['decision_id'])}</td><td>{html.escape(row['symbol'])}</td>"
            f"<td>{html.escape(row['verdict_a'])}</td><td>{html.escape(row['verdict_b'])}</td>"
            f"<td>{row['flipped']}</td><td>{flips}</td><td>{html.escape(env_a)}</td><td>{html.escape(env_b)}</td></tr>"
        )

    rec_rows = []
    for scen in rec["scenarios"]:
        order = scen["orders"][0]
        rec_rows.append(
            f"<tr><td>{html.escape(scen['scenario_name'])}</td><td>{html.escape(order['fix_state'])}</td>"
            f"<td>{scen['lockout_active']}</td><td>{order['verified_filled_qty']}</td>"
            f"<td>{order['unconfirmed_qty']}</td><td>{scen['phantom_confirmed_fills']}</td></tr>"
        )

    consensus_rows = []
    for dec in primary["decisions"]:
        cons = dec["consensus"]
        env = dec["risk_envelope"]
        flags = html.escape(", ".join(cons["common_mode_risk_flags"]) if cons["common_mode_risk_flags"] else "NONE")
        env_str = (
            "INSUFFICIENT_EVIDENCE"
            if env["status"] == "INSUFFICIENT_EVIDENCE"
            else f"[{env['min_exposure']:.3f}, {env['max_exposure']:.3f}]"
        )
        prov_str = html.escape(
            f"prices={dec['telemetry_provenance']['market_prices']}, "
            f"depth={dec['telemetry_provenance']['liquidity_and_spread']}, "
            f"broker={dec['telemetry_provenance']['live_broker_execution']}"
        )
        consensus_rows.append(
            f"<tr><td>{html.escape(dec['decision_id'])}</td><td>{html.escape(dec['symbol'])}</td>"
            f"<td>{cons['raw_models_agreed']}/{cons['raw_total_models']}</td>"
            f"<td>{cons['effective_confirmations']:.2f}</td><td>{flags}</td>"
            f"<td>{html.escape(env_str)}</td><td>{prov_str}</td></tr>"
        )

    ver = str(bundle.get("runtime_version", RUNTIME_VERSION))
    return f"""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>AILEE Decision Assurance Studio v{html.escape(ver)} Report — Seed {bundle['seed']}</title>
<style>
  body {{ font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif; background: #070c16; color: #e2e8f0; margin: 24px; line-height: 1.45; }}
  h1, h2 {{ color: #00e5ff; font-family: ui-monospace, SFMono-Regular, monospace; }}
  .notice {{ background: #1e293b; border-left: 4px solid #f59e0b; padding: 10px 14px; margin: 12px 0 20px; }}
  .meta {{ display: grid; grid-template-columns: repeat(auto-fit, minmax(220px, 1fr)); gap: 10px; margin-bottom: 20px; }}
  .card {{ background: #0e1626; border: 1px solid #283852; border-radius: 6px; padding: 10px 12px; }}
  .label {{ font-size: 11px; color: #8492a6; font-family: ui-monospace, monospace; }}
  .val {{ font-size: 14px; font-weight: 700; margin-top: 4px; font-family: ui-monospace, monospace; }}
  table {{ width: 100%; border-collapse: collapse; margin-bottom: 22px; font-size: 12px; font-family: ui-monospace, monospace; }}
  th, td {{ border: 1px solid #1e293b; padding: 6px 8px; text-align: left; }}
  th {{ background: #0e1626; color: #94a3b8; }}
  tr.flip-row {{ background: rgba(245, 158, 11, 0.14); }}
</style>
</head>
<body>
  <h1>AILEE Finance Decision Assurance Studio v{html.escape(ver)} — Qualification Report</h1>
  <div class="notice">{html.escape(bundle['research_only_notice'])}</div>
  <div class="meta">
    <div class="card"><div class="label">VERSION / SEED / SCHEMA</div><div class="val">v{html.escape(ver)} / {bundle['seed']} / {html.escape(bundle['schema_version'])}</div></div>
    <div class="card"><div class="label">BUNDLE SHA-256</div><div class="val">{html.escape(bundle['bundle_sha256'][:24])}…</div></div>
    <div class="card"><div class="label">{html.escape(primary['policy_version'])}</div><div class="val">ALLOW {primary['verdict_counts']['ALLOW']} / REVIEW {primary['verdict_counts']['REVIEW']} / DENY {primary['verdict_counts']['DENY']}</div></div>
    <div class="card"><div class="label">{html.escape(counter['policy_version'])}</div><div class="val">ALLOW {counter['verdict_counts']['ALLOW']} / REVIEW {counter['verdict_counts']['REVIEW']} / DENY {counter['verdict_counts']['DENY']}</div></div>
    <div class="card"><div class="label">OUTCOME FLIPS</div><div class="val">{comp['flip_count']} / {len(comp['comparisons'])}</div></div>
    <div class="card"><div class="label">PHANTOM FILLS</div><div class="val">{rec['total_phantom_confirmed_fills']} (Invariants: {rec['all_invariants_verified']})</div></div>
  </div>
  <h2>Side-by-Side Counterfactual Policy Comparison</h2>
  <table>
    <thead><tr><th>Decision</th><th>Symbol</th><th>{html.escape(primary['policy_version'])}</th><th>{html.escape(counter['policy_version'])}</th><th>Flipped</th><th>Flipping Constraints</th><th>Envelope A</th><th>Envelope B</th></tr></thead>
    <tbody>{''.join(comp_rows)}</tbody>
  </table>
  <h2>Dependency-Aware Consensus & Risk Envelopes (Primary Run)</h2>
  <table>
    <thead><tr><th>Decision</th><th>Symbol</th><th>Raw Agreed</th><th>Effective Confirmations</th><th>Common-Mode Flags</th><th>Risk Envelope</th><th>Provenance</th></tr></thead>
    <tbody>{''.join(consensus_rows)}</tbody>
  </table>
  <h2>Governed Recovery Reconciliation Workbench (FIX Order States)</h2>
  <table>
    <thead><tr><th>Scenario</th><th>FIX State</th><th>Lockout Active</th><th>Verified Filled</th><th>Unconfirmed</th><th>Phantom Fills</th></tr></thead>
    <tbody>{''.join(rec_rows)}</tbody>
  </table>
</body>
</html>
"""


def canonical_bundle_json(bundle: Mapping[str, Any]) -> str:
    return canonical_json(dict(bundle))
