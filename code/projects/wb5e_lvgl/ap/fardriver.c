/* FarDriver-BLE-GFX- 20977be, XE PRO profile. Only Open and KeepAlive. */
#include "fardriver.h"
#include <string.h>

void fd_command(uint8_t frame[8], bool open)
{
    uint8_t cmd[] = {0xaa, 0x13, 0xec, 7, open ? 1 : 0x5f, open ? 0xf1 : 0x5f, 0, 0};
    for (unsigned i = 0; i < 6; ++i) cmd[6] += cmd[i];
    cmd[7] = ~cmd[6];
    memcpy(frame, cmd, sizeof(cmd));
}

static uint16_t le16(const uint8_t *p) { return p[0] | ((unsigned)p[1] << 8); }

static uint16_t checksum(const uint8_t *p, bool esp_table)
{
    uint16_t crc = 0x7f3c;
    for (unsigned i = 0; i < 14; ++i) {
        crc ^= p[i];
        bool adjust = esp_table && (crc & 0xf8) == 0xd0;
        for (unsigned j = 0; j < 8; ++j)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xa001 : 0);
        /* 20977be FD_CRC_HI[0xd0..0xd7] flips the low bit. */
        if (adjust) crc ^= 1;
    }
    return crc;
}

static bool valid(const uint8_t *p)
{
    if ((p[1] & 63) >= 55) return false;
    uint16_t wire = le16(p+14);
    return wire == checksum(p, false) || wire == checksum(p, true);
}

bool fd_feed(fd_stream_t *s, const uint8_t *data, unsigned len, uint32_t now, fd_sample_t *out)
{
    if (now - s->last_byte > 1000) s->used = 0;
    s->last_byte = now;
    bool updated = false;
    uint8_t *p = s->frame;
    while (len--) {
        uint8_t b = *data++;
        if (!s->used && b != 0xaa) continue;
        p[s->used++] = b;
        if (s->used < sizeof(s->frame)) continue;
        if (!valid(p)) {
            unsigned skip = 1;
            while (skip < s->used && p[skip] != 0xaa) ++skip;
            s->used -= skip;
            memmove(p, p+skip, s->used);
            continue;
        }
        s->used = 0;
        /* E2/E8 repeat every seven IDs, except the final group starts at 48. */
        unsigned id = p[1] & 63;
        unsigned slot = id >= 48 ? id - 48 : id % 7;
        if (slot == 0) {
            unsigned code = (p[2] >> 2) & 3;
            out->gear = !(p[2] & 1) ? 0 : code < 3 ? code + 1 : 255;
            /* XE PRO: the ESP32-S3 fault list excludes selector bits 2 and 3. */
            out->faults = le16(p+4) & 0xfff3;
            out->rpm = (int16_t)le16(p+6);
            s->motion_at = now;
            updated = out->motion_valid = true;
        } else if (slot == 1 && le16(p+2) <= 2000) {
            out->decivolts = le16(p+2);
            s->voltage_at = now;
            updated = out->voltage_valid = true;
        } else if (id == 4) {
            out->controller_c = (int8_t)p[4];
            out->controller_valid = out->controller_c > -40;
            s->controller_at = now;
        } else if (id == 13) {
            out->motor_c = (int8_t)p[2];
            out->motor_valid = out->motor_c > -40;
            s->motor_at = now;
        }
    }
    return updated;
}

bool fd_expire(const fd_stream_t *s, uint32_t now, fd_sample_t *out)
{
    bool changed = false;
    if (out->motion_valid && now - s->motion_at > 2000) {
        out->motion_valid = false;
        changed = true;
    }
    if (out->voltage_valid && now - s->voltage_at > 2000) {
        out->voltage_valid = false;
        changed = true;
    }
    if (out->controller_valid && now - s->controller_at > 10000) {
        out->controller_valid = false;
        changed = true;
    }
    if (out->motor_valid && now - s->motor_at > 10000) {
        out->motor_valid = false;
        changed = true;
    }
    return changed;
}
