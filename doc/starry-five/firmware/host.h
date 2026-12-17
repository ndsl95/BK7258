/* Uses production dispatch and rendering. Only peripherals are replaced. */
static unsigned mock_light=85,current=1;
unsigned star_light(void){return mock_light;}
unsigned star_light_state(void){return PREF_DEFAULT;}
void star_light_choose(unsigned v){mock_light=v;}
bool star_backlight(unsigned v){return v>=10&&v<=100;}
static void input(int step,bool hold,int x,int y,bool moving){
 unsigned to=star_event(current,step,hold,x,y,moving);
 if(to){assert(to<=8&&page[to].root);current=to;star_enter(to);}
}
void star_queue_touch(unsigned n,int x,int y,bool hold){assert(n==current);input(0,hold,x,y,false);}
static void capture(int id){refresh(current);frame(page[current].root,id);}
static void wheel(int step){input(step,false,-1,0,false);}
static void tap(int x,int y){star_queue_touch(current,x,y,false);}
static void hold(void){input(0,true,-1,0,false);assert(current==1&&sf.focus<0&&!sf.cal&&!sf.fault&&vent_draft==-1);}
static int test_starry(void){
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
 capture(1);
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
 wheel(-1);tap(173,110);tap(123,105);tap(148,144);assert(!display_soc());
 wheel(1);wheel(0);capture(512);wheel(1);assert(star_brightness()==90);hold();assert(star_brightness()==85);
 wheel(-1);tap(176,108);tap(159,166);tap(308,231);tap(140,300);assert(star_light()==90);
 wheel(1);wheel(0);assert(current==8);capture(513);
 wheel(1);assert(vent_draft==80);hold();assert(vent_speed()==75);
 wheel(0);wheel(0);wheel(-1);wheel(-1);wheel(0);assert(current==8);
 tap(80,230);assert(vent_draft==30);tap(278,230);assert(vent_draft==140);
 tap(224,301);assert(vent_speed()==75&&current==6&&sf.focus==2);
 wheel(0);wheel(1);wheel(0);assert(vent_speed()==80&&current==6);vent_choose(75);
 wheel(1);wheel(0);wheel(1);wheel(0);assert(sf.view==SF_DEVICES);capture(52);
 for(int fd=0;fd<2;fd++){
  if(fd)wheel(1);
  wheel(0);assert(current==3+fd);capture(521+fd);
  connection_t *u=&links[fd];bms_ble_snapshot_t s=u->data;
  wheel(1);wheel(0);assert(u->view==REMOVE&&!u->index);capture(531+fd);wheel(0);
  wheel(0);assert(u->view==LIST);
  s.job=BMS_JOB_SCAN_DONE;s.job_revision++;s.count=2;
  strcpy(s.results[0].name,fd?"FD 02":"ANT 01");strcpy(s.results[1].name,fd?"FD 05":"ANT 03");
  bms_bluetooth_update(fd,&s);wheel(1);capture(541+fd);wheel(0);assert(u->view==BIND&&!u->index);
  capture(551+fd);wheel(0);wheel(-1);wheel(0);assert(u->view==MAIN);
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
 assert(star_brightness()==10);tap(224,301);assert(star_brightness()==90);
 wheel(0);for(int i=0;i<4;i++)wheel(1);
 assert(star_brightness()==100);star_queue_touch(current,133,301,true);assert(current==1&&star_brightness()==90);
 puts("PASS Starry five-page wheel, touch, hold, links, preferences, IMU, missing data and fault states");
 return 0;
}
