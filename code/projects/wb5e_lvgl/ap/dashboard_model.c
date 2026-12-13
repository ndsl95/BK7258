#include "dashboard_model.h"

#include <common/bk_include.h>
#include <driver/aon_rtc.h>
#include <os/os.h>

#define TAG "dash_model"
#define SAMPLE_MS 8
#define POWER_BLEND_MS 420u
#define SWEEP_DELAY_MS 500u

typedef enum { DASH_CMD_SCENARIO, DASH_CMD_SPEED, DASH_CMD_PAUSE, DASH_CMD_BOOT_DEMO } dashboard_command_kind_t;

typedef struct {
    unsigned value;
    dashboard_command_kind_t kind;
} dashboard_command_t;

typedef struct {
    int32_t from, target;
    uint64_t started_ms;
} transition_t;

static beken_queue_t commands;
static beken_queue_t samples;
static bool ready;

/* Read the same elapsed-time easing on every sample, independent of FPS. */
static int32_t evaluate(const transition_t *transition, uint64_t now)
{
    uint64_t elapsed = now - transition->started_ms;
    if (elapsed >= POWER_BLEND_MS) return transition->target;
    int32_t t = (int32_t)elapsed * 1024 / POWER_BLEND_MS;
    int32_t weight = t * t * (3072 - 2 * t) / (1024 * 1024);
    int32_t delta = (transition->target - transition->from) * weight;
    return transition->from + (delta + (delta < 0 ? -512 : 512)) / 1024;
}

static void retarget(transition_t *transition, int32_t target, uint64_t now, bool blend)
{
    if (blend && target == transition->target) return;
    transition->from = blend ? evaluate(transition, now) : target;
    transition->target = target;
    transition->started_ms = now;
}

static uint32_t random_below(uint32_t *state, uint32_t bound)
{
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return *state % bound;
}

/* This queue is a one-slot mailbox; skip stale samples if rendering is busy. */
static void publish(dashboard_sample_t *sample)
{
    if (rtos_push_to_queue(&samples, sample, BEKEN_NO_WAIT) != BK_OK) {
        dashboard_sample_t stale;
        rtos_pop_from_queue(&samples, &stale, BEKEN_NO_WAIT);
        rtos_push_to_queue(&samples, sample, BEKEN_NO_WAIT);
    }
}

