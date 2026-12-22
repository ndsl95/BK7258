/**
 * @file lv_port_disp.c
 *
 */

/*Copy this file as "lv_port_disp.c" and set this value to "1" to enable content*/
#if 1

/*********************
 *      INCLUDES
 *********************/
#include <os/os.h>
#include "lv_port_disp.h"
#include <modules/image_scale.h>
#include "lv_vendor.h"
#include "frame_buffer.h"

#include <driver/lcd_types.h>
#include "lv_copy_method.h"
#include <driver/aon_rtc.h>
#if LV_USE_PERF_MONITOR
#include "../src/display/lv_display_private.h"
#endif

#define TAG "LVGL_DISP"

#define LOGI(...) BK_LOGI(TAG, ##__VA_ARGS__)
#define LOGW(...) BK_LOGW(TAG, ##__VA_ARGS__)
#define LOGE(...) BK_LOGE(TAG, ##__VA_ARGS__)
#define LOGD(...) BK_LOGD(TAG, ##__VA_ARGS__)
#define LOGV(...) BK_LOGV(TAG, ##__VA_ARGS__)

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void disp_init(void);

static void disp_deinit(void);

static void disp_flush(lv_display_t * disp, const lv_area_t * area, uint8_t * px_map);

/**********************
 *  STATIC VARIABLES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/
extern lv_vnd_config_t vendor_config;
extern media_debug_t *media_debug;
static void *rotate_buffer = NULL;
static frame_buffer_t *disp_buf = NULL;
static frame_buffer_t *copy_buf = NULL;
static const lv_obj_t *composed_screen;
static bool lv_new_frame_flag = true;
static beken_semaphore_t lv_disp_sem = NULL;
volatile uint32_t wb5e_sync_dirty = 1;
static lv_area_t sync_area;
static bool sync_initialized;
static uint32_t sync_verify_left, sync_verify_pass, sync_verify_fail;
void wb5e_sync_verify_start(void)
{
    sync_verify_left = 320;
    sync_verify_pass = sync_verify_fail = 0;
}
extern void wb5e_dma2d_sync_area(void *src, void *dst, uint32_t frame_width,
                               uint32_t frame_height, uint32_t x, uint32_t y,
                               uint32_t width, uint32_t height);

/* Wall time on the LVGL task, accumulated between reports. QSPI runs in
 * another task, so its DMA time overlaps these measurements. */
