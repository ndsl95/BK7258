#include "hyperx_assets.h"

#include <components/system.h>
#include <os/os.h>
#include "frame_buffer.h"
#include "hyperx_nor_pack.h"
#include "nor_asset_loader.h"

#define TAG "HYPERX_ASSET"

_Static_assert(HYPERX_NOR_HEADER_SIZE == NOR_ASSET_HEADER_SIZE && HYPERX_NOR_CRC_STRIDE == NOR_ASSET_CRC_STRIDE,
               "HyperX NOR pack format must match the asset reader");
static const uint8_t pack_header[HYPERX_NOR_HEADER_SIZE] = HYPERX_NOR_HEADER_INITIALIZER;
static const uint32_t prefix_crc[] = HYPERX_NOR_PREFIX_CRC_INITIALIZER;
static const nor_asset_t hyperx_asset = {
    .address = HYPERX_NOR_ADDRESS,
    .size = HYPERX_NOR_PAYLOAD_SIZE,
    .header = pack_header,
    .prefix_crc = prefix_crc,
};
static frame_buffer_t *image_storage;

#define DEFINE_IMAGE(name, format, width, height, image_stride, offset, length) \
    lv_image_dsc_t name = { \
        .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = format, .w = width, \
                    .h = height, .stride = image_stride }, \
        .data_size = length, \
    };
HYPERX_NOR_IMAGES(DEFINE_IMAGE)
#undef DEFINE_IMAGE

const lv_image_dsc_t * const hyperx_digits[10] = {
    &hyperx_digit_0, &hyperx_digit_1, &hyperx_digit_2, &hyperx_digit_3, &hyperx_digit_4,
    &hyperx_digit_5, &hyperx_digit_6, &hyperx_digit_7, &hyperx_digit_8, &hyperx_digit_9,
};

bool hyperx_assets_preload(void)
{
    if (image_storage) return true;

    const uint32_t started = rtos_get_time();
    frame_buffer_t *storage = frame_buffer_display_malloc(HYPERX_NOR_PAYLOAD_SIZE);
    if (!storage) {
        BK_LOGE(TAG, "HYPERX_PREFETCH_FAIL no PSRAM buffer\r\n");
        return false;
    }
    uint32_t clock_hz;
    const bk_err_t result = nor_asset_load(&hyperx_asset, storage->frame, NULL, &clock_hz);
    if (result != BK_OK) {
        BK_LOGE(TAG, "HYPERX_PREFETCH_FAIL result=%d\r\n", result);
        frame_buffer_display_free(storage);
        return false;
    }

#define BIND_IMAGE(name, format, width, height, stride, offset, length) name.data = storage->frame + offset;
    HYPERX_NOR_IMAGES(BIND_IMAGE)
#undef BIND_IMAGE
    image_storage = storage;
    BK_LOGI(TAG, "HYPERX_PREFETCH_READY images=%u bytes=%u crc32=%08x psram=%p elapsed_ms=%u requested_hz=%u\r\n",
            HYPERX_NOR_IMAGE_COUNT, HYPERX_NOR_PAYLOAD_SIZE, HYPERX_NOR_CRC32,
            (void *)storage->frame, (unsigned)(rtos_get_time() - started), (unsigned)clock_hz);
    return true;
}
