#include "bk_private/bk_init.h"
#include <components/system.h>
#include <os/os.h>
#include <modules/pm.h>
#include <driver/pwr_clk.h>
#include <driver/gpio.h>
#include <driver/aon_rtc.h>
#include "gpio_driver.h"
#include "cli.h"
#include "media_service.h"
#include "components/bk_display.h"
#include "frame_buffer.h"
#include "lcd_panel_devices.h"
#include "lvgl.h"
#include "lv_vendor.h"
#include "dashboard_speed.h"
#include "display_pref.h"
#include "cst816_touch.h"
#ifdef DASHBOARD_PCB1_2
#include "dashboard_slide_cache.h"
#include "sc7a20.h"
#include "veml7700.h"
#if defined(DASHBOARD_KAIFENG)
#define DASHBOARD_ART
#include "kaifeng.h"
#ifdef DASHBOARD_KAIFENG_NOR
#include <os/os.h>
#include <driver/int.h>
#include "psram_mem_slab.h"
#endif
#elif defined(DASHBOARD_FUCHUN)
#define DASHBOARD_ART
#include "fuchun.h"
#endif
#include "wheel_test.h"
#endif
#if defined(DASHBOARD_BMS_NOR) && !defined(DASHBOARD_KAIFENG)
#include "bms_nor_backdrop.h"
#include "dashboard_font_nor_assets.h"
#include "hyperx_assets.h"
#endif
#include <math.h>
#include <string.h>
#include <stdlib.h>

#define TAG "wb5e_lvgl"

#define LOGI(...) BK_LOGI(TAG, ##__VA_ARGS__)
#define LOGE(...) BK_LOGE(TAG, ##__VA_ARGS__)

/* ST77916 接线，按板子选：
 *   PCB1_2：QSPI1 = P2/P3/P4-P7，RST P8，背光 P24。
 *   PCB1 RevA：QSPI0 = P22 SCK / P23 CS / P24-P27 D0-D3，
 *                            LCD_RST_N = P8（模组 pad 17），LCD_BL_PWM_N = P6（pad 19，低有效）。
 *   旧 WB5E 台架载板：        QSPI1 = P2/P3/P4-P7，RST P12，背光 P0。
 * 旧板编译时加 -DLCD_BOARD_OLD_CARRIER。 */
#if defined(DASHBOARD_PCB1_2)
#define LCD_QSPI_ID     (1)
#define LCD_RESET_PIN   (GPIO_8)
#define LCD_BL_PIN      (GPIO_24)
static lcd_device_t pcb1_2_panel;
static lcd_qspi_t pcb1_2_qspi;
#elif defined(LCD_BOARD_OLD_CARRIER)
#define LCD_QSPI_ID     (1)
#define LCD_RESET_PIN   (GPIO_12)  /* WB5E pad 24 */
#define LCD_BL_PIN      (GPIO_0)   /* WB5E pad 15, active low */
#else
#define LCD_QSPI_ID     (0)
#define LCD_RESET_PIN   (GPIO_8)   /* PCB1: LCD_RST_N, WB5E pad 17 */
#define LCD_BL_PIN      (GPIO_6)   /* PCB1: LCD_BL_PWM_N, WB5E pad 19, active low */
#endif

static bk_display_qspi_ctlr_config_t qspi_ctlr_config = {
    .lcd_device = &lcd_device_st77916,
    .qspi_id = LCD_QSPI_ID,
    .reset_pin = LCD_RESET_PIN,
    .te_pin = 0,
};

extern void wb5e_qspi_stats(uint32_t *frames, uint32_t *total_ms, uint32_t *max_ms);

static uint32_t display_frames_sent(void)
{
    uint32_t frames, total_ms, max_ms;
    wb5e_qspi_stats(&frames, &total_ms, &max_ms);
    return frames;
}

#ifdef DASHBOARD_STARRY_FIVE
#include <driver/pwm.h>

enum { BACKLIGHT_FADE_MS = 240, BACKLIGHT_STEP_MS = 12, BACKLIGHT_REFRESH_MS = 150 };
static unsigned backlight_applied, backlight_target, backlight_from;
static uint32_t backlight_since;

static unsigned ambient_brightness(uint16_t raw, unsigned sensitivity)
{
    static const unsigned scale[] = {50, 75, 100, 150, 200};
    _Static_assert(sizeof(scale) / sizeof(scale[0]) == STAR_LIGHT_SENS_MAX + 1,
                   "auto brightness sensitivity levels");
    uint32_t count = ((uint32_t)raw * scale[sensitivity] + 50u) / 100u;
    static const struct { uint16_t count; uint8_t percent; } curve[] = {
        {0, 15}, {40, 25}, {200, 40}, {800, 60}, {3000, 85}, {12000, 100},
    };
    for (unsigned i = 1; i < sizeof(curve) / sizeof(curve[0]); ++i) {
        if (count > curve[i].count) continue;
        unsigned span = curve[i].count - curve[i - 1].count;
        unsigned delta = curve[i].percent - curve[i - 1].percent;
        return curve[i - 1].percent + ((count - curve[i - 1].count) * delta + span / 2) / span;
    }
    return STAR_LIGHT_MAX;
}
/* PCB1_2 P24 = PWM4, active low. 26 MHz / 13000 = 2 kHz. */
static bool apply_backlight(unsigned value)
{
    static bool started;
    const unsigned duty = (100-value)*130;
    if (!started) {
        pwm_init_config_t init = {.period_cycle=13000,.duty_cycle=duty};
        if (bk_pwm_driver_init()!=BK_OK || bk_pwm_init(4,&init)!=BK_OK ||
            bk_pwm_start(4)!=BK_OK) goto fail;
        started=true;
    } else {
        pwm_period_duty_config_t cfg = {.period_cycle=13000,.duty_cycle=duty};
        if (bk_pwm_set_period_duty(4,&cfg)!=BK_OK) goto fail;
    }
    __atomic_store_n(&backlight_applied, value, __ATOMIC_RELAXED);
    return true;
fail:
    LOGE("STAR_PWM_FAILED P24 value=%u\r\n",value);
    if (started) bk_pwm_stop(4);
    started=false;
    __atomic_store_n(&backlight_applied, 0, __ATOMIC_RELAXED);
    gpio_dev_unmap(LCD_BL_PIN);
    bk_gpio_enable_output(LCD_BL_PIN);
    bk_gpio_set_output_low(LCD_BL_PIN);
    return false;
}

bool star_backlight(unsigned value)
{
    unsigned applied = __atomic_load_n(&backlight_applied, __ATOMIC_RELAXED);
    unsigned target = __atomic_load_n(&backlight_target, __ATOMIC_RELAXED);
    if (value == STAR_LIGHT_AUTO) {
        veml7700_sample_t light;
        value = STAR_LIGHT_DEFAULT;
        if (veml7700_latest(&light)) {
            value = ambient_brightness(light.filtered, star_brightness_sensitivity());
            if (applied && value + 2 >= target && target + 2 >= value) return true;
        }
    }
    if (value < STAR_LIGHT_MIN || value > STAR_LIGHT_MAX) return false;
    if (!applied && !apply_backlight(value)) return false;
    if (!applied || value != target) {
        /* Retarget from the level on the pin when an edit interrupts a fade. */
        backlight_from = applied ? applied : value;
        backlight_since = rtos_get_time();
        __atomic_store_n(&backlight_target, value, __ATOMIC_RELAXED);
    }
    return true;
}

