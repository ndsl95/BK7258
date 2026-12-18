static unsigned detail_ok,detail_updates,last_detail;
#define SCENE_DEFAULT 175u
#ifdef THEME_BENCH
static unsigned options=SCENE_DEFAULT;
#define SCENE_FLAGS __atomic_load_n(&options,__ATOMIC_RELAXED)
#else
#define SCENE_FLAGS SCENE_DEFAULT
#endif
#define SPRITE_SPANS
#ifdef THEME_BENCH
// Worker-local counters published together with READY. No logging in a frame.
static unsigned part[10],ends[5],section,mark,clean_end,clean_us;
static int profiling;
static unsigned phase_map[5];
static inline void split_bg(unsigned i){
 unsigned t=(unsigned)bk_aon_rtc_get_us();part[i]=t-mark;mark=t;
}
#endif
#include "theme_engine/sprite_renderer.h"
#ifdef THEME_BENCH
static unsigned testreq,testmode,t0;
static uint32_t sent0,ms0;
static int measuring;
#else
enum { testmode=0, measuring=0 };
#endif
static unsigned count,draw_us,bg_us,startdraw;
#ifdef THEME_BENCH
static float low[3],high[3],max_jump,prior_size;static unsigned jitter_start;
#endif
static sky_filter moon;
static float orbit;
static uint16_t *sky_index;
static uint8_t *sky_codes;
static void sky_patch(uint8_t *dest,unsigned frame){
 if(!detail_ok)return;
 uint16_t *d=(uint16_t*)dest;
 const uint16_t *s=(const uint16_t*)sky_codes+frame*SKY_TILES;
 for(unsigned i=0;i<SKY_TILES;i++)d[sky_index[i]]=s[i];
}
#include "scene.h"
static frame_buffer_t *plane_store;
static uint8_t *sprite_store;
static uint8_t local_block[2048] __attribute__((aligned(32)));
static beken_semaphore_t local_ready;
static int read_local(uint8_t *dst,unsigned addr,unsigned size,uint32_t crc){
 for(unsigned j=0;j<size;j+=sizeof(local_block)){
  unsigned n=size-j<sizeof(local_block)?size-j:sizeof(local_block);
#ifdef DASHBOARD_NATIVE
  unsigned base=NATIVE_ANIMATION+TOTAL+(addr==DETAIL_SLOT?0:SKY_BYTES);
  if(bms_spi_nor_read(base+j,local_block,n))return 0;
#else
  if(bk_flash_read_bytes(addr+j,local_block,n))return 0;
#endif
  memcpy(dst+j,local_block,n);
 }
 return digest(dst,size)==crc;
}
static void preload_local(void){
 sprite_store=psram_malloc(SKY_BYTES);
 if(sprite_store&&!read_local(sprite_store,DETAIL_SLOT,SKY_BYTES,SKY_CRC)){
  psram_free(sprite_store);sprite_store=NULL;
 }
 plane_store=frame_buffer_display_malloc(PLANE_BYTES);
 if(plane_store&&!read_local(plane_store->frame,PLANE_SLOT,PLANE_BYTES,PLANE_CRC)){
  frame_buffer_display_free(plane_store);plane_store=NULL;
 }
}
static void local_task(beken_thread_arg_t arg){
 unsigned start=rtos_get_time();
 preload_local();
 BK_LOGI("kf","LOCAL_READY ms=%u\r\n",(unsigned)(rtos_get_time()-start));
 rtos_set_semaphore(&local_ready);
 rtos_delete_thread(NULL);
}
static void finish_local(int async_read){
 if(async_read){
  rtos_get_semaphore(&local_ready,BEKEN_WAIT_FOREVER);
  rtos_deinit_semaphore(&local_ready);
 }
}
static void load_details(void){
 uint8_t *buf=sprite_store;
 if(!buf){BK_LOGI("kf","DETAIL_FAIL smooth\r\n");return;}
 sky_init(buf);
 sky_index=(uint16_t*)buf;
 uint16_t *pal=(uint16_t*)(pool+259224+31440);
 const uint16_t *local=sky_index+SKY_TILES;
 for(unsigned j=0;j<SKY_TILES;j++){
  unsigned i=sky_index[j];
  for(unsigned c=0;c<16;c++)pal[16*i+c]=wire(local[16*j+c]);
 }
 sky_codes=buf+34*SKY_TILES;
 detail_ok=1;
 for(unsigned l=0;l<4;l++){
  unsigned j=first_slot[l];
  for(unsigned k=levels[l];k<levels[l+1];k+=step_for(l),j++)if(anchor_ready(j))sky_patch(slot_ptr(j),k);
 }
 BK_LOGI("kf","DETAIL_READY smooth=1 bytes=%u\r\n",SKY_BYTES);
}
