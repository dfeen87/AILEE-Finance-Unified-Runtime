"""Offline CLI & one-command demo runner for the AILEE Finance Decision Assurance Studio."""

from __future__ import annotations

import argparse
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
from typing import Sequence

from ailee_finance import __version__ as RUNTIME_VERSION
from ailee_finance.assurance.counterfactual import FailureProfile
from ailee_finance.assurance.reporting import (
    build_assurance_bundle,
    render_html_report,
    render_markdown_report,
)


def run_demo(
    *,
    seed: int = 42,
    out_dir: str | Path = "artifacts/studio_demo",
    liquidity_regime: str = "NORMAL",
    stale_data: bool = False,
    feed_divergence: bool = False,
    liquidity_drop: bool = False,
    delayed_ack: bool = False,
    duplicate_events: bool = False,
    simulated_restart: bool = False,
) -> dict[str, Path]:
    """Run the seeded studio scenario offline and write JSON, Markdown, and HTML artifacts."""
    repo_root = Path(__file__).resolve().parents[2]
    target_dir = Path(out_dir)
    if not target_dir.is_absolute():
        target_dir = repo_root / target_dir
    target_dir.mkdir(parents=True, exist_ok=True)

    fp = FailureProfile(
        stale_data=stale_data,
        feed_divergence=feed_divergence,
        liquidity_drop=liquidity_drop,
        delayed_ack=delayed_ack,
        duplicate_events=duplicate_events,
        simulated_restart=simulated_restart,
        liquidity_regime=liquidity_regime,
    )
    bundle = build_assurance_bundle(seed=seed, failure_profile=fp)

    json_path = target_dir / "decision_assurance_bundle.json"
    md_path = target_dir / "decision_assurance_report.md"
    html_path = target_dir / "decision_assurance_report.html"

    json_path.write_text(json.dumps(bundle, indent=2, sort_keys=True, allow_nan=False) + "\n", encoding="utf-8")
    md_path.write_text(render_markdown_report(bundle), encoding="utf-8")
    html_path.write_text(render_html_report(bundle), encoding="utf-8")

    return {
        "bundle_json": json_path,
        "report_md": md_path,
        "report_html": html_path,
        "dashboard_html": repo_root / "ailee_plugins" / "plugins" / "dashboard" / "index.html",
        "repo_root": repo_root,
    }


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="python3 -m ailee_finance.assurance",
        description="AILEE Finance Decision Assurance Studio (Offline, Zero-Brokerage)",
    )
    parser.add_argument("--demo", action="store_true", help="Run the seeded end-to-end offline studio demo")
    parser.add_argument("--seed", type=int, default=42, help="Deterministic Mulberry32 seed")
    parser.add_argument("--out-dir", default="artifacts/studio_demo", help="Artifact output directory")
    parser.add_argument("--liquidity-regime", default="NORMAL", choices=("DEEP", "NORMAL", "THIN", "CRISIS"))
    parser.add_argument("--stale-data", action="store_true")
    parser.add_argument("--feed-divergence", action="store_true")
    parser.add_argument("--liquidity-drop", action="store_true")
    parser.add_argument("--delayed-ack", action="store_true")
    parser.add_argument("--duplicate-events", action="store_true")
    parser.add_argument("--simulated-restart", action="store_true")
    parser.add_argument("--serve", action="store_true", help="Serve repository locally after generating artifacts")
    parser.add_argument("--port", type=int, default=8090, help="Local HTTP server port when --serve is set")
    args = parser.parse_args(argv)

    paths = run_demo(
        seed=args.seed,
        out_dir=args.out_dir,
        liquidity_regime=args.liquidity_regime,
        stale_data=args.stale_data,
        feed_divergence=args.feed_divergence,
        liquidity_drop=args.liquidity_drop,
        delayed_ack=args.delayed_ack,
        duplicate_events=args.duplicate_events,
        simulated_restart=args.simulated_restart,
    )

    try:
        rel_bundle = paths["bundle_json"].relative_to(paths["repo_root"])
        preview_url = f"http://127.0.0.1:{args.port}/ailee_plugins/plugins/dashboard/index.html?bundle=/{rel_bundle}"
    except ValueError:
        rel_bundle = None
        preview_url = paths["dashboard_html"].as_uri()
    print(f"AILEE Finance Decision Assurance Studio v{RUNTIME_VERSION} — Offline Demo Complete")
    print("Scope: OFFLINE RESEARCH ONLY • ZERO BROKERAGE • ZERO LIVE EXECUTION")
    print(f"  JSON Evidence Bundle : {paths['bundle_json']}")
    print(f"  Markdown Report      : {paths['report_md']}")
    print(f"  HTML Report          : {paths['report_html']}")
    print(f"  Studio Dashboard File: {paths['dashboard_html'].as_uri()}")
    print(f"  Local Preview URL    : {preview_url}")

    if args.serve:
        handler = partial(SimpleHTTPRequestHandler, directory=str(paths["repo_root"]))
        server = ThreadingHTTPServer(("127.0.0.1", args.port), handler)
        print(f"Serving Studio on {preview_url}")
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            server.shutdown()
            server.server_close()

    return 0