static void update_backlight(uint32_t now)
{
    static uint32_t stepped_at, refreshed_at;
    static unsigned requested = STAR_LIGHT_MAX + 1, last_sensitivity;
    unsigned applied = __atomic_load_n(&backlight_applied, __ATOMIC_RELAXED);
    unsigned target = __atomic_load_n(&backlight_target, __ATOMIC_RELAXED);
    if (applied && applied != target && now - stepped_at >= BACKLIGHT_STEP_MS) {
        stepped_at = now;
        uint32_t elapsed = now - backlight_since;
        unsigned value = target;
        if (elapsed < BACKLIGHT_FADE_MS) {
            int delta = (int)target - (int)backlight_from;
            value = (int)backlight_from + delta * (int)elapsed / BACKLIGHT_FADE_MS;
        }
        if (value != applied) apply_backlight(value);
    }

    unsigned setting = star_brightness();
    unsigned sensitivity = star_brightness_sensitivity();
    if (setting != requested || sensitivity != last_sensitivity || now - refreshed_at >= BACKLIGHT_REFRESH_MS) {
        requested = setting;
        last_sensitivity = sensitivity;
        refreshed_at = now;
        star_backlight(setting);
    }
}
#endif

static void lcd_backlight_on(void)
{
    gpio_dev_unmap(LCD_BL_PIN);
    bk_gpio_enable_output(LCD_BL_PIN);
    bk_gpio_set_output_low(LCD_BL_PIN);
}

/* ================= HyperX 仪表盘 UI ================= */
#include "hyperx_speedometer.h"

#include "dashboard_model.h"
#include "bms_page.h"
#include "bms_bluetooth_page.h"

enum {
    DASH_HOME = 1,
    DASH_BMS,
    DASH_BLUETOOTH,
    DASH_CONTROLLER,
    DASH_DIAG,
    DASH_SETTINGS,
    DASH_PAGE_COUNT = DASH_SETTINGS,
#ifdef DASHBOARD_KAIFENG
    DASH_IMU, DASH_VENT, DASH_TOTAL = DASH_VENT,
#elif defined(DASHBOARD_ART)
    DASH_IMU, DASH_TOTAL = DASH_IMU,
#else
    DASH_TOTAL = DASH_PAGE_COUNT,
#endif
    DASH_SWIPE_MIN_PX = 40,
    DASH_SLIDE_MS = 180,
#ifdef DASHBOARD_PCB1_2
    DASH_PAGE_QUEUE_DEPTH = 8,
#else
    DASH_PAGE_QUEUE_DEPTH = 2,
#endif
};

static bms_sample_t battery;
static bool battery_bound;
static fd_sample_t motor;
static bool motor_bound;
static lv_obj_t *dashboard_pages[DASH_TOTAL];
static lv_obj_t *dashboard_sliding_to;
static beken_queue_t page_commands;
static unsigned dashboard_samples_shown;
static bool dashboard_home_paused;
static uint32_t slide_started_ms, slide_first_frame;
static uint32_t slide_requested_ms;
static bool measure_slide;
#ifdef DASHBOARD_THEME_HTTP
#include "theme_update.inc"
#endif
#ifdef WHOLE_OTA
#include "whole_ota/service.inc"
#endif

typedef struct {
    unsigned page;
    const char *source;
    int step; /* +1 = left swipe, -1 = right swipe, 0 = direct page */
    uint32_t requested_ms;
    bool wheel, long_press;
#ifdef DASHBOARD_STARRY_FIVE
    unsigned touch_screen;
    int list_page;
    int x, y;
#endif
} dashboard_page_request_t;

static void queue_page(dashboard_page_request_t request)
{
    if (!page_commands || rtos_push_to_queue(&page_commands, &request, BEKEN_NO_WAIT) != BK_OK) {
        LOGE("Dashboard page queue unavailable or full\r\n");
    }
}

#ifdef DASHBOARD_STARRY_FIVE
void star_queue_touch(unsigned screen, int x, int y, bool hold)
{
    queue_page((dashboard_page_request_t){.source="touch",.touch_screen=screen,
               .x=x,.y=y,.long_press=hold});
}
#endif

static void request_page(unsigned page, const char *source)
{
    queue_page((dashboard_page_request_t){ .page = page, .source = source });
}

static void request_swipe(int step, const char *source)
{
    queue_page((dashboard_page_request_t){ .source = source, .step = step, .requested_ms = rtos_get_time() });
}

#ifdef DASHBOARD_PCB1_2
static void dashboard_wheel_step(int step)
{
#ifdef DASHBOARD_THEME_HTTP
    if(wifi_busy)return;
#endif
    queue_page((dashboard_page_request_t){.source = "wheel", .wheel = true, .step = step, .requested_ms = rtos_get_time()});
}

static void dashboard_wheel_press(unsigned duration)
{
#ifdef DASHBOARD_THEME_HTTP
    if(wifi_busy){if(duration>=700)wifi_cancel=1;return;}
#endif
    queue_page((dashboard_page_request_t){.source = "wheel", .wheel = true, .long_press = duration >= 700});
}
#endif

static unsigned active_dashboard_page(void)
{
    lv_obj_t *active = lv_screen_active();
    for (unsigned page = DASH_HOME; page <= DASH_TOTAL; ++page) {
        if (active == dashboard_pages[page - 1]) return page;
    }
    return 0;
}

static void dashboard_swipe(lv_indev_t *indev, const lv_indev_data_t *sample, bool cancelled)
{
    static lv_obj_t *origin;
    static lv_point_t start;
    lv_obj_t *active = lv_screen_active();

    if (sample->state == LV_INDEV_STATE_PRESSED) {
        if (!origin) {
            origin = active;
            start = sample->point;
        }
        return;
    }
    bool same_page = origin && origin == active;
    origin = NULL;
    if (cancelled) {
        lv_indev_reset(indev, NULL); /* Lost contact cannot confirm a button. */
        return;
    }
    if (!same_page) return;

    /* Use the same axis orientation as LVGL's pointer processing. */
    int x = sample->point.x - start.x, y = sample->point.y - start.y;
    int dx = x, dy = y;
    switch (lv_display_get_rotation(lv_indev_get_display(indev))) {
    case LV_DISPLAY_ROTATION_90:  dx = -y; dy = x;  break;
    case LV_DISPLAY_ROTATION_180: dx = -x; dy = -y; break;
    case LV_DISPLAY_ROTATION_270: dx = y;  dy = -x; break;
    default: break;
    }

#ifdef DASHBOARD_STARRY_FIVE
    unsigned screen = active_dashboard_page();
    if ((screen == DASH_BLUETOOTH || screen == DASH_CONTROLLER) &&
        abs(dy) > abs(dx) && abs(dy) > 12) {
        lv_indev_reset(indev, NULL); /* A drag must never select a peer. */
        if (abs(dy) >= DASH_SWIPE_MIN_PX)
            queue_page((dashboard_page_request_t){.source="list", .touch_screen=screen,
                       .list_page=dy > 0 ? 1 : -1});
        return;
    }
#endif
    /* Require a clear horizontal stroke. Switch only on finger release. */
    if (abs(dx) < DASH_SWIPE_MIN_PX || abs(dx) * 2 < abs(dy) * 3) return;
    lv_indev_reset(indev, NULL); /* A horizontal swipe cannot also click. */
    LOGI("DASH_SWIPE direction=%s dx=%d dy=%d\r\n", dx < 0 ? "left" : "right", dx, dy);
    request_swipe(dx < 0 ? 1 : -1, "swipe");
}

