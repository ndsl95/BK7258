#include "scene.h"
typedef struct {
 frame_buffer_t *frame;
 const uint8_t *codes,*ahead,*warm;
 unsigned still;
 // Keep ownership and phase together across queued frames and policy changes.
 unsigned front,overlap;
 unsigned next_key,state,repeat,issued,generation,delay_ms,key,elapsed,level,detail,blended;
#ifdef THEME_BENCH
 // Snapshot ownership per queued frame so switching trials cannot mix phases.
 unsigned small_stars,trial;
 unsigned cost[10],clean,kind;
#endif
 float t,amount,wind_phase;
} backdrop_t;
static backdrop_t back[3];
static const plane_run *scene;
static beken_semaphore_t wake_bg;
// CPU1 owns the displayed slot and may publish up to two jobs. CPU2 reads
// the previous scene, writes the next slot and publishes in FIFO order.
enum { FREE, QUEUED, READY };
static unsigned index_bg=2,pending,worker_ok,has_scene;
static unsigned bg_rate=60,credit=60,ticks,holds,max_hold,one,two,longer;
static unsigned recovery,throttled;
// Sky selection only changes the workload. In normal operation each scan
// can request a background; the foreground guard still takes priority.
static inline int parked_mode(void){
 return !sky_enabled()||!!(SCENE_FLAGS&256);
}
static inline unsigned scene_rate(void){
 return __atomic_load_n(&bg_rate,__ATOMIC_RELAXED);
}
static void protect_foreground(unsigned slip){
 // Hysteresis on missed foreground deadlines, not on the vehicle speed.
 if(slip>4600)recovery=1;
 else if(slip<1700)recovery=0;
}
static unsigned next_slot(unsigned i){return i==2?0:i+1;}
static int ready_slot(unsigned id){
 return __atomic_load_n(&back[id].state,__ATOMIC_ACQUIRE)==READY;
}
static unsigned updates,changes,late,worktime,lastkey,prepared,reuse,blends,peak,copytime,copies;

static void compose(pixel *out,const pixel *prev,const uint8_t *codes,float f,float phase,float t,const uint8_t *ahead){
 const pixel *base=(const pixel*)(pool+24);
 if(!sky_enabled()){
  sky_cache tmp={.still=1};
  compose_cached(out,prev,paper,base,base+129600+15720,codes,scene,f,phase,ahead,&tmp,0,0);
 }else compose_scene(out,prev,paper,base,base+129600+15720,codes,scene,f,phase,ahead);
 if(detail_ok)sky_draw(out,NULL,f,t);
}
// 78 in the bench table. Keep the shared frame buffers non-cacheable.
enum { RIM_FIRST=1, WARM_NEXT=4, TIGHT_BANDS=8, HOT_SRAM=16,
       PRODUCTION_PLAN=RIM_FIRST|WARM_NEXT|TIGHT_BANDS|HOT_SRAM };
