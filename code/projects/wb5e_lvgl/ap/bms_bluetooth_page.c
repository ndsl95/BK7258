#include "bms_bluetooth_page.h"
#ifndef DASHBOARD_KAIFENG
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(bms_font_11);
LV_FONT_DECLARE(bms_font_13);
LV_FONT_DECLARE(bms_font_19);
LV_FONT_DECLARE(extra_font_13);

#ifdef DASHBOARD_FUCHUN
#include "fuchun.h"
#define WHITE FC_INK
#define MUTED 0x514738
#define BLUE FC_SEAL
#define PANEL_FILL FC_PAPER
#define PANEL_EDGE FC_EDGE
#elif defined(DASHBOARD_STARRY)
#define WHITE 0xfff1c5
#define MUTED 0xd5e2f0
#define BLUE 0xffda86
#define PANEL_FILL 0x0c203b
#define PANEL_EDGE 0xbd975c
LV_ATTRIBUTE_MEM_ALIGN static const uint8_t sky_pixels[] = {
#include "starry_shared.inc"
};
_Static_assert(sizeof(sky_pixels) == 1024 + 360 * 360, "Invalid shared artwork");
static const lv_image_dsc_t sky_image = {
    .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_I8,
                .w = 360, .h = 360, .stride = 360 },
    .data_size = sizeof(sky_pixels), .data = sky_pixels,
};
#else
#define WHITE 0xeaf0f6
#define MUTED 0xa7b7c8
#define BLUE 0x8adbf3
#define PANEL_FILL 0x141b24
#define PANEL_EDGE 0x303c49
#endif

typedef enum { SETTINGS, SCAN, CONFIRM_BIND, WAIT_BIND, BIND_ERROR,
               CONFIRM_UNBIND, WAIT_UNBIND, UNBIND_ERROR } view_t;
typedef enum { BTN_SEARCH, BTN_BACK, BTN_CHOOSE, BTN_BIND, BTN_UNBIND, BTN_FORGET,
               BTN_RETRY, BTN_PREV, BTN_NEXT, BTN_RESULTS, BTN_PAGE } button_t;
typedef enum { DRAW_BT, DRAW_SEARCH, DRAW_BMS, DRAW_MOTOR } glyph_t;

typedef struct {
    bms_ble_snapshot_t current;
    bms_ble_peer_t candidate;
    lv_obj_t *screen, *body, *status_note;
#ifdef DASHBOARD_FUCHUN
    lv_obj_t *rpm, *gauge;
#endif
    view_t view;
    unsigned result_offset;
    bool submitting, queue_error;
    uint32_t page_revision;
    lv_obj_t *choices[8];
    unsigned choice_count, selected_choice;
    bool selecting;
} connection_page_t;
static connection_page_t pages_ui[2], *ui = &pages_ui[0];
static lv_obj_t *home_icon, *motor_icon;
static bms_page_navigate_t navigate_page;
static bool controller(void) { return ui == &pages_ui[1]; }

static bool request(bms_ble_action_t action, const bms_ble_peer_t *peer)
{
    return controller() ? fd_ble_request(action, peer) : bms_ble_request(action, peer);
}

static void show_selection(void)
{
    if (!ui->choice_count) return;
    lv_obj_set_style_outline_width(ui->choices[ui->selected_choice], ui->selecting ? 2 : 0, 0);
    ++ui->page_revision;
}

bool bms_bluetooth_wheel(bool fd, int step, bool long_press)
{
    ui = &pages_ui[fd];
    if (long_press) {
        ui->selecting = false;
        show_selection();
        bms_bluetooth_page_enter(controller());
        return true;
    }
    if (!ui->selecting && step) return false;
    /* Only let a turn escape focus when there is no other choice to reach. */
    if (step && ui->choice_count <= 1) {
        ui->selecting = false;
        show_selection();
        return false;
    }
    if (!ui->selecting) {
        if (!ui->choice_count) return true;
        ui->selecting = true;
        ui->selected_choice = 0;
        show_selection();
    } else if (ui->choice_count && step) {
        lv_obj_set_style_outline_width(ui->choices[ui->selected_choice], 0, 0);
        ui->selected_choice = (ui->selected_choice + ui->choice_count + step) % ui->choice_count;
        show_selection();
    } else if (ui->choice_count) {
        lv_obj_send_event(ui->choices[ui->selected_choice], LV_EVENT_CLICKED, NULL);
    }
    return true;
}

uint32_t bms_bluetooth_page_revision(bool fd)
{
    return pages_ui[fd].page_revision;
}

#ifdef DASHBOARD_FUCHUN
static const uint32_t link_colors[] = {0x52351e,0x813900,0x813900,0x00563b,FC_SEAL};
#else
static const uint32_t link_colors[] = {0xa1aebd, 0xffd08b, 0xffd08b, 0x62dfa4, 0xff7582};
#endif

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, int radius,
                     uint32_t fill, uint32_t stroke)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
#ifdef DASHBOARD_FUCHUN
    stroke=0;
    fill=FC_EDGE;
    lv_obj_set_style_bg_opa(o,h==1?LV_OPA_COVER:LV_OPA_TRANSP,0);
#elif defined(DASHBOARD_STARRY)
    if (fill == 0x141b24 || fill == 0x1c3c4b || fill == 0x161e28 || fill == 0x102931) {
        fill = fill == 0x1c3c4b ? 0x1d3551 : PANEL_FILL;
        if (stroke) stroke = PANEL_EDGE;
        lv_obj_set_style_bg_opa(o, 225, 0);
    } else if (fill == 0x912633 || fill == 0xad303e) fill = BLUE;
#endif
    lv_obj_set_style_bg_color(o, lv_color_hex(fill), 0);
    if (stroke) {
        lv_obj_set_style_border_width(o, 1, 0);
        lv_obj_set_style_border_color(o, lv_color_hex(stroke), 0);
    }
    return o;
}

static lv_obj_t *label(lv_obj_t *parent, int x, int y, int w, const lv_font_t *font,
                       uint32_t color, lv_text_align_t align, const char *text)
{
#ifdef DASHBOARD_FUCHUN
    if (color==0xff9aa4) color=FC_SEAL;
    if (color==0x62dfa4) color=FC_JADE;
#endif
    lv_obj_t *o = lv_label_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_width(o, w);
    lv_label_set_long_mode(o, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(o, font, 0);
    lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(o, align, 0);
    lv_label_set_text(o, text);
#ifdef DASHBOARD_FUCHUN
    fc_legible(o);
#endif
    return o;
}

static void stroke(lv_layer_t *layer, int x1, int y1, int x2, int y2, uint32_t color, unsigned width)
{
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.p1.x = x1; d.p1.y = y1; d.p2.x = x2; d.p2.y = y2;
    d.width = width;
    d.color = lv_color_hex(color);
    d.round_start = d.round_end = 1;
    lv_draw_line(layer, &d);
}

static void disc(lv_layer_t *layer, int x, int y, int r, uint32_t fill, uint32_t outline)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.radius = LV_RADIUS_CIRCLE;
    d.bg_color = lv_color_hex(fill);
    d.border_color = lv_color_hex(outline);
    d.border_width = outline ? 1 : 0;
    lv_area_t a = {x - r, y - r, x + r, y + r};
    lv_draw_rect(layer, &d, &a);
}

