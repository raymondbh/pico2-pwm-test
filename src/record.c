#include "carrier.h"
#include <stdio.h>

enum capture_state validate_capture(const struct capture *data, bool dma_error,
                                    bool fifo_error, bool adc_error) {
    if (dma_error) return DMA_ERROR;
    if (fifo_error) return FIFO_ERROR;
    if (adc_error) return ADC_ERROR;
    for (unsigned i = 0; i < SAMPLE_COUNT; ++i) {
        // Unshifted 12-bit codes only. Bit 15 flags conversion errors.
        if (data->samples[i] > 4095) return ADC_ERROR;
    }
    return VALID;
}

void print_summary(const struct capture *data, unsigned ticks) {
    if (data->state != VALID) return;
    unsigned stride = data->mode == ADC_PAIR ? 2 : 1;
    printf("capture total=%u nominal_sps=%u dma_us=%lu ticks=%u/%u\n",
           SAMPLE_COUNT, SAMPLE_RATE, (unsigned long)data->elapsed_us,
           ticks, PERIOD);
    for (unsigned offset = 0; offset < stride; ++offset) {
        unsigned min_code = 4095, max_code = 0, sum = 0;
        for (unsigned i = offset; i < SAMPLE_COUNT; i += stride) {
            unsigned code = data->samples[i];
            if (code < min_code) min_code = code;
            if (code > max_code) max_code = code;
            sum += code;
        }
        unsigned n = SAMPLE_COUNT / stride;
        unsigned mean100 = (100 * sum + n / 2) / n;
        printf("adc%u n=%u min=%u max=%u mean=%u.%02u\n",
               data->mode == ADC1_ONLY ? 1u : offset, n, min_code, max_code,
               mean100 / 100, mean100 % 100);
    }
}

void dump_capture(const struct capture *data) {
    if (data->state != VALID) {
        puts("error: no valid capture");
        return;
    }
    if (data->mode == ADC_PAIR) {
        puts("pair,adc0,adc1");
        for (unsigned i = 0; i < SAMPLE_COUNT; i += 2)
            printf("%u,%u,%u\n", i / 2, data->samples[i], data->samples[i+1]);
    } else {
        puts(data->mode == ADC1_ONLY ? "sample,adc1" : "sample,adc0");
        for (unsigned i = 0; i < SAMPLE_COUNT; ++i)
            printf("%u,%u\n", i, data->samples[i]);
    }
    puts("end");
}
