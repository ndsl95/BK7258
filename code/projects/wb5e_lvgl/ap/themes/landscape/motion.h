/* Motion is painted on fresh paper, before labels. Each build has one scene.
 * All positions refer to the original hand-adjusted 360 px compositions. */
#if ROUND_THEME_ID==32 || defined(DASHBOARD_NATIVE)
static void river_leaf(int x,int y,float size,float a,pixel ink){
 float dx=cosf(a)*size,dy=sinf(a)*size;
 for(int j=0;j<=20;j++){
  float u=j*.05f,curve=u*(15*u-10);
  int cx=lroundf(x-j*dx-curve*dy),cy=lroundf(y-j*dy+curve*dx);
  int w=lroundf(2.7f*size*4*u*(1-u));
  disc(cx,cy,w,ink);
  if(w>1&&j<17)dab(cx,cy,RGB(0xf6dfad),.55f);
 }
}
static void river_scale(void){
 int lit=speed>0?LV_CLAMP(1,(speed*24+80)/160,24):0;
 for(int i=0;i<24;i++){
  int x=r_points[2*i],y=r_points[2*i+1];
  pixel ink=i<lit?mix(RGB(0x003b25),RGB(0x00a67e),i*32/23):RGB(0xb6a994);
  if(i)stroke(r_points[2*i-2],r_points[2*i-1],x,y,1,ink);
  bool tip=i+1==lit;
  river_leaf(x,y,tip?1.15f:.94f,.38f-.76f*i/23,tip?RGB(0xcf3118):ink);
 }
}
static void river_flow(float f,float t){
 float a=TAU66*t;
 // Wisps of mist in two valleys. The tree line and the sky behind the speed stay still.
 for(int k=0;k<8;k++){
  int x=(k<4?56:267)+16*(k%4)+lroundf(14*sinf(a+.73f*k));
  int y=(k<4?90:104)+k%4*4;
  for(int j=-7;j<=7;j++)for(int i=-24;i<=24;i++){
   float d=1-i*i/576.f-j*j/49.f;
   if(d>0)dab(x+i,y+j,RGB(0xfff6df),f*d*.49f);
  }
 }
 // The reed tips bend with the breeze. Their roots, the roofs and boat are fixed.
 for(int y=256;y<299;y++){
  int bend=lroundf(f*(299-y)*.11f*sinf(a+.075f*(y-256)));
  int x0=119+(y-256)*3/5;
  for(int x=x0;x<191;x++){
   int i=y*360+x;
   dst[i]=mix(paper[i],paper[i-bend],(int)fminf(32,(x-x0)*3));
  }
 }
 // Broken ink and cream reflections advect across the open water.
 for(int k=0;k<57;k++){
  unsigned seed=randomish(123+k);
  int y=196+seed%60;
  float u=wrap66(t*(1+k%2)+((seed>>9)%101)*.01f);
  int x=84+(int)(103*u),len=5+(seed>>18)%18;
  if(y<218&&x<101)continue;
  float strength=f*(.22f+.23f*(k%3))*4*u*(1-u);
  for(int j=0;j<len;j++){
   float w=(float)j/len;
   dab(x+j,y,k%3?RGB(0xfffce5):RGB(0x675239),strength*4*w*(1-w));
  }
 }
 for(int k=0;k<4;k++){
  float u=wrap66(t+k*.25f);
  int r=7+u*32;
  for(int j=-r;j<=r;j++){
   float z=(float)j/r;
   int y=263+u*10+(1-z*z)*(3+u*3);
   dab(239+j,y,RGB(0x735c41),f*(1-u)*.84f);
   dab(239+j,y+1,RGB(0xfffae4),f*(1-u));
  }
 }
}
#endif
#if ROUND_THEME_ID==40 || defined(DASHBOARD_NATIVE)
static void fuji_flow(float f,float t){
 // Wind across the printed cloud bands. Taper displacement near the summit,
 // the circular frame and the diagonal snow line.
 for(int y=19;y<211;y++){
  int end=y<104?337:245-(y-104)*13/10;
  int wind=lroundf(8*f*sinf(TAU66*t+y*.019f));
  for(int x=15;x<end;x++){
   int r2=(x-180)*(x-180)+(y-180)*(y-180);
   if(r2>=166*166)continue;
   int w=(166*166-r2)/100;
   if(w>32)w=32;
   if(w>(end-x)*2)w=(end-x)*2;
   int clearance=LV_MAX(99-y,218-x);
   if(clearance<1)continue;
   if(w>clearance*2)w=clearance*2;
   if(w>2*(211-y))w=2*(211-y);
   int i=y*360+x;
   dst[i]=mix(paper[i],paper[i-wind],w);
  }
 }
 // Moving bands of reflected fire on the foothills, without shifting the ridge.
 for(int y=279;y<344;y++){
  int start=63+(y-279),end=298-(y-279);
  for(int x=start;x<end;x++){
   int i=360*y+x;
   if(((paper[i]>>5)&63)<14)continue;
   float u=wrap66((x-y*2)*.009f-t);
   float weight=1-fabsf(u-.5f)*2;
   dst[i]=mix(paper[i],RGB(0xffb050),lroundf(11*f*weight*weight*clamp01((y-279)*.09f)*clamp01((344-y)*.09f)));
  }
 }
 volcano();
}
#endif
