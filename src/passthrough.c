#include "carrier.h"
#include "pico/stdlib.h"

int main(void) {
    if (carrier_init()) {
        carrier_ramp(compare_ticks(BOOT_DUTY));
        carrier_passthrough();
        // A stream fault requires a reset before another attempt.
        carrier_ramp(0);
    }
    for (;;) tight_loop_contents();
}
