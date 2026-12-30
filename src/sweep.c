#include "carrier.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>

static struct capture record;
static struct point grid[SWEEP_PASSES][DUTY_COUNT][PHASE_COUNT];
static unsigned pass, duty, phase;
static bool ready;

static void status(void) {
    if (ready) {
        printf("01E ready rows=%u pairs=%u sync=0 feedback=0\n",
               SWEEP_PASSES * DUTY_COUNT * PHASE_COUNT, USED_PAIRS);
    } else {
        printf("01E fault=%u pass=%u duty=%u phase=%u reset required\n",
               (unsigned)record.state, pass + 1, duty, phase);
    }
}

static bool sweep(void) {
    ready = false;
    for (pass = 0; pass < SWEEP_PASSES; ++pass) {
        for (duty = MIN_DUTY; duty <= MAX_DUTY; ++duty) {
            carrier_ramp(compare_ticks(duty));
            sleep_us(SETTLE_US);
            for (phase = 0; phase < PHASE_COUNT; ++phase) {
                capture_start(&record, ADC_PAIR);
                while (record.state == SAMPLING || record.state == FINISHING)
                    capture_poll(&record);
                if (record.state != VALID) return false;
                grid[pass][duty - MIN_DUTY][phase] = summarize_point(&record);
                next_phase();
            }
        }
    }
    carrier_ramp(compare_ticks(BOOT_DUTY));
    ready = true;
    return true;
}

static void dump(void) {
    puts("pass,duty_pct,ticks,phase,offset_ticks,end_tick,n,adc0_mean_milli,adc1_mean_milli,adc1_sd_milli,adc1_min,adc1_max");
    for (unsigned p = 0; p < SWEEP_PASSES; ++p) {
        for (unsigned d = MIN_DUTY; d <= MAX_DUTY; ++d) {
            for (unsigned i = 0; i < PHASE_COUNT; ++i) {
                const struct point *v = &grid[p][d - MIN_DUTY][i];
                printf("%u,%u,%u,%u,%u,%u,%u,%lu,%lu,%lu,%u,%u\n",
                       p + 1, d, compare_ticks(d), i, i * PHASE_STEP, v->end_tick,
                       USED_PAIRS, (unsigned long)v->mean0_milli,
                       (unsigned long)v->mean1_milli, (unsigned long)v->sd1_milli,
                       v->low, v->high);
            }
        }
    }
    puts("end");
}

int main(void) {
    if (!carrier_init()) for (;;) tight_loop_contents();
    carrier_ramp(compare_ticks(BOOT_DUTY));
    if (!acquisition_init() || !sweep()) carrier_ramp(0);
    // Enumerate after the autonomous sweep. USB never competes with first capture.
    stdio_init_all();
    char line[16];
    unsigned used = 0;
    bool invalid = false;
    for (;;) {
        int ch = getchar_timeout_us(10000);
        if (ch < 0) continue;
        if (ch == '\r' || ch == '\n') {
            line[used] = 0;
            if (invalid) puts("error: invalid line");
            else if (!used) continue;
            else if (!strcmp(line, "status") || !ready) status();
            else if (!strcmp(line, "dump")) dump();
            else if (!strcmp(line, "sweep")) {
                if (!sweep()) carrier_ramp(0);
                status();
            } else puts("status | dump | sweep");
            used = 0;
            invalid = false;
        } else if (ch < 32 || ch > 126 || used == sizeof(line) - 1) {
            invalid = true;
        } else {
            line[used++] = (char)ch;
        }
    }
}
