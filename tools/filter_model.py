"""Experiment 01 nominal predictions. Ideal edges, unloaded capacitor."""
from math import pi, sqrt, exp, sin, cos, log10, atan2, degrees

R_EXTERNAL = 4300 + 120
# Winding DCR and GPIO output resistance are unknown and omitted.
R, L, C, V = R_EXTERNAL, 10e-3, 1e-9, 3.3
PERIOD = 1 / 384000
ALPHA = R / (2 * L)
OMEGA = sqrt(1 / (L * C) - ALPHA**2)


def advance(state, drive, t):
    # Exact underdamped step solution, with capacitor voltage and inductor current.
    voltage, current = state
    a = voltage - drive
    b = (current / C + ALPHA * a) / OMEGA
    x = a * cos(OMEGA * t) + b * sin(OMEGA * t)
    dx = OMEGA * (b * cos(OMEGA * t) - a * sin(OMEGA * t))
    decay = exp(-ALPHA * t)
    return drive + decay * x, C * decay * (dx - ALPHA * x)


def predict(ticks):
    high = PERIOD * ticks / 375
    low = PERIOD - high
    start = (0, 0)
    for _ in range(80):
        start = advance(advance(start, V, high), 0, low)
    middle = advance(start, V, high)
    samples = [advance(state, drive, duration * i / 1000)
               for state, drive, duration in [(start, V, high), (middle, 0, low)]
               for i in range(1001)]
    voltage, current = zip(*samples)
    return high * 1e6, V * ticks / 375, 1e3 * (max(voltage) - min(voltage)), max(map(abs, current)) * 1e3


def response(f, coil_capacitance=0.0):
    """Optional ideal parallel capacitance across L for sensitivity analysis."""
    w = 2 * pi * f
    a = 1 - w*w * L * coil_capacitance
    return a / complex(a - L * C * w**2, a * R * C * w)


if __name__ == "__main__":
    print("Nominal Q:", sqrt(L / C) / R)
    for f in (20000, 384000):
        h = response(f)
        print(f"{f} Hz: {20 * log10(abs(h)):.3f} dB, {degrees(atan2(h.imag, h.real)):.2f} deg")
    for srf in (253000, 321000):
        cp = 1 / ((2 * pi * srf)**2 * L)
        h = response(384000, cp)
        print(f"SRF scenario {srf} Hz: {cp*1e12:.2f} pF, 384 kHz: "
              f"{20*log10(abs(h)):.2f} dB, {degrees(atan2(h.imag, h.real)):.2f} deg")
    print("ticks high_us mean_V ripple_mVpp peak_mA")
    for n in (132, 150, 169, 188, 206, 225, 243):
        print(n, *(f"{value:.4f}" for value in predict(n)))
