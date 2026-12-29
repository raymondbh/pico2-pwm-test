# 01A bench procedure

The approved text description replaces the unavailable Pico2_LC_E01_v02.zip for this iteration. Verify physical wiring before use. Only a USB-powered W6300-EVB-Pico2 and high-impedance instrumentation are assumed. Leave GP15–GP22 free for the onboard Ethernet controller. [WIZnet pin assignments](https://docs.wiznet.io/Product/Chip/Ethernet/W6300/w6300-evb-pico2) identify GP16 as W6300 CSn.

1. With power off, open JP1, disconnect the generator and leave GP26 (pin 31) and GP27 (32) undriven. Verify GP28 (34) → 390 Ω → 1 mH → output, with 10 nF from output to GND (28). The future feedback path runs through 1 kΩ and JP1 to GP27. The generator will use 1 kΩ to GP26. AGND is 33 and ADC_VREF is 35. Neither is the filter return. No 50 Ω termination.
2. Use compensated 10× probes, high impedance, short ground connections to common GND (pin 8 for scope reference). Probe GP28 and GP7 (10). Use a third channel or a second pass for the capacitor. Do not ground a signal node. Arm a single shot on GP7 rising with pretrigger to see startup.
3. Hold BOOTSEL while connecting USB, release, then copy e01a.uf2 to the boot drive. This replaces the current application. The board reboots automatically. Expect GP7 pulses immediately after PWM setup and GP28 rising from zero in one-tick steps approximately every 100 µs. Default ramp takes about 18.8 ms. Very narrow initial pulses may be attenuated by the pads. Check overshoot and ringing before connecting JP1.
4. Trigger on rising GP7. Expect 384 kHz, period 2.60417 µs, GP7 high for 250 ns, aligned with the beginning of each carrier period. Measure pad skew and period variation using persistence. GP7 remains active during stop. With SYNC_OUTPUT off it is high impedance. GP7 is independent of CPU execution and does not mark ADC events.
5. Open the USB CDC port, e.g. `picocom -b 115200 /dev/ttyACM0`. Send lowercase ASCII lines terminated by CR or LF. Try `help`, `status`, `stop`, `duty 50`, `start`. Stopped GP28 stays driven low. A stopped duty command only changes the next target. Settings are volatile. Closing the port leaves PWM running. Invalid limits such as `duty 66` must leave the previous setting unchanged.
6. With JP1 still open, send `duty NN` for each row, starting at 50 and stepping gradually to both ends. Wait at least 50 ms after the reply. Measure actual high/low voltage, high time, DC mean and ripple. Use DC coupling for mean and transients, then AC coupling at higher sensitivity for ripple. Record scope bandwidth, sample rate, probe loading and noise floor. Compare with GP7 disabled in a separate build if coupling is suspected.
7. Capture `stop` and `start` on the scope. The ramp deliberately crosses below 35% during startup and shutdown. Power removal and resets bypass the ramp. Check for excursions outside the supply rails. If wiring, heating, overshoot or unexplained timing is suspect, stop testing and inspect before reconnecting. Keep JP1 open until the measured voltage envelope is suitable for ADC1.

## Predictions only

| Command % | Ticks | Actual % | High µs | Mean V | Ripple mVpp |
|---:|---:|---:|---:|---:|---:|
|35|132|35.200|0.9167|1.1616|64.0|
|40|150|40.000|1.0417|1.3200|67.3|
|45|169|45.067|1.1736|1.4872|69.5|
|50|188|50.133|1.3056|1.6544|70.2|
|55|206|54.933|1.4306|1.8128|69.5|
|60|225|60.000|1.5625|1.9800|67.3|
|65|243|64.800|1.6875|2.1384|64.0|

Compare values round to nearest, ties up, bounded inward. Mean assumes 0–3.3 V ideal drive. For measured levels use Vlow + duty × (Vhigh − Vlow). The Python model propagates the exact series RLC step solution for 80 periods and samples each half of the final cycle at 1001 points. Assumed total R = 450 Ω includes pad resistance and winding DCR. Peak absolute current near midpoint is about 1.06 mA in steady state. This is no bound on transient current. Component tolerances, nonlinear drive, breadboard parasitics and probe loading remain unknown. Record discrepancies in [results](results.md).
