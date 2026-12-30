#include "carrier.h"
#include <assert.h>

int main(void) {
    struct capture r = {0};
    dump_capture(&r);
    assert(validate_capture(&r, true, false, false) == DMA_ERROR);
    assert(validate_capture(&r, false, true, false) == FIFO_ERROR);
    assert(validate_capture(&r, false, false, true) == ADC_ERROR);
    r.samples[SAMPLE_COUNT - 1] = 0x8000;
    r.state = validate_capture(&r, false, false, false);
    assert(r.state == ADC_ERROR);
    print_summary(&r, 188);
    dump_capture(&r);

    for (unsigned i = 0; i < SAMPLE_COUNT; i++)
        r.samples[i] = (uint16_t)(i % 2 ? 4095 : i);
    r.state = validate_capture(&r, false, false, false);
    assert(r.state == VALID);
    const enum capture_mode modes[] = {ADC_PAIR, ADC0_ONLY, ADC1_ONLY};
    for (unsigned i = 0; i < 3; ++i) {
        r.mode = modes[i];
        print_summary(&r, 188);
        dump_capture(&r);
    }
    return 0;
}