static void draw_device(lv_layer_t *layer, int x, int y, bool motor, uint32_t color)
{
#ifdef DASHBOARD_FUCHUN
    const uint32_t bg = FC_PAPER;
#else
    const uint32_t bg = 0x101519;
#endif
#ifndef DASHBOARD_FUCHUN
    disc(layer, x, y, 13, bg, color);
#endif
    --x;
    --y;
    lv_draw_rect_dsc_t body;
    lv_draw_rect_dsc_init(&body);
    body.radius = 2;
    body.bg_color = lv_color_hex(motor ? color : bg);
    if (motor) {
        /* Power controller: IC package with a lightning cutout. */
        for (int i = -4; i <= 4; i += 4) {
            stroke(layer, x + i, y - 9, x + i, y + 9, color, 2);
            stroke(layer, x - 9, y + i, x + 9, y + i, color, 2);
        }
        lv_area_t chip = {x - 6, y - 6, x + 6, y + 6};
        lv_draw_rect(layer, &body, &chip);
        stroke(layer, x + 2, y - 4, x - 2, y, bg, 2);
        stroke(layer, x - 2, y, x + 2, y, bg, 2);
        stroke(layer, x + 2, y, x - 2, y + 4, bg, 2);
    } else {
        /* The three cells identify the BMS, independent of actual SOC. */
#ifdef DASHBOARD_FUCHUN
        body.bg_opa=LV_OPA_TRANSP;
#endif
        body.border_color = lv_color_hex(color);
        body.border_width = 1;
        lv_area_t pack = {x - 8, y - 5, x + 7, y + 5};
        lv_draw_rect(layer, &body, &pack);
        stroke(layer, x + 9, y - 2, x + 9, y + 2, color, 2);
        for (int i = -4; i <= 4; i += 4)
            stroke(layer, x + i, y - 2, x + i, y + 2, color, 2);
    }
}

static void draw_glyph(lv_event_t *e)
{
    lv_obj_t *o = lv_event_get_target_obj(e);
    glyph_t glyph = (glyph_t)(uintptr_t)lv_event_get_user_data(e);
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    lv_layer_t *layer = lv_event_get_layer(e);
    int x = (a.x1 + a.x2) / 2, y = (a.y1 + a.y2) / 2;
    if (glyph == DRAW_SEARCH) {
        disc(layer, x - 2, y - 2, 5, 0x214453, WHITE);
        stroke(layer, x + 2, y + 2, x + 7, y + 7, WHITE, 1);
        return;
    }
    if (glyph == DRAW_BT) {
#ifdef DASHBOARD_FUCHUN
        if (lv_area_get_width(&a)>=38) {
            uint32_t ink=FC_INK;
            stroke(layer,x,y-16,x,y+16,ink,3);
            stroke(layer,x,y-16,x+8,y-8,ink,3);
            stroke(layer,x+8,y-8,x-9,y+9,ink,3);
            stroke(layer,x-9,y-9,x+8,y+8,ink,3);
            stroke(layer,x+8,y+8,x,y+16,ink,3);
            return;
        }
#endif
        stroke(layer, x, y - 9, x, y + 9, BLUE, 1);
        stroke(layer, x, y - 9, x + 4, y - 4, BLUE, 1);
        stroke(layer, x + 4, y - 4, x - 4, y + 4, BLUE, 1);
        stroke(layer, x - 4, y - 4, x + 4, y + 4, BLUE, 1);
        stroke(layer, x + 4, y + 4, x, y + 9, BLUE, 1);
        return;
    }
    bool motor = glyph == DRAW_MOTOR;
    bms_link_state_t state = pages_ui[motor].current.state;
#ifdef DASHBOARD_FUCHUN
    /* Only a live link is green. The badge distinguishes retry from offline. */
    const uint32_t color = state == BMS_LINK_ONLINE ? 0x007346 : 0xc32916;
    /* Glyph edge only, so that reeds remain visible between indicators. */
    draw_device(layer,x-1,y,motor,FC_PAPER);
    draw_device(layer,x+1,y,motor,FC_PAPER);
    draw_device(layer,x,y-1,motor,FC_PAPER);
    draw_device(layer,x,y+1,motor,FC_PAPER);
#else
    const uint32_t color = link_colors[state];
#endif
    draw_device(layer, x, y, motor, color);
    x += 10; y += 9;
#ifdef DASHBOARD_FUCHUN
    const uint32_t mark = FC_PAPER;
    disc(layer, x, y, 6, color, mark);
#else
    if (state == BMS_LINK_UNBOUND) return;
    disc(layer, x, y, 5, color, 0);
    const uint32_t mark = 0x111519;
#endif
    if (state == BMS_LINK_ONLINE) {
        stroke(layer, x - 2, y, x, y + 2, mark, 1);
        stroke(layer, x, y + 2, x + 3, y - 2, mark, 1);
    } else if (state == BMS_LINK_FAILED || state == BMS_LINK_UNBOUND) {
        stroke(layer, x - 2, y - 2, x + 2, y + 2, mark, 1);
        stroke(layer, x - 2, y + 2, x + 2, y - 2, mark, 1);
    } else disc(layer, x, y, 1, mark, 0);
}

static lv_obj_t *glyph(lv_obj_t *parent, int x, int y, int w, int h, glyph_t kind, bool tile)
{
    lv_obj_t *o = box(parent, x, y, w, h, 7, 0x102931, tile ? 0x305160 : 0);
    if (!tile) lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0);
    lv_obj_add_event_cb(o, draw_glyph, LV_EVENT_DRAW_MAIN, (void *)(uintptr_t)kind);
    return o;
}

static void redraw(void);

static void button_pressed(lv_event_t *e)
{
    unsigned cmd = (unsigned)(uintptr_t)lv_event_get_user_data(e);
    ui = &pages_ui[(cmd >> 16) & 1];
    unsigned index = (cmd >> 8) & 255;
    ui->queue_error = false;
    switch ((button_t)(cmd & 0xff)) {
    case BTN_SEARCH:
        ui->submitting = request(BMS_BLE_SCAN, NULL);
        ui->result_offset = 0;
        if (ui->submitting) ui->view = SCAN;
        else ui->queue_error = true;
        break;
    case BTN_BACK:
        ui->view = SETTINGS;
        ui->selecting = ui->submitting = false;
        break;
    case BTN_CHOOSE:
        if (index >= ui->current.count) return;
        ui->candidate = ui->current.results[index];
        ui->view = CONFIRM_BIND;
        break;
    case BTN_BIND:
        ui->submitting = request(BMS_BLE_BIND, &ui->candidate);
        ui->view = ui->submitting ? WAIT_BIND : BIND_ERROR;
        break;
    case BTN_UNBIND: ui->view = CONFIRM_UNBIND; break;
    case BTN_FORGET:
        ui->submitting = request(BMS_BLE_UNBIND, NULL);
        ui->view = ui->submitting ? WAIT_UNBIND : UNBIND_ERROR;
        break;
    case BTN_RETRY:
        ui->selecting = false;
        ui->queue_error = !request(BMS_BLE_RETRY, NULL);
        break;
    case BTN_PREV: if (ui->result_offset >= 3) ui->result_offset -= 3; break;
    case BTN_NEXT: if (ui->result_offset + 3 < ui->current.count) ui->result_offset += 3; break;
    case BTN_RESULTS: ui->view = SCAN; break;
    case BTN_PAGE: if (navigate_page) navigate_page(index, "tap"); return;
    }
    redraw();
}

