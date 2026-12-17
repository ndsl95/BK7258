#include "motion.h"
/* Starry Night, theme 01. The splash runs before U2 is available.
 * Draw directly into RGB565. No animation frames or additional LCD buffers. */
static void star_ray(int x,int y,int r,pixel light){
 for(int j=-r;j<=r;j++){
  int alpha=31-27*abs(j)/r;
  pixel *p=&dst[y*360+x+j],*q=&dst[(y+j)*360+x];
  *p=mix(*p,light,alpha);*q=mix(*q,light,alpha);
 }
 disc(x,y,1,WHITE);
}
static void star_sun(int x,int y,float f,float t){
 starry_sun(dst,x,y,f,t,1.f);
}
static void star_boot(unsigned percent,uint32_t elapsed){
 float f=percent*.01f;
 star_sun(237,93,f,(elapsed%1800)/1800.f);
 for(int i=0;i<5;i++){
  int x=(int[]){66,107,145,182,278}[i],y=(int[]){64,118,30,42,154}[i];
  if(percent>=15*(i+1))star_ray(x,y,3+((elapsed/180+i)%4),GOLD);
 }
}
static void star_gauge(float progress){
 const pixel gold=RGB(0xffd34a);
 int n=(int)(progress*80);
 for(int k=0;k<=n&&progress>0;k++){
  int x=r_points[2*k],y=r_points[2*k+1];
  if(k)stroke(r_points[2*k-2],r_points[2*k-1],x,y,3,gold);
  int len=k%10==0?13:k%5==0?8:4;
  stroke(x,y,x+(180-x)*len/161,y+(180-y)*len/161,2,gold);
 }
 float a=(151+238*progress)*.017453293f,dx=cosf(a),dy=sinf(a);
 for(int i=-6;i<=20;i++){
  int w=(20-i)/6;
  for(int j=-w-1;j<=w+1;j++){
   int x=180+lroundf((161-i)*dx-j*dy),y=180+lroundf((161-i)*dy+j*dx);
   putpixel(x,y,abs(j)>w||i==-6?WHITE:RGB(0xfb4127));
  }
 }
}
