#ifndef DASHBOARD_MODEL_H
#define DASHBOARD_MODEL_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t deci_kmh, decivolts;
    int16_t deciamps;
    uint8_t turn;
    bool power_valid, beam_on, high_beam, boot_demo;
} dashboard_sample_t;

enum { BMS_CELL_COUNT = 32 };
typedef struct {
    uint16_t cell_mv[BMS_CELL_COUNT];
    uint32_t pack_mv;
    uint16_t spread_mv;
    int16_t deciamps;
    uint8_t soc, low_index, high_index, count;
} bms_sample_t;

bool dashboard_model_start(void);
bool dashboard_model_boot_demo(void);
void dashboard_model_pause(bool pause);
bool dashboard_model_scenario(unsigned scenario);
bool dashboard_model_demo_speed(unsigned speed);
bool dashboard_model_take(dashboard_sample_t *sample);

#endif
