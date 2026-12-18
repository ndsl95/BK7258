/* The four art directions change the strokes, never the signal or touch mapping. */
static bool pilot_signals(void){
 return ROUND_ACTIVE_ID==47||ROUND_ACTIVE_ID==72||ROUND_ACTIVE_ID==79||ROUND_ACTIVE_ID==85;
}
static void pilot_arrow(int x,int y,int dir){
 int id=ROUND_ACTIVE_ID;
 pixel edge=id==79?RGB(0x163c39):id==85?RGB(0x542132):RGB(0x021424);
 pixel lit=id==47?RGB(0x8aff52):id==72?RGB(0x59ffac):id==79?RGB(0x42eaad):RGB(0x8effd6);
 /* Mirror individual raster columns, even on a two-pixel stroke. */
 for(int pass=1;pass>=0;pass--){
  for(int row=-9;row<=9;row++)for(int j=-11;j<=11;j++){
   int h=abs(row);
   bool on;
   if(id==47)on=(j>=0&&j<=(h?10-3*((h+2)/3):10))||(h<=2&&j>=-6&&j<0)||(h<=2&&j<=-9);
   else if(id==72)on=(j+h>=6&&j+h<=10)||(j+h>=-2&&j+h<=2);
   else if(id==79)on=(j>=0&&j<=10-h)||(j<0&&h<=1)||
                      ((j+7)*(j+7)+(h-2)*(h-2)<=6&&j<=-5);
   else on=(j>=-2&&j+h<=10&&j+h>=7)||(h<=1&&j<=7)||(abs(j+7)+h<=3);
   if(!on)continue;
   int u=x+dir*j;
   if(pass)disc(u,y+row,1,edge);else putpixel(u,y+row,lit);
  }
 }
 if(id==79)disc(x-dir*5,y,1,WHITE);
 if(id==85)disc(x-dir*7,y,1,GOLD);
}
static void pilot_beam(int x,int y){
 int id=ROUND_ACTIVE_ID;
 bool high=beam==HYPERX_BEAM_HIGH;
 pixel edge=id==85?RGB(0x4f1c26):INK;
 pixel light_color=high?RGB(0x478aff):id==79?RGB(0x48e6b1):RGB(0x83fff9);
 int n=id==72?4:3;
 for(int pass=1;pass>=0;pass--){
  int w=pass?4:2;
  pixel c=pass?edge:light_color;
  for(int i=0;i<n;i++){
   int v=y-6+12*i/(n-1);
   int u=x-12+(id==72?i:0);
   if(id==47){
    rect(u-pass,v+(high?0:2)-pass,4+2*pass,2+2*pass,c);
    rect(u+4-pass,v-pass,4+2*pass,2+2*pass,c);
   }else stroke(u,v+(high?0:3),x-4,v,w,c);
  }
  stroke(x,y-8,x,y+8,w,c);
  if(id==72){
   stroke(x,y-8,x+8,y-4,w,c);stroke(x+8,y-4,x+10,y+1,w,c);
   stroke(x+10,y+1,x+5,y+7,w,c);stroke(x+5,y+7,x,y+8,w,c);
  }else if(id==47){
   for(int j=-8;j<=8;j++){
    int b=abs(j)>=7?4:abs(j)>=4?7:10;
    rect(x+b-1-pass,y+j-pass,3+2*pass,1+2*pass,c);
   }
   stroke(x,y-8,x+4,y-8,w,c);stroke(x,y+8,x+4,y+8,w,c);
  }else{
   for(int j=-8;j<=8;j++){
    int d=id==79?10-abs(j)*abs(j)/7:(int)sqrtf(64-j*j);
    disc(x+d,y+j,pass?2:1,c);
   }
   if(id==85)stroke(x+4,y-3,x+4,y+3,w,pass?edge:GOLD);
  }
 }
}
static void signal_badge(int x,int y,int mode){
 int id=ROUND_ACTIVE_ID;
 pixel bg=mode==1?JADE:RED;
 for(int p=1;p>=0;p--){
  int r=7+2*p;
  pixel c=p?WHITE:bg;
  if(id==47)rect(x-r,y-r,r*2+1,r*2+1,c);
  else if(id==72)for(int j=-r;j<=r;j++){
   int w=r-(abs(j)>r-4?abs(j)-r+4:0);
   rect(x-w,y+j,w*2+1,1,c);
  }else disc(x,y,r,c);
 }
 if(mode==1){stroke(x-5,y,x-2,y+3,2,WHITE);stroke(x-2,y+3,x+4,y-4,2,WHITE);}
 else if(mode==2)disc(x,y,3,WHITE);
 else {stroke(x-3,y-3,x+3,y+3,2,WHITE);stroke(x-3,y+3,x+3,y-3,2,WHITE);}
}
static void pilot_device(int x,int y,int fd){
 int id=ROUND_ACTIVE_ID;
 pixel ink=id==79?RGB(0x782343):id==85?RGB(0x552538):RGB(0x051524);
 pixel trim=id==47?RGB(0x72efff):id==72?RGB(0xff4838):id==79?RGB(0xff9dbc):RGB(0xffd883);
 if(fd){
  if(id==47){
   for(int j=-1;j<=1;j+=2)for(int k=-8;k<=8;k+=8){
    rect(x+k-1,y+j*13-2,3,5,WHITE);rect(x+j*13-2,y+k-1,5,3,trim);
   }
   rect(x-12,y-12,25,25,ink);rect(x-10,y-10,21,21,trim);rect(x-8,y-8,17,17,ink);
  }else if(id==79){
   for(int j=0;j<5;j++){
    float a=TAU66*j/5-1.57f;
    int u=x+8*cosf(a),v=y+8*sinf(a);
    disc(u,v,8,ink);disc(u,v,6,trim);disc(u,v,3,WHITE);
   }
   disc(x,y,10,ink);
  }else{
   for(int p=2;p>=0;p--)for(int j=-12-p;j<=12+p;j++){
    int w=id==85?15-abs(j)+p:13+p-abs(j)/2;
    rect(x-w,y+j,w*2+1,1,p==1?trim:ink);
   }
   if(id==72)for(int k=0;k<3;k++)stroke(x-17+k*4,y-10,x-21+k*4,y-2,2,trim);
  }
  /* Lightning bolt inside the controller. */
  for(int j=0;j<9;j++){
   rect(x+1-j*3/4,y-8+j,5,1,id==47?GOLD:WHITE);
   rect(x+1-j*3/4,y+j,5,1,id==47?GOLD:WHITE);
  }
  rect(x-5,y-1,11,3,id==47?GOLD:WHITE);
 }else{
  /* Battery silhouette and Bluetooth rune share the BMS hit target. */
  int r=id==47?0:id==72?2:id==79?9:5;
  roundbox(x,y,32,25,r,ink);roundbox(x,y,29,22,r,id==72?WHITE:trim);
  roundbox(x,y,25,18,r>2?r-2:r,ink);
  rect(x+15,y-4,3,8,ink);rect(x+15,y-3,2,6,trim);
  pixel c=id==47?RGB(0x73faff):id==72?RGB(0x68cfff):WHITE;
  stroke(x-1,y-7,x-1,y+7,2,c);
  for(int s=-1;s<=1;s+=2){
   stroke(x-1,y+7*s,x+4,y+3*s,2,c);
   stroke(x+4,y+3*s,x-6,y-4*s,2,c);
  }
  if(id==79){disc(x-11,y-8,3,trim);disc(x-11,y-8,1,WHITE);}
  if(id==85)disc(x-10,y,1,GOLD);
 }
 signal_badge(x+16,y+9,status[fd]);
}

