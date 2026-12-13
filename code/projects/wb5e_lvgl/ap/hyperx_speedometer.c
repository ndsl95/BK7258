/*
 * HyperX 圆屏 UI —— A/B 优化实验版
 *
 * UI_MODE 0：基线（整屏失效）
 * UI_MODE 1：方案A —— 只失效「光带变化扇形 + 指针旧/新包围盒」，光带仍实时绘制
 * UI_MODE 2：方案B —— 光带改成预渲染扇区贴图（40 段 × 4 km/h）切换，只失效指针包围盒
 *
 * 两种方案都保持基线的画面构成：底图 → 光带 → 指针 → 数字。
 */
#include "hyperx_speedometer.h"
#include "hyperx_assets.h"
#ifdef DASHBOARD_FUCHUN
#include "fuchun.h"
#endif
#include "ui_mode.h"
#if UI_MODE == 2
#include "hyperx_sectors.h"
#endif

#include <math.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#define DEG2RAD 0.01745329251994329577f

/* 表盘几何：与基线完全一致 */
#define CX      177
#define CY      170
#define R_OUT   188.0f /* 光带外沿（arc radius 157 + width/2 31） */
#define R_IN    126.0f
#define A_MIN   150.0f
#define KMH_MAX 160
#define ANG_PER_KMH 1.5f
#define TURN_BLINK_MS 350u

static lv_obj_t *root;
static lv_obj_t *dial;
static lv_obj_t *digits[3];
static lv_obj_t *gear_label;
static int display_percent = -2; /* -2 voltage mode, -1 missing SOC */
#if !defined(DASHBOARD_STARRY) && !defined(DASHBOARD_FUCHUN)
static lv_obj_t *status_panel;
#endif
static lv_obj_t *light_icons, *power_row, *voltage, *current;
static lv_timer_t *turn_timer;
static uint32_t turn_tick_start, turn_delay_ms;
static bool startup, turn_left, turn_right, turn_on;
static hyperx_beam_t beam_mode;
static float live_speed;
static int speed = 68;
static float speed_f = 68.0f;
static int shown_kmh = -1;
static float drawn_deg = A_MIN; /* 屏幕上当前画到的角度 */

/* 每一位数字上一次画的状态：只有变化的那一位才重新设 src / 位置 */
static int8_t d_cur[3] = {-1, -1, -1};
static int16_t d_x[3] = {-32768, -32768, -32768};
static bool d_vis[3] = {false, false, false};

static void draw_speed(float kmh);

#if UI_MODE == 2
static lv_obj_t *sector_obj[HX_SECTOR_COUNT];
static bool sector_on[HX_SECTOR_COUNT];
#endif

static void deleted(lv_event_t *event)
{
    lv_anim_delete(lv_event_get_target_obj(event), NULL);
    if (turn_timer) lv_timer_delete(turn_timer);
    turn_timer = NULL;
    root = NULL;
    dial = NULL;
}

static void icon_line(lv_layer_t *layer, int x, int y, int xx, int yy,
                      int width, uint32_t color)
{
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.p1.x = x;
    line.p1.y = y;
    line.p2.x = xx;
    line.p2.y = yy;
    line.width = width;
    line.color = lv_color_hex(color);
    lv_draw_line(layer, &line);
}

static void draw_turn(lv_layer_t *layer, int x, int y, int dir, bool lit)
{
#ifdef DASHBOARD_FUCHUN
    if (!lit) return;
    const uint32_t color = FC_JADE;
#else
    const uint32_t color = lit ? 0x42E87E : 0x30363B;
#endif
    lv_draw_triangle_dsc_t tip;
    lv_draw_triangle_dsc_init(&tip);
    tip.color = lv_color_hex(color);
    tip.p[0].x = x + dir * 12;
    tip.p[0].y = y;
    tip.p[1].x = x;
    tip.p[1].y = y - 9;
    tip.p[2].x = x;
    tip.p[2].y = y + 9;
    lv_draw_triangle(layer, &tip);
    icon_line(layer, x - dir * 11, y, x + dir, y, 8, color);
}

