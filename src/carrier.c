#include "carrier.h"
#include "hardware/adc.h"
#include "hardware/clocks.h"
#include "hardware/pwm.h"
#if !defined(PASSTHROUGH) || defined(PHASE_STREAM)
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
#if defined(PHASE_SWEEP) || defined(PHASE_STREAM)
    // A pinless slice shares the carrier epoch. Only this slice changes phase.
    if (mask & (1u << PHASE_SLICE)) return false;
    pwm_config phase = pwm_get_default_config();
    pwm_config_set_wrap(&phase, PERIOD - 1);
    pwm_init(PHASE_SLICE, &phase, false);
    pwm_set_counter(PHASE_SLICE, PERIOD - 1);
    mask |= 1u << PHASE_SLICE;
#endif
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

#if defined(PHASE_SWEEP) || defined(PHASE_STREAM)
static uint divider_dma, start_dma;
static uint32_t divider_word, start_word;

static void prepare_launch(void) {
    // Reset the ADC divider on a reference wrap and chain one START_MANY write.
    // Both sources reside in SRAM. No software launch delay in the phase step.
    divider_word = ADC_DIVIDER << ADC_DIV_INT_LSB;
    start_word = ADC_CS_EN_BITS | (3u << ADC_CS_RROBIN_LSB) | ADC_CS_START_MANY_BITS;
    dma_channel_config start = dma_channel_get_default_config(start_dma);
    channel_config_set_read_increment(&start, false);
    dma_channel_configure(start_dma, &start, &adc_hw->cs, &start_word, 1, false);
    dma_channel_config div = dma_channel_get_default_config(divider_dma);
    channel_config_set_read_increment(&div, false);
    channel_config_set_dreq(&div, pwm_get_dreq(PHASE_SLICE));
    channel_config_set_chain_to(&div, start_dma);
    dma_channel_configure(divider_dma, &div, &adc_hw->div, &divider_word, 1, false);
}
#endif

#ifdef PHASE_STREAM
// Keep GCC from specializing the hot path differently for the two images.
#if defined(__GNUC__) && !defined(__clang__)
__attribute__((noipa))
#endif
static enum stream_result __no_inline_not_in_flash_func(phase_loop)(
        volatile struct stream_pair *buffer, bool finite) {
    const uint slice = pwm_gpio_to_slice_num(PWM_PIN);
    unsigned fade = 0, index = 0;
    uint32_t last = time_us_32();
    dma_debug_hw->ch[divider_dma].dbg_ctdreq = 0;
    dma_channel_start(divider_dma);
    for (;;) {
        for (unsigned sense = 0; sense < 2; ++sense) {
            while (adc_hw->fcs & ADC_FCS_EMPTY_BITS) {
                if (time_us_32() - last >= STREAM_TIMEOUT_US) return STREAM_TIMEOUT;
            }
            uint16_t code = adc_fifo_get();
            uint16_t tick = pwm_get_counter(slice);
            if (adc_hw->fcs & (ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS | ADC_FCS_LEVEL_BITS))
                return STREAM_FIFO;
            if (code > 4095 || (adc_hw->cs & ADC_CS_ERR_STICKY_BITS)) return STREAM_ADC;
            if (!sense) {
                current = input_ticks(code, fade);
                pwm_set_gpio_level(PWM_PIN, current);
                uint16_t written = pwm_get_counter(slice);
                buffer[index].read0 = tick;
                buffer[index].written = written;
                buffer[index].adc0 = code;
                buffer[index].ticks = current;
            } else {
                buffer[index].read1 = tick;
                buffer[index].adc1 = code;
            }
            last = time_us_32();
        }
        if (fade < FADE_PAIRS) {
            ++fade;
        } else if (++index == STREAM_PAIRS) {
            if (finite) return STREAM_OK;
            index = 0;
        }
    }
}

enum stream_result phase_stream(unsigned phase, struct stream_pair *buffer) {
    static bool initialized;
    static unsigned offset;
    if (phase >= PHASE_COUNT || clock_get_hz(clk_adc) != ADC_HZ) return STREAM_SETUP;
    if (!initialized) {
        int div = dma_claim_unused_channel(false);
        int start = dma_claim_unused_channel(false);
        if (div < 0 || start < 0) return STREAM_SETUP;
        divider_dma = (uint)div;
        start_dma = (uint)start;
        adc_init();
        initialized = true;
    }
    while (offset != phase) {
        for (unsigned i = 0; i < PHASE_STEP; ++i) pwm_retard_count(PHASE_SLICE);
        offset = (offset + 1) % PHASE_COUNT;
    }
    adc_fifo_drain();
    adc_select_input(0);
    adc_set_round_robin(3);
    adc_fifo_setup(true, false, 1, true, false);
    adc_hw->fcs |= ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS;
    adc_hw->cs |= ADC_CS_ERR_STICKY_BITS;
    prepare_launch();
    uint32_t irqs = save_and_disable_interrupts();
#ifdef STREAM_PHASE
    enum stream_result result = phase_loop(buffer, false);
#else
    enum stream_result result = phase_loop(buffer, true);
#endif
    dma_channel_hw_t *div = dma_channel_hw_addr(divider_dma);
    dma_channel_hw_t *start = dma_channel_hw_addr(start_dma);
    if (div->transfer_count || start->transfer_count ||
        ((div->ctrl_trig | start->ctrl_trig) & DMA_CH0_CTRL_TRIG_AHB_ERROR_BITS)) {
        hw_clear_bits(&div->al1_ctrl, DMA_CH0_CTRL_TRIG_EN_BITS);
        hw_clear_bits(&start->al1_ctrl, DMA_CH0_CTRL_TRIG_EN_BITS);
        dma_hw->abort = (1u << divider_dma) | (1u << start_dma);
        result = STREAM_DMA;
    }
    adc_run(false);
    restore_interrupts(irqs);
    return result;
}

