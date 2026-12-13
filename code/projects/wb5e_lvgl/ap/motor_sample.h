#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int16_t rpm;
    uint16_t decivolts;
    uint8_t gear;
    uint16_t faults;
    int8_t controller_c, motor_c;
    bool motion_valid, voltage_valid, controller_valid, motor_valid;
} fd_sample_t;
