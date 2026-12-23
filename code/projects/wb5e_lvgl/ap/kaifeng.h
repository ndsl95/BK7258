#pragma once
#include <stdbool.h>
#ifdef DASHBOARD_STARRY_FIVE
unsigned star_event(unsigned active, int step, bool hold, int x, int y, bool moving);
const char *star_theme_name(void);
void star_enter(unsigned screen);
void star_list_page(unsigned screen, int direction);
void star_direct(unsigned screen);
void star_queue_touch(unsigned screen, int x, int y, bool hold);
bool star_backlight(unsigned value);
unsigned star_brightness(void);
unsigned star_brightness_sensitivity(void);
#endif
#ifdef DASHBOARD_KAIFENG_NOR
void kf_wait_splash_frame(void);
bool kf_boot_begin(void);
bool kf_boot_read(void);
void kf_boot_finish(void);
#endif
#include "bms_bluetooth_page.h"
void kf_navigation(bms_page_navigate_t cb, void (*press)(unsigned));
bool kf_cell_wheel(int step,bool hold);
void kf_cell_enter(void);
int kf_board_temp(void);
lv_obj_t *fc_imu_create(void);
void kf_imu_status(void);
void fc_imu_update(bool moving,bool zero);
lv_obj_t *kf_vent_create(void);
void kf_vent_enter(void);
bool kf_vent_wheel(int step,bool hold);
