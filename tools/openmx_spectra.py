"""Summarize and plot one bandgnu13 or DosMain table with energies relative to mu."""

import argparse
import json
from pathlib import Path
from xml.etree import ElementTree as ET

from openmx_scf import number


def read_blocks(lines, widths):
    """Keep discontinuities between band segments and validate the numeric table."""
    blocks = []
    block = []
    width = None
    for index, line in enumerate(lines, 1):
        fields = line.split()
        if not fields:
            if block:
                blocks.append(block)
                block = []
            continue
        if fields[0].startswith("#"):
            continue
        if width is None:
            width = len(fields)
        if len(fields) != width or width not in widths:
            raise ValueError(f"unexpected column count on line {index}")
        try:
            block.append([number(field) for field in fields])
        except ValueError as exc:
            raise ValueError(f"invalid numeric value on line {index}") from exc
    if block:
        blocks.append(block)
    if not blocks:
        raise ValueError("empty spectrum")
    return blocks


def bands(lines):
    blocks = read_blocks(lines, (2,))
    # bandgnu13 prefixes one vertical guide per internal path boundary.
    # Each has eleven height samples and may include a zero-energy point.
    guides = []
    for block in blocks:
        if len(block) not in (11, 12) or any(x != block[0][0] for x, _ in block):
            break
        guides.append(block[0][0])
    paths = len(guides) + 1
    blocks = blocks[len(guides):]
    if not blocks or len(blocks) % paths:
        raise ValueError("incomplete band path")
    for index, block in enumerate(blocks):
        segment = index % paths
        reference = blocks[segment]
        if len(block) < 2 or block[0][0] >= block[-1][0]:
            raise ValueError("band segment has no resolved path length")
        if any(a[0] > b[0] for a, b in zip(block, block[1:])):
            raise ValueError("decreasing path distance within a segment")
        if len(block) != len(reference) or any(a[0] != b[0] for a, b in zip(block, reference)):
            raise ValueError("inconsistent k-point sampling between bands")
        if segment and block[0][0] != guides[segment-1]:
            raise ValueError("segment start disagrees with the guide")
        if segment < len(guides) and block[-1][0] != guides[segment]:
            raise ValueError("segment end disagrees with the guide")
    low = min(y for block in blocks for _, y in block)
    high = max(y for block in blocks for _, y in block)
    touching = sum(min(y for _, y in block) <= 0 <= max(y for _, y in block)
                   for block in blocks)
    summary = dict(columns=["path_distance", "energy_eV"], bands=len(blocks)//paths,
                   points_per_segment=[len(block) for block in blocks[:paths]],
                   boundaries=guides, energy_range_eV=[low, high],
                   segments_spanning_zero=touching)
    return summary, blocks


def densities(lines):
    blocks = read_blocks(lines, (3, 5))
    if len(blocks) != 1:
        raise ValueError("expected a single DOS or PDOS table")
    rows = blocks[0]
    if len(rows) < 2 or any(a[0] >= b[0] for a, b in zip(rows, rows[1:])):
        raise ValueError("expected a strictly increasing energy grid")
    if len(rows[0]) == 5:
        # DosMain mirrors only the spin-down density for plotting.
        for row in rows:
            row[2] = -row[2]
        columns = ["energy_eV", "up_per_eV", "down_per_eV", "integrated_up", "integrated_down"]
    else:
        columns = ["energy_eV", "density_per_eV", "integrated"]
    nearest = None
    if rows[0][0] <= 0 <= rows[-1][0]:
        nearest = min(rows, key=lambda row: abs(row[0]))
    summary = dict(columns=columns, samples=len(rows), energy_range_eV=[rows[0][0], rows[-1][0]],
                   nearest_sample_to_zero=nearest)
    return summary, blocks


def plot_svg(kind, summary, blocks):
    """Draw the converted samples without interpolating across path breaks."""
    is_band = kind == "band"
    spin = len(summary["columns"]) == 5
    colors = ["#135da0", "#b24119"] if spin else ["#135da0"]
    x0, x1 = blocks[0][0][0], blocks[-1][-1][0]
    if is_band:
        y0, y1 = summary["energy_range_eV"]
    else:
        y0 = min(0.0, min(min(r[1:1+len(colors)]) for r in blocks[0]))
        y1 = max(0.0, max(max(r[1:1+len(colors)]) for r in blocks[0]))
    if y0 == y1:
        y0 -= 1.0
        y1 += 1.0

    def x(v):
        return 95 + 660*(v-x0)/(x1-x0)

    def y(v):
        return 405 - 360*(v-y0)/(y1-y0)

    root = ET.Element("svg", xmlns="http://www.w3.org/2000/svg", viewBox="0 0 800 475",
                      fill="#16202d", style="font: 14px sans-serif")
    ET.SubElement(root, "rect", width="800", height="475", fill="white")
    ET.SubElement(root, "rect", x="95", y="45", width="660", height="360",
                  stroke="#738092", fill="none")

    def label(px, py, value, color="#16202d"):
        node = ET.SubElement(root, "text", x=str(px), y=str(py), fill=color,
                             attrib={"text-anchor": "middle"})
        node.text = value

    energy = "E − μ (eV)"
    label(425, 458, "Path distance" if is_band else energy)
    label(115, 26, energy if is_band else kind.upper()+" (states/eV)")
    for i in range(5):
        label(95+165*i, 425, f"{x0+(x1-x0)*i/4:.4g}")
        label(46, 410-90*i, f"{y0+(y1-y0)*i/4:.4g}")
    for boundary in summary.get("boundaries", [0]):
        if x0 <= boundary <= x1:
            ET.SubElement(root, "path", d=f"M{x(boundary):.2f} 45v360", stroke="#a9b1ba")
    if y0 <= 0 <= y1:
        ET.SubElement(root, "path", d=f"M95 {y(0):.2f}h660", stroke="#a9b1ba")
    for col, color in enumerate(colors, 1):
        if spin:
            label(535+85*col, 26, ("Up", "Down")[col-1], color)
        for block in blocks:
            coords = " ".join(f"{x(r[0]):.2f},{y(r[col]):.2f}" for r in block)
            ET.SubElement(root, "polyline", points=coords, fill="none", stroke=color)
    return ET.tostring(root, encoding="unicode")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kind", choices=("band", "dos", "pdos"))
    parser.add_argument("table", type=Path, help="BANDDAT channel or Gaussian/tetrahedron DOS or atom PDOS")
    parser.add_argument("--data", action="store_true", help="include the sample blocks in JSON")
    parser.add_argument("--svg", type=Path, help="create a new SVG file")
    args = parser.parse_args()
    try:
        if args.table.name.lower().endswith((".dos.val", ".dos.vec", ".band", ".gnuband",
                                             ".histgram", ".pdos.tetrahedron")):
            raise ValueError("supply a bandgnu13 table or a DosMain total or atom-resolved table")
        reader = bands if args.kind == "band" else densities
        with args.table.open(encoding="utf-8") as stream:
            summary, blocks = reader(stream)
        summary.update(kind=args.kind, energy_reference="chemical potential")
        if args.svg:
            svg = plot_svg(args.kind, summary, blocks)
            with args.svg.open("x", encoding="utf-8") as output:
                output.write(svg+"\n")
        if args.data:
            summary["blocks"] = blocks
        print(json.dumps(summary, allow_nan=False, separators=(",", ":")))
    except (OSError, ValueError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
