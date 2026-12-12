#pragma once

#include "dashboard_model.h"
#include "lvgl.h"

lv_obj_t *bms_page_create(const bms_sample_t *sample);
void bms_page_update(const bms_sample_t *sample);
