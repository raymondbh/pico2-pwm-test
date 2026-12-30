#include "carrier.h"
#include <math.h>

struct point summarize_point(const struct capture *record) {
    uint32_t sum0 = 0, sum1 = 0;
    uint64_t squares = 0;
    struct point result = {.low = 4095, .end_tick = (uint16_t)record->end_tick};
    for (unsigned i = 2 * SKIP_PAIRS; i < SAMPLE_COUNT; i += 2) {
        unsigned v = record->samples[i + 1];
        sum0 += record->samples[i];
        sum1 += v;
        squares += v * v;
        if (v < result.low) result.low = (uint16_t)v;
        if (v > result.high) result.high = (uint16_t)v;
    }
    // Integer centering preserves sub-code variance around a large DC level.
    uint64_t centered = USED_PAIRS * squares - (uint64_t)sum1 * sum1;
    result.sd1_milli = (uint32_t)(sqrtf((float)centered) * (1000.0f / USED_PAIRS) + 0.5f);
    result.mean0_milli = (sum0 * 1000u + USED_PAIRS / 2) / USED_PAIRS;
    result.mean1_milli = (sum1 * 1000u + USED_PAIRS / 2) / USED_PAIRS;
    return result;
}
