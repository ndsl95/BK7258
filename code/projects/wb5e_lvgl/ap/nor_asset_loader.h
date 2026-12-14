#pragma once

#include <common/bk_err.h>
#include <stdbool.h>
#include <stdint.h>

#define NOR_ASSET_HEADER_SIZE 32u
#define NOR_ASSET_CRC_STRIDE 512u

typedef struct {
    uint32_t address;
    uint32_t size;
    const uint8_t *header;
    const uint32_t *prefix_crc;
    /* Verified payload prefix, never the number of bytes attempted. */
    void (*verified)(uint32_t bytes);
} nor_asset_t;

/* A background reader can yield or cancel between blocks via wait_until_readable. */
bk_err_t nor_asset_load(const nor_asset_t *asset, uint8_t *data,
                        bool (*wait_until_readable)(void), uint32_t *clock_hz);
