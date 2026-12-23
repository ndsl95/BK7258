/* Shared wheel contract for independently compiled five-page themes. Keep the eight physical LVGL screen IDs for CLI
 * compatibility. Several menu views reuse the settings screen's framebuffer. */
#if !defined(ROUND66) || (ROUND_THEME_ID != 1 && ROUND_THEME_ID != 32 && ROUND_THEME_ID != 40)
#error Unsupported five-page theme
#elif defined(DASHBOARD_NATIVE)
static const char *native_name(void){
 static char label[12];
 if(!ROUND_ACTIVE_ID)return "BASIC";
 if(ROUND_ACTIVE_ID==1)return "星月夜";
 if(ROUND_ACTIVE_ID==32)return "富春山居图";
 if(ROUND_ACTIVE_ID==40)return "凯风快晴";
 snprintf(label,sizeof label,"No. %03u",ROUND_ACTIVE_ID);return label;
}
#define SF_NAME native_name()
#define SF_EFFECT_NAME (ROUND_ACTIVE_ID==32?"江风满幅":ROUND_ACTIVE_ID==40?"喷发速度":ROUND_ACTIVE_ID==1?"日轮满幅":"满幅车速")
#define SF_EFFECT_TITLE (ROUND_ACTIVE_ID==32?"江风满幅车速":SF_EFFECT_NAME)
#elif ROUND_THEME_ID == 32
#define SF_NAME "富春山居图"
#define SF_EFFECT_NAME "江风满幅"
#define SF_EFFECT_TITLE "江风满幅车速"
#elif ROUND_THEME_ID == 40
#define SF_NAME "凯风快晴"
#define SF_EFFECT_NAME "喷发速度"
#define SF_EFFECT_TITLE "喷发速度"
#else
#ifdef WHOLE_OTA
#define SF_NAME (BASIC_ACTIVE?"默认主题":"星月夜")
#else
#define SF_NAME "星月夜"
#endif
#define SF_EFFECT_NAME "日轮满幅"
#define SF_EFFECT_TITLE "日轮满幅车速"
#endif
#if ROUND_THEME_ID == 1
#define SF_INSTALLED_NAME "星月夜"
#else
#define SF_INSTALLED_NAME SF_NAME
#endif
const char *star_theme_name(void){return SF_NAME;}
enum { SF_HOME=1,SF_CELLS,SF_BMS,SF_FD,SF_STATUS,SF_MENU,SF_IMU,SF_EFFECT };
enum sf_view { SF_ROOT,SF_DISPLAY,SF_DEVICES,SF_SYSTEM,SF_READING,SF_LIGHT,SF_SENSITIVITY,SF_RATE
#ifdef WHOLE_OTA
 ,SF_THEME,SF_SELECT,SF_CONFIRM
#endif
};
#ifdef WHOLE_OTA
static unsigned theme_action;
static const char *theme_error;
enum { ROOT_BACK=4 };
static int root_y(int i){return i==4?300:94+i*49;}
#else
enum { ROOT_BACK=3 };
static int root_y(int i){return i==3?299:109+65*i;}
#endif
static const unsigned sf_order[]={SF_HOME,SF_CELLS,SF_STATUS,SF_IMU,SF_MENU};
static const char *const sf_names[]={"设置菜单","显示设置","设备管理","系统信息","首页读数","屏幕亮度","自动亮度","动画速度"
#ifdef WHOLE_OTA
 ,"主题设置","选择主题","更新主题"
#endif
};
static const char *const sf_sensitivity_names[]={"最低","低","默认","高","最高"};
#if defined(DASHBOARD_DUAL_PLAYER) || defined(SF_SCENE_PREVIEW)
enum { SF_RATE_FIRST=2, SF_RATE_LAST=4, SF_RATE_ROW=4 };
static const char *const sf_rate_names[]={"1X","1.5X","2X"};
#endif
static struct {
 enum sf_view view;
 int focus,brightness,sensitivity,cal_choice;
#if defined(DASHBOARD_DUAL_PLAYER) || defined(SF_SCENE_PREVIEW)
 int rate;
#endif
 bool fault,cal,cal_wait,pwm_error;
 unsigned origin;
} sf={.focus=-1,.origin=SF_HOME};
static const pixel sf_lilac=RGB(0xc1bcff);
static int sf_limit(int v,int a,int b){return v<a?a:v>b?b:v;}
unsigned star_brightness(void){return sf.view==SF_LIGHT?sf.brightness:star_light();}
unsigned star_brightness_sensitivity(void){return sf.view==SF_SENSITIVITY?sf.sensitivity:star_light_sensitivity();}
static void star_pref_update(void){
 static unsigned last,last_sensitivity;
 unsigned v=star_light_state() | (vent_save_state()<<3) | (star_light()<<6) | (vent_speed()<<14);
 unsigned sensitivity=star_light_sensitivity_state() | (star_light_sensitivity()<<3);
#if defined(DASHBOARD_DUAL_PLAYER) || defined(SF_SCENE_PREVIEW)
 v|=(sky_save_state()<<23)|(animation_rate_state()<<26)|(animation_rate()<<28);
#endif
 if(last!=v||last_sensitivity!=sensitivity){last=v;last_sensitivity=sensitivity;pref_dirty=true;}
}
#if defined(DASHBOARD_DUAL_PLAYER) || defined(SF_SCENE_PREVIEW)
#ifdef DASHBOARD_THEME_HTTP
extern void theme_wifi_request(void);
#ifdef DASHBOARD_NATIVE
#define DISPLAY_SENS (native_id==1?6:native_id?4:3)
#else
enum { DISPLAY_SENS=6 };
#endif
#else
#ifdef WHOLE_OTA
#define DISPLAY_SENS (BASIC_ACTIVE?2:5)
#else
enum { DISPLAY_SENS=5 };
#endif
#endif
#else
#ifdef WHOLE_OTA
#define DISPLAY_SENS (BASIC_ACTIVE?2:3)
#else
enum { DISPLAY_SENS=3 };
#endif
#endif
#define DISPLAY_BACK (DISPLAY_SENS+1)
static int display_row(int i){
 return DISPLAY_BACK>=5?84+216*i/DISPLAY_BACK:105+184*i/DISPLAY_BACK;
}
static void sf_view_set(enum sf_view view,int index){
 sf.view=view;sf.focus=index;
 if(view==SF_LIGHT){sf.brightness=star_light();sf.pwm_error=false;}
 if(view==SF_SENSITIVITY)sf.sensitivity=star_light_sensitivity();
#if defined(DASHBOARD_DUAL_PLAYER) || defined(SF_SCENE_PREVIEW)
 if(view==SF_RATE)sf.rate=animation_rate();
#endif
}
static void sf_point(int x,int y,pixel col){
#if ROUND_THEME_ID==32 || defined(DASHBOARD_NATIVE)
 if(ROUND_ACTIVE_ID==32){
 river_leaf(x+7,y-1,.74f,.09f,INK);
 river_leaf(x+6,y-1,.62f,.09f,col);
 return;}
#endif
#if ROUND_THEME_ID==40 || defined(DASHBOARD_NATIVE)
 if(ROUND_ACTIVE_ID==40){
 for(int i=-5;i<=5;i++){
  int w=(i+5)*2/3;
  rect(x-w-1,y+i,2*w+3,1,INK);
  if(w)rect(x-w,y+i,2*w+1,1,i<0?WHITE:col);
 }
 return;}
#endif
 for(int i=-6;i<=6;i++){
  int w=9/(abs(i)+2);
  rect(x-w-1,y+i,2*w+3,1,INK);
  rect(x-w,y+i,2*w+1,1,col);
 }
 disc(x,y,1,WHITE);
}
static void sf_heading(const char *name,const char *parent,pixel color){
 if(parent)text(180,19,13,color,INK,parent);
 light(180,parent?43:39,22,name);
 stroke(130,60,230,60,3,INK);stroke(130,60,230,60,1,color);
 sf_point(180,60,color);
}
static void sf_item(int x,int y,const char *label,bool chosen){
 text(x,y,18,chosen?GOLD:WHITE,INK,label);
 if(chosen){
  stroke(x-25,y+15,x+25,y+15,4,INK);stroke(x-25,y+15,x+25,y+15,2,GOLD);
 }
}
static void sf_icon(int i,int x,int y,pixel color){
#ifdef WHOLE_OTA
 if(i==3){
  disc(x,y,13,color);disc(x,y,10,INK);
  disc(x-5,y-3,2,color);disc(x+2,y-5,2,color);disc(x+5,y+2,2,color);
  stroke(x-7,y+9,x+2,y,3,color);return;
 }
#endif
 if(i==0){
  roundbox(x,y,28,20,3,INK);roundbox(x,y,24,16,2,color);roundbox(x,y,20,12,1,INK);
  stroke(x,y+7,x,y+12,2,color);stroke(x-7,y+12,x+7,y+12,2,color);
  stroke(x-6,y+2,x+5,y-3,2,color);
 }else if(i==1){
  stroke(x,y-11,x,y+11,3,color);
  for(int k=-1;k<=1;k+=2){
   stroke(x,y+11*k,x+7,y+5*k,2,color);stroke(x+7,y+5*k,x-8,y-6*k,2,color);
  }
 }else{
  disc(x,y,13,INK);disc(x,y,11,color);disc(x,y,9,INK);light(x,y,16,"i");
 }
}
static int sf_editor_slots(bool effect){
 return effect?(VENT_MAX-VENT_MIN)/VENT_STEP:1+(STAR_LIGHT_MAX-STAR_LIGHT_MIN)/STAR_LIGHT_STEP;
}
static int sf_editor_index(bool effect,int value){
 if(effect)return (value-VENT_MIN)/VENT_STEP;
 return value==STAR_LIGHT_AUTO?0:1+(value-STAR_LIGHT_MIN)/STAR_LIGHT_STEP;
}
static int sf_editor_value(bool effect,int index){
 if(effect)return VENT_MIN+index*VENT_STEP;
 return index==0?STAR_LIGHT_AUTO:STAR_LIGHT_MIN+(index-1)*STAR_LIGHT_STEP;
}
static void sf_value_editor(bool effect){
 int v=effect?vent_draft:sf.brightness,slots=sf_editor_slots(effect),index=sf_editor_index(effect,v);
 bool automatic=!effect&&v==STAR_LIGHT_AUTO;
#ifdef DASHBOARD_NATIVE
 if(effect&&ROUND_ACTIVE_ID==32)river_leaf(284,176,.6f,-.28f,JADE);
 if(effect&&ROUND_ACTIVE_ID==40)glow(270,169,9+v/8,RGB(0xff7012),25);
 if(effect&&ROUND_ACTIVE_ID==1)star_sun(272,175,.63f*v/VENT_MAX,0);
#elif ROUND_THEME_ID==1
 if(effect)star_sun(272,175,.63f*v/VENT_MAX,0);
#elif ROUND_THEME_ID==32
 if(effect)river_leaf(284,176,.6f,-.28f,JADE);
#else
 if(effect)glow(270,169,9+v/8,RGB(0xff7012),25);
#endif
 if(automatic)light(180,145,34,"自动");
 else{number(180,127,v,v>=100?50:65,76);light(180,181,21,effect?"km/h":"%");}
 for(int t=0;t<=slots;t++){
  int x=82+196*t/slots,h=t%2?4:8;
  rect(x-1,229-h,3,2*h+1,INK);rect(x,230-h,1,2*h-1,t<=index?GOLD:WHITE);
 }
 sf_point(82+196*index/slots,229,GOLD);
 light(51,228,30,"-");light(309,228,30,"+");
 light(82,253,14,effect?"30":"自动");light(278,253,14,effect?"140":"100");
 if(!effect&&sf.pwm_error)gold(180,262,16,"调节失败");
 else if(!automatic)gold(180,262,16,effect?"每格 5 km/h":"每格 5 %");
 text(136,302,18,MINT,INK,"保存");light(224,302,18,"取消");
}
static const char *sf_save(unsigned state){
 return state==PREF_RAM?"仅本次有效":state==PREF_PENDING?"保存中":NULL;
}
static void sf_sensitivity_editor(void){
 light(180,143,30,sf_sensitivity_names[sf.sensitivity]);
 for(int i=0;i<=STAR_LIGHT_SENS_MAX;i++){
  int x=82+196*i/STAR_LIGHT_SENS_MAX;
  if(i==sf.sensitivity)sf_point(x,207,GOLD);
  else disc(x,207,3,WHITE);
 }
 light(51,207,30,"-");light(309,207,30,"+");
 light(82,236,14,"最低");light(278,236,14,"最高");
 gold(180,263,16,"仅自动有效");
 text(136,302,18,MINT,INK,"保存");light(224,302,18,"取消");
}
#if defined(DASHBOARD_DUAL_PLAYER) || defined(SF_SCENE_PREVIEW)
static void sf_rate_editor(void){
 for(int rate=SF_RATE_FIRST;rate<=SF_RATE_LAST;rate++){
  int i=rate-SF_RATE_FIRST;
  sf_item(110+70*i,146,sf_rate_names[i],rate==sf.rate);
 }
 gold(180,227,16,"动画越快，背景流畅度越低");
 text(136,302,18,MINT,INK,"保存");light(224,302,18,"取消");
}
#endif
// Compact rows leave no vertical room for a second line of save status.
static void display_value(int y,const char *value,unsigned state){
 const char *note=sf_save(state);
 if(note&&DISPLAY_BACK>=5){
  text(216,y,16,MINT,INK,value);
  gold(285,y,12,note);
 }else{
  text(250,y,17,MINT,INK,value);
  if(note)gold(246,y+20,14,note);
 }
}
static void sf_settings(void){
 int f=sf.focus;
 char b[48];
 if(sf.view==SF_ROOT){
  sf_heading(sf_names[0],NULL,GOLD);
  for(int i=0;i<ROOT_BACK;i++){
   int y=root_y(i);pixel col=f==i?GOLD:WHITE;
   if(f==i)sf_point(58,y,GOLD);
   int item=i+1;
#ifdef WHOLE_OTA
   if(i==3)item=SF_THEME;
#endif
   sf_icon(i,82,y,col);sf_item(160,y,sf_names[item],f==i);
   stroke(266,y-6,272,y,3,col);stroke(272,y,266,y+6,3,col);
  }
  if(f<0)gold(180,299,16,"短按选择");else sf_item(180,299,"退出选择",f==ROOT_BACK);
  return;
 }
#ifdef WHOLE_OTA
 if(sf.view==SF_THEME||sf.view==SF_SELECT){
  bool select=sf.view==SF_SELECT;
  sf_heading(sf_names[sf.view],select?"主题设置":"设置菜单",MINT);
  gold(180,94,16,select?"选择后重启生效":SF_NAME);
  for(int i=0;i<2;i++){
   int y=144+i*66;
   if(select&&i==!BASIC_ACTIVE)check(88,y,1);
   if(f==i)sf_point(109,y,GOLD);
   sf_item(180,y,select?(i?(theme_installed()?SF_INSTALLED_NAME:"未安装"):"默认主题"):
                        (i?"更新主题":"选择主题"),f==i);
  }
  sf_item(180,280,"返回",f==2);return;
 }
 if(sf.view==SF_CONFIRM){
  bool wifi=theme_action==THEME_WIFI;
  sf_heading(wifi?"更新主题":"切换主题","主题设置",MINT);
  gold(180,102,19,wifi?"请先停车":theme_action?SF_INSTALLED_NAME:"默认主题");
  light(180,144,17,wifi?"临时断开控制器和保护板":"是否立即重启？");
  light(180,175,16,theme_error?theme_error:wifi?"重启并开启 WiFi":"重启后生效");
  sf_item(180,224,"取消",f==0);
  sf_item(180,280,wifi?"开启 WiFi":"立即重启",f==1);
  return;
 }
#endif
 bool third=sf.view>=SF_READING;
 sf_heading(sf_names[sf.view],third?"显示设置":"设置菜单",third?sf_lilac:MINT);
 if(sf.view==SF_LIGHT){sf_value_editor(false);return;}
 if(sf.view==SF_SENSITIVITY){sf_sensitivity_editor();return;}
#if defined(DASHBOARD_DUAL_PLAYER) || defined(SF_SCENE_PREVIEW)
 if(sf.view==SF_RATE){sf_rate_editor();return;}
#endif
 if(sf.view==SF_SYSTEM){
  gold(180,98,24,SF_NAME);
  const char *keys[]={"主控","屏幕","姿态传感器","主题存储"};
  const char *vals[]={"BK7258","360 x 360","SC7A20","8 MiB U2"};
#ifdef DASHBOARD_DUAL_PLAYER
  vals[3]="16 MiB U2";
#endif
  for(int i=0;i<4;i++){gold(111,147+36*i,17,keys[i]);light(243,147+36*i,18,vals[i]);}
  light(180,310,17,"返回");return;
 }
 if(sf.view==SF_DISPLAY){
  const char *keys[]={"首页读数","屏幕亮度",SF_EFFECT_NAME};
  unsigned save[]={display_save_state(),star_light_state(),vent_save_state()};
  for(int i=0;i<3;i++){
#ifdef BASIC_ACTIVE
   if(BASIC_ACTIVE&&i==2)break;
#endif
   int y=display_row(i);
   if(f==i)sf_point(60,y,GOLD);
   sf_item(120,y,keys[i],f==i);
   if(!i)strcpy(b,display_soc()?"剩余电量":"电池电压");
   else if(i==1){
    unsigned value=star_light();
    if(value==STAR_LIGHT_AUTO)strcpy(b,"自动");
    else snprintf(b,sizeof b,"%u %%",value);
   }
   else snprintf(b,sizeof b,"%u km/h",vent_speed());
   display_value(y,b,save[i]);
  }
#if defined(DASHBOARD_DUAL_PLAYER) || defined(SF_SCENE_PREVIEW)
#ifdef WHOLE_OTA
  if(!BASIC_ACTIVE)
#elif defined(DASHBOARD_NATIVE)
  if(native_id==1)
#endif
  {
  int y=display_row(3);
  if(f==3)sf_point(60,y,GOLD);
  sf_item(120,y,"天空笔触",f==3);
  display_value(y,sky_enabled()?"开启":"关闭",sky_save_state());
  y=display_row(SF_RATE_ROW);
  if(f==SF_RATE_ROW)sf_point(60,y,GOLD);
  sf_item(120,y,sf_names[SF_RATE],f==SF_RATE_ROW);
  display_value(y,sf_rate_names[animation_rate()-SF_RATE_FIRST],animation_rate_state());
  }
#endif
#ifdef DASHBOARD_THEME_HTTP
  sf_item(180,display_row(DISPLAY_SENS-1),"WiFi",f==DISPLAY_SENS-1);
#endif
  int y=display_row(DISPLAY_SENS);
  if(f==DISPLAY_SENS)sf_point(60,y,GOLD);
  sf_item(120,y,sf_names[SF_SENSITIVITY],f==DISPLAY_SENS);
  display_value(y,sf_sensitivity_names[star_light_sensitivity()],star_light_sensitivity_state());
  sf_item(180,display_row(DISPLAY_BACK),"返回",f==DISPLAY_BACK);return;
 }
 bool reading=sf.view==SF_READING;
 light(180,93,16,reading?"选择仪表左侧读数":"选择连接设备");
 for(int i=0;i<2;i++){
  int y=144+i*66;
  if(reading){
   if(i==(int)display_soc())check(65,y,1);
   if(i&&pack.count)snprintf(b,sizeof b,"%u %%",pack.soc);
   else if(!i&&(pack.count||motor.voltage_valid)){
    decimal(b,pack.count?(pack.pack_mv+50)/100:motor.decivolts);strcat(b," V");
   }else strcpy(b,"--");
   sf_item(132,y,i?"剩余电量":"电池电压",f==i);
   text(251,y,18,MINT,INK,b);
  }else{
   draw_signal(66,y,i?SIG_FD:SIG_ANT,false);
   sf_item(132,y,i?"控制器":"保护板",f==i);
   text(245,y,17,status[i]==1?MINT:GOLD,INK,!links[i].data.has_binding?"未绑定":
        status[i]==1?"已连接":status[i]==2?"重连中":"离线");
  }
 }
 sf_item(180,280,"返回",f==2);
}
static void sf_status(void){
 char b[44];
 sf_heading(sf.fault?"故障详情":"车辆状态",sf.fault?"车辆状态":NULL,sf.fault?MINT:GOLD);
 if(sf.fault){
  if(motor.motion_valid&&motor.faults)snprintf(b,sizeof b,"FD 0x%04X",motor.faults);
  else strcpy(b,motor.motion_valid?"无故障":"无故障数据");
  text(180,105,22,motor.motion_valid&&!motor.faults?MINT:GOLD,INK,b);
  for(int i=0;i<2;i++){
   gold(102,165+43*i,17,i?"控制器":"保护板");
   light(247,165+43*i,18,status[i]==1?"已连接":status[i]==2?"重连中":"未连接");
  }
  gold(102,251,17,"电机温度");
  if(motor.motor_valid)snprintf(b,sizeof b,"%d °C",motor.motor_c);else strcpy(b,"-- °C");
  light(247,251,18,b);light(180,311,17,"返回");return;
 }
 int v=motor.motor_c;
 for(int i=0;i<=40;i++){
  float a=(196+i*3.7f)*.017453293f;int r=i%5?108:102;
  int x=180+r*cosf(a),y=191+r*sinf(a),u=180+115*cosf(a),w=191+115*sinf(a);
  stroke(x,y,u,w,4,INK);
  stroke(x,y,u,w,2,motor.motor_valid&&i*3<v?GOLD:WHITE);
 }
 light(180,124,17,"电机温度");
 if(!motor.motor_valid)light(165,170,32,"--");
 else if(v<0||v>999){snprintf(b,sizeof b,"%d",v);light(162,170,35,b);}
 else number(167,171,v,v>=100?40:50,60);
 light(245,161,20,"°C");
 for(int i=0;i<2;i++){
  int x=i?255:105,t=i?board:motor.controller_valid?motor.controller_c:255;
  gold(x,221,16,i?"主板":"控制器");
  if(t==255)strcpy(b,"-- °C");else snprintf(b,sizeof b,"%d °C",t);
  light(x,246,22,b);
 }
 if(motor.motion_valid&&motor.faults)snprintf(b,sizeof b,"故障 FD 0x%04X",motor.faults);
 else strcpy(b,motor.motion_valid?"无故障":"无数据");
 text(180,280,18,motor.motion_valid&&!motor.faults?MINT:GOLD,INK,b);
 light(180,309,15,"短按查看故障");
}
enum { SF_ROW_Y=96, SF_ROW_H=42, SF_PAGE_Y=267, SF_BACK_Y=309 };
static void sf_peer_list(int fd){
 connection_t *u=&links[fd];
 bms_ble_snapshot_t *s=&u->data;
 int n=visible_peers(u),pages=(s->count+SF_ROWS-1)/SF_ROWS;
 char b[32];
 sf_heading(fd?"选择控制器":"选择保护板",fd?"控制器连接":"保护板连接",sf_lilac);
 for(int i=0;i<n;i++){
  const bms_ble_peer_t *peer=&s->results[u->offset+i];
  int y=SF_ROW_Y+i*SF_ROW_H;
  bool selected=i==u->index;
  if(selected){
   sf_point(51,y,GOLD);
   stroke(70,y+14,136,y+14,4,INK);stroke(70,y+14,136,y+14,2,GOLD);
  }
  peer_text(b,peer,false);
  int width=0;
  for(const char *p=b;*p;){
   const kf_glyph_t *g=lookup(16,nextchar(&p));if(g)width+=g->adv;
  }
  text(103,y,width>79?84*16/width:17,selected?GOLD:WHITE,INK,b);
  snprintf(b,sizeof b,"%02X:%02X",peer->address[1],peer->address[0]);
  text(187,y,15,selected?GOLD:WHITE,INK,b);
  if(peer->rssi<0)snprintf(b,sizeof b,"%d dBm",peer->rssi);
  else strcpy(b,"-- dBm");
  text(268,y,15,MINT,INK,b);
 }
 if(pages>1){
  snprintf(b,sizeof b,"%d / %d",u->offset/SF_ROWS+1,pages);
  light(180,SF_PAGE_Y,16,b);
  for(int dir=-1;dir<=1;dir+=2){
   int next=u->offset+dir*SF_ROWS;
   if(next<0||next>=s->count)continue;
   int x=180+dir*79;
   text(x+8,SF_PAGE_Y,16,MINT,INK,dir<0?"上页":"下页");
   int ax=x-18,ay=SF_PAGE_Y+dir*6;
   stroke(ax,ay,ax,ay-12*dir,2,MINT);
   for(int side=-1;side<=1;side+=2)stroke(ax,ay,ax+side*5,ay-5*dir,2,MINT);
  }
 }
 sf_item(180,SF_BACK_Y,"返回",u->index==n);
}
void star_list_page(unsigned screen,int direction){
 if(screen!=SF_BMS&&screen!=SF_FD)return;
 int fd=screen==SF_FD;
 connection_t *u=&links[fd];
 if(u->view!=LIST||!visible_peers(u))return;
 int next=u->offset+direction*SF_ROWS;
 if(next<0||next>=u->data.count)return;
 u->offset=next;u->index=0;u->focus=true;redraw_link(fd);
}
static void sf_link(int fd){
 connection_t *u=&links[fd];bms_ble_snapshot_t *s=&u->data;
 if(u->view==LIST&&visible_peers(u)){sf_peer_list(fd);return;}
 const char *parent=sf.origin==SF_MENU?"设备管理":sf.origin==SF_CELLS?"电芯详情":"主仪表";
 sf_heading(fd?"控制器连接":"保护板连接",parent,sf_lilac);
 if(u->view!=MAIN){link_page(fd);return;}
 char b[48];
 draw_signal(95,97,fd?SIG_FD:SIG_ANT,false);
 if(s->has_binding)peer_text(b,&s->bound,false);else strcpy(b,"未绑定");
 light(201,97,strlen(b)>8?16:23,b);
 if(s->job==BMS_JOB_UNAVAILABLE)strcpy(b,"蓝牙不可用");
 else if(s->storage_error)strcpy(b,"存储异常");
 else if(s->state==BMS_LINK_WAITING)snprintf(b,sizeof b,"等待重连，%u 秒",s->seconds);
 else strcpy(b,s->state==BMS_LINK_FAILED?"连接失败":status[fd]==1?"已连接":status[fd]==2?"重连中":"离线");
 text(180,134,17,status[fd]==1?MINT:GOLD,INK,b);
 if(fd){
  const fd_sample_t *m=&s->motor;
  if(status[fd]==1&&m->motion_valid)snprintf(b,sizeof b,"%d km/h",(int)fminf(999,dashboard_kmh_from_rpm(m->rpm)+.5f));
  else strcpy(b,"-- km/h");
  light(85,165,16,b);
  if(status[fd]==1&&m->voltage_valid){decimal(b,m->decivolts);strcat(b," V");}else strcpy(b,"-- V");
  light(187,165,16,b);
  light(269,165,16,status[fd]==1&&m->motion_valid&&m->gear<4?((const char *[]){"P","1","2","3"})[m->gear]:"--");
 }else if(s->has_binding){
  snprintf(b,sizeof b,"地址尾号  %02X:%02X",s->bound.address[1],s->bound.address[0]);light(180,165,16,b);
 }
 const int n=choices(u)-1;
 sf_item(180,207,fd?"搜索控制器":"搜索保护板",u->index==0);
 if(s->has_binding)sf_item(180,252,"取消绑定",u->index==1);
 if(s->state==BMS_LINK_FAILED)sf_item(180,207+45*(n-1),"重新连接",u->index==n-1);
 sf_item(180,n==3?333:297,"返回",u->index==n);
}
#ifdef ROUND_PROJECT
// Project functions are compiled in this translation unit, on both LVGL host and AP.
#include "project_theme.inc"
#endif
static void star_draw(int n){
#ifdef ROUND_PROJECT
 if(n!=SF_HOME)project_underlay(n);
#endif
 bool primary=true;
 switch(n){
 case SF_HOME:
#ifdef ROUND_PROJECT
  if(project_home())break;
#endif
  home();break;
 case SF_CELLS:sf_heading("电芯详情",NULL,GOLD);cells();break;
 case SF_BMS:case SF_FD:sf_link(n==SF_FD);primary=false;break;
 case SF_STATUS:sf_status();primary=!sf.fault;break;
 case SF_MENU:sf_settings();primary=sf.view==SF_ROOT;break;
 case SF_EFFECT:sf_heading(SF_EFFECT_TITLE,"显示设置",sf_lilac);sf_value_editor(true);primary=false;break;
 case SF_IMU:
  if(!sf.cal){sf_heading("驻车状态",NULL,GOLD);attitude();imu_frames++;break;}
  primary=false;
  sf_heading("姿态校准","驻车状态",MINT);
  sf_point(180,93,GOLD);light(180,128,21,"以当前姿态为零点？");
  gold(180,164,16,imu_note?imu_note:sf.cal_wait?"等待稳定":"请保持车辆静止");
  sf_item(180,222,"取消",!sf.cal_choice);sf_item(180,282,"确认归零",sf.cal_choice);break;
 }
 if(primary)for(int i=0;i<5;i++){
  int x=148+16*i;
  if(n==(int)sf_order[i])sf_point(x,337,GOLD);
  else{disc(x,337,3,INK);disc(x,337,2,WHITE);}
 }
}
static void sf_reset(void){
 sf_view_set(SF_ROOT,-1);sf.fault=false;sf.cal=false;sf.cal_wait=false;
 sf.origin=SF_HOME;vent_draft=-1;detail=-1;
}
void star_direct(unsigned screen){
 sf_reset();
 if(screen==SF_EFFECT)vent_draft=vent_speed();
}
void star_enter(unsigned screen){
 if(screen==SF_BMS||screen==SF_FD){
  connection_t *u=&links[screen-SF_BMS];
  bms_bluetooth_page_enter(screen==SF_FD);
  u->focus=true;u->index=0;
 }
 refresh(screen);
}
static bool sf_near(int x,int y,int cx,int cy,int w,int h){
 return abs(y-cy)<=h&&abs(x-cx)<=w;
}
static unsigned sf_edit_input(bool fx,int step,int x,int y){
 int *draft=fx?&vent_draft:&sf.brightness;
 int slots=sf_editor_slots(fx);
 bool cancel=false;
 if(x>=0){
  if(abs(y-229)<=24){
   if(x<79||x>281)step=x<79?-1:1;
   else{
    *draft=sf_editor_value(fx,sf_limit(((x-82)*slots+98)/196,0,slots));
    return fx?SF_EFFECT:SF_MENU;
   }
  }else if(abs(y-302)<=22&&x>=92&&x<=269)cancel=x>=180;
  else return 0;
 }
 if(step){
  *draft=sf_editor_value(fx,sf_limit(sf_editor_index(fx,*draft)+step,0,slots));
  return fx?SF_EFFECT:SF_MENU;
 }
 if(!cancel){
  if(fx)vent_choose(*draft);
  else if(star_backlight(*draft))star_light_choose(*draft);
  else{sf.pwm_error=true;return SF_MENU;}
 }
 vent_draft=-1;sf_view_set(SF_DISPLAY,fx?2:1);
 return SF_MENU;
}
static unsigned sf_sensitivity_input(int step,int x,int y){
 if(x>=0&&abs(y-207)<=24){
  if(x<79||x>281)step=x<79?-1:1;
  else{
   sf.sensitivity=sf_limit(((x-82)*STAR_LIGHT_SENS_MAX+98)/196,0,STAR_LIGHT_SENS_MAX);
   return SF_MENU;
  }
 }
 if(step){
  sf.sensitivity=sf_limit(sf.sensitivity+step,0,STAR_LIGHT_SENS_MAX);
  return SF_MENU;
 }
 if(x>=0&&(abs(y-302)>22||x<92||x>269))return 0;
 if(x<180)star_light_sensitivity_choose(sf.sensitivity);
 sf_view_set(SF_DISPLAY,DISPLAY_SENS);
 return SF_MENU;
}
#if defined(DASHBOARD_DUAL_PLAYER) || defined(SF_SCENE_PREVIEW)
static unsigned sf_rate_input(int step,int x,int y){
 if(step){
  sf.rate=sf_limit(sf.rate+step,SF_RATE_FIRST,SF_RATE_LAST);
  return SF_MENU;
 }
 if(x>=75&&x<285&&abs(y-146)<=24){
  sf.rate=SF_RATE_FIRST+(x-75)/70;
  return SF_MENU;
 }
 if(x>=0&&(abs(y-302)>22||x<92||x>269))return 0;
 if(x<180&&sf.rate!=(int)animation_rate()){
  animation_rate_choose(sf.rate);
  dirty=true;
 }
 sf_view_set(SF_DISPLAY,SF_RATE_ROW);
 return SF_MENU;
}
#endif
static unsigned sf_menu_input(int step,int x,int y,bool moving){
 (void)moving;
 const enum sf_view v=sf.view;
 if(v==SF_LIGHT)return sf_edit_input(false,step,x,y);
 if(v==SF_SENSITIVITY)return sf_sensitivity_input(step,x,y);
#if defined(DASHBOARD_DUAL_PLAYER) || defined(SF_SCENE_PREVIEW)
 if(v==SF_RATE)return sf_rate_input(step,x,y);
#endif
 if(v==SF_SYSTEM){if(step)return 0;sf_view_set(SF_ROOT,2);return SF_MENU;}
#ifdef WHOLE_OTA
 if(v==SF_CONFIRM){
  if(step){sf.focus^=1;return SF_MENU;}
  if(x>=0){
   if(sf_near(x,y,180,224,125,23))sf.focus=0;
   else if(sf_near(x,y,180,280,125,23))sf.focus=1;
   else return 0;
  }
  if(!sf.focus){
   if(theme_action==THEME_WIFI)sf_view_set(SF_THEME,1);
   else sf_view_set(SF_SELECT,theme_action);
  }else if(moving)theme_error="请先停车并确认车速";
  else if(!theme_restart(theme_action))theme_error="保存失败";
  return SF_MENU;
 }
#endif
 const int count=v==SF_DISPLAY?DISPLAY_BACK+1:v==SF_ROOT?ROOT_BACK+1:3;
 if(step){
  sf.focus=(sf.focus+count+step)%count;
  return SF_MENU;
 }
 if(x>=0){
  int choice=-1;
  for(int i=0;i<count;i++){
   int cy=v==SF_ROOT?root_y(i):v==SF_DISPLAY?display_row(i):i==2?280:144+66*i;
   int height=v==SF_DISPLAY?(count>=6?15:21):23;
   if(sf_near(x,y,180,cy,145,height))choice=i;
  }
  if(choice<0)return 0;
  if(v==SF_ROOT&&sf.focus<0&&choice==ROOT_BACK){sf.focus=0;return SF_MENU;}
  sf.focus=choice;
 }
 int f=sf.focus;
 if(v==SF_ROOT){
  if(f<0)sf.focus=0;
  else if(f==ROOT_BACK)sf.focus=-1;
#ifdef WHOLE_OTA
  else if(f==3)sf_view_set(SF_THEME,0);
  else sf_view_set((enum sf_view)(SF_DISPLAY+f),0);
 }else if(v==SF_THEME||v==SF_SELECT){
  if(f==2){
   if(v==SF_THEME)sf_view_set(SF_ROOT,3);
   else sf_view_set(SF_THEME,0);
  }else if(v==SF_THEME&&!f)sf_view_set(SF_SELECT,!BASIC_ACTIVE);
  else if(v==SF_THEME||((!f||theme_installed())&&f!=!BASIC_ACTIVE)){
   theme_action=v==SF_THEME?THEME_WIFI:(unsigned)f;
   theme_error=NULL;sf_view_set(SF_CONFIRM,0);
  }
#else
  else sf_view_set((enum sf_view)(SF_DISPLAY+f),0);
#endif
 }else if(v==SF_DISPLAY){
  if(!f)sf_view_set(SF_READING,display_soc());
  if(f==1)sf_view_set(SF_LIGHT,0);
#ifdef DASHBOARD_THEME_HTTP
  if(f==DISPLAY_SENS-1){theme_wifi_request();return SF_MENU;}
#endif
  if(f==2&&DISPLAY_SENS>2){vent_draft=vent_speed();return SF_EFFECT;}
#if defined(DASHBOARD_DUAL_PLAYER) || defined(SF_SCENE_PREVIEW)
  if(DISPLAY_SENS>=5){
   if(f==3){sky_choose(!sky_enabled());dirty=true;}
   if(f==SF_RATE_ROW)sf_view_set(SF_RATE,0);
  }
#endif
  if(f==DISPLAY_SENS)sf_view_set(SF_SENSITIVITY,0);
  if(f==DISPLAY_BACK)sf_view_set(SF_ROOT,0);
 }else if(v==SF_READING){
  if(f<2){display_choose(f==1);dirty=true;}
  sf_view_set(SF_DISPLAY,0);
 }else if(v==SF_DEVICES){
  if(f==2)sf_view_set(SF_ROOT,1);
  else{sf.origin=SF_MENU;return SF_BMS+f;}
 }
 return SF_MENU;
}
static unsigned sf_link_input(int fd,int step,int x,int y){
 connection_t *u=&links[fd];
 int count=choices(u),i=u->index;
 if(!count)return 0;
 if(step){
  if(u->view==LIST&&count>1&&i<count-1){
   if(step>0&&i==count-2&&u->offset+SF_ROWS<u->data.count){
    star_list_page(SF_BMS+fd,1);return 0;
   }
   if(step<0&&!i&&u->offset){
    u->offset-=SF_ROWS;u->index=SF_ROWS-1;redraw_link(fd);return 0;
   }
  }
  u->focus=true;u->index=(i+step+count)%count;redraw_link(fd);return 0;
 }
 if(x>=0){
  i=-1;
  switch(u->view){
  case MAIN:
   for(int j=0;j<count-1;j++)if(sf_near(x,y,180,207+j*45,98,21))i=j;
   if(sf_near(x,y,180,count==4?333:297,64,count==4?14:21))i=count-1;
   break;
  case LIST:
   if(count==1){if(abs(y-278)<=21)i=0;break;}
   for(int j=0;j<count-1;j++)if(sf_near(x,y,180,SF_ROW_Y+SF_ROW_H*j,141,20))i=j;
   if(sf_near(x,y,180,SF_BACK_Y,61,21))i=count-1;
   for(int dir=-1;dir<=1;dir+=2)if(sf_near(x,y,180+dir*79,SF_PAGE_Y,35,20)){
    star_list_page(SF_BMS+fd,dir);return 0;
   }
   break;
  case ERROR_VIEW:if(abs(y-249)<=22)i=0;break;
  default:
   if(sf_near(x,y,118,255,56,21))i=0;
   if(sf_near(x,y,242,255,56,21))i=1;
  }
 }
 if(i<0||i>=count)return 0;
 if(u->view==MAIN&&i==count-1)return sf.origin;
 if(u->view==LIST&&i<count-1)u->selected_row=i;
 bool resume=u->view==BIND&&!i;
 activate(fd,i);
 if(resume&&u->selected_row<visible_peers(u))u->index=u->selected_row;
 u->focus=true;redraw_link(fd);
 return 0;
}
/* One dispatcher for both LVGL taps and encoder events. Zero consumes
 * the event locally, nonzero identifies the screen to enter or redraw. */