/* Each AP contains only its own eight RGB565 + 0..32 opacity masks.
 * Right arrows mirror the same artwork, including the antialiased edges. */
enum { SIG_TURN, SIG_LOW, SIG_HIGH, SIG_FD, SIG_ANT, SIG_OFF, SIG_ON, SIG_RETRY };
enum { SIGNAL_BYTES=4+3*(23*21+2*25*23+33*33+33*27+3*19*19) };
#if defined(KF_HOST) && !defined(DASHBOARD_NATIVE)
static const uint8_t *r_signals;
#elif ROUND_THEME_ID==47 || ROUND_THEME_ID==72 || ROUND_THEME_ID==79 || ROUND_THEME_ID==85
static const uint8_t *const r_signals=0;
#elif !defined(DASHBOARD_NATIVE)
_Static_assert(sizeof r_signals==SIGNAL_BYTES,"Round signal asset size");
#endif
static void draw_signal(int x,int y,int index,bool mirror){
 static const uint8_t size[][2]={{23,21},{25,23},{25,23},{33,33},{33,27},{19,19},{19,19},{19,19}};
 const uint8_t *p=r_signals+4;
 for(int k=0;k<index;k++)p+=3*size[k][0]*size[k][1];
 int w=size[index][0]/2,h=size[index][1]/2;
 for(int j=-h;j<=h;j++)for(int i=-w;i<=w;i++,p+=3){
  int u=x+(mirror?-i:i),v=y+j;
  if(!p[2]||(unsigned)u>=360||(unsigned)v>=360)continue;
  pixel *to=dst+v*360+u;
#ifdef DASHBOARD_DUAL_PLAYER
  *to=hud_mix(*to,(pixel)(p[0]|(p[1]<<8)),p[2]);
#else
  *to=mix(*to,(pixel)(p[0]|(p[1]<<8)),p[2]);
#endif
 }
}
static void signal_arrow(int x,int y,int dir){
 if(pilot_signals())pilot_arrow(x,y,dir);
 else draw_signal(x,y,SIG_TURN,dir>0);
}
static void signal_beam(int x,int y){
 if(pilot_signals())pilot_beam(x,y);
 else draw_signal(x,y,beam==HYPERX_BEAM_HIGH?SIG_HIGH:SIG_LOW,false);
}
static void signal_device(int x,int y,int fd){
 if(pilot_signals()){pilot_device(x,y,fd);return;}
 draw_signal(x,y,fd?SIG_FD:SIG_ANT,false);
 draw_signal(x+16,y+9,status[fd]==1?SIG_ON:status[fd]==2?SIG_RETRY:SIG_OFF,false);
}
