# Pico 2 digital amplifier research

Respond in Norwegian. Use English for project artifacts. Clarify ambiguous Norwegian instructions before changes. Only commit task-related files when asked. Preserve unrelated work.

- Purpose is to measure RP2350 peripheral and control limits on a passive breadboard. No power stage. The hardware basis is the user-approved text description. See docs/bench.md for wiring and tests.
- Use C11, official Pico SDK 2.3.1, CMake, Ninja, Cortex-M33 and native UF2. See README.md for Linux instructions. Keep hardware setup in carrier.c, configuration in carrier.h and CMake, and USB commands outside real-time paths.
- 01A only on W6300-EVB-Pico2. GP28 fixed 384 kHz PWM at 144 MHz, TOP 374. GP7 optional synchronous marker. One core. Keep GP26/27 high impedance without digital inputs or pulls. Enforce steady 35–65% bounds, ramp transitions and keep JP1 open for initial tests.
- Read docs/timing.md before adding ADC. Plan 48 MHz ADC, divider 124, 384 kS/s total, 750 cycles per pair. No blocking, logging, allocation or USB in the timed path. Measure before adding a second core.
- 01A PWM observed on the bench. Filter voltage and transient limits remain unverified. Maintain this file and docs/results.md after each stage. Never label calculations as measurements. Wait for joint review before 01B acquisition, then 01C sine, 01D open-loop passthrough, 01E phase sweep. Gate 01F on measured open-loop behavior, simulation, stability analysis, fault shutdown and conservative limits. Feedback stays disabled by default.