unsigned star_event(unsigned active,int step,bool hold,int x,int y,bool moving){
 if(hold){sf_reset();return SF_HOME;}
 if(step)step=step>0?1:-1;
 if(step&&!sf.fault&&!sf.cal&&sf.view==SF_ROOT&&sf.focus<0){
  for(int i=0;i<5;i++)if(active==sf_order[i]){
   sf_reset();return sf_order[(i+step+5)%5];
  }
 }
 switch(active){
 case SF_HOME:
  sf.origin=SF_HOME;
  if(x>=0&&abs(y-link_row66())<26){
   if(abs(x-link_col66(true))<28)return SF_FD;
   if(abs(x-link_col66(false))<28)return SF_BMS;
  }
  sf_view_set(SF_ROOT,0);return SF_MENU;
 case SF_CELLS:
  if(!pack.count&&(x<0||sf_near(x,y,180,260,76,24))){sf.origin=SF_CELLS;return SF_BMS;}
  return 0;
 case SF_STATUS:
  if(step)return 0;
  sf.fault=!sf.fault;return SF_STATUS;
 case SF_IMU:
  if(!sf.cal){
   sf.cal=true;sf.cal_choice=0;sf.cal_wait=false;
  }else if(step)sf.cal_choice^=1;
  else{
   if(x>=0){
    if(sf_near(x,y,180,222,90,23))sf.cal_choice=0;
    else if(sf_near(x,y,180,282,90,23))sf.cal_choice=1;
    else return 0;
   }
   if(sf.cal_choice){
    zero_notice=false;fc_imu_update(moving,true);
    if(!zero_notice){sf.cal_wait=true;sf.cal_choice=0;return SF_IMU;}
   }
   sf.cal=false;
  }
  return SF_IMU;
 case SF_MENU:return sf_menu_input(step,x,y,moving);
 case SF_EFFECT:return sf_edit_input(true,step,x,y);
 case SF_BMS:case SF_FD:return sf_link_input(active==SF_FD,step,x,y);
 default:return 0;
 }
}
