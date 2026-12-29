"""Render log-scale wall times already selected for a direct comparison table."""

from html import escape
from math import ceil, floor, log10

from openmx_cli import require


def scatter(points):
    """Annotate valid observations only, with equal axis lengths per decade."""
    if not points:
        return ""
    times = [v for row, _ in points for v in (row["baseline"], row["candidate"])]
    require(min(times) > 0, "nonpositive wall time")
    lower = floor(2 * (log10(min(times)) - 0.06)) / 2
    upper = max(lower + 1.5, ceil(2 * (log10(max(times)) + 0.06)) / 2)
    side = max(256, 21 * len(points))
    x0, y0 = 66, 16
    right, bottom = x0 + side, y0 + side
    scale = side / (upper - lower)
    width = right + 380
    # Let the table container scroll before dense labels become too small.
    minimum = f' style="min-width: {width}px"' if side > 256 else ""
    out = [f'<svg xmlns="http://www.w3.org/2000/svg"{minimum} viewBox="0 0 {width} {bottom+60}" '
           'role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">']

    def line(x, y, u, v, style=""):
        out.append(f'<line x1="{x:.2f}" y1="{y:.2f}" x2="{u:.2f}" y2="{v:.2f}" '
                   f'stroke="black"{style} />')

    def text(x, y, label, anchor="middle", rotation=""):
        out.append(f'<text x="{x:.2f}" y="{y:.2f}" text-anchor="{anchor}"{rotation}>{escape(label)}</text>')

    line(x0, y0, x0, bottom)
    line(x0, bottom, right, bottom)
    for exponent in range(floor(lower), ceil(upper)+1):
        for m in (1, 2, 5):
            value = m * 10**exponent
            offset = (log10(value) - lower) * scale
            if 0 <= offset <= side:
                line(x0 + offset, bottom, x0 + offset, bottom + 4)
                line(x0 - 4, bottom - offset, x0, bottom - offset)
                text(x0 + offset, bottom + 21, f"{value:g}")
                text(x0 - 9, bottom - offset + 5, f"{value:g}", "end")
    guides = (1, 2, 5, 10)
    for factor in guides:
        offset = log10(factor) * scale
        style = '' if factor == 1 else ' stroke-dasharray="4 4" opacity="0.55"'
        line(x0 + offset, bottom, right, y0 + offset, style)

    text(x0 + side/2, bottom + 46, "OpenMX 4.0.1 (s)")
    text(-y0 - side/2, 16, "Development (s)", rotation=' transform="rotate(-90)"')

    ordered = sorted(points, key=lambda p: -p[0]["candidate"])
    gap = min(32, side / len(ordered))
    for i, (row, label) in enumerate(ordered):
        x = x0 + (log10(row["baseline"]) - lower) * scale
        y = bottom - (log10(row["candidate"]) - lower) * scale
        dest = y0 + side/2 + (i - (len(ordered)-1)/2) * gap
        line(x, y, right + 44, dest, ' stroke-width="0.7" opacity="0.5"')
        out.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="3.5" />')
        text(right + 51, dest + 5, label, "start")
    for factor in guides:
        text(right + 5, y0 + log10(factor)*scale + 5, f"{factor}×", "start",
             ' paint-order="stroke" stroke="white" stroke-width="3"')
    return "\n".join(out + ["</svg>"])
