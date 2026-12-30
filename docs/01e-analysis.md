# 01E | Open-loop phase sweep, 2026-12-30

**Keep feedback on hold.** The ADC1 reading repeats closely at a given setting, but changing the nominal launch phase changes the reading by hundreds of codes. Two broad regions are worth testing. Neither establishes the capacitor's DC voltage or a safe timing point for streaming feedback.

![Residuals at three commands, worst residual, noise and repeat change across duty](01e-profiles.svg)

The first panel uses duty commands. In the other panels each point takes the worst value across all 31 commands, which can come from different duties. The two residual envelopes almost coincide. Shading marks proposed test windows.

## What the file supports

Run `python tools/analyze_01e.py` from the project root with Python 3.12. The script reads the original CSV, prints the checks and statistics, and regenerates both SVGs without dependencies or hardware access. The input is untracked. Compare the printed digest with the [handover](handover.md) before using these conclusions.

The archived SHA-256 matches. All 7,750 records pass header, ordering, rounded and bounded tick count, phase, offset, sample count, end range, ADC range and SD bound checks. Each of two ascending passes contains 31 commands × 125 settings × 248 retained pairs, giving 1,922,000 pairs summarized in total. The first eight pairs of each block were discarded. Only summary statistics survive. FIFO flags, raw order, individual samples and the flashed image cannot be independently audited from this export.

All voltage-like quantities below use ADC codes. Fields in thousandths were divided by 1,000. Each profile is one pass at one duty. Its baseline is the equal-weight mean of all 125 ADC1 means. The **residual** is each record mean minus that baseline. It measures phase dependence, including any real ripple, pickup and drift during the scan. Absolute measurement error requires an independent reference. The baseline itself can be biased by uneven sampling of narrow features.

![Two-pass maps of ADC1 residual and SD, ADC0 mean, end timing and paired ADC1 differences](01e-maps.svg)

Rows are ordered by realized duty, with equal space per command. Blue denotes negative values, orange positive. Saturation preserves detail in the quiet regions. The circled timing exception remains in all calculations.

## Phase and edge structure

At nominal clocks, 375 system ticks span 2.60417 µs. Each index adds three ticks or 20.833 ns of launch offset. Index 124 borders index 0. ADC0 and ADC1 nominally sample one carrier period apart. Their observations are sequential. DMA completion and the actual ADC aperture are different events.

| Command | Ticks | Realized | Mean P1 | Mean P2 | Span P1 | Span P2 | Min / max index, both |
|---|---:|---:|---:|---:|---:|---:|---|
| 35% | 132 | 35.200% | 1447.739 | 1447.719 | 387.746 | 387.815 | 24 / 105 |
| 50% | 188 | 50.133% | 2063.975 | 2063.995 | 345.778 | 345.807 | 43 / 105 |
| 65% | 243 | 64.800% | 2667.167 | 2667.230 | 388.795 | 388.867 | 61 / 105 |

Across all 62 profiles the ADC1 span ranges from 324.233 to 390.060. Both channels peak at 105 every time. The ADC1 trough follows the pulse width. Taking the forward distance from peak to trough, `3 × ((min_index − 105) mod 125) − ticks` gives −1 tick 14 times, zero 20 times and +1 tick 28 times. This is consistent with responses to opposite switching edges. A common unknown delay cancels from this distance. It cannot locate the aperture relative to GP28.

The trough depth depends strongly on where the PWM edge falls between the three-tick grid points.

| PWM ticks mod 3 | Profiles | Depth below phase mean | Median depth |
|---:|---:|---:|---:|
| 0 | 20 | 190.42–198.75 | 194.63 |
| 1 | 14 | 130.21–136.57 | 134.07 |
| 2 | 28 | 148.85–154.72 | 150.63 |

This separation suggests the grid under-samples a narrow feature. A smaller span at 50% cannot by itself establish lower physical ripple. At an assumed 3.3 V reference, the 50% pass 1 span converts to 279 mV peak to peak. The earlier 66 mV scope result used a different setup and estimator. Neither the conversion nor their difference measures ADC error.

The operator confirmed JP1 closed, ADC1 sensing the filter capacitor, ADC0 connected to ground and the oscilloscope connected to the filter output. Ground path resistance, reference voltage, probe loading and capture history remain unconfirmed.

Grounded ADC0 means have median 3.335 and reach 18.891–20.274 at index 105. In 96 records the mean is zero, so negative disturbances could be hidden at the lower rail. The shared peak motivates checking common reference or ground disturbance, switching pickup and channel settling. The file cannot distinguish these mechanisms.

## Noise and repeatability

