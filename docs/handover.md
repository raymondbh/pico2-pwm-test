# Experiment 01 handover — 2026-12-30

## Start here

**Next session: measure the spread of GP26-to-GP28 step delay in open loop.** The last exchange proposed 997 Hz. No 997 Hz captures have been supplied. Analyze new scope photos first if provided. No reflash is needed if the phase 8 live image is running. The photos alone cannot identify the flashed binary. Stay on Experiment 01.

Respond in Norwegian. Write code, comments and project documents in English. Read [AGENTS.md](../AGENTS.md) and [timing.md](timing.md) before changing acquisition. Clarify ambiguous instructions before edits. Respect existing work and only commit or push when asked. The operator prefers direct bench steps, automatic operation and flashable UF2 files. They accepted breadboard noise and deferred a general wiring investigation. Prioritize evidence relevant to sampling and control.

## Next bench measurement

1. Use [01G live](bench.md#01g-stream-timing) from `build-01g-phase8/e01g_live.uf2`. The identically named file in `build-01g` uses phase 89. Hold phase 89 and 01F. Live has no USB console. See [build hash and timing results](results.md#01g-third-dynamic-capture).
2. Keep JP1 open. The planned setup has GP27 at verified 1.65 V through 1 k? and GP26 driven through 1 k?. Power down before rewiring. Do not drive unpowered inputs. Check levels at GP26.
3. Change the 1 kHz square wave to 997 Hz at 400 mVpp around +1.65 V. At nominal rates 1 kHz gives exactly 192 ADC0 sample intervals per cycle. At 997 Hz the relative timing shifts between cycles.
4. CH1 GP26 (200 mV/div), CH2 GP28 before the filter (2 V/div worked), DC coupling, 2 ?s/div, rising trigger near the CH1 midpoint about 20% from the left. Start with 3?5 single acquisitions. Prefer cursors or waveform exports when available. Distinguish the input step from PWM-related spikes.
5. For each shot use the CH1 midpoint as time zero. Compare successive CH2 high widths, approximately 1.15 ?s before and 1.45 ?s after. Record the start and falling edge of the first wider pulse separately. Confirm the next pulse remains wide. Report the observed range and count. A few shots cannot bound worst-case latency. Ignore automated phase between unlike frequencies.
6. Discuss the results with the operator. Before feedback, update the sampled plant model for measured parasitics and delay, compare immediate ADC1 processing against waiting for ADC0 and evaluate stability margins, fault shutdown and conservative bounds. Keep the ADC0 forward path separate from ADC1 correction. Do not add individual modeled delays twice.

## Summary of evidence

- **01E.** Three complete sweeps of 7,750 rows each. [Analysis](01e-analysis.md) and [controls](results.md#01e-3-midscale-control). Median phase spans for filter, ground and nominal midscale were 345.22, 37.14 and 508.12 codes. Both channels peak at 105. The moving trough follows PWM width. Ground clips negative excursions. GP27 scope spikes are periodic. Coupling and probe contributions remain unresolved. Avoid direct subtraction. The operator chose to continue with the breadboard.
- **01G.** A PWM-paced DMA launch starts each continuous block. SRAM polling follows. ADC0 alone commands PWM. ADC1 is observation only. [Diagnostic firmware](../src/stream_check.c) discards a 4096-pair fade and retains 16384 pairs at 8 then 89. Software timestamps cannot locate the ADC aperture. Inspect circular ranges because the mode can move within a broad cluster.
- **Phase choice.** All 98,304 dynamic pairs at about 10 kHz and estimated 797 mVpp passed mapping checks without clipping. Read0 to written took 95?101 ticks (0.660?0.701 ?s nominal). Minimum post-write margin to wrap was 243 ticks at 8 versus 6 at 89. Phase 8 gives more processing margin and may impose more delay. Wrap between stamps does not prove a missed latch. Both phases showed variable service timing between boots.
- **Scope.** [LC output](results.md#lc-output-step-response), CH2 confirmed at the capacitor, visual onset about 9?10 ?s and midpoint about 13?14 ?s. [Direct PWM](results.md#open-loop-pwm-step-response), first wider period about +8.5 ?s and its falling edge about +10 ?s. These are visual estimates from separate shots. Do not subtract them or assume a fixed 10 ?s loop delay.

## Workspace and preservation

Root `C:\Users\raymond\Documents\pico2-pwm-test`. Preserve the ten original CSVs untracked in place. They require separate transfer when moving machines. See [SHA-256 manifest](captures-20261230.sha256). Scope photos came from Downloads via chat and are outside Git. Generated build folders are ignored. No push was requested.

| File prefix | Time suffixes before .csv | Use |
|---|---|---|
| 01E-20261230- | 120637-321, 122826-384, 123516-944 | Filter, both grounded, ADC1 midscale |
| 01G-20261230- | 130013-560, 130317-815, 130640-053 | Grounded ADC0, ADC1 midscale |
| 01G-20261230- | 131430-191 | Near zero, exclude from dynamic analysis |
| 01G-20261230- | 131739-200, 131915-294, 132123-603 | Three valid 10 kHz starts |

Commits `7e028b5` and `a60735f` contain 01E analysis and 01G firmware. See [results](results.md) for chronological details. Earlier pending-test notes describe their own dates.

## Hardware baseline

WIZnet W6300-EVB-Pico2, RP2350 Cortex-M33, USB powered, high-impedance instrumentation. No speaker or power stage. Confirmed by the operator on 2026-12-30. The older summary lists GP14 and GP7. Those assignments are superseded.

| Physical pin | GPIO | Current role |
|---|---|---|
| 34 | GP28, PWM6 A | 384 kHz edge-aligned PWM |
| 31 | GP26, ADC0 | Reference input through 1 kΩ |
| 32 | GP27, ADC1 | Capacitor voltage through 1 kΩ and JP1 |
| 28 | GND | Filter return |
| 33 | AGND | Generator return, common ground on this board |
| 35 | ADC_VREF | Measure reference for scaling |
| 10 | GP7 | High impedance since 01B |

GP28 → 4.3 kΩ → 120 Ω → 10 mH → output, 1 nF from output to pin 28. The 4420 Ω is the external resistor sum alone. Winding DCR and GPIO output impedance remain unknown. GP15–22 are shared with W6300. Keep GP26/27 digital inputs and pulls off. The historical 390 Ω, 1 mH, 10 nF design does not describe this setup.

Keep JP1 open for initial tests. Verify the DC-coupled voltage envelope at startup, shutdown and across duty before connecting ADC1. Power down before rewiring. Remove any temporary GP27 ground connection before closing JP1. Never connect raw GP28 to ADC1. In 01E, closing JP1 enables observation only. A physically connected return and active digital feedback are different states.

## Firmware map

- 01A was fixed-duty PWM with a GP7 marker. See its commit for the old build. 01B is the current fixed-duty USB diagnostic image. It supports `status`, `duty NN`, `stop`, `start`, `capture`, `capture 0`, `capture 1` and `dump`. Use known distinct DC levels for ADC channel-order checks. Physical 01B qualification has not been reported.
- 01C internal sine generation was deferred by agreement. 01D uses an external generator and automatically passes ADC0 to PWM. ADC1 is observed only. No serial console. Preserve as the open-loop reference.
- 01E is the fixed-duty phase sweep image. PWM is independent of both ADC readings. The two passes start on boot. USB enumeration follows the first complete run or failure. A subsequent `sweep` replaces the in-memory result. A `dump` reads it without rerunning. The board returns to 50% after success. Faults ramp down and require reset.
- 01F is a separate experimental image, excluded unless `BUILD_FEEDBACK_TEST=ON`. Flashing it can automatically engage feedback after qualification. Keep it on hold. The previous proportional trial uses ADC0 plus one eighth of the difference from the preceding ADC1, truncated and limited to ±64 codes. PWM is limited to 150–225 ticks after startup. Its input windows, fade and shutdown checks do not establish hardware stability. Opening JP1 on a live 01F board leaves a floating input.
- Shared settings and bounds live in [carrier.h](../include/carrier.h), hardware in [carrier.c](../src/carrier.c), targets in [CMakeLists.txt](../CMakeLists.txt). 01D and 01F use [passthrough.c](../src/passthrough.c) and SRAM polling. Only 01B and 01E use capture DMA. Keep one core, bounded transitions, no USB, allocation, logging or blocking operations inside timed windows.

## What 01E records

Nominal clocks are 144 MHz system and 48 MHz ADC. TOP 374 and divider 1 give 375 ticks per carrier, 6.944 ns per tick and 2.60417 µs per period. ADC divider 124 gives 384 kS/s total. ADC0 precedes ADC1 by one nominal PWM period. Each channel gets 192 kS/s. The ADC conversion itself takes 96 ADC clocks or 2 µs. Nominal clock and timing figures are calculations.

[The sweep](../src/sweep.c) visits integer duty commands from 35 through 65 in ascending order twice. The realized duty is ticks/375, with 132, 188 and 243 ticks at 35, 50 and 65%. An internal pinless PWM0 starts with PWM6. Three PWM0 retard operations between records offset the next launch by three system ticks. There are 125 offsets per duty. PWM6 runs continuously. A wrap-paced DMA resets the ADC divider, chains a START_MANY write, and FIFO DMA collects 512 alternating 16-bit words. A final DMA reads PWM6 CTR at block completion. All conversion and FIFO flags matter because channel tags are absent.

[Statistics](../src/sweep_stats.c) discard eight pairs and retain 248 per row. The CSV contains summary statistics, not raw time series. Divide every field ending in `_milli` by 1000 for ADC codes. ADC1 SD is the within-record population standard deviation. Min and max are already in codes. ADC0 has a mean only. Keep pass and duty separate. The nominal shift is `phase × 3 / 144 MHz`. `end_tick` measures DMA completion phase. Neither field gives the absolute sampling aperture. Do not convert a phase index directly to nanoseconds after the physical rising edge without calibration.

## Original filter capture

The operator confirmed JP1 closed, ADC0 grounded, ADC1 at the capacitor and scope connected to the output. Reference voltage and probe loading remain unconfirmed. Original SHA-256 `1e0476e6d863c308a38d13611556c315d385325686071c5900f45b2f13fd13da`.

- All 7750 data rows passed checks for expected order, pass, duty, ticks, phase, offset, n=248, end tick range, min/mean/max consistency and SD bounds.
- Compute `(end_tick - offset_ticks) % 375`. The result is 342 for 7749 rows and 345 once at pass 1, duty 43%, phase 0. This is strong completion-phase repeatability within this file. It does not prove 20.83 ns aperture resolution or repeatability across resets.
- Matched absolute pass differences in ADC1 means have median 0.045 code and maximum 0.689 code. The maximum occurs at the same 43% phase-0 exception. Median ADC1 within-record SD is 0.731 code. ADC0 means range from 0 to 20.274 codes with median 3.335. Zero clipping on ADC0 can hide negative disturbances.
- The large change across phases is distinct from the small within-phase scatter. The table uses pass 1 ADC1 means in codes, averaged equally over all phases for each duty. Span is max minus min of those means.

| Duty | Mean over phases | Span | Phase of min | Phase of max |
|---|---:|---:|---:|---:|
| 35% | 1447.739 | 387.746 | 24 | 105 |
| 50% | 2063.975 | 345.778 | 43 | 105 |
| 65% | 2667.167 | 388.795 | 61 | 105 |

At 50%, a nominal 3.3 V reference would convert the span to about 279 mVpp. The earlier generator experiment reported 66 mVpp. The setups and estimators differ. Do not equate these numbers. ADC0 also shows a sharp excursion at phase 105. Investigate shared switching pickup, ADC reference disturbance, mux settling and the measurement chain before treating the extreme codes as actual capacitor ripple. A fixed feature and a duty-dependent moving feature are compatible with switching edges. They do not by themselves establish which phase is the aperture origin.

## Prior evidence and design goals

The full frequency tables are in [results.md](results.md). The separate ~9.97 kHz photo showed −42.07° and 440 mVpp. The operator's later 10 kHz sweep entry was −38.9° and 990 mVpp. Preserve both contexts. The sweep used roughly 920 mVpp around +1.65 V. Its 20 kHz point was −77.6° and −0.45 dB relative to 1 kHz. The 40 kHz point was −171°. Peak-to-peak amplitudes include ripple. The average phase-equivalent residual after subtracting nominal LC lag was about 6.35 µs over 5–35 kHz. This is neither measured CPU execution time nor the return-loop delay.

Nominal f0 is 50.33 kHz and Q about 0.715. Measured coil resonance with probe loading was about 253 kHz. The operator estimated 321 kHz after probe compensation. At 384 kHz the passive generator test gave about −44.44 dB and −15°, far from the ideal model's −35.30 dB and −169.44°. [filter_model.py](../tools/filter_model.py) includes illustrative parallel capacitance scenarios only in frequency response. [feedback_model.py](../tools/feedback_model.py) still uses an ideal inductor for the switched cases and bound. Its 51 simulated cases do not validate the hardware. The provisional crossover goal of 15–20 kHz, phase margin ≥60° and gain margin ≥10 dB are exploration goals from the operator, not demonstrated capabilities. Assess the true return ratio first.

## Local reproduction

Use the existing installation in C:\Pico. Run the following from the project root in Command Prompt. The environment script sets PATH only in that session. The SDK is the official 2.3.1 release. The previous build used Arm GCC 14.2.1, CMake, Ninja, picotool 2.3.1 and embedded Python 3.12.10. For an independent reproduction use a fresh ignored build directory to preserve the supplied image.

```bat
call C:\Pico\pico-env.cmd
cmake -S . -B build-review -G Ninja -DPICO_BOARD=pico2 -DPICO_PLATFORM=rp2350-arm-s -DCMAKE_BUILD_TYPE=Release -DSTREAM_PHASE=8 -DBUILD_FEEDBACK_TEST=OFF -Dpicotool_DIR=C:/Pico/picotool-2.3.1/picotool -DPython3_EXECUTABLE=C:/Pico/python312/python.exe
cmake --build build-review --target e01g_live e01g e01e
picotool info -a build-review\e01g_live.uf2
python tools\analyze_01e.py
python tools\compare_01e.py
for %F in (01G-*.csv) do python tools\analyze_stream.py "%F"
python tools\filter_model.py
python tools\feedback_model.py
```

The 01E scripts regenerate tracked SVGs. The 01G analyzer checks default duty bounds and prints timing distributions. To retrieve a new **diagnostic** capture only, use the actual port (previously COM3) in PowerShell.

```powershell
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\tools\read_stream.ps1 COM3
```

The diagnostic completes before USB enumeration. A second dump retrieves the same record. For a new run use RUN/reset while powered with the input already present. The 01E receiver `read_sweep.ps1` only works with 01E. Neither receiver works with live mode. The CMake default is phase 89, so specify 8 explicitly for live mode.
