#include "nor_asset_loader.h"

#include <components/system.h>
#include <os/os.h>
#include <string.h>
#include "bms_spi_nor.h"

#define TAG "NOR_ASSET"
#define RETRY_CLOCK_HZ 13000000u
#define MIN_RETRY_CLOCK_HZ 6500000u

_Static_assert(BMS_SPI_NOR_READ_CHUNK % NOR_ASSET_CRC_STRIDE == 0,
               "Read chunks must end on CRC boundaries");

static uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t size)
{
    for (size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
        }
    }
    return crc;
}

static bk_err_t load_open_asset(const nor_asset_t *asset, uint8_t *data, uint32_t capacity,
                                bool (*wait_until_readable)(void), uint32_t *clock_hz,
                                size_t chunk_size)
{
    uint8_t header[NOR_ASSET_HEADER_SIZE];
    const uint32_t payload = asset->address + sizeof(header);
    if (payload > capacity || asset->size > capacity - payload) return BK_ERR_PARAM;
    BK_RETURN_ON_ERR(bms_spi_nor_read(asset->address, header, sizeof(header)));
    if (memcmp(header, asset->header, sizeof(header)) != 0) {
        BK_LOGE(TAG, "Resource header does not match at 0x%06x\r\n", (unsigned)asset->address);
        return BK_FAIL;
    }
    if (*clock_hz != BMS_SPI_NOR_DEFAULT_CLOCK_HZ) {
        BK_RETURN_ON_ERR(bms_spi_nor_set_clock(*clock_hz));
    }

    uint32_t crc = UINT32_MAX;
    bool retried_at_data_clock = false;
    for (size_t pos = 0; pos < asset->size;) {
        if (wait_until_readable && !wait_until_readable()) return BK_FAIL;
        const size_t remaining = asset->size - pos;
        const size_t chunk = remaining < chunk_size ? remaining : chunk_size;
        const uint32_t expected_crc = asset->prefix_crc[(pos + chunk - 1) / NOR_ASSET_CRC_STRIDE];
        bk_err_t result = bms_spi_nor_read(payload + pos, data + pos, chunk);
        if (result == BK_OK) {
            const uint32_t next_crc = crc32_update(crc, data + pos, chunk);
            if (~next_crc == expected_crc) {
                crc = next_crc;
                pos += chunk;
                if (asset->verified) asset->verified(pos);
                retried_at_data_clock = false;
                if (wait_until_readable) rtos_delay_milliseconds(1);
                continue;
            }
            BK_LOGW(TAG, "Block CRC32 address=0x%06x expected=%08x actual=%08x\r\n",
                    (unsigned)(payload + pos), (unsigned)expected_crc, (unsigned)~next_crc);
            result = BK_FAIL;
        }
        if (*clock_hz == BMS_SPI_NOR_DATA_CLOCK_HZ && !retried_at_data_clock) {
            retried_at_data_clock = true;
            BK_LOGW(TAG, "Retry block address=0x%06x clock=%u result=%d\r\n",
                    (unsigned)(payload + pos), (unsigned)*clock_hz, result);
            continue;
        }
        if (*clock_hz <= BMS_SPI_NOR_DEFAULT_CLOCK_HZ) return result;

        /* Retry this block without rereading the verified prefix. */
        *clock_hz = *clock_hz == BMS_SPI_NOR_DATA_CLOCK_HZ ? RETRY_CLOCK_HZ
                  : *clock_hz == RETRY_CLOCK_HZ ? MIN_RETRY_CLOCK_HZ
                  : BMS_SPI_NOR_DEFAULT_CLOCK_HZ;
        BK_LOGW(TAG, "Retry block at lower clock address=0x%06x clock=%u result=%d\r\n",
                (unsigned)(payload + pos), (unsigned)*clock_hz, result);
        BK_RETURN_ON_ERR(bms_spi_nor_set_clock(*clock_hz));
    }
    return BK_OK;
}

static bk_err_t read_asset(const nor_asset_t *asset, uint8_t *data,
                           bool (*wait_until_readable)(void), uint32_t *clock_hz, size_t chunk_size)
{
    uint32_t capacity;
    BK_RETURN_ON_ERR(bms_spi_nor_open(BMS_SPI_NOR_DEFAULT_CLOCK_HZ, &capacity));
    const bk_err_t result = load_open_asset(asset, data, capacity, wait_until_readable, clock_hz, chunk_size);
    bms_spi_nor_close();
    return result;
}

bk_err_t nor_asset_load(const nor_asset_t *asset, uint8_t *data,
                        bool (*wait_until_readable)(void), uint32_t *clock_hz)
{
    *clock_hz = BMS_SPI_NOR_DATA_CLOCK_HZ;
    bk_err_t result = read_asset(asset, data, wait_until_readable, clock_hz, BMS_SPI_NOR_READ_CHUNK);
    if (result != BK_OK && (!wait_until_readable || wait_until_readable())) {
        BK_LOGW(TAG, "Retry resource at 0x%06x using safe clock, result=%d\r\n",
                (unsigned)asset->address, result);
        *clock_hz = BMS_SPI_NOR_DEFAULT_CLOCK_HZ;
        result = read_asset(asset, data, wait_until_readable, clock_hz, NOR_ASSET_CRC_STRIDE);
    }
    return result;
}
