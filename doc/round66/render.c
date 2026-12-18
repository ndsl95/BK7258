#define DASHBOARD_KAIFENG_NOR
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "kaifeng.c"
#include "nor_test.h"
int kf_board_temp(void){return 38;}
#include "bms_bluetooth_page.h"
#include "hyperx_speedometer.h"
#include "bms_page.h"
#include "display_pref.h"
static bool chosen=false, fresh=true;
static unsigned threshold=VENT_DEFAULT,storage;
unsigned vent_speed(void){return threshold;}
unsigned vent_save_state(void){return storage;}
void vent_choose(unsigned v){threshold=v;storage=PREF_SAVED;}
bool display_soc(void){return chosen;}
unsigned display_save_state(void){return 0;}
void display_choose(bool v){chosen=v;}
static sc7a20_sample_t value={.z_mg=1000};
bool sc7a20_latest(sc7a20_sample_t *s){*s=value;s->timestamp_ms=lv_tick_get();return fresh;}
bool bms_ble_request(bms_ble_action_t a,const bms_ble_peer_t *p){return true;}
bool fd_ble_request(bms_ble_action_t a,const bms_ble_peer_t *p){return true;}
static uint16_t pixels[360*360];
static void flush(lv_display_t *d,const lv_area_t *a,uint8_t *b){lv_display_flush_ready(d);}
static void frame(lv_obj_t *s,int page){
    if(s!=lv_screen_active()) lv_screen_load(s);
    lv_refr_now(NULL);
    char name[40]; snprintf(name,sizeof name,"page%d.raw",page);
    FILE *f=fopen(name,"wb"); fwrite(pixels,1,sizeof pixels,f); fclose(f);
}
static void advance(void){for(int i=0;i<12;i++){lv_tick_inc(150);fc_imu_update(false,false);}}
static pixel bg[360*360];
/* A cleared status line must restore the actual landscape, including after errors. */
static bool footer_clear(const pixel *buf){
 for(int y=298;y<=324;y++)
  if(memcmp(buf+y*360+86,bg+y*360+86,188*sizeof(pixel)))return false;
 return true;
}
#ifdef ROUND_GALLERY
#include "gallery_frames.h"
#endif
static void check_link_states(int device){
 connection_t *u=&links[device];
 pixel *buf=page[device+3].buf;
 bms_ble_snapshot_t online=u->data,test=online;
 assert(online.state==BMS_LINK_ONLINE&&footer_clear(buf));
 test.state=BMS_LINK_CONNECTING;bms_bluetooth_update(device,&test);
 assert(status[device]==2&&footer_clear(buf));
 test.state=BMS_LINK_WAITING;test.seconds=12;bms_bluetooth_update(device,&test);
 assert(!footer_clear(buf));
 test.state=BMS_LINK_FAILED;bms_bluetooth_update(device,&test);
 assert(choices(u)==3&&!footer_clear(buf));
 test=(bms_ble_snapshot_t){0};bms_bluetooth_update(device,&test);
 assert(choices(u)==1&&footer_clear(buf));
 assert(bms_bluetooth_wheel(device,0,false)&&u->focus&&u->index==0);
 assert(buf[271*360+180]==MINT&&footer_clear(buf));
 test.storage_error=true;bms_bluetooth_update(device,&test);assert(!footer_clear(buf));
 test.storage_error=false;bms_bluetooth_update(device,&test);assert(footer_clear(buf));
 test.job=BMS_JOB_UNAVAILABLE;bms_bluetooth_update(device,&test);assert(!footer_clear(buf));
 test.job=BMS_JOB_NONE;bms_bluetooth_update(device,&test);
 assert(footer_clear(buf)&&buf[271*360+180]==MINT&&choices(u)==1);
 bms_bluetooth_page_enter(device);
 bms_bluetooth_update(device,&online);
 assert(!u->focus&&status[device]==1&&footer_clear(buf));
}
static void capture_attitude(void){
  FILE *movie=fopen("attitude.raw","wb");assert(movie);
  for(int j=0;j<72;j++){
   float t=j*6.2831853f/72,roll=0.38f*sinf(t),tilt=.19f*sinf(2*t);
   float x=tanf(roll),y=tanf(tilt),z=1000/sqrtf(1+x*x+y*y);
   value=(sc7a20_sample_t){.x_mg=lroundf(x*z),.y_mg=lroundf(y*z),.z_mg=lroundf(z)};
   advance();lv_refr_now(NULL);
   assert(!imu_note&&abs(roll_deg-lroundf(roll*57.29578f))<=1&&abs(pitch_deg-lroundf(tilt*57.29578f))<=1);
   assert(fwrite(pixels,1,sizeof pixels,movie)==sizeof pixels);
  }
  fclose(movie);
 }
