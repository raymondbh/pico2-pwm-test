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

### Subsequent file review — 2026-12-30

The local file `01E-20261230-120637-321.csv` contains both complete passes (7750 rows). The DMA end tick minus nominal offset modulo 375 was 342 in 7749 rows and 345 once. The median absolute difference between paired ADC1 means was 0.045 code. These file-derived checks do not calibrate aperture timing. Physical wiring and capture conditions for this file remain to be confirmed. See the [handover](handover.md) for the file hash, phase extrema and analysis plan.

### 01E offline analysis — 2026-12-30

Operator clarification for `01E-20261230-120637-321.csv` supersedes the earlier setup uncertainty. JP1 was closed, ADC1 sensed the capacitor, ADC0 was connected to ground and the scope was attached to the filter output. The ADC0 ground path resistance was not specified.

The [analysis and figures](01e-analysis.md) show coincident ADC0 and ADC1 maxima at index 105 in all 62 profiles. The circular distance to the ADC1 minimum tracks PWM width within one system tick. Median within-record SD was 0.731 code. Across 31 commands, windows 4–12 and 85–93 retained opposite signed offsets of up to about 32 codes relative to each pass and duty phase average. Neither window is calibrated. Hold 01F pending independent voltage, timing, dynamic and stability checks.

### 01E-2 ground control

2026-12-30. Operator reported both inputs grounded through 1 kΩ. JP1 and probe state were not independently reported for this run. File `01E-20261230-122826-384.csv`, SHA-256 `c0f7295fce48d508100898af24f9d9997827446b703fde318c412d200d9540f5`. Run `python tools/compare_01e.py` with both original files to reproduce the comparison. Both 7,750-row grids passed the same checks.

![Filter and ground control at 50 percent command, different vertical scales](01e-control.svg)

Across 31 commands and two passes, both channels peaked at nominal index 105 in both files. Values below are in ADC codes. Peak excess is the median of 62 differences between index 105 and each profile's median.

| Quantity | 01E-1 filter | 01E-2 ground |
|---|---:|---:|
| ADC0 peak excess | 16.639 | 3.410 |
| ADC1 peak excess | 186.706 | 34.151 |
| Median ADC1 within-record SD | 0.731 | 0.717 |
| Median absolute ADC1 pass change | 0.045 | 0.242 |
| 95th percentile absolute ADC1 pass change | 0.137 | 0.722 |

Grounded ADC1 reached zero mean in 234 records. All 62 matched filter troughs and both immediate neighbors were zero. The other 48 zeros were two steps away. This tracks the moving edge even under ground termination. The lower rail hides negative amplitude. At index 105 the median ADC1 mean was 37.143. The peak excess corresponds to about 27.5 mV at an assumed 3.3 V reference. The cause and its contribution under filter loading remain unresolved. Completion offset was 343 ticks throughout, one tick above the earlier mode. Aperture alignment between runs is unknown. Do not subtract the two waveforms.

Signed pass changes on ADC0 and ADC1 correlate strongly in the control (Pearson r = 0.947 across 3,875 pairs, compared with 0.086 previously). Median absolute change of ADC1 minus ADC0 is 0.048 code. A shared shift is plausible. The export cannot identify its source.

Grounded ADC1 means in windows 4–12 and 85–93 have medians 2.960 and 2.984, respectively. Maximum SD is 0.907 and 1.007. Both remain candidates only. Prioritize a stable midscale **ADC1** control with ADC0 still grounded and JP1 open to expose both polarities before the separate ADC0 midscale test. Keep 01F on hold.

### 01E-3 midscale control

2026-12-30. Operator reported 1.65 V on ADC1. File `01E-20261230-123516-944.csv`, SHA-256 `221f27f835132c5cba66a8684f842475bd3dd6312cebeec3c3149c838ab34b21`. Run `python tools/compare_01e.py` with all three CSVs. All 7,750 new rows passed validation. Completion offset was 343 ticks throughout, matching the ground control. Recorded ADC1 extrema were 1764 and 2349 with no rail clipping.

![ADC1 deviations on identical vertical scales at 50 percent command](01e-midscale.svg)

