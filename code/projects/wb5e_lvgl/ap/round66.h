/* Single layout read from the verified U2 image, never a theme chooser.
 * Field offsets follow pack_round66.py. Scale geometry stays independent
 * of the rider's animation threshold. */
enum { ID66, PALE, TINT, HOT, SX,SY,SH,SW, LX,LY,LK, GX,GY,GH,
       BX,BY,AX,AY,RH, FD_X,ANT_X,LINK_Y, FX,FY,MAX_KMH,MARKS };
static uint32_t last_tick;
static float phase;
/* The host loads U2 images in separate processes. On the board the ID
 * is constant, so unrelated themes are discarded by the compiler. */
#ifdef KF_HOST
#define ROUND_ACTIVE_ID r_meta[ID66]
static const uint16_t *r_bar;
static unsigned r_bar_words;
#else
#define ROUND_ACTIVE_ID ROUND_THEME_ID
#endif
#include "round66_motion.h"
#include "round66_icons.h"
static int link_row66(void){return r_meta[LINK_Y]-(ROUND_ACTIVE_ID==85?19:0);}
static int link_col66(bool fd){
 return ROUND_ACTIVE_ID==85?(fd?142:218):r_meta[fd?FD_X:ANT_X];
}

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
 const char *label=gear>=0&&gear<4?((const char *[]){"P","1","2","3"})[gear]:"--";
 text(m[GX],m[GY],m[GH],m[PALE]?INK:WHITE,m[PALE]?WHITE:INK,label);
}

/* All scale indicators follow the same displayed speed. A zero limit in
 * the asset uses the standard 160 km/h scale. */
static void gauge(void){
 const uint16_t *m=r_meta;
 int id=ROUND_ACTIVE_ID,n=m[MARKS];
#if defined(KF_HOST) || (ROUND_THEME_ID>=67 && ROUND_THEME_ID<=78)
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
 if(id==66){
  for(int k=0;k<2;k++){
   int x=48+54*f,y=159-89*f;
   if(k)x=360-x;
   disc(x,y,6,INK);disc(x,y,5,WHITE);disc(x,y,4,RED);
  }
  return;
 }
 int end=(int)ceilf(n*f);
 for(int j=0;j<=end;j++){
  int x=r_points[2*j],y=r_points[2*j+1];
  float u=j==end?f:(float)j/n;
  if(j==end&&j>0){
   float remainder=j-n*f;
   x=lroundf(x+(r_points[2*j-2]-x)*remainder);
   y=lroundf(y+(r_points[2*j-1]-y)*remainder);
  }
  if(j==end){
   if(id==62||id==64){
    int a=180+(x-180)*9/10,b=180+(y-180)*9/10;
    stroke(a,b,x,y,5,WHITE);stroke(a,b,x,y,3,RED);
   }
   disc(x,y,6,INK);disc(x,y,5,WHITE);disc(x,y,4,RED);
  }else{
   disc(x,y,3,INK);disc(x,y,2,m[TINT]);
  }
 }
}

static void reading(int x,int y,int size,const char *s,const char *unit){
 char value[26];snprintf(value,sizeof value,"%s %s",s,unit);
 if(strlen(s)>5)size=size*4/5;
 text(x,y,size,r_meta[PALE]?INK:WHITE,r_meta[PALE]?WHITE:INK,value);
}
static void home(void){
 const uint16_t *m=r_meta;
 atmosphere();gauge();indicators();
 if(speed<0)light(m[SX],m[SY],m[SH]*2/3,"--");
 else number(m[SX],m[SY],speed,m[SW]/(speed>=100?3:2),m[SH]*11/10);
 char b[20]="--";
 if(soc>=0)snprintf(b,sizeof b,"%d",soc);else if(soc==-2&&has_v)decimal(b,volts);
 reading(m[BX],m[BY],m[RH],b,soc==-2?"V":"%");
 if(has_a)decimal(b,amps);else strcpy(b,"--");
 reading(m[AX],m[AY],m[RH],b,"A");
 if(motor.motion_valid&&motor.faults){
  disc(180,332,12,WHITE);disc(180,332,10,RED);
  stroke(180,326,180,333,3,WHITE);disc(180,337,1,WHITE);
 }
 for(int fd=0;fd<2;fd++){
  int x=link_col66(fd),y=link_row66();
  signal_device(x,y,fd);
 }
}
static void tick(lv_timer_t *timer){
 (void)timer;
 if(paused)return;
 uint32_t dt=lv_tick_elaps(last_tick);last_tick=lv_tick_get();
 if(dt>160)dt=160;
 uint32_t old=elapsed;elapsed+=dt;
 bool moving=speed>0&&(ROUND_ACTIVE_ID<61||ROUND_ACTIVE_ID>78);
 if(moving){
  /* One cycle takes 8 s at low speed and 2.67 s at full effect. */
  phase=wrap66(phase+dt*(1+2*clamp01((float)speed/vent_speed()))/8000.f);
 }else if(speed<=0)phase=0;
 if(dirty||moving||((left||right)&&((old%1060<590)!=(elapsed%1060<590))))refresh(1);
 dirty=false;
}
