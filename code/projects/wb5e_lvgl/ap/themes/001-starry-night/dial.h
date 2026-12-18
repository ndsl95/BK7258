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
#ifdef DASHBOARD_DUAL_PLAYER
// Rasterize opaque gold ticks once using the original stroke primitives.
// Group pixel positions by the first step at which they become visible.
static uint32_t *dial_pos;
static unsigned dial_ends[81];
static void bake_ticks(void){
 pixel *scratch=psram_malloc(360*360*sizeof(pixel));
 uint32_t *pos=psram_malloc(5000*sizeof(uint32_t));
 if(!scratch||!pos){if(scratch)psram_free(scratch);if(pos)psram_free(pos);return;}
 memset(scratch,0,360*360*sizeof(pixel));
 pixel *saved=dst;dst=scratch;
 unsigned count=0;
 for(int k=0;k<=80;k++){
  int x=r_points[2*k],y=r_points[2*k+1];
  int u=k?r_points[2*k-2]:x,v=k?r_points[2*k-1]:y;
  if(k)stroke(u,v,x,y,3,1);
  int len=k%10==0?13:k%5==0?8:4;
  stroke(x,y,x+(180-x)*len/161,y+(180-y)*len/161,2,1);
  for(int j=y-18;j<=y+18;j++)for(int i=x-18;i<=x+18;i++){
   if((unsigned)i>=360||(unsigned)j>=360)continue;
   unsigned p=j*360+i;
   if(scratch[p]!=1)continue;
   if(count>=5000)goto fail;
   pos[count++]=p;scratch[p]=2;
  }
  dial_ends[k]=count;
 }
 for(unsigned i=0;i<360*360;i++)if(scratch[i]==1)goto fail;
 dial_pos=pos;pos=NULL;
fail:
 dst=saved;psram_free(scratch);if(pos)psram_free(pos);
}
#endif
#if defined(THEME_BENCH) && defined(DASHBOARD_DUAL_PLAYER)
static inline void split_fg(unsigned);
#endif
static void star_gauge(float progress){
 const pixel gold=RGB(0xffd34a);
 int n=(int)(progress*80);
#ifdef DASHBOARD_DUAL_PLAYER
 if(panel&&dial_pos){
  pixel c=hud(gold);
  if(progress>0)for(unsigned j=0;j<dial_ends[n];j++)dst[dial_pos[j]]=c;
 }else
#endif
 for(int k=0;k<=n&&progress>0;k++){
  int x=r_points[2*k],y=r_points[2*k+1];
  if(k)stroke(r_points[2*k-2],r_points[2*k-1],x,y,3,gold);
  int len=k%10==0?13:k%5==0?8:4;
  stroke(x,y,x+(180-x)*len/161,y+(180-y)*len/161,2,gold);
 }
#if defined(THEME_BENCH) && defined(DASHBOARD_DUAL_PLAYER)
 split_fg(14);
#endif
 float a=(151+238*progress)*.017453293f,dx=cosf(a),dy=sinf(a);
 for(int i=-6;i<=20;i++){
  int w=(20-i)/6;
  for(int j=-w-1;j<=w+1;j++){
   int x=180+lroundf((161-i)*dx-j*dy),y=180+lroundf((161-i)*dy+j*dx);
   putpixel(x,y,abs(j)>w||i==-6?WHITE:RGB(0xfb4127));
  }
 }
}