Each profile comprises 125 record means at one duty in one pass. The plot subtracts each profile's median to compare shape. This differs from the phase average used for the original residual maps. The table gives medians over 62 profiles except for SD (7,750 records) and repeat change (3,875 matched pairs). All quantities are in ADC codes. A and B are the per-profile medians over indices 4–12 and 85–93.

| Quantity | Filter | Ground | Midscale |
|---|---:|---:|---:|
| ADC1 phase span | 345.220 | 37.143 | 508.122 |
| A minus B | +39.165 | −0.022 | −0.026 |
| Within-record SD | 0.731 | 0.717 | 2.327 |
| Absolute pass change | 0.045 | 0.242 | 0.214 |

Both midscale channels peak at 105 for all 62 profiles. ADC1 reaches a median +255.273 codes above the profile median. The trough matches the filter minimum index in all 62 cases. Its median relative level is −253.103 codes. Grouping by PWM ticks modulo 3 yields −253.25, −307.45 and −189.80 for remainders 0, 1 and 2. The deepest group differs from the filter run, further reason to avoid pointwise subtraction. Spans range from 444.302 to 563.162 codes. Even the smallest exceeds the largest filter span. At assumed 3.3 V reference the median span corresponds to about 409 mV peak to peak in code-equivalent units. No independent pin voltage measurement follows from this conversion.

The largest absolute deviation of a midscale record mean from its profile median was 0.867 code in A and 0.939 in B. Median SD was 2.316 and 2.324, respectively. Both exceed the earlier exploratory SD screen of 1.3. The windows remain locally flat but noisier under this setup. Their separation in the filter run is absent in both controls. The connected filter or its measurement path contributes a broad phase dependence distinct from the narrow excursions. No absolute DC accuracy or optimal streaming phase is established.

Check GP27 directly with the scope triggered from GP28 under the same midscale setup. Compare the source side of the series resistor if present. Record probe loading, grounding, source impedance and reference voltage. This helps distinguish a disturbance already present at the pin from effects in the conversion path. Keep feedback disabled.

### GP27 scope observation

The operator identified CH1 in IMG_20261230_124418319_HDR.jpg as ADC1 (GP27). At 500 mV/div and 500 ns/div, two negative spikes are roughly 5.2 divisions apart with a positive spike near the midpoint. The estimated 2.6 µs spacing agrees with the nominal 384 kHz period at roughly 50% duty. No PWM trace is visible to establish edge alignment. The display reads Ampl(1) 740 mV. Record this separately from Vpp and the 01E-3 code span. Probe pickup, local ground movement and pin voltage remain unresolved. Compare with a shorted probe at local ground using the same GP28 trigger, then check both sides of the input resistor.

### 01G build — 2026-12-30

