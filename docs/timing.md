# Timing and feasibility review

## Reference basis

- [RP2350 datasheet](https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf), release 9, 19 November 2026. See clocks, GPIO function table, DMA request selection, §§12.4–12.5 and Appendix D.
- [Pico 2 datasheet](https://datasheets.raspberrypi.com/pico/pico-2-datasheet.pdf), release 5, board pinout and ADC reference circuitry.
- [SDK hardware API](https://www.raspberrypi.com/documentation/pico-sdk/hardware.html) and [SDK 2.3.1](https://github.com/raspberrypi/pico-sdk/releases/tag/2.3.1), specifically hardware_adc, hardware_pwm and pico_runtime_init/runtime_init_clocks.c.

## Clock and data path

Retain the proposed baseline. The board crystal references two PLLs. The SDK normally supplies clk_adc from PLL_USB at 48 MHz. Set clk_sys to 144 MHz from PLL_SYS before PWM or USB startup. The 3:1 ratio avoids fractional timing patterns but separate PLLs and clock-domain crossings leave initial phase and jitter to be measured. SDK frequency reporting describes configured rates. Verify physical rate externally.

GP28 = PWM6 A. In 01A the GP7 marker used PWM3 B with both counters starting at TOP. In 01B only PWM6 runs and GP7 is high impedance. This application owns the PWM block. Divider 1 and edge alignment give 144 MHz / 375 = 384 kHz. Each tick is 6.944 ns or 8.8 mV of ideal mean output. Only 112 steady levels fit the selected bounds, about 6.81 bits of range versus log2(375) = 8.55 for a full period. A constant 50% is impossible. Alternating 187 and 188 adds a 192 kHz component and would confound fixed-duty tests. CC and TOP writes while running take effect at wrap. A duty change first moves the falling edge at CC ticks after that wrap. The LC response follows the physical edges.

01B sets the ADC divider to 124. Period = 1 + 124 = 125 ADC clocks. Conversion takes 96 clocks (2 µs), leaving 29 clocks (604 ns). Each channel gets 192 kS/s, 5.2083 µs between samples and 9.6 samples per 20 kHz cycle. ADC1 follows ADC0 by 2.6042 µs or 18.75° at 20 kHz. Correct the timestamps before estimating transfer phase. The ADC input aperture is distinct from the READY event. Do not infer its center from DMA or interrupt timing.

Start with a finite DMA capture. Stop free run, wait for READY, drain FIFO, clear sticky flags, select ADC0 first, set round robin mask 3, configure unshifted FIFO with error bit and DREQ threshold 1. Arm 16-bit DMA before START_MANY. The eight-entry FIFO holds about 20.83 µs of arrivals from empty. It carries no channel tags. Reject overflowed records, check conversion errors and DMA counts, and restart in known order. Verify order with different DC levels, then test mux settling against single-channel runs. A conversion error still occupies its slot. A lost entry can invalidate all subsequent parity. Distinguish post-capture overflow from in-record loss conservatively.

## 01B capture window

A USB command launches a software-timed burst independent of PWM phase. A 512-word DMA record spans about 1.33 ms nominally. In paired mode row i holds aggregate indices 2i and 2i+1. In single-channel mode the rate is 384 kS/s. Nominal timestamps relative to sample zero equal the aggregate index divided by 384000 seconds. Carrier ripple can bias the mean even if every capture has low variance.

The main loop polls DMA and ADC readiness without servicing USB. Interrupts are masked from DMA launch through ADC stop and READY, with a 4 ms timeout. The dma_us field measures software start to observed DMA completion at microsecond resolution. It includes polling uncertainty. The first conversion phase and exact aperture remain unknown. Validation, statistics and USB output follow the capture. DMA faults and timeouts retire the channel until reset.

## 01D open-loop timing

After the boot ramp the ADC runs continuously with the same divider and channel order as 01B. A single core polls the FIFO from SRAM with interrupts masked. Each valid ADC0 result goes directly to the PWM compare register without waiting for ADC1. ADC1 only updates the latest raw code for debugger inspection. There is no USB, DMA block delay or phase lock in this mode.

Target ticks equal round(375 × ADC0 / 4096), limited to 132–243 by default. The command fades from the boot duty to the live target over 4096 pairs (nominally 21.33 ms). FIFO faults, conversion errors or a detected 20 µs empty-stream timeout stop acquisition and initiate a ramp to zero. Reset is required to restart. Actual wrap latency, channel order and signal quality require bench verification.

## 01E nominal phase grid

PWM0 has no pin and starts with PWM6 at TOP using the same enable mask. Both run at divider 1. After every record, three single-count retard operations on PWM0 delay its wrap relative to GP28. GP28 keeps running. After 125 steps the relative shift is one full period. Each step represents 20.83 ns nominally. No phase adjustment occurs within a record.

The firmware arms ADC FIFO DMA before enabling a single PWM0 wrap-paced DMA write to ADC DIV. This resets the divider and chains a single START_MANY write selecting ADC0 first with round robin mask 3. A fourth channel reads PWM6 CTR after the 512th sample transfer. The controller stops ADC free run and checks READY, sticky flags, conversion errors and transfer counts. Each valid burst discards eight initial pairs before computing statistics outside the interrupt-masked window.

The CSV reports raw ADC codes, with means and ADC1 population standard deviation in thousandths of a code. For each duty and phase, compare the two independently started records. The nominal shift is offset_ticks = 3 × phase. Inspect (end_tick − offset_ticks) modulo 375 for clustering. The reader reports the number within six ticks of its mode as a diagnostic only. A broad or multimodal distribution warrants investigation. Bus arbitration, divider synchronization, aperture and transfer delays are uncalibrated. The counter read describes DMA completion timing and cannot locate the absolute ADC sampling aperture. 01E does not measure closed-loop latency.

## 01G phase-started open loop

01G uses the 01E pinless counter and two one-shot DMA writes to launch free run. No DMA reads the FIFO. After launch, separate PLLs, bus contention and synchronizers can still affect timing. No per-period resynchronization occurs. An empty FIFO timeout, FIFO error or backlog, conversion error or failed launch ends the run. ADC0 alone sets CC. PWM6 continues during phase selection. GP7 remains high impedance.

The SRAM loop buffers raw pairs and PWM6 counter snapshots. Diagnostic runs start at 8 then 89. Each contains 21.33 ms of fade followed by 85.33 ms of retained data at nominal rates. The live image reuses a circular buffer. USB is initialized only after both diagnostic runs or a fault and is absent from live mode. The provisional live default of 89 places the expected read earlier in the PWM period than 8 if service follows 01E completion timing. This is a hypothesis to check, not a timing guarantee.

`read0` and `read1` immediately follow the corresponding FIFO reads. `written` follows the ADC0 compare write. Each value is modulo 375. The analyzer subtracts three ticks per nominal phase from each mode modulo 375. Compare like events between runs. The commanded shift is 243 ticks. The analyzer also reports circular deviations from each mode. Polling latency and counter-read overhead affect these observations. The difference from read0 to written brackets computation and the write, assuming less than one period. A wrap between stamps leaves the actual latch ambiguous. A full-period slip can be invisible. Neither absolute aperture nor physical input-to-edge delay is measured by these counters. Verify both on the bench.

## 01F passive feedback experiment

The 01D scope reading of −42.07° near 9.97 kHz corresponds to 11.72 µs of phase-equivalent delay. The nominal LC model accounts for 16.08° of lag. The remaining 7.24 µs equivalent includes sampling, hold, edge timing and model error. One point cannot establish group delay or loop margin.

At each ADC0 sample the controller uses the preceding ADC1 code, nominally 2.604 µs older. It adds trunc((ADC0 − ADC1)/8) limited to ±64 codes to ADC0 before PWM rounding and clipping at 150–225 ticks. This preserves the direct input path. Ripple synchronous with the ADC can bias the correction.

After the boot ramp, hold 188 ticks until 256 consecutive pairs have ADC0 in 1536–2560 and preceding ADC1 in 1792–2304. Fade to the corrected target over 4096 pairs. ADC1 outside 1200–2896 at any time, ADC0 outside its window after qualification, or a stream fault stops the ADC and ramps PWM down until reset. In-range wiring errors and a stalled CPU are not covered.

### Model and limits

Run `python3 tools/feedback_model.py`. For the stable underdamped series RLC model, the absolute impulse response is bounded by t exp(−αt)/(LC), with α = R/(2L), using |sin(x)| ≤ |x|. A unit change in normalized duty moves a PWM edge by at most one carrier period T. Bound each pulse difference by T times the largest impulse envelope in its possible age interval. The current period spans ages 0 to T and the kth older period spans (k−1)T to (k+1)T. Sum the maxima with a geometric tail and multiply by 1/8. Sampling and holding prior values cannot increase this peak norm.

With equal nominal drive and ADC scales the unquantized feedback path has an upper bound of 0.3945 nominal and 0.5458 worst over 27 illustrative combinations of 4420/4520/5020 Ω, 8/10/12 mH and 0.8/1/1.2 nF. Added series losses of 0/100/600 Ω are sensitivity cases only. This bound excludes the measured coil self-resonance and cannot qualify the physical loop. Values below unity meet the small-gain sufficient condition in this model for fixed sample schedules, including delay. Quantization adds bounded errors and can cause limit cycles. This is no hardware stability guarantee. Parasitics, ADC settling, reference noise and sampling jitter are unmodeled.

The switched simulation uses the nominal filter, 12-bit samples and integer PWM. It sweeps aperture phase and latch delay at 1 kHz, 9.9719 kHz and 20 kHz, starting near midscale after qualification. It tests sinusoidal tracking and return to DC, excluding startup and fault behavior.

## Latency budget for later stages

One carrier interval T costs 375 cycles. One pair costs 750 cycles including all overhead. A conversion starting at wrap leaves just 87 cycles before the next wrap for FIFO visibility, DMA, interrupt entry, computation and the CC write. A missed latch adds T. For a pair starting at wrap the second result becomes ready after 4.6042 µs. Earliest paired latch under that assumption is 5.2083 µs from ADC0 if the 87-cycle deadline is met. Test ADC0 processing immediately for passthrough instead of waiting for ADC1.

| Transfer unit | Extra wait for first result after READY | Oldest conversion start to block ready | CPU cycles per block |
|---|---:|---:|---:|
| One sample | 0 | 2.000 µs | 375 |
| One pair | 2.604 µs | 4.604 µs | 750 |
| Four pairs | 18.229 µs | 20.229 µs | 3000 |
| 16 pairs | 80.729 µs | 82.729 µs | 12000 |
| 128 pairs | 664.063 µs | 666.063 µs | 96000 |

For N aggregate samples the extra wait is (N−1)T worst and half that on average, excluding bus and software time. Ping-pong processing on block completion has the same fill delay. Queuing one additional output block adds NT. Use large captures only offline. Compare polling, sample IRQ and one-pair DMA IRQ using GP7 and cycle counts. Put hot code and tables in SRAM if XIP misses matter. Compare fixed-point LUT and M33 float costs including interrupt context. Keep USB out of timed windows. Add core 1 only after measuring interference and handoff cost.

At 192 kHz updates a command spans two carrier periods. An ideal zero-order hold contributes 2.604 µs group delay and about −0.16 dB at 20 kHz. A 384 kHz hold halves that delay, but repeating samples gives no improvement. Compare interpolation using measured total delay and spectra, including any lookahead. For a preliminary loop budget add aperture-to-ready, transfer, computation, wrap wait and hold delay. For example, feedback sampled at wrap and latched one period later gives about 5.208 µs including hold, or 37.5° at 20 kHz before filter phase. One missed wrap adds 18.75°. ADC0/1 skew affects the reference comparison and should not be counted again in the ADC1 return path. Edge-aligned modulation has a duty-dependent edge delay, so refine the hold approximation with switched measurements.

For the unloaded network H(s) = 1 / (LCs² + RCs + 1). Nominal f0 = 50.33 kHz, Q = 0.715, phase −33.41° at 20 kHz and attenuation 35.30 dB at the carrier. No stability margin can be claimed yet. With 3.3 V reference a 1 Vpp unity-gain sine needs ±15.15 percentage points, exceeding the available ±14.8 around midpoint. Expect clipping in 01D. Reduce input to at most 0.9768 Vpp nominal or measure at lower gain first.

## Synchronization experiments

ADC CS exposes START_ONCE and START_MANY. There is no documented direct PWM wrap trigger input. PWM wrap DREQ can pace a DMA write to ADC CS for a one-time free-run start. Bus arbitration and synchronization still affect the aperture. Repeated START_ONCE writes require proof that the ADC is ready every time. Timer-paced DMA provides another rate reference without inherent wrap alignment. PIO can timestamp edges or pace DMA via FIFO requests, with no direct ADC start instruction. Prefer sweeping initial PWM counter offset relative to a repeatable acquisition launch. Measure phase over resets and long runs. Avoid moving a live counter during data collection.

At ADC1's rate the carrier aliases to DC. Sidebands can fold into audio. Compare mean error and variance versus phase and duty against a scope reference, including GP7-off runs. Compare single-channel and alternating captures. Record aperture estimate, conversion completion, DMA completion, IRQ entry, CC write, wrap and output edge separately. A software GP7 pulse identifies the instruction interval only. A 20 kHz audio analysis band still needs analog alias evaluation above 96 kHz. Nominal 12-bit codes do not establish ENOB.

## Silicon checks

Record silicon stepping on each board. RP2350-E9 affects A2 Bank 0 inputs at intermediate voltage. adc_gpio_init disables pulls and digital input on GP26/27 even in 01A. Firmware cannot control reset-time pad state. E12 requires clk_sys at least 10% faster than clk_usb during USB use, satisfied by 144/48 MHz in the application. Boot ROM timing is separate. For A2–A4, E5 requires clearing EN on the aborted channel and its chain target before abort. E8 means never rely on zero-count chaining. E27 affects bus priority routing on APB and FASTPERI. Measure contention instead of relying on priority settings. No ADC or PWM specific erratum in the reviewed appendix supplies a phase guarantee.