static plane_run hot_list[PLANE_RECORDS];
static void order_runs(unsigned order){
 scene_order(hot_list,scene,order);
}
#ifdef THEME_BENCH
#include "bus_trial.inc"
#endif
static void background_task(beken_thread_arg_t arg){
 BK_LOGI("kf","DUAL_WORKER cpu=%d\r\n",rtos_get_core_id());
 order_runs(PRODUCTION_PLAN&3);
 static pixel rim_art[PLANE_N];
 for(unsigned j=0;j<PLANE_RECORDS;j++){
  plane_run r=hot_list[j];
  if(r.kind==32)memcpy(rim_art+r.source,paper+r.pos,r.len*2);
 }
 static uint32_t fast[2*HOT_TILES];
 sky_cache cache={.runs=hot_list,.rim_art=rim_art,.local_pairs=fast};
 frame_buffer_t *storage=frame_buffer_display_malloc(15720*8);
 if(storage)cache.pairs=(uint32_t*)storage->frame;
 static sprite_scratch scratch;
 unsigned parked_slot[3]={0};
 BK_LOGI("kf","SKY_MEM free=%u min=%u\r\n",(unsigned)rtos_get_free_heap_size(),(unsigned)rtos_get_minimum_free_heap_size());
 unsigned id=0;
 for(;;){
  backdrop_t *b=back+id,*old=back+(id? id-1:2);
  if(__atomic_load_n(&b->state,__ATOMIC_ACQUIRE)!=QUEUED){
   rtos_get_semaphore(&wake_bg,BEKEN_WAIT_FOREVER);
   continue;
  }
#ifdef THEME_BENCH
  static unsigned active=PRODUCTION_PLAN;
  if(active!=b->trial){
   order_runs(b->trial&3);
   cache.key=cache.under_key=cache.partial=0;
   cache.local_pairs=(b->trial&16)?fast:NULL;
   if((active^b->trial)&32)trial_cache(cache.pairs,!!(b->trial&32));
   active=b->trial;
  }
#endif
  cache.warm=b->warm;cache.warm_key=b->next_key;
  uint32_t t=bk_aon_rtc_get_us();
  const pixel *prev=b->repeat?(pixel*)old->frame->frame:NULL;
  const pixel *base=(const pixel*)(pool+24);
  pixel *out=(pixel*)b->frame->frame;
#ifdef THEME_BENCH
  profiling=1;section=0;mark=t;
#endif
  cache.flags=SCENE_FLAGS;
  cache.still=b->still;
  cache.was_still=parked_slot[id];
  parked_slot[id]=b->still;
#ifdef THEME_BENCH
  b->kind=b->still?4:b->ahead?(cache.key==b->next_key?3:2):prev?1:0;
#endif
  cache.history=(const uint16_t*)pinned[id][2];
  compose_cached(out,prev,paper,base,base+129600+15720,b->codes,scene,b->amount,
                 b->wind_phase,b->ahead,&cache,b->key,b->next_key);
#ifdef THEME_BENCH
  split_bg(phase_map[4]);profiling=0;b->clean=clean_us;
  for(unsigned j=0;j<b->front;j++)part[5+j]=0;
#endif
  unsigned end=SPRITE_COUNT;
#ifdef THEME_BENCH
  if(b->small_stars)end=3;
#endif
  if(detail_ok)sky_draw_range(out,NULL,b->amount,b->t,&scratch,b->front,end,1);
#ifdef THEME_BENCH
  if(b->front<end)split_bg(4+end);
  for(unsigned j=end;j<SPRITE_COUNT;j++)part[5+j]=0;
  memcpy(b->cost,part,sizeof part);
  if(b->delay_ms)rtos_delay_milliseconds(b->delay_ms);
#endif
  b->elapsed=(uint32_t)bk_aon_rtc_get_us()-t;
  __atomic_store_n(&b->state,READY,__ATOMIC_RELEASE);
  id=next_slot(id);
 }
}
static int launch_worker(void){
 frame_buffer_t *storage=plane_store;
 if(!storage)goto bad;
 scene=(const plane_run*)storage->frame;
 BK_LOGI("kf","RIM_READY planes=%u bytes=%u\r\n",PLANE_RECORDS,PLANE_BYTES);
 for(int i=0;i<3;i++){
  back[i].frame=frame_buffer_display_malloc(259200);
  if(!back[i].frame)goto bad;
  memcpy(back[i].frame->frame,pool+24,259200);
 }
 if(rtos_init_semaphore(&wake_bg,1)!=BK_OK)goto bad;
 if(rtos_core1_create_thread(NULL,5,"sky_decode",background_task,4096,NULL)!=BK_OK){
  rtos_deinit_semaphore(&wake_bg);goto bad;
 }
 worker_ok=1;return 1;
bad:
 for(int i=0;i<3;i++)if(back[i].frame)frame_buffer_display_free(back[i].frame);
 if(storage)frame_buffer_display_free(storage);
 scene=NULL;plane_store=NULL;
 BK_LOGI("kf","DUAL_ALLOC_FAIL\r\n");
 return 0;
}
// 22..27 = moon, pair, all, parallel moon, parallel all, parallel moon + small stars.
enum {
 FRONT_MOON=22, FRONT_PAIR, FRONT_ALL, OVERLAP_MOON, OVERLAP_ALL, OVERLAP_SMALL
};
static unsigned bus_trial(void){
#ifdef THEME_BENCH
 // order B/C, warm, bands, SRAM, CPU2 cache, QSPI INC4/16, priority.
 static const unsigned cfg[]={0,1,2,4,8,16,32,64,128,256,
                              9,10,24,40,48,56,17,18,33,34,25,26,41,42,57,58,72,136,264,12,
                              512,65,129,513,257,5,21,13,29,49,
                              81,145,529,273,73,137,521,265,89,153,537,281};
 if(testmode>=40&&testmode<40+sizeof(cfg)/sizeof(*cfg))return cfg[testmode-40];
 if(testmode&&testmode!=3&&testmode!=4&&testmode!=6)return 0;
#endif
 return PRODUCTION_PLAN;
}
static unsigned sprite_policy(void){
 if(testmode>=40)return OVERLAP_MOON;
 if(testmode>=32)return testmode-10;
 if((unsigned)testmode>=FRONT_MOON)return testmode;
 // Keep historical copy trials on CPU2. Ordinary and stress runs use E.
 if(!testmode||testmode==3||testmode==4||testmode==6)return OVERLAP_MOON;
 return 0;
}
static void schedule_bg(unsigned id,float f,float t){
 // Carry a clean source only for the lifetime of its own destination.
 // The LVGL lock protects all pin changes against stream eviction.
 pinned[id][2]=(back[id].repeat||back[id].still)?NULL:pinned[id][0];
 back[id].still=parked_mode();
 unsigned policy=sprite_policy();
 back[id].front=policy==FRONT_PAIR?2:
    (policy==FRONT_ALL||policy==OVERLAP_ALL)?SPRITE_COUNT:policy?1:0;
 back[id].overlap=policy==OVERLAP_MOON||policy==OVERLAP_ALL;
 back[id].generation++;
#ifdef THEME_BENCH
 // Tap 27 keeps the two large stars on CPU2. CPU1 owns sprites 0, 3 and 4.
 back[id].trial=bus_trial();
 back[id].small_stars=policy==OVERLAP_SMALL;
 if(back[id].small_stars)back[id].overlap=1;
 back[id].delay_ms=0;
 if(measuring&&testmode==4){
  if(updates==30)back[id].delay_ms=45;
  if(updates>=120&&updates<123)back[id].delay_ms=85;
 }
#endif
 select_codes(f,t);
 unsigned l=tier(f),n=144;
 back[id].wind_phase=t;back[id].level=l;back[id].t=orbit;back[id].amount=f;back[id].detail=((unsigned)(orbit*n+.5f))%n;
 back[id].codes=active_codes;
 unsigned prev=id?id-1:2;
 // Count actual source changes, including cache fallback.
 back[id].key=resolved_key+1;
 back[id].repeat=(has_scene||pending)&&back[id].still==back[prev].still&&back[prev].key==back[id].key;
 const uint8_t *neighbor=NULL;
 if(!back[id].still&&testmode!=6&&(back[id].repeat||(bus_trial()&WARM_NEXT)) && resolved_key==frame_key(f,t)){
  unsigned k=resolved_key+1;
  if(k==levels[l+1])k=levels[l];
  back[id].next_key=k+1;
  if(fixed_key(l,k)){
   if(anchor_ready(key_slot(l,k)))neighbor=slot_ptr(key_slot(l,k));
  }else{
   int hit=lookup_slot(l,k);
   if(hit>=0)neighbor=slot_ptr(ANCHORS+hit);
  }
 }
 back[id].warm=!back[id].repeat?neighbor:NULL;
 back[id].blended=back[id].repeat&&neighbor!=NULL;
 back[id].ahead=back[id].repeat?neighbor:NULL;
 back[id].issued=ticks;
 pinned[id][0]=active_codes;pinned[id][1]=neighbor;
 pending++;
 __atomic_store_n(&back[id].state,QUEUED,__ATOMIC_RELEASE);
 rtos_set_semaphore(&wake_bg);
}
// Release a job's tile references only after CPU2 has published the pixels.
static void advance_bg(void){
 index_bg=next_slot(index_bg);
 pending--;
 pinned[index_bg][2]=pinned[index_bg][1]=NULL;
 if(back[index_bg].repeat)pinned[index_bg][0]=NULL;
 __atomic_store_n(&back[index_bg].state,FREE,__ATOMIC_RELEASE);
}
static unsigned discard_pair,prefill_pending,locked_slot=3;
extern void tap_cancel_copy(void);
static void reset_pipeline(void){
 prefill_pending=0;locked_slot=3;
 tap_cancel_copy();
 __atomic_store_n(&requested,0,__ATOMIC_RELEASE);
 discard_pair=1;credit=60;holds=recovery=0;
}
extern void tap_copy_scene(void *src,unsigned gen,bool split,bool crop);
// Add 10 to a copy or sprite trial to bypass the home timer gate.
static inline int free_run_home(void){return (testmode>=12&&testmode<=21)||(testmode>=32&&testmode<=36);}
enum {
 COPY_EARLY=2, COPY_SYNC=5, COPY_FRESH=7, COPY_SPLIT=8,
 COPY_ROUND=9, COPY_FRESH_SPLIT=10, COPY_FRESH_ROUND=11
};
static inline unsigned scene_policy(void){
 if((unsigned)testmode>=FRONT_MOON)return COPY_ROUND;
 unsigned mode=free_run_home()?testmode-10:testmode;
 // Keep tap 2 as the historical reference. Jitter, fault injection and
 // no-interpolation trials should exercise the normal production path.
 return mode==COPY_EARLY||mode==COPY_SYNC||mode>=COPY_FRESH?mode:COPY_ROUND;
}
extern void tap_queue_copy(void *,unsigned);
static unsigned tick_start;
static void prefill_next(void){
 prefill_pending=0;
 unsigned p=scene_policy();
 if(!prepared||!has_scene||discard_pair||p==COPY_SYNC||p==COPY_SPLIT||p==COPY_ROUND)return;
 unsigned id=next_slot(index_bg);
 if(p==COPY_FRESH||p==COPY_FRESH_SPLIT||p==COPY_FRESH_ROUND){
  if(!pending||ticks-back[id].issued<1)return;
  if(!ready_slot(id)){prefill_pending=1;return;}
 }else if(!pending||ticks-back[id].issued<1)id=index_bg;
 else if(!ready_slot(id)){
  // Reserve time for the DMA. Once queued, never switch sources mid-copy.
  if((uint32_t)bk_aon_rtc_get_us()-tick_start<(holds>=2?13000u:((SCENE_FLAGS&16)?7600u:8900u))){prefill_pending=1;return;}
  id=index_bg;
 }
 locked_slot=id;
 tap_queue_copy(back[id].frame->frame,back[id].generation);
}
#ifdef THEME_BENCH
static unsigned sky_cost[5],sky_count[5],sky_clean;
static unsigned bg_parts[10],fg_parts[15],last_hud;
static inline void split_fg(unsigned i){
 if(measuring){unsigned t=(unsigned)bk_aon_rtc_get_us();fg_parts[i]+=t-last_hud;last_hud=t;}
}
#endif
extern void tap_copy_round(void *,unsigned,void (*)(void *,void *),void *);
#ifdef THEME_BENCH
static unsigned sprite_us,sprite_count;
static uint16_t bg_hist[128],fg_hist[128];
static void note_duration(uint16_t *hist,unsigned us){
 unsigned i=us/250;
 hist[i<127?i:127]++;
}
static unsigned upper95(uint16_t *hist,unsigned n){
 if(!n)return 0;
 unsigned sum=0;
 for(unsigned i=0;i<128;i++){
  sum+=hist[i];
  if(sum*100>=n*95)return (i+1)*250;
 }
 return 0;
}
#endif
static void draw_front_sprites(void *dst,void *context){
 static sprite_scratch local;
 backdrop_t *b=context;
#ifdef THEME_BENCH
 unsigned start=(uint32_t)bk_aon_rtc_get_us();
#endif
 sky_draw_range(dst,NULL,b->amount,b->t,&local,0,b->front,0);
#ifdef THEME_BENCH
 if(b->small_stars)sky_draw_range(dst,NULL,b->amount,b->t,&local,3,SPRITE_COUNT,0);
 if(measuring){sprite_us+=(uint32_t)bk_aon_rtc_get_us()-start;sprite_count++;}
#endif
}
static void get_bg(float f,float t,pixel *target){
 (void)target;
 prefill_pending=0;
 prepared=1;ticks++;
 unsigned selected=locked_slot;locked_slot=3;
 if(discard_pair){
  has_scene=0;
  while(pending&&ready_slot(next_slot(index_bg)))advance_bg();
  if(pending)goto copy;
  discard_pair=0;
 }
 unsigned head=next_slot(index_bg);
 if(pending&&ticks-back[head].issued>=2){
  if(selected!=index_bg&&ready_slot(head)){
   advance_bg();
   if(has_scene){
    if(holds==1)one++;else if(holds==2)two++;else longer++;
    if(holds>max_hold)max_hold=holds;
   }
   holds=0;has_scene=1;
  unsigned key=back[index_bg].key;
#ifdef THEME_BENCH
  if(testmode==3){
   unsigned ms=(uint32_t)((uint32_t)bk_aon_rtc_get_us()-jitter_start)/1000;
   unsigned i=ms/3600;
   float v=back[index_bg].amount;
   if(ms%3600>1000&&i<3){if(v<low[i])low[i]=v;if(v>high[i])high[i]=v;}
   if(measuring&&fabsf(v-prior_size)>max_jump)max_jump=fabsf(v-prior_size);
   prior_size=v;
  }
#endif
  unsigned d=back[index_bg].detail+back[index_bg].level*256;
  detail_updates+=detail_ok&&last_detail!=d;last_detail=d;
  if(back[index_bg].elapsed>peak)peak=back[index_bg].elapsed;
#ifdef THEME_BENCH
  if(measuring){
   backdrop_t *b=back+index_bg;
   note_duration(bg_hist,b->elapsed);
   for(int i=0;i<10;i++)bg_parts[i]+=b->cost[i];
   sky_cost[b->kind]+=b->cost[0];sky_count[b->kind]++;sky_clean+=b->clean;
  }
#endif
  blends+=back[index_bg].blended;reuse+=back[index_bg].repeat;updates++;changes+=lastkey!=key;lastkey=key;worktime+=back[index_bg].elapsed;
  }else if(holds>=2)late++;
 }
 if(has_scene)holds++;
 // If the foreground is behind, avoid filling the second queue entry.
 // Keep feeding the first job; never wait for the worker to catch up.
 if(recovery&&pending&&credit>=60){credit=30;throttled++;}
 if(credit>=60&&pending<2){
  schedule_bg(pending?next_slot(next_slot(index_bg)):next_slot(index_bg),f,t);
  credit-=60;
 }
 unsigned hz=scene_rate();
#ifdef THEME_BENCH
 // Keep scene submissions tied to elapsed time when the HUD runs freely.
 static unsigned last,frac;
 unsigned now=(uint32_t)bk_aon_rtc_get_us(),dt=now-last;last=now;
 if(free_run_home()){
  if(dt>50000)dt=16667;
  frac+=dt*hz*60;
  credit+=frac/1000000;frac%=1000000;
 }else{
  frac=0;
  credit+=recovery?30:hz;
 }
#else
 credit+=recovery?30:hz;
#endif
 if(credit>119)credit=119;
copy:;
 unsigned start=(uint32_t)bk_aon_rtc_get_us();
#ifdef THEME_BENCH
 // A dirty restore is safe only if this exact destination still contains
 // this generation. Count actual opportunities before changing pixels.
 static struct {pixel *dst;unsigned id,gen;} history[2];
 static unsigned cursor;
 if(measuring&&has_scene){
  unsigned slot=cursor++%2;
  if(history[slot].dst==target&&history[slot].gen==back[index_bg].generation&&history[slot].id==index_bg)
   repeat_candidates++;
  history[slot].dst=target;history[slot].gen=back[index_bg].generation;history[slot].id=index_bg;
 }
#endif
 unsigned p=has_scene?scene_policy():0;
 backdrop_t *b=back+index_bg;
 if(has_scene&&detail_ok&&b->front&&b->overlap&&p==COPY_ROUND){
  // All sprite pixels are above this row. Never draw over an active DMA.
  unsigned rows=b->front==1?140:168;
#ifdef THEME_BENCH
  if(b->small_stars)rows=168; // last star reaches y=151+12
#endif
  tap_copy_round(b->frame->frame,rows,draw_front_sprites,b);
 }else{
  tap_copy_scene(has_scene?b->frame->frame:pool+24,has_scene?b->generation:0,
                 p==COPY_SPLIT||p==COPY_FRESH_SPLIT,p==COPY_ROUND||p==COPY_FRESH_ROUND);
  if(has_scene&&detail_ok&&b->front)draw_front_sprites(target,b);
 }
 copytime+=(uint32_t)bk_aon_rtc_get_us()-start;copies++;
}

static void play_frame(pixel *target,float f,float phase){
 if(prepared&&panel)return;
 select_codes(f,phase);
 if(active_codes&&scene){
  memcpy(target,pool+24,259200);
  compose(target,NULL,active_codes,f,phase,orbit,NULL);
 }else{
  decode_rows(target,active_codes);
  if(detail_ok&&active_codes)sky_draw(target,NULL,moon.value,orbit);
 }
 if(!panel)for(unsigned i=0;i<129600;i++)target[i]=wire(target[i]);
}