Proceed with the existing passive setup and test phase placement. The coupling mechanism remains unresolved. SDK 2.3.1 Release builds target RP2350 ARM Secure. Both SRAM loops start at 0x20000110 with identical instructions and different SRAM data addresses. A host mock exercised the diagnostic dump and Python analyzer with 32,768 synthetic pairs including wrap crossings. No hardware timing, serial transfer or loop stability is established. See [bench procedure](bench.md#01g-stream-timing).

| Image | SHA-256 |
|---|---|
| e01g.uf2 | `f2677d133a7372fdffd8c909fd4f8b493b116ab3aea9136d3f942645cb2c2e77` |
| e01g_live.uf2 (89) | `fb09c90453d9b13cb4530faee860696905ca740c422c5b83f3cc9808291e0d48` |

### 01G first capture

Operator-confirmed wiring for this capture: ADC0 (GP26) connected to GND through 1 kΩ and ADC1 (GP27) connected to 1.65 V through 1 kΩ.

2026-12-30. Retrieved the retained diagnostic record via COM3 with `tools/read_stream.ps1`. File `01G-20261230-130013-560.csv`, SHA-256 `08c90655ab09de2a771c7561d2c48da94ec917e95bb80d8397b9b6ec7db71009`. Both blocks passed host validation. ADC0 means were 3.232 and 3.414 codes, consistent with ground. All commands were 132 ticks.

| Phase | Pairs | ADC1 mean | ADC1 SD | Post-write counter range | Wraps between timestamps |
|---|---:|---:|---:|---|---:|
| 8 | 16384 | 2079.812 | 2.550 | 103–139 | 0 |
| 89 | 16384 | 2081.030 | 2.537 | 361–374 or 0–22 | 11875 |

Elapsed read0 to written was 98 or 101 ticks in both blocks (nominally 0.681 or 0.701 µs). Phase 89 crossed wrap in 2962–2972 pairs per consecutive 4096-pair quarter. The post-write counter distribution straddles wrap, contradicting the expected margin. A crossing does not establish a missed latch. The command never changed. Phase 8 is the better candidate for consistent post-wrap updates in this run. Repeat across resets and measure changing commands against actual edges before drawing latency conclusions. Hold the phase-89 live image.

### 01G second boot

2026-12-30. COM3 export `01G-20261230-130317-815.csv`, SHA-256 `4ae7a5b844a1aeb4c8a313e75ae0dde6ba102c9e84dfbaa07909a3c460fa5b91`. All 32,768 pairs passed validation at 132 ticks. Neither block crossed wrap between stamps. At phase 8 the written counter ranged from 102 to 138 and at 89 from 327 to 363. ADC1 means were 2080.109 and 2080.181 with SD 2.664 and 2.672, respectively.

Median read0 and read1 counters both shifted from 23 to 22 at phase 8 and from 281 to 247 at phase 89 between boots. The 34-tick shift at 89 is about 236 ns at nominal clock. These are FIFO service observations. They cannot establish an aperture shift. Keep the live image on hold.

### 01G third boot

2026-12-30. COM3 export `01G-20261230-130640-053.csv`, SHA-256 `21cc34c862270a7154e85b00735b5edf595b1767c892fc1e94c25dd9ed399f6e`. All 32,768 pairs passed validation at 132 ticks. Read0 to written was 95 ticks throughout. ADC1 means were 2080.346 and 2080.293 with SD 2.605 and 2.665 at 8 and 89.

| Boot | Phase | Median read0 | Post-write range | Wraps between stamps / 16384 |
|---|---:|---:|---:|---:|
| 1 | 8 | 23 | 103–139 | 0 |
| 2 | 8 | 22 | 102–138 | 0 |
| 3 | 8 | 2 | 82–112 | 7448 |
| 1 | 89 | 281 | 361–397 | 11875 |
| 2 | 89 | 247 | 327–363 | 0 |
| 3 | 89 | 251 | 331–361 | 0 |

Counters are unwrapped locally around each cluster (375 equals 0). At phase 8 on boot 3 the read0 range straddled wrap (−13 to +17). Every post-write stamp was well after wrap. At phase 89 on boot 1 the post-write stamps themselves straddled wrap. The two crossing counts therefore describe different situations. Across three boots phase 8 has the more consistent post-write placement, but neither FIFO service phase is fixed across boots. All 98,304 commands were identical. Check with a changing ADC0 input and GP28 scope trace before inferring latch behavior or latency. No live or feedback qualification.

### 01G fourth capture

2026-12-30. COM3 file `01G-20261230-131430-191.csv`, SHA-256 `d80bbaf1775cd579206cb334dfb38a5a979fce6fa2195ca955e2c25e568aabe2`. All 32,768 pairs passed format and command checks. ADC0 ranged from 2 to 7 at phase 8 and 1 to 7 at phase 89. All commands were 132 ticks. The requested sine was absent during acquisition. Wiring and source timing remain unconfirmed. Exclude this run from dynamic testing. Both captures finish before USB enumeration.

### 01G first dynamic capture

2026-12-30. COM3 file `01G-20261230-131739-200.csv`, SHA-256 `1c62ecdff00fabf703d0e1fe378fcf8f21da555ea3a6be580034bfcb671dc2d4`. All 32,768 commands matched the ADC0 mapping without reaching either clamp. Linear regression of 853 interpolated rising mean crossings per block at nominal 192 kS/s gives 9999.6 and 9999.7 Hz. Fundamental projection at those frequencies gives about 0.797 Vpp in both blocks assuming 3.3 V reference.

| Phase | ADC0 range | PWM ticks | Changes across 16383 transitions | Written counter | ADC1 SD |
|---|---|---|---:|---|---:|
| 8 | 1555–2575 | 142–236 | 16038 | 86–116 | 3.131 |
| 89 | 1564–2576 | 143–236 | 16054 | 326–356 | 3.104 |

All read0-to-written intervals were 95 ticks (nominally 660 ns). At 8 the read counter straddled wrap and 4469 intervals crossed it. The post-write stamp always preceded the next wrap by at least 259 ticks, versus 19 at 89. The stamps do not establish physical latch latency. Repeat across resets and observe GP26 and GP28 together before selecting live timing.

### 01G second dynamic capture

2026-12-30. COM3 file `01G-20261230-131915-294.csv`, SHA-256 `a2d33e1ae9b6a4cac76e115c569038a7aa9d00cb8ea91dd212e22bf08dc967cf`. All 32,768 pairs passed. Using the same estimates as above, both blocks gave about 9999.7 Hz and 0.797 Vpp. Both commanded 143–236 ticks without clipping. Read0 to written took 95, 98 or 101 ticks, with 98 most common in both blocks.

| Phase | Post-write counter | Minimum ticks until wrap | Wraps between stamps | ADC1 SD |
|---|---|---:|---:|---:|
| 8 | 90–132 | 243 | 1498 | 3.217 |
| 89 | 327–369 | 6 | 0 | 3.224 |

The minimum observed time from the post-write stamp to wrap at phase 89 fell from 19 to 6 ticks. Phase 8 retained at least 243 ticks across both dynamic runs. These intervals do not identify the active compare latch or the actual output edge.

### 01G third dynamic capture

2026-12-30. COM3 file `01G-20261230-132123-603.csv`, SHA-256 `ec3785b346bc7bbd09b2a325de6a43fee6e401f6c02375e75663fc3e8d8945af`. Both blocks gave about 9999.7 Hz and 0.797 Vpp by the first run's method. At 8 and 89 the respective ADC1 SDs were 3.206 and 3.214 codes. Read0 to written took 95 ticks throughout. Neither block crossed wrap between stamps.

| Dynamic boot | Written at 8 | Written at 89 | Minimum ticks to wrap at 8 / 89 |
|---|---|---|---|
| 1 | 86–116 | 326–356 | 259 / 19 |
| 2 | 90–132 | 327–369 | 243 / 6 |
| 3 | 101–131 | 335–365 | 244 / 10 |

All 98,304 pairs across three boots passed ADC0 mapping checks without hitting the clamps. Phase 8 offers more time after the write stamp before the next wrap. It could also impose more delay. Measure the physical response before selecting control timing. The separate Release build `build-01g-phase8/e01g_live.uf2` uses `-DSTREAM_PHASE=8 -DBUILD_FEEDBACK_TEST=OFF`, SDK 2.3.1, RP2350 ARM Secure, SHA-256 `6f8e2d683bd265ac41aeb7b264fbc451a270211f8c3e9fa23b496208a7a35e8d`. Bench verification pending.

### LC output step response

The operator confirmed CH2 at the inductor–capacitor junction in IMG_20261230_132800158_HDR.jpg. The display shows 5 µs/div, 200 mV/div on both channels and amplitude readings of 400 mV on CH1 and 440 mV on CH2. Relative to the CH1 rising midpoint, the CH2 envelope appears to start rising about 9–10 µs later and reaches its midpoint after roughly 13–14 µs. These are visual estimates from one capture including filter dynamics and ripple. The photo does not establish GP26-to-GP28 latency, DC gain or loop delay. Capture GP28 directly for the first widened pulse.

### Open-loop PWM step response

IMG_20261230_133919173_HDR.jpg shows 2 µs/div and displayed amplitudes of 390 mV on CH1 and 3.4 V on CH2. With the planned GP26 and GP28 probe assignments, the first three PWM pulses after the input rising midpoint remain about 1.15 µs wide. The fourth starts near +8.5 µs and falls near +10 µs, about 1.45 µs wide. The rising edge follows the regular carrier cadence. The delayed falling edge reveals the width change. These are visual estimates for one transition. Repeat with varying input phase to assess the latency range. Do not subtract the separate LC capture or infer ADC1 loop delay.
