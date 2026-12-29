# Experiment log

## 01A — 2026-12-28

Configuration and expected values are in [bench.md](bench.md). Baseline 144 MHz, 384 kHz, 188/375, 4 mA, GP7 enabled, JP1 open. Fixed-duty hardware PWM isolates the reconstruction network. See [timing.md](timing.md) for design decisions.

On 2026-12-29 PWM moved to GP28 (pin 34) on the W6300-EVB-Pico2 to shorten the filter wiring. Use GND pin 28 for the filter return. The Release build and host duty test passed. The ELF disassembly confirmed GP28 and GP7 setup. picotool 2.3.1 reported RP2350 ARM Secure, SDK 2.3.1 and USB stdin/stdout. See the initial scope observations below.

GP28 UF2 SHA-256 `703be96fcb780b6034734ba54fb411757e07586196d9dc378fe4ec5d0e45c88a`.

On 2026-12-29 the GP14 Release build passed Windows cross-compilation with Arm GCC 14.2.1 and Pico SDK 2.3.1. picotool 2.3.1 reported RP2350 ARM Secure, pico2 and USB stdin/stdout. The ELF disassembly showed GPIO setup for GP14 and GP7. The host duty test passed.

GP14 UF2 SHA-256 `3cc411e317b9fefb38367447fddec18e3659cb6bf4de6dcc8db6a5b508e760ca`.

Original GP16 build verified by Windows cross-compilation with Arm GCC 10.2.1, CMake 4.1.1, Ninja 1.13.1, Pico SDK 2.3.1 and picotool 2.3.1. Release UF2 inspected as pico2, RP2350 ARM Secure, USB stdin/stdout. Host duty tests passed with MSVC. Linux commands have not been run here.

Original GP16 UF2 SHA-256 `067b4796818fbe1480c47083415bd1ef3550e152854245d65286dfb63e5a4c56`.

Simulated baseline ripple 70.16 mVpp. The scope photo does not establish a precise ripple or DC mean. Unknowns include actual DCR, GPIO levels, parasitics, chip stepping, USB behavior and startup excursions.

| Target % | GP28 frequency / high time | Mean V | Ripple mVpp | GP7 skew | Observations |
|---|---|---|---|---|---|
| 50 | | | | | |
| 45 | | | | | |
| 40 | | | | | |
| 35 | | | | | |
| 55 | | | | | |
| 60 | | | | | |
| 65 | | | | | |

The operator confirmed PWM operation on 2026-12-29. In IMG_20261229_133740223_HDR.jpg (Keysight DSOX1204A, 500 ns/div), the apparent GP28 period is about 2.6 µs with roughly equal high and low times. The GP7 pulse appears about 250 ns wide. The presumed filter trace (CH2, 100 mV/div) shows transients near PWM edges and the falling marker edge. Their cause is undetermined. These are visual estimates. DC levels, startup and shutdown extrema, jitter and the duty sweep remain unverified.

Record board revision, probe and scope settings, supply, measured component values, startup and shutdown extrema, jitter and CLI checks. Review waveform captures together before moving to 01B.