static void dashboard_pause_home(bool pause)
{
    if (dashboard_home_paused == pause) return;
    dashboard_home_paused = pause;
    hyperx_speedometer_pause_animations(pause);
    bms_bluetooth_home_icon_pause(pause);
    dashboard_model_pause(pause);
}

static void dashboard_screen_loaded(lv_event_t *event)
{
    lv_obj_t *screen = lv_event_get_target_obj(event);
    const bool slid = screen == dashboard_sliding_to;
    if (slid) {
        dashboard_sliding_to = NULL;
#if defined(DASHBOARD_BMS_NOR) && !defined(DASHBOARD_ART)
        bms_nor_prefetch_pause(false);
#endif
    }
    if (screen == dashboard_pages[DASH_HOME - 1]) {
        dashboard_pause_home(false);
#if LV_USE_SYSMON && LV_USE_PERF_MONITOR
        lv_sysmon_show_performance(lv_display_get_default());
#endif
    }
    if (slid) LOGI("DASH_SLIDE_DONE page=%u samples=%u elapsed_ms=%u frames=%u\r\n",
                  active_dashboard_page(), dashboard_samples_shown,
                  (unsigned)(rtos_get_time() - slide_started_ms),
                  (unsigned)(display_frames_sent() - slide_first_frame));
}

static lv_obj_t *ensure_page(unsigned page)
{
    lv_obj_t **screen = &dashboard_pages[page - 1];
    if (*screen) return *screen;
#ifdef DASHBOARD_ART
    if (page == DASH_IMU) {
        *screen = fc_imu_create();
    } else
#endif
#ifdef DASHBOARD_KAIFENG
    if (page == DASH_VENT) {
        *screen = kf_vent_create();
    } else
#endif
    if (page == DASH_BMS) {
        *screen = bms_page_create(&battery);
    } else if (page == DASH_DIAG) {
        *screen = dashboard_diag_create();
    } else if (page == DASH_SETTINGS) {
        *screen = dashboard_settings_create(request_page);
    } else if (page == DASH_CONTROLLER) {
        *screen = controller_page_create(request_page);
    } else if (page == DASH_BLUETOOTH) {
        *screen = bms_bluetooth_page_create(request_page);
    }
    if (*screen) lv_obj_add_event_cb(*screen, dashboard_screen_loaded, LV_EVENT_SCREEN_LOADED, NULL);
    return *screen;
}

#ifdef DASHBOARD_PCB1_2
static void prepare_neighbor(lv_timer_t *timer)
{
    static unsigned index;
    static const unsigned order[] = {DASH_BMS, DASH_CONTROLLER, DASH_BLUETOOTH};
    (void)timer;
    if (dashboard_sliding_to || active_dashboard_page() != DASH_HOME || hyperx_speedometer_starting()) return;
#if defined(DASHBOARD_BMS_NOR) && !defined(DASHBOARD_ART)
    if (bms_nor_prefetch_pending()) return;
#endif
    unsigned page = order[index];
    index = (index + 1) % 3;
    lv_obj_t *screen = ensure_page(page);
    if (screen) {
        if (page == DASH_BLUETOOTH || page == DASH_CONTROLLER) bms_bluetooth_page_enter(page == DASH_CONTROLLER);
        dashboard_slide_cache_prepare(screen, page);
    }
}
#endif

static void present_page_request(void)
{
    static dashboard_page_request_t request;
    static bool waiting_for_bms;
    if (dashboard_sliding_to || !page_commands) return;
    if (!waiting_for_bms && rtos_pop_from_queue(&page_commands, &request, BEKEN_NO_WAIT) != BK_OK) return;
    unsigned page = request.page;
#ifdef DASHBOARD_STARRY_FIVE
    if (page) {
        star_direct(page); /* keep the original CLI screen IDs */
    } else {
        unsigned active = active_dashboard_page();
        if (request.touch_screen && request.touch_screen != active) return;
        if (request.list_page) {
            star_list_page(active, request.list_page);
            return;
        }
        page = star_event(active, request.step, request.long_press,
                          request.touch_screen ? request.x : -1, request.y,
                          motor_bound && (!motor.motion_valid || motor.rpm != 0));
    }
#else
    if (request.wheel) {
        unsigned active = active_dashboard_page();
        if ((active == DASH_BLUETOOTH || active == DASH_CONTROLLER) &&
            bms_bluetooth_wheel(active == DASH_CONTROLLER, request.step, request.long_press)) return;
#ifdef DASHBOARD_KAIFENG
        if (active == DASH_VENT && kf_vent_wheel(request.step,request.long_press)) return;
        if (active == DASH_BMS && kf_cell_wheel(request.step,request.long_press)) return;
#endif
        if (active == DASH_SETTINGS && dashboard_settings_wheel(request.step, request.long_press)) return;
#ifdef DASHBOARD_ART
        if (active == DASH_IMU && request.long_press) {
            fc_imu_update(motor_bound && (!motor.motion_valid || motor.rpm != 0), true);
            return;
        }
#ifdef DASHBOARD_KAIFENG
        if (active == DASH_IMU && !request.step) page = DASH_HOME;
#else
        if (active == DASH_IMU && !request.step) page = DASH_DIAG;
        if (active == DASH_DIAG && !request.step && !request.long_press) page = DASH_IMU;
#endif
#endif
        if (active == DASH_DIAG && !request.step && !page) page = DASH_HOME;
    }
    if (request.step) {
        int current = active_dashboard_page();
        if (!current) return;
#if defined(DASHBOARD_ART) && !defined(DASHBOARD_KAIFENG)
        if (current == DASH_IMU) current = DASH_DIAG;
#endif
#ifdef DASHBOARD_KAIFENG
        /* Preserve CLI IDs (7 attitude, 8 vent) independently of wheel order. */
        static const unsigned order[] = {DASH_HOME,DASH_BMS,DASH_BLUETOOTH,DASH_CONTROLLER,
                                         DASH_DIAG,DASH_SETTINGS,DASH_VENT,DASH_IMU};
        int index=0, count=sizeof(order)/sizeof(order[0]);
        while (index<count && order[index]!=current) ++index;
        if (index==count) return;
        page=order[(index+request.step+count)%count];
#else
        page = DASH_HOME + (current - DASH_HOME + request.step + DASH_PAGE_COUNT) % DASH_PAGE_COUNT;
#endif
    }
#endif
    if (page < DASH_HOME || page > DASH_TOTAL) return;
#if defined(DASHBOARD_BMS_NOR) && !defined(DASHBOARD_ART)
    if (page == DASH_BMS && bms_nor_prefetch_pending()) {
        if (!waiting_for_bms) LOGI("DASH_WAIT_BMS source=%s\r\n", request.source);
        waiting_for_bms = true;
        return;
    }
#endif
    waiting_for_bms = false;
    lv_obj_t *next = ensure_page(page);
    if (!next) return;
#ifdef DASHBOARD_STARRY_FIVE
    star_enter(page);
#endif
    if (lv_screen_active() != next) {
#ifdef DASHBOARD_KAIFENG
        if(page == DASH_BMS) kf_cell_enter();
#ifndef DASHBOARD_STARRY_FIVE
        if(page == DASH_VENT) kf_vent_enter();
#endif
#endif
#ifdef DASHBOARD_ART
        if (page == DASH_IMU) fc_imu_update(motor_bound && (!motor.motion_valid || motor.rpm != 0), false);
#endif
#ifndef DASHBOARD_STARRY_FIVE
        if (page == DASH_SETTINGS) dashboard_settings_enter();
#endif
        if (page == DASH_SETTINGS || page == DASH_DIAG) dashboard_utility_update(&motor, &battery);
        dashboard_pause_home(true);
#if LV_USE_SYSMON && LV_USE_PERF_MONITOR
        lv_sysmon_hide_performance(lv_display_get_default());
#endif
#ifndef DASHBOARD_STARRY_FIVE
        if (page == DASH_BLUETOOTH || page == DASH_CONTROLLER) bms_bluetooth_page_enter(page == DASH_CONTROLLER);
#endif
        if (request.step) {
            dashboard_sliding_to = next;
#if defined(DASHBOARD_BMS_NOR) && !defined(DASHBOARD_ART)
            bms_nor_prefetch_pause(true);
#endif
            bool cached = false;
#ifdef DASHBOARD_PCB1_2
            lv_obj_t *from = lv_screen_active();
#if LV_USE_SYSMON && LV_USE_PERF_MONITOR
            /* Flush the hidden performance label before copying the home frame. */
            if (from == dashboard_pages[DASH_HOME - 1]) lv_refr_now(lv_display_get_default());
#endif
            cached = dashboard_slide_cache_start(from, next, request.step, DASH_SLIDE_MS);
            slide_requested_ms = request.requested_ms;
            measure_slide = cached;
#endif
            slide_started_ms = rtos_get_time();
            slide_first_frame = display_frames_sent();
            LOGI("DASH_SLIDE_START page=%u samples=%u direction=%s source=%s path=%s\r\n",
                 page, dashboard_samples_shown, request.step > 0 ? "left" : "right", request.source,
                 cached ? "cache" : "live");
            if (!cached) {
                lv_screen_load_anim(next, request.step > 0 ? LV_SCR_LOAD_ANIM_MOVE_LEFT : LV_SCR_LOAD_ANIM_MOVE_RIGHT,
                                    DASH_SLIDE_MS, 0, false);
            }
        } else {
            lv_screen_load(next);
        }
    }
    LOGI("DASH_PAGE page=%u ap_core=%d source=%s\r\n", page, rtos_get_core_id() - CPU_ID_OFFSET,
         request.source);
}

