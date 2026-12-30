#pragma once

#include <stdbool.h>
#include <stdint.h>

enum {
    PWM_PIN = 28, SYNC_PIN = 7, INPUT_PIN = 26, SENSE_PIN = 27,
    SYSTEM_KHZ = 144000, CARRIER_HZ = 384000, PERIOD = 375,
    STEP_US = 100, ADC_HZ = 48000000, ADC_DIVIDER = 124,
    SAMPLE_RATE = ADC_HZ / (ADC_DIVIDER + 1),
    SAMPLE_COUNT = 512, CAPTURE_TIMEOUT_US = 4000,
    FADE_PAIRS = 4096, STREAM_TIMEOUT_US = 20
};

_Static_assert(ADC_HZ == CARRIER_HZ * (ADC_DIVIDER + 1), "ADC rate mismatch");
_Static_assert(SAMPLE_COUNT % 2 == 0 && SAMPLE_COUNT > 0, "Need complete pairs");
_Static_assert(SYSTEM_KHZ * 1000 == PERIOD * CARRIER_HZ, "Inexact PWM frequency");
_Static_assert(35 <= MIN_DUTY && MIN_DUTY <= BOOT_DUTY &&
               BOOT_DUTY <= MAX_DUTY && MAX_DUTY <= 65, "Unsafe duty bounds");
_Static_assert((MIN_DUTY * PERIOD + 99) / 100 <= MAX_DUTY * PERIOD / 100,
               "No representable duty inside bounds");

// Round ties upward, then clamp inward to respect both physical limits.
static inline unsigned clamp_ticks(unsigned ticks) {
    const unsigned low = (PERIOD * MIN_DUTY + 99) / 100;
    const unsigned high = PERIOD * MAX_DUTY / 100;
    return ticks < low ? low : ticks > high ? high : ticks;
}

static inline unsigned compare_ticks(unsigned percent) {
    return clamp_ticks((PERIOD * percent + 50) / 100);
}

// Valid 12-bit ADC0 codes only. Keep all 375 duty steps before limiting.
static inline unsigned input_ticks(unsigned code, unsigned fade) {
    unsigned target = clamp_ticks((code * PERIOD + 2048u) >> 12);
    if (fade >= FADE_PAIRS) return target;
    return (compare_ticks(BOOT_DUTY) * (FADE_PAIRS - fade) +
            target * fade + FADE_PAIRS / 2) / FADE_PAIRS;
}

bool carrier_init(void);
#if defined(PHASE_SWEEP) || defined(PHASE_STREAM)
enum {
    PHASE_SLICE = 0, PHASE_COUNT = ADC_DIVIDER + 1, PHASE_STEP = PERIOD / PHASE_COUNT
};
_Static_assert(PHASE_STEP * PHASE_COUNT == PERIOD, "Invalid phase grid");
#endif
#ifdef PHASE_STREAM
#ifdef FEEDBACK_TEST
#error 01G is open loop only
#endif
enum { STREAM_PAIRS = 16384, PHASE_A = 8, PHASE_B = 89 };
struct stream_pair {
    uint16_t adc0, adc1, ticks, read0, written, read1;
};
enum stream_result { STREAM_OK, STREAM_SETUP, STREAM_DMA, STREAM_FIFO, STREAM_ADC, STREAM_TIMEOUT };
enum stream_result phase_stream(unsigned phase, struct stream_pair *buffer);
#endif
#ifdef PHASE_SWEEP
enum {
    SWEEP_PASSES = 2, SKIP_PAIRS = 8, USED_PAIRS = SAMPLE_COUNT / 2 - SKIP_PAIRS,
    SETTLE_US = 2000, DUTY_COUNT = MAX_DUTY - MIN_DUTY + 1
};
_Static_assert(PHASE_STEP * PHASE_COUNT == PERIOD && USED_PAIRS > 0, "Invalid sweep");
struct point {
    uint32_t mean0_milli, mean1_milli, sd1_milli;
    uint16_t low, high, end_tick;
};
void next_phase(void);
#endif
#ifdef FEEDBACK_TEST
_Static_assert(BOOT_DUTY == 50, "01F starts at midscale");
enum { QUALIFY_PAIRS = 256, MAX_CORRECTION = 64 };
struct feedback {
    unsigned qualified;
    unsigned fade;
    unsigned sense;
};

// At ADC0 use the previous ADC1, one conversion earlier. Zero requests shutdown.
static inline unsigned feedback_ticks(struct feedback *loop, unsigned ref) {
    if (loop->qualified < QUALIFY_PAIRS) {
        if (ref < 1536 || ref > 2560 || loop->sense < 1792 || loop->sense > 2304)
            loop->qualified = 0;
        else
            ++loop->qualified;
        return compare_ticks(50);
    }
    if (ref < 1536 || ref > 2560) return 0;
    int correction = ((int)ref - (int)loop->sense) / 8;
    if (correction > MAX_CORRECTION) correction = MAX_CORRECTION;
    if (correction < -MAX_CORRECTION) correction = -MAX_CORRECTION;
    unsigned ticks = input_ticks((unsigned)((int)ref + correction), loop->fade);
    if (loop->fade < FADE_PAIRS) ++loop->fade;
    return ticks < 150 ? 150 : ticks > 225 ? 225 : ticks;
}

static inline bool feedback_sample(struct feedback *loop, unsigned code) {
    loop->sense = code;
    return code >= 1200 && code <= 2896;
}
#endif
void carrier_ramp(unsigned ticks);
void carrier_passthrough(void);

enum capture_mode { ADC0_ONLY, ADC1_ONLY, ADC_PAIR };
enum capture_state { EMPTY, SAMPLING, FINISHING, VALID, FIFO_ERROR, ADC_ERROR, DMA_ERROR, TIMEOUT };
struct capture {
    uint16_t samples[SAMPLE_COUNT];
    enum capture_mode mode;
    enum capture_state state;
    uint32_t elapsed_us;
#ifdef PHASE_SWEEP
    volatile uint32_t end_tick;
#endif
};
#ifdef PHASE_SWEEP
struct point summarize_point(const struct capture *record);
#endif

bool acquisition_init(void);
void capture_start(struct capture *record, enum capture_mode mode);
void capture_poll(struct capture *record);
enum capture_state validate_capture(const struct capture *data, bool dma_error,
                                    bool fifo_error, bool adc_error);
void print_summary(const struct capture *data, unsigned ticks);
void dump_capture(const struct capture *data);
