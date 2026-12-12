#include <bk_private/bk_init.h>
#include <components/system.h>
#include <os/os.h>
#include <string.h>
#include "bms_nor_pack.h"
#include "bms_spi_nor.h"
#include "font_nor_pack.h"
#include "hyperx_nor_pack.h"

#define TAG "BMS_INSTALL"

static const struct {
    uint8_t header[BMS_NOR_HEADER_SIZE];
    uint8_t pixels[BMS_NOR_IMAGE_SIZE];
} bms_asset = {
    .header = BMS_NOR_HEADER_INITIALIZER,
    .pixels = {
#include "bms_backdrop.inc"
    },
};

static const uint8_t hyperx_asset[] = {
#include "hyperx_nor_bytes.inc"
};

#ifndef STARRY_INSTALL
static const uint8_t font_asset[] = {
#include "font_nor_bytes.inc"
};
#endif

_Static_assert(sizeof(hyperx_asset) == HYPERX_NOR_HEADER_SIZE + HYPERX_NOR_PAYLOAD_SIZE,
               "Installer image must match the HyperX package");
#ifdef STARRY_INSTALL
_Static_assert(HYPERX_NOR_ADDRESS == 0x600000 && sizeof(hyperx_asset) == 543552 &&
               BMS_NOR_ASSET_ADDRESS == 0x700000 && sizeof(bms_asset) == 130656,
               "Theme must fit the standard dashboard and BMS slots");

static uint8_t sector[4096];
static uint8_t check[2048];

/* Confirm both slots before modifying either. A blank header can be resumed. */
static bk_err_t check_slot(uint32_t base, const uint8_t *image)
{
    uint8_t head[32];
    BK_RETURN_ON_ERR(bms_spi_nor_read(base, head, sizeof(head)));
    if (!memcmp(head, image, 16)) return BK_OK;
    for (unsigned i = 0; i < sizeof(head); ++i) {
        if (head[i] != 0xff) return BK_FAIL;
    }
    return BK_OK;
}

static bk_err_t replace_image(uint32_t base, const uint8_t *image, size_t size,
                              unsigned *pages_written)
{
    /* Write the header sector last. Preserve bytes beyond the final image page. */
    for (size_t n = (size + sizeof(sector) - 1) / sizeof(sector); n > 0; --n) {
        size_t pos = (n - 1) * sizeof(sector);
        uint32_t address = base + pos;
        size_t count = size - pos < sizeof(sector) ? size - pos : sizeof(sector);
        for (size_t i = 0; i < sizeof(sector); i += sizeof(check)) {
            BK_RETURN_ON_ERR(bms_spi_nor_read(address + i, sector + i, sizeof(check)));
            BK_RETURN_ON_ERR(bms_spi_nor_read(address + i, check, sizeof(check)));
            if (memcmp(check, sector + i, sizeof(check))) return BK_FAIL;
        }
        if (!memcmp(sector, image + pos, count)) continue;
        memcpy(sector, image + pos, count);
        BK_RETURN_ON_ERR(bms_spi_nor_erase_image_sector(address));
        for (size_t j = sizeof(sector); j > 0; j -= BMS_SPI_NOR_PAGE_SIZE) {
            size_t i = j - BMS_SPI_NOR_PAGE_SIZE;
            BK_RETURN_ON_ERR(bms_spi_nor_program_page(address + i, sector + i, BMS_SPI_NOR_PAGE_SIZE));
            ++*pages_written;
        }
        for (size_t i = 0; i < sizeof(sector); i += sizeof(check)) {
            BK_RETURN_ON_ERR(bms_spi_nor_read(address + i, check, sizeof(check)));
            if (memcmp(check, sector + i, sizeof(check))) return BK_FAIL;
        }
    }
    return BK_OK;
}
#else
_Static_assert(sizeof(font_asset) == FONT_NOR_HEADER_SIZE + FONT_NOR_PAYLOAD_SIZE,
               "Installer image must match the font package");
_Static_assert(HYPERX_NOR_ADDRESS + sizeof(hyperx_asset) <= FONT_NOR_ADDRESS &&
               FONT_NOR_ADDRESS + sizeof(font_asset) <= BMS_NOR_ASSET_ADDRESS,
               "The three NOR assets must not overlap");
static bk_err_t install_asset(uint32_t base, const uint8_t *image, size_t size,
                              unsigned *pages_written)
{
    uint8_t page[BMS_SPI_NOR_PAGE_SIZE];

    /* Inspect every page before committing any write. Exact pages can be resumed after reset. */
    for (size_t pos = 0; pos < size; pos += sizeof(page)) {
        const size_t remaining = size - pos;
        const size_t count = remaining < sizeof(page) ? remaining : sizeof(page);
        BK_RETURN_ON_ERR(bms_spi_nor_read(base + pos, page, count));
        if (memcmp(page, image + pos, count) == 0) continue;
        for (size_t i = 0; i < count; ++i) {
            if (page[i] == 0xff) continue;
            BK_LOGE(TAG, "occupied resource page at 0x%06x\r\n", (unsigned)(base + pos));
            return BK_FAIL;
        }
    }

    for (size_t pos = 0; pos < size; pos += sizeof(page)) {
        const size_t remaining = size - pos;
        const size_t count = remaining < sizeof(page) ? remaining : sizeof(page);
        const uint32_t address = base + pos;
        BK_RETURN_ON_ERR(bms_spi_nor_read(address, page, count));
        if (memcmp(page, image + pos, count) == 0) continue;
        bk_err_t result = bms_spi_nor_program_page(address, image + pos, count);
        if (result != BK_OK) {
            BK_LOGE(TAG, "program failed at 0x%06x result=%d\r\n", (unsigned)address, result);
            return result;
        }
        BK_RETURN_ON_ERR(bms_spi_nor_read(address, page, count));
        if (memcmp(page, image + pos, count) != 0) {
            BK_LOGE(TAG, "readback mismatch at 0x%06x\r\n", (unsigned)address);
            return BK_FAIL;
        }
        ++*pages_written;
    }
    return BK_OK;
}

