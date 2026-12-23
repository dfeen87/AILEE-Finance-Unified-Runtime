"""Scenario plots remain reproducible without a raster image dependency."""
import re
from pathlib import Path
from xml.etree import ElementTree as ET

import pandas as pd
import pytest

from scripts.run_all_scenarios import plot_scenario_results
from scripts.scenario_svg import render_scenario_svg


NS = {"svg": "http://www.w3.org/2000/svg"}


def frame():
    return pd.DataFrame({
        "step": [0, 1, 2],
        "price": [100, 120, 90],
        "fundamental_value": [100, 101, 102],
        "buy_volume": [4, 10, 2],
        "sell_volume": [1, 5, 8],
        "sell_ratio": [.2, 1/3, .8],
        "volatility": [0, .1, .25],
    })


def test_svg_reproducible_and_preserves_all_series():
    data = frame()
    name = '<script>alert("not code")</script> & stress'
    first = render_scenario_svg(name, data)
    assert first == render_scenario_svg(name, data.copy())
    root = ET.fromstring(first)
    assert root.find("svg:title", NS).text == f"Scenario: {name}"
    assert not root.findall(".//svg:script", NS)
    series = {n.attrib["data-series"]: n.attrib["points"]
              for n in root.findall(".//svg:polyline", NS)}
    assert set(series) == set(data.columns) - {"step"}
    for name, points in series.items():
        coords = [tuple(map(float, point.split(","))) for point in points.split()]
        assert len(coords) == len(data)
        assert [x for x, _ in coords] == [100, 590, 1080]
        for a, b, u, v in zip(data[name], data[name][1:], coords, coords[1:]):
            if a != b:
                assert (v[1] < u[1]) == (b > a)
    assert "Rolling Volatility (right axis)" in first
    assert not re.search(r'(?:href|src)=', first)


def test_export_creates_svg_and_leaves_historical_png(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    Path("plots").mkdir()
    archived = Path("plots/scenario_sample_overview.png")
    archived.write_bytes(b"historical")
    plot_scenario_results("sample", "Example scenario", frame())
    output = Path("plots/scenario_sample_overview.svg")
    assert output.read_bytes() == render_scenario_svg("Example scenario", frame()).encode()
    assert archived.read_bytes() == b"historical"


def test_invalid_plot_input_is_not_silently_rendered():
    with pytest.raises(ValueError, match="nonempty"):
        render_scenario_svg("empty", frame().iloc[:0])
    for field, bad in (("price", float("inf")), ("step", float("nan")), ("sell_ratio", 2.0)):
        data = frame()
        data[field] = data[field].astype(float)
        data.loc[1, field] = bad
        with pytest.raises(ValueError):
            render_scenario_svg("bad", data)
    data = frame()
    data.loc[1, "step"] = 0
    with pytest.raises(ValueError, match="strictly increasing"):
        render_scenario_svg("bad", data)
