# Bench procedure

The approved text description replaces the unavailable Pico2_LC_E01_v02.zip for this iteration. Verify physical wiring before use. Only a USB-powered W6300-EVB-Pico2 and high-impedance instrumentation are assumed. Leave GP15–GP22 free for the onboard Ethernet controller. [WIZnet pin assignments](https://docs.wiznet.io/Product/Chip/Ethernet/W6300/w6300-evb-pico2) identify GP16 as W6300 CSn.

## Confirmed filter (2026-12-30)

GP28 (pin 34) → 4.3 kΩ → 120 Ω → 10 mH → output. Connect 1 nF from output to GND (pin 28). The two external resistors total 4420 Ω nominal. Winding DCR and GPIO output resistance are additional and unknown. GP7 stays disabled in 01B, 01D, 01E and 01F. The 01A procedure below records the earlier design.

## 01G stream timing

After the three dynamic captures, use `build-01g-phase8/e01g_live.uf2` for step 5. The original `build-01g/e01g_live.uf2` uses phase 89 and remains on hold. For the physical delay test try a 1 kHz square wave, 400 mVpp at GP26 around 1.65 V. Trigger on its rising midpoint. At 2 µs/div compare GP28 falling edges relative to their preceding rising edges. Capture several transitions to see the range of delays to the first wider pulse.

1. Start with **e01g.uf2**. Power down before wiring. Keep JP1 open, GP26 grounded through 1 kΩ and GP27 at a verified 1.65 V through 1 kΩ. Use distinct levels to check channel order. Disable any external source while the board is unpowered. GP7 remains disabled. Monitor GP28 and the capacitor with DC coupling and short probe returns.
2. Flash via BOOTSEL. PWM ramps to 188 ticks. Each capture fades toward the ADC0 command over 4096 pairs and retains the next 16384 pairs. Grounded ADC0 commands **132 ticks (35.2%)**. Expect a return to 188 between runs and after success. A fault ramps to zero and requires reset. USB appears after acquisition. If the source was late, check the captured levels.
3. From PowerShell in the project root run `powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\tools\read_stream.ps1 COM5` with the actual COM port. It saves a new 01G CSV and runs the default-bound checks. A second dump retrieves the same data. Reset for a new capture. Collect several independent boots. For offline review run `python tools/analyze_stream.py FILE.csv`.
4. Check ADC0 near ground, ADC1 near midscale, and compare normalized read phases across both runs and resets. Review the full timing spread and wrap crossings. Investigate mixed wrap behavior, outliers or inconsistent codes before using live mode. Check the capacitor envelope at startup, shutdown and over duty before any later JP1 connection.
5. After review, use **e01g_live.uf2** for scope work. Keep JP1 open initially. Use a known midscale source on ADC0, then a small step around midscale through 1 kΩ. Trigger on GP26, observe the first changed falling edge on GP28 and compare repeated acquisitions. Record step size, thresholds and range of delays. No serial output. Do not flash 01F.

## 01E open-loop phase sweep

1. Power off. Disconnect the generator. Keep GP26 (pin 31) at a known level, initially GND through 1 kΩ. Open JP1. For this first check, tie GP27 (pin 32) to GND through a separate 1 kΩ. Verify the GP28 filter wiring above. The ADC inputs cannot change the PWM duty in 01E.
2. Arm the scope with DC coupling at the capacitor. Flash e01e.uf2 via BOOTSEL. The board automatically ramps from zero to 50%, then sweeps 35–65% twice and returns to 50%. Verify the actual filter voltage stays in the ADC input range during startup and both passes before connecting ADC1. The USB port appears after the sweep, roughly 11–15 seconds after boot. Grounded ADC inputs are a control run only.
3. Power off. Remove the temporary GP27 ground resistor. Route the capacitor output through 1 kΩ and JP1 to GP27 and close JP1. Never connect raw GP28 to the ADC. Keep GP26 at the same known DC level. Reconnect USB normally. The measurement repeats automatically. No reflash is necessary.
4. Close other serial clients. In the project folder run the following with your COM number. Omit COM5 to list ports. The script checks the default grid and writes a timestamped CSV in the current directory.

```powershell
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\tools\read_sweep.ps1 COM5
```

5. Results stay in RAM until reset or another sweep. Add `-Repeat` to replace the record and read a new sweep. Use `-InputFile path.csv` instead of a port for offline checks. A terminal at 115200 can also send `status`, `dump` or `sweep` with CR or LF. The CSV ends with a separate `end` marker. Save only the header and data rows. A failed capture ramps down and rejects the whole grid until reset. Fault numbers 4/5/6/7 denote FIFO/ADC/DMA/timeout, 0 denotes initialization failure.

Compare the two passes and check the end-phase diagnostic before interpreting ADC1. A flat trace can also indicate an open jumper. Use an independent DC mean for absolute errors. A phase average only estimates the mean seen by the ADC. Retain the scope settings, measured reference and GP26 level with each file.

## 01F opt-in feedback test

**Pending model review.** Keep feedback disabled. The ideal series RLC model misses the measured carrier response. See [results](results.md).

1. Use only the passive 01D circuit. Start with JP1 open and 01D loaded. Use DC coupling to verify the capacitor voltage stays within 0 to the ADC reference at startup, during operation and shutdown. The phase photo alone does not establish these limits. Record the open-loop response at 1 kHz and 10 kHz for comparison.
2. With generator output off and USB disconnected, remove any GP27 grounding resistor or divider. Connect the capacitor node through 1 kΩ and JP1 to GP27 (pin 32). Keep the generator on GP26 through its own 1 kΩ. Never connect GP28 directly to ADC1.
3. Flash e01f.uf2 using BOOTSEL. Keep the generator output off until the board is powered. Use 1 kHz, 300 mVpp, +1.65 V DC offset into high impedance. Verify the actual input with a scope. This image automatically applies feedback after qualification. No USB console. A floating input may pass qualification accidentally.
4. If GP28 stays near 50%, check both DC levels. If GP28 ramps to zero, disable the generator, check wiring and reset. Check for unexpected oscillation and clipping. Stop on abnormal behavior. Repeat at 10 kHz with unchanged amplitude. Compare fundamental amplitude and phase with 01D under the same conditions. Peak-to-peak readings include ripple.
5. Disable the generator before disconnecting USB. Reflash e01d.uf2 to return to open loop. Opening JP1 on a running 01F board leaves ADC1 floating and is not a reliable way to disable feedback.

## 01D continuous open-loop passthrough

1. With power and generator output off, leave JP1 open. Connect GP28 (pin 34) → 4.3 kΩ → 120 Ω → 10 mH → output, with 1 nF from output to GND (pin 28). Connect the generator through 1 kΩ to GP26 (pin 31), return to pin 33. Give GP27 (pin 32) a defined level through 1 kΩ to GND for the first test. Leave GP7 disconnected.
2. Use BOOTSEL to copy e01d.uf2. PWM starts automatically. There is no serial port. Enable the generator only with the board powered. Start with a 1 kHz sine, 500 mVpp and +1.65 V offset into high impedance. Verify 1.40–1.90 V at GP26 using DC coupling. Keep the signal within the board ADC range. Disable the generator before removing USB power.
3. Compare GP26 and the capacitor voltage with high-impedance probes and short ground connections. Use GP28 as a third trace if desired. Allow at least 50 ms after startup. Expect roughly 42–58% duty and a filtered sine near 500 mVpp at nominal 3.3 V. Record measured input and output mean, amplitude, delay and clipping. Use the same bandwidth on both channels for phase comparisons.
4. Only after checking filter voltage extrema including startup and shutdown, power down, remove the temporary GP27 ground connection and connect the filter through 1 kΩ and JP1. ADC1 never controls duty. A stream fault ramps GP28 to zero until reset. Use 01B for channel diagnostics.

## 01B finite acquisition

1. With power off, leave JP1 open and the generator disconnected. Verify GP28 (pin 34) → 4.3 kΩ → 120 Ω → 10 mH → output, with 1 nF from output to GND (pin 28). Leave GP7 disconnected. For the first channel-order test, connect GP26 (pin 31) through 1 kΩ to GND. Feed GP27 (pin 32) through 1 kΩ from the midpoint of two equal 1 kΩ resistors between board 3V3 (pin 36) and GND. Keep the filter isolated from this divider.
2. Hold BOOTSEL while connecting USB, release it and copy `e01b.uf2` to the boot drive. This replaces the application and starts PWM automatically. Open USB CDC at 115200 and send lowercase commands with CR or LF. Check `status` for `01B`, `sync=0` and `adc=ready`.
3. Send `capture`. Expect ADC0 near zero and ADC1 near midscale (about 2048 with a nominal 3.3 V reference). Use `dump` to check all 256 pairs. Repeat several times and after reset. Compare with `capture 0` and `capture 1` to check mux settling. Save each dump before starting the next capture. Floating inputs cannot establish order.
4. Keep JP1 open until scope checks confirm that the filter output stays within the ADC input range during startup, shutdown and duty changes. Trigger on GP28. Power down and remove the divider connection before using the filter through 1 kΩ and JP1 on GP27. Keep GP26 at a known level. ADC data never drives PWM in 01B.
5. Compare `stop` and `start` captures, then try `duty 50` and the table below. Wait at least 50 ms after each ramp. Record scope DC mean separately from ADC codes. Repeat captures can see different ripple phases. Wait for `end` before sending commands during a dump. Retry rejected FIFO or conversion records. A DMA fault or timeout disables acquisition until reset.

## 01A historical procedure (commit 4f91175)

1. With power off, open JP1, disconnect the generator and leave GP26 (pin 31) and GP27 (32) undriven. Verify GP28 (34) → 390 Ω → 1 mH → output, with 10 nF from output to GND (28). The future feedback path runs through 1 kΩ and JP1 to GP27. The generator will use 1 kΩ to GP26. AGND is 33 and ADC_VREF is 35. Neither is the filter return. No 50 Ω termination.
2. Use compensated 10× probes, high impedance, short ground connections to common GND (pin 8 for scope reference). Probe GP28 and GP7 (10). Use a third channel or a second pass for the capacitor. Do not ground a signal node. Arm a single shot on GP7 rising with pretrigger to see startup.
3. Hold BOOTSEL while connecting USB, release, then copy e01a.uf2 to the boot drive. This replaces the current application. The board reboots automatically. Expect GP7 pulses immediately after PWM setup and GP28 rising from zero in one-tick steps approximately every 100 µs. Default ramp takes about 18.8 ms. Very narrow initial pulses may be attenuated by the pads. Check overshoot and ringing before connecting JP1.
4. Trigger on rising GP7. Expect 384 kHz, period 2.60417 µs, GP7 high for 250 ns, aligned with the beginning of each carrier period. Measure pad skew and period variation using persistence. GP7 remains active during stop. With SYNC_OUTPUT off it is high impedance. GP7 is independent of CPU execution and does not mark ADC events.
5. Open the USB CDC port, e.g. `picocom -b 115200 /dev/ttyACM0`. Send lowercase ASCII lines terminated by CR or LF. Try `help`, `status`, `stop`, `duty 50`, `start`. Stopped GP28 stays driven low. A stopped duty command only changes the next target. Settings are volatile. Closing the port leaves PWM running. Invalid limits such as `duty 66` must leave the previous setting unchanged.
6. With JP1 still open, send `duty NN` for each row, starting at 50 and stepping gradually to both ends. Wait at least 50 ms after the reply. Measure actual high/low voltage, high time, DC mean and ripple. Use DC coupling for mean and transients, then AC coupling at higher sensitivity for ripple. Record scope bandwidth, sample rate, probe loading and noise floor. Compare with GP7 disabled in a separate build if coupling is suspected.
7. Capture `stop` and `start` on the scope. The ramp deliberately crosses below 35% during startup and shutdown. Power removal and resets bypass the ramp. Check for excursions outside the supply rails. If wiring, heating, overshoot or unexplained timing is suspect, stop testing and inspect before reconnecting. Keep JP1 open until the measured voltage envelope is suitable for ADC1.

## Current nominal predictions (ideal inductor)

| Command % | Ticks | Actual % | High µs | Mean V | Ripple mVpp |
|---:|---:|---:|---:|---:|---:|
|35|132|35.200|0.9167|1.1616|64.0|
|40|150|40.000|1.0417|1.3200|67.4|
|45|169|45.067|1.1736|1.4872|69.5|
|50|188|50.133|1.3056|1.6544|70.2|
|55|206|54.933|1.4306|1.8128|69.5|
|60|225|60.000|1.5625|1.9800|67.4|
|65|243|64.800|1.6875|2.1384|64.0|

Compare values round to nearest, ties up, bounded inward. Mean assumes 0–3.3 V ideal drive. For measured levels use Vlow + duty × (Vhigh − Vlow). The Python model propagates the exact series RLC step solution for 80 periods and samples each half of the final cycle at 1001 points. The nominal calculation includes only the 4420 Ω external resistance and omits inductor self-capacitance. Peak absolute current near midpoint is about 0.106 mA in steady state. This is no bound on transient current. Component tolerances, nonlinear drive, breadboard parasitics and probe loading remain unknown. Record discrepancies in [results](results.md).
