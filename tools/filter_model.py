"""Simulated E01A predictions. Ideal edges, constant series R, unloaded capacitor."""
from math import pi, sqrt, exp, sin, cos, log10, atan2, degrees

R, L, C, V = 450.0, 1e-3, 10e-9, 3.3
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


if __name__ == "__main__":
    for f in (20000, 384000):
        w = 2 * pi * f
        h = 1 / complex(1 - L * C * w**2, R * C * w)
        print(f"{f} Hz: {20 * log10(abs(h)):.3f} dB, {degrees(atan2(h.imag, h.real)):.2f} deg")
    print("ticks high_us mean_V ripple_mVpp peak_mA")
    for n in (132, 150, 169, 188, 206, 225, 243):
        print(n, *(f"{value:.4f}" for value in predict(n)))