#endif

static void install_task(beken_thread_arg_t arg)
{
    (void)arg;
    uint32_t capacity = 0;
    unsigned bms_pages = 0;
    unsigned hyperx_pages = 0;
    unsigned font_pages = 0;
    bk_err_t result = bms_spi_nor_open(BMS_SPI_NOR_DEFAULT_CLOCK_HZ, &capacity);
    if (result == BK_OK) {
#ifdef STARRY_INSTALL
        if (capacity < 0x720000u) result = BK_ERR_PARAM;
        if (result == BK_OK) result = check_slot(HYPERX_NOR_ADDRESS, hyperx_asset);
        if (result == BK_OK) result = check_slot(BMS_NOR_ASSET_ADDRESS, (const uint8_t *)&bms_asset);
        if (result == BK_OK) {
            BK_LOGI(TAG, "STARRY_REPLACE starting BMS and home image slots\r\n");
            result = replace_image(BMS_NOR_ASSET_ADDRESS, (const uint8_t *)&bms_asset,
                                   sizeof(bms_asset), &bms_pages);
        }
        if (result == BK_OK) {
            BK_LOGI(TAG, "STARRY_BMS PASS pages=%u\r\n", bms_pages);
            result = replace_image(HYPERX_NOR_ADDRESS, hyperx_asset, sizeof(hyperx_asset), &hyperx_pages);
        }
#else
        if (BMS_NOR_ASSET_ADDRESS + sizeof(bms_asset) > capacity) {
            result = BK_ERR_PARAM;
        } else {
            result = install_asset(BMS_NOR_ASSET_ADDRESS, (const uint8_t *)&bms_asset,
                                   sizeof(bms_asset), &bms_pages);
        }
        if (result == BK_OK) {
            BK_LOGI(TAG, "BMS_NOR_VERIFY PASS address=0x%06x bytes=%u crc32=%08x pages_written=%u\r\n",
                    BMS_NOR_ASSET_ADDRESS, BMS_NOR_IMAGE_SIZE, BMS_NOR_IMAGE_CRC32, bms_pages);
            BK_LOGI(TAG, "HYPERX_NOR_INSTALL address=0x%06x bytes=%u\r\n",
                    HYPERX_NOR_ADDRESS, (unsigned)sizeof(hyperx_asset));
            result = install_asset(HYPERX_NOR_ADDRESS, hyperx_asset,
                                   sizeof(hyperx_asset), &hyperx_pages);
        }
        if (result == BK_OK) {
            BK_LOGI(TAG, "HYPERX_NOR_VERIFY PASS address=0x%06x bytes=%u crc32=%08x pages_written=%u\r\n",
                    HYPERX_NOR_ADDRESS, HYPERX_NOR_PAYLOAD_SIZE, HYPERX_NOR_CRC32, hyperx_pages);
            BK_LOGI(TAG, "FONT_NOR_INSTALL address=0x%06x bytes=%u\r\n",
                    FONT_NOR_ADDRESS, (unsigned)sizeof(font_asset));
            result = install_asset(FONT_NOR_ADDRESS, font_asset, sizeof(font_asset), &font_pages);
        }
#endif
        bms_spi_nor_close();
    }

    for (;;) {
        if (result == BK_OK) {
#ifdef STARRY_INSTALL
            BK_LOGI(TAG, "STARRY_VERIFY PASS home=%08x bms=%08x pages=%u/%u\r\n",
                    HYPERX_NOR_CRC32, BMS_NOR_IMAGE_CRC32, hyperx_pages, bms_pages);
#else
            BK_LOGI(TAG, "FONT_NOR_VERIFY PASS address=0x%06x bytes=%u crc32=%08x pages_written=%u\r\n",
                    FONT_NOR_ADDRESS, FONT_NOR_PAYLOAD_SIZE, FONT_NOR_CRC32, font_pages);
#endif
        } else {
            BK_LOGE(TAG, "ASSET_NOR_VERIFY FAIL result=%d bms_pages=%u hyperx_pages=%u font_pages=%u\r\n",
                    result, bms_pages, hyperx_pages, font_pages);
        }
        rtos_delay_milliseconds(3000);
    }
}

int main(void)
{
    bk_init();
    bk_err_t result = rtos_core0_create_thread(NULL, BEKEN_DEFAULT_WORKER_PRIORITY,
                                             "bms_install", install_task, 3072, NULL);
    if (result != BK_OK) BK_LOGE(TAG, "installer start failed result=%d\r\n", result);
    return 0;
}