static uint32_t prof_us[8], prof_frames, prof_tiles, prof_pixels;
static uint32_t prof_sync_pixels;
static uint32_t prof_refresh_start, prof_refresh_flush, prof_flush_total;
static uint32_t prof_now(void) { return (uint32_t)bk_aon_rtc_get_us(); }
static void prof_event(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_REFR_START) {
        prof_refresh_start = prof_now();
        prof_refresh_flush = prof_flush_total;
    } else {
        prof_us[0] += prof_now() - prof_refresh_start -
                      (prof_flush_total - prof_refresh_flush);
    }
}
void wb5e_profile_dump(void)
{
    uint32_t n = prof_frames;
    if (!n) return;
#ifdef DASHBOARD_DUAL_PLAYER
    BK_LOGI("kf","PIPE n=%u draw=%u copywait=%u acquire=%u rotate=%u encode=%u tilecopy=%u submit=%u recycle=%u us/frame tiles=%u pixels=%u sync_pixels=%u\r\n",
#else
    LOGI("PIPE n=%u draw=%u copywait=%u acquire=%u rotate=%u encode=%u tilecopy=%u submit=%u recycle=%u us/frame tiles=%u pixels=%u sync_pixels=%u\r\n",
#endif
         n, prof_us[0]/n, prof_us[1]/n, prof_us[2]/n, prof_us[3]/n,
         prof_us[4]/n, prof_us[5]/n, prof_us[6]/n, prof_us[7]/n,
         prof_tiles/n, prof_pixels/n, prof_sync_pixels/n);
    os_memset(prof_us, 0, sizeof(prof_us));
    prof_frames = prof_tiles = prof_pixels = 0;
    prof_sync_pixels = 0;
}


void lv_port_disp_init(void)
{
    /*-------------------------
     * Initialize your display
     * -----------------------*/
    disp_init();

    /*------------------------------------
     * Create a display and set a flush_cb
     * -----------------------------------*/
    lv_display_t * disp = NULL;
    disp = lv_display_create(vendor_config.width, vendor_config.height);

    #if (CONFIG_LV_COLOR_DEPTH == 16 && CONFIG_LV_COLOR_16_SWAP)
        lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    #endif

    lv_display_set_flush_cb(disp, disp_flush);
    lv_display_add_event_cb(disp, prof_event, LV_EVENT_REFR_START, NULL);
    lv_display_add_event_cb(disp, prof_event, LV_EVENT_REFR_READY, NULL);

    lv_display_set_rotation(disp, vendor_config.rotation);

#if LV_USE_PERF_MONITOR
    /* The 360 px round panel masks the corners of the LVGL canvas. */
    if (vendor_config.width == 360 && vendor_config.height == 360 && disp->perf_label) {
        lv_obj_set_style_pad_ver(disp->perf_label, 1, 0);
        lv_obj_align(disp->perf_label, LV_ALIGN_BOTTOM_MID, 0, -25);
    }
#endif

#if 0
    /* Example 1
     * One buffer for partial rendering*/
    LV_ATTRIBUTE_MEM_ALIGN
    static uint8_t buf_1_1[MY_DISP_HOR_RES * 10 * BYTE_PER_PIXEL];            /*A buffer for 10 rows*/
    lv_display_set_buffers(disp, buf_1_1, NULL, sizeof(buf_1_1), LV_DISPLAY_RENDER_MODE_PARTIAL);

    /* Example 2
     * Two buffers for partial rendering
     * In flush_cb DMA or similar hardware should be used to update the display in the background.*/
    LV_ATTRIBUTE_MEM_ALIGN
    static uint8_t buf_2_1[MY_DISP_HOR_RES * 10 * BYTE_PER_PIXEL];

    LV_ATTRIBUTE_MEM_ALIGN
    static uint8_t buf_2_2[MY_DISP_HOR_RES * 10 * BYTE_PER_PIXEL];
    lv_display_set_buffers(disp, buf_2_1, buf_2_2, sizeof(buf_2_1), LV_DISPLAY_RENDER_MODE_PARTIAL);

    /* Example 3
     * Two buffers screen sized buffer for double buffering.
     * Both LV_DISPLAY_RENDER_MODE_DIRECT and LV_DISPLAY_RENDER_MODE_FULL works, see their comments*/
    LV_ATTRIBUTE_MEM_ALIGN
    static uint8_t buf_3_1[MY_DISP_HOR_RES * MY_DISP_VER_RES * BYTE_PER_PIXEL];

    LV_ATTRIBUTE_MEM_ALIGN
    static uint8_t buf_3_2[MY_DISP_HOR_RES * MY_DISP_VER_RES * BYTE_PER_PIXEL];
#else
    if (vendor_config.render_mode == RENDER_PARTIAL_MODE) {
        lv_display_set_buffers(disp, vendor_config.draw_buf_2_1, vendor_config.draw_buf_2_2, vendor_config.draw_pixel_size, LV_DISPLAY_RENDER_MODE_PARTIAL);
    } else if (vendor_config.render_mode == RENDER_DIRECT_MODE) {
        lv_display_set_buffers(disp, vendor_config.draw_buf_2_1, vendor_config.draw_buf_2_2, vendor_config.draw_pixel_size, LV_DISPLAY_RENDER_MODE_DIRECT);
    } else {
        lv_display_set_buffers(disp, vendor_config.draw_buf_2_1, vendor_config.draw_buf_2_2, vendor_config.draw_pixel_size, LV_DISPLAY_RENDER_MODE_FULL);
    }

    LOGI("LVGL addr1:%x, addr2:%x, pixel size:%d, fb1:%x, fb2:%x\r\n", vendor_config.draw_buf_2_1, vendor_config.draw_buf_2_2,
                                        vendor_config.draw_pixel_size, vendor_config.frame_buffer[0], vendor_config.frame_buffer[1]);

    if (vendor_config.render_mode == RENDER_PARTIAL_MODE && vendor_config.rotation != ROTATE_NONE) {
        rotate_buffer = os_malloc(vendor_config.draw_pixel_size);
        if (rotate_buffer == NULL) {
            LOGE("%s lvgl rotate buffer malloc fail!\n", __func__);
            return;
        }
    }
#endif
}

void lv_port_disp_deinit(void)
{
    if (vendor_config.render_mode == RENDER_PARTIAL_MODE && vendor_config.rotation != ROTATE_NONE) {
        if (rotate_buffer) {
            os_free(rotate_buffer);
            rotate_buffer = NULL;
        }
    }

    lv_display_delete(lv_disp_get_default());

    disp_deinit();
}

void lv_port_disp_frame_buffer_reset(void)
{
    disp_buf = NULL;
    copy_buf = NULL;
    composed_screen = NULL;
    lv_new_frame_flag = true;
    sync_initialized = false;
}

/* Called by the LVGL task between refreshes. The LCD can finish reading
 * the same immutable frame while the CPU takes its own RGB565 copy. */
bool wb5e_copy_composed_rgb565(const lv_obj_t *screen, uint16_t *out, uint32_t size)
{
    if (vendor_config.render_mode != RENDER_PARTIAL_MODE || vendor_config.rotation != ROTATE_NONE ||
        !lv_new_frame_flag || !disp_buf || composed_screen != screen || disp_buf->size != size) {
        return false;
    }

    const uint16_t *encoded = (const uint16_t *)disp_buf->frame;
    for (uint32_t i = 0; i < size / sizeof(*out); ++i) {
        out[i] = (uint16_t)~__builtin_bswap16(encoded[i]);
    }
    return true;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/
static void lv_memcpy_one_line(void *dest_buf, const void *src_buf, uint32_t point_num)
{
    os_memcpy(dest_buf, src_buf, point_num * sizeof(bk_color_t));
}

/*Initialize your display and the required peripherals.*/
static void disp_init(void)
{
    /*You code here*/
    if (vendor_config.render_mode != RENDER_PARTIAL_MODE) {
        bk_err_t ret = rtos_init_semaphore_ex(&lv_disp_sem, 1, 0);
        if (BK_OK != ret) {
            LOGE("%s lv_disp_sem init failed\n", __func__);
            return;
        }
    } else {
        #if CONFIG_LV_FRAME_DMA2D_COPY
            lv_dma2d_memcpy_init();
        #else
            lv_dma_memcpy_init();
            if (vendor_config.draw_buf_2_2 != NULL) {
                lv_dma2d_memcpy_init();
            }
        #endif
    }
}

static void disp_deinit(void)
{
    if (vendor_config.render_mode != RENDER_PARTIAL_MODE) {
        bk_err_t ret = rtos_deinit_semaphore(&lv_disp_sem);
        if (BK_OK != ret) {
            LOGE("%s lv_disp_sem deinit failed\n", __func__);
            return;
        }
    } else {
        #if CONFIG_LV_FRAME_DMA2D_COPY
            lv_dma2d_memcpy_deinit();
        #else
            lv_dma_memcpy_deinit();
            if (vendor_config.draw_buf_2_2 != NULL) {
                lv_dma2d_memcpy_deinit();
            }
        #endif
    }
}

volatile bool disp_flush_enabled = true;

/* Enable updating the screen (the flushing process) when disp_flush() is called by LVGL
 */
void disp_enable_update(void)
{
    disp_flush_enabled = true;
}

/* Disable updating the screen (the flushing process) when disp_flush() is called by LVGL
 */
void disp_disable_update(void)
{
    disp_flush_enabled = false;
}

static bk_err_t lvgl_frame_buffer_free_cb(void *frame)
{
    if (vendor_config.render_mode != RENDER_PARTIAL_MODE) {
        rtos_set_semaphore(&lv_disp_sem);
    } else {
        lv_vendor_set_ready_frame_buffer(frame);
    }

    return BK_OK;
}

#ifdef DASHBOARD_DUAL_PLAYER

static bool tap_unsynced;
uint16_t *tap_acquire(lv_obj_t *root){
 if(!lv_new_frame_flag || !copy_buf || !disp_buf || composed_screen!=root ||
   vendor_config.rotation!=ROTATE_NONE || vendor_config.render_mode!=RENDER_PARTIAL_MODE ||
   lv_screen_active()!=root || lv_display_get_screen_prev(lv_display_get_default()) || sync_verify_left)return NULL;
 lv_dma2d_memcpy_wait_transfer_finish();
 return (uint16_t*)copy_buf->frame;
}
static void *prefill_src;
static frame_buffer_t *prefill_dst;
// Transfer the top first. The lower strip can run concurrently with
// drawing the dial and speed; join before touching the power readings.
enum { DIAL_ROWS=272 };
static unsigned prefill_generation;
static bool tail_busy;
void tap_finish_tail(void){
 if(tail_busy){
  lv_dma2d_memcpy_wait_transfer_finish();
  tail_busy=false;
 }
}
void tap_cancel_copy(void){
 if(prefill_src)lv_dma2d_memcpy_wait_transfer_finish();
 prefill_src=NULL;
}
void tap_queue_copy(void *src,unsigned gen){
 if(prefill_src||!tap_unsynced||!copy_buf||!lv_new_frame_flag)return;
 prefill_generation=gen;
 lv_dma2d_memcpy_last_frame(src,copy_buf->frame,360,DIAL_ROWS,0,0);
 prefill_src=src;prefill_dst=copy_buf;
}
void tap_copy_round(void *src,unsigned rows,void (*paint)(void *,void *),void *ctx){
 // The middle full-width band is split only for concurrent rendering.
 // sync_area joins the preceding transfer before starting each band.
 prefill_src=NULL;
#ifdef THEME_BENCH
 static const uint16_t bands[][3]={{0,32,68},{32,48,24},{80,200,0},{280,48,24},{328,32,68}};
 extern unsigned trial_bus;
#endif
 // Keep a 3 px guard around the panel and full rows for overlapping paint.
 static const uint16_t tight[][3]={
  {0,8,120},{8,16,84},{24,20,56},{44,24,36},{68,12,24},{80,200,0},
  {280,12,24},{292,24,32},{316,20,56},{336,16,84},{352,8,116}
 };
 const uint16_t (*table)[3]=tight;
 unsigned count=sizeof tight/sizeof *tight,mid=5;
#ifdef THEME_BENCH
 if(!(__atomic_load_n(&trial_bus,__ATOMIC_ACQUIRE)&8)){
  table=bands;count=sizeof bands/sizeof *bands;mid=2;
 }
#endif
 for(unsigned i=0;i<count;i++){
  unsigned x=table[i][2],y=table[i][0],h=table[i][1];
  if(i==mid&&paint){
   wb5e_dma2d_sync_area(src,copy_buf->frame,360,360,0,y,360,rows-y);
   y=rows;h=table[mid][0]+table[mid][1]-rows;
  }
  wb5e_dma2d_sync_area(src,copy_buf->frame,360,360,x,y,360-2*x,h);
  if(i==mid&&paint)paint(copy_buf->frame,ctx);
 }
 lv_dma2d_memcpy_wait_transfer_finish();
}
void tap_copy_scene(void *src,unsigned gen,bool split,bool crop){
 // tap_acquire has already waited for any previous transfer.
 bool ready=prefill_generation==gen && prefill_src==src && prefill_dst==copy_buf;
 prefill_src=NULL;
 if(!ready&&crop){
  tap_copy_round(src,0,NULL,NULL);
  return;
 }
 if(!ready&&split){
  lv_dma2d_memcpy_last_frame(src,copy_buf->frame,360,DIAL_ROWS,0,0);
  lv_dma2d_memcpy_wait_transfer_finish();
  ready=true;
 }
 if(ready){
  lv_dma2d_memcpy_last_frame((uint16_t*)src+DIAL_ROWS*360,
      (uint16_t*)copy_buf->frame+DIAL_ROWS*360,360,360-DIAL_ROWS,0,0);
  tail_busy=true;
  return;
 }
 lv_dma2d_memcpy_last_frame(src,copy_buf->frame,360,360,0,0);
 lv_dma2d_memcpy_wait_transfer_finish();
}
void tap_submit(lv_obj_t *root){
 extern void wb5e_fps_tick(frame_buffer_t *);
 disp_buf=copy_buf;copy_buf=NULL;
 wb5e_fps_tick(disp_buf);
 media_debug->lvgl_draw++;
 bk_display_flush(vendor_config.handle,disp_buf,lvgl_frame_buffer_free_cb);
 composed_screen=root;
 do{copy_buf=lv_vendor_get_ready_frame_buffer();}while(!copy_buf);
 tap_unsynced=true;
}
#endif
static void lv_disp_flush_for_partial_mode(lv_display_t * disp_drv, const lv_area_t * area, uint8_t * px_map)
{
#ifdef DASHBOARD_DUAL_PLAYER
    if(tap_unsynced){
        lv_dma2d_memcpy_wait_transfer_finish();
        prefill_src=NULL;
        lv_dma2d_memcpy_last_frame(disp_buf->frame,copy_buf->frame,360,360,0,0);
        tap_unsynced=false;
    }
#endif
    uint32_t stamp = prof_now();
    ++prof_tiles;
    prof_pixels += lv_area_get_width(area) * lv_area_get_height(area);
    lv_coord_t lv_hor = 0;
    lv_coord_t lv_ver = 0;

    if (vendor_config.rotation == ROTATE_NONE || vendor_config.rotation == ROTATE_180) {
        lv_hor = LV_HOR_RES;
        lv_ver = LV_VER_RES;
    } else {
        lv_hor = LV_VER_RES;
        lv_ver = LV_HOR_RES;
    }

    bk_color_t *color_ptr = NULL;
    int y = 0, offset = 0;

    lv_coord_t width = lv_area_get_width(area);
    lv_coord_t height = lv_area_get_height(area);

    if (CONFIG_LVGL_FRAME_BUFFER_NUM > 1) {
        #if CONFIG_LV_FRAME_DMA2D_COPY
            lv_dma2d_memcpy_wait_transfer_finish();
        #else
            lv_dma_memcpy_wait_transfer_finish();
        #endif

        prof_us[1] += prof_now() - stamp;
        stamp = prof_now();

        /* Independent CPU comparison of the complete hardware-copied frames,
         * before either is modified. Diagnostic only; exclude it from FPS A/B. */
        if (lv_new_frame_flag && sync_initialized && sync_verify_left && disp_buf && copy_buf) {
            if (os_memcmp(disp_buf->frame, copy_buf->frame, lv_hor * lv_ver * sizeof(bk_color_t))) {
                ++sync_verify_fail;
                wb5e_sync_dirty = 0;
                os_memcpy(copy_buf->frame, disp_buf->frame, lv_hor * lv_ver * sizeof(bk_color_t));
                LOGE("SYNC_VERIFY mismatch, restored full synchronization\r\n");
            } else {
                ++sync_verify_pass;
            }
            if (--sync_verify_left == 0) LOGI("SYNC_VERIFY pass=%u fail=%u\r\n", sync_verify_pass, sync_verify_fail);
        }

        if (lv_new_frame_flag) {
            sync_area.x1 = sync_area.y1 = 0x7fff;
            sync_area.x2 = sync_area.y2 = -1;
            if (disp_buf == NULL) {
                do {
                    disp_buf = lv_vendor_get_ready_frame_buffer();
                    if (disp_buf != NULL) {
                        break;
                    }
                } while (disp_buf == NULL);
            } else {
                disp_buf = copy_buf;
                copy_buf = NULL;
            }
            lv_new_frame_flag = false;
        }
    } else {
        if (lv_new_frame_flag) {
            disp_buf = vendor_config.frame_buffer[0];
            lv_new_frame_flag = false;
        }
    }

    prof_us[2] += prof_now() - stamp;
    stamp = prof_now();
    lv_area_t rotated_area;
    if (vendor_config.rotation != ROTATE_NONE) {
        lv_color_format_t cf = lv_display_get_color_format(disp_drv);
        uint32_t w_stride = lv_draw_buf_width_to_stride(width, cf);
        uint32_t h_stride = lv_draw_buf_width_to_stride(height, cf);

        if (vendor_config.rotation == ROTATE_180) {
            lv_draw_sw_rotate(px_map, rotate_buffer, width, height, w_stride, w_stride, vendor_config.rotation, cf);
        } else {
            lv_draw_sw_rotate(px_map, rotate_buffer, width, height, w_stride, h_stride, vendor_config.rotation, cf);
        }
        color_ptr = rotate_buffer;

        rotated_area = *area;
        lv_display_rotate_area(disp_drv, &rotated_area);
        area = &rotated_area;

        if (vendor_config.rotation != ROTATE_180) {
            width = lv_area_get_width(area);
            height = lv_area_get_height(area);
        }
    } else {
        color_ptr = (bk_color_t *)px_map;
    }

    sync_area.x1 = LV_MIN(sync_area.x1, area->x1);
    sync_area.y1 = LV_MIN(sync_area.y1, area->y1);
    sync_area.x2 = LV_MAX(sync_area.x2, area->x2);
    sync_area.y2 = LV_MAX(sync_area.y2, area->y2);
    prof_us[3] += prof_now() - stamp;
    stamp = prof_now();
    /* WB5E: encode only the completed tile, never the in-flight frame.
     * For ROTATE_NONE, write directly to the CPU-owned destination below. */
    if (vendor_config.rotation != ROTATE_NONE) {
        uint16_t *tile = (uint16_t *)color_ptr;
        for (uint32_t i = 0; i < (uint32_t)width * height; ++i) {
            uint16_t v = (uint16_t)~tile[i];
            tile[i] = (uint16_t)((v >> 8) | (v << 8));
        }
    } else {
        uint16_t *src = (uint16_t *)color_ptr;
        uint16_t *dst = (uint16_t *)disp_buf->frame;
        for (int row = 0; row < height; ++row) {
            for (int col = 0; col < width; ++col) {
                uint16_t v = (uint16_t)~src[row * width + col];
                dst[(area->y1 + row) * lv_hor + area->x1 + col] = (uint16_t)((v >> 8) | (v << 8));
            }
        }
    }

    prof_us[4] += prof_now() - stamp;
    stamp = prof_now();
    if (vendor_config.rotation == ROTATE_NONE) {
        /* Tile was copied and encoded above. */
    } else if (vendor_config.draw_buf_2_2) {
        lv_dma2d_memcpy_double_draw_buffer(color_ptr, width, height, disp_buf->frame, area->x1, area->y1);
    } else {
        offset = area->y1 * lv_hor + area->x1;
        for (y = area->y1; y <= area->y2; y++) {
            lv_memcpy_one_line(disp_buf->frame + offset * sizeof(bk_color_t), color_ptr, width);
            offset += lv_hor;
            color_ptr += width;
        }
    }

    prof_us[5] += prof_now() - stamp;
    stamp = prof_now();
    if (lv_disp_flush_is_last(disp_drv)) {
        ++prof_frames;
        extern void wb5e_fps_tick(frame_buffer_t *);
        wb5e_fps_tick(disp_buf);
        media_debug->lvgl_draw++;
        #if (!CONFIG_LV_USE_DEMO_BENCHMARK)
            if (vendor_config.draw_buf_2_2) {
                lv_dma2d_memcpy_wait_transfer_finish();
            }
        #endif

        bk_display_flush(vendor_config.handle, disp_buf, lvgl_frame_buffer_free_cb);
        composed_screen = lv_display_get_screen_active(disp_drv);
        lv_new_frame_flag = true;
        prof_us[6] += prof_now() - stamp;
        stamp = prof_now();

        if (CONFIG_LVGL_FRAME_BUFFER_NUM > 1) {
            if (copy_buf == NULL) {
                do {
                    copy_buf = lv_vendor_get_ready_frame_buffer();
                    if (copy_buf != NULL) {
                        break;
                    }
                } while(copy_buf == NULL);
            }

            #if CONFIG_LV_FRAME_DMA2D_COPY
                if (wb5e_sync_dirty && sync_initialized) {
                    /* Expand to four-pixel alignment, retaining complete rows'
                     * stride. Panel transmission remains a full 360x360 frame. */
                    uint32_t x = LV_MAX(0, sync_area.x1) & ~3u;
                    uint32_t right = LV_MIN(lv_hor - 1, sync_area.x2 | 3);
                    uint32_t top = LV_MAX(0, sync_area.y1);
                    uint32_t bottom = LV_MIN(lv_ver - 1, sync_area.y2);
                    wb5e_dma2d_sync_area(disp_buf->frame, copy_buf->frame,
                        lv_hor, lv_ver, x, top, right-x+1, bottom-top+1);
                    prof_sync_pixels += (right-x+1) * (bottom-top+1);
                } else {
                    lv_dma2d_memcpy_last_frame(disp_buf->frame, copy_buf->frame, lv_hor, lv_ver, 0, 0);
                    prof_sync_pixels += lv_hor * lv_ver;
                }
                sync_initialized = true;
            #else
                lv_dma_memcpy_last_frame(disp_buf->frame, copy_buf->frame, lv_hor, lv_ver);
            #endif
        }
        prof_us[7] += prof_now() - stamp;
    }
}

static void lv_disp_flush_for_direct_mode(lv_display_t * disp_drv, const lv_area_t * area, uint8_t * px_map)
{
    static bool first_flush = true;

    if (lv_disp_flush_is_last(disp_drv)) {
        media_debug->lvgl_draw++;
        if (px_map == vendor_config.draw_buf_2_1) {
            bk_display_flush(vendor_config.handle, vendor_config.frame_buffer[0], lvgl_frame_buffer_free_cb);
        } else {
            bk_display_flush(vendor_config.handle, vendor_config.frame_buffer[1], lvgl_frame_buffer_free_cb);
        }
        if (first_flush) {
            first_flush = false;
        } else {
            bk_err_t ret = rtos_get_semaphore(&lv_disp_sem, 1000);
            if (ret != BK_OK) {
                LOGE("%s rtos_get_semaphore failed\n", __func__);
            }
        }
    }
}

static void lv_disp_flush_for_full_mode(lv_display_t * disp_drv, const lv_area_t * area, uint8_t * px_map)
{
    media_debug->lvgl_draw++;

    if (px_map == vendor_config.draw_buf_2_1) {
        bk_display_flush(vendor_config.handle, vendor_config.frame_buffer[0], lvgl_frame_buffer_free_cb);
    } else {
        bk_display_flush(vendor_config.handle, vendor_config.frame_buffer[1], lvgl_frame_buffer_free_cb);
    }
}

/*Flush the content of the internal buffer the specific area on the display.
 *`px_map` contains the rendered image as raw pixel map and it should be copied to `area` on the display.
 *You can use DMA or any hardware acceleration to do this operation in the background but
 *'lv_display_flush_ready()' has to be called when it's finished.*/
static void disp_flush(lv_display_t * disp_drv, const lv_area_t * area, uint8_t * px_map)
{
    uint32_t started = prof_now();
    if (disp_flush_enabled) {
        if (vendor_config.render_mode == RENDER_PARTIAL_MODE) {
            lv_disp_flush_for_partial_mode(disp_drv, area, px_map);
        } else if (vendor_config.render_mode == RENDER_DIRECT_MODE) {
            lv_disp_flush_for_direct_mode(disp_drv, area, px_map);
        } else {
            lv_disp_flush_for_full_mode(disp_drv, area, px_map);
        }
    }

    lv_disp_flush_ready(disp_drv);
    prof_flush_total += prof_now() - started;
}

#else /*Enable this file at the top*/

/*This dummy typedef exists purely to silence -Wpedantic.*/
typedef int keep_pedantic_happy;
#endif
