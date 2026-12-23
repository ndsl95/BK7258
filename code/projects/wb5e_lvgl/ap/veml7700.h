#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t raw, filtered;
    uint32_t timestamp_ms, samples, errors;
} veml7700_sample_t;

/* Called only by the task that owns PCB1_2 I2C0. */
void veml7700_poll(void);
/* Copies the last sample and reports whether it is fresh. */
bool veml7700_latest(veml7700_sample_t *sample);