#ifdef DASHBOARD_STARRY_FIVE
#include "host.h"
#endif
#ifdef NATIVE_CAPTURE
#include "native_capture.h"
#endif
#if defined(NATIVE_CAPTURE) || defined(PROJECT_CAPTURE)
#include "five_capture.h"
#endif
int main(int argc,char **argv){
 lv_init();
 lv_display_t *d=lv_display_create(360,360);
 lv_display_set_color_format(d,LV_COLOR_FORMAT_RGB565);
 lv_display_set_buffers(d,pixels,NULL,sizeof pixels,LV_DISPLAY_RENDER_MODE_FULL);
 lv_display_set_flush_cb(d,flush);

#ifdef NATIVE_CAPTURE
 native_import(argv[1]);
 for(int y=0;y<360;y++)for(int x=0;x<360;x++)bg[y*360+x]=r_page_colors[r_page[y*2/3*240+x*2/3]];
 const int theme=r_meta[ID66];
 bool bike=theme>=67&&theme<=78;
#else
 if(argc==1)test_nor();
 else{
  FILE *f=fopen(argv[1],"rb");assert(f);
  uint8_t *buf=malloc(KF_SIZE+32);
  assert(fread(buf,1,KF_SIZE+32,f)==KF_SIZE+32 && fgetc(f)==EOF);
  fclose(f);
  kf_bundle=buf+32;
 }
 for(int y=0;y<360;y++)for(int x=0;x<360;x++)bg[y*360+x]=r_page_colors[r_page[y*2/3*240+x*2/3]];
 const int theme=r_meta[ID66];
 if(theme==1||theme==32||theme==40){
  pixel splash[360*360];dst=splash;
  FILE *movie=fopen("startup.raw","wb");assert(movie);
  for(int i=0;i<36;i++){
   unsigned percent=i<30?(100*i+14)/29:100;
   kf_boot_draw(percent,1200*percent/100,false);
   assert(fwrite(splash,1,sizeof splash,movie)==sizeof splash);
  }
  fclose(movie);
  kf_boot_draw(68,816,false);
  FILE *f=fopen("page0.raw","wb");assert(f);
  assert(fwrite(splash,1,sizeof splash,f)==sizeof splash);fclose(f);
 }
 if(theme>=43&&theme!=61&&!(theme>=67&&theme<=78)){
  static uint8_t pointer[POINTER_BYTES];
  char path[1024];snprintf(path,sizeof path,"%s/%d/pointer.rgb",getenv("ROUND_ART_DIR"),theme);
  FILE *file=fopen(path,"rb");assert(file);
  assert(fread(pointer,1,sizeof pointer,file)==sizeof pointer&&fgetc(file)==EOF&&pointer[0]==theme);
  fclose(file);r_pointer=pointer;
 }
 if(!pilot_signals()){
  static uint8_t icons[SIGNAL_BYTES];
  char path[1024];snprintf(path,sizeof path,"%s/%d/signals.rgb",getenv("ROUND_ART_DIR"),theme);
  FILE *file=fopen(path,"rb");assert(file);
  assert(fread(icons,1,sizeof icons,file)==sizeof icons&&fgetc(file)==EOF&&icons[0]==theme);
  fclose(file);r_signals=icons;
 }
 bool bike=theme>=67&&theme<=78;
 if(bike){
  char path[1024];snprintf(path,sizeof path,"%s/%d/speed.bar",getenv("ROUND_ART_DIR"),theme);
  FILE *file=fopen(path,"rb");assert(file);
  unsigned char hdr[32];assert(fread(hdr,1,32,file)==32&&!memcmp(hdr,kf_bundle-32,32));
  fseek(file,0,SEEK_END);long bytes=ftell(file)-32;assert(bytes>0&&bytes%6==0);
  fseek(file,32,SEEK_SET);uint16_t *table=malloc(bytes);
  assert(table&&fread(table,1,bytes,file)==bytes);fclose(file);
  r_bar=table;r_bar_words=bytes/2;
 }
#endif
 lv_obj_t *s=lv_screen_active();
 hyperx_speedometer_create(s);
 bms_bluetooth_home_icon_create(s);
 for(int i=0;i<120;i++){lv_tick_inc(20);lv_timer_handler();}
 bms_ble_snapshot_t a={.has_binding=true,.state=BMS_LINK_ONLINE,.bound={.name="ANT 01",.address={1,166}}};
 bms_bluetooth_update(false,&a);
 fd_sample_t m={.motion_valid=true,.rpm=2661,.gear=2,.voltage_valid=true,.decivolts=1053,.motor_valid=true,.motor_c=51,.controller_valid=true,.controller_c=42};
 a.motor=m;strcpy(a.bound.name,"FD 02");bms_bluetooth_update(true,&a);
 hyperx_speedometer_set_speed(68);
 hyperx_speedometer_set_lights(true,HYPERX_BEAM_LOW,false);
 hyperx_speedometer_set_status(2,-2);
 hyperx_speedometer_set_power(true,1053,true,184);

 motor=m;elapsed=0;
#if defined(NATIVE_CAPTURE) || defined(PROJECT_CAPTURE)
 return native_capture(argv[2]);
#endif
#ifdef DASHBOARD_STARRY_FIVE
 return test_starry();
#endif
 {
  for(int i=0;i<4;i++){
   hyperx_speedometer_set_lights(i==0||i==2,i==3?HYPERX_BEAM_OFF:i==0?HYPERX_BEAM_LOW:HYPERX_BEAM_HIGH,i==1||i==2);
   status[1]=(int[]){1,0,2,1}[i];status[0]=(int[]){1,1,2,0}[i];
   refresh(1);frame(s,90+i);
  }
  status[0]=status[1]=1;hyperx_speedometer_set_lights(true,HYPERX_BEAM_LOW,false);
 }
 refresh(1);frame(s,1);
 assert((int)(dashboard_kmh_from_rpm(2661)+.5f)==68);
 assert(dashboard_kmh_from_rpm(-2661)==dashboard_kmh_from_rpm(2661));
 assert(dashboard_kmh_from_rpm(0)==0);
 if(theme==1){
  hyperx_speedometer_set_status(2,100);refresh(1);frame(s,94);
  motor.faults=32;hyperx_speedometer_set_speed(138);
  hyperx_speedometer_set_power(true,1053,true,-1164);
  refresh(1);frame(s,95);
  motor=m;hyperx_speedometer_set_speed(68);
  hyperx_speedometer_set_power(true,1053,true,184);
  hyperx_speedometer_set_status(2,-2);refresh(1);
 }
 pixel saved[360*360];memcpy(saved,page[1].buf,sizeof saved);
 /* The raw motor reading can change before a new speed is published. */
 motor.rpm=5000;refresh(1);assert(!memcmp(saved,page[1].buf,sizeof saved));
 motor.motion_valid=false;refresh(1);assert(!memcmp(saved,page[1].buf,sizeof saved));
 motor=m;
 /* Only the artwork responds to this setting, never the scale or units. */
 pixel art[360*360];
 int limit=r_meta[MAX_KMH]?r_meta[MAX_KMH]:160;
 int gauge_speeds[]={-1,0,limit/2,limit,limit+20};
 for(int i=0;i<5;i++){
  speed=gauge_speeds[i];memcpy(dst,paper,sizeof art);gauge();
  if(i==0&&!bike)assert(!memcmp(dst,paper,sizeof art));
  if(i==1&&bike)assert(!memcmp(dst,art,sizeof art));
  if(i==2||i==3)assert(memcmp(dst,art,sizeof art));
  if(i==4)assert(!memcmp(dst,art,sizeof art));
  memcpy(art,dst,sizeof art);
 }
 int test_speeds[]={0,38,75,128,38,0,-1};
 for(int j=0;j<7;j++){
  speed=test_speeds[j];memcpy(dst,paper,sizeof art);atmosphere();
  if(theme==1&&(j==0||j>=5)){
   if(!j)memcpy(saved,dst,sizeof saved);
   else assert(!memcmp(dst,saved,sizeof saved));
  }else if(bike||j==0||j>=5)assert(!memcmp(dst,paper,sizeof art));
  else assert(memcmp(dst,paper,sizeof art));
  if(j==1||j==2)memcpy(art,dst,sizeof art);
  if(j==3&&!(theme>=61&&theme<=66))assert(!memcmp(art,dst,sizeof art));
  if(j==4&&!bike)assert(memcmp(art,dst,sizeof art));
 }
 /* Verify elapsed-time motion at constant speed and signal loss. */
 speed=68;float start_phase=phase;
 lv_tick_inc(80);tick(NULL);
 assert((phase!=start_phase)==(theme<61||theme>78));
 float held=phase;hyperx_speedometer_pause_animations(true);
 lv_tick_inc(70);tick(NULL);assert(phase==held);
 hyperx_speedometer_pause_animations(false);
 speed=-1;lv_tick_inc(40);tick(NULL);assert(phase==0);
 elapsed=0;
 speed=68;
 refresh(1);memcpy(saved,page[1].buf,sizeof saved);
 for(int fd=0;fd<=1;fd++){
  for(int mode=0;mode<=2;mode+=2){
   status[fd]=mode;refresh(1);
   int diff=0;
   for(int i=0;i<360*360;i++)if(saved[i]!=page[1].buf[i]){
    assert(abs(i%360-link_col66(fd)-14)<=11 && abs(i/360-link_row66()-8)<=11);
    diff++;
   }
   assert(diff>10);
  }
  status[fd]=1;
 }
 motor=m;
 hyperx_speedometer_set_lights(false,HYPERX_BEAM_LOW,false);
 refresh(1);memcpy(saved,page[1].buf,sizeof saved);
 for(int k=1;k<=3;k++){
  hyperx_speedometer_set_lights(k&1,HYPERX_BEAM_LOW,k&2);
  elapsed=0;refresh(1);assert(memcmp(saved,page[1].buf,sizeof saved));
  if(k==3){
   frame(s,25);
   {
    pixel icon[360*360];dst=icon;memset(icon,0,sizeof icon);
    signal_arrow(90,90,-1);signal_arrow(180,90,1);
    int painted=0;
    for(int v=-13;v<=13;v++)for(int u=-13;u<=13;u++){
     assert(icon[(90+v)*360+90-u]==icon[(90+v)*360+180+u]);
     painted+=!!icon[(90+v)*360+90-u];
    }
    assert(painted>100);dst=page[1].buf;
   }
  }
  elapsed=590;refresh(1);assert(!memcmp(saved,page[1].buf,sizeof saved));
 }
 hyperx_speedometer_set_lights(0,0,0);
 hyperx_speedometer_set_speed(128);hyperx_speedometer_set_status(3,100);
 hyperx_speedometer_set_power(true,1053,true,-1268);refresh(1);frame(s,12);
 /* With three digits and gear 3, painting the lights last must give the
    same result. Any overlap with a live reading would change pixels. */
 memcpy(saved,page[1].buf,sizeof saved);
 elapsed=0;
 hyperx_speedometer_set_lights(true,HYPERX_BEAM_HIGH,true);
 refresh(1);
 int dx=pilot_signals()?29:r_signals[3];
 int lx=r_meta[LX]+(pilot_signals()?0:(int8_t)r_signals[1]);
 int ly=r_meta[LY]+(pilot_signals()?0:(int8_t)r_signals[2]);
 dst=saved;
 signal_arrow(lx-dx,ly,-1);
 signal_arrow(lx+(theme>=61&&theme<=78?dx:57),ly,1);
 signal_beam(lx,ly);
 dst=page[1].buf;
 if(memcmp(saved,dst,sizeof saved)){
  fprintf(stderr,"Lamp overlaps a reading in theme %d\n",theme);
  assert(0);
 }
 hyperx_speedometer_set_lights(false,HYPERX_BEAM_OFF,false);
 hyperx_speedometer_set_speed(-1);hyperx_speedometer_set_status(255,-1);
 hyperx_speedometer_set_power(false,0,false,0);status[0]=status[1]=0;
 refresh(1);frame(s,13);memcpy(saved,page[1].buf,sizeof saved);
 hyperx_speedometer_set_speed(0);hyperx_speedometer_set_status(0,0);
 hyperx_speedometer_set_power(true,0,true,0);refresh(1);frame(s,32);
 assert(memcmp(saved,page[1].buf,sizeof saved));status[0]=status[1]=1;
 lv_obj_t *vent=kf_vent_create();
 kf_vent_enter();frame(vent,26);
 assert(!kf_vent_wheel(1,false));
 assert(kf_vent_wheel(0,false)&&vent_draft==75);
 kf_vent_wheel(1,false);assert(vent_draft==80&&vent_speed()==75);
 frame(vent,27);
 kf_vent_wheel(0,true);assert(vent_draft<0&&vent_speed()==75);
 vent_tap(58,230);assert(vent_draft==70);
 vent_tap(302,230);assert(vent_draft==75);
 for(int i=0;i<30;i++)kf_vent_wheel(1,false);
 assert(vent_draft==140);frame(vent,28);
 for(int i=0;i<30;i++)kf_vent_wheel(-1,false);
 assert(vent_draft==30);frame(vent,29);
 vent_tap(204,230);assert(vent_draft==100);
 vent_tap(225,309);assert(vent_draft<0&&vent_speed()==75);
 vent_tap(204,230);vent_tap(131,307);
 assert(vent_speed()==100&&vent_draft<0);frame(vent,30);
 bms_sample_t pack={.count=32,.soc=76,.pack_mv=105250,.spread_mv=18,.deciamps=184,.low_index=17,.high_index=27};
 for(int j=0;j<32;j++) pack.cell_mv[j]=3283+j*7%16;
 pack.cell_mv[17]=3282; pack.cell_mv[27]=3300;
 lv_obj_t *cells_page=bms_page_create(&pack);frame(cells_page,2);
 assert(kf_cell_wheel(0,false)&&detail==0);
 for(int i=1;i<=32;i++)assert(kf_cell_wheel(1,false)&&detail==i%32);
 choose_cell(17);frame(cells_page,14);kf_cell_enter();

 lv_obj_t *ant=bms_bluetooth_page_create(NULL),*fd=controller_page_create(NULL);
 frame(ant,3);frame(fd,4);
 for(int device=0;device<2;device++){
  connection_t *u=&links[device];
  lv_obj_t *screen=device?fd:ant;
  /* On either side of the text the artwork must remain unpainted. */
  pixel *buf=page[device+3].buf;
  for(int x=60;x<=300;x++){
   assert(buf[240*360+x]==bg[240*360+x]);
   assert(buf[271*360+x]==bg[271*360+x]);
  }
  assert(bms_bluetooth_wheel(device,0,false)&&u->focus&&u->index==0);
  frame(screen,19+device*3);
  assert(buf[271*360+116]==MINT&&buf[271*360+250]==bg[271*360+250]);
  assert(bms_bluetooth_wheel(device,1,false)&&u->index==1);
  frame(screen,20+device*3);
  assert(buf[271*360+250]==MINT&&buf[271*360+116]==bg[271*360+116]);
  assert(bms_bluetooth_wheel(device,0,false)&&u->view==REMOVE&&u->index==0);
  frame(screen,21+device*3);
  assert(bms_bluetooth_wheel(device,0,true)&&u->view==MAIN&&!u->focus);
  assert(buf[271*360+250]==bg[271*360+250]);
  check_link_states(device);
 }
 puts("PASS both links: online, connecting, retry, failed, unbound focus, storage and BLE recovery");
 puts("PASS both links: search focus, unbind focus, confirmation and cancel");
 s=dashboard_diag_create();dashboard_utility_update(&m,&pack);frame(s,5);
 s=dashboard_settings_create(NULL);dashboard_utility_update(&m,&pack);frame(s,6);
 s=fc_imu_create();advance();frame(s,8);assert(!imu_note && roll_deg==0);
 if(theme==1)capture_attitude();
 value=(sc7a20_sample_t){.x_mg=-208,.y_mg=52,.z_mg=977};advance();frame(s,7);
 assert(roll_deg==-12 && pitch_deg==3 && imu_fresh && xyz[0]==-208 && xyz[1]==52 && xyz[2]==977);
 assert(landscape && SIDE==456);
 value.x_mg=-207;lv_tick_inc(40);fc_imu_update(false,false);
 assert(xyz[0]==-207 && roll_deg==-12);
#ifdef ROUND_GALLERY
 if(r_meta[0]==82)for(int i=0;i<3;i++){
  value=(sc7a20_sample_t){.x_mg=408,.y_mg=(i-1)*318,.z_mg=875};
  advance();assert(roll_deg==25&&pitch_deg==(i-1)*20);frame(s,80+i);
 }
 if(r_meta[0]==61){
  value=(sc7a20_sample_t){.x_mg=610,.y_mg=339,.z_mg=727};
  advance();assert(roll_deg==40&&pitch_deg==25);frame(s,83);
 }
#endif
 for(int i=0;i<3;i++){
  value=(sc7a20_sample_t){.x_mg=-408,.y_mg=(i-1)*318,.z_mg=875};
  advance();assert(roll_deg==-25 && pitch_deg==(i-1)*20);frame(s,35+i);
 }
 fc_imu_update(true,false);frame(s,9);
 assert(!strcmp(imu_note,"行驶中") && imu_fresh && xyz[0]==-408);
 fresh=false; fc_imu_update(false,false); assert(!strcmp(imu_note,"传感异常") && !imu_fresh);frame(s,38);
 fresh=true; value=(sc7a20_sample_t){.z_mg=1400};
 advance();assert(!strcmp(imu_note,"等待稳定"));
#ifdef ROUND_GALLERY
 if(r_meta[0]==61)frame(s,84);
#endif
 value=(sc7a20_sample_t){.x_mg=208,.y_mg=-52,.z_mg=977};
 advance();assert(roll_deg==12&&pitch_deg==-3);
#ifdef ROUND_GALLERY
 if(r_meta[0]==61)frame(s,85);
#endif
 fc_imu_update(false,true); assert(roll_deg==0 && pitch_deg==0 && !imu_note && zero_notice && xyz[0]==208);frame(s,39);
 puts("PASS IMU stable, direction, movement, stale, magnitude and zero");
 a=(bms_ble_snapshot_t){0};bms_bluetooth_update(false,&a);bms_bluetooth_update(true,&a);frame(ant,10);frame(fd,11);
 assert(bms_bluetooth_wheel(false,0,false));assert(bms_bluetooth_wheel(false,0,false));
 a.job=BMS_JOB_SCAN_DONE;a.job_revision=1;a.count=1;strcpy(a.results[0].name,"ANT 01");
 bms_bluetooth_update(false,&a);frame(ant,15);
 bms_bluetooth_wheel(false,0,false);assert(links[0].view==BIND);frame(ant,16);
 bms_bluetooth_wheel(false,0,true);assert(links[0].view==MAIN);
 bms_page_update(&(bms_sample_t){0});frame(cells_page,17);
 m.faults=32;dashboard_utility_update(&m,&pack);frame(page[5].root,18);

#ifdef ROUND_GALLERY
 gallery_frames();
#endif
 printf("PASS round %d\n",r_meta[0]);
 return 0;
}
