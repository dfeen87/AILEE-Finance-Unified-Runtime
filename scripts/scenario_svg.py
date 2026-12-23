"""Dependency-free, deterministic SVG renderer for synthetic scenario reports.

Only numeric simulation output and escaped text enter this renderer. It never
opens or processes arbitrary raster images, and does not alter simulation data.
"""
from math import isfinite
from xml.etree.ElementTree import Element, SubElement, tostring


def render_scenario_svg(scenario_name, data):
    fields = ("step", "price", "fundamental_value", "buy_volume", "sell_volume",
              "sell_ratio", "volatility")
    columns = {field: tuple(float(v) for v in data[field]) for field in fields}
    steps = columns["step"]
    if not steps or any(len(values) != len(steps) for values in columns.values()):
        raise ValueError("scenario series must be nonempty and aligned")
    if any(not isfinite(v) for values in columns.values() for v in values):
        raise ValueError("scenario plot requires finite values")
    if any(b <= a for a, b in zip(steps, steps[1:])):
        raise ValueError("scenario steps must be strictly increasing")
    if any(not 0 <= v <= 1 for v in columns["sell_ratio"]):
        raise ValueError("sell ratio must be within [0,1]")

    root = Element("svg", {"xmlns": "http://www.w3.org/2000/svg",
                            "viewBox": "0 0 1200 1000", "width": "1200",
                            "height": "1000", "role": "img"})
    SubElement(root, "title").text = f"Scenario: {scenario_name}"
    SubElement(root, "desc").text = "Synthetic simulation: price, order flow, sell ratio and rolling volatility."
    SubElement(root, "rect", {"width": "1200", "height": "1000", "fill": "#101826"})

    def label(parent, x, y, value, **attrs):
        el = SubElement(parent, "text", {"x": str(x), "y": str(y),
                         "fill": "#dbe5f1", "font-family": "sans-serif",
                         "font-size": "14", **attrs})
        el.text = str(value)

    def line(parent, x1, y1, x2, y2, color, **attrs):
        SubElement(parent, "line", {"x1": str(x1), "y1": str(y1), "x2": str(x2),
                                    "y2": str(y2), "stroke": color, **attrs})

    def bounds(values, zero=False):
        lo, hi = min(values), max(values)
        if zero:
            lo = min(0.0, lo)
        if lo == hi:
            pad = max(abs(lo) * .05, 1.0)
            lo, hi = lo - pad, hi + pad
        if not isfinite(hi - lo):
            raise ValueError("scenario plot range is not representable")
        return lo, hi

    x0, x1 = 100, 1080
    xlo, xhi = bounds(steps)
    xmap = lambda v: x0 + (v - xlo) / (xhi - xlo) * (x1 - x0)
    panels = [
        ("Price vs fundamentals", "Price ($)", [
            ("price", "Market Price", "#00e676", ""),
            ("fundamental_value", "Fundamental Value F(t)", "#ff9100", "7 4")]),
        ("Order flow dynamics", "Order volume", [
            ("buy_volume", "Buy Order Volume", "#00b0ff", ""),
            ("sell_volume", "Sell Order Volume", "#ff526a", "")]),
        ("Selling pressure ratio & market volatility", "Sell ratio", [
            ("sell_ratio", "Sell Ratio (Sell / Total Vol)", "#e040fb", ""),
            ("volatility", "Rolling Volatility (right axis)", "#ffd600", "4 4")]),
    ]
    label(root, 32, 36, f"Scenario: {scenario_name}", **{"font-size": "24", "font-weight": "bold"})
    for i, (heading, ylabel, series) in enumerate(panels):
        top = 110 + i * 300
        bottom = top + 210
        panel = SubElement(root, "g", {"id": f"panel-{i+1}"})
        label(panel, x0, top-35, heading, **{"font-size": "18", "font-weight": "bold"})
        label(panel, x0, top-12, ylabel)
        left = (0.0, 1.0) if i == 2 else bounds(
            tuple(v for field, *_ in series for v in columns[field]), zero=i == 1)
        right = bounds(columns["volatility"], zero=True) if i == 2 else None
        if right is not None:
            label(panel, x1, top-12, "Volatility", **{"text-anchor": "end"})
        for tick in range(6):
            fraction = tick / 5
            y = bottom - fraction * (bottom-top)
            line(panel, x0, y, x1, y, "#41546a", **{"stroke-opacity": "0.55"})
            label(panel, x0-10, y+5, f"{left[0] + fraction*(left[1]-left[0]):.4g}",
                  **{"text-anchor": "end"})
            if right is not None:
                label(panel, x1+10, y+5, f"{right[0] + fraction*(right[1]-right[0]):.4g}")
            x = x0 + fraction*(x1-x0)
            line(panel, x, top, x, bottom, "#41546a", **{"stroke-opacity": "0.4"})
            label(panel, x, bottom+20, f"{xlo+fraction*(xhi-xlo):.5g}",
                  **{"text-anchor": "middle"})
        if right is not None:
            line(panel, x0, (top+bottom)/2, x1, (top+bottom)/2, "#a0aec0",
                 **{"stroke-dasharray": "6 5"})
        for index, (field, name, color, dash) in enumerate(series):
            lo, hi = right if field == "volatility" else left
            coords = [(xmap(x), bottom - (y-lo)/(hi-lo)*(bottom-top))
                      for x, y in zip(steps, columns[field])]
            points = " ".join(f"{x:.3f},{y:.3f}" for x,y in coords)
            attrs = {"data-series": field, "points": points, "fill": "none",
                     "stroke": color, "stroke-width": "2"}
            if dash:
                attrs["stroke-dasharray"] = dash
            SubElement(panel, "polyline", attrs)
            if len(coords) == 1:
                x, y = coords[0]
                SubElement(panel, "circle", {"cx": f"{x:.3f}", "cy": f"{y:.3f}",
                                              "r": "3", "fill": color})
            legend_x = x0 + index*480
            line(panel, legend_x, bottom+44, legend_x+28, bottom+44, color,
                 **({"stroke-dasharray": dash} if dash else {}))
            label(panel, legend_x+36, bottom+49, name)
    label(root, 600, 984, "Simulation step (t) • synthetic research only",
          **{"text-anchor": "middle"})
    return tostring(root, encoding="unicode", short_empty_elements=True) + "\n"