| Quantity | Median | 95th percentile | Maximum |
|---|---:|---:|---:|
| ADC1 population SD within 248 samples | 0.731 | 0.883 | 2.039 |
| ADC1 raw max minus min within a record | 5 | 6 | 12 |
| SD of 125 phase means per profile | 35.738 | 37.269 | 37.318 |
| Absolute paired mean change, 3,875 pairs of records | 0.045 | 0.137 | 0.689 |

Percentiles use linear interpolation over ranks 0 through N−1. The median phase SD is about 49 times the median within-record SD. A phase-locked disturbance can repeat in every conversion while contributing little to within-record SD. The largest SD occurs at 63%, index 79, pass 1. At that same point pass 2 gives 1.946. ADC1 recorded extrema stay within 1254–2861. No ADC1 rail clipping is evident.

Mean signed change (P2 − P1) is +0.0048. Per-duty baseline changes range from −0.0585 to +0.0626. For scale, independent samples with SD 0.731 would give a difference SD of about 0.066 for two 248-sample means. Independence is unverified. The two ordered passes share a run and cannot establish reset repeatability, drift over time, noise spectra, THD or aperture jitter.

Completion phase `(end_tick − offset_ticks) mod 375` is 342 in 7,749 records. At 43%, index 0, pass 1 it is 345. ADC1 changes from 1793.734 to 1794.423 at that point, the largest paired change. The next largest is 0.407 at 63%, index 80. The coincidence warrants investigation. A three-tick change in completion does not prove the aperture moved by three ticks.

## Choosing a test window

Use circular distance. For each candidate center take all nine settings within ±4 steps, covering 166.7 ns between endpoints. This width is a sensitivity test, not a measured jitter allowance. In pass 1 require every setting at every duty to be at least ten steps from both observed extrema, have SD ≤1.3 and differ by ≤2 codes from either adjacent phase, including neighbors just outside the window. These exploratory thresholds screen steep and noisy regions. Minimize the largest absolute residual separately on the positive and negative sides. Check the same windows on pass 2 and compare the paired changes. Both passes were available during exploration, so this is an internal check only.

| Indices | Pass | Signed residual range | Max adjacent step | Max SD | Max absolute paired change |
|---|---:|---:|---:|---:|---:|
| 4–12 | 1 | +10.89 to +32.16 | 1.548 | 1.065 | 0.189 |
| 4–12 | 2 | +10.95 to +32.06 | 1.597 | 0.978 | 0.189 |
| 85–93 | 1 | −32.03 to −12.23 | 1.718 | 1.264 | 0.254 |
| 85–93 | 2 | −32.03 to −12.17 | 1.771 | 1.267 | 0.254 |

Both windows keep a minimum 12-step separation from the extrema. **Test index 8 first** for lower worst scatter, neighboring change and paired change. Index 89 has slightly better worst absolute residual over nine settings and gives an opposite-sign comparison. Their nominal offsets from index zero are 166.7 ns and 1854.2 ns. Neither is a delay from a calibrated edge. With ±2 steps the positive window wins on pass 1 residual by only 0.095 code. With no guard or width requirement, index 109 wins at 20.70 codes, but its ±4 window reaches 197.77. The broad-window result is much less sensitive to small phase shifts.

Removing the lowest and highest 12 means per profile changes the baseline by −0.993 to +0.569 code. Both broad windows then stay within 32.76 codes. The median instead differs from the mean by −14.00 to +14.21 as the relative durations of the two plateaus change. A median does not estimate the time average of this waveform reliably.

Against the idealized `4096 × ticks / 375`, profile means are +5.93 to +13.27 codes high. This assumes identical GPIO swing and ADC reference, zero offset and no loading. A 32-code residual alone is about 25.8 mV at nominal 3.3 V. In the existing one-eighth proportional calculation it could shift the pre-quantization correction by roughly four ADC codes, compared with 10.92 codes per PWM tick. A threshold crossing can still change the output by a tick. This is a scale comparison only. No correction table or controller setting follows from it.

## Before enabling feedback

1. Confirm the capture conditions and independently measure reference, GP28 levels, capacitor DC mean and DC-coupled envelope at low, middle and high duty. Follow [bench precautions](bench.md) for JP1 and transitions. Compare the two windows against those DC means.
2. Separate pickup from filter response with a grounded ADC1 control isolated by open JP1 and a known midscale ADC0 source. Verify channel order, then compare across resets. Calibrate the aperture against a known waveform and verify that the nominal phase grid is realized.
3. Verify phase placement in the streaming path. The DMA launch used here does not establish the free-running phase in 01D or 01F. Measure ADC1-to-effective-PWM delay including wrap latching. Compare immediate processing with waiting for ADC0.
4. Update the sampled return model using open-loop frequency data and inductor parasitics. Check stability margins, limits, transitions and fault shutdown before discussing 01F qualification. The sweep contains no closed-loop stability evidence.