#ifdef DASHBOARD_PCB1_2
static uint32_t splash_frames;
#endif
#ifdef THEME_BENCH
extern int ride_copy(unsigned *);
extern unsigned ride_rx(void);
static unsigned ride_min_dv,ride_max_dv,ride_last_seq,ride_missed;
static int ride_min_da,ride_max_da;
static unsigned ride_used,ride_min,ride_max,ride_turns,ride_flags,ride_mode,ride_n0,ride_soc;
void ride_stats(int start){
 if(start){
  ride_last_seq=ride_missed=0;
  ride_min_dv=65535;ride_max_dv=0;ride_min_da=32767;ride_max_da=-32768;
  ride_min=65535;ride_max=ride_used=ride_turns=ride_flags=0;ride_n0=ride_rx();
 }else{
 if(ride_used)LOGI("RIDE_POWER dv=%u..%u da=%d..%d gaps=%u\r\n",ride_min_dv,ride_max_dv,ride_min_da,ride_max_da,ride_missed);
 LOGI("RIDE_STATS mode=%u rx=%u used=%u min=%u max=%u lights=%u fields=%u soc=%u\r\n",
    ride_mode,ride_rx()-ride_n0,ride_used,ride_used?ride_min:0,ride_max,ride_turns,ride_flags,ride_used?ride_soc:0);
 }
}
static unsigned ride_forecast;
unsigned ride_prefetch_speed(void){return __atomic_load_n(&ride_forecast,__ATOMIC_RELAXED);}
static bool ride_sample(dashboard_sample_t *dst){
 static unsigned last,stamp;
 unsigned data[3];
 unsigned now=rtos_get_time();
 if(motor_bound||battery_bound){__atomic_store_n(&ride_forecast,0,__ATOMIC_RELAXED);ride_mode=0;return false;}
 if(ride_copy(data)&&data[0]!=last){
  if(ride_last_seq&&data[0]>ride_last_seq)ride_missed+=data[0]-ride_last_seq-1;
  ride_last_seq=data[0];
  stamp=now;last=data[0];ride_mode=(data[2]>>25)&3;
  int predicted=((int)(data[1]&65535)+2)/5+(int)(data[2]>>27)-16;
  __atomic_store_n(&ride_forecast,predicted>0?(unsigned)predicted*5:0,__ATOMIC_RELAXED);
  dst->deci_kmh=data[1]&65535;dst->decivolts=data[1]>>16;
  dst->deciamps=(int16_t)data[2];dst->turn=(data[2]>>16)&3;
  dst->boot_demo=dst->power_valid=true;
  ride_soc=(data[2]>>18)&127;
  if(dst->deci_kmh<ride_min)ride_min=dst->deci_kmh;
  if(dst->deci_kmh>ride_max)ride_max=dst->deci_kmh;
  if(dst->decivolts<ride_min_dv)ride_min_dv=dst->decivolts;
  if(dst->decivolts>ride_max_dv)ride_max_dv=dst->decivolts;
  if(dst->deciamps<ride_min_da)ride_min_da=dst->deciamps;
  if(dst->deciamps>ride_max_da)ride_max_da=dst->deciamps;
  ride_turns|=1u<<dst->turn;ride_used++;
  ride_flags|=(dst->decivolts!=0)|((dst->deciamps<0)<<1)|((dst->deciamps>0)<<2);
 }
 if(now-stamp>180){ride_mode=0;__atomic_store_n(&ride_forecast,0,__ATOMIC_RELAXED);}
 return ride_mode!=0;
}
#endif
static void dashboard_present(lv_timer_t *timer)
{
#ifdef DASHBOARD_THEME_HTTP
    if(wifi_busy){
        bms_ble_snapshot_t info;
        if(fd_ble_take(&info)){
            motor=info.motor;motor_bound=info.has_binding;
            if(motor_bound&&(!motor.motion_valid||motor.rpm))wifi_cancel=1;
        }
        return;
    }
#endif
    (void)timer;
#ifdef DASHBOARD_PCB1_2
    static bool backlight_enabled;
    if (!backlight_enabled && display_frames_sent() > splash_frames) {
        lcd_backlight_on();
        backlight_enabled = true;
#ifdef DASHBOARD_DUAL_PLAYER
        extern void tap_start(void);
#ifdef DASHBOARD_THEME_HTTP
#ifdef DASHBOARD_NATIVE
        if(native_id==1)
#else
        if(!theme_ready())
#endif
#endif
#ifdef WHOLE_OTA
        if(!theme_is_basic())
#endif
        tap_start();
#endif
#if defined(WHOLE_OTA) && !defined(DASHBOARD_DUAL_PLAYER)
        theme_report(TH_PASSED);
#endif
        LOGI("FIRST_HOME_FRAME sent, backlight=P24\r\n");
    }
#endif
#ifdef DASHBOARD_PCB1_2
    if (dashboard_sliding_to && dashboard_slide_cache_take_finished()) {
        lv_screen_load(dashboard_sliding_to);
    } else
#endif
    {
        present_page_request();
    }
#ifdef DASHBOARD_STARRY_FIVE
    /* The first-frame GPIO handoff must finish before PWM owns P24. */
    if (backlight_enabled) update_backlight(rtos_get_time());
#endif
    /* Only the slide itself is rendered here. BLE keeps running and
       its mailbox retains the latest snapshot until the slide ends. */
    if (dashboard_sliding_to) return;

    static bool telemetry_pending;
#if defined(DASHBOARD_STARRY) || defined(DASHBOARD_ART)
    static bool seen_ant, seen_fd, boot_decided, auto_demo;
#endif
    bms_ble_snapshot_t ble;
#ifdef DASHBOARD_DUAL_PLAYER
    extern void theme_scan_hint(unsigned);
    static bool scanning[2];
    bool was_scanning=scanning[0]||scanning[1];
#endif
    if (bms_ble_take(&ble)) {
#ifdef DASHBOARD_DUAL_PLAYER
        scanning[0]=ble.job==BMS_JOB_SCANNING;
#endif
#if defined(DASHBOARD_STARRY) || defined(DASHBOARD_ART)
        seen_ant = !ble.storage_error;
#endif
        bms_bluetooth_update(false, &ble);
        telemetry_pending = true;
        battery_bound = ble.has_binding;
        if (memcmp(&battery, &ble.sample, sizeof(battery))) {
            battery = ble.sample;
            bms_page_update(&battery);
#ifdef DASHBOARD_PCB1_2
            dashboard_slide_cache_invalidate_bms();
#endif
        }
    }
    if (fd_ble_take(&ble)) {
#ifdef DASHBOARD_DUAL_PLAYER
        scanning[1]=ble.job==BMS_JOB_SCANNING;
#endif
#if defined(DASHBOARD_STARRY) || defined(DASHBOARD_ART)
        seen_fd = !ble.storage_error;
#endif
        bms_bluetooth_update(true, &ble);
        telemetry_pending = true;
        motor_bound = ble.has_binding;
        motor = ble.motor;
    }
#ifdef DASHBOARD_DUAL_PLAYER
    bool busy=scanning[0]||scanning[1];
    if(busy!=was_scanning){
        theme_scan_hint(busy?12000:250);
        LOGI("DASH_SCAN busy=%u\r\n",(unsigned)busy);
    }
#endif
#if defined(DASHBOARD_STARRY) || defined(DASHBOARD_ART)
    /* Wait for stored bindings and the one-shot startup sweep. Never start
     * simulated readings on a bound dashboard, even if its link is down. */
    if (battery_bound || motor_bound) {
        boot_decided = true;
        if (auto_demo && dashboard_model_scenario(0)) auto_demo = false;
    } else if (
#ifdef DASHBOARD_NATIVE
               native_id&&
#endif
               !boot_decided && seen_ant && seen_fd && !dashboard_home_paused &&
               !hyperx_speedometer_starting()) {
        boot_decided = auto_demo = dashboard_model_boot_demo();
    }
#endif
    static bool last_soc;
    static uint32_t utility_at;
    uint32_t now = rtos_get_time();
    if (now - utility_at >= 150) {
        utility_at = now;
        dashboard_utility_update(&motor, &battery);
#if defined(DASHBOARD_ART) && !defined(DASHBOARD_KAIFENG)
        if (active_dashboard_page() == DASH_IMU)
            fc_imu_update(motor_bound && (!motor.motion_valid || motor.rpm != 0), false);
#endif
    }
#ifdef DASHBOARD_KAIFENG
    static uint32_t attitude_at;
    if (now - attitude_at >= 40 && active_dashboard_page() == DASH_IMU) {
        attitude_at = now;
        fc_imu_update(motor_bound && (!motor.motion_valid || motor.rpm != 0), false);
    }
#endif
    bool show_soc = display_soc();
    if (last_soc != show_soc) {
        last_soc = show_soc;
        telemetry_pending = true;
    }
    if (dashboard_home_paused) return;
    /* The demo producer sleeps indefinitely on a static dashboard.
       BLE must refresh and expire readings even with no new demo sample. */
    static dashboard_sample_t original;
    bool changed=dashboard_model_take(&original);
    dashboard_sample_t sample=original;
#ifdef THEME_BENCH
    static dashboard_sample_t test_sample;
    unsigned before=ride_used,old_mode=ride_mode;
    if(ride_sample(&test_sample)){
        sample=test_sample;
        changed=ride_used!=before;
    }else if(old_mode)changed=true;
#endif
    if (!changed && !telemetry_pending) return;
    telemetry_pending = false;
    if (sample.boot_demo && (battery_bound || motor_bound)) sample = (dashboard_sample_t){0};
    if (motor_bound) {
        hyperx_speedometer_set_speed_f(motor.motion_valid ? dashboard_kmh_from_rpm(motor.rpm) : -1.0f);
    } else hyperx_speedometer_set_speed_f(sample.deci_kmh / 10.0f);
    hyperx_speedometer_set_lights(sample.turn & 1,
        !sample.beam_on ? HYPERX_BEAM_OFF : sample.high_beam ? HYPERX_BEAM_HIGH : HYPERX_BEAM_LOW,
        sample.turn & 2);
    hyperx_speedometer_set_status(motor_bound && motor.motion_valid ? motor.gear :
#ifdef DASHBOARD_KAIFENG
                                  sample.boot_demo ? (sample.deci_kmh ? 2 : 0) :
#endif
                                  255,
#ifdef THEME_BENCH
                                  ride_mode ? (ride_mode==2 ? (int)ride_soc : -2) :
#endif
                                  show_soc ? (battery.count ? (int)battery.soc : -1) : -2);
    if (battery_bound) {
        hyperx_speedometer_set_power(battery.count != 0, (battery.pack_mv + 50) / 100,
                                     battery.count != 0, battery.deciamps);
    } else if (motor_bound) {
        hyperx_speedometer_set_power(motor.voltage_valid, motor.decivolts, false, 0);
    } else {
        hyperx_speedometer_set_power(sample.power_valid, sample.decivolts,
                                     sample.power_valid, sample.deciamps);
    }
    ++dashboard_samples_shown;
}

