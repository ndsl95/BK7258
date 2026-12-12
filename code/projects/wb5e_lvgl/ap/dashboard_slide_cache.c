#include "dashboard_slide_cache.h"
#include "bms_bluetooth_page.h"

#include <components/system.h>
#include <os/os.h>
#include "frame_buffer.h"

#define TAG "dash_cache"
#define PAGE_COLOR_FORMAT LV_COLOR_FORMAT_RGB565

typedef struct {
    frame_buffer_t *storage;
    lv_draw_buf_t pixels;
    lv_obj_t *image;
} slide_page_t;

static slide_page_t outgoing, incoming;
static struct {
    slide_page_t page;
    lv_obj_t *screen;
    uint32_t revision;
} previews[3];
static bool motion_started;
static lv_obj_t *slide_screen;
static int32_t width, height, incoming_start;
static uint32_t page_bytes;
static bool slide_finished;

extern bool wb5e_copy_composed_rgb565(const lv_obj_t *screen, uint16_t *out, uint32_t size);

static bool allocate_page(slide_page_t *page, uint32_t stride)
{
    /* lv_draw_buf_reshape includes alignment padding in its size check. */
    const uint32_t storage_size = page_bytes + LV_DRAW_BUF_ALIGN;
    page->storage = frame_buffer_display_malloc(storage_size);
    if (!page->storage) return false;
    if (lv_draw_buf_init(&page->pixels, width, height, PAGE_COLOR_FORMAT, stride,
                         page->storage->frame, storage_size) == LV_RESULT_OK) return true;
    frame_buffer_display_free(page->storage);
    page->storage = NULL;
    return false;
}

static void create_page_image(slide_page_t *page)
{
    page->image = lv_image_create(slide_screen);
    lv_obj_remove_style_all(page->image);
    lv_obj_set_size(page->image, width, height);
    lv_image_set_src(page->image, &page->pixels);
}

bool dashboard_slide_cache_init(lv_display_t *display)
{
    width = lv_display_get_horizontal_resolution(display);
    height = lv_display_get_vertical_resolution(display);
    const uint32_t stride = lv_draw_buf_width_to_stride(width, PAGE_COLOR_FORMAT);
    page_bytes = stride * height;
    if (!allocate_page(&outgoing, stride)) return false;
    if (!allocate_page(&incoming, stride)) {
        frame_buffer_display_free(outgoing.storage);
        outgoing.storage = NULL;
        return false;
    }

    slide_screen = lv_obj_create(NULL);
    lv_obj_remove_style_all(slide_screen);
    lv_obj_remove_flag(slide_screen, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(slide_screen, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(slide_screen, LV_OPA_COVER, 0);
    create_page_image(&outgoing);
    create_page_image(&incoming);
    for (unsigned i = 0; i < 3; ++i) {
        if (!allocate_page(&previews[i].page, stride)) break;
    }
    BK_LOGI(TAG, "DASH_CACHE_INIT bytes=%u outgoing=%p incoming=%p\r\n",
            (unsigned)(page_bytes * 2), outgoing.pixels.data, incoming.pixels.data);
    return true;
}

static bool take_snapshot(lv_obj_t *screen, slide_page_t *page)
{
    /* The live-screen fallback can leave its outgoing screen off canvas. */
    lv_obj_set_pos(screen, 0, 0);
    lv_obj_update_layout(screen);
    if (lv_obj_get_width(screen) != width || lv_obj_get_height(screen) != height) return false;
    return lv_snapshot_take_to_draw_buf(screen, PAGE_COLOR_FORMAT, &page->pixels) == LV_RESULT_OK &&
           page->pixels.header.w == width && page->pixels.header.h == height;
}

void dashboard_slide_cache_invalidate_bms(void)
{
    previews[0].screen = NULL;
}

bool dashboard_slide_cache_moving(void)
{
    return motion_started;
}

void dashboard_slide_cache_prepare(lv_obj_t *screen, unsigned page)
{
    if (page < 2 || page > 4) return;
    const unsigned i = page - 2;
    const uint32_t revision = i ? bms_bluetooth_page_revision(i == 2) : 0;
    if (!previews[i].page.storage || (previews[i].screen == screen && previews[i].revision == revision)) return;
    previews[i].screen = NULL;
    uint32_t started = rtos_get_time();
    if (take_snapshot(screen, &previews[i].page)) {
        previews[i].screen = screen;
        previews[i].revision = revision;
        BK_LOGI(TAG, "DASH_PREVIEW page=%u ms=%u psram=%p\r\n", i + 2,
                (unsigned)(rtos_get_time() - started), previews[i].page.pixels.data);
    }
}

static void move_pages(void *object, int32_t x)
{
    (void)object;
    if (x != 0) motion_started = true;
    lv_obj_set_x(outgoing.image, x);
    lv_obj_set_x(incoming.image, x + incoming_start);
}

static void slide_complete(lv_anim_t *animation)
{
    (void)animation;
    slide_finished = true;
}

bool dashboard_slide_cache_start(lv_obj_t *from, lv_obj_t *to, int step, uint32_t duration_ms)
{
    if (!slide_screen) return false;

    const uint32_t started = rtos_get_time();
    const bool copied = wb5e_copy_composed_rgb565(from, (uint16_t *)outgoing.pixels.data, page_bytes);
    lv_draw_buf_t *target = &incoming.pixels;
    for (unsigned i = 0; i < 3; ++i) {
        if (previews[i].screen == to && (!i || previews[i].revision == bms_bluetooth_page_revision(i == 2))) {
            target = &previews[i].page.pixels;
        }
    }
    const bool prepared = target != &incoming.pixels;
    if ((!copied && !take_snapshot(from, &outgoing)) || (!prepared && !take_snapshot(to, &incoming))) {
        BK_LOGW(TAG, "DASH_CACHE_CAPTURE_FAILED\r\n");
        return false;
    }

    lv_image_set_src(incoming.image, target);
    motion_started = false;
    incoming_start = step > 0 ? width : -width;
    slide_finished = false;
    move_pages(slide_screen, 0);
    lv_anim_t slide;
    lv_anim_init(&slide);
    lv_anim_set_var(&slide, outgoing.image);
    lv_anim_set_exec_cb(&slide, move_pages);
    lv_anim_set_values(&slide, 0, -incoming_start);
    lv_anim_set_duration(&slide, duration_ms);
    lv_anim_set_completed_cb(&slide, slide_complete);
    if (!lv_anim_start(&slide)) return false;

    lv_screen_load(slide_screen);
    BK_LOGI(TAG, "DASH_CACHE_READY prep_ms=%u source=%s duration_ms=%u prepared=%u\r\n",
            (unsigned)(rtos_get_time() - started), copied ? "frame" : "snapshot", (unsigned)duration_ms, prepared);
    return true;
}

bool dashboard_slide_cache_take_finished(void)
{
    if (!slide_finished) return false;
    slide_finished = false;
    return true;
}
