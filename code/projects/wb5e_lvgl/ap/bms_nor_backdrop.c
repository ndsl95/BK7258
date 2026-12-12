#include "bms_nor_backdrop.h"

#include <components/system.h>
#include <os/os.h>
#include "bms_nor_pack.h"
#include "frame_buffer.h"
#include "nor_asset_loader.h"
#include <string.h>

#define TAG "BMS_ASSET"
#define PREFETCH_TIMEOUT_MS 6000u

_Static_assert(BMS_NOR_HEADER_SIZE == NOR_ASSET_HEADER_SIZE && BMS_NOR_CRC_STRIDE == NOR_ASSET_CRC_STRIDE,
               "BMS NOR pack format must match the asset reader");
static const uint8_t pack_header[BMS_NOR_HEADER_SIZE] = BMS_NOR_HEADER_INITIALIZER;
static const uint32_t prefix_crc[] = BMS_NOR_PREFIX_CRC_INITIALIZER;
static const nor_asset_t bms_asset = {
    .address = BMS_NOR_ASSET_ADDRESS,
    .size = BMS_NOR_IMAGE_SIZE,
    .header = pack_header,
    .prefix_crc = prefix_crc,
};

enum { PREFETCH_PENDING, PREFETCH_READY, PREFETCH_FAILED };
static unsigned prefetch_state;
static bool prefetch_paused;
static uint32_t prefetch_started;
static lv_image_dsc_t backdrop = {
    .header = {
        .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_I8,
        .w = BMS_NOR_IMAGE_WIDTH, .h = BMS_NOR_IMAGE_HEIGHT, .stride = BMS_NOR_IMAGE_STRIDE,
    },
    .data_size = BMS_NOR_IMAGE_SIZE,
};

extern void wb5e_qspi_stats(uint32_t *frames, uint32_t *total_ms, uint32_t *max_ms);

static bool finish_prefetch(unsigned state)
{
    unsigned expected = PREFETCH_PENDING;
    return __atomic_compare_exchange_n(&prefetch_state, &expected, state, false,
                                       __ATOMIC_RELEASE, __ATOMIC_RELAXED);
}

bool bms_nor_prefetch_pending(void)
{
    if (__atomic_load_n(&prefetch_state, __ATOMIC_ACQUIRE) != PREFETCH_PENDING) return false;
    if (rtos_get_time() - prefetch_started >= PREFETCH_TIMEOUT_MS && finish_prefetch(PREFETCH_FAILED)) {
        BK_LOGW(TAG, "BMS_PREFETCH_TIMEOUT\r\n");
    }
    return __atomic_load_n(&prefetch_state, __ATOMIC_ACQUIRE) == PREFETCH_PENDING;
}

const lv_image_dsc_t *bms_nor_backdrop(void)
{
    return __atomic_load_n(&prefetch_state, __ATOMIC_ACQUIRE) == PREFETCH_READY ? &backdrop : NULL;
}

void bms_nor_prefetch_pause(bool pause)
{
    __atomic_store_n(&prefetch_paused, pause, __ATOMIC_RELAXED);
}

static bool wait_for_prefetch(void)
{
    while (__atomic_load_n(&prefetch_paused, __ATOMIC_RELAXED) && bms_nor_prefetch_pending()) {
        rtos_delay_milliseconds(5);
    }
    return bms_nor_prefetch_pending();
}

static void prefetch_task(beken_thread_arg_t arg)
{
    (void)arg;
    uint32_t frames = 0, total_ms, max_ms;
    while (bms_nor_prefetch_pending()) {
        wb5e_qspi_stats(&frames, &total_ms, &max_ms);
        if (frames) break;
        rtos_delay_milliseconds(5);
    }

    if (frames && bms_nor_prefetch_pending()) {
        const uint32_t started = rtos_get_time();
        BK_LOGI(TAG, "BMS_PREFETCH_START home_frames_sent=%u\r\n", (unsigned)frames);
        frame_buffer_t *storage = frame_buffer_display_malloc(BMS_NOR_IMAGE_SIZE);
        if (storage) {
            uint32_t clock_hz;
            bk_err_t result = nor_asset_load(&bms_asset, storage->frame, wait_for_prefetch, &clock_hz);
            if (result == BK_OK) {
#ifndef DASHBOARD_STARRY
                /* The original I8 artwork includes two obsolete page marks.
                 * Extend the adjacent background across them after NOR verification. */
                uint8_t *pixels = (uint8_t *)storage->frame + 256 * 4;
                for (unsigned y = 322; y <= 333; ++y) {
                    uint8_t *row = pixels + y * BMS_NOR_IMAGE_STRIDE;
                    memset(row + 168, row[166], 27);
                }
#endif
                backdrop.data = storage->frame;
                if (finish_prefetch(PREFETCH_READY)) {
                    BK_LOGI(TAG, "BMS_PREFETCH_READY bytes=%u crc32=%08x psram=%p elapsed_ms=%u requested_hz=%u\r\n",
                            BMS_NOR_IMAGE_SIZE, BMS_NOR_IMAGE_CRC32, (void *)backdrop.data,
                            (unsigned)(rtos_get_time() - started), (unsigned)clock_hz);
                    rtos_delete_thread(NULL);
                    return;
                }
            }
            frame_buffer_display_free(storage);
            if (result != BK_OK) BK_LOGE(TAG, "BMS_PREFETCH_FAIL result=%d\r\n", result);
        } else {
            BK_LOGE(TAG, "BMS_PREFETCH_FAIL no PSRAM buffer\r\n");
        }
    }
    finish_prefetch(PREFETCH_FAILED);
    rtos_delete_thread(NULL);
}

void bms_nor_prefetch_start(void)
{
    prefetch_started = rtos_get_time();
    bk_err_t result = rtos_core0_create_thread(NULL, CONFIG_LVGL_TASK_PRIORITY - 1,
                                             "bms_prefetch", prefetch_task, 3072, NULL);
    if (result != BK_OK) {
        finish_prefetch(PREFETCH_FAILED);
        BK_LOGE(TAG, "BMS_PREFETCH_FAIL thread result=%d\r\n", result);
    }
}