#ifdef DASHBOARD_DUAL_PLAYER
beken_mutex_t tap_guard;
static unsigned tap_waiter;
unsigned tap_sent(void){return display_frames_sent();}
static volatile uint32_t s_frames = 0;
bool tap_bus_idle(void){return !__atomic_load_n(&tap_waiter,__ATOMIC_ACQUIRE)&&display_frames_sent()>=s_frames;}
#else
static uint32_t s_frames = 0;
#endif

#ifdef DASHBOARD_KAIFENG_NOR
/* Called under the display lock. The QSPI completion task runs independently. */
void kf_wait_splash_frame(void)
{
    for (unsigned i = 0; i < 40 && display_frames_sent() < s_frames; ++i)
        rtos_delay_milliseconds(2);
}
#endif

void wb5e_fps_tick(frame_buffer_t *frame)
{
#ifdef DASHBOARD_DUAL_PLAYER
    __atomic_store_n(&tap_waiter,1,__ATOMIC_RELEASE);
    if(tap_guard)rtos_lock_mutex(&tap_guard);
#endif
    s_frames++;
#ifdef DASHBOARD_DUAL_PLAYER
    if(tap_guard)rtos_unlock_mutex(&tap_guard);
    __atomic_store_n(&tap_waiter,0,__ATOMIC_RELEASE);
#endif
#ifdef DASHBOARD_PCB1_2
    if (measure_slide && dashboard_slide_cache_moving()) {
        extern void wb5e_measure_slide(frame_buffer_t *, uint32_t);
        wb5e_measure_slide(frame, slide_requested_ms);
        measure_slide = false;
    }
#endif
}

