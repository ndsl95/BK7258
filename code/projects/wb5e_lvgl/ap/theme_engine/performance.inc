extern void wb5e_profile_dump(void),wb5e_qspi_probe_dump(void),wb5e_qspi_stats(uint32_t*,uint32_t*,uint32_t*);
static unsigned fg_us,sub_us,stamp;
static unsigned now_us(void){return (unsigned)bk_aon_rtc_get_us();}
#ifdef THEME_BENCH
extern void ride_stats(int);
extern unsigned tap_irq_head(void),tap_irq_at(unsigned);
static unsigned irq_first;
static unsigned samples[704];
extern uintptr_t tap_irq_buffer(unsigned);
typedef struct {
 unsigned revision,input,tick,acquire,scene,hud,submit,irq;
 uintptr_t buffer;
 int speed;
 unsigned late;
} frame_trace;
static frame_trace *trace;
static unsigned trace_count;
static void record_submit(pixel *buffer,int speed){
 if(!measuring||!trace||trace_count>=640)return;
 trace[trace_count++]=(frame_trace){input_revision,input_stamp,tick_stamp,acquire_stamp,
  scene_stamp,stamp,now_us(),0,(uintptr_t)buffer,speed,late};
}
static void report_trace(unsigned total){
 if(!trace)return;
 unsigned i=0,matched=0,changes=0,worst=0,late_changes=0,wait=0,worst_draw=0;
 // In-order match by physical buffer and timestamp. Exclude the last frames
 // still on the bus when the measurement window closes.
 for(unsigned j=0;j<trace_count&&i<total;j++){
  frame_trace *r=trace+j;
  while(i<total){
   unsigned idx=irq_first+i++,end=tap_irq_at(idx);
   if((int32_t)(end-r->hud)<0||tap_irq_buffer(idx)!=r->buffer)continue;
   r->irq=end;
   if(r->acquire-r->tick>wait)wait=r->acquire-r->tick;
   if(r->submit-r->tick>worst_draw)worst_draw=r->submit-r->tick;
   if(j&&r->revision!=trace[j-1].revision){
    changes++;
    late_changes+=r->late!=trace[j-1].late;
    if(end-r->input>worst)worst=end-r->input;
   }
   unsigned d=end-r->tick,k=matched++;
   while(k&&samples[k-1]>d){samples[k]=samples[k-1];k--;}
   samples[k]=d;break;
  }
 }
 if(matched)BK_LOGI("kf","TRACE matched=%u/%u tick_irq_us p50=%u p95=%u p99=%u max=%u acquire_max=%u draw_max=%u changes=%u delayed_changes=%u input_max=%u reusable=%u\r\n",
  matched,trace_count,samples[(matched*50-1)/100],samples[(matched*95-1)/100],
  samples[(matched*99-1)/100],samples[matched-1],wait,worst_draw,changes,late_changes,worst,repeat_candidates);
 unsigned n=0;
 for(unsigned j=1;j<trace_count;j++){
  frame_trace *r=trace+j;
  if(!r->irq||r->revision==trace[j-1].revision)continue;
  unsigned d=r->irq-r->input,k=n++;
  while(k&&samples[k-1]>d){samples[k]=samples[k-1];k--;}
  samples[k]=d;
 }
 if(n)BK_LOGI("kf","INPUT_IRQ n=%u p50=%u p95=%u p99=%u\r\n",n,samples[(n*50-1)/100],samples[(n*95-1)/100],samples[(n*99-1)/100]);
}
static void release_trace(void){
 if(trace)psram_free(trace);
 trace=NULL;trace_count=0;
}
static void report_latency(void){
 unsigned n=tap_irq_head()-irq_first;
 if(n<2||n>700){BK_LOGI("kf","LATENCY invalid=%u\r\n",n);return;}
 unsigned max_run=0,run=0,slow=0;
 unsigned prev=tap_irq_at(irq_first);
 for(unsigned i=1;i<n;i++){
  unsigned t=tap_irq_at(irq_first+i),d=t-prev,j=i-1;
  prev=t;
  if(d>25000){slow++;run++;if(run>max_run)max_run=run;}else run=0;
  while(j&&samples[j-1]>d){samples[j]=samples[j-1];j--;}
  samples[j]=d;
 }
 n--;
 BK_LOGI("kf","LATENCY irq_gap_us n=%u p50=%u p95=%u p99=%u max=%u over25=%u streak=%u\r\n",
  n,samples[(n*50-1)/100],samples[(n*95-1)/100],samples[(n*99-1)/100],samples[n-1],slow,max_run);
 report_trace(n+1);
}
void bg_hz_cmd(char *out,int len,int argc,char **argv){
 if(argc==3)__atomic_store_n(&options,(unsigned)atoi(argv[2])&511u,__ATOMIC_RELAXED);
 if(argc>=2){
  unsigned v=(unsigned)atoi(argv[1]);
  if(v==30||v==36||v==40||v==45||v==60)__atomic_store_n(&bg_rate,v,__ATOMIC_RELAXED);
 }
 BK_LOGI("kf","SKY_PREF enabled=%u save=%u hz=%u\r\n",(unsigned)sky_enabled(),sky_save_state(),scene_rate());
 BK_LOGI("kf","OPTIONS value=%u\r\n",SCENE_FLAGS);
 BK_LOGI("kf","BG_RATE target=%u\r\n",__atomic_load_n(&bg_rate,__ATOMIC_RELAXED));
}
void tap_cmd(char *out,int len,int argc,char **argv){
 if(argc==2&&argv[1][0]>='1'&&argv[1][0]<='9'){
  unsigned mode=argv[1][0]-'0';
  if(argv[1][1]){
   if(argv[1][1]<'0'||argv[1][1]>'9'||argv[1][2])return;
   mode=mode*10+argv[1][1]-'0';
  }
  if(mode<=12||mode==15||(mode>=17&&mode<=27)||(mode>=32&&mode<=36)||(mode>=40&&mode<=91))__atomic_store_n(&testreq,mode,__ATOMIC_RELAXED);
 }
 BK_LOGI("kf","COPY_DEFAULT tap=%u\r\n",78u);
 BK_LOGI("kf","TAP_STATUS ready=%u stage=%u live=%u test=%u\r\n",tap_loaded,tap_stage,tap_live,testmode);
}
static void tap_poll(void){
 uint32_t f,m,x;
 if(!testmode){
  testmode=__atomic_exchange_n(&testreq,0,__ATOMIC_RELAXED);
  if(testmode){
   extern void trial_bus_set(unsigned);
   trial_bus_set(bus_trial());
  }
  if(testmode){low[0]=low[1]=low[2]=100;high[0]=high[1]=high[2]=max_jump=0;jitter_start=now_us();prior_size=moon.value;tap_live=testmode!=1;t0=now_us();}
 }else if(!measuring&&now_us()-t0>=1000000){
  wb5e_profile_dump();wb5e_qspi_probe_dump();
  if(!trace)trace=psram_malloc(sizeof(*trace)*640);
  trace_count=repeat_candidates=0;
  memset(sky_cost,0,sizeof sky_cost);memset(sky_count,0,sizeof sky_count);sky_clean=0;
  memset(bg_parts,0,sizeof bg_parts);memset(fg_parts,0,sizeof fg_parts);
  ride_stats(1);
  one=two=longer=max_hold=throttled=0;
  memset(fg_hist,0,sizeof fg_hist);memset(bg_hist,0,sizeof bg_hist);
  sprite_count=sprite_us=0;
  blends=reuse=peak=copies=copytime=band_switches=0;fg_us=sub_us=0;detail_updates=updates=changes=late=worktime=0;
  count=draw_us=bg_us=direct_count=cache_hits=cache_misses=0;
  wb5e_qspi_stats(&sent0,&ms0,&x);irq_first=tap_irq_head();t0=now_us();measuring=1;
 }else if(measuring&&now_us()-t0>=(free_run_home()?5000000u:10000000u)){
  unsigned us=now_us()-t0;
  wb5e_qspi_stats(&f,&m,&x);measuring=0;ride_stats(0);report_latency();release_trace();
  BK_LOGI("kf","TAP_RESULT mode=%u ready=%u us=%u sent=%u n=%u draw=%u bg=%u lcdms=%u\r\n",testmode,tap_loaded,us,f-sent0,count,count?draw_us/count:0,count?bg_us/count:0,m-ms0);
  wb5e_profile_dump();wb5e_qspi_probe_dump();
  if(testmode==3)BK_LOGI("kf","JITTER spans_milli=%u,%u,%u peak_step_milli=%u\r\n",(unsigned)((high[0]-low[0])*36000),(unsigned)((high[1]-low[1])*36000),(unsigned)((high[2]-low[2])*36000),(unsigned)(36000*max_jump));
  if(updates&&count){
   for(int i=0;i<10;i++)bg_parts[i]/=updates;
   for(int i=0;i<15;i++)fg_parts[i]/=count;
   for(int k=0;k<5;k++)if(sky_count[k])sky_cost[k]/=sky_count[k];
   BK_LOGI("kf","SKY_TIME clean=%u fresh=%u copy=%u blend=%u hit=%u parked=%u n=%u,%u,%u,%u,%u\r\n",sky_clean/updates,sky_cost[0],sky_cost[1],sky_cost[2],sky_cost[3],sky_cost[4],sky_count[0],sky_count[1],sky_count[2],sky_count[3],sky_count[4]);
   BK_LOGI("kf","PART_BG sky=%u mid=%u low=%u rim=%u restore=%u moon=%u star1=%u star2=%u star3=%u star4=%u\r\n",bg_parts[0],bg_parts[1],bg_parts[2],bg_parts[3],bg_parts[4],bg_parts[5],bg_parts[6],bg_parts[7],bg_parts[8],bg_parts[9]);
   BK_LOGI("kf","PART_FG acquire=%u scene=%u init=%u arc=%u needle=%u lights=%u gear=%u speed=%u join=%u battery=%u current=%u links=%u nav=%u submit=%u queue=%u\r\n",fg_parts[0],fg_parts[1],fg_parts[2],fg_parts[14],fg_parts[3],fg_parts[4],fg_parts[5],fg_parts[6],fg_parts[7],fg_parts[8],fg_parts[9],fg_parts[10],fg_parts[11],fg_parts[12],fg_parts[13]);
  }
  BK_LOGI("kf","INTERNAL free=%u min=%u\r\n",(unsigned)rtos_get_free_heap_size(),(unsigned)rtos_get_minimum_free_heap_size());
  BK_LOGI("kf","SPRITES n=%u avg_us=%u\r\n",sprite_count,sprite_count?sprite_us/sprite_count:0);
  BK_LOGI("kf","TIMING hud=%u submit=%u\r\n",count?fg_us/count:0,count?sub_us/count:0);
  BK_LOGI("kf","DUAL cpu=%d bg=%u unique=%u detail=%u late=%u worker_us=%u switches=%u reused=%u blended=%u peak=%u dma=%u\r\n",rtos_get_core_id(),updates,changes,detail_updates,late,updates?worktime/updates:0,band_switches,reuse,blends,peak,copies?copytime/copies:0);
  BK_LOGI("kf","CADENCE hz=%u one=%u two=%u longer=%u max=%u skip=%u\r\n",scene_rate(),one,two,longer,max_hold,throttled);
  BK_LOGI("kf","CACHE direct=%u hits=%u misses=%u reads=%u retries=%u errors=%u check=%u\r\n",direct_count,cache_hits,cache_misses,streamed,retries,errors,checked);
  extern void trial_bus_set(unsigned);
  extern unsigned trial_bus_read(void);
  BK_LOGI("kf","BUS cfg=%u cache=%u channel=%u worker95=%u draw95=%u\r\n",bus_trial(),trial_cache_state,trial_bus_read(),upper95(bg_hist,updates),upper95(fg_hist,count));
  trial_bus_set(PRODUCTION_PLAN);
  BK_LOGI("kf","TAP_DONE mode=%u\r\n",testmode);testmode=0;tap_live=1;
 }
}

#else
static inline void tap_poll(void){}
#endif
