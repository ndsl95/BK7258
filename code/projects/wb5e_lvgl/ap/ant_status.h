#pragma once

#include "dashboard_model.h"
#include <stddef.h>

typedef struct {
    uint8_t bytes[265];
    size_t used;
    uint32_t last_ms;
} ant_stream_t;

bool ant_feed(ant_stream_t *stream, const uint8_t *data, size_t length,
              uint32_t now, bms_sample_t *sample);
