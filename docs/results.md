# Experiment log

## 01A — 2026-12-28

Configuration and expected values are in [bench.md](bench.md). Baseline 144 MHz, 384 kHz, 188/375, 4 mA, GP7 enabled, JP1 open. Fixed-duty hardware PWM isolates the reconstruction network. See [timing.md](timing.md) for design decisions.

On 2026-12-29 PWM moved to GP28 (pin 34) on the W6300-EVB-Pico2 to shorten the filter wiring. Use GND pin 28 for the filter return. The Release build and host duty test passed. The ELF disassembly confirmed GP28 and GP7 setup. picotool 2.3.1 reported RP2350 ARM Secure, SDK 2.3.1 and USB stdin/stdout. See the initial scope observations below.

GP28 UF2 SHA-256 `703be96fcb780b6034734ba54fb411757e07586196d9dc378fe4ec5d0e45c88a`.

On 2026-12-29 the GP14 Release build passed Windows cross-compilation with Arm GCC 14.2.1 and Pico SDK 2.3.1. picotool 2.3.1 reported RP2350 ARM Secure, pico2 and USB stdin/stdout. The ELF disassembly showed GPIO setup for GP14 and GP7. The host duty test passed.

GP14 UF2 SHA-256 `3cc411e317b9fefb38367447fddec18e3659cb6bf4de6dcc8db6a5b508e760ca`.

Original GP16 build verified by Windows cross-compilation with Arm GCC 10.2.1, CMake 4.1.1, Ninja 1.13.1, Pico SDK 2.3.1 and picotool 2.3.1. Release UF2 inspected as pico2, RP2350 ARM Secure, USB stdin/stdout. Host duty tests passed with MSVC. Linux commands have not been run here.

Original GP16 UF2 SHA-256 `067b4796818fbe1480c47083415bd1ef3550e152854245d65286dfb63e5a4c56`.

Historical 450 Ω, 1 mH, 10 nF model ripple 70.16 mVpp. The scope photo does not establish a precise ripple or DC mean. Unknowns include actual DCR, GPIO levels, parasitics, chip stepping, USB behavior and startup excursions.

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

Record board revision, probe and scope settings, supply, measured component values, startup and shutdown extrema, jitter and CLI checks. After reviewing the scope photo, the operator approved 01B acquisition with GP7 disabled and deferred breadboard transient investigation.

## 01B — 2026-12-29

GP28 fixed PWM, GP7 disabled, one core, no feedback control. The Windows Release build in build-01b passed with Arm GCC 14.2.1 and Pico SDK 2.3.1. picotool 2.3.1 reported RP2350 ARM Secure and USB stdin/stdout. ELF inspection showed GP28 PWM and GP7 function disabled. MSVC host tests passed for duty limits, synthetic record validation, channel statistics and CSV output.

UF2 SHA-256 `c16dbcb809b0f26dfb573b2aed696e1b249d518cee5393345e5f104d2b1a6df1`.

No hardware captures yet. Planned rate is 384 kS/s total, 192 kS/s per channel in paired mode. Verify physical channel order, repeatability, USB operation, timing and mux settling using the [bench procedure](bench.md). Record DC references and scope voltage extrema before connecting JP1.

| Mode | Input levels | DMA µs | ADC0 min/mean/max | ADC1 min/mean/max | Notes |
|---|---|---|---|---|---|
| Paired | | | | | |
| ADC0 | | | | | |
| ADC1 | | | | | |

## 01D — 2026-12-29

The operator approved continuous open-loop passthrough with an external signal source, deferring 01C. GP26 controls GP28. GP27 is observation only. Keep JP1 open for the first test. See the [01D procedure](bench.md).

Windows Release build with Pico SDK 2.3.1 and Arm GCC 14.2.1. The stream loop is in SRAM at 0x20000110 in this build. The host test checked all 4096 codes and startup fade steps for monotonicity and duty limits. Initial scope observations follow.

UF2 SHA-256 `6f8936035168765c146114ea339a0e9a3ab1967c6fa296019403c274071cee79`.

| Input frequency | Input mean / Vpp | Output mean / Vpp | Delay | Observations |
|---|---|---|---|---|
| 1 kHz | | | | Operator reported a visible sine with noise. |
| ~10 kHz | | 440 mVpp including ripple | ~11.72 µs phase equivalent | CH2 ~9.97 kHz, phase −42.07° |

IMG_20261229_141220369_HDR.jpg shows 40 µs/div and 200 mV/div on both traces. CH1 is assumed to be the input and CH2 the filtered output. Delay is calculated from displayed phase and frequency. The photo does not establish DC extrema, fundamental gain or return-loop phase margin.

## 01F — 2026-12-29

Separate opt-in Release image for the passive bench. Default builds retain open-loop operation. See [timing](timing.md) for stability assumptions and [bench](bench.md) for wiring and qualification. No closed-loop hardware measurements yet.