static void compute_task(beken_thread_arg_t arg)
{
    (void)arg;
    dashboard_sample_t sample = {0};
    transition_t volts = {0}, amps = {0};
    uint64_t next_random = 0, sweep_start = 0, last_report = 0;
    uint32_t rng = (uint32_t)bk_aon_rtc_get_us() | 1u;
    unsigned rate = 0, scenario = 0;
    unsigned turn_bag = 0, turn_ticks = 0, beam_ticks = 0;
    uint32_t wait_ms = BEKEN_WAIT_FOREVER;
    uint64_t pause_started = 0, paused_ms = 0;
    bool paused = false;

    BK_LOGI(TAG, "DASH_COMPUTE started ap_core=%d\r\n", rtos_get_core_id() - CPU_ID_OFFSET);

    for (;;) {
        dashboard_command_t cmd;
        const bool received = rtos_pop_from_queue(&commands, &cmd, wait_ms) == BK_OK;
        const uint64_t wall_ms = bk_aon_rtc_get_us() / 1000u;
        if (received && cmd.kind == DASH_CMD_PAUSE) {
            if (paused != (bool)cmd.value) {
                paused = cmd.value;
                if (paused) pause_started = wall_ms;
                else paused_ms += wall_ms - pause_started;
                BK_LOGI(TAG, "DASH_HOME_ANIM paused=%u phase_ms=%u\r\n", (unsigned)paused,
                        (unsigned)(wall_ms - paused_ms));
            }
        }
        /* Discard time spent away from home; sweep, random targets and
           voltage/current easing all resume on the same demo clock. */
        const uint64_t now = (paused ? pause_started : wall_ms) - paused_ms;
        if (received && cmd.kind != DASH_CMD_PAUSE) {
            if (cmd.kind == DASH_CMD_SPEED) {
                rate = cmd.value;
                sweep_start = now + SWEEP_DELAY_MS;
                BK_LOGI(TAG, "ANIM requested=%ux leg=%u ms\r\n", rate, 5000 / rate);
            } else {
                const bool had_power = sample.power_valid;
                scenario = cmd.value;
                sample.boot_demo = cmd.kind == DASH_CMD_BOOT_DEMO;
                rate = sample.boot_demo ? 1 : (scenario == 4 ? 8 : 0);
                sweep_start = now + SWEEP_DELAY_MS;
                sample.deci_kmh = scenario && !rate ? 680 : 0;
                if (scenario == 4) {
                    next_random = now;
                    turn_bag = turn_ticks = beam_ticks = 0;
                } else {
                    sample.turn = scenario == 3 ? 3 : scenario;
                    sample.beam_on = scenario == 1 || scenario == 2;
                    sample.high_beam = scenario == 2;
                    sample.power_valid = scenario != 0;
                    retarget(&volts, scenario == 1 ? 762 : 758, now, had_power && sample.power_valid);
                    retarget(&amps, scenario == 1 ? 184 : scenario == 2 ? -76 : 0,
                             now, had_power && sample.power_valid);
                }
                if (sample.boot_demo) {
                    BK_LOGI(TAG, "DASH_BOOT_DEMO active leg_ms=5000\r\n");
                } else {
                    BK_LOGI(TAG, "DASH_TEST scenario=%u ap_core=%d\r\n", scenario, rtos_get_core_id() - CPU_ID_OFFSET);
                }
            }
        }

        if (paused) {
            wait_ms = BEKEN_WAIT_FOREVER;
            continue;
        }

        if (scenario == 4 && now >= next_random) {
            next_random = now + 500;
            if (turn_ticks == 0) {
                if (turn_bag == 0) turn_bag = 0xF;
                unsigned choices = turn_bag & ~(1u << sample.turn);
                if (!choices) choices = turn_bag;
                do { sample.turn = random_below(&rng, 4); } while (!(choices & (1u << sample.turn)));
                turn_bag &= ~(1u << sample.turn);
                turn_ticks = 5 + random_below(&rng, 3);
            }
            if (beam_ticks == 0) {
                sample.high_beam = !sample.high_beam;
                beam_ticks = 4 + random_below(&rng, 4);
            }
            --turn_ticks;
            --beam_ticks;
            sample.beam_on = true;
            retarget(&volts, 740 + random_below(&rng, 41), now, sample.power_valid);
            retarget(&amps, (int32_t)random_below(&rng, 401) - 120, now, sample.power_valid);
            sample.power_valid = true;
            if (!sample.boot_demo) BK_LOGI(TAG, "DASH_RANDOM turn=%u beam=%s dV=%d dA=%d\r\n",
                    sample.turn, sample.high_beam ? "high" : "low", (int)volts.target, (int)amps.target);
        }

        if (rate) {
            uint32_t leg = 5000 / rate;
            uint32_t phase = now >= sweep_start ? (now - sweep_start) % (2 * leg) : 0;
            if (phase > leg) phase = 2 * leg - phase;
            sample.deci_kmh = (phase * 1600 + leg / 2) / leg;
        }
        sample.decivolts = evaluate(&volts, now);
        sample.deciamps = evaluate(&amps, now);
        publish(&sample);

        if (!sample.boot_demo && rate && now - last_report >= 2000) {
            last_report = now;
            BK_LOGI(TAG, "DASH_COMPUTE ap_core=%d speed=%u leg_ms=%u dV=%u/%d dA=%d/%d\r\n",
                    rtos_get_core_id() - CPU_ID_OFFSET, sample.deci_kmh, 5000 / rate,
                    sample.decivolts, (int)volts.target, sample.deciamps, (int)amps.target);
        }
        const bool blending = sample.power_valid &&
            (sample.decivolts != volts.target || sample.deciamps != amps.target);
        wait_ms = rate || blending ? SAMPLE_MS : BEKEN_WAIT_FOREVER;
    }
}

bool dashboard_model_start(void)
{
    if (rtos_init_queue(&commands, "dash_cmd", sizeof(dashboard_command_t), 4) != BK_OK)
        return false;
    if (rtos_init_queue(&samples, "dash_sample", sizeof(dashboard_sample_t), 1) != BK_OK) {
        rtos_deinit_queue(&commands);
        return false;
    }
    if (rtos_core1_create_thread(NULL, 4, "dash_math", compute_task, 3072, 0) != BK_OK) {
        rtos_deinit_queue(&samples);
        rtos_deinit_queue(&commands);
        return false;
    }
    ready = true;
    return true;
}

bool dashboard_model_boot_demo(void)
{
    dashboard_command_t cmd = { .value = 4, .kind = DASH_CMD_BOOT_DEMO };
    return ready && rtos_push_to_queue(&commands, &cmd, BEKEN_NO_WAIT) == BK_OK;
}

bool dashboard_model_scenario(unsigned scenario)
{
    dashboard_command_t cmd = { .value = scenario, .kind = DASH_CMD_SCENARIO };
    return ready && scenario <= 4 && rtos_push_to_queue(&commands, &cmd, BEKEN_NO_WAIT) == BK_OK;
}

bool dashboard_model_demo_speed(unsigned speed)
{
    dashboard_command_t cmd = { .value = speed, .kind = DASH_CMD_SPEED };
    return ready && speed && speed <= 16 && rtos_push_to_queue(&commands, &cmd, BEKEN_NO_WAIT) == BK_OK;
}

void dashboard_model_pause(bool pause)
{
    dashboard_command_t cmd = { .value = pause, .kind = DASH_CMD_PAUSE };
    /* Unlike test commands, visibility changes must not be dropped.
       AP1 always drains this queue without waiting for the LVGL task. */
    if (ready) rtos_push_to_queue(&commands, &cmd, BEKEN_WAIT_FOREVER);
}

bool dashboard_model_take(dashboard_sample_t *sample)
{
    return ready && rtos_pop_from_queue(&samples, sample, BEKEN_NO_WAIT) == BK_OK;
}
