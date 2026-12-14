#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "kaifeng.c"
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
static void settle_speed(int speed){
 hyperx_speedometer_set_speed(speed);
 for(int j=0;j<100;j++){lv_tick_inc(40);lv_timer_handler();}
}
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
/* A cleared status line must restore the actual landscape, including after errors. */
static bool footer_clear(const pixel *buf){
 for(int y=298;y<=324;y++)
  if(memcmp(buf+y*360+86,paper+y*360+86,188*sizeof(pixel)))return false;
 return true;
}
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
int main(void){
 lv_init();
 lv_display_t *d=lv_display_create(360,360);
 lv_display_set_color_format(d,LV_COLOR_FORMAT_RGB565);
 lv_display_set_buffers(d,pixels,NULL,sizeof pixels,LV_DISPLAY_RENDER_MODE_FULL);
 lv_display_set_flush_cb(d,flush);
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
 for(int j=0;j<70;j++){lv_tick_inc(40);lv_timer_handler();}
 /* Sample a lit frame even when the timer loop ends during blink-off. */
 uint32_t saved_elapsed=elapsed;
 elapsed-=elapsed%1060;
 refresh(1);frame(s,1);
 hyperx_speedometer_set_lights(true,HYPERX_BEAM_LOW,true);
 refresh(1);frame(s,25);
 pixel *home_buf=page[1].buf;
 int previous=24;
 for(int d=3;d<=16;d++){
  int height=0;
  for(int dy=-12;dy<=12;dy++){
   int row=(222+dy)*360;
   pixel a=home_buf[row+114-d],b=home_buf[row+246+d];
   assert((a==MINT)==(b==MINT));
   assert((a==MINT)==(home_buf[(222-dy)*360+114-d]==MINT));
   height+=a==MINT;
  }
  assert(height>0&&height<=previous);
  if(d==3)assert(height==23);
  if(d==16)assert(height==1);
  previous=height;
 }
 /* A formerly square tip must taper within the shaft height. */
 assert(home_buf[226*360+102]!=MINT);
 elapsed+=590;refresh(1);
 assert(home_buf[222*360+98]!=MINT&&home_buf[222*360+262]!=MINT);
 puts("PASS mirrored triangular turn signals and blink-off");
 hyperx_speedometer_set_lights(true,HYPERX_BEAM_LOW,false);
 elapsed=saved_elapsed;refresh(1);
 hyperx_speedometer_set_speed(108);
 for(int j=0;j<100;j++){lv_tick_inc(40);lv_timer_handler();}
 assert(pressure>1.3f);
 frame(s,12);
 hyperx_speedometer_set_speed(-1);lv_tick_inc(50);lv_timer_handler();assert(pressure==0);
 frame(s,13);
 settle_speed(74);assert(pressure<1);frame(s,32);
 settle_speed(75);assert(pressure>1);frame(s,33);
 settle_speed(72);assert(pressure>1);
 settle_speed(71);assert(pressure<1);frame(s,34);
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
 settle_speed(99);assert(pressure<1);
 settle_speed(100);assert(pressure>1);
 settle_speed(97);assert(pressure>1);
 settle_speed(96);assert(pressure<1);
 kf_vent_wheel(0,false);kf_vent_wheel(-1,false);kf_vent_wheel(0,false);
 assert(vent_speed()==95&&vent_draft<0);
 settle_speed(95);assert(pressure>1);
 vent_choose(100);settle_speed(98);assert(pressure<1);
 settle_speed(-1);assert(pressure==0);
 for(int v=VENT_MIN;v<=VENT_MAX;v+=VENT_STEP){
  vent_choose(v);
  settle_speed(v-1);assert(pressure<1);
  settle_speed(v);assert(pressure>1);
  settle_speed(v-3);assert(pressure>1);
  settle_speed(v-4);assert(pressure<1);
 }
 vent_choose(75);storage=PREF_RAM;refresh(8);frame(vent,31);
 puts("PASS 23 limits, hysteresis, missing speed, change, cancel, touch, wheel");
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
   assert(buf[240*360+x]==paper[240*360+x]);
   assert(buf[271*360+x]==paper[271*360+x]);
  }
  assert(bms_bluetooth_wheel(device,0,false)&&u->focus&&u->index==0);
  frame(screen,19+device*3);
  assert(buf[271*360+116]==MINT&&buf[271*360+250]==paper[271*360+250]);
  assert(bms_bluetooth_wheel(device,1,false)&&u->index==1);
  frame(screen,20+device*3);
  assert(buf[271*360+250]==MINT&&buf[271*360+116]==paper[271*360+116]);
  assert(bms_bluetooth_wheel(device,0,false)&&u->view==REMOVE&&u->index==0);
  frame(screen,21+device*3);
  assert(bms_bluetooth_wheel(device,0,true)&&u->view==MAIN&&!u->focus);
  assert(buf[271*360+250]==paper[271*360+250]);
  check_link_states(device);
 }
 puts("PASS both links: online, connecting, retry, failed, unbound focus, storage and BLE recovery");
 puts("PASS both links: search focus, unbind focus, confirmation and cancel");
 s=dashboard_diag_create();dashboard_utility_update(&m,&pack);frame(s,5);
 s=dashboard_settings_create(NULL);dashboard_utility_update(&m,&pack);frame(s,6);
 s=fc_imu_create();advance();frame(s,8);assert(!imu_note && roll_deg==0);
 value=(sc7a20_sample_t){.x_mg=-208,.y_mg=52,.z_mg=977};advance();frame(s,7);
 assert(roll_deg==-12 && pitch_deg==3 && imu_fresh && xyz[0]==-208 && xyz[1]==52 && xyz[2]==977);
 assert(landscape && SIDE==456);
 value.x_mg=-207;lv_tick_inc(40);fc_imu_update(false,false);
 assert(xyz[0]==-207 && roll_deg==-12);
 for(int i=0;i<3;i++){
  value=(sc7a20_sample_t){.x_mg=-408,.y_mg=(i-1)*318,.z_mg=875};
  advance();assert(roll_deg==-25 && pitch_deg==(i-1)*20);frame(s,35+i);
 }
 fc_imu_update(true,false);frame(s,9);
 assert(!strcmp(imu_note,"行驶中") && imu_fresh && xyz[0]==-408);
 fresh=false; fc_imu_update(false,false); assert(!strcmp(imu_note,"传感异常") && !imu_fresh);frame(s,38);
 fresh=true; value=(sc7a20_sample_t){.z_mg=1400};
 advance();assert(!strcmp(imu_note,"等待稳定"));
 value=(sc7a20_sample_t){.x_mg=208,.y_mg=-52,.z_mg=977};
 advance();assert(roll_deg==12&&pitch_deg==-3);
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
 puts("PASS speed, missing, full eruption, 32 cells, scan, confirmation, fault, unbound");
 return 0;
}
