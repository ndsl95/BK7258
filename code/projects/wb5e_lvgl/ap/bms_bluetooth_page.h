#pragma once

#include "bms_ble.h"
#include "lvgl.h"

typedef void (*bms_page_navigate_t)(unsigned page, const char *source);

lv_obj_t *bms_bluetooth_page_create(bms_page_navigate_t navigate);
lv_obj_t *controller_page_create(bms_page_navigate_t navigate);
void bms_bluetooth_page_enter(bool fd);
bool bms_bluetooth_wheel(bool fd, int step, bool long_press);
uint32_t bms_bluetooth_page_revision(bool fd);
void bms_bluetooth_update(bool fd, const bms_ble_snapshot_t *snapshot);
void bms_bluetooth_unavailable(void);
void bms_bluetooth_home_icon_create(lv_obj_t *home);
void bms_bluetooth_home_icon_pause(bool pause);
void dashboard_ntc_start(void);
void dashboard_settings_enter(void);
bool dashboard_settings_wheel(int step, bool hold);
lv_obj_t *dashboard_settings_create(bms_page_navigate_t navigate);
lv_obj_t *dashboard_diag_create(void);
void dashboard_utility_update(const fd_sample_t *fd, const bms_sample_t *pack);
