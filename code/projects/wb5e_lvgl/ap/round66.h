/* One verified layout is active until the next reboot.
 * Field offsets follow pack_round66.py. Scale geometry stays independent
 * of the rider's animation threshold. */
enum { ID66, PALE, TINT, HOT, SX,SY,SH,SW, LX,LY,LK, GX,GY,GH,
       BX,BY,AX,AY,RH, FD_X,ANT_X,LINK_Y, FX,FY,MAX_KMH,MARKS };
static uint32_t last_tick;
static float phase;
/* Single-theme builds discard other renderers. Native builds dispatch by verified ID. */
#ifdef DASHBOARD_NATIVE
#define ROUND_ACTIVE_ID r_meta[ID66]
#elif defined(KF_HOST)
#define ROUND_ACTIVE_ID r_meta[ID66]
static const uint16_t *r_bar;
static unsigned r_bar_words;
#else
#define ROUND_ACTIVE_ID ROUND_THEME_ID
#endif
#ifdef DASHBOARD_NATIVE
static inline unsigned agent_word(unsigned index){
 uint16_t v;
 memcpy(&v,native_art+NATIVE_LAYOUT+index*2,2);
 return v;
}
static inline bool agent_active(void){
 return native_id==32&&agent_word(AG_VERSION)==1;
}
#endif
#include "round66_motion.h"
#include "round66_icons.h"
#include "round66_pointer.h"
static int link_row66(void){return r_meta[LINK_Y]-(ROUND_ACTIVE_ID==85?19:0);}
static int link_col66(bool fd){
 return ROUND_ACTIVE_ID==85?(fd?142:218):r_meta[fd?FD_X:ANT_X];
}

#if defined(THEME_BENCH) && defined(DASHBOARD_DUAL_PLAYER)
#define HUD_MARK(i) split_fg(i)
#else
#define HUD_MARK(i) ((void)0)
#endif
static void indicators(void){
 const uint16_t *m=r_meta;
 int brand=ROUND_ACTIVE_ID>=61&&ROUND_ACTIVE_ID<=78;
 int x=m[LX],y=m[LY],spacing=29;
 if(!pilot_signals()){
  x+=(int8_t)r_signals[1];y+=(int8_t)r_signals[2];spacing=r_signals[3];
 }
 if(elapsed%1060<590){
  if(left)signal_arrow(x-spacing,y,-1);
  if(right)signal_arrow(x+(brand?spacing:57),y,1);
 }
 if(beam)signal_beam(x,y);
 HUD_MARK(4);
 const char *label=gear>=0&&gear<4?((const char *[]){"P","1","2","3"})[gear]:"--";
 text(m[GX],m[GY],m[GH],m[PALE]?INK:WHITE,m[PALE]?WHITE:INK,label);
}

/* All scale indicators follow the same displayed speed. A zero limit in
 * the asset uses the standard 160 km/h scale. */
