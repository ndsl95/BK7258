/* Uses production dispatch and rendering. Only peripherals are replaced. */
static unsigned mock_light=85,mock_sensitivity=STAR_LIGHT_SENS_DEFAULT,current=1;
unsigned star_light(void){return mock_light;}
unsigned star_light_state(void){return PREF_DEFAULT;}
void star_light_choose(unsigned v){mock_light=v;}
unsigned star_light_sensitivity(void){return mock_sensitivity;}
unsigned star_light_sensitivity_state(void){return PREF_DEFAULT;}
void star_light_sensitivity_choose(unsigned v){mock_sensitivity=v;}
bool star_backlight(unsigned v){return v==STAR_LIGHT_AUTO||(v>=10&&v<=100);}
static void input(int step,bool hold,int x,int y,bool moving){
 unsigned to=star_event(current,step,hold,x,y,moving);
 if(to){assert(to<=8&&page[to].root);current=to;star_enter(to);}
}
void star_queue_touch(unsigned n,int x,int y,bool hold){assert(n==current);input(0,hold,x,y,false);}
static void capture(int id){refresh(current);frame(page[current].root,id);}
static void wheel(int step){input(step,false,-1,0,false);}
static void tap(int x,int y){star_queue_touch(current,x,y,false);}
static void hold(void){input(0,true,-1,0,false);assert(current==1&&sf.focus<0&&!sf.cal&&!sf.fault&&vent_draft==-1);}
#if ROUND_THEME_ID==32 || ROUND_THEME_ID==40
static void check_painted_sky(void){
 static pixel first[360*360];
 int save=speed;float t=phase;
 dst=page[1].buf;
 for(int v=-1;v<=0;v++){
  speed=v;memcpy(dst,paper,sizeof first);atmosphere();assert(!memcmp(dst,paper,sizeof first));
 }
 speed=80;
#if ROUND_THEME_ID==40
 for(int j=0;j<110;j++)volcano_step(40);
 assert(pressure>1);
 speed=72;volcano_step(40);assert(pressure>1);
 speed=71;for(int j=0;j<40;j++)volcano_step(40);
 assert(pressure<1);
#endif
 int high=0,low=0;
 for(int frame=0;frame<72;frame++){
  memcpy(dst,paper,sizeof first);phase=frame/72.f;atmosphere();
  if(!frame)memcpy(first,dst,sizeof first);
  if(frame==18)for(int j=0;j<360*360;j++)if(first[j]!=dst[j]){
   if(j<130*360)high++;
   if(j>190*360)low++;
  }
#if ROUND_THEME_ID==32
  for(int y=244;y<262;y++)assert(!memcmp(dst+360*y+213,paper+360*y+213,52*sizeof(pixel)));
#endif
 }
 printf("Landscape %d: %d upper and %d lower pixels changed\n",ROUND_THEME_ID,high,low);
 assert(high>120&&low>100);
 speed=save;phase=t;refresh(1);
}
#else
static void check_painted_sky(void){
 static pixel sky[360*360];
 int prior=speed;float old_phase=phase;
 dst=page[1].buf;
 for(int pass=0;pass<6;pass++){
  speed=(int[]){0,-1,75,160,75,0}[pass];
  phase=pass==4?.25f:0;
  memcpy(dst,paper,sizeof sky);atmosphere();
  if(pass==0||pass==2)memcpy(sky,dst,sizeof sky);
  if(pass==1||pass==3)assert(!memcmp(sky,dst,sizeof sky));
  if(pass==4){
   int left_cloud=0,right_cloud=0,sky_strokes=0,hills=0,buildings=0;
   for(int y=0;y<360;y++)for(int x=0;x<360;x++){
    if(sky[360*y+x]==dst[360*y+x])continue;
    if(abs(x-106)<26&&abs(y-205)<26)left_cloud++;
    if(abs(x-277)<36&&abs(y-173)<36)right_cloud++;
    if(x>145&&x<195&&y>65&&y<158)sky_strokes++;
    if(y>244&&y<280)hills++;
    if(y>=290)buildings++;
    assert(!(x>=215&&x<=222&&y>=239&&y<=282));
    assert(!(x>=155&&x<=205&&y>=223&&y<=238));
   }
   assert(left_cloud>400&&right_cloud>800);
   printf("Blue flow: %d central, %d hills, %d village pixels changed\n",sky_strokes,hills,buildings);
   assert(sky_strokes>300&&hills>200&&buildings>200);
  }
  if(pass==5){
   for(int y=0;y<360;y++)for(int x=0;x<360;x++){
    if(abs(x-237)>55||abs(y-93)>55)assert(dst[360*y+x]==paper[360*y+x]);
   }
  }
 }
 // Check the full cycle, including the ends of each moving brush.
 for(int frame=0;frame<72;frame++){
  memcpy(dst,paper,sizeof sky);
  starry_background(dst,paper,1,frame/72.f,237,93);
  for(int y=239;y<=282;y++)assert(!memcmp(dst+y*360+215,paper+y*360+215,8*sizeof(pixel)));
  for(int y=223;y<=238;y++)assert(!memcmp(dst+y*360+155,paper+y*360+155,51*sizeof(pixel)));
 }
 speed=prior;phase=old_phase;refresh(1);
 puts("PASS stationary, missing speed, capped sky, painted sky and clean deceleration");
}
#endif
#ifdef SF_SCENE_PREVIEW
#include "scene21.h"
#endif
static int test_starry(void){
 check_painted_sky();
 bms_sample_t cells_data={.count=32,.soc=76,.pack_mv=105250,.spread_mv=18,.deciamps=184,.low_index=17,.high_index=27};
 for(int j=0;j<32;j++)cells_data.cell_mv[j]=3283+j*7%16;
 cells_data.cell_mv[17]=3282;cells_data.cell_mv[27]=3300;
 bms_page_create(&cells_data);bms_bluetooth_page_create(NULL);controller_page_create(NULL);
 dashboard_diag_create();dashboard_settings_create(NULL);fc_imu_create();kf_vent_create();
 fd_sample_t m=motor;dashboard_utility_update(&m,&cells_data);
 advance();assert(!imu_note);
 lv_screen_load(page[SF_IMU].root);capture_attitude();
 value=(sc7a20_sample_t){.x_mg=-205,.y_mg=156,.z_mg=966};advance();
 assert(roll_deg<0&&pitch_deg>0);
#ifdef SF_SCENE_PREVIEW
 return export_scene21();
#endif
 capture(1);
#if ROUND_THEME_ID==1
 // Optional raw frames for cross-build comparisons. Never write into the gallery.
 const char *preview=getenv("STARRY_RGB565");
 if(preview && *preview){
  const int previous=speed;
  const float saved=phase;
  FILE *out=fopen(preview,"wb");
  assert(out);
  speed=75;
  const char *asset=getenv("STARRY_ANIMATION");
  void *blob=NULL;
  int count=60;
  if(asset && *asset){
   FILE *in=fopen(asset,"rb");assert(in);
   fseek(in,0,SEEK_END);long size=ftell(in);rewind(in);
   assert(size>0);blob=malloc(size);assert(blob && fread(blob,1,size,in)==(size_t)size);
   fclose(in);assert(theme_mount(blob,size));count=64;
  }
  for(int i=0;i<count;i++){
   phase=(float)i/count; refresh(1);
   size_t n=fwrite(page[1].buf,sizeof(pixel),360*360,out);
   assert(n==360*360);
  }
  fclose(out);
  const char *sweep=getenv("STARRY_SWEEP");
  if(blob && sweep && *sweep){
   FILE *movie=fopen(sweep,"wb");assert(movie);
   phase=0;
   for(int i=0;i<250;i++){
    speed=i<12 || i>=238?0:(i<125?i-12:238-i);
    if(speed>0)phase=wrap66(phase+.04f*(1+2*clamp01((float)speed/vent_speed()))/8.f);
    else phase=0;
    refresh(1);
    assert(fwrite(page[1].buf,sizeof(pixel),360*360,movie)==360*360);
   }
   fclose(movie);
  }
  if(blob){theme_mount(NULL,0);free(blob);}
  phase=saved;speed=previous;refresh(1);
 }
#endif
 const unsigned ring[]={1,2,5,7,6};
 for(int i=1;i<=5;i++){wheel(1);assert(current==ring[i%5]);}
 for(int i=4;i>=0;i--){wheel(-1);assert(current==ring[i]);}
 wheel(1);capture(2);wheel(0);tap(148,239);assert(current==2&&detail==-1);
 wheel(1);capture(3);wheel(0);assert(sf.fault);capture(31);wheel(0);assert(!sf.fault);
 motor.faults=32;capture(32);motor=m;
 wheel(1);capture(4);wheel(0);assert(sf.cal&&!sf.cal_choice);capture(41);
 wheel(0);assert(!sf.cal&&roll_deg<0);
 wheel(0);wheel(1);input(0,false,-1,0,true);assert(sf.cal&&!zero_notice&&!sf.cal_choice);capture(42);
 fresh=false;advance();wheel(1);wheel(0);assert(!zero_notice&&sf.cal);fresh=true;advance();
 hold();assert(roll_deg<0);wheel(-1);wheel(-1);wheel(0);wheel(1);wheel(0);
 assert(!sf.cal&&zero_notice&&roll_deg==0&&pitch_deg==0);capture(43);
 wheel(1);capture(5);wheel(0);capture(50);wheel(-1);wheel(0);assert(sf.focus<0);wheel(1);assert(current==1);
 wheel(0);assert(current==6&&sf.focus==0);wheel(0);assert(sf.view==SF_DISPLAY);capture(51);
 wheel(0);capture(511);wheel(1);wheel(0);assert(display_soc());hold();
 wheel(-1);tap(173,110);tap(123,display_row(0));tap(148,144);assert(!display_soc());
 wheel(1);wheel(0);capture(512);wheel(1);assert(star_brightness()==90);hold();assert(star_brightness()==85);
 wheel(-1);tap(176,108);tap(159,display_row(1));tap(308,231);tap(140,300);assert(star_light()==90);
 wheel(1);wheel(0);assert(current==8);capture(513);
 wheel(1);assert(vent_draft==80);hold();assert(vent_speed()==75);
 wheel(0);wheel(0);tap(180,display_row(2));assert(current==8);
 tap(80,230);assert(vent_draft==30);tap(278,230);assert(vent_draft==140);
 tap(224,301);assert(vent_speed()==75&&current==6&&sf.focus==2);
 wheel(0);wheel(1);wheel(0);assert(vent_speed()==80&&current==6);vent_choose(75);
 tap(180,display_row(DISPLAY_BACK));wheel(1);wheel(0);assert(sf.view==SF_DEVICES);capture(52);
 for(int fd=0;fd<2;fd++){
  if(fd)wheel(1);
  wheel(0);assert(current==3+fd);capture(521+fd);
  connection_t *u=&links[fd];bms_ble_snapshot_t s=u->data;
  wheel(1);wheel(0);assert(u->view==REMOVE&&!u->index);capture(531+fd);wheel(0);
  wheel(0);assert(u->view==LIST&&u->pending&&!visible_peers(u));capture(571+fd);
  s.job=BMS_JOB_SCAN_DONE;
  for(int j=0;j<BMS_BLE_RESULTS;j++){
   bms_ble_peer_t *peer=&s.results[j];
   int id=j==0?(fd?2:1):j==1?(fd?5:3):2*j+2+fd;
   snprintf(peer->name,sizeof peer->name,"%s %02d",fd?"FD":"ANT",id);
   peer->address[0]=id/10*16+id%10;peer->address[1]=0xa0+16*(j%6)+(6+j)%10;
   peer->rssi=-48-4*j;
  }
  for(int n=0;n<=BMS_BLE_RESULTS;n++){
   s.job_revision++;s.count=n;bms_bluetooth_update(fd,&s);
   assert(!u->pending&&visible_peers(u)==(n>4?4:n));
   assert(choices(u)==visible_peers(u)+1);
   star_list_page(current,1);
   assert(u->offset==(n>4?4:0));
   if(n>4)assert(visible_peers(u)==(n>8?4:n-4));
   star_list_page(current,-1);assert(!u->offset);
  }
  s.job_revision++;s.count=fd?7:9;bms_bluetooth_update(fd,&s);
  wheel(1);capture(541+fd);wheel(0);assert(u->view==BIND&&!u->index);
  capture(551+fd);wheel(0);assert(u->view==LIST&&u->index==1);
  wheel(1);wheel(1);wheel(1);assert(u->offset==4&&u->index==0);
  capture(581+fd);wheel(-1);assert(u->offset==0&&u->index==3);
  tap(258,267);assert(u->offset==4&&u->index==0);
  tap(180,138);assert(u->view==BIND&&u->choice.address[0]==s.results[5].address[0]);
  wheel(0);assert(u->view==LIST&&u->offset==4&&u->index==1);
  star_list_page(current,1);assert(u->offset==(fd?4:8));
  capture(591+fd);tap(180,222);assert(u->view==LIST);
  tap(180,96);assert(u->view==BIND&&u->choice.address[0]==s.results[fd?4:8].address[0]);
  wheel(0);tap(101,267);assert(u->offset==(fd?0:4));
  tap(180,309);assert(u->view==MAIN);
  wheel(-1);wheel(0);assert(current==6&&sf.view==SF_DEVICES&&sf.focus==fd);
 }
 wheel(1);wheel(0);wheel(1);wheel(0);assert(sf.view==SF_SYSTEM);capture(53);
 wheel(0);assert(sf.view==SF_ROOT&&sf.focus==2);hold();
 tap(link_col66(true),link_row66());assert(current==4);wheel(-1);wheel(0);assert(current==1);
 tap(link_col66(false),link_row66());assert(current==3);hold();
 bms_page_update(&(bms_sample_t){0});wheel(1);tap(39,260);assert(current==2);wheel(0);assert(current==3);wheel(-1);wheel(0);assert(current==2);hold();
 for(int fd=0;fd<2;fd++){
  tap(link_col66(fd),link_row66());assert(current==3+fd);
  bms_ble_snapshot_t failed={.state=BMS_LINK_FAILED,.has_binding=true};
  bms_bluetooth_update(fd,&failed);assert(choices(&links[fd])==4);capture(561+fd);
  wheel(-1);wheel(0);assert(current==1);
 }
 wheel(0);wheel(0);wheel(1);wheel(0);assert(sf.view==SF_LIGHT);
 for(int i=0;i<22;i++)wheel(-1);
 assert(star_brightness()==STAR_LIGHT_AUTO);tap(224,301);assert(star_brightness()==90);
 wheel(0);for(int i=0;i<4;i++)wheel(1);
 assert(star_brightness()==100);star_queue_touch(current,133,301,true);assert(current==1&&star_brightness()==90);
 wheel(0);wheel(0);tap(180,display_row(DISPLAY_SENS));assert(sf.view==SF_SENSITIVITY);
 wheel(1);assert(star_brightness_sensitivity()==3&&star_light_sensitivity()==2&&star_brightness()==90);
 tap(224,302);assert(sf.view==SF_DISPLAY&&sf.focus==DISPLAY_SENS&&star_light_sensitivity()==2);
 wheel(0);tap(278,207);assert(star_brightness_sensitivity()==STAR_LIGHT_SENS_MAX);
 wheel(0);assert(sf.view==SF_DISPLAY&&star_light_sensitivity()==STAR_LIGHT_SENS_MAX);
 wheel(0);wheel(-1);hold();assert(star_brightness_sensitivity()==STAR_LIGHT_SENS_MAX);
 puts("PASS five-page wheel, touch, hold, links, preferences, IMU, missing data and fault states");
 return 0;
}
