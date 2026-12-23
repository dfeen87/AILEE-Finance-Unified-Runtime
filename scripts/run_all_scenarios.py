#!/usr/bin/env python3
"""
AILEE Finance Runtime - Batch Simulation Runner

Executes all selling pressure simulation scenarios defined in config/sim_config.yaml,
exports time series and agent data to data/, records metadata JSON, and generates
plots in plots/.
"""

import json
import os
import sys
from typing import Dict, Any

import pandas as pd
import yaml

from src.agents import create_agent_population
from src.market_sim import MarketSimulator
from scripts.scenario_svg import render_scenario_svg


def ensure_directories():
    os.makedirs("data", exist_ok=True)
    os.makedirs("plots", exist_ok=True)


def plot_scenario_results(scenario_key: str, scenario_name: str, df: pd.DataFrame):
    plot_path = f"plots/scenario_{scenario_key}_overview.svg"
    with open(plot_path, "w", encoding="utf-8", newline="\n") as output:
        output.write(render_scenario_svg(scenario_name, df))
    print(f"  [+] Saved plot: {plot_path}")


def run_scenario(scenario_key: str, scenario_config: Dict[str, Any], default_settings: Dict[str, Any]) -> Dict[str, Any]:
    scenario_name = scenario_config.get("name", scenario_key)
    print(f"\n========================================================")
    print(f"Running Scenario: {scenario_name} ({scenario_key})")
    print(f"========================================================")

    initial_price = default_settings.get("initial_price", 100.0)
    agent_counts = scenario_config.get("agents", {})
    allocations = scenario_config.get("initial_allocations", {})

    # Create agent population
    agents = create_agent_population(agent_counts, allocations, initial_price)
    print(f"  [-] Initialized {len(agents)} agents across {len(agent_counts)} personas.")

    # Instantiate Market Simulator
    simulator = MarketSimulator(scenario_key, scenario_config, default_settings)

    # Execute simulation
    timeseries_df, agent_df, indicators = simulator.run(agents)

    # Save CSV outputs
    ts_path = f"data/scenario_{scenario_key}_timeseries.csv"
    agent_path = f"data/scenario_{scenario_key}_agents.csv"
    meta_path = f"data/scenario_{scenario_key}_metadata.json"

    timeseries_df.to_csv(ts_path, index=False)
    agent_df.to_csv(agent_path, index=False)

    metadata = {
        "scenario_key": scenario_key,
        "scenario_name": scenario_name,
        "description": scenario_config.get("description", ""),
        "seed": scenario_config.get("seed", 42),
        "T": scenario_config.get("T", 1000),
        "market_model": simulator.market_model_type,
        "plot_format": "svg",
        "indicators": indicators,
        "config": scenario_config,
    }

    with open(meta_path, "w") as f:
        json.dump(metadata, f, indent=2)

    print(f"  [+] Exported time series to: {ts_path}")
    print(f"  [+] Exported agent stats to: {agent_path}")
    print(f"  [+] Saved metadata JSON to: {meta_path}")

    # Generate plot
    plot_scenario_results(scenario_key, scenario_name, timeseries_df)

    print(f"  [*] Metrics summary:")
    print(f"      - Max Drawdown: {indicators['max_drawdown_pct']:.2f}%")
    print(f"      - Max Elevated Selling Duration: {indicators['max_elevated_sell_duration_steps']} steps")
    print(f"      - Mean Sell Ratio: {indicators['mean_sell_ratio']:.3f}")
    print(f"      - Peak Price: ${indicators['peak_price']:.2f}")
    print(f"      - Final Price: ${indicators['final_price']:.2f}")

    return metadata


def main():
    ensure_directories()
    config_file = "config/sim_config.yaml"

    if not os.path.exists(config_file):
        print(f"Error: Config file not found at {config_file}")
        sys.exit(1)

    with open(config_file, "r") as f:
        config = yaml.safe_load(f)

    default_settings = config.get("default_market_settings", {})
    scenarios = config.get("scenarios", {})

    all_metadata = {}
    for key, sc_config in scenarios.items():
        meta = run_scenario(key, sc_config, default_settings)
        all_metadata[key] = meta

    print("\n========================================================")
    print("All scenarios completed successfully!")
    print("========================================================\n")


if __name__ == "__main__":
    main()