static void gauge(void){
#ifdef DASHBOARD_NATIVE
 if(ROUND_ACTIVE_ID==32){
  if(!agent_active()){river_scale();return;}
  const uint16_t *layout=r_meta;
  int mode=agent_word(AG_GAUGE),last=layout[MARKS],limit=layout[MAX_KMH];
  if(!mode)return;
  // Preserve the hand-tuned ink gradient when using the original bamboo palette.
  if(mode==1&&last==23&&limit==160&&layout[TINT]==RGB(0x006847)&&layout[HOT]==RGB(0xbb3219)){
   river_scale();return;
  }
  int lit=speed>0?LV_CLAMP(1,(speed*(last+1)+limit/2)/limit,last+1):0;
  for(int i=0;i<=last;i++){
   int x=r_points[2*i],y=r_points[2*i+1];
   bool head=i+1==lit;
   pixel ink=i<lit?layout[TINT]:RGB(0xb6a994);
   if(i&&mode!=2)stroke(r_points[2*i-2],r_points[2*i-1],x,y,mode==3?3:1,ink);
   if(head)ink=layout[HOT];
   if(mode==1)river_leaf(x,y,head?1.15f:.94f,.38f-.76f*i/last,ink);
   else if(mode==2||head)disc(x,y,head?6:3,ink);
  }
  return;
 }
 if(ROUND_ACTIVE_ID==40)return;
#elif ROUND_THEME_ID==32
 river_scale();
 return;
#elif ROUND_THEME_ID==40
 return; /* The original Fuji has a summit in place of a speed arc. */
#endif
 const uint16_t *m=r_meta;
 int id=ROUND_ACTIVE_ID;
#if defined(KF_HOST) || defined(DASHBOARD_NATIVE) || (ROUND_THEME_ID>=67 && ROUND_THEME_ID<=78)
 if(id>=67&&id<=78){
  /* Start from clean paper on every redraw. Sorted events reconstruct
   * the whole band for any speed, including jumps, deceleration and 0. */
  unsigned v=speed>0?speed:0;
  for(unsigned i=0;i<r_bar_words;i+=3){
   unsigned key=r_bar[i];
   if((key>>1)>v)break;
   dst[((key&1)<<16)|r_bar[i+1]]=r_bar[i+2];
  }
  return;
 }
#endif
 if(speed<0)return;
 int limit=m[MAX_KMH]?m[MAX_KMH]:160;
 float f=clamp01((float)speed/limit);
#if defined(KF_HOST) || ROUND_THEME_ID==1
 if(id==1){star_gauge(f);return;}
#endif
 if(id==61){
  float j=20*f;
  for(int k=0;k<2;k++){
   int x=j<6?38:38+(j-6)*6.65f,y=j<6?225-j*11:159-(j-6)*8.15f;
   if(k)x=360-x;
   stroke(x-11,y,x+11,y,5,k?RED:RGB(0x089dff));disc(x,y,3,WHITE);
  }
  return;
 }
#if defined(KF_HOST) || defined(ROUND_POINTER)
 if(id==66){
  for(int k=0;k<2;k++){
   int x=lroundf(41+54*f),y=lroundf(159-89*f);
   if(k)x=360-x;
   pointer_head(x,y);
  }
  return;
 }
 /* Interpolate between the original marks. Draw the head last so no
  * passed tick can punch through a petal, arrow or needle. */
 int n=m[MARKS],pos=(speed<limit?speed:limit)*n;
 int k=pos/limit,rem=pos%limit;
 if(id<62||id>65){
  for(int j=0;j<k+(rem!=0);j++)passed_mark(r_points[2*j],r_points[2*j+1]);
 }
 int x=r_points[2*k],y=r_points[2*k+1];
 if(rem){
  x=(x*(limit-rem)+r_points[2*k+2]*rem+limit/2)/limit;
  y=(y*(limit-rem)+r_points[2*k+3]*rem+limit/2)/limit;
 }
 pointer_head(x,y);
#endif
}

