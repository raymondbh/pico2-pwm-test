"""Validate the archived 01E sweep and reproduce the figures with Python 3.12."""
import csv
import hashlib
from collections import Counter
from pathlib import Path
from statistics import mean, median, quantiles, pstdev

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "01E-20261230-120637-321.csv"
P = range(125)
D = range(31)
HEADER = ("pass,duty_pct,ticks,phase,offset_ticks,end_tick,n,adc0_mean_milli,"
          "adc1_mean_milli,adc1_sd_milli,adc1_min,adc1_max")


def read_grid(source=SOURCE):
    with source.open(encoding="ascii", newline="") as f:
        reader = csv.reader(f)
        if next(reader) != HEADER.split(","):
            raise ValueError("Unexpected header")
        rows = [list(map(int, r)) for r in reader]
    if len(rows) != 7750:
        raise ValueError("Incomplete or extended grid")
    for i, row in enumerate(rows):
        run, k = divmod(i, 3875)
        d, p = divmod(k, 125)
        duty = 35 + d
        ticks = max(132, min(243, (375*duty + 50)//100))
        _, _, _, _, _, end, n, a, b, s, lo, hi = row
        if not (row[:5] == [run+1, duty, ticks, p, 3*p] and n == 248
                and 0 <= end < 375 and 0 <= a <= 4095000
                and 0 <= lo*1000 <= b <= hi*1000 <= 4095000
                and 0 <= s <= 500*(hi-lo)+1):
            raise ValueError(f"Invalid record at line {i+2}")
    print(source.name, "SHA-256", hashlib.sha256(source.read_bytes()).hexdigest())
    return [rows[i:i+125] for i in range(0, len(rows), 125)]


grid = read_grid()
ticks = [t[0][2] for t in grid]
signal = [[r[8]/1000 for r in t] for t in grid]
sd = [[r[9]/1000 for r in t] for t in grid]
adc0 = [[r[7]/1000 for r in t] for t in grid]
timing = [[(r[5]-r[4]) % 375 for r in t] for t in grid]
baseline = list(map(mean, signal))
trim = [mean(sorted(t)[12:-12]) for t in signal]
res = [[v-b for v in t] for t, b in zip(signal, baseline)]
delta = [[signal[d+31][p]-signal[d][p] for p in P] for d in D]
low = [t.index(min(t)) for t in signal]
high = [t.index(max(t)) for t in signal]


def summary(label, values):
    x = list(values)
    print(label, *(round(v, 5) for v in
                   (min(x), median(x), quantiles(x, n=100, method="inclusive")[94],
                    max(x), mean(x))))


def distance(a, b):
    return min((a-b) % 125, (b-a) % 125)


def window(center, radius, run):
    phases = [p for p in P if distance(p, center) <= radius]
    points = [(31*run+d, p) for d in D for p in phases]
    gap = min(distance(p, e) for i, p in points for e in (low[i], high[i]))
    slope = max(abs(signal[i][p]-signal[i][(p+k) % 125])
                for i, p in points for k in (-1, 1))
    errors = [res[i][p] for i, p in points]
    return (max(map(abs, errors)), min(errors), max(errors), slope,
            max(sd[i][p] for i, p in points), gap,
            max(abs(delta[i % 31][p]) for i, p in points),
            max(abs(signal[i][p]-trim[i]) for i, p in points))


def report():
    print("min median p95 max mean")
    for name, data in [("SD", sd), ("ADC0", adc0), ("delta", delta),
                       ("residual", res)]:
        summary(name, (v for t in data for v in t))
    summary("|delta|", (abs(v) for t in delta for v in t))
    summary("sample span", (r[11]-r[10] for t in grid for r in t))
    summary("phase SD", map(pstdev, signal))
    summary("phase span", (max(t)-min(t) for t in signal))
    summary("mean - ideal", (b-4096*k/375 for b, k in zip(baseline, ticks)))
    summary("trim - mean", (a-b for a, b in zip(trim, baseline)))
    summary("median - mean", (median(t)-b for t, b in zip(signal, baseline)))
    summary("baseline drift", (baseline[d+31]-baseline[d] for d in D))
    summary("ADC0 at 105", (t[105] for t in adc0))
    print("ADC0 zeros", sum(t.count(0) for t in adc0))
    print("peaks", Counter(zip(high, [t.index(max(t)) for t in adc0])))
    print("edge mismatch", Counter((3*(l-h)-k+187) % 375-187
                                   for l, h, k in zip(low, high, ticks)))
    for c in range(3):
        summary(f"depth mod {c}", (-min(t) for t, k in zip(res, ticks) if k % 3 == c))
    print("timing", Counter(v for t in timing for v in t))
    for i, t in enumerate(timing):
        for p, v in enumerate(t):
            if v != 342:
                print("exception", grid[i][p], delta[i % 31][p])
    for i, t in enumerate(signal):
        if i % 31 in (0, 15, 30):
            print(i//31+1, 35+i % 31, baseline[i], max(t)-min(t), low[i], high[i])
    print("center pass max_abs min max slope SD gap paired_max trimmed_max")
    for radius in (0, 2, 4):
        for run in (0, 1):
            print("unrestricted", radius, run+1,
                  min((window(p, radius, run)[0], p) for p in P),
                  "at 109", window(109, radius, run))
        candidates = []
        for p in P:
            error, _, _, slope, noise, gap, *_ = window(p, radius, 0)
            if gap >= 10 and slope <= 2 and noise <= 1.3:
                candidates.append((error, p))
        print("radius", radius, "eligible", sorted(p for _, p in candidates))
        for sign in (1, -1):
            _, p = min((e, j) for e, j in candidates if sign*res[0][j] > 0)
            for run in (0, 1):
                print(p, run+1, *(round(v, 4) for v in window(p, radius, run)))


def figure(title, height):
    return [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1000 {height}">',
            f'<title>{title}</title><rect width="100%" height="100%" fill="#fff"/>',
            '<g font-family="Arial,sans-serif" font-size="15" fill="#173448">',
            f'<text x="24" y="32" font-size="22" font-weight="bold">{title}</text>']


def save(parts, name):
    (ROOT / "docs" / name).write_text("\n".join(parts+["</g></svg>"])+"\n",
                                    encoding="utf-8", newline="\n")


def shade(v, limit):
    target = (22, 85, 145) if v < 0 else (184, 52, 12)
    f = min(1, abs(v)/limit)
    return "#" + "".join(f"{round(242+(c-242)*f):02x}" for c in target)


def maps():
    parts = figure("01E   /   Nominal phase vs realized PWM duty", 1210)
    parts.append('<text x="24" y="60">Duty ↑  •  Phase index →  •  Each cell represents 248 pairs. Color saturates at legend limits.</text>')
    for j, (label, data, floor, limit) in enumerate([
            ("ADC1 mean − phase average  (codes)", res, -45, 45),
            ("ADC1 within-record SD  (codes)", sd, 0, 1.5),
            ("ADC0 mean  (codes)", adc0, 0, 6),
            ("DMA end − offset mod 375, relative to 342  (ticks)", timing, 0, 3),
            ("ADC1 mean change, pass 2 − pass 1  (codes)", delta, -0.2, 0.2)]):
        y = 118+j*224
        parts.append(f'<text x="24" y="{y-23}" font-weight="bold">{label}</text>')
        for k in range(100):
            color = shade(floor+(limit-floor)*k/99, limit)
            parts.append(f'<rect x="{650+k*2}" y="{y-35}" width="2" height="13" fill="{color}"/>')
        parts.append(f'<text x="640" y="{y-23}" text-anchor="end">{floor}</text><text x="860" y="{y-23}">{limit}</text>')
        for run in range(len(data)//31):
            x = 90+run*480
            parts.append(f'<text x="{x+375}" y="{y-5}" text-anchor="end">{"Paired" if j == 4 else f"Pass {run+1}"}</text>')
            paths = {}
            for d in D:
                top = y+5*(30-d)
                if d % 10 == 0:
                    parts.append(f'<text x="{x-8}" y="{top+7}" text-anchor="end">{ticks[d]/3.75:.2f}%</text>')
                for p, v in enumerate(data[31*run+d]):
                    color = shade(v-342 if j == 3 else v, limit)
                    paths.setdefault(color, []).append(f"M{x+p*3} {top}h3v5h-3Z")
            for color, cells in paths.items():
                parts.append(f'<path fill="{color}" d="{"".join(cells)}"/>')
            for p in (0, 25, 50, 75, 105, 124):
                parts.append(f'<text x="{x+3*p+1.5}" y="{y+173}" text-anchor="middle">{p}</text>')
            if run == 0 and j >= 3:
                parts.append(f'<circle cx="{x+1.5}" cy="{y+112.5}" r="7" stroke="#182930" fill="none"/>')
    parts.append('<text x="550" y="1070">Circled cell   /   43% command, phase 0</text>'
                 '<text x="550" y="1099">DMA completion shifted by +3 ticks in pass 1.</text>'
                 '<text x="550" y="1128">Largest paired change   +0.689 code</text>')
    save(parts, "01e-maps.svg")


def profiles():
    parts = figure("01E   /   Phase sensitivity across 31 duty commands", 910)
    parts.append('<text x="24" y="62">Nominal index →   •   20.83 ns/step   •   Shaded windows 4–12 and 85–93   •   Values in ADC codes</text>')
    for j, (label, traces, bounds) in enumerate([
            ("ADC1 residual, pass 1", [res[0], res[15], res[30]], (-200, 200)),
            ("Worst absolute residual, zoom", [[window(p, 0, r)[0] for p in P]
                                              for r in (0, 1)], (20, 48)),
            ("Worst within-record SD", [list(map(max, zip(*s))) for s in (sd[:31], sd[31:])], (0, 2.2)),
            ("Worst absolute paired change", [[max(abs(t[p]) for t in delta) for p in P]], (0, .8))]):
        top = 112+205*j
        lo, hi = bounds
        parts.append(f'<text x="24" y="{top-14}" font-weight="bold">{label}</text>')
        parts.append(f'<clipPath id="c{j}"><rect x="68" y="{top}" width="874" height="140"/></clipPath>')
        for p in (4, 85):
            parts.append(f'<rect x="{70+7*p-3.5}" y="{top}" width="63" height="140" fill="#d8efe3"/>')
        for k in range(5):
            y = top+35*k
            parts.append(f'<path d="M70 {y}h868" stroke="#ced7db"/><text x="59" y="{y+5}" text-anchor="end">{hi-k*(hi-lo)/4:g}</text>')
        for p in (0, 8, 20, 30, 40, 50, 60, 70, 80, 89, 105, 115, 124):
            parts.append(f'<text x="{70+p*7}" y="{top+158}" text-anchor="middle">{p}</text>')
        for k, trace in enumerate(traces):
            color = ["#135897", "#cc4716", "#007a60"][k]
            name = ["35%", "50%", "65%"][k] if j == 0 else ("Paired" if j == 3 else f"Pass {k+1}")
            dash = ["none", "6 3", "2 2"][k]
            pts = " ".join(f"{70+p*7},{top+140*(hi-v)/(hi-lo):.2f}" for p, v in enumerate(trace))
            parts.append(f'<g stroke="{color}" stroke-width="2" stroke-dasharray="{dash}" fill="none">'
                         f'<polyline clip-path="url(#c{j})" points="{pts}"/>'
                         f'<path d="M{540+130*k} {top-19}h35"/></g>'
                         f'<text x="{583+130*k}" y="{top-14}">{name}</text>')
    parts.append('<text x="24" y="900">Gaps in the zoom panel exceed 48 codes. Each maximum is taken independently across duty.</text>')
    save(parts, "01e-profiles.svg")


if __name__ == "__main__":
    report()
    maps()
    profiles()
