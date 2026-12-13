#pragma once
#include "lvgl.h"
#include "motor_sample.h"
#include "sc7a20.h"
#define FC_INK 0x1d211b
#define FC_PAPER 0xf6f0db
#define FC_EDGE 0x51583f
#define FC_SEAL 0xa53220
#define FC_JADE 0x006448
LV_FONT_DECLARE(fc_text22);
LV_FONT_DECLARE(fc_text14);
LV_FONT_DECLARE(fc_text16);
#define FC_GUIDE 0x0b2331
LV_FONT_DECLARE(fc_num86);
LV_FONT_DECLARE(fc_num24);
LV_FONT_DECLARE(fc_num48);
void fc_legible(lv_obj_t *label);
void fc_art(lv_obj_t *screen, lv_opa_t mist);
lv_obj_t *fc_screen(lv_opa_t mist);
lv_obj_t *fc_caption(lv_obj_t *parent,int x,int y,int w,const lv_font_t *font,uint32_t color,const char *text);
lv_obj_t *fc_imu_create(void);
void fc_imu_update(bool moving, bool zero);
void fc_speed_band(lv_event_t *event);
void fc_band_update(lv_obj_t *dial,unsigned kmh,unsigned full_scale);
#define FC_SIGNAL_X 198