#ifdef STREAM_PHASE
void carrier_passthrough(void) {
    static struct stream_pair ring[STREAM_PAIRS];
    phase_stream(STREAM_PHASE, ring);
}
#endif
#elif defined(PASSTHROUGH)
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

#ifdef PHASE_SWEEP
static uint stamp_dma;

void next_phase(void) {
    // Between records only. One complete sweep returns to the initial offset.
    for (unsigned i = 0; i < PHASE_STEP; ++i) pwm_retard_count(PHASE_SLICE);
}

static void prepare_phase_dma(struct capture *record) {
    prepare_launch();

    // Timestamp the end of the block against GP28, not the ADC aperture.
    record->end_tick = PERIOD;
    dma_channel_config stamp = dma_channel_get_default_config(stamp_dma);
    channel_config_set_read_increment(&stamp, false);
    dma_channel_configure(stamp_dma, &stamp, &record->end_tick,
        &pwm_hw->slice[pwm_gpio_to_slice_num(PWM_PIN)].ctr, 1, false);
}

static void abort_sweep(void) {
    const uint channels[] = {divider_dma, start_dma, dma_channel, stamp_dma};
    uint32_t mask = 0;
    for (unsigned i = 0; i < 4; ++i) {
        hw_clear_bits(&dma_channel_hw_addr(channels[i])->al1_ctrl, DMA_CH0_CTRL_TRIG_EN_BITS);
        mask |= 1u << channels[i];
    }
    dma_hw->abort = mask;
    adc_run(false);
}
#endif

bool acquisition_init(void) {
    if (clock_get_hz(clk_adc) != ADC_HZ) return false;
    int channel = dma_claim_unused_channel(false);
    if (channel < 0) return false;
    dma_channel = (uint)channel;
#ifdef PHASE_SWEEP
    int div = dma_claim_unused_channel(false);
    int start = dma_claim_unused_channel(false);
    int stamp = dma_claim_unused_channel(false);
    if (div < 0 || start < 0 || stamp < 0) return false;
    divider_dma = (uint)div;
    start_dma = (uint)start;
    stamp_dma = (uint)stamp;
#endif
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
#ifdef PHASE_SWEEP
    prepare_phase_dma(record);
    channel_config_set_chain_to(&config, stamp_dma);
#endif
    dma_channel_configure(dma_channel, &config, record->samples, &adc_hw->fifo,
                          SAMPLE_COUNT, false);
    record->mode = mode;
    record->state = SAMPLING;
    // Keep USB background interrupts out of this short, bounded window.
    saved_irqs = save_and_disable_interrupts();
#ifdef PHASE_SWEEP
    // Discard any old DREQ credits before arming the two paced channels.
    dma_debug_hw->ch[dma_channel].dbg_ctdreq = 0;
#endif
    dma_channel_start(dma_channel);
    started_us = time_us_32();
#ifdef PHASE_SWEEP
    dma_debug_hw->ch[divider_dma].dbg_ctdreq = 0;
    dma_channel_start(divider_dma);
#else
    adc_run(true);
#endif
}

void capture_poll(struct capture *record) {
    dma_channel_hw_t *dma = dma_channel_hw_addr(dma_channel);
    uint32_t elapsed = time_us_32() - started_us;
    if (elapsed >= CAPTURE_TIMEOUT_US || (dma->ctrl_trig & DMA_CH0_CTRL_TRIG_AHB_ERROR_BITS)) {
        adc_run(false);
        // RP2350-E5. Disable all chain targets and retire the buffer until reset.
#ifdef PHASE_SWEEP
        abort_sweep();
#else
        hw_clear_bits(&dma->al1_ctrl, DMA_CH0_CTRL_TRIG_EN_BITS);
        dma_hw->abort = 1u << dma_channel;
#endif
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
#ifdef PHASE_SWEEP
    if (dma_channel_hw_addr(stamp_dma)->transfer_count || dma_channel_is_busy(stamp_dma) ||
        record->end_tick == PERIOD) return;
#endif
    __dmb();
    uint32_t fcs = adc_hw->fcs;
    uint32_t cs = adc_hw->cs;
    restore_interrupts(saved_irqs);
#ifdef PHASE_SWEEP
    if (record->end_tick >= PERIOD || dma_channel_hw_addr(divider_dma)->transfer_count ||
        dma_channel_hw_addr(start_dma)->transfer_count) {
        record->state = DMA_ERROR;
        return;
    }
#endif

    // Reject ambiguous overflow even if it could have occurred after DMA.
    record->state = validate_capture(record,
        dma->transfer_count || (dma->ctrl_trig & DMA_CH0_CTRL_TRIG_AHB_ERROR_BITS),
        (fcs & (ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS)) != 0,
        (cs & ADC_CS_ERR_STICKY_BITS) != 0);
}
#endif