#if defined(DASHBOARD_STARRY_FIVE) && ROUND_THEME_ID==1
#include "themes/001-starry-night/readings.h"
#endif
static void reading(int x,int y,int size,const char *s,const char *unit){
#if defined(DASHBOARD_STARRY_FIVE) && ROUND_THEME_ID==1
 if(ROUND_ACTIVE_ID==1){star_reading(x,s,unit);return;}
#endif
#if !defined(DASHBOARD_STARRY_FIVE) || ROUND_THEME_ID!=1 || defined(DASHBOARD_NATIVE)
 char value[26];snprintf(value,sizeof value,"%s %s",s,unit);
 if(strlen(s)>5)size=size*4/5;
 text(x,y,size,r_meta[PALE]?INK:WHITE,r_meta[PALE]?WHITE:INK,value);
#endif
}
#ifdef DASHBOARD_NATIVE
static void basic_home(void){
 char s[24];
 for(int i=0;i<=80;i++){
  float a=(151+238*i/80.f)*.017453293f;
  int r=i%10?156:145;
  if(native_photo)stroke(180+r*cosf(a),180+r*sinf(a),180+162*cosf(a),180+162*sinf(a),i%10?3:5,INK);
  stroke(180+r*cosf(a),180+r*sinf(a),180+162*cosf(a),180+162*sinf(a),i%10?1:3,WHITE);
  if(!(i%20)){snprintf(s,sizeof s,"%d",i*2);light(180+129*cosf(a),180+129*sinf(a),14,s);}
 }
 if(speed>=0){
  float a=(151+238*LV_MIN(speed,160)/160.f)*.017453293f;
  if(native_photo)stroke(180+135*cosf(a),180+135*sinf(a),180+168*cosf(a),180+168*sinf(a),10,INK);
  stroke(180+135*cosf(a),180+135*sinf(a),180+168*cosf(a),180+168*sinf(a),6,native_photo?GOLD:WHITE);
  number(180,165,speed,53,86);
 }else light(180,165,74,"--");
 light(180,225,17,"km/h");
 light(180,91,21,gear>=0&&gear<4?((const char*[]){"P","1","2","3"})[gear]:"--");
 if(elapsed%1060<590){
  if(left)light(108,94,22,"<");
  if(right)light(252,94,22,">");
 }
 if(beam)light(145,93,16,beam==HYPERX_BEAM_HIGH?"HI":"LO");
 if(soc>=0)snprintf(s,sizeof s,"%d",soc);else if(soc==-2&&has_v)decimal(s,volts);else strcpy(s,"--");
 reading(117,264,21,s,soc==-2?"V":"%");
 if(has_a)decimal(s,amps);else strcpy(s,"--");
 reading(245,264,21,s,"A");
 for(int fd=0;fd<2;fd++){
  snprintf(s,sizeof s,"%s %s",fd?"FD":"BMS",status[fd]==1?"OK":status[fd]==2?"...":"--");
  light(link_col66(fd),link_row66(),15,s);
 }
 if(motor.motion_valid&&motor.faults)light(180,301,24,"!");
}
#endif
static void home(void){
#ifdef DASHBOARD_NATIVE
 if(!native_id||native_photo){basic_home();return;}
#endif
 const uint16_t *m=r_meta;
#ifdef DASHBOARD_DUAL_PLAYER
 static int baked;
 if(ROUND_ACTIVE_ID==1&&!panel&&!baked){bake_ticks();baked=1;}
 atmosphere();if(measuring)bg_us+=now_us()-startdraw;
 extern void tap_finish_tail(void);
 // Validated theme 001. Fall back to the synchronous path for unfamiliar geometry.
 static int safe_dial;
 if(panel&&!safe_dial){
  safe_dial=1;
  for(unsigned i=0;i<=80;i++)if(r_points[2*i+1]>268)safe_dial=-1;
 }
 if(panel&&(safe_dial<0||m[GH]>32||m[GY]>230||m[LY]>230||m[SY]!=177||m[SH]*11/10!=83))tap_finish_tail();
 HUD_MARK(2);gauge();HUD_MARK(3);indicators();HUD_MARK(5);
#else
 atmosphere();gauge();indicators();
#endif
#ifdef DASHBOARD_NATIVE
 if(ROUND_ACTIVE_ID==32){
  if(agent_active())text(agent_word(AG_UX),agent_word(AG_UY),agent_word(AG_US),
      m[PALE]?INK:WHITE,m[PALE]?WHITE:INK,"km/h");
  else dark(181,132,17,"km/h");
 }
 if(ROUND_ACTIVE_ID==40){
  light(speed>=100?132:126,181,22,"km/h");
  stroke(180,251,180,275,1,INK);
 }
#elif ROUND_THEME_ID==32
 dark(181,132,17,"km/h");
#elif ROUND_THEME_ID==40
 light(speed>=100?132:126,181,22,"km/h");
 stroke(180,251,180,275,1,INK);
#endif
 if(speed<0)light(m[SX],m[SY],m[SH]*2/3,"--");
#ifdef DASHBOARD_NATIVE
 else if(ROUND_ACTIVE_ID==40)number(speed>=100?132:126,115,speed,speed>=100?60:82,speed>=100?86:100);
 else number(m[SX],m[SY],speed,m[SW]/(speed>=100?3:2),m[SH]*11/10);
#elif ROUND_THEME_ID==40
 else number(speed>=100?132:126,115,speed,speed>=100?60:82,speed>=100?86:100);
#else
 else number(m[SX],m[SY],speed,m[SW]/(speed>=100?3:2),m[SH]*11/10);
#endif
#ifdef DASHBOARD_DUAL_PLAYER
 HUD_MARK(6);if(panel)tap_finish_tail();HUD_MARK(7);
#endif
 char b[20]="--";
 if(soc>=0)snprintf(b,sizeof b,"%d",soc);else if(soc==-2&&has_v)decimal(b,volts);
 reading(m[BX],m[BY],m[RH],b,soc==-2?"V":"%");
 HUD_MARK(8);
 if(has_a)decimal(b,amps);else strcpy(b,"--");
 reading(m[AX],m[AY],m[RH],b,"A");
 HUD_MARK(9);
 if(motor.motion_valid&&motor.faults){
  disc(180,332,12,WHITE);disc(180,332,10,RED);
  stroke(180,326,180,333,3,WHITE);disc(180,337,1,WHITE);
 }
 for(int fd=0;fd<2;fd++){
  int x=link_col66(fd),y=link_row66();
  signal_device(x,y,fd);
 }
 HUD_MARK(10);
#undef HUD_MARK
}
static void tick(lv_timer_t *timer){
 (void)timer;
 if(paused)return;
#ifdef DASHBOARD_DUAL_PLAYER
 static unsigned due;unsigned cur=now_us();if((int32_t)(cur-due)<0&&due-cur<50000){
  if(prefill_pending&&tap_live&&lv_screen_active()==page[1].root)prefill_next();
  return;
 }
#ifdef THEME_BENCH
 tick_stamp=cur;
#endif
 tick_start=cur;
 unsigned period=loaded()&&tap_live&&worker_ok&&checked==1?16667:33333;
 unsigned slip=cur-due;
 protect_foreground(slip);
 due=(slip>period?cur:due)+period;
 tap_poll();
#endif
 uint32_t dt=lv_tick_elaps(last_tick);last_tick=lv_tick_get();
 if(dt>160)dt=160;
 uint32_t old=elapsed;elapsed+=dt;
#ifdef DASHBOARD_DUAL_PLAYER
 float target=clamp01((float)speed/vent_speed());
#ifdef THEME_BENCH
 if(testmode==3){
  unsigned ms=(now_us()-jitter_start)/1000,band=ms/3600;
  if(band>2)band=2;
  target=.375f+.25f*band+((ms/100)%2?.02f:-.02f);
 }
#endif
 if(loaded()&&!checked)dirty=true;
 float before=moon.value;
 sky_step(&moon,target,dt*.001f);
 unsigned next=sky_band(band_now,moon.value);
 if(next!=band_now){band_switches++;band_now=next;}
 if(before>0&&moon.value==0){reset_pipeline();dirty=true;}
 orbit=wrap66(orbit+dt*(1+.8f*moon.value)/4800.f);
 bool moving=(moon.value>0||speed>0)&&(ROUND_ACTIVE_ID<61||ROUND_ACTIVE_ID>78);
#else
 bool moving=speed>0&&(ROUND_ACTIVE_ID<61||ROUND_ACTIVE_ID>78);
#endif
#ifdef DASHBOARD_NATIVE
 if(ROUND_ACTIVE_ID==40){bool tail=volcano_step(dt);moving=moving||tail;}
#elif ROUND_THEME_ID==40
 bool tail=volcano_step(dt);
 moving=moving||tail;
#endif
 if(moving){
  /* One cycle takes 8 s at low speed and 2.67 s at full effect. */
#ifdef DASHBOARD_DUAL_PLAYER
  phase=wrap66(phase+dt*(1+2*(ROUND_ACTIVE_ID==1?moon.value:target))/8000.f);
#else
  phase=wrap66(phase+dt*(1+2*clamp01((float)speed/vent_speed()))/8000.f);
#endif
 }else if(speed<=0)phase=0;
 if(dirty||moving||((left||right)&&((old%1060<590)!=(elapsed%1060<590))))refresh(1);
 dirty=false;
}
