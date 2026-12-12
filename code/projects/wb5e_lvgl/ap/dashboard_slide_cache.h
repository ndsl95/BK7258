#pragma once

#include "lvgl.h"

bool dashboard_slide_cache_init(lv_display_t *display);
void dashboard_slide_cache_prepare(lv_obj_t *screen, unsigned page);
void dashboard_slide_cache_invalidate_bms(void);
bool dashboard_slide_cache_moving(void);
bool dashboard_slide_cache_start(lv_obj_t *from, lv_obj_t *to, int step, uint32_t duration_ms);
bool dashboard_slide_cache_take_finished(void);
