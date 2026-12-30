# Pico 2 digital amplifier research

Preserve all untracked 01G CSVs. [Three dynamic captures](docs/results.md#01g-third-dynamic-capture) favor phase 8. The [PWM step photo](docs/results.md#open-loop-pwm-step-response) provides one visual latency estimate. Check the range over multiple transitions. Hold the phase-89 live image and 01F.

Preserve all three untracked 01E CSVs. The [ground control](docs/results.md#01e-2-ground-control) and [midscale control](docs/results.md#01e-3-midscale-control) show phase-dependent disturbances. Avoid direct subtraction. The [GP27 scope trace](docs/results.md#gp27-scope-observation) shows periodic spikes. Check probe pickup and alignment with GP28.

See [01E analysis](docs/01e-analysis.md) for the offline sweep results. Phase windows 4–12 and 85–93 are candidates for bench validation only. Absolute aperture and DC accuracy remain unknown. Keep 01F on hold.

Read [the 2026-12-30 handover](docs/handover.md) before resuming. Next proposed test is a 997 Hz square wave with phase 8 live, JP1 open and GP26/GP28 on the scope. Preserve all ten untracked CSVs in the [capture manifest](docs/captures-20261230.sha256).

Respond in Norwegian. Use English for project artifacts. Clarify ambiguous Norwegian instructions before changes. Only commit task-related files when asked. Preserve unrelated work.

- Purpose is to measure RP2350 peripheral and control limits on a passive breadboard. No power stage. The hardware basis is the user-approved text description. See docs/bench.md for wiring and tests.
- Use C11, official Pico SDK 2.3.1, CMake, Ninja, Cortex-M33 and native UF2. See README.md for Linux instructions. Keep hardware setup in carrier.c, configuration in carrier.h and CMake, and USB commands outside real-time paths.
- 01D continuous open-loop passthrough and 01B diagnostics on W6300-EVB-Pico2. GP28 fixed 384 kHz PWM at 144 MHz, TOP 374. Filter: 4.3 kΩ + 120 Ω external series resistance, 10 mH and 1 nF. DCR and GPIO losses unknown. GP7 disabled and high impedance. One core. Keep GP26/27 high impedance without digital inputs or pulls. Enforce steady 35–65% bounds, ramp transitions and keep JP1 open for initial tests.
- Read docs/timing.md before changing acquisition. Use 48 MHz ADC, divider 124, 384 kS/s total, 750 cycles per pair. 01D polls from SRAM with ADC0 controlling duty and ADC1 observation only. No USB in 01D. 01B captures 512 raw samples via DMA on demand. No blocking, logging, allocation or USB in the timed path. Measure before adding a second core.
- 01A PWM observed on the bench. Filter voltage and transient limits remain unverified. Maintain this file and docs/results.md after each stage. Never label calculations as measurements. 01C sine deferred by agreement. 01D scope observations recorded. 01B verification pending. 01E open-loop sweep approved and built. Two passes of 125 nominal phase steps per duty. Verify the grid and ADC1 timing on hardware before interpreting phase. Gate 01F on measured open-loop behavior, simulation, stability analysis, fault shutdown and conservative limits. Feedback stays disabled by default. Only the opt-in 01F image applies bounded proportional feedback after qualification. See docs/bench.md before use. 01F bench verification pending.