Original 450 Ω, 1 mH, 10 nF simulation only. All 51 switched cases returned to within half a PWM tick of midscale at the end of the DC interval. The largest absolute wrap-sampled output deviation from 1.65 V was 0.316 V. This is not a transient voltage bound.

MSVC tests covered startup qualification, fade, correction sign and limits, and invalid readings. Pico SDK 2.3.1 Release UF2 inspected with picotool. The SRAM loop at 0x20000110 contains no function calls. Fault shutdown timing still needs bench verification.

01F UF2 SHA-256 `e7d664593a37b9a69afc05105e6cff0aad06744168da3c2d7a2dda13c69e3904`.

## 01D sweep and hardware clarification — recorded 2026-12-30

The operator confirmed GP28 (pin 34), GP26 input, GP27 sense and GP7 disabled, superseding the GP14/GP7 pin list in the supplied summary. External series resistors are 4.3 kΩ and 120 Ω. Their nominal sum excludes winding DCR and GPIO output resistance. The filter uses 10 mH and 1 nF.

### Operator measurements

Keysight DSOX1204A, CH1 input, CH2 filtered output, assumed 10× probes. Input approximately 920 mVpp with nominal +1.65 V offset. This sweep is separate from the earlier single photo. Output peak-to-peak includes ripple and noise.

| kHz | Output mVpp | CH2 phase relative to CH1 (degrees) |
|---:|---:|---:|
| 1 | 1000 | -3.35 |
| 5 | 1000 | -19.90 |
| 10 | 990 | -38.90 |
| 15 | 970 | -59.50 |
| 20 | 950 | -77.60 |
| 25 | 930 | -99.00 |
| 30 | 900 | -120.50 |
| 35 | 840 | -142.00 |
| 40 | 800 | -171.00 |

Separate passive filter test, approximately 1 Vpp generator sine.

| kHz | Output mVpp | Phase (degrees) |
|---:|---:|---:|
| 1 | 1000 | -2.6 |
| 10 | 1000 | -15 |
| 20 | 1000 | -34 |
| 50 | 730 | -90 |
| 100 | 250 | -140 |
| 200 | 50 | -165 |
| 384 | 6 | -15 |
| 500 | 12 | -17 |
| 1000 | 16 | -37 |

Reported coil resonance with probe loading was about 253 kHz. The operator estimated 321 kHz after probe correction. With a 384 kHz generator square wave (3.3 Vpp, 1.65 V offset), measured ripple was 96/66/96 mVpp at 35/50/65% duty respectively. The proposed 500 ns sampling offset is unverified.

### Calculations and simulation

Subtracting nominal filter lag from total lag gives a mean equivalent residual delay of 6.35 µs across 5–35 kHz. This includes hold and modulation effects. It does not measure ADC1 loop delay. At 20 kHz the nominal passive phase is −33.41°. At 384 kHz the ideal coil predicts −35.30 dB and −169.44°, versus about −44.44 dB and −15° from the generator test.

The ideal parallel coil capacitance scenarios in tools/filter_model.py give 39.57 pF at 253 kHz and 24.58 pF at 321 kHz. These are equivalent values under an assumed 10 mH inductance. The latter predicts −42.70 dB and −4.48° at the carrier. Neither scenario identifies the complete parasitic network.

The updated ideal-coil switched model returned to within half a tick in 51 cases, with peak wrap deviation 0.317 V. It predicts 64.0/70.2/64.0 mVpp ripple at 35/50/65% commands in steady open loop. The discrepancy at the endpoints matters for sampling bias. Keep feedback testing on hold pending review of the return path.

## 01E — 2026-12-30

The two 01D scope photos IMG_20261230_114843858_HDR.jpg and IMG_20261230_115155535_HDR.jpg show edge-correlated ringing at 500 ns/div. The second shows CH2 AC coupled at 20 mV/div. The apparent quieter interval around 500 ns is a candidate only. No calibrated ADC phase follows from the photos.

The 01E Windows Release build uses Pico SDK 2.3.1 and Arm GCC 14.2.1. picotool verified RP2350 ARM Secure and USB stdin/stdout. The host statistics test passed for constant, alternating, discarded and full-scale samples. A host run with simulated hardware produced 7750 rows through the firmware sweep and dump routines. The offline PowerShell reader validated the rows and recovered the synthetic timing offset. No physical 01E captures or USB serial transfers have been verified.

01E UF2 SHA-256 `edf91168be2a5f6f52963e2b633fe5c24110012ec56b225f3f63bc6e431a211c`.

Record JP1 state, GP26 voltage, reference, scope extrema, CSV filename, timing histogram, repeated mean differences and phase-dependent ADC1 errors. See [bench](bench.md#01e-open-loop-phase-sweep).
