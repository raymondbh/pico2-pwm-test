#include "carrier.h"
#include "hardware/adc.h"
#include "hardware/clocks.h"
#include "hardware/pwm.h"
#include "pico/time.h"

#if DRIVE_MA == 2
#define OUTPUT_DRIVE GPIO_DRIVE_STRENGTH_2MA
#elif DRIVE_MA == 4
#define OUTPUT_DRIVE GPIO_DRIVE_STRENGTH_4MA
#elif DRIVE_MA == 8
#define OUTPUT_DRIVE GPIO_DRIVE_STRENGTH_8MA
#elif DRIVE_MA == 12
#define OUTPUT_DRIVE GPIO_DRIVE_STRENGTH_12MA
#else
#error Unsupported drive strength
#endif

static uint32_t prepare_slice(uint pin, unsigned level, enum gpio_drive_strength drive) {
    const uint slice = pwm_gpio_to_slice_num(pin);
    pwm_config config = pwm_get_default_config();
    pwm_config_set_phase_correct(&config, false);
    pwm_config_set_clkdiv_int(&config, 1);
    pwm_config_set_wrap(&config, PERIOD - 1);
    pwm_init(slice, &config, false);
    // Both pins are low at TOP. The first enabled tick wraps both counters.
    pwm_set_counter(slice, PERIOD - 1);
    pwm_set_gpio_level(pin, level);
    gpio_disable_pulls(pin);
    gpio_set_drive_strength(pin, drive);
    gpio_set_slew_rate(pin, GPIO_SLEW_RATE_SLOW);
    gpio_set_function(pin, GPIO_FUNC_PWM);
    gpio_set_input_enabled(pin, false);
    return 1u << slice;
}

bool carrier_init(void) {
    adc_gpio_init(INPUT_PIN);
    adc_gpio_init(SENSE_PIN);
    if (!set_sys_clock_khz(SYSTEM_KHZ, false) ||
        clock_get_hz(clk_sys) != SYSTEM_KHZ * 1000u) {
        return false;
    }
    uint32_t mask = prepare_slice(PWM_PIN, 0, OUTPUT_DRIVE);
#if SYNC_OUTPUT
    mask |= prepare_slice(SYNC_PIN, MARKER_TICKS, GPIO_DRIVE_STRENGTH_2MA);
#else
    gpio_set_function(SYNC_PIN, GPIO_FUNC_NULL);
    gpio_disable_pulls(SYNC_PIN);
    gpio_set_input_enabled(SYNC_PIN, false);
#endif
    pwm_set_mask_enabled(mask);
    return true;
}

void carrier_ramp(unsigned ticks) {
    static unsigned current;
    if (ticks > PERIOD * MAX_DUTY / 100 ||
        (ticks && ticks < (PERIOD * MIN_DUTY + 99) / 100)) {
        return;
    }
    // Only used during setup and command transitions. PWM runs autonomously.
    while (current != ticks) {
        current = current < ticks ? current + 1 : current - 1;
        pwm_set_gpio_level(PWM_PIN, current);
        busy_wait_us_32(STEP_US);
    }
}