static void draw_lights(lv_event_t *event)
{
    lv_area_t area;
    lv_obj_get_coords(lv_event_get_target_obj(event), &area);
    lv_layer_t *layer = lv_event_get_layer(event);
    const int y = area.y1 + 17;
#ifdef DASHBOARD_FUCHUN
    draw_turn(layer, area.x1 + 12, y, -1, turn_left && turn_on);
    draw_turn(layer, area.x1 + 109, y, 1, turn_right && turn_on);
#else
    draw_turn(layer, area.x1 + 19, y, -1, turn_left && turn_on);
    draw_turn(layer, area.x1 + 137, y, 1, turn_right && turn_on);
#endif

    /* One telltale position: down-sloping low beams or level high beams. */
    const bool low = beam_mode == HYPERX_BEAM_LOW;
#ifdef DASHBOARD_FUCHUN
    if (beam_mode == HYPERX_BEAM_OFF) return;
    const uint32_t color = low ? FC_JADE : 0x104b88;
#else
    const uint32_t color = low ? 0x42E87E :
                           beam_mode == HYPERX_BEAM_HIGH ? 0x47A8FF : 0x30363B;
#endif
#ifdef DASHBOARD_FUCHUN
    const int x = area.x1 + 48;
#else
    const int x = area.x1 + 61;
#endif
    lv_draw_arc_dsc_t lens;
    lv_draw_arc_dsc_init(&lens);
    lens.center.x = x;
    lens.center.y = y;
    lens.radius = 11;
    lens.width = 2;
    lens.start_angle = 270;
    lens.end_angle = 450;
    lens.color = lv_color_hex(color);
    lv_draw_arc(layer, &lens);
    icon_line(layer, x, y - 10, x, y + 10, 2, color);
    for (int dy = -6; dy <= 6; dy += 6)
        icon_line(layer, x - 5, y + dy, x - 18, y + dy + (low ? 5 : 0), 2, color);
}

static void arm_turn_timer(uint32_t delay)
{
    if (!turn_timer) return;
    turn_tick_start = lv_tick_get();
    turn_delay_ms = delay;
    lv_timer_set_period(turn_timer, delay);
    lv_timer_reset(turn_timer);
    lv_timer_resume(turn_timer);
}

static void turn_tick(lv_timer_t *timer)
{
    turn_tick_start = lv_tick_get();
    if (turn_delay_ms != TURN_BLINK_MS) {
        turn_delay_ms = TURN_BLINK_MS;
        lv_timer_set_period(timer, TURN_BLINK_MS);
    }
    turn_on = !turn_on;
    lv_obj_invalidate(light_icons);
}

static void set_meter_text(lv_obj_t *label, bool valid, int value, char unit)
{
    char text[24];
    if (valid) {
        unsigned magnitude = (unsigned)(value < 0 ? -value : value);
        snprintf(text, sizeof(text), "%s%u.%u %c", value < 0 ? "-" : "",
                 magnitude / 10, magnitude % 10, unit);
    } else {
        snprintf(text, sizeof(text), "--.- %c", unit);
    }
    if (strcmp(lv_label_get_text(label), text) != 0) lv_label_set_text(label, text);
}

static lv_obj_t *meter_label(const char *text, int x, int y, int width,
                             const lv_font_t *font, uint32_t color)
{
    lv_obj_t *label = lv_label_create(power_row);
#ifdef DASHBOARD_FUCHUN
    lv_obj_remove_style_all(label);
#endif
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, width);
#ifdef DASHBOARD_FUCHUN
    lv_label_set_long_mode(label,LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_align(label,LV_TEXT_ALIGN_LEFT,0);
#else
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
#endif
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_label_set_text(label, text);
#ifdef DASHBOARD_FUCHUN
    fc_legible(label);
#endif
    return label;
}

