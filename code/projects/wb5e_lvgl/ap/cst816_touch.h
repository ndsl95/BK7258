#pragma once

#include "lvgl.h"

/* Runs on the LVGL task for each new sample, in the panel's native axes. */
typedef void (*cst816_touch_sample_cb_t)(lv_indev_t *indev, const lv_indev_data_t *sample,
                                        bool cancelled);

/* Called once during UI setup with the LVGL display lock held. */
void cst816_touch_start(lv_display_t *display, cst816_touch_sample_cb_t on_sample);
void cst816_touch_log_status(void);
