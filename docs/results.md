# Experiment log

## 01A — 2026-12-28

Configuration and expected values are in [bench.md](bench.md). Baseline 144 MHz, 384 kHz, 188/375, 4 mA, GP7 enabled, JP1 open. Fixed-duty hardware PWM isolates the reconstruction network. See [timing.md](timing.md) for design decisions.

Build verified by Windows cross-compilation with Arm GCC 10.2.1, CMake 4.1.1, Ninja 1.13.1, Pico SDK 2.3.1 and picotool 2.3.1. Release UF2 inspected as pico2, RP2350 ARM Secure, USB stdin/stdout. Host duty tests passed with MSVC. Linux commands have not been run here.

UF2 SHA-256 `067b4796818fbe1480c47083415bd1ef3550e152854245d65286dfb63e5a4c56`.

Simulated baseline ripple 70.16 mVpp. No physical measurements yet. Unknowns include actual DCR, GPIO levels, parasitics, chip stepping, USB behavior and startup excursions.

| Target % | GP16 frequency / high time | Mean V | Ripple mVpp | GP7 skew | Observations |
|---|---|---|---|---|---|
| 50 | | | | | |
| 45 | | | | | |
| 40 | | | | | |
| 35 | | | | | |
| 55 | | | | | |
| 60 | | | | | |
| 65 | | | | | |

Record board revision, probe and scope settings, supply, measured component values, startup and shutdown extrema, jitter and CLI checks. Review waveform captures together before moving to 01B.
