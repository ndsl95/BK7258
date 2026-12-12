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

typedef struct {
    uint8_t frame[16], used;
    uint32_t last_byte, motion_at, voltage_at, controller_at, motor_at;
} fd_stream_t;

bool fd_feed(fd_stream_t *s, const uint8_t *data, unsigned len, uint32_t now, fd_sample_t *out);
bool fd_expire(const fd_stream_t *s, uint32_t now, fd_sample_t *out);
void fd_command(uint8_t frame[8], bool open);
