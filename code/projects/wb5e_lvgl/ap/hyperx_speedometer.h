#ifndef HYPERX_SPEEDOMETER_H
#define HYPERX_SPEEDOMETER_H
#include "lvgl.h"
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void hyperx_speedometer_create(lv_obj_t *parent);
bool hyperx_speedometer_starting(void);
void hyperx_speedometer_pause_animations(bool pause);

typedef enum {
    HYPERX_BEAM_OFF,
    HYPERX_BEAM_LOW,
    HYPERX_BEAM_HIGH,
} hyperx_beam_t;

/* Call from the LVGL thread or with its display lock held. The turn inputs
   are enables; the instrument generates a shared blink phase. */
void hyperx_speedometer_set_lights(bool left, hyperx_beam_t beam, bool right);
void hyperx_speedometer_set_status(uint8_t gear, int soc);
void hyperx_speedometer_set_power(bool voltage_valid, uint16_t decivolts,
                                 bool current_valid, int16_t deciamps);

/* 整数接口：读数按 1 km/h 跳（沿用原接口） */
void hyperx_speedometer_set_speed(int speed_kmh);

/* 浮点接口：指针/光带按亚 km/h 连续走，数字仍按整数跳。
   用来突破“5 秒扫 160 就只能是 32 次/秒”的观感上限。 */
void hyperx_speedometer_set_speed_f(float speed_kmh);

#ifdef __cplusplus
}
#endif
#endif
