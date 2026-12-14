#pragma once
#include "bms_bluetooth_page.h"
void kf_navigation(bms_page_navigate_t cb);
bool kf_cell_wheel(int step,bool hold);
void kf_cell_enter(void);
int kf_board_temp(void);
lv_obj_t *fc_imu_create(void);
void fc_imu_update(bool moving,bool zero);
lv_obj_t *kf_vent_create(void);
void kf_vent_enter(void);
bool kf_vent_wheel(int step,bool hold);
