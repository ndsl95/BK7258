#include <driver/flash.h>
#include <driver/aon_rtc.h>
#include "bms_spi_nor.h"
#include "theme_engine/animation_player.h"
#include "themes/001-starry-night/manifest.h"
static unsigned tap_loaded, tap_live=1, tap_stage=99;
#ifdef THEME_BENCH
static unsigned input_revision,input_stamp,tick_stamp,acquire_stamp,scene_stamp;
static unsigned repeat_candidates;
#endif

#include "asset_crc.h"
#include "tap_crc.inc"

static uint8_t *pool;
static uint8_t block[2048] __attribute__((aligned(32)));
static unsigned retries,cache_hits,cache_misses,requested,tag[EXTRA],streamed,errors;
static unsigned checked,direct_count;
extern bool tap_bus_idle(void);
extern beken_mutex_t tap_guard;
extern pixel *tap_acquire(lv_obj_t *root);
extern void tap_submit(lv_obj_t *root);
static inline pixel wire(pixel v){return (pixel)~__builtin_bswap16(v);}
static inline pixel hud(pixel v){return panel?wire(v):v;}
static inline pixel hud_mix(pixel a,pixel b,int w){return hud(mix(hud(a),b,w));}
static inline int lookup_slot(unsigned level,unsigned key){
 (void)level;
 for(int j=0;j<EXTRA;j++)
  if(__atomic_load_n(&tag[j],__ATOMIC_ACQUIRE)==key+1)return j;
 return -1;
}
#include "motion_filter.h"
static unsigned band_now,band_switches;
static unsigned tier(float f){(void)f;return band_now;}
static unsigned anchor_valid[ANCHORS];
static unsigned anchor_ready(unsigned i){return __atomic_load_n(anchor_valid+i,__ATOMIC_ACQUIRE);}
static unsigned key_slot(unsigned l,unsigned k){return first_slot[l]+(k-levels[l])/step_for(l);}
static int fixed_key(unsigned l,unsigned k){return (k-levels[l])%step_for(l)==0;}
static int present(unsigned l,unsigned k){
 return fixed_key(l,k)?(int)anchor_ready(key_slot(l,k)):lookup_slot(l,k)>=0;
}
static unsigned frame_key(float f,float t){
 unsigned l=tier(f),n=levels[l+1]-levels[l];
 return levels[l]+((unsigned)(t*n+.5f)%n);
}
// Foreground never waits for this gate. Only speculative reads yield;
// resident anchors and CPU2 scene generation remain available.
static unsigned radio_until;
void theme_scan_hint(unsigned ms){
 unsigned now=rtos_get_time();
 unsigned previous=__atomic_load_n(&radio_until,__ATOMIC_ACQUIRE);
 if(ms==1000&&previous-now>ms&&previous-now<=12000)return;
 __atomic_store_n(&radio_until,now+ms,__ATOMIC_RELEASE);
}
static int scan_active(void){
 unsigned until=__atomic_load_n(&radio_until,__ATOMIC_ACQUIRE);
 unsigned remaining=until-(unsigned)rtos_get_time();
 if(!until)return 0;
 if(remaining&&remaining<=12000)return 1;
 __atomic_compare_exchange_n(&radio_until,&until,0,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED);
 return 0;
}
static int load_span(uint8_t *dest,unsigned off,unsigned size){
 if(off>TOTAL||size>TOTAL-off)return 0;
 while(size){
  unsigned base=off&~2047u,n=TOTAL-base<2048?TOTAL-base:2048;
  unsigned skip=off-base,take=n-skip<size?n-skip:size;
  unsigned r;
  for(r=0;r<6;r++){
   while(__atomic_load_n(&tap_loaded,__ATOMIC_ACQUIRE)&&scan_active())
    rtos_delay_milliseconds(10);
   while(!tap_bus_idle())rtos_delay_milliseconds(1);
   if(r==2)bms_spi_nor_set_clock(6500000);
   if(r==4)bms_spi_nor_set_clock(1000000);
   rtos_lock_mutex(&tap_guard);
   while(!tap_bus_idle()){
    rtos_unlock_mutex(&tap_guard);
    rtos_delay_milliseconds(1);
    rtos_lock_mutex(&tap_guard);
   }
   int rc=bms_spi_nor_read(
#ifdef DASHBOARD_NATIVE
       NATIVE_ANIMATION+base,
#else
       SLOT+base,
#endif
       block,n);
   rtos_unlock_mutex(&tap_guard);
   if(!rc&&digest(block,n)==sums[base/2048])break;
   retries++;
  }
  if(r>=2)bms_spi_nor_set_clock(20000000);
  if(r==6)return 0;
  if(dest){memcpy(dest,block+skip,take);dest+=take;}
  off+=take;size-=take;
 }
 return 1;
}
static uint8_t *slot_ptr(unsigned i){return pool+HEADER_BYTES+i*STRIDE_BYTES;}
static const uint8_t *pinned[3][3];
static int slot_busy(const uint8_t *slot){
 for(unsigned i=0;i<3;i++)if(pinned[i][0]==slot||pinned[i][1]==slot||pinned[i][2]==slot)return 1;
 return 0;
}
static int launch_worker(void);

#include <os/mem.h>
