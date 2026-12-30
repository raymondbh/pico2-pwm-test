"""Compare filter, ground and midscale sweeps at matched nominal settings."""
from collections import Counter
from pathlib import Path
from statistics import correlation, mean, median
import sys

# The embedded Pico Python excludes the script directory.
sys.path.insert(0, str(Path(__file__).resolve().parent))
from analyze_01e import ROOT, P, D, read_grid, grid, low, figure, save, summary


def plot(title, panels, filename):
    parts = figure(title, 750)
    parts.append('<text x="24" y="64">Nominal phase index →     •     Shaded windows 4–12 and 85–93     •     ADC codes</text>')
    for j, (name, data, col, lower, upper, center) in enumerate(panels):
        top = 120+210*j
        parts.append(f'<text x="24" y="{top-18}">{name}</text>')
        for p in (4, 85):
            parts.append(f'<rect x="{70+7*p-3.5}" y="{top}" width="63" height="144" fill="#d8efe3"/>')
        for k in range(5):
            y = top+36*k
            parts.append(f'<path d="M70 {y}h868" stroke="#ced7db"/><text x="60" y="{y+5}" text-anchor="end">{upper-k*(upper-lower)/4:g}</text>')
        for p in (0, 8, 20, 30, 43, 50, 60, 70, 80, 89, 105, 115, 124):
            parts.append(f'<text x="{70+p*7}" y="{top+165}" text-anchor="middle">{p}</text>')
        for run, color, dash in [(0, "#135897", "none"), (1, "#cb4814", "5 3")]:
            values = [r[col]/1000 for r in data[15+31*run]]
            base = center(values) if center else 0
            pts = " ".join(f"{70+7*p},{top+144*(upper-v+base)/(upper-lower):.2f}"
                           for p, v in enumerate(values))
            x = 670+130*run
            parts.append(f'<g stroke="{color}" stroke-width="2" stroke-dasharray="{dash}" fill="none">'
                         f'<polyline points="{pts}"/><path d="M{x} {top-23}h32"/></g>'
                         f'<text x="{x+40}" y="{top-18}">Pass {run+1}</text>')
    save(parts, filename)


def compare():
    control = read_grid(ROOT / "01E-20261230-122826-384.csv")
    mid = read_grid(ROOT / "01E-20261230-123516-944.csv")
    plot("01E   /   Filter and ground control at 50% command", [
        ("01E-1   ADC1   /   Filter, relative to phase average", grid, 8, -200, 200, mean),
        ("01E-2   ADC1   /   Ground through 1 kΩ", control, 8, 0, 40, None),
        ("01E-2   ADC0   /   Ground through 1 kΩ", control, 7, 0, 8, None)
    ], "01e-control.svg")
    plot("01E   /   ADC1 at 50% command, relative to each profile median", [
        ("01E-1   Filter", grid, 8, -320, 320, median),
        ("01E-2   Ground through 1 kΩ", control, 8, -320, 320, median),
        ("01E-3   Nominal 1.65 V", mid, 8, -320, 320, median)
    ], "01e-midscale.svg")
    print("min median p95 max mean")
    for label, data in [("filter", grid), ("ground", control), ("midscale", mid)]:
        print(label, Counter((r[5]-r[4]) % 375 for t in data for r in t))
        changes = []
        for col in (7, 8, 9):
            rows = [[r[col]/1000 for r in t] for t in data]
            summary(col, (v for t in rows for v in t))
            if col != 9:
                print("peaks", Counter(t.index(max(t)) for t in rows))
                summary("105", (t[105] for t in rows))
                summary("105 above profile median", (t[105]-median(t) for t in rows))
                changes.append([rows[d+31][p]-rows[d][p] for d in D for p in P])
            if col == 8:
                print("raw extrema", min(r[10] for t in data for r in t),
                      max(r[11] for t in data for r in t))
                print("matched minima", sum(t.index(min(t)) == p for t, p in zip(rows, low)))
                summary("span", (max(t)-min(t) for t in rows))
                summary("trough relative to median", (min(t)-median(t) for t in rows))
                for c in range(3):
                    summary(("trough", c), (min(t)-median(t) for t, block in zip(rows, data)
                                            if block[0][2] % 3 == c))
                summary("A minus B", (median(t[4:13])-median(t[85:94]) for t in rows))
                for a in (4, 85):
                    summary(("absolute deviation", a),
                            (abs(v-median(t)) for t in rows for v in t[a:a+9]))
            for a in (4, 85):
                summary((col, a), (v for t in rows for v in t[a:a+9]))
        summary("ADC1 signed change", changes[1])
        summary("ADC1 absolute change", map(abs, changes[1]))
        print("paired change correlation", correlation(*changes))
        summary("absolute differential change", (abs(x-y) for x, y in zip(*changes)))
    print("zero ADC1 records relative to filter trough",
          Counter(p-low[i] for i, t in enumerate(control) for p, r in enumerate(t) if r[8] == 0))
    print("zero at trough", sum(t[low[i]][8] == 0 for i, t in enumerate(control)))


if __name__ == "__main__":
    compare()