static uint32_t s_flush_ms_sum = 0, s_flush_cnt = 0;

void wb5e_flush_stat(uint32_t ms)
{
    s_flush_ms_sum += ms;
    s_flush_cnt++;
}

#if LV_USE_PERF_MONITOR
extern void wb5e_profile_dump(void);
extern void wb5e_qspi_probe_dump(void);

static void fps_timer_cb(lv_timer_t *t)
{
    static uint32_t last_tick;
    static uint32_t last_render, last_sent, last_ms;
    uint32_t now = lv_tick_get(), sent, total_ms, max_ms;
    wb5e_qspi_stats(&sent, &total_ms, &max_ms);
    if (last_tick) {
        uint32_t elapsed = now - last_tick;
        uint32_t n = sent - last_sent;
        LOGI("DISPLAY ap_core=%d render=%u.%u fps sent=%u.%u fps dma_avg=%u us dma_max=%u ms\r\n",
             rtos_get_core_id() - CPU_ID_OFFSET,
             (unsigned)((s_frames - last_render) * 1000 / elapsed),
             (unsigned)((s_frames - last_render) * 10000 / elapsed % 10),
             (unsigned)(n * 1000 / elapsed), (unsigned)(n * 10000 / elapsed % 10),
             (unsigned)(n ? (total_ms - last_ms) * 1000 / n : 0), (unsigned)max_ms);
    }
    last_tick = now; last_render = s_frames; last_sent = sent; last_ms = total_ms;
    wb5e_profile_dump();
    wb5e_qspi_probe_dump();
}
#endif

#ifdef DASHBOARD_KAIFENG_NOR
/* Snapshot the same free list used by frame_buffer_display_malloc. The
 * separate RTOS PSRAM heap does not include these display allocations. */
static void dashboard_psram_status(void)
{
    extern fb_mem_heap_t frame_mem_heap;
    uint32_t free_bytes = 0, largest = 0;
    GLOBAL_INT_DECLARATION();
    GLOBAL_INT_DISABLE();
    for (const struct fb_block_free *block = frame_mem_heap.heap[PSRAM_HEAP_YUV];
         block; block = block->next) {
        free_bytes += block->free_size;
        if (block->free_size > largest) largest = block->free_size;
    }
    GLOBAL_INT_RESTORE();
    LOGI("KF_PSRAM display_total=%u free=%u largest=%u heap_total=%u free=%u min=%u\r\n",
         (unsigned)frame_mem_heap.heap_size[PSRAM_HEAP_YUV], (unsigned)free_bytes,
         (unsigned)largest, (unsigned)rtos_get_psram_total_heap_size(),
         (unsigned)rtos_get_psram_free_heap_size(), (unsigned)rtos_get_psram_minimum_free_heap_size());
}
#endif

#ifdef THEME_BENCH
extern void bg_hz_cmd(char*,int,int,char**);
extern void tap_cmd(char*,int,int,char**);
#endif
static void dashboard_frames_cmd(char *out, int out_len, int argc, char **argv)
{
    /* A one-shot reading for bench checks, without a persistent LVGL overlay. */
#if LV_USE_PERF_MONITOR
    const unsigned monitor = 1;
#else
    const unsigned monitor = 0;
#endif
#ifdef DASHBOARD_KAIFENG_NOR
    dashboard_psram_status();
#endif
    LOGI("DASH_FRAMES sent=%u perf_monitor=%u\r\n", (unsigned)display_frames_sent(), monitor);
}

static void build_ui(void)
{
    lv_obj_t *scr = lv_screen_active();
    dashboard_pages[DASH_HOME - 1] = scr;
    lv_obj_add_event_cb(scr, dashboard_screen_loaded, LV_EVENT_SCREEN_LOADED, NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x050609), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

#ifdef DASHBOARD_KAIFENG
    kf_navigation(request_page, dashboard_wheel_press);
#endif
    hyperx_speedometer_create(scr);
    bms_bluetooth_home_icon_create(scr);

    lv_timer_create(dashboard_present, 4, NULL);
#ifdef DASHBOARD_PCB1_2
    lv_timer_create(prepare_neighbor, 250, NULL);
#endif
#if LV_USE_PERF_MONITOR
    lv_timer_create(fps_timer_cb, 2000, NULL);
#endif
    LOGI("hyperx ui built: one-shot startup, then dashboard\r\n");
}

/* ================= 启动 ================= */
static void touch_status_cmd(char *out, int out_len, int argc, char **argv)
{
    cst816_touch_log_status();
}

static void frame_sync_cmd(char *out, int out_len, int argc, char **argv)
{
    extern volatile uint32_t wb5e_sync_dirty;
    if (argc != 2 || (os_strcmp(argv[1], "0") && os_strcmp(argv[1], "1"))) return;
    lv_vendor_disp_lock();
    wb5e_sync_dirty = argv[1][0] - '0';
    lv_vendor_disp_unlock();
    LOGI("FRAME_SYNC dirty=%u\r\n", wb5e_sync_dirty);
}
static void frame_verify_cmd(char *out, int out_len, int argc, char **argv)
{
    extern void wb5e_sync_verify_start(void);
    lv_vendor_disp_lock();
    wb5e_sync_verify_start();
    lv_vendor_disp_unlock();
    LOGI("SYNC_VERIFY starting 320 complete-frame comparisons\r\n");
}
static void demo_speed_cmd(char *out, int out_len, int argc, char **argv)
{
    if (argc != 2) return;
    uint32_t speed = !os_strcmp(argv[1], "1") ? 1 : !os_strcmp(argv[1], "2") ? 2 :
        !os_strcmp(argv[1], "4") ? 4 : !os_strcmp(argv[1], "8") ? 8 : !os_strcmp(argv[1], "16") ? 16 : 0;
    if (!speed) return;
    if (!dashboard_model_demo_speed(speed)) LOGE("Dashboard command queue unavailable or full\r\n");
}

