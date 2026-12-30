#include "carrier.h"
#include "hardware/adc.h"
#include "hardware/clocks.h"
#include "hardware/pwm.h"
#ifndef PASSTHROUGH
#include "hardware/dma.h"
#endif
#include "hardware/sync.h"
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
    // The first enabled tick wraps the counter.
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
    gpio_set_function(SYNC_PIN, GPIO_FUNC_NULL);
    gpio_disable_pulls(SYNC_PIN);
    gpio_set_input_enabled(SYNC_PIN, false);
    pwm_set_mask_enabled(mask);
    return true;
}

static unsigned current;

void carrier_ramp(unsigned ticks) {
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

#ifdef PASSTHROUGH
#ifndef FEEDBACK_TEST
// Inspect with a debugger. No ADC1 value enters the PWM calculation.
static volatile uint16_t latest_adc1;
#endif

static void __no_inline_not_in_flash_func(stream_samples)(void) {
#ifdef FEEDBACK_TEST
    struct feedback loop = {0};
#else
    unsigned fade = 0;
#endif
    bool sense = false;
    uint32_t last = time_us_32();
    adc_run(true);
    for (;;) {
        uint32_t fcs = adc_hw->fcs;
        if (fcs & (ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS)) break;
        if (fcs & ADC_FCS_EMPTY_BITS) {
            if (time_us_32() - last >= STREAM_TIMEOUT_US) break;
            continue;
        }
        uint16_t code = adc_fifo_get();
        // The FIFO carries no channel tags. Never guess parity after a loss.
        if (code > 4095 || (adc_hw->fcs & ADC_FCS_OVER_BITS)) break;
        if (!sense) {
#ifdef FEEDBACK_TEST
            unsigned next = feedback_ticks(&loop, code);
            if (!next) break;
            current = next;
#else
            current = input_ticks(code, fade);
            if (fade < FADE_PAIRS) ++fade;
#endif
            pwm_set_gpio_level(PWM_PIN, current);
        } else {
#ifdef FEEDBACK_TEST
            if (!feedback_sample(&loop, code)) break;
#else
            latest_adc1 = code;
#endif
        }
        sense = !sense;
        last = time_us_32();
    }
    adc_run(false);
}

void carrier_passthrough(void) {
    if (clock_get_hz(clk_adc) != ADC_HZ) return;
    adc_init();
    adc_run(false);
    adc_fifo_drain();
    adc_select_input(0);
    adc_set_round_robin(3);
    adc_set_clkdiv(ADC_DIVIDER);
    adc_fifo_setup(true, false, 1, true, false);
    adc_hw->fcs |= ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS;
    adc_hw->cs |= ADC_CS_ERR_STICKY_BITS;
    uint32_t irqs = save_and_disable_interrupts();
    stream_samples();
    restore_interrupts(irqs);
}
#else
static uint dma_channel;
static uint32_t saved_irqs, started_us;

bool acquisition_init(void) {
    if (clock_get_hz(clk_adc) != ADC_HZ) return false;
    int channel = dma_claim_unused_channel(false);
    if (channel < 0) return false;
    dma_channel = (uint)channel;
    adc_init();
    adc_run(false);
    adc_fifo_setup(true, true, 1, true, false);
    return true;
}

// The caller owns one static record and polls exclusively until completion.
void capture_start(struct capture *record, enum capture_mode mode) {
    adc_run(false);
    adc_fifo_drain();
    adc_hw->fcs |= ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS;
    adc_hw->cs |= ADC_CS_ERR_STICKY_BITS;
    adc_set_round_robin(0);
    adc_select_input(mode == ADC1_ONLY ? 1 : 0);
    adc_set_round_robin(mode == ADC_PAIR ? 3 : 0);
    adc_set_clkdiv(ADC_DIVIDER);

    dma_channel_config config = dma_channel_get_default_config(dma_channel);
    channel_config_set_transfer_data_size(&config, DMA_SIZE_16);
    channel_config_set_read_increment(&config, false);
    channel_config_set_write_increment(&config, true);
    channel_config_set_dreq(&config, DREQ_ADC);
    dma_channel_configure(dma_channel, &config, record->samples, &adc_hw->fifo,
                          SAMPLE_COUNT, false);
    record->mode = mode;
    record->state = SAMPLING;
    // Keep USB background interrupts out of this short, bounded window.
    saved_irqs = save_and_disable_interrupts();
    dma_channel_start(dma_channel);
    started_us = time_us_32();
    adc_run(true);
}

void capture_poll(struct capture *record) {
    dma_channel_hw_t *dma = dma_channel_hw_addr(dma_channel);
    uint32_t elapsed = time_us_32() - started_us;
    if (elapsed >= CAPTURE_TIMEOUT_US || (dma->ctrl_trig & DMA_CH0_CTRL_TRIG_AHB_ERROR_BITS)) {
        adc_run(false);
        // RP2350-E5. No chain target other than this channel. Retire the
        // channel and buffer until reset, even if an abort is still pending.
        hw_clear_bits(&dma->al1_ctrl, DMA_CH0_CTRL_TRIG_EN_BITS);
        dma_hw->abort = 1u << dma_channel;
        record->state = elapsed >= CAPTURE_TIMEOUT_US ? TIMEOUT : DMA_ERROR;
        restore_interrupts(saved_irqs);
        return;
    }
    if (record->state == SAMPLING) {
        if (dma_channel_is_busy(dma_channel)) return;
        adc_run(false);
        record->elapsed_us = elapsed;
        record->state = FINISHING;
    }
    if (!(adc_hw->cs & ADC_CS_READY_BITS)) return;
    __dmb();
    uint32_t fcs = adc_hw->fcs;
    uint32_t cs = adc_hw->cs;
    restore_interrupts(saved_irqs);

    // Reject ambiguous overflow even if it could have occurred after DMA.
    record->state = validate_capture(record,
        dma->transfer_count || (dma->ctrl_trig & DMA_CH0_CTRL_TRIG_AHB_ERROR_BITS),
        (fcs & (ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS)) != 0,
        (cs & ADC_CS_ERR_STICKY_BITS) != 0);
}
#endif
