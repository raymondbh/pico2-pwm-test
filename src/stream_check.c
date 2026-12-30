#include "carrier.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>

static struct stream_pair data[2][STREAM_PAIRS];
static const unsigned phases[] = {PHASE_A, PHASE_B};

static void dump(void) {
    puts("phase,pair,adc0,adc1,ticks,read0,written,read1");
    for (unsigned run = 0; run < 2; ++run) {
        for (unsigned i = 0; i < STREAM_PAIRS; ++i) {
            const struct stream_pair *s = &data[run][i];
            printf("%u,%u,%u,%u,%u,%u,%u,%u\n", phases[run], i, s->adc0,
                   s->adc1, s->ticks, s->read0, s->written, s->read1);
        }
    }
    puts("end");
}

int main(void) {
    if (!carrier_init()) for (;;) tight_loop_contents();
    enum stream_result result = STREAM_SETUP;
    unsigned run = 0;
    carrier_ramp(compare_ticks(BOOT_DUTY));
    for (; run < 2; ++run) {
        result = phase_stream(phases[run], data[run]);
        if (result != STREAM_OK) break;
        carrier_ramp(compare_ticks(BOOT_DUTY));
    }
    if (result != STREAM_OK) carrier_ramp(0);
    stdio_init_all();
    char line[16];
    unsigned used = 0;
    for (;;) {
        int ch = getchar_timeout_us(10000);
        if (ch < 0) continue;
        if (ch != '\r' && ch != '\n') {
            if (used < sizeof(line)-1) line[used++] = (char)ch;
            continue;
        }
        if (!used) continue;
        line[used] = 0;
        used = 0;
        if (result != STREAM_OK)
            printf("01G fault=%u phase=%u reset required\n", (unsigned)result, phases[run]);
        else if (!strcmp(line, "dump")) dump();
        else puts("01G ready rows=32768 feedback=0");
    }
}
