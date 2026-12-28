#pragma once

#include <stdbool.h>
#include <stdint.h>

enum {
    PWM_PIN = 16, SYNC_PIN = 7, INPUT_PIN = 26, SENSE_PIN = 27,
    SYSTEM_KHZ = 144000, CARRIER_HZ = 384000, PERIOD = 375,
    MARKER_TICKS = 36, STEP_US = 100
};

_Static_assert(SYSTEM_KHZ * 1000 == PERIOD * CARRIER_HZ, "Inexact PWM frequency");
_Static_assert(35 <= MIN_DUTY && MIN_DUTY <= BOOT_DUTY &&
               BOOT_DUTY <= MAX_DUTY && MAX_DUTY <= 65, "Unsafe duty bounds");
_Static_assert((MIN_DUTY * PERIOD + 99) / 100 <= MAX_DUTY * PERIOD / 100,
               "No representable duty inside bounds");

// Round ties upward, then clamp inward to respect both physical limits.
static inline unsigned compare_ticks(unsigned percent) {
    const unsigned low = (PERIOD * MIN_DUTY + 99) / 100;
    const unsigned high = PERIOD * MAX_DUTY / 100;
    unsigned ticks = (PERIOD * percent + 50) / 100;
    return ticks < low ? low : ticks > high ? high : ticks;
}

bool carrier_init(void);
void carrier_ramp(unsigned ticks);
