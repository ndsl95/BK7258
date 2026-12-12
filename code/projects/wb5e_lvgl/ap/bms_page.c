#include "bms_page.h"
#include <stdlib.h>

#ifdef DASHBOARD_BMS_NOR
#include "bms_nor_backdrop.h"
#else
LV_ATTRIBUTE_MEM_ALIGN static const uint8_t backdrop_data[] = {
#include "bms_backdrop.inc"
};
_Static_assert(sizeof(backdrop_data) == 256 * 4 + 360 * 360, "invalid BMS backdrop");
static const lv_image_dsc_t backdrop = {
    .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_I8, .w = 360, .h = 360, .stride = 360 },
    .data_size = sizeof(backdrop_data),
    .data = backdrop_data,
};
#endif

static lv_obj_t *panel(lv_obj_t *parent, int x, int y, int w, int h, uint32_t fill, uint32_t edge)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_bg_color(obj, lv_color_hex(fill), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    if (edge) {
        lv_obj_set_style_border_width(obj, 1, 0);
        lv_obj_set_style_border_color(obj, lv_color_hex(edge), 0);
        lv_obj_set_style_radius(obj, 3, 0);
    }
    return obj;
}

static lv_obj_t *number(lv_obj_t *parent, int x, int y, int w, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_remove_style_all(label);
    lv_obj_set_pos(label, x, y - lv_font_get_line_height(font) / 2);
    lv_obj_set_width(label, w);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
    return label;
}

static lv_obj_t *volts, *soc, *amps, *lowest, *highest, *spread, *status;
static lv_obj_t *tiles[BMS_CELL_COUNT], *ids[BMS_CELL_COUNT], *values[BMS_CELL_COUNT];
#ifdef DASHBOARD_STARRY
static const uint32_t white = 0xfff1c5, cyan = 0x81edff, amber = 0xffda86;
static const uint32_t tile_bg = 0x081a32, tile_edge = 0x52667e, id_color = 0xc1d0de;
#else
static const uint32_t white = 0xEAF0F6, cyan = 0x79DAF7, amber = 0xFFD08B;
static const uint32_t tile_bg = 0x10151c, tile_edge = 0x242f39, id_color = 0x92a1b2;
#endif

void bms_page_update(const bms_sample_t *s)
{
    if (!volts) return;
    if (s->count) {
        unsigned cv = s->pack_mv / 10;
        unsigned magnitude = abs(s->deciamps);
        lv_label_set_text_fmt(volts, "%u.%02u", cv / 100, cv % 100);
        lv_label_set_text_fmt(soc, "%u", (unsigned)s->soc);
        lv_label_set_text_fmt(amps, "%s%u.%u", s->deciamps < 0 ? "-" : "+", magnitude / 10, magnitude % 10);
        lv_label_set_text_fmt(lowest, "%02u", s->low_index + 1u);
        lv_label_set_text_fmt(highest, "%02u", s->high_index + 1u);
        lv_label_set_text_fmt(spread, "%u", (unsigned)s->spread_mv);
    } else {
        lv_obj_t *fields[] = {volts, soc, amps, lowest, highest, spread};
        for (unsigned i = 0; i < 6; ++i) lv_label_set_text_static(fields[i], "--");
    }
    /* The status frame supplies telemetry, not a verified alarm clearance. */
    lv_label_set_text_static(status, s->count ? "LINK" : "OFF");
    lv_obj_set_style_text_color(status, lv_color_hex(s->count ? 0x56D599 : 0x92A1B2), 0);
    for (unsigned i = 0; i < BMS_CELL_COUNT; ++i) {
        bool low = i < s->count && i == s->low_index;
        bool high = i < s->count && i == s->high_index;
        uint32_t color = low ? cyan : high ? amber : id_color;
        lv_obj_set_style_bg_color(tiles[i], lv_color_hex(low ? 0x0B222C : high ? 0x2B2014 : tile_bg), 0);
        lv_obj_set_style_border_color(tiles[i], lv_color_hex(low ? 0x266379 : high ? 0x74512B : tile_edge), 0);
        lv_obj_set_style_text_color(ids[i], lv_color_hex(color), 0);
        lv_obj_set_style_text_color(values[i], lv_color_hex(low || high ? color : white), 0);
        unsigned mv = s->cell_mv[i];
        if (i < s->count) lv_label_set_text_fmt(values[i], "%u.%03u", mv / 1000, mv % 1000);
        else lv_label_set_text_static(values[i], "--");
    }
}

lv_obj_t *bms_page_create(const bms_sample_t *s)
{
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_remove_style_all(screen);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x030405), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
#ifdef DASHBOARD_BMS_NOR
    const lv_image_dsc_t *image = bms_nor_backdrop();
#else
    const lv_image_dsc_t *image = &backdrop;
#endif
    if (image) {
        lv_obj_t *img = lv_image_create(screen);
        lv_image_set_src(img, image);
        lv_obj_set_pos(img, 0, 0);
    } else {
        lv_obj_t *message = lv_label_create(screen);
        lv_label_set_text(message, "BMS artwork unavailable");
        lv_obj_set_style_text_color(message, lv_color_hex(0xEAF0F6), 0);
        lv_obj_align(message, LV_ALIGN_TOP_MID, 0, 56);
    }

    const lv_font_t *small = &lv_font_montserrat_14, *large = &lv_font_montserrat_20;
    volts = number(screen, 74, 93, 57, small, white);
    soc = number(screen, 151, 93, 50, large, white);
    amps = number(screen, 220, 93, 63, small, white);
    for (unsigned i = 0; i < BMS_CELL_COUNT; ++i) {
        tiles[i] = panel(screen, 49 + i % 4 * 66, 128 + i / 4 * 18, 64, 16, tile_bg, tile_edge);
        ids[i] = number(tiles[i], 0, 8, 20, small, white);
        lv_label_set_text_fmt(ids[i], "%02u", i + 1);
        panel(tiles[i], 20, 4, 1, 8, tile_edge, 0);
        values[i] = number(tiles[i], 22, 8, 41, small, white);
    }
    lowest = number(screen, 129, 278, 21, small, cyan);
    highest = number(screen, 243, 278, 21, small, amber);
    spread = number(screen, 128, 301, 43, large, white);
    status = number(screen, 226, 301, 45, small, white);
    bms_page_update(s);
    return screen;
}
