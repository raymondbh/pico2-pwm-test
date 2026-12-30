#include "carrier.h"
#include <assert.h>

int main(void) {
    struct capture r = {.end_tick = 374};
    for (unsigned i = 0; i < SAMPLE_COUNT; i += 2) {
        r.samples[i] = 1234;
        r.samples[i+1] = (uint16_t)((i & 2) ? 2049 : 2048);
    }
    for (unsigned i = 0; i < SKIP_PAIRS * 2; ++i) r.samples[i] = 0;
    struct point p = summarize_point(&r);
    assert(p.mean0_milli == 1234000 && p.mean1_milli == 2048500);
    assert(p.low == 2048 && p.high == 2049 && p.sd1_milli == 500 && p.end_tick == 374);
    for (unsigned i = 0; i < SAMPLE_COUNT; ++i) r.samples[i] = 4095;
    p = summarize_point(&r);
    assert(p.mean1_milli == 4095000 && p.sd1_milli == 0);
    for (unsigned i = 1; i < SAMPLE_COUNT; i += 4) r.samples[i] = 0;
    p = summarize_point(&r);
    assert(p.mean1_milli == 2047500 && p.sd1_milli == 2047500);
    return 0;
}
