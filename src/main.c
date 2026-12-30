#include "carrier.h"
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include <stdio.h>
#include <string.h>

static unsigned duty = BOOT_DUTY;
static bool running = true;
static bool adc_available;
static struct capture record;

static void report_capture(void) {
    if (record.state == DMA_ERROR || record.state == TIMEOUT) {
        adc_available = false;
        puts(record.state == TIMEOUT ? "error: capture timeout, reset required"
                                     : "error: DMA failure, reset required");
        return;
    }
    if (record.state != VALID) {
        puts(record.state == FIFO_ERROR ? "error: FIFO fault, capture discarded"
                                       : "error: ADC fault, capture discarded");
        return;
    }
    print_summary(&record, running ? compare_ticks(duty) : 0);
}

static void command(const char *line) {
    if (!strcmp(line, "capture") || !strcmp(line, "capture 0") || !strcmp(line, "capture 1")) {
        if (!adc_available) {
            puts("error: ADC unavailable");
            return;
        }
        capture_start(&record, !line[7] ? ADC_PAIR : line[8] == '0' ? ADC0_ONLY : ADC1_ONLY);
        return;
    } else if (!strcmp(line, "dump")) {
        dump_capture(&record);
        return;
    } else if (!strcmp(line, "stop")) {
        running = false;
    } else if (!strcmp(line, "start")) {
        running = true;
    } else if (!strncmp(line, "duty ", 5) && strlen(line) == 7 &&
               line[5] >= '0' && line[5] <= '9' && line[6] >= '0' && line[6] <= '9') {
        unsigned value = 10 * (line[5] - '0') + (line[6] - '0');
        if (value < MIN_DUTY || value > MAX_DUTY) {
            puts("error: duty outside limits");
            return;
        }
        duty = value;
    } else if (strcmp(line, "status")) {
        puts("help | status | start | stop | duty NN | capture [0|1] | dump");
        return;
    }
    unsigned ticks = running ? compare_ticks(duty) : 0;
    carrier_ramp(ticks);
    printf("01B %s sys=%lu Hz carrier=%u Hz target=%u%% ticks=%u/%u limits=%u..%u%% drive=%u mA sync=0 adc=%s\n",
           running ? "running" : "stopped", (unsigned long)clock_get_hz(clk_sys),
           CARRIER_HZ, duty, ticks, PERIOD, MIN_DUTY, MAX_DUTY, DRIVE_MA,
           adc_available ? "ready" : "unavailable");
}

int main(void) {
    if (!carrier_init()) {
        for (;;) tight_loop_contents();
    }
    carrier_ramp(compare_ticks(duty));
    adc_available = acquisition_init();
    stdio_init_all();

    char line[32];
    size_t used = 0;
    bool invalid = false;
    for (;;) {
        if (record.state == SAMPLING || record.state == FINISHING) {
            capture_poll(&record);
            if (record.state != SAMPLING && record.state != FINISHING) report_capture();
            continue;
        }
        int c = getchar_timeout_us(10000);
        if (c < 0) continue;
        if (c == '\r' || c == '\n') {
            line[used] = 0;
            if (invalid) puts("error: invalid line");
            else if (used) command(line);
            used = 0;
            invalid = false;
        } else if (c < 32 || c > 126 || used == sizeof(line) - 1) {
            invalid = true;
        } else {
            line[used++] = (char)c;
        }
    }
}
