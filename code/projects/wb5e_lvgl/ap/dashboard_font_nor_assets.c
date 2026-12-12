#include "dashboard_font_nor_assets.h"

#include <components/system.h>
#include <os/os.h>
#include "font_nor_pack.h"
#include "frame_buffer.h"
#include "nor_asset_loader.h"

#define TAG "FONT_ASSET"

_Static_assert(FONT_NOR_HEADER_SIZE == NOR_ASSET_HEADER_SIZE && FONT_NOR_CRC_STRIDE == NOR_ASSET_CRC_STRIDE,
               "Font NOR pack format must match the asset reader");
static const uint8_t pack_header[FONT_NOR_HEADER_SIZE] = FONT_NOR_HEADER_INITIALIZER;
static const uint32_t prefix_crc[] = FONT_NOR_PREFIX_CRC_INITIALIZER;
static const nor_asset_t font_asset = {
    .address = FONT_NOR_ADDRESS,
    .size = FONT_NOR_PAYLOAD_SIZE,
    .header = pack_header,
    .prefix_crc = prefix_crc,
};
static frame_buffer_t *glyph_storage;

#define DECLARE_BINDER(bind, offset) void bind(const uint8_t *bitmap);
FONT_NOR_BITMAPS(DECLARE_BINDER)
#undef DECLARE_BINDER

bool dashboard_font_assets_preload(void)
{
    if (glyph_storage) return true;

    const uint32_t started = rtos_get_time();
    frame_buffer_t *storage = frame_buffer_display_malloc(FONT_NOR_PAYLOAD_SIZE);
    if (!storage) {
        BK_LOGE(TAG, "FONT_PREFETCH_FAIL no PSRAM buffer\r\n");
        return false;
    }

    uint32_t clock_hz;
    const bk_err_t result = nor_asset_load(&font_asset, storage->frame, NULL, &clock_hz);
    if (result != BK_OK) {
        BK_LOGE(TAG, "FONT_PREFETCH_FAIL result=%d\r\n", result);
        frame_buffer_display_free(storage);
        return false;
    }

#define BIND_BITMAP(bind, offset) bind(storage->frame + offset);
    FONT_NOR_BITMAPS(BIND_BITMAP)
#undef BIND_BITMAP
    glyph_storage = storage;
    BK_LOGI(TAG, "FONT_PREFETCH_READY bitmaps=%u bytes=%u crc32=%08x psram=%p elapsed_ms=%u requested_hz=%u\r\n",
            FONT_NOR_BITMAP_COUNT, FONT_NOR_PAYLOAD_SIZE, FONT_NOR_CRC32,
            (void *)storage->frame, (unsigned)(rtos_get_time() - started), (unsigned)clock_hz);
    return true;
}