static void dashboard_test_cmd(char *out, int out_len, int argc, char **argv)
{
    if (argc != 2 || argv[1][0] < '0' || argv[1][0] > '4' || argv[1][1]) return;
    if (!dashboard_model_scenario(argv[1][0] - '0')) LOGE("Dashboard command queue unavailable or full\r\n");
}

static void dashboard_page_cmd(char *out, int out_len, int argc, char **argv)
{
    if (argc != 2 || argv[1][0] < '1' || argv[1][0] > '0' + DASH_TOTAL || argv[1][1]) return;
    request_page(argv[1][0] - '0', "cli");
}

static void dashboard_swipe_cmd(char *out, int out_len, int argc, char **argv)
{
    if (argc != 2) return;
    if (!os_strcmp(argv[1], "left")) request_swipe(1, "cli_swipe");
    else if (!os_strcmp(argv[1], "right")) request_swipe(-1, "cli_swipe");
}

#ifdef DASHBOARD_PCB1_2
static void imu_status_cmd(char *out, int out_len, int argc, char **argv)
{
#ifdef DASHBOARD_KAIFENG
    lv_vendor_disp_lock();
    if (active_dashboard_page() == DASH_IMU) kf_imu_status();
    lv_vendor_disp_unlock();
#endif
    sc7a20_sample_t s;
    bool fresh = sc7a20_latest(&s);
    LOGI("IMU fresh=%u x_mg=%d y_mg=%d z_mg=%d samples=%u errors=%u age_ms=%u\r\n",
         (unsigned)fresh, s.x_mg, s.y_mg, s.z_mg, (unsigned)s.samples, (unsigned)s.errors,
         (unsigned)(rtos_get_time() - s.timestamp_ms));
}

static void ambient_status_cmd(char *out, int out_len, int argc, char **argv)
{
    veml7700_sample_t light;
    bool fresh = veml7700_latest(&light);
    LOGI("ALS fresh=%u raw=%u filtered=%u samples=%u errors=%u age_ms=%u\r\n",
         (unsigned)fresh, (unsigned)light.raw, (unsigned)light.filtered,
         (unsigned)light.samples, (unsigned)light.errors,
         light.samples ? (unsigned)(rtos_get_time() - light.timestamp_ms) : 0u);
#ifdef DASHBOARD_STARRY_FIVE
    LOGI("BACKLIGHT setting=%u applied=%u gpio_alt=%u target=%u sensitivity=%u\r\n", star_light(),
         __atomic_load_n(&backlight_applied, __ATOMIC_RELAXED),
         (bk_gpio_get_value(LCD_BL_PIN) >> 6) & 1u,
         __atomic_load_n(&backlight_target, __ATOMIC_RELAXED), star_light_sensitivity() + 1);
#endif
}

/* Exercise the same queue and focus handling as the physical encoder.
 * dash_swipe intentionally bypasses widget focus. */
static void dashboard_wheel_cmd(char *out, int out_len, int argc, char **argv)
{
    if (argc != 2) return;
    if (!os_strcmp(argv[1], "next")) dashboard_wheel_step(1);
    else if (!os_strcmp(argv[1], "prev")) dashboard_wheel_step(-1);
    else if (!os_strcmp(argv[1], "press")) dashboard_wheel_press(100);
    else if (!os_strcmp(argv[1], "hold")) dashboard_wheel_press(800);
}
#endif

static void fd_scan_cmd(char *out, int out_len, int argc, char **argv)
{
#ifdef DASHBOARD_DUAL_PLAYER
    extern void theme_scan_hint(unsigned);
    if(argc==1)theme_scan_hint(1000);
#endif
    if (argc == 1 && !fd_ble_request(BMS_BLE_SCAN, NULL)) LOGE("FD scan queue unavailable\r\n");
}

static void ant_scan_cmd(char *out, int out_len, int argc, char **argv)
{
#ifdef DASHBOARD_DUAL_PLAYER
    extern void theme_scan_hint(unsigned);
    if(argc==1)theme_scan_hint(1000);
#endif
    if (argc == 1 && !bms_ble_request(BMS_BLE_SCAN, NULL)) LOGE("ANT scan queue unavailable\r\n");
}

static const struct cli_command qspi_probe_commands[] = {
#ifdef THEME_BENCH
    {"bg_hz","bg_hz [30|36|40|45|60]",bg_hz_cmd},
    {"tap","tap [1-12|15|17-27|32-36|40-91] (9 CPU2, 25 moon, 27 moon + small stars, 35 uncapped moon)",tap_cmd},
#endif
    {"dash_frames", "dash_frames", dashboard_frames_cmd},
#ifdef DASHBOARD_PCB1_2
    {"dash_wheel", "dash_wheel prev|next|press|hold", dashboard_wheel_cmd},
    {"imu_status", "imu_status", imu_status_cmd},
    {"ambient_status", "ambient_status", ambient_status_cmd},
#endif
    {"fd_scan", "fd_scan", fd_scan_cmd},
    {"ant_scan", "ant_scan", ant_scan_cmd},
    {"touch_status", "touch_status", touch_status_cmd},
#ifdef DASHBOARD_KAIFENG
    {"dash_page", "dash_page 1(home)|2(BMS)|3(ANT)|4(FD)|5(temp)|6(display)|7(tilt)|8(vent)", dashboard_page_cmd},
#else
    {"dash_page", "dash_page 1(dashboard)|2(BMS)|3(Bluetooth settings)|4(FarDriver)|5(temperature)|6(settings)", dashboard_page_cmd},
#endif
    {"dash_swipe", "dash_swipe left|right", dashboard_swipe_cmd},
    {"demo_speed", "demo_speed 1|2|4|8|16", demo_speed_cmd},
    {"dash_test", "dash_test 0(clear)|1(left low)|2(right high)|3(hazard)|4(random)", dashboard_test_cmd},
    {"frame_sync", "frame_sync 0|1", frame_sync_cmd},
    {"frame_verify", "frame_verify", frame_verify_cmd},
};
extern void bk_psram_frame_buffer_init(void);

