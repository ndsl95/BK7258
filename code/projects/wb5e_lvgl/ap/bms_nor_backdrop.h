#pragma once

#include "lvgl.h"

void bms_nor_prefetch_start(void);
void bms_nor_prefetch_pause(bool pause);
bool bms_nor_prefetch_pending(void);
const lv_image_dsc_t *bms_nor_backdrop(void);
