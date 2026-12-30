"""01F passive bench model. Predictions only, with no external dependencies."""
from math import atan2, degrees, exp, pi, sin
from itertools import product
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from filter_model import PERIOD as T, R, L, C, V, advance

F = 9971.9
KP = 1 / 8


def bound(r, l, c):
    # L1 bound for varying edge positions. The current carrier interval
    # contributes at most one pulse-width difference, then a geometric tail.
    alpha = r / (2 * l)
    assert alpha**2 < 1 / (l * c)
    # |sin(omega*t)| <= omega*t stays useful near critical damping.
    # Bound each older interval separately, then sum the remaining tail.
    q = exp(-alpha * T)
    count = 32
    total = T
    for k in range(1, count):
        t = min((k + 1) * T, max((k - 1) * T, 1 / alpha))
        total += t * exp(-alpha * t)
    assert (count - 1) * T >= 1 / alpha
    total += T * q**(count-1) * ((count-1) / (1-q) + q / (1-q)**2)
    return KP * T * total / (l * c)


def pwm(state, ticks, duration):
    high = min(duration, ticks * T / 375)
    return advance(advance(state, V, high), 0, duration - high)


def simulate(delay, phase, freq):
    # ADC0 at even carrier indices, ADC1 at odd ones, aperture offset phase*T.
    # Start already settled at midscale. Stimulus then returns to DC.
    state = (V / 2, 0.0)
    pending = [188] * delay
    sense = 2048
    command = 188
    peak = residual = 0
    for n in range(2400):
        ticks = pending.pop(0)
        if n % 2:
            sense = int(pwm(state, ticks, phase * T)[0] * 4096 / V)
            assert 1200 <= sense <= 2896
        else:
            x = 0.25 * sin(2 * pi * freq * (n + phase) * T) if n < 1800 else 0
            ref = int((V / 2 + x) * 4096 / V)
            correction = max(-64, min(64, int((ref - sense) * KP)))
            command = max(150, min(225, ((ref + correction) * 375 + 2048) >> 12))
        pending.append(command)
        state = pwm(state, ticks, T)
        peak = max(peak, abs(state[0] - V / 2))
        if n >= 2200:
            residual = max(residual, abs(ticks - 187.5))
    return peak, residual


if __name__ == "__main__":
    w = 2 * pi * F
    lag = degrees(atan2(w * R * C, 1 - w*w * L * C))
    print("Phase-equivalent us, nominal LC lag deg, remaining equivalent us:",
          42.07e6 / (360 * F), lag, (42.07 - lag) * 1e6 / (360 * F))
    # Illustrative added series losses, not measured DCR or a tolerance limit.
    corners = [bound(R + extra, L * ml, C * mc) for extra, ml, mc in product(
        (0, 100, 600), (.8, 1, 1.2), (.8, 1, 1.2))]
    print("Nominal and max grid loop bounds:", bound(R, L, C), max(corners))
    assert max(corners) < 1
    cases = [simulate(d, p, f) for p in (0, .25, .5, .75)
             for d in range(1, 6) if d - p >= .8 for f in (1000, F, 20000)]
    print("Cases, peak wrap deviation V, final DC max tick deviation:",
          len(cases), max(v for v, _ in cases), max(t for _, t in cases))
    assert max(t for _, t in cases) <= 3