static void wb5e_start(void)
{
    lv_vnd_config_t cfg = {0};

#ifdef DASHBOARD_PCB1_2
    pcb1_2_panel = lcd_device_st77916;
    pcb1_2_qspi = *lcd_device_st77916.qspi;
    pcb1_2_qspi.clk = LCD_QSPI_80M;
    pcb1_2_panel.qspi = &pcb1_2_qspi;
    qspi_ctlr_config.lcd_device = &pcb1_2_panel;
    gpio_dev_unmap(LCD_BL_PIN);
    bk_gpio_disable_output(LCD_BL_PIN);
    cfg.rotation = ROTATE_NONE;
    LOGI("PCB1_2 LCD QSPI1 %u MHz, reset=P8, backlight=P24, rotation=0\r\n",
         (unsigned)pcb1_2_qspi.clk);
#else
    cfg.rotation = ROTATE_90;
#endif
    bk_psram_frame_buffer_init();

#if defined(DASHBOARD_BMS_NOR) && !defined(DASHBOARD_KAIFENG)
    if (!dashboard_font_assets_preload()) return;
#endif

    cfg.width  = qspi_ctlr_config.lcd_device->width;
    cfg.height = qspi_ctlr_config.lcd_device->height;
    cfg.render_mode = RENDER_PARTIAL_MODE;

    for (int i = 0; i < CONFIG_LVGL_FRAME_BUFFER_NUM; i++) {
        cfg.frame_buffer[i] = frame_buffer_display_malloc(cfg.width * cfg.height * sizeof(bk_color_t));
        if (!cfg.frame_buffer[i]) {
            LOGE("frame buffer malloc failed\r\n");
            return;
        }
    }

    if (bk_display_qspi_new(&cfg.handle, &qspi_ctlr_config) != AVDK_ERR_OK) {
        LOGE("qspi new failed\r\n");
        return;
    }
    lv_vendor_init(&cfg);
    if (bk_display_open(cfg.handle) != AVDK_ERR_OK) {
        LOGE("display open failed\r\n");
        return;
    }
#ifndef DASHBOARD_PCB1_2
    lcd_backlight_on();
#endif
#ifdef WHOLE_OTA
    if (ota_requested()) {
        lv_vendor_start();
        lcd_backlight_on();
        ota_start();
        return;
    }
#ifdef OTA_BASIC
    LOGI("OTA_FACTORY_READY v5\r\n");
#else
    LOGI("OTA_GUARD v5-R2 confirm=2 attempts=3\r\n");
    LOGI("OTA_THEME_READY v5 basic=%u\r\n",theme_is_basic());
#endif
#endif
#ifdef WHOLE_OTA
    if(!theme_is_basic()&&rtos_create_thread(NULL,BEKEN_DEFAULT_WORKER_PRIORITY,
        "theme_check",theme_monitor,4096,NULL)!=BK_OK){
        theme_fallback(TH_THREAD);return;
    }
#endif
    LOGI("display opened\r\n");

#if defined(DASHBOARD_BMS_NOR) && !defined(DASHBOARD_ART)
    if (!hyperx_assets_preload()) {
        lv_vendor_disp_lock();
        lv_obj_t *notice = lv_label_create(lv_screen_active());
        lv_label_set_text(notice, "Dashboard images unavailable");
        lv_obj_center(notice);
        lv_vendor_disp_unlock();
        lv_vendor_start();
        lcd_backlight_on();
        return;
    }
#endif

#ifdef DASHBOARD_KAIFENG_NOR
#ifdef DASHBOARD_THEME_HTTP
    if(recovery_pressed()){
        lv_vendor_start();lcd_backlight_on();safe_start();return;
    }
#endif
    lv_vendor_disp_lock();
    bool splash_ready = kf_boot_begin();
    lv_vendor_disp_unlock();
    if (!splash_ready) {
#ifdef DASHBOARD_THEME_HTTP
        lv_vendor_start();lcd_backlight_on();safe_start();
#endif
#ifdef WHOLE_OTA
        theme_report(TH_SPLASH);
#endif
        LOGE("KF splash allocation failed\r\n");
        return;
    }
    /* Show the first frame before starting SPI0. */
    lv_vendor_start();
    for (unsigned i = 0; i < 40 && !display_frames_sent(); ++i) rtos_delay_milliseconds(2);
    lcd_backlight_on();
    LOGI("KF_SPLASH sent=%u\r\n", (unsigned)display_frames_sent());
#ifdef DASHBOARD_THEME_HTTP
#ifdef DASHBOARD_NATIVE
    native_boot();
    if(!kf_boot_read()){safe_start();return;}
#else
    if (!read_theme_bank()||!kf_boot_read()){safe_start();return;}
#endif
#else
    if (!kf_boot_read()) {
#ifdef WHOLE_OTA
        theme_report(TH_BASE);
#endif
        return;
    }
#endif
#ifdef DASHBOARD_STARRY_FIVE
#ifdef WHOLE_OTA
    if(theme_is_basic())LOGI("DASH_THEME BASIC top=5 order=1,2,5,7,6 assets=internal\r\n");
    else
#endif
    LOGI("DASH_THEME %s top=5 order=1,2,5,7,6 assets=U2\r\n",star_theme_name());
#else
    LOGI("DASH_THEME kaifeng pages=8 imu_cli=7 vent_cli=8 assets=U2 vent_default=%u\r\n",VENT_DEFAULT);
#endif
#elif defined(DASHBOARD_KAIFENG)
    LOGI("DASH_THEME kaifeng pages=8 imu_cli=7 vent_cli=8 assets=embedded vent_default=%u\r\n",VENT_DEFAULT);
#elif defined(DASHBOARD_FUCHUN)
    LOGI("DASH_THEME fuchun pages=6 imu=7 assets=embedded\r\n");
#elif defined(DASHBOARD_STARRY)
    LOGI("DASH_THEME starry pages=6 icons=controller,bms lamps=overlay gear=text\r\n");
#endif
    dashboard_ntc_start();
    if (!dashboard_model_start()) LOGE("Dashboard compute task failed to start\r\n");
    if (!bms_ble_start()) {
        LOGE("BMS Bluetooth task failed to start\r\n");
        bms_bluetooth_unavailable();
    }
    if (rtos_init_queue(&page_commands, "dash_page", sizeof(dashboard_page_request_t),
                        DASH_PAGE_QUEUE_DEPTH) != BK_OK) {
        LOGE("Dashboard page queue init failed\r\n");
    }

    lv_vendor_disp_lock();
#ifdef DASHBOARD_KAIFENG_NOR
    kf_boot_finish();
    /* Count submitted frames, including a final splash still in flight. */
    splash_frames = s_frames;
#endif
    build_ui();
#ifdef DASHBOARD_PCB1_2
    if (!dashboard_slide_cache_init(lv_display_get_default())) LOGE("Could not allocate slide snapshots\r\n");
#endif
    cst816_touch_start(lv_display_get_default(), dashboard_swipe);
    lv_vendor_disp_unlock();

#if defined(DASHBOARD_BMS_NOR) && !defined(DASHBOARD_ART)
    bms_nor_prefetch_start();
#endif
#ifndef DASHBOARD_KAIFENG_NOR
    lv_vendor_start();
#endif
#ifdef DASHBOARD_PCB1_2
    wheel_set_press_callback(dashboard_wheel_press);
    if (page_commands && wheel_input_start(dashboard_wheel_step) != BK_OK) LOGE("wheel start failed\r\n");
#endif
    cli_register_commands(qspi_probe_commands, sizeof(qspi_probe_commands)/sizeof(qspi_probe_commands[0]));
    LOGI("lvgl started\r\n");
}

int main(void)
{
    bk_init();
    media_service_init();
    bk_pm_module_vote_psram_ctrl(PM_POWER_PSRAM_MODULE_NAME_LVGL_CODE_RUN, PM_POWER_MODULE_STATE_ON);

    wb5e_start();
    return 0;
}

void wb5e_log_flush_ms(uint32_t ms)
{
    LOGI("flush %u ms\r\n", (unsigned)ms);
}