static lv_obj_t *button(lv_obj_t *p, int x, int y, int w, int h, const char *name,
                        unsigned cmd, uint32_t fill, uint32_t edge, uint32_t text, bool enabled)
{
    lv_obj_t *o = box(p, x, y, w, h, 7, fill, edge);
#ifdef DASHBOARD_FUCHUN
    lv_obj_set_style_radius(o,3,0);
    lv_obj_set_style_border_width(o,1,0);
    lv_obj_set_style_border_color(o,lv_color_hex(text==BLUE?FC_SEAL:FC_EDGE),0);
    lv_obj_set_style_border_opa(o,enabled?LV_OPA_COVER:LV_OPA_40,0);
    lv_obj_set_style_bg_color(o,lv_color_hex(FC_SEAL),LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(o,LV_OPA_20,LV_STATE_PRESSED);
#else
    lv_obj_set_style_bg_color(o, lv_color_hex(0x293948), LV_STATE_PRESSED);
#endif
    if (name) label(o, 0, (h - 18) / 2, w, &bms_font_13, text, LV_TEXT_ALIGN_CENTER, name);
    if (enabled) {
        if (p == ui->body && ui->choice_count < sizeof(ui->choices) / sizeof(ui->choices[0])) {
            ui->choices[ui->choice_count++] = o;
            lv_obj_set_style_outline_color(o, lv_color_hex(BLUE), 0);
            lv_obj_set_style_outline_pad(o, 2, 0);
        }
        lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(o, button_pressed, LV_EVENT_CLICKED, (void *)(uintptr_t)(cmd | (controller() << 16)));
    }
    return o;
}

static void heading(const char *title, const char *kicker)
{
    label(ui->body, 44, 27, 272, &bms_font_19, WHITE, LV_TEXT_ALIGN_CENTER, title);
    box(ui->body, 102, 63, 19, 1, 0, 0x912633, 0);
    box(ui->body, 239, 63, 19, 1, 0, 0x912633, 0);
    label(ui->body, 114, 55, 132, &bms_font_11, MUTED, LV_TEXT_ALIGN_CENTER, kicker);
}

static const char *name_of(const bms_ble_peer_t *peer)
{
    return peer->name[0] ? peer->name : (controller() ? "FFE0" : "蓝牙保护板");
}

static void suffix(char *out, size_t len, const bms_ble_peer_t *peer)
{
    snprintf(out, len, "%02X:%02X", peer->address[1], peer->address[0]);
}

static const char *state_name(void)
{
    switch (ui->current.state) {
    case BMS_LINK_ONLINE: return "已连接";
    case BMS_LINK_FAILED: return "连接失败";
    case BMS_LINK_WAITING: return "等待重连";
    case BMS_LINK_CONNECTING: return ui->current.retry ? "正在重连" : "正在连接";
    default: return "未绑定";
    }
}

static void update_note(void)
{
    if (!ui->status_note) return;
#ifdef DASHBOARD_FUCHUN
    if (ui->rpm) {
        const fd_sample_t *m=&ui->current.motor;
        char val[16]="--";
        int rpm=0;
        if (ui->current.state==BMS_LINK_ONLINE && m->motion_valid) {
            rpm=m->rpm;
            snprintf(val,sizeof val,"%d",rpm);
        }
        if (strcmp(lv_label_get_text(ui->rpm),val)) {
            lv_label_set_text(ui->rpm,val);
            lv_arc_set_value(ui->gauge,LV_CLAMP(0,rpm<0?-rpm:rpm,10000));
            ++ui->page_revision;
        }
    }
#endif
    char buf[70];
    const char *message = buf;
    if (ui->queue_error) message = "蓝牙忙，请稍后再试";
    else if (ui->current.job == BMS_JOB_UNAVAILABLE) message = "蓝牙服务不可用";
    else if (ui->current.storage_error) message = "EEPROM 不可用，自动连接已停止";
    else if (ui->current.state == BMS_LINK_ONLINE) {
        char tail[8];
        suffix(tail, sizeof(tail), &ui->current.bound);
        if (controller()) {
            const fd_sample_t *m = &ui->current.motor;
            char volts[14] = "--", rpm[14] = "--";
            if (m->voltage_valid) snprintf(volts, sizeof(volts), "%u.%u", m->decivolts/10, m->decivolts%10);
            if (m->motion_valid) snprintf(rpm, sizeof(rpm), "%d", m->rpm);
            const char *gear = !m->motion_valid || m->gear > 3 ? "--" :
                               (const char *[]){"P","1","2","3"}[m->gear];
            snprintf(buf, sizeof(buf), "%s V   %s RPM   %s", volts, rpm, gear);
        } else snprintf(buf, sizeof(buf), "设备地址尾号 %s", tail);
    } else if (ui->current.state == BMS_LINK_WAITING) {
        snprintf(buf, sizeof(buf), "%u 秒后重试  第 %u / %u 次", ui->current.seconds,
                 ui->current.retry + 1, BMS_BLE_RETRIES);
    } else if (ui->current.state == BMS_LINK_CONNECTING && ui->current.retry) {
        snprintf(buf, sizeof(buf), "第 %u / %u 次重试", ui->current.retry, BMS_BLE_RETRIES);
    } else if (ui->current.state == BMS_LINK_CONNECTING) message = (controller() ? "正在连接已选设备" : "正在连接已选保护板");
    else if (ui->current.state == BMS_LINK_FAILED) {
        message = ui->current.retry == BMS_BLE_RETRIES ? "已重试 3 次，自动重连已停止" : "自动连接已停止";
    } else message = (controller() ? "搜索并选择要连接的设备" : "搜索并选择要连接的保护板");
#ifdef DASHBOARD_FUCHUN
    if (ui->current.state==BMS_LINK_UNBOUND && !ui->queue_error &&
        ui->current.job!=BMS_JOB_UNAVAILABLE && !ui->current.storage_error)
        message=controller()?"搜索并选择控制器":"搜索并选择保护板";
#endif
    if (strcmp(lv_label_get_text(ui->status_note), message) != 0) {
        lv_label_set_text(ui->status_note, message);
        ++ui->page_revision;
    }
}

static void draw_settings(void)
{
#ifdef DASHBOARD_FUCHUN
    bool fd=controller(), bound=ui->current.has_binding;
    bool ready=ui->current.job!=BMS_JOB_UNAVAILABLE;
    const char *name=bound?name_of(&ui->current.bound):(fd?"FARDRIVER":"ANT BMS");
    /* Leave enough room for long retry messages and live RPM data. */
    const lv_font_t *guide=ui->current.state==BMS_LINK_UNBOUND && !ui->queue_error &&
                            ready && !ui->current.storage_error ? &fc_text16 : &bms_font_13;
    const uint32_t tone=link_colors[ui->current.state];
    fc_caption(ui->body,65,44,230,&fc_text22,FC_INK,fd?"控制器连接":"保护板连接");
    if (fd) {
        lv_obj_t *ring=box(ui->body,114,63,132,132,LV_RADIUS_CIRCLE,FC_PAPER,FC_EDGE);
        ui->gauge=lv_arc_create(ring);
        lv_obj_remove_style_all(ui->gauge);
        lv_obj_remove_flag(ui->gauge,LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_size(ui->gauge,114,114);
        lv_obj_center(ui->gauge);
        lv_arc_set_rotation(ui->gauge,145);
        lv_arc_set_bg_angles(ui->gauge,0,250);
        lv_arc_set_range(ui->gauge,0,10000);
        lv_arc_set_value(ui->gauge,0);
        lv_obj_set_style_arc_width(ui->gauge,6,LV_PART_MAIN);
        lv_obj_set_style_arc_width(ui->gauge,6,LV_PART_INDICATOR);
        lv_obj_set_style_arc_color(ui->gauge,lv_color_hex(0x8c8371),LV_PART_MAIN);
        lv_obj_set_style_arc_color(ui->gauge,lv_color_hex(FC_SEAL),LV_PART_INDICATOR);
        ui->rpm=fc_caption(ring,13,63,104,&lv_font_montserrat_20,FC_INK,"--");
        fc_caption(ring,20,90,90,&fc_text14,FC_EDGE,"转/分");
        lv_obj_t *card=box(ui->body,56,202,248,56,3,FC_PAPER,FC_EDGE);
        label(card,6,1,142,&bms_font_19,WHITE,LV_TEXT_ALIGN_CENTER,name);
        label(card,148,3,92,&fc_text16,tone,LV_TEXT_ALIGN_CENTER,state_name());
        ui->status_note=label(card,2,29,244,guide,FC_GUIDE,LV_TEXT_ALIGN_CENTER,"");
    } else {
        lv_obj_t *card=box(ui->body,40,84,150,187,3,FC_PAPER,FC_EDGE);
        label(card,2,19,146,&bms_font_19,WHITE,LV_TEXT_ALIGN_CENTER,name);
        label(card,2,53,146,&fc_text16,tone,LV_TEXT_ALIGN_CENTER,state_name());
        box(card,40,86,70,1,0,FC_EDGE,0);
        ui->status_note=label(card,1,104,148,guide,FC_GUIDE,LV_TEXT_ALIGN_CENTER,"");
        lv_label_set_long_mode(ui->status_note,LV_LABEL_LONG_WRAP);
        label(card,1,147,148,&fc_text16,FC_GUIDE,LV_TEXT_ALIGN_CENTER,
              bound?"开机自动连接":"未启用自动连接");
        lv_obj_t *bt=box(ui->body,202,79,106,106,LV_RADIUS_CIRCLE,FC_PAPER,FC_EDGE);
        lv_obj_set_style_border_width(bt,1,0);
        lv_obj_set_style_border_color(bt,lv_color_hex(tone),0);
        glyph(bt,33,33,38,38,DRAW_BT,false);
    }
    update_note();
    bool retry=bound && ui->current.state==BMS_LINK_FAILED;
    int x=fd?(retry?65:bound?80:119):195, y=fd?264:196;
    int width=fd && bound?(retry?75:100):120;
    lv_obj_t *search=button(ui->body,x,y,width,34,NULL,BTN_SEARCH,FC_PAPER,FC_EDGE,WHITE,ready);
    lv_obj_set_style_bg_opa(search,LV_OPA_COVER,0);
    lv_obj_set_style_bg_opa(search,LV_OPA_COVER,LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(search,lv_color_hex(ready?FC_INK:FC_EDGE),0);
    lv_obj_set_style_bg_color(search,lv_color_hex(FC_SEAL),LV_STATE_PRESSED);
    fc_caption(search,0,16,width-2,&fc_text14,FC_PAPER,retry?"搜索":fd?"搜索控制器":"搜索保护板");
    if (retry) button(ui->body,fd?145:195,fd?y:236,fd?77:120,34,"立即重连",BTN_RETRY,FC_PAPER,FC_EDGE,WHITE,ready);
    if (bound) button(ui->body,fd?(retry?227:186):(retry?135:195),fd?y:(retry?276:236),
                      fd?(retry?69:94):(retry?90:112),34,"取消绑定",BTN_UNBIND,FC_PAPER,FC_EDGE,BLUE,true);
    fc_caption(ui->body,133,320,94,&fc_text14,FC_INK,"长按返回");
#else
    heading(controller() ? "FARDRIVER" : "蓝牙设置", controller() ? "BLUETOOTH" : "BMS / BLUETOOTH");
    lv_obj_t *card = box(ui->body, 64, 77, 232, 111, 8, 0x141b24, 0x303c49);
    glyph(card, 13, 13, 32, 32, DRAW_BT, true);
    label(card, 55, 9, 162, &bms_font_11, MUTED, LV_TEXT_ALIGN_LEFT, "当前绑定");
    label(card, 55, 24, 162, &bms_font_19, WHITE, LV_TEXT_ALIGN_LEFT,
          ui->current.has_binding ? name_of(&ui->current.bound) : (controller() ? "未绑定" : "暂无保护板"));
    box(card, 13, 55, 204, 1, 0, 0x2e3946, 0);
    const uint32_t tone = link_colors[ui->current.state];
    box(card, 13, 68, 7, 7, 4, tone, 0);
    label(card, 25, 63, 100, &bms_font_13, tone, LV_TEXT_ALIGN_LEFT, state_name());
    label(card, 118, 65, 99, &bms_font_11, MUTED, LV_TEXT_ALIGN_RIGHT,
          ui->current.has_binding ? "开机自动连接" : "未启用自动连接");
    ui->status_note = label(card, 13, 85, 206, &bms_font_11, MUTED, LV_TEXT_ALIGN_LEFT, "");
    update_note();
    bool ready = ui->current.job != BMS_JOB_UNAVAILABLE;
    lv_obj_t *search = button(ui->body, 64, 198, 232, 45, NULL, BTN_SEARCH, 0x1c3c4b, 0x447b93, WHITE, ready);
    glyph(search, 71, 12, 18, 20, DRAW_SEARCH, false);
    label(search, 97, 13, 127, &bms_font_13, WHITE, LV_TEXT_ALIGN_LEFT, (controller() ? "搜索设备" : "搜索保护板"));
    if (!ui->current.has_binding) return;
    if (ui->current.state == BMS_LINK_FAILED) {
        button(ui->body, 67, 251, 110, 39, "立即重连", BTN_RETRY, 0x141c25, 0x455362, WHITE, ready);
        button(ui->body, 184, 251, 109, 39, "取消绑定", BTN_UNBIND, 0x23181f, 0x72404a, 0xff9aa4, true);
    } else {
        button(ui->body, 114, 251, 132, 39, "取消绑定", BTN_UNBIND, 0x23181f, 0x72404a, 0xff9aa4, true);
    }
    label(ui->body, 78, 300, 204, &extra_font_13, MUTED, LV_TEXT_ALIGN_CENTER, "长按返回");
#endif
}

static void draw_search(void)
{
    heading((controller() ? "搜索设备" : "搜索保护板"), (controller() ? "FARDRIVER / BLE" : "BMS / NEARBY"));
    char msg[64];
    if (ui->current.has_binding) snprintf(msg, sizeof(msg), "当前绑定：%s", name_of(&ui->current.bound));
    else snprintf(msg, sizeof(msg), "当前未绑定");
    label(ui->body, 60, 77, 172, &bms_font_11, MUTED, LV_TEXT_ALIGN_LEFT, msg);
    bool scanning = ui->submitting || ui->current.job == BMS_JOB_SCANNING;
    if (scanning || ui->current.job == BMS_JOB_SCAN_ERROR || !ui->current.count) {
        const char *message = scanning ? (controller() ? "正在搜索附近的设备…" : "正在搜索附近的保护板…") :
            ui->current.job == BMS_JOB_SCAN_ERROR ? "搜索未完成，请重试" : (controller() ? "未找到设备" : "未找到保护板");
        label(ui->body, 54, 145, 252, &bms_font_13, MUTED, LV_TEXT_ALIGN_CENTER, message);
    } else {
        snprintf(msg, sizeof(msg), "%u / %u", ui->result_offset / 3 + 1, (ui->current.count + 2) / 3);
        label(ui->body, 231, 77, 69, &bms_font_11, MUTED, LV_TEXT_ALIGN_RIGHT, msg);
        for (unsigned i = ui->result_offset; i < ui->current.count && i < ui->result_offset + 3; ++i) {
            const bms_ble_peer_t *peer = &ui->current.results[i];
            bool bound = ui->current.has_binding && !memcmp(peer->address, ui->current.bound.address, sizeof(peer->address));
            lv_obj_t *row = button(ui->body, 49, 97 + (i - ui->result_offset) * 47, 262, 43, NULL,
                                   BTN_CHOOSE | (i << 8), bound ? 0x112129 : 0x141d27, 0x33414f, WHITE, !bound);
            glyph(row, 5, 8, 24, 26, DRAW_BT, false);
            label(row, 34, 3, 161, &bms_font_13, WHITE, LV_TEXT_ALIGN_LEFT, name_of(peer));
            char tail[8];
            suffix(tail, sizeof(tail), peer);
            snprintf(msg, sizeof(msg), "地址尾号 %s · %d dBm", tail, peer->rssi);
            label(row, 34, 21, 181, &bms_font_11, MUTED, LV_TEXT_ALIGN_LEFT, msg);
            label(row, 199, 12, 52, &bms_font_11, bound ? 0x62dfa4 : BLUE,
                  LV_TEXT_ALIGN_RIGHT, bound ? "当前绑定" : ">");
        }
    }
    bool pages = !scanning && ui->current.job != BMS_JOB_SCAN_ERROR && ui->current.count > 3;
    button(ui->body, 76, 258, pages ? 55 : 101, 39, "返回", BTN_BACK, 0x141c25, 0x455362, WHITE, true);
    if (pages) {
        button(ui->body, 136, 258, 41, 39, "<", BTN_PREV, 0x141c25, 0x455362, MUTED, ui->result_offset >= 3);
        button(ui->body, 183, 258, 41, 39, ">", BTN_NEXT, 0x141c25, 0x455362, MUTED, ui->result_offset + 3 < ui->current.count);
    }
    button(ui->body, pages ? 229 : 183, 258, pages ? 55 : 101, 39, pages ? "重搜" : "重新搜索",
           BTN_SEARCH, 0x141c25, 0x455362, WHITE, !scanning);
}

static void draw_dialog(void)
{
    const char *title = "", *one = "", *two = "", *left = "返回", *right = NULL;
    button_t left_cmd = BTN_BACK, right_cmd = BTN_BACK;
    bool unbind = ui->view == CONFIRM_UNBIND || ui->view == WAIT_UNBIND || ui->view == UNBIND_ERROR;
    bool busy = ui->view == WAIT_BIND || ui->view == WAIT_UNBIND;
    bool error = ui->view == BIND_ERROR || ui->view == UNBIND_ERROR;
    switch (ui->view) {
    case CONFIRM_BIND:
        title = ui->current.has_binding ? "更换绑定？" : (controller() ? "绑定设备？" : "绑定保护板？");
        one = ui->current.has_binding ? "连接成功后替换原绑定" : "连接成功后保存此设备";
        two = ui->current.has_binding ? "连接失败会保留原设备" : "下次开机自动连接";
        left = "返回列表"; left_cmd = BTN_RESULTS; right = "连接并绑定"; right_cmd = BTN_BIND;
        break;
    case WAIT_BIND:
        title = (controller() ? "正在连接设备" : "正在连接保护板"); one = "正在确认设备是否可用…"; break;
    case BIND_ERROR:
        title = "新设备连接失败"; one = ui->current.has_binding ? "原绑定仍保留" : "未保存绑定";
        two = "请确认设备未被占用后再试"; right = "重新搜索"; right_cmd = BTN_SEARCH;
        break;
    case CONFIRM_UNBIND:
        title = "取消绑定？"; one = (controller() ? "断开设备并停止自动重连" : "断开保护板并停止自动重连"); two = "其他设备随后可尝试连接";
        left = "保留绑定"; right = "确认解绑"; right_cmd = BTN_FORGET;
        break;
    case WAIT_UNBIND:
        title = "正在取消绑定"; one = "正在断开并清除保存记录…"; break;
    case UNBIND_ERROR:
        title = "取消绑定失败"; one = "绑定未清除，请重试"; right = "重试解绑"; right_cmd = BTN_FORGET;
        break;
    default: return;
    }
    heading(title, (controller() ? "FARDRIVER / BLE" : "BMS / BLUETOOTH"));
    lv_obj_t *card = box(ui->body, 62, 85, 236, 138, 9, 0x161e28, 0x3b4856);
    glyph(card, 102, 13, 32, 32, DRAW_BT, true);
    label(card, 12, 53, 212, &bms_font_19, WHITE, LV_TEXT_ALIGN_CENTER, name_of(unbind ? &ui->current.bound : &ui->candidate));
    label(card, 12, 86, 212, &bms_font_13, error ? 0xff9aa4 : MUTED, LV_TEXT_ALIGN_CENTER, one);
    label(card, 12, 106, 212, &bms_font_13, MUTED, LV_TEXT_ALIGN_CENTER, two);
    if (busy) return;
    button(ui->body, 74, 252, 102, 39, left, left_cmd, 0x141c25, 0x455362, WHITE, true);
    button(ui->body, 184, 252, 102, 39, right, right_cmd,
           unbind ? 0x23181f : 0x1c3c4b, unbind ? 0x72404a : 0x447b93, unbind ? 0xff9aa4 : WHITE, true);
}

static void redraw(void)
{
    ++ui->page_revision;
    if (!ui->body) return;
    ui->status_note = NULL;
#ifdef DASHBOARD_FUCHUN
    ui->rpm=ui->gauge=NULL;
#endif
    ui->selected_choice = ui->choice_count = 0;
    lv_obj_clean(ui->body);
    if (ui->view == SETTINGS) draw_settings();
    else if (ui->view == SCAN) draw_search();
    else draw_dialog();
    if (ui->selecting) show_selection();
}

#if !defined(DASHBOARD_FUCHUN) && !defined(DASHBOARD_STARRY)
static void arc(lv_obj_t *parent, int start, int end, uint32_t color, unsigned width)
{
    lv_obj_t *o = lv_arc_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, 17, 17);
    lv_obj_set_size(o, 326, 326);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_arc_width(o, width, LV_PART_MAIN);
    lv_obj_set_style_arc_color(o, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(o, true, LV_PART_MAIN);
    lv_arc_set_bg_angles(o, start, end);
}
#endif

static lv_obj_t *connection_shell(void)
{
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_remove_style_all(screen);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x000000), 0);
#ifdef DASHBOARD_FUCHUN
    fc_art(screen,108);
#elif defined(DASHBOARD_STARRY)
    lv_obj_t *art = lv_image_create(screen);
    lv_image_set_src(art, &sky_image);
    lv_obj_set_pos(art, 0, 0);
    lv_obj_t *shade = box(screen, 14, 14, 332, 332, LV_RADIUS_CIRCLE, 0x030e24, 0);
    lv_obj_set_style_bg_opa(shade, 105, 0);
#else
    box(screen, 3, 3, 354, 354, LV_RADIUS_CIRCLE, 0x272d35, 0x6a7480);
    box(screen, 6, 6, 348, 348, LV_RADIUS_CIRCLE, 0x0e1117, 0x3b424c);
    box(screen, 11, 11, 338, 338, LV_RADIUS_CIRCLE, 0x10151d, 0x272d35);
    box(screen, 17, 17, 326, 326, LV_RADIUS_CIRCLE, 0x0d1119, 0x541822);
    arc(screen, 188, 235, 0x9b2430, 1); arc(screen, 305, 352, 0x9b2430, 1); arc(screen, 39, 141, 0x9b2430, 1);
    arc(screen, 205, 226, 0xf23e4d, 2); arc(screen, 314, 335, 0xf23e4d, 2); arc(screen, 71, 109, 0xf23e4d, 2);
#endif
    return screen;
}

static lv_obj_t *create_page(bms_page_navigate_t navigate, bool fd)
{
    ui = &pages_ui[fd];
    navigate_page = navigate;
    ui->screen = connection_shell();
    ui->body = box(ui->screen, 0, 0, 360, 360, 0, 0, 0);
    lv_obj_set_style_bg_opa(ui->body, LV_OPA_TRANSP, 0);
    redraw();
    return ui->screen;
}

lv_obj_t *controller_page_create(bms_page_navigate_t navigate) { return create_page(navigate, true); }
lv_obj_t *bms_bluetooth_page_create(bms_page_navigate_t navigate) { return create_page(navigate, false); }

void bms_bluetooth_page_enter(bool fd)
{
    ui = &pages_ui[fd];
    if (ui->selecting) {
        ui->selecting = false;
        show_selection();
    }
    if (ui->view == WAIT_BIND || ui->view == WAIT_UNBIND) return;
    if (ui->view == SETTINGS && !ui->submitting && !ui->queue_error) return;
    ui->view = SETTINGS;
    ui->submitting = ui->queue_error = false;
    redraw();
}

void bms_bluetooth_update(bool fd, const bms_ble_snapshot_t *snapshot)
{
    ui = &pages_ui[fd];
    bool state_changed = ui->current.state != snapshot->state;
    bool binding_changed = ui->current.has_binding != snapshot->has_binding;
    bool job_changed = ui->current.job_revision != snapshot->job_revision;
    bool count_changed = ui->current.count != snapshot->count;
    ui->current = *snapshot;
    if (state_changed && home_icon) lv_obj_invalidate(fd ? motor_icon : home_icon);
    if (!ui->body) return;
    if (ui->view == SCAN && (ui->current.job == BMS_JOB_SCANNING || ui->current.job == BMS_JOB_SCAN_DONE ||
                        ui->current.job == BMS_JOB_SCAN_ERROR)) {
        if (job_changed) ui->submitting = false;
        if (job_changed || (count_changed && ui->current.job == BMS_JOB_SCAN_DONE)) redraw();
    } else if (ui->view == WAIT_BIND && (ui->current.job == BMS_JOB_BOUND || ui->current.job == BMS_JOB_BIND_ERROR)) {
        if (!job_changed) return;
        ui->submitting = false;
        ui->view = ui->current.job == BMS_JOB_BOUND ? SETTINGS : BIND_ERROR;
        if (ui->view == SETTINGS) ui->selecting = false;
        redraw();
    } else if (ui->view == WAIT_UNBIND && (ui->current.job == BMS_JOB_UNBOUND || ui->current.job == BMS_JOB_UNBIND_ERROR)) {
        if (!job_changed) return;
        ui->submitting = false;
        ui->view = ui->current.job == BMS_JOB_UNBOUND ? SETTINGS : UNBIND_ERROR;
        if (ui->view == SETTINGS) ui->selecting = false;
        redraw();
    } else if (ui->view == SETTINGS) {
        if (state_changed || binding_changed || job_changed) redraw();
        else update_note();
    }
}

void bms_bluetooth_unavailable(void)
{
    pages_ui[0].current.job = pages_ui[1].current.job = BMS_JOB_UNAVAILABLE;
}

static void show_home_icon(lv_anim_t *anim)
{
    (void)anim;
    lv_obj_remove_flag(home_icon, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(motor_icon, LV_OBJ_FLAG_HIDDEN);
}

void bms_bluetooth_home_icon_create(lv_obj_t *home)
{
    motor_icon = glyph(home, 105, 218, 37, 35, DRAW_MOTOR, false);
    lv_obj_add_flag(motor_icon, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(motor_icon, button_pressed, LV_EVENT_CLICKED, (void *)(uintptr_t)(BTN_PAGE | (4 << 8)));
    home_icon = glyph(home, 214, 218, 37, 35, DRAW_BMS, false);
    lv_obj_add_flag(home_icon, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(home_icon, button_pressed, LV_EVENT_CLICKED, (void *)(uintptr_t)(BTN_PAGE | (3 << 8)));
#ifdef DASHBOARD_FUCHUN
    /* Keep both BLE tap targets in their own row, clear of the leaf arc. */
    lv_obj_set_pos(motor_icon,139,298);
    lv_obj_set_pos(home_icon,184,298);
#endif
    lv_anim_t reveal;
    lv_anim_init(&reveal);
    lv_anim_set_var(&reveal, home_icon);
    lv_anim_set_duration(&reveal, 1350);
    lv_anim_set_completed_cb(&reveal, show_home_icon);
    if (!lv_anim_start(&reveal)) show_home_icon(NULL);
}

void bms_bluetooth_home_icon_pause(bool pause)
{
    if (!home_icon) return;
    lv_anim_t *reveal = lv_anim_get(home_icon, NULL);
    if (!reveal) return;
    if (pause) lv_anim_pause(reveal);
    else lv_anim_resume(reveal);
}

#endif /* !DASHBOARD_KAIFENG */
/* The two utility pages share the same circular bezel as the BLE pages. */
#include "display_pref.h"
#include <components/system.h>
#include <os/os.h>
#ifdef DASHBOARD_PCB1_2
#include <driver/mailbox_channel.h>
static uint32_t ntc_value = 255, ntc_seq;
#if defined(DASHBOARD_DUAL_PLAYER) && defined(THEME_BENCH)
static unsigned ride_lock,ride_words[3],ride_received;
int ride_copy(unsigned *data){
 unsigned a=__atomic_load_n(&ride_lock,__ATOMIC_ACQUIRE);
 if(!a||(a&1))return 0;
 for(int i=0;i<3;i++)data[i]=__atomic_load_n(ride_words+i,__ATOMIC_RELAXED);
 __atomic_thread_fence(__ATOMIC_ACQUIRE);
 return a==__atomic_load_n(&ride_lock,__ATOMIC_RELAXED);
}
unsigned ride_rx(void){return __atomic_load_n(&ride_received,__ATOMIC_RELAXED);}
#endif
static void receive_ntc(void *arg, mb_chnl_cmd_t *msg)
{
#if defined(DASHBOARD_DUAL_PLAYER) && defined(THEME_BENCH)
    if(msg->hdr.cmd==0x55&&(msg->param1&65535)==0x5253){
        __atomic_add_fetch(&ride_lock,1,__ATOMIC_ACQ_REL);
        __atomic_store_n(ride_words,msg->param1>>16,__ATOMIC_RELAXED);
        __atomic_store_n(ride_words+1,msg->param2,__ATOMIC_RELAXED);
        __atomic_store_n(ride_words+2,msg->param3,__ATOMIC_RELAXED);
        __atomic_add_fetch(&ride_received,1,__ATOMIC_RELAXED);
        __atomic_add_fetch(&ride_lock,1,__ATOMIC_RELEASE);
        return;
    }
#endif
    if (msg->hdr.cmd != 0x54 || msg->param1 != 0x4e544331) return;
    __atomic_store_n(&ntc_value, msg->param2, __ATOMIC_RELAXED);
    __atomic_add_fetch(&ntc_seq, 1, __ATOMIC_RELEASE);
}
#endif

void dashboard_ntc_start(void)
{
#ifdef DASHBOARD_PCB1_2
    int rc = mb_chnl_open(MB_CHNL_USB, NULL);
    if (!rc) rc = mb_chnl_ctrl(MB_CHNL_USB, MB_CHNL_SET_RX_ISR, (void *)receive_ntc);
    BK_LOGI("dash","DASH_NTC channel=%d\r\n",rc);
#endif
}

#ifdef DASHBOARD_KAIFENG
int kf_board_temp(void)
{
    static uint32_t seen, received;
    uint32_t seq=__atomic_load_n(&ntc_seq,__ATOMIC_ACQUIRE);
    if(seq!=seen){seen=seq;received=rtos_get_time();}
    return (!seq || rtos_get_time()-received>9000)?255:(int32_t)__atomic_load_n(&ntc_value,__ATOMIC_RELAXED);
}
#else
LV_FONT_DECLARE(extra_font_19);
static lv_obj_t *option[2], *mark[2], *reading[2], *hint, *back_text;
static lv_obj_t *temperature[3], *fault_text, *fault_code;
#ifdef DASHBOARD_FUCHUN
static lv_obj_t *option_name[2], *thermometer[3];
#endif
static int editing = -1;
static unsigned last_style = ~0u;
static int board_c = 255;
static void change_text(lv_obj_t *obj, const char *text)
{
    if (strcmp(lv_label_get_text(obj),text)) lv_label_set_text(obj,text);
}

static void update_options(void)
{
    if (!hint) return;
    unsigned state = display_save_state();
    unsigned mode = display_soc();
    unsigned style = state * 16 + mode * 4 + editing + 1;
    if (style == last_style) return;
    last_style = style;
    for (int i=0; i<2; ++i) {
        bool chosen = i == mode;
#ifdef DASHBOARD_FUCHUN
        lv_color_t fg=lv_color_hex(chosen?FC_SEAL:FC_INK);
        lv_obj_set_style_border_color(option[i],fg,0);
        lv_obj_set_style_border_width(option[i],chosen?2:1,0);
        lv_obj_set_style_border_opa(option[i],chosen?LV_OPA_COVER:LV_OPA_60,0);
        lv_obj_set_style_text_color(option_name[i],fg,0);
        lv_obj_set_style_text_color(reading[i],fg,0);
        lv_obj_set_style_bg_opa(mark[i],chosen?LV_OPA_COVER:LV_OPA_TRANSP,0);
        lv_obj_set_style_bg_color(mark[i],fg,0);
        lv_obj_set_style_border_width(mark[i],1,0);
        lv_obj_set_style_border_color(mark[i],fg,0);
        lv_obj_set_style_outline_width(option[i],editing==i?3:0,0);
#else
        lv_obj_set_style_bg_color(option[i],lv_color_hex(chosen?0x142f3e:PANEL_FILL),0);
        lv_obj_set_style_border_color(option[i],lv_color_hex(chosen?BLUE:PANEL_EDGE),0);
        lv_obj_set_style_outline_width(option[i],editing==i?2:0,0);
        lv_obj_set_style_bg_color(mark[i],lv_color_hex(chosen?BLUE:0x10151d),0);
        lv_obj_set_style_text_color(reading[i],lv_color_hex(chosen?BLUE:WHITE),0);
#endif
    }
    const char *msg = editing >= 0 ? "转动选择，短按保存" :
        state == PREF_PENDING ? "正在保存" : state == PREF_RAM ? "仅本次有效" :
        state == PREF_SAVED ? "已保存，短按选择" : "短按选择";
    change_text(hint,msg);
    change_text(back_text,editing>=0 ? "长按取消" : "长按返回首页");
    BK_LOGI("dash","DASH_PREF soc=%u focus=%d save=%u\r\n",mode,editing,state);
}
void dashboard_settings_enter(void)
{
    editing = -1;
    update_options();
}
static void save_mode(int mode)
{
    display_choose(mode != 0);
    dashboard_settings_enter();
}
static void option_tap(lv_event_t *e)
{
    save_mode((int)(uintptr_t)lv_event_get_user_data(e));
}
bool dashboard_settings_wheel(int step, bool hold)
{
    if (hold) {
        if (editing >= 0) dashboard_settings_enter();
        else if (navigate_page) navigate_page(1, "hold");
        return true;
    }
    if (step) {
        if (editing < 0) return false;
        /* With two modes either direction selects the other mode. Only
         * confirmation or cancellation hands rotation back to navigation. */
        editing = 1 - editing;
    } else if (editing < 0) editing = display_soc();
    else { save_mode(editing); return true; }
    update_options();
    return true;
}

#ifdef DASHBOARD_FUCHUN
lv_obj_t *dashboard_settings_create(bms_page_navigate_t navigate)
{
    navigate_page=navigate;
    lv_obj_t *page=fc_screen(90);
    fc_caption(page,58,45,244,&fc_text22,FC_INK,"显示设置");
    for (int i=0;i<2;i++) {
        int w=i?112:162, c=w/2-1;
        lv_obj_t *o=option[i]=box(page,i?210:42,i?85:91,w,w,LV_RADIUS_CIRCLE,FC_PAPER,FC_EDGE);
        lv_obj_set_style_outline_color(o,lv_color_hex(FC_SEAL),0);
        lv_obj_set_style_outline_pad(o,2,0);
        lv_obj_add_flag(o,LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(o,option_tap,LV_EVENT_CLICKED,(void *)(uintptr_t)i);
        mark[i]=box(o,c-7,i?16:26,14,14,LV_RADIUS_CIRCLE,FC_PAPER,FC_EDGE);
        option_name[i]=fc_caption(o,0,c-5,w-2,&fc_text14,FC_INK,i?"剩余电量":"电池电压");
        reading[i]=fc_caption(o,0,c+22,w-2,&lv_font_montserrat_20,FC_INK,"--");
        fc_legible(reading[i]);
    }
    hint=label(page,100,268,160,&extra_font_13,WHITE,LV_TEXT_ALIGN_CENTER,"");
    back_text=label(page,100,289,160,&extra_font_13,MUTED,LV_TEXT_ALIGN_CENTER,"");
    dashboard_settings_enter();
    return page;
}

lv_obj_t *dashboard_diag_create(void)
{
    lv_obj_t *page=fc_screen(103);
    fc_caption(page,65,43,230,&fc_text22,FC_INK,"温度与故障");
    const char *names[]={"控制器","电机","主板"};
    const int y[]={91,68,102};
    for(int i=0;i<3;i++) {
        int h=240-y[i];
        lv_obj_t *col=box(page,63+81*i,y[i],72,h,3,FC_PAPER,FC_EDGE);
        fc_caption(col,0,20,70,&fc_text14,FC_INK,names[i]);
        thermometer[i]=lv_bar_create(col);
        lv_obj_remove_style_all(thermometer[i]);
        lv_obj_set_pos(thermometer[i],22,36);
        lv_obj_set_size(thermometer[i],26,h-78);
        lv_bar_set_range(thermometer[i],0,120);
        lv_obj_set_style_bg_opa(thermometer[i],LV_OPA_COVER,LV_PART_MAIN);
        lv_obj_set_style_bg_color(thermometer[i],lv_color_hex(0xb1a692),LV_PART_MAIN);
        lv_obj_set_style_bg_opa(thermometer[i],LV_OPA_COVER,LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(thermometer[i],lv_color_hex(i==1?FC_SEAL:FC_EDGE),LV_PART_INDICATOR);
        for(int j=1;j<10;j++) {
            lv_obj_t *tick=box(col,22,36+(h-78)*j/10,26,1,0,FC_EDGE,0);
            lv_obj_set_style_bg_color(tick,lv_color_hex(0xe5d6c2),0);
        }
        temperature[i]=fc_caption(col,0,h-21,70,&lv_font_montserrat_14,FC_INK,"--");
        fc_legible(temperature[i]);
    }
    lv_obj_t *card=box(page,72,248,216,44,3,FC_PAPER,FC_EDGE);
    label(card,5,12,72,&extra_font_13,WHITE,LV_TEXT_ALIGN_CENTER,"故障状态");
    fault_text=label(card,78,4,132,&extra_font_13,MUTED,LV_TEXT_ALIGN_CENTER,"等待数据");
    fault_code=label(card,78,23,132,&bms_font_11,MUTED,LV_TEXT_ALIGN_CENTER,"");
    fc_caption(page,119,312,122,&fc_text14,FC_INK,"短按进入姿态");
    return page;
}
#else
static lv_obj_t *utility_shell(const char *title, const char *caption)
{
    lv_obj_t *page = connection_shell();
    label(page,45,31,270,&extra_font_19,WHITE,LV_TEXT_ALIGN_CENTER,title);
    box(page,99,68,15,1,0,0xad303e,0);
    box(page,246,68,15,1,0,0xad303e,0);
    label(page,115,60,130,&bms_font_11,MUTED,LV_TEXT_ALIGN_CENTER,caption);
    return page;
}
lv_obj_t *dashboard_settings_create(bms_page_navigate_t navigate)
{
    navigate_page = navigate;
    lv_obj_t *page = utility_shell("显示设置","DISPLAY");
    label(page,64,89,232,&extra_font_13,MUTED,LV_TEXT_ALIGN_CENTER,"首页左下角显示");
    for (unsigned i=0;i<2;i++) {
        lv_obj_t *o = option[i] = box(page,59,117+i*60,242,51,9,0x141b24,0x303c49);
        lv_obj_set_style_outline_color(o,lv_color_hex(0xffce72),0);
        lv_obj_set_style_outline_pad(o,2,0);
        lv_obj_add_flag(o,LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(o,option_tap,LV_EVENT_CLICKED,(void *)(uintptr_t)i);
        box(o,14,17,15,15,7,0x10151d,0x738392);
        mark[i] = box(o,18,21,7,7,3,0x10151d,0);
        label(o,40,16,88,&extra_font_13,WHITE,LV_TEXT_ALIGN_LEFT,i?"剩余电量":"电池电压");
        reading[i]=label(o,126,13,106,&lv_font_montserrat_20,WHITE,LV_TEXT_ALIGN_CENTER,i?"-- %":"--.- V");
    }
    hint=label(page,65,244,230,&extra_font_13,WHITE,LV_TEXT_ALIGN_CENTER,"");
    back_text=label(page,85,271,190,&extra_font_13,MUTED,LV_TEXT_ALIGN_CENTER,"");
    dashboard_settings_enter();
    return page;
}
lv_obj_t *dashboard_diag_create(void)
{
    lv_obj_t *page=utility_shell("温度与故障","DIAGNOSTICS");
    lv_obj_t *card=box(page,59,88,242,125,10,0x141b24,0x303c49);
    static const char *const names[]={"控制器","电机","主板"};
    for (int i=0;i<3;i++) {
        if (i) box(card,15,41*i,210,1,0,0x2e3946,0);
        label(card,25,12+i*41,95,&extra_font_13,WHITE,LV_TEXT_ALIGN_LEFT,names[i]);
        temperature[i]=label(card,112,8+i*41,81,&lv_font_montserrat_20,BLUE,LV_TEXT_ALIGN_RIGHT,"--");
        label(card,197,12+i*41,39,&extra_font_13,MUTED,LV_TEXT_ALIGN_LEFT,"°C");
    }
    card=box(page,69,223,222,53,9,0x141b24,0x303c49);
    label(card,12,16,72,&extra_font_13,WHITE,LV_TEXT_ALIGN_CENTER,"故障状态");
    fault_text=label(card,85,8,133,&extra_font_13,MUTED,LV_TEXT_ALIGN_CENTER,"等待数据");
    fault_code=label(card,85,27,133,&bms_font_11,MUTED,LV_TEXT_ALIGN_CENTER,"");
    label(page,90,286,180,&extra_font_13,MUTED,LV_TEXT_ALIGN_CENTER,"短按返回首页");
    return page;
}
#endif
void dashboard_utility_update(const fd_sample_t *fd, const bms_sample_t *pack)
{
#ifdef DASHBOARD_PCB1_2
    static uint32_t seen, received;
    uint32_t seq=__atomic_load_n(&ntc_seq,__ATOMIC_ACQUIRE);
    if (seq!=seen) {
        seen=seq;
        received=rtos_get_time();
        int value=(int32_t)__atomic_load_n(&ntc_value,__ATOMIC_RELAXED);
        if (value!=board_c || seen==1) BK_LOGI("dash","DASH_NTC c=%d seq=%u\r\n",value,(unsigned)seq);
        board_c=value;
    }
    if (rtos_get_time()-received>9000) board_c=255;
#endif
    char text[32];
    if (hint) {
        update_options();
        unsigned dv=pack->count?(pack->pack_mv+50)/100:fd->decivolts;
        if (pack->count || fd->voltage_valid) snprintf(text,sizeof(text),"%u.%u V",dv/10,dv%10);
        else strcpy(text,"--.- V");
        change_text(reading[0],text);
        if (pack->count) snprintf(text,sizeof(text),"%u %%",pack->soc);
        else strcpy(text,"-- %");
        change_text(reading[1],text);
    }
    if (!fault_text) return;
    int t[]={fd->controller_valid?fd->controller_c:255,fd->motor_valid?fd->motor_c:255,board_c};
    for (int i=0;i<3;i++) {
        if (t[i]==255) strcpy(text,"--");
#ifdef DASHBOARD_FUCHUN
        else snprintf(text,sizeof(text),"%d°C",t[i]);
        lv_bar_set_value(thermometer[i],t[i]==255?0:t[i],LV_ANIM_OFF);
#else
        else snprintf(text,sizeof(text),"%d",t[i]);
#endif
        change_text(temperature[i],text);
    }
    static const char *const faults[]={"Motor Hall","Throttle","","","Voltage","Alarm","Motor Temp","Ctrl Temp",
        "Phase Overcur","Phase Zero","Phase int16","Line Zero","MOS High","MOS Low","MOE Current","Brake"};
    unsigned mask=fd->motion_valid?fd->faults:0;
    const char *description=fd->motion_valid?"无故障":"等待数据";
    if (mask) {
        description=faults[__builtin_ctz(mask)];
        snprintf(text,sizeof(text),"FD 0x%04X",mask);
    } else strcpy(text,"FD");
    if (strcmp(lv_label_get_text(fault_text),description)) {
#ifdef DASHBOARD_FUCHUN
        lv_obj_set_style_text_color(fault_text,lv_color_hex(mask?FC_SEAL:fd->motion_valid?FC_JADE:MUTED),0);
#else
        lv_obj_set_style_text_color(fault_text,lv_color_hex(mask?0xff7582:fd->motion_valid?0x62dfa4:MUTED),0);
#endif
        change_text(fault_text,description);
    }
    change_text(fault_code,text);
}

#endif