static void startup_step(void *obj, int32_t ms)
{
    (void)obj;
    if (ms <= 180) draw_speed(0);
    else if (ms <= 720) draw_speed(KMH_MAX * (ms - 180) / 540.0f);
    else if (ms <= 1080) draw_speed(KMH_MAX * (1080 - ms) / 360.0f);
    else {
        draw_speed(0);
#if !defined(DASHBOARD_STARRY) && !defined(DASHBOARD_FUCHUN)
        lv_obj_remove_flag(status_panel, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_bg_opa(status_panel, (ms - 1080) * LV_OPA_COVER / 220, 0);
#endif
    }
}

bool hyperx_speedometer_starting(void)
{
    return startup;
}

static void startup_complete(lv_anim_t *anim)
{
    (void)anim;
    startup = false;
#if !defined(DASHBOARD_STARRY) && !defined(DASHBOARD_FUCHUN)
    lv_obj_set_style_bg_opa(status_panel, LV_OPA_COVER, 0);
    lv_obj_remove_flag(status_panel, LV_OBJ_FLAG_HIDDEN);
#endif
    lv_obj_remove_flag(light_icons, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(power_row, LV_OBJ_FLAG_HIDDEN);
    if (turn_left || turn_right) {
        turn_on = true;
        arm_turn_timer(TURN_BLINK_MS);
    }
    draw_speed(live_speed);
}

/* ---------------- 指针 ---------------- */
#ifndef DASHBOARD_FUCHUN
static void pointer_line(lv_layer_t *layer, int x, int y, float angle,
                         int inner, int outer, int width, uint32_t color, int opa)
{
    float c = cosf(angle), s = sinf(angle);
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.p1.x = x + lroundf(inner * c);
    line.p1.y = y + lroundf(inner * s);
    line.p2.x = x + lroundf(outer * c);
    line.p2.y = y + lroundf(outer * s);
    line.width = width;
    line.color = lv_color_hex(color);
    line.opa = opa;
    line.round_start = line.round_end = 1;
    lv_draw_line(layer, &line);
}

/* ---------------- 局部失效（仅 A/B 用） ---------------- */
#if UI_MODE != 0

static void area_join(lv_area_t *a, const lv_area_t *b)
{
    if (b->x1 > b->x2 || b->y1 > b->y2) return;
    a->x1 = LV_MIN(a->x1, b->x1);
    a->y1 = LV_MIN(a->y1, b->y1);
    a->x2 = LV_MAX(a->x2, b->x2);
    a->y2 = LV_MAX(a->y2, b->y2);
}

/* 圆环扇形 [a0,a1] 的包围盒：1° 采样外沿 + 跨 0/90/180/270 时补极值点 */
static void wedge_area(float a0, float a1, lv_area_t *out)
{
    if (a0 > a1) {
        float t = a0;
        a0 = a1;
        a1 = t;
    }
    if (a1 - a0 < 0.05f) {
        out->x1 = 1;
        out->y1 = 1;
        out->x2 = 0;
        out->y2 = 0;
        return;
    }

    int32_t x1 = 100000, y1 = 100000, x2 = -100000, y2 = -100000;

    const int n = (int)((a1 - a0) / 1.0f) + 2;
    for (int i = 0; i < n; ++i) {
        const float a = a0 + (a1 - a0) * (float)i / (float)(n - 1);
        const float r = a * DEG2RAD;
        const int32_t px = CX + (int32_t)lroundf(R_OUT * cosf(r));
        const int32_t py = CY + (int32_t)lroundf(R_OUT * sinf(r));
        if (px < x1) x1 = px;
        if (px > x2) x2 = px;
        if (py < y1) y1 = py;
        if (py > y2) y2 = py;
    }

    /* 扇形跨过坐标轴方向时，极值就在 0/90/180/270 上 */
    for (int k = 0; k < 4; ++k) {
        for (int wrap = -1; wrap <= 1; ++wrap) {
            const float a = 90.0f * (float)k + 360.0f * (float)wrap;
            if (a < a0 || a > a1) continue;
            const float r = a * DEG2RAD;
            const int32_t px = CX + (int32_t)lroundf(R_OUT * cosf(r));
            const int32_t py = CY + (int32_t)lroundf(R_OUT * sinf(r));
            if (px < x1) x1 = px;
            if (px > x2) x2 = px;
            if (py < y1) y1 = py;
            if (py > y2) y2 = py;
        }
    }

    out->x1 = x1 - 2;
    out->y1 = y1 - 2;
    out->x2 = x2 + 2;
    out->y2 = y2 + 2;
}

/* 指针包围盒（含 14px 笔宽与圆头，内端 96-7、外端 152+7） */
static void pointer_area(float deg, lv_area_t *out)
{
    const float r = deg * DEG2RAD;
    const int32_t ax = CX + (int32_t)lroundf(88.0f * cosf(r));
    const int32_t ay = CY + (int32_t)lroundf(88.0f * sinf(r));
    const int32_t bx = CX + (int32_t)lroundf(161.0f * cosf(r));
    const int32_t by = CY + (int32_t)lroundf(161.0f * sinf(r));

    out->x1 = LV_MIN(ax, bx) - 2;
    out->y1 = LV_MIN(ay, by) - 2;
    out->x2 = LV_MAX(ax, bx) + 2;
    out->y2 = LV_MAX(ay, by) + 2;
}
#endif

/* ---------------- 绘制 ---------------- */
static void draw_dial(lv_event_t *event)
{
    lv_obj_t *obj = lv_event_get_target_obj(event);
    lv_area_t area;
    lv_obj_get_coords(obj, &area);
    lv_layer_t *layer = lv_event_get_layer(event);
    const int cx = area.x1 + CX;
    const int cy = area.y1 + CY;
    const float degrees = A_MIN + ANG_PER_KMH * speed_f;

#if UI_MODE != 2
#if !UI_NO_BAND
    if (speed_f > 0.01f) {
        lv_draw_arc_dsc_t arc;
        lv_draw_arc_dsc_init(&arc);
        arc.center.x = cx;
        arc.center.y = cy;
        arc.radius = 157;
        arc.width = 62;
        arc.start_angle = 150;
        arc.end_angle = degrees;
        arc.img_src = &hyperx_illuminated;
        arc.rounded = 0;
        lv_draw_arc(layer, &arc);
    }
#endif
#endif

#if !UI_NO_POINTER
    const float radians = degrees * DEG2RAD;
#ifdef DASHBOARD_STARRY
    pointer_line(layer, cx, cy, radians, 96, 152, 14, 0xffa427, 35);
    pointer_line(layer, cx, cy, radians, 96, 152, 9, 0xffad26, 75);
    pointer_line(layer, cx, cy, radians, 96, 152, 6, 0xffb732, 160);
    pointer_line(layer, cx, cy, radians, 96, 153, 4, 0xffda65, 255);
    pointer_line(layer, cx, cy, radians, 96, 153, 2, 0xffffec, 255);
#else
    pointer_line(layer, cx, cy, radians, 96, 152, 1, 0xF51A24, 220);
    pointer_line(layer, cx, cy, radians, 115, 151, 14, 0xFF0000, 20);
    pointer_line(layer, cx, cy, radians, 114, 152, 10, 0xFF0000, 45);
    pointer_line(layer, cx, cy, radians, 113, 152, 7, 0xFF1020, 180);
    pointer_line(layer, cx, cy, radians, 113, 151, 4, 0xFF3838, 255);
    pointer_line(layer, cx, cy, radians, 114, 150, 2, 0xFFF9F6, 255);
#endif
#else
    (void)cx;
    (void)cy;
    (void)layer;
#endif
}

#else
static void draw_dial(lv_event_t *event)
{
    fc_speed_band(event);
}
#endif

static void update_digits(int kmh)
{
    if (kmh == shown_kmh) return;
    shown_kmh = kmh;

    char text[4];
    snprintf(text, sizeof(text), "%d", kmh);
#ifdef DASHBOARD_FUCHUN
    /* Leave the top of the bamboo scale clear of a third digit. */
    lv_obj_set_x(digits[0],kmh>=100?39:56);
    lv_label_set_text(digits[0],kmh<0?"--":text);
#else
    const int count = kmh < 0 ? 0 : (kmh >= 100) ? 3 : ((kmh >= 10) ? 2 : 1);
    int width = (count - 1) * 2;
    for (int i = 0; i < count; i++) width += hyperx_digits[text[i] - '0']->header.w;

    int x = CX - width / 2;
    for (int i = 0; i < 3; i++) {
        if (i < count) {
            const int d = text[i] - '0';
            if (!d_vis[i]) {
                lv_obj_remove_flag(digits[i], LV_OBJ_FLAG_HIDDEN);
                d_vis[i] = true;
            }
            if (d_cur[i] != d) {
                lv_image_set_src(digits[i], hyperx_digits[d]);
                d_cur[i] = (int8_t)d;
            }
            if (d_x[i] != x) {
                lv_obj_set_pos(digits[i], x, 157);
                d_x[i] = (int16_t)x;
            }
            x += hyperx_digits[d]->header.w + 2;
        } else if (d_vis[i]) {
            lv_obj_add_flag(digits[i], LV_OBJ_FLAG_HIDDEN);
            d_vis[i] = false;
        }
    }
#endif
}

#if UI_MODE == 2
static void update_sectors(int kmh)
{
    int lit = kmh / HX_SECTOR_KMH;
    if (lit > HX_SECTOR_COUNT) lit = HX_SECTOR_COUNT;
    for (int i = 0; i < HX_SECTOR_COUNT; i++) {
        const bool on = (i < lit);
        if (on == sector_on[i]) continue;
        sector_on[i] = on;
        if (on) lv_obj_remove_flag(sector_obj[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(sector_obj[i], LV_OBJ_FLAG_HIDDEN);
    }
}
#endif

/* ---------------- 对外接口 ---------------- */
void hyperx_speedometer_create(lv_obj_t *parent)
{
    if (!parent) parent = lv_screen_active();
    if (root) lv_obj_delete(root);
    root = lv_obj_create(parent);
    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, 360, 360);
    lv_obj_align(root, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(root, lv_color_hex(0), 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
    lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(root, deleted, LV_EVENT_DELETE, NULL);

#ifdef DASHBOARD_FUCHUN
    fc_art(root,42);
    fc_caption(root, 122, 132, 116, &lv_font_montserrat_14, FC_INK, "km/h");
#else
    lv_obj_t *background = lv_image_create(root);
    lv_image_set_src(background, &hyperx_backplate);
    lv_obj_set_pos(background, 0, 0);
#endif

#if UI_MODE == 2
    for (int i = 0; i < HX_SECTOR_COUNT; i++) {
        sector_obj[i] = lv_image_create(root);
        lv_image_set_src(sector_obj[i], hx_sectors[i].img);
        lv_obj_set_pos(sector_obj[i], hx_sectors[i].x, hx_sectors[i].y);
        lv_obj_add_flag(sector_obj[i], LV_OBJ_FLAG_HIDDEN);
        sector_on[i] = false;
    }
#endif

    dial = lv_obj_create(root);
    lv_obj_remove_style_all(dial);
    lv_obj_set_size(dial, 360, 360);
    lv_obj_set_pos(dial, 0, 0);
    lv_obj_remove_flag(dial, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(dial, draw_dial, LV_EVENT_DRAW_MAIN, NULL);

#ifdef DASHBOARD_FUCHUN
    digits[0] = fc_caption(root, 56, 82, 248, &fc_num86, FC_INK, "");
#else
    for (int i = 0; i < 3; i++) digits[i] = lv_image_create(root);
#endif

#if defined(DASHBOARD_STARRY) || defined(DASHBOARD_FUCHUN)
    /* The artwork has no logo to cover. Draw the telltales directly on it. */
    light_icons = lv_obj_create(root);
    lv_obj_remove_style_all(light_icons);
#ifdef DASHBOARD_FUCHUN
    lv_obj_set_pos(light_icons, FC_SIGNAL_X, 164);
#else
    lv_obj_set_pos(light_icons, CX - 78, 113);
#endif
#else
    /* The logo is part of the backplate; this inset replaces just that area. */
    status_panel = lv_obj_create(root);
    lv_obj_remove_style_all(status_panel);
    lv_obj_set_pos(status_panel, CX - 78, 113);
    lv_obj_set_size(status_panel, 156, 35);
    lv_obj_set_style_radius(status_panel, 12, 0);
    lv_obj_set_style_bg_color(status_panel, lv_color_hex(0x101215), 0);
    lv_obj_remove_flag(status_panel, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(status_panel, LV_OBJ_FLAG_HIDDEN);

    light_icons = lv_obj_create(status_panel);
    lv_obj_remove_style_all(light_icons);
    lv_obj_set_pos(light_icons, 0, 0);
#endif
#ifdef DASHBOARD_FUCHUN
    lv_obj_set_size(light_icons, 122, 35);
#else
    lv_obj_set_size(light_icons, 156, 35);
#endif
    lv_obj_remove_flag(light_icons, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(light_icons, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(light_icons, draw_lights, LV_EVENT_DRAW_MAIN, NULL);

#if defined(DASHBOARD_STARRY) || defined(DASHBOARD_FUCHUN)
#ifdef DASHBOARD_FUCHUN
    const uint32_t meter_color = FC_INK;
#else
    const uint32_t meter_color = 0xfff1c5;
#endif
    gear_label = lv_label_create(light_icons);
    lv_obj_remove_style_all(gear_label);
    lv_obj_set_size(gear_label, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_text_color(gear_label, lv_color_hex(meter_color), 0);
#ifdef DASHBOARD_FUCHUN
    lv_obj_align(gear_label, LV_ALIGN_CENTER, 17, 0);
    fc_legible(gear_label);
#else
    lv_obj_align(gear_label, LV_ALIGN_CENTER, 20, 0);
#endif
#else
    lv_obj_t *badge = lv_obj_create(light_icons);
    lv_obj_remove_style_all(badge);
    lv_obj_remove_flag(badge, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(badge, 84, 5);
    lv_obj_set_size(badge, 29, 25);
    lv_obj_set_style_radius(badge, 6, 0);
    lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(badge, 1, 0);
    lv_obj_set_style_bg_color(badge, lv_color_hex(0x251416), 0);
    lv_obj_set_style_border_color(badge, lv_color_hex(0xf04451), 0);
    const uint32_t meter_color = 0xF3F4F6;
    gear_label = lv_label_create(badge);
    lv_obj_set_style_text_color(gear_label, lv_color_white(), 0);
    lv_obj_center(gear_label);
#endif
#ifdef DASHBOARD_FUCHUN
    lv_obj_set_style_text_font(gear_label,&fc_num24,0);
#else
    lv_obj_set_style_text_font(gear_label, &lv_font_montserrat_20, 0);
#endif
    lv_label_set_text_static(gear_label, "--");

    power_row = lv_obj_create(root);
    lv_obj_remove_style_all(power_row);
#ifdef DASHBOARD_FUCHUN
    lv_obj_set_pos(power_row, FC_SIGNAL_X, 194);
#else
    lv_obj_set_pos(power_row, CX - 93, 278);
    lv_obj_set_size(power_row, 186, 26);
#endif
    lv_obj_remove_flag(power_row, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(power_row, LV_OBJ_FLAG_HIDDEN);
#ifdef DASHBOARD_FUCHUN
    lv_obj_set_size(power_row, 120, 50);
    voltage = meter_label("--.- V", 0, 0, 120, &fc_num24, meter_color);
    current = meter_label("--.- A", 0, 25, 120, &fc_num24, meter_color);
#else
    voltage = meter_label("--.- V", 0, 0, 92, &lv_font_montserrat_20, meter_color);
    current = meter_label("--.- A", 83, 0, 103, &lv_font_montserrat_20, meter_color);

#endif
    startup = true;
    turn_left = turn_right = turn_on = false;
    beam_mode = HYPERX_BEAM_OFF;
    turn_timer = lv_timer_create(turn_tick, TURN_BLINK_MS, NULL);
    if (turn_timer) lv_timer_pause(turn_timer);
    live_speed = 0;
    drawn_deg = A_MIN;
    shown_kmh = -1;
    for (int i = 0; i < 3; i++) {
        d_cur[i] = -1;
        d_x[i] = -32768;
        d_vis[i] = false;
    }
    draw_speed(0);

    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, root);
    lv_anim_set_values(&anim, 0, 1300);
    lv_anim_set_duration(&anim, 1300);
    lv_anim_set_exec_cb(&anim, startup_step);
    lv_anim_set_completed_cb(&anim, startup_complete);
    lv_anim_start(&anim);
}

void hyperx_speedometer_pause_animations(bool pause)
{
    if (!root) return;

    lv_anim_t *sweep = lv_anim_get(root, startup_step);
    if (sweep) {
        if (pause) lv_anim_pause(sweep);
        else lv_anim_resume(sweep);
    }
    if (turn_timer) {
        if (pause && !lv_timer_get_paused(turn_timer)) {
            uint32_t elapsed = lv_tick_elaps(turn_tick_start);
            turn_delay_ms = elapsed < turn_delay_ms ? turn_delay_ms - elapsed : 1;
            lv_timer_pause(turn_timer);
        } else if (!pause && !startup && (turn_left || turn_right)) {
            arm_turn_timer(turn_delay_ms);
        }
    }
}

void hyperx_speedometer_set_lights(bool left, hyperx_beam_t beam, bool right)
{
    if (!root || (turn_left == left && turn_right == right && beam_mode == beam)) return;
    const bool new_turn = (left && !turn_left) || (right && !turn_right);
    turn_left = left;
    turn_right = right;
    beam_mode = beam;
    if (!startup && new_turn) {
        turn_on = true;
        arm_turn_timer(TURN_BLINK_MS);
    } else if (!left && !right) {
        turn_on = false;
        if (turn_timer) lv_timer_pause(turn_timer);
    }
    lv_obj_invalidate(light_icons);
}

void hyperx_speedometer_set_status(uint8_t gear, int soc)
{
    const char *text = gear < 4 ? (const char *[]){"P","1","2","3"}[gear] : "--";
    if (strcmp(lv_label_get_text(gear_label), text)) lv_label_set_text_static(gear_label, text);
    display_percent = soc;
}

void hyperx_speedometer_set_power(bool voltage_valid, uint16_t decivolts,
                                 bool current_valid, int16_t deciamps)
{
    if (!root) return;
    if (display_percent == -2) set_meter_text(voltage, voltage_valid, decivolts, 'V');
    else {
        char text[16] = "-- %";
        if (display_percent >= 0) snprintf(text, sizeof(text), "%d %%", display_percent);
        if (strcmp(lv_label_get_text(voltage), text)) lv_label_set_text(voltage, text);
    }
    set_meter_text(current, current_valid, deciamps, 'A');
}

static void draw_speed(float kmh)
{
    if (!root) return;
    bool unavailable = kmh < 0.0f;
    if (unavailable) kmh = 0.0f;
    if (kmh > (float)KMH_MAX) kmh = (float)KMH_MAX;

    const float deg = A_MIN + ANG_PER_KMH * kmh;
    const int kmh_i = (int)lroundf(kmh);

#if UI_MODE == 0 || defined(DASHBOARD_FUCHUN)
    speed_f = kmh;
    speed = kmh_i;
#if !UI_NO_DIGITS
    update_digits(unavailable ? -2 : kmh_i);
#endif
#ifdef DASHBOARD_FUCHUN
    fc_band_update(dial,kmh_i,KMH_MAX);
#else
    lv_obj_invalidate(dial);
#endif
#else
    if (fabsf(deg - drawn_deg) > 0.01f) {
        lv_area_t u, t;
        pointer_area(drawn_deg, &u);
        pointer_area(deg, &t);
        area_join(&u, &t);
#if UI_MODE == 1 && !UI_NO_BAND
        wedge_area(drawn_deg, deg, &t);
        area_join(&u, &t);
#endif
        /* 三个变化区并成一个包围盒：LVGL 每多一个失效区就要多走一遍刷新流程 */
        lv_obj_invalidate_area(dial, &u);
        drawn_deg = deg;
    }
    speed_f = kmh;
    speed = kmh_i;
#if !UI_NO_DIGITS
    update_digits(unavailable ? -2 : kmh_i);
#endif
#if UI_MODE == 2 && !UI_NO_BAND
    update_sectors(kmh_i);
#endif
#endif
}

void hyperx_speedometer_set_speed_f(float kmh)
{
    if (!root || !isfinite(kmh)) return;
    live_speed = kmh;
    if (!startup) draw_speed(kmh);
}

void hyperx_speedometer_set_speed(int kmh)
{
    hyperx_speedometer_set_speed_f((float)kmh);
}
