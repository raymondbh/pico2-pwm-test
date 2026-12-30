"""Validate default 01G captures and report circular service phases."""
import csv
import sys
from collections import Counter
from statistics import mean, pstdev

HEADER = "phase,pair,adc0,adc1,ticks,read0,written,read1"
N = 16384


def validate(reader):
    if next(reader, None) != HEADER.split(","):
        raise ValueError("Unexpected header")
    rows = []
    for i, fields in enumerate(reader):
        row = tuple(map(int, fields))
        phase, pair, a, b, ticks, r0, cc, r1 = row
        if not (i < 2*N and phase == (8 if i < N else 89) and pair == i % N
                and 0 <= a <= 4095 and 0 <= b <= 4095
                and ticks == max(132, min(243, (375*a+2048)//4096))
                and all(0 <= t < 375 for t in (r0, cc, r1))):
            raise ValueError(f"Invalid row {i+2}")
        rows.append(row)
    if len(rows) != 2*N:
        raise ValueError("Incomplete capture")
    return rows


def timing(values):
    mode = Counter(values).most_common(1)[0][0]
    offsets = [(t-mode+187) % 375-187 for t in values]
    return mode, min(offsets), max(offsets)


def report(rows):
    for block in (rows[:N], rows[N:]):
        phase = block[0][0]
        print(f"Phase {phase}, {N} pairs")
        for name, values in zip(HEADER.split(",")[2:], list(zip(*block))[2:]):
            if name in ("adc0", "adc1", "ticks"):
                print(f"{name} min={min(values)} mean={mean(values):.3f} "
                      f"max={max(values)} SD={pstdev(values):.3f}")
            else:
                mode, lo, hi = timing(values)
                print(f"{name} mode={mode} circular offsets=[{lo},{hi}] "
                      f"normalized={(mode-3*phase)%375}")
        elapsed = [(r[6]-r[5]) % 375 for r in block]
        print(f"read0 to written ticks={min(elapsed)}..{max(elapsed)}, "
              f"wraps between stamps={sum(r[6]<r[5] for r in block)}")


if __name__ == "__main__":
    with open(sys.argv[1], newline="", encoding="ascii") as f:
        report(validate(csv.reader(f)))
