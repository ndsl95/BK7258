#pragma once
#include <stdint.h>

/* Native 360x360 RGB565. Frame starts as a copy of the immutable painting.
 * amount in [0,1], phase in cycles. No allocation, LVGL or device state. */
void starry_background(uint16_t *frame,const uint16_t *painting,
                       float amount,float phase,int moon_x,int moon_y);
void starry_sun(uint16_t *frame,int x,int y,float amount,float phase,float scale);
