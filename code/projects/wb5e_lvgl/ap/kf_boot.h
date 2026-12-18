/* An asset-independent splash. Even the read error must work without U2. */
static void kf_boot_digit(int x,int y,unsigned digit){
 static const uint8_t mask[]={63,6,91,79,102,109,125,7,127,111};
 static const int8_t ends[][4]={{1,0,9,0},{10,1,10,9},{10,11,10,19},
   {1,20,9,20},{0,11,0,19},{0,1,0,9},{1,10,9,10}};
 for(int i=0;i<7;i++)if(mask[digit]&(1<<i)){
  const int8_t *p=ends[i];
  stroke(x+p[0],y+p[1],x+p[2],y+p[3],3,WHITE);
 }
}
#if defined(ROUND66) && (defined(KF_HOST) || ROUND_THEME_ID==1)
#include "themes/001-starry-night/dial.h"
#endif
static void kf_boot_draw(unsigned percent,uint32_t elapsed,bool error){
#ifdef ROUND66
 const pixel vermilion=RED;
 (void)elapsed;
 for(int y=0;y<360;y++)for(int x=0;x<360;x++)
  dst[y*360+x]=boot_colors[boot_pixels[y*2/3*240+x*2/3]];
#if ROUND_THEME_ID==1
#ifdef DASHBOARD_NATIVE
 if(native_id==1)
#endif
 star_boot(percent,elapsed);
#endif
#if ROUND_THEME_ID==32 || defined(DASHBOARD_NATIVE)
#ifdef DASHBOARD_NATIVE
 if(native_id==32&&(!native_art[NATIVE_LAYOUT+AG_VERSION*2]||native_art[NATIVE_LAYOUT+AG_MOTION*2]==1))
#endif
 {
 // Ink birds cross the open sky above the mist as the NOR reader advances.
 for(int j=0;j<5;j++){
  int x=84+percent*3/2-j*12,y=62+j*5;
  int wing=(elapsed/100+j)%6-3;
  stroke(x-5,y-2+wing,x,y,1,RGB(0x463826));
  stroke(x,y,x+5,y-3+wing,1,RGB(0x463826));
 }
 }
#endif
#if ROUND_THEME_ID==40 || defined(DASHBOARD_NATIVE)
#ifdef DASHBOARD_NATIVE
 if(native_id==40)
#endif
 {
 // Morning light grows over the skyline. No U2 access before verification.
 int cy=86-(int)percent/3;
 for(int j=-23;j<=23;j++){
  int w=(int)sqrtf(529-j*j);
  rect(138-w,cy+j,2*w+1,1,mix(GOLD,RGB(0xdf4023),(j+23)*28/46));
 }
 for(int j=0;j<4;j++){
  int x=93+percent/4+8*j;
  stroke(x,76+4*j,x+34,76+4*j,2,WHITE);
 }
 }
#endif
 for(int y=229;y<313;y++)for(int x=62;x<298;x++){
  pixel *p=dst+y*360+x;
  *p=mix(*p,INK,(42-abs(271-y))*(118-abs(180-x))/170);
 }
#else
 const pixel sky=RGB(0x071e33),dusk=RGB(0x104465),sun=RGB(0xffbc60);
 const pixel cloud=RGB(0x82b4c5),vermilion=RGB(0xe64a27);
 for(int y=0;y<360;y++){
  int d=y-180;
  int span=(int)sqrtf(180*180-d*d);
  int light=LV_MAX(0,32-abs(y-204)/4);
  rect(180-span,y,span*2,1,mix(sky,dusk,light));
 }
 /* The sun rises in step with verified bytes. Clouds keep drifting on retry. */
 int h=137-(int)percent*49/100;
 disc(200,h,36,sun);
 for(int y=-34;y<=34;y++){
  int half=(int)sqrtf(35*35-y*y);
  rect(200-half,h+y,2*half+1,1,mix(GOLD,vermilion,(y+35)*28/70));
 }
 int wind=lroundf(13*sinf(elapsed*.004f));
 for(int i=0;i<2;i++){
  int x=i?249+wind:104-wind,y=i?128:109;
  stroke(x-34,y,x+28,y,2,cloud);stroke(x-23,y-5,x+10,y-5,3,cloud);
  stroke(x-7,y-10,x+20,y-10,1,cloud);stroke(x+21,y+6,x+42,y+6,1,cloud);
 }
 /* Two faces of Fuji, with irregular snow ridges and reflection. */
 for(int y=0;y<=79;y++){
  int w=12+y*3/4+y*y/150,mid=177-y/4;
  rect(180-w,124+y,mid-180+w,1,RGB(0x932c28));
  rect(mid,124+y,180+w-mid,1,mix(vermilion,RED,y/3));
 }
 static const int8_t ridges[][2]={{-45,41},{-21,23},{-19,46},{-5,16},{11,30},{14,12},{39,36}};
 for(int i=0;i<7;i++){
  int x=167+4*i;
  for(int j=-3;j<=3;j++)stroke(x+j,125,180+ridges[i][0],124+ridges[i][1],1,i<2?RGB(0xd3d8ce):WHITE);
 }
 stroke(168,125,178,127,4,WHITE);stroke(178,127,192,125,4,WHITE);
 for(int i=0;i<4;i++){
  int dx=wind*(i%2?1:-1)/3,len=116-23*i;
  stroke(180-len+dx,205+5*i,180+len+dx,205+5*i,2,i?cloud:GOLD);
 }
#endif
 stroke(85,249,275,249,5,RGB(0x345369));
 if(error){
  stroke(85,249,275,249,3,vermilion);
  stroke(171,268,189,286,4,vermilion);stroke(171,286,189,268,4,vermilion);
  return;
 }
 int edge=85+190*percent/100;
 if(percent)stroke(85,249,edge,249,5,GOLD);
 disc(edge,249,4,WHITE);
 int x=percent==100?149:percent>=10?157:165;
 if(percent==100){kf_boot_digit(x,268,1);x+=16;}
 if(percent>=10){kf_boot_digit(x,268,percent/10%10);x+=16;}
 kf_boot_digit(x,268,percent%10);x+=19;
 stroke(x,285,x+11,271,2,GOLD);
 disc(x+1,272,2,GOLD);disc(x+10,284,2,GOLD);
}
