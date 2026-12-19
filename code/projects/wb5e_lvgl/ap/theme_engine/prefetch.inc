// Start internal flash on CPU2 while CPU1 reads the splash bundle from U2.
// Only the loader joins this task. Never open U2 twice.
static int async_read;
#ifdef DASHBOARD_THEME_HTTP
static int bus_failed,pause_read,read_idle;
// Yield the SPI bus between spans, without holding the LCD submission lock.
bool theme_pause_reader(bool pause){
 __atomic_store_n(&pause_read,pause,__ATOMIC_RELEASE);
 if(!pause)return true;
 for(int i=0;i<400;i++){
  if(__atomic_load_n(&read_idle,__ATOMIC_ACQUIRE))return true;
  rtos_delay_milliseconds(10);
 }
 __atomic_store_n(&pause_read,0,__ATOMIC_RELEASE);
 return false;
}
int theme_bus_state(void){
 if(__atomic_load_n(&tap_loaded,__ATOMIC_ACQUIRE))return 1;
 return __atomic_load_n(&bus_failed,__ATOMIC_ACQUIRE)?0:-1;
}
#define THEME_BUS_FAILED() __atomic_store_n(&bus_failed,1,__ATOMIC_RELEASE)
#else
#define THEME_BUS_FAILED() ((void)0)
#endif
static void start_local(void){
 init_crc();
 if(rtos_init_semaphore(&local_ready,1)==BK_OK){
  async_read=rtos_core1_create_thread(NULL,5,"scene_load",local_task,4096,NULL)==BK_OK;
  if(!async_read)rtos_deinit_semaphore(&local_ready);
 }
}
static void drop_local(void){
 finish_local(async_read);
 if(sprite_store)psram_free(sprite_store);
 if(plane_store)frame_buffer_display_free(plane_store);
 sprite_store=NULL;plane_store=NULL;
}
// Called under the LVGL lock. Tags are key + 1, with zero for an empty slot.
// Prefer empty slots, then the next eligible slot from another tier.
// If every candidate is busy, retry after releasing the lock.
static unsigned replacement_slot(unsigned cursor,unsigned l,const unsigned *want,unsigned used){
 unsigned spare=EXTRA;
 for(unsigned n=0;n<EXTRA;n++){
  unsigned idx=(cursor+n)%EXTRA;
  if(slot_busy(slot_ptr(ANCHORS+idx)))continue;
  unsigned old=__atomic_load_n(&tag[idx],__ATOMIC_ACQUIRE);
  if(!old)return idx;
  if(old>levels[l]&&old<=levels[l+1])continue;
  unsigned i=0;
  while(i<used&&old!=want[i]+1)i++;
  if(i==used&&spare==EXTRA)spare=idx;
 }
 return spare;
}
static void tap_task(beken_thread_arg_t arg){
 uint32_t capacity=0;
 extern unsigned tap_sent(void);
 unsigned t=rtos_get_time(),initial=tap_sent();
 int opened=0;
#ifdef WHOLE_OTA
 enum theme_health failure=TH_POOL;
#endif
 frame_buffer_t *store=frame_buffer_display_malloc(POOL_SIZE);
 if(!store)goto fail;
 pool=store->frame;
#ifndef DASHBOARD_NATIVE
 if(!async_read)preload_local();
#endif

#ifdef WHOLE_OTA
 failure=TH_NOR;
#endif
 if(bms_spi_nor_open(BMS_SPI_NOR_DEFAULT_CLOCK_HZ,&capacity))goto fail;
 opened=1;
 if(capacity!=0x1000000||bms_spi_nor_set_clock(20000000))goto fail;
#ifdef DASHBOARD_NATIVE
 preload_local();
 if(!sprite_store||!plane_store)goto fail;
#endif
#ifdef WHOLE_OTA
 failure=TH_HEADER;
#endif
 if(!load_span(pool,0,HEADER_BYTES))goto fail;
#ifdef WHOLE_OTA
 // Read even frames that are not initially visible. load_span checks each
 // 2 KiB block against the compiled CRC table and retries at slower clocks.
 failure=TH_ANIMATION;
 if(!load_span(NULL,HEADER_BYTES,TOTAL-HEADER_BYTES))goto fail;
 BK_LOGI("kf","ANIMATION_CHECK bytes=%u retries=%u\r\n",TOTAL,retries);
#endif
 // Convert the immutable image and tile palettes once, never the tile IDs.
 uint16_t *p=(uint16_t*)(pool+24);
 for(unsigned i=0;i<129600;i++)p[i]=wire(p[i]);
 p+=129600+15720;
 for(unsigned i=0;i<15720*16;i++)p[i]=wire(p[i]);
 // Publish a complete fallback for every tier before streaming the rest.
 for(unsigned l=0;l<4;l++){
  unsigned k=levels[l],s=first_slot[l];
  if(!load_span(slot_ptr(s),HEADER_BYTES+k*STRIDE_BYTES,STRIDE_BYTES))goto fail;
  __atomic_store_n(anchor_valid+s,1,__ATOMIC_RELEASE);
 }
 finish_local(async_read);
#ifdef WHOLE_OTA
 async_read=0;
 if(!sprite_store){failure=TH_SKY;goto fail;}
 if(!plane_store){failure=TH_RIM;goto fail;}
#endif
 load_details();prepare_digits();
#ifdef WHOLE_OTA
 if(!launch_worker()){failure=TH_WORKER;goto fail;}
 theme_report(TH_LOADED);
#else
 launch_worker();
#endif
 __atomic_store_n(&tap_loaded,1,__ATOMIC_RELEASE);
 BK_LOGI("kf","TAP_READY bytes=%u retries=%u ms=%u sent=%u\r\n",HEADER_BYTES+4*STRIDE_BYTES,retries,(unsigned)(rtos_get_time()-t),tap_sent()-initial);
 unsigned cursor=0,fill=0,announced=0;
 for(;;){
#ifdef DASHBOARD_THEME_HTTP
  if(__atomic_load_n(&pause_read,__ATOMIC_ACQUIRE)){
   __atomic_store_n(&read_idle,1,__ATOMIC_RELEASE);
   while(__atomic_load_n(&pause_read,__ATOMIC_ACQUIRE))rtos_delay_milliseconds(10);
   __atomic_store_n(&read_idle,0,__ATOMIC_RELEASE);
  }
#endif
  if(scan_active()){rtos_delay_milliseconds(10);continue;}
  unsigned q=__atomic_load_n(&requested,__ATOMIC_ACQUIRE);
  unsigned l=(q>>16)&3,ph=q&65535,near=(q>>18)&7;
  unsigned want[12],used=0,k=0,s=0,a=0;
  int found=0;
  // Keep the current tier resident across loops, with spare slots for
  // predicted transitions. Never replace pinned or imminent frames.
  // A read spans several panel refreshes. Predict forward, never block
  // the next key by fetching the frame already being displayed.
  if(q)for(unsigned pass=0;pass<2;pass++){
   if(pass&&!near)break;
   unsigned b=pass?near-1:l,n=levels[b+1]-levels[b];
   unsigned pos=((ph*n+32768)>>16)%n;
   for(unsigned j=0;j<=(pass?4:6);j++){
    unsigned key=levels[b]+(pos+j)%n;
    want[used++]=key;
    if(j&&!found&&!present(b,key)){k=key;a=b;found=1;}
   }
  }
  if(!found){
   while(fill<ANCHORS&&anchor_ready(fill))fill++;
   if(fill==ANCHORS){
    if(!announced){
     announced=1;
     BK_LOGI("kf","ANCHORS_READY ms=%u reads=%u\r\n",(unsigned)(rtos_get_time()-t),streamed);
    }
    rtos_delay_milliseconds(q?3:25);continue;
   }
   a=0;while(a<3&&first_slot[a+1]<=fill)a++;
   k=levels[a]+(fill-first_slot[a])*step_for(a);
  }
  int fixed=fixed_key(a,k);
  if(fixed)s=key_slot(a,k);
  else{
   lv_vendor_disp_lock();
   unsigned spare=replacement_slot(cursor,l,want,used);
   if(spare<EXTRA){
    cursor=(spare+1)%EXTRA;s=ANCHORS+spare;
    __atomic_store_n(&tag[spare],0,__ATOMIC_RELEASE);
   }
   lv_vendor_disp_unlock();
   if(spare==EXTRA){rtos_delay_milliseconds(1);continue;}
  }
  if(load_span(slot_ptr(s),HEADER_BYTES+k*STRIDE_BYTES,STRIDE_BYTES)){
   sky_patch(slot_ptr(s),k);
   if(fixed)__atomic_store_n(anchor_valid+s,1,__ATOMIC_RELEASE);
   else __atomic_store_n(&tag[s-ANCHORS],k+1,__ATOMIC_RELEASE);
   streamed++;
  }else{errors++;rtos_delay_milliseconds(100);}
 }
fail:
#ifdef WHOLE_OTA
 theme_report(failure);
#endif
 drop_local();
 if(opened)bms_spi_nor_close();
 THEME_BUS_FAILED();
 if(store)frame_buffer_display_free(store);
 BK_LOGI("kf","TAP_LOAD_FAIL retries=%u\r\n",retries);
 rtos_delete_thread(NULL);
}
void tap_start(void){
 if(rtos_init_mutex(&tap_guard)!=BK_OK){
#ifdef WHOLE_OTA
  theme_report(TH_MUTEX);
#endif
  drop_local();THEME_BUS_FAILED();return;}
 if(rtos_core0_create_thread(NULL,CONFIG_LVGL_TASK_PRIORITY-1,"tap_load",tap_task,4608,NULL)!=BK_OK){
#ifdef WHOLE_OTA
  theme_report(TH_THREAD);
#endif
  rtos_deinit_mutex(&tap_guard);drop_local();THEME_BUS_FAILED();
  BK_LOGI("kf","TAP_THREAD_FAIL\r\n");
 }
}
static inline int loaded(void){return __atomic_load_n(&tap_loaded,__ATOMIC_ACQUIRE);}
