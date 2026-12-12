#include <stdbool.h>
#include <stdint.h>

#include <components/system.h>
#include <driver/gpio.h>
#include <os/os.h>
#include "gpio_driver.h"
#include "wheel_test.h"

#define TAG "WHEEL"
#define WHEEL_A GPIO_19
#define WHEEL_B GPIO_18
#define WHEEL_SWITCH GPIO_43
#define SAMPLE_MS 1U
#define SWITCH_DEBOUNCE_MS 25U
#define STATUS_INTERVAL_MS 5000U

typedef struct {
    uint8_t phase;
    int8_t partial;
    unsigned invalid;
} wheel_decoder_t;

static wheel_step_callback_t step_callback;
static void (*press_callback)(unsigned);

void wheel_set_press_callback(void (*callback)(unsigned))
{
    press_callback = callback;
}

static int decode_wheel(wheel_decoder_t *decoder, uint8_t phase)
{
    static const int8_t transitions[16] = {
         0, -1,  1,  0,
         1,  0,  0, -1,
        -1,  0,  0,  1,
         0,  1, -1,  0,
    };
    if (phase == decoder->phase) {
        return 0;
    }
    int delta = transitions[(decoder->phase << 2) | phase];
    decoder->phase = phase;
    if (delta == 0) {
        decoder->partial = 0;
        decoder->invalid++;
        return 0;
    }
    decoder->partial += delta;
    if (decoder->partial == 4 || decoder->partial == -4) {
        int step = decoder->partial / 4;
        decoder->partial = 0;
        return step;
    }
    return 0;
}

static uint8_t wheel_phase(void)
{
    return ((uint8_t)bk_gpio_get_input(WHEEL_A) << 1) | (uint8_t)bk_gpio_get_input(WHEEL_B);
}

static void wheel_task(void *arg)
{
    (void)arg;
    wheel_decoder_t decoder = {.phase = wheel_phase()};
    bool pressed = !bk_gpio_get_input(WHEEL_SWITCH);
    bool candidate = pressed;
    uint32_t candidate_since = rtos_get_time();
    uint32_t last_status = candidate_since;
    unsigned plus = 0;
    unsigned minus = 0;
    unsigned presses = 0;
    uint32_t pressed_at = 0;

    BK_LOGI(TAG, "READY A=P19 B=P18 SW=P43, AB=%u%u SW=%u\r\n",
            (unsigned)(decoder.phase >> 1), (unsigned)(decoder.phase & 1U), (unsigned)!pressed);
    for (;;) {
        const uint32_t now = rtos_get_time();
        const uint8_t phase = wheel_phase();
        const uint8_t before = decoder.phase;
        const unsigned invalid_before = decoder.invalid;
        const int step = decode_wheel(&decoder, phase);
        if (step_callback) {
            if (step) step_callback(step);
            bool raw = !bk_gpio_get_input(WHEEL_SWITCH);
            if (candidate != raw) {
                candidate = raw;
                candidate_since = now;
            }
            if (candidate != pressed && now - candidate_since >= SWITCH_DEBOUNCE_MS) {
                pressed = candidate;
                if (pressed) pressed_at = now;
                else if (press_callback && pressed_at) press_callback(now - pressed_at);
            }
            rtos_delay_milliseconds(SAMPLE_MS);
            continue;
        }
        if (phase != before) {
            BK_LOGI(TAG, "AB %u%u>%u%u%s\r\n", (unsigned)(before >> 1), (unsigned)(before & 1U),
                    (unsigned)(phase >> 1), (unsigned)(phase & 1U),
                    decoder.invalid == invalid_before ? "" : " skipped-state");
        }
        if (step != 0) {
            plus += step > 0;
            minus += step < 0;
            BK_LOGI(TAG, "STEP %s plus=%u minus=%u\r\n", step > 0 ? "+" : "-", plus, minus);
        }

        const bool raw_pressed = !bk_gpio_get_input(WHEEL_SWITCH);
        if (raw_pressed != candidate) {
            candidate = raw_pressed;
            candidate_since = now;
        }
        if (candidate != pressed && now - candidate_since >= SWITCH_DEBOUNCE_MS) {
            pressed = candidate;
            presses += pressed;
            BK_LOGI(TAG, "%s presses=%u\r\n", pressed ? "PRESS" : "RELEASE", presses);
        }

        if (now - last_status >= STATUS_INTERVAL_MS) {
            last_status = now;
            BK_LOGI(TAG, "STATUS AB=%u%u SW=%u plus=%u minus=%u presses=%u skipped=%u\r\n",
                    (unsigned)(phase >> 1), (unsigned)(phase & 1U), (unsigned)!pressed,
                    plus, minus, presses, decoder.invalid);
        }
        rtos_delay_milliseconds(SAMPLE_MS);
    }
}

bk_err_t wheel_input_start(wheel_step_callback_t on_step)
{
    const gpio_id_t pins[] = {WHEEL_A, WHEEL_B, WHEEL_SWITCH};
    const gpio_config_t input = {
        .io_mode = GPIO_INPUT_ENABLE,
        .pull_mode = GPIO_PULL_DISABLE,
        .func_mode = GPIO_SECOND_FUNC_DISABLE,
    };
    /* Use the board's pull-ups ahead of the series resistors. */
    for (unsigned i = 0; i < sizeof(pins) / sizeof(pins[0]); i++) {
        BK_RETURN_ON_ERR(gpio_dev_unmap(pins[i]));
        BK_RETURN_ON_ERR(bk_gpio_set_config(pins[i], &input));
    }
    step_callback = on_step;
    beken_thread_t thread = NULL;
    return rtos_core0_create_thread(&thread, BEKEN_DEFAULT_WORKER_PRIORITY, "wheel_test",
                                    wheel_task, 3072, NULL);
}

bk_err_t wheel_test_start(void)
{
    return wheel_input_start(NULL);
}
