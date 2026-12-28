#include "carrier.h"
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include <stdio.h>
#include <string.h>

static unsigned duty = BOOT_DUTY;
static bool running = true;

static void command(const char *line) {
    if (!strcmp(line, "stop")) {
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
        puts("help | status | start | stop | duty NN");
        return;
    }
    unsigned ticks = running ? compare_ticks(duty) : 0;
    carrier_ramp(ticks);
    printf("01A %s sys=%lu Hz carrier=%u Hz target=%u%% ticks=%u/%u limits=%u..%u%% drive=%u mA sync=%u\n",
           running ? "running" : "stopped", (unsigned long)clock_get_hz(clk_sys),
           CARRIER_HZ, duty, ticks, PERIOD, MIN_DUTY, MAX_DUTY, DRIVE_MA, SYNC_OUTPUT);
}

int main(void) {
    if (!carrier_init()) {
        for (;;) tight_loop_contents();
    }
    carrier_ramp(compare_ticks(duty));
    stdio_init_all();

    char line[32];
    size_t used = 0;
    bool invalid = false;
    for (;;) {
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
