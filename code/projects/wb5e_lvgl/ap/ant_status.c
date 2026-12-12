#include "ant_status.h"
#include <string.h>

static uint16_t read16(const uint8_t *p)
{
    return p[0] | ((uint16_t)p[1] << 8);
}

static bool parse_status(const uint8_t *p, size_t n, bms_sample_t *out)
{
    if (n < 118 || p[2] != 0x11 || p[n-2] != 0xaa || p[n-1] != 0x55) return false;
    uint16_t crc = 0xffff;
    for (size_t i = 1; i < n - 4; ++i) {
        crc ^= p[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xa001 : 0);
    }
    if (crc != read16(p + n - 4)) return false;
    unsigned temps = p[8], count = p[9];
    unsigned offset = 2 * (temps + count);
    if (!count || count > BMS_CELL_COUNT || temps > 6 || 116 + offset > n) return false;
    int current = -(int16_t)read16(p + 40 + offset);
    unsigned soc = read16(p + 42 + offset);
    if (soc > 100 || current > INT16_MAX) return false;
    bms_sample_t s = {.count = count, .pack_mv = read16(p + 38 + offset) * 10u,
                      .deciamps = current, .soc = soc};
    for (unsigned i = 0; i < count; ++i) {
        s.cell_mv[i] = read16(p + 34 + 2 * i);
        if (s.cell_mv[i] < s.cell_mv[s.low_index]) s.low_index = i;
        if (s.cell_mv[i] > s.cell_mv[s.high_index]) s.high_index = i;
    }
    s.spread_mv = s.cell_mv[s.high_index] - s.cell_mv[s.low_index];
    *out = s;
    return true;
}

bool ant_feed(ant_stream_t *stream, const uint8_t *data, size_t length,
              uint32_t now, bms_sample_t *sample)
{
    if (now - stream->last_ms > 1000) stream->used = 0;
    stream->last_ms = now;
    bool valid = false;
    uint8_t *p = stream->bytes;
    while (length--) {
        p[stream->used++] = *data++;
        while (stream->used) {
            size_t skip = 1;
            if (p[0] == 0x7e && (stream->used < 2 || p[1] == 0xa1)) {
                if (stream->used < 6 || stream->used < 10u + p[5]) break;
                if (parse_status(p, 10u + p[5], sample)) {
                    valid = true;
                    skip = 10u + p[5];
                }
            }
            stream->used -= skip;
            memmove(p, p + skip, stream->used);
        }
    }
    return valid;
}
