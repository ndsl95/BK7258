#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int16_t x_mg, y_mg, z_mg;
    uint32_t timestamp_ms, samples, errors;
} sc7a20_sample_t;

/* Only the I2C0 worker calls poll. All other tasks use the cached sample. */
void sc7a20_poll(void);
bool sc7a20_latest(sc7a20_sample_t *sample);
