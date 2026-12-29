# Timing and feasibility review

## Reference basis

- [RP2350 datasheet](https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf), release 9, 19 November 2026. See clocks, GPIO function table, DMA request selection, §§12.4–12.5 and Appendix D.
- [Pico 2 datasheet](https://datasheets.raspberrypi.com/pico/pico-2-datasheet.pdf), release 5, board pinout and ADC reference circuitry.
- [SDK hardware API](https://www.raspberrypi.com/documentation/pico-sdk/hardware.html) and [SDK 2.3.1](https://github.com/raspberrypi/pico-sdk/releases/tag/2.3.1), specifically hardware_adc, hardware_pwm and pico_runtime_init/runtime_init_clocks.c.

## Clock and data path

Retain the proposed baseline. The board crystal references two PLLs. The SDK normally supplies clk_adc from PLL_USB at 48 MHz. Set clk_sys to 144 MHz from PLL_SYS before PWM or USB startup. The 3:1 ratio avoids fractional timing patterns but separate PLLs and clock-domain crossings leave initial phase and jitter to be measured. SDK frequency reporting describes configured rates. Verify physical rate externally.

GP28 = PWM6 A, GP7 = PWM3 B. Start both counters at TOP with one enable mask. This application owns the PWM block. Divider 1 and edge alignment give 144 MHz / 375 = 384 kHz. Each tick is 6.944 ns or 8.8 mV of ideal mean output. Only 112 steady levels fit the selected bounds, about 6.81 bits of range versus log2(375) = 8.55 for a full period. A constant 50% is impossible. Alternating 187 and 188 adds a 192 kHz component and would confound fixed-duty tests. CC and TOP writes while running take effect at wrap. A duty change first moves the falling edge at CC ticks after that wrap. The LC response follows the physical edges.

For 01B use adc_set_clkdiv(124.0f). Period = 1 + 124 = 125 ADC clocks. Conversion takes 96 clocks (2 µs), leaving 29 clocks (604 ns). Each channel gets 192 kS/s, 5.2083 µs between samples and 9.6 samples per 20 kHz cycle. ADC1 follows ADC0 by 2.6042 µs or 18.75° at 20 kHz. Correct the timestamps before estimating transfer phase. The ADC input aperture is distinct from the READY event. Do not infer its center from DMA or interrupt timing.

Start with a finite DMA capture. Stop free run, wait for READY, drain FIFO, clear sticky flags, select ADC0 first, set round robin mask 3, configure unshifted FIFO with error bit and DREQ threshold 1. Arm 16-bit DMA before START_MANY. The eight-entry FIFO holds about 20.83 µs of arrivals from empty. It carries no channel tags. Reject overflowed records, check conversion errors and DMA counts, and restart in known order. Verify order with different DC levels, then test mux settling against single-channel runs. A conversion error still occupies its slot. A lost entry can invalidate all subsequent parity. Distinguish post-capture overflow from in-record loss conservatively.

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

For the unloaded network H(s) = 1 / (LCs² + RCs + 1). Nominal f0 = 50.33 kHz, Q = 0.703, phase −33.88° at 20 kHz and attenuation 35.30 dB at the carrier. No stability margin can be claimed yet. With 3.3 V reference a 1 Vpp unity-gain sine needs ±15.15 percentage points, exceeding the available ±14.8 around midpoint. Expect clipping in 01D. Reduce input to at most 0.9768 Vpp nominal or measure at lower gain first.

## Synchronization experiments

ADC CS exposes START_ONCE and START_MANY. There is no documented direct PWM wrap trigger input. PWM wrap DREQ can pace a DMA write to ADC CS for a one-time free-run start. Bus arbitration and synchronization still affect the aperture. Repeated START_ONCE writes require proof that the ADC is ready every time. Timer-paced DMA provides another rate reference without inherent wrap alignment. PIO can timestamp edges or pace DMA via FIFO requests, with no direct ADC start instruction. Prefer sweeping initial PWM counter offset relative to a repeatable acquisition launch. Measure phase over resets and long runs. Avoid moving a live counter during data collection.

At ADC1's rate the carrier aliases to DC. Sidebands can fold into audio. Compare mean error and variance versus phase and duty against a scope reference, including GP7-off runs. Compare single-channel and alternating captures. Record aperture estimate, conversion completion, DMA completion, IRQ entry, CC write, wrap and output edge separately. A software GP7 pulse identifies the instruction interval only. A 20 kHz audio analysis band still needs analog alias evaluation above 96 kHz. Nominal 12-bit codes do not establish ENOB.

## Silicon checks

Record silicon stepping on each board. RP2350-E9 affects A2 Bank 0 inputs at intermediate voltage. adc_gpio_init disables pulls and digital input on GP26/27 even in 01A. Firmware cannot control reset-time pad state. E12 requires clk_sys at least 10% faster than clk_usb during USB use, satisfied by 144/48 MHz in the application. Boot ROM timing is separate. For A2–A4, E5 requires clearing EN on the aborted channel and its chain target before abort. E8 means never rely on zero-count chaining. E27 affects bus priority routing on APB and FASTPERI. Measure contention instead of relying on priority settings. No ADC or PWM specific erratum in the reviewed appendix supplies a phase guarantee.
