#pragma once
#include "lvgl.h"

#ifdef DASHBOARD_BMS_NOR
#define HYPERX_IMAGE_DESCRIPTOR lv_image_dsc_t
bool hyperx_assets_preload(void);
#else
#define HYPERX_IMAGE_DESCRIPTOR const lv_image_dsc_t
#endif

extern HYPERX_IMAGE_DESCRIPTOR hyperx_backplate;
extern HYPERX_IMAGE_DESCRIPTOR hyperx_illuminated;
extern HYPERX_IMAGE_DESCRIPTOR hyperx_digit_0;
extern HYPERX_IMAGE_DESCRIPTOR hyperx_digit_1;
extern HYPERX_IMAGE_DESCRIPTOR hyperx_digit_2;
extern HYPERX_IMAGE_DESCRIPTOR hyperx_digit_3;
extern HYPERX_IMAGE_DESCRIPTOR hyperx_digit_4;
extern HYPERX_IMAGE_DESCRIPTOR hyperx_digit_5;
extern HYPERX_IMAGE_DESCRIPTOR hyperx_digit_6;
extern HYPERX_IMAGE_DESCRIPTOR hyperx_digit_7;
extern HYPERX_IMAGE_DESCRIPTOR hyperx_digit_8;
extern HYPERX_IMAGE_DESCRIPTOR hyperx_digit_9;
extern const lv_image_dsc_t * const hyperx_digits[10];

#undef HYPERX_IMAGE_DESCRIPTOR
