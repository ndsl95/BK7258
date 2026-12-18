#include "motion.h"
#include "../../graphics/rgb565.h"
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>

#define TAU66 6.283185307f
static float wrap66(float t){return t-floorf(t);}
static void dab(pixel *dst,int x,int y,pixel color,float opacity){
 if((unsigned)x>=360||(unsigned)y>=360||opacity<=0)return;
 pixel *p=&dst[360*y+x];
 *p=mix(*p,color,lroundf(32*clamp01(opacity)));
}
static void sky_brush(pixel *dst,float x,float y,float w,pixel color,float opacity){
 int x0=(int)(x-w),y0=(int)(y-w),x1=(int)(x+w+1),y1=(int)(y+w+1);
 float inner=w*w-w+.25f,outer=inner+2*w;
 for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
  float d=(j-y)*(j-y)+(i-x)*(i-x);
  if(d<outer)dab(dst,i,j,color,opacity*(d<inner?1:(outer-d)/(2*w)));
 }
}
#include "generated/flow.inc"
/* A travelling brush leaves a broken, tapered band along each curve.
 * Shift by one brush spacing per cycle, not a whole trip across the sky. */
static void sky_streams(pixel *dst,float f,float t){
 if(f<=0)return;
 for(unsigned k=0;k<sizeof sky_paths/sizeof *sky_paths;k++){
  const struct sky_path *path=sky_paths+k;
  const struct sky_knot *p=sky_knots+path->start;
  int end=2*(path->count-1);
  for(int lane=0;lane<(path->ground?4:6);lane++){
   int seed=(k*47+lane*31)%101;
   float offset=path->ground?(lane-1.5f)*1.45f:(lane-2.5f)*1.86f;
   int len=12+seed%16;
   int tone=(path->tone+(int[]){-1,1,-1,0,1,0}[lane]+8)%8;
   float origin=path->stride*wrap66(t+seed*.01f);
   for(float start=origin-path->stride;start<end;start+=path->stride){
    for(int j=0;j<len;j++){
     float s=start+j;
     if(s<0||s>=end)continue;
     int i=(int)s/2;
     float w=s*.5f-i;
     float fade=p[i].fade+w*(p[i+1].fade-p[i].fade);
     if(fade<1)continue;
     float u=(float)j/len,shape=4*u*(1-u);
     float across=(offset+.9f*(u-.5f)+((seed+j/3)%3)*.16f)/32;
     float x=.125f*(p[i].x+w*(p[i+1].x-p[i].x))+across*p[i].nx;
     float y=.125f*(p[i].y+w*(p[i+1].y-p[i].y))+across*p[i].ny;
     float a=f*(path->ground?.55f:1.f)*(fade/32)*shape*((seed+j/3)%5?.60f:.34f);
     sky_brush(dst,x,y,.51f+shape*(.42f+.18f*(seed%4)),sky_blues[tone],a);
     if(lane==3&&j%6!=0)
      sky_brush(dst,x+p[i].nx*.048f,y+p[i].ny*.048f,.68f,sky_blues[4],a*.78f);
    }
   }
  }
 }
}
/* A smooth periodic wave. Squaring the envelope gives a narrow crest
 * with a long falloff, without a discontinuity at the phase boundary. */
static inline int painted_wave(int position,int span){
 int d=abs((position&255)-128);
 if(d>=span)return 0;
 int u=256-256*d*d/(span*span);
 return u*u>>8;
}
static void night_light(pixel *dst,const pixel *paper,int shift,float f){
 const pixel light[]={RGB(0x73cef5),RGB(0x72ada8),RGB(0xffcc80)};
 for(unsigned i=0;i<sizeof light_strips/sizeof *light_strips;i++){
  const struct light_strip *s=light_strips+i;
  int x=s->x,k=s->kind;
  for(int y=s->top;y<s->bottom;y++){
   int pos=360*y+x;
   pixel src=paper[pos];
   int g=(src>>5)&63,b=src&31;
   if(g<4 || (k==0 && b<7) || (k==1 && (g>21 || b>13)))continue;
   int edge=y-s->top;
   if(edge>s->bottom-1-y)edge=s->bottom-1-y;
   if(edge>4)edge=4;
   int wave=k==0?painted_wave(3*x+2*(y-s->top)-shift,65):
            k==1?painted_wave(x-2*y-shift,76):painted_wave(2*(x-181)+y-311-shift,72);
   int grain=k==0?g+b:k==1?2*g:g;
   if(grain>32)grain=32;
   int w=lroundf(f*wave*edge*grain*(k==0?13:k==1?11:16)/32768.f);
   if(w)dst[pos]=mix(dst[pos],light[k],w);
  }
 }
 for(unsigned i=0;i<sizeof panes/sizeof *panes;i++){
  const struct window_pane *p=panes+i;
  int pulse=painted_wave(p->delay-shift,86);
  for(int j=-p->ry;j<=p->ry;j++)for(int h=-p->rx;h<=p->rx;h++){
   int pos=360*(p->y+j)+p->x+h;
   pixel src=paper[pos];
   int r=src>>11,g=(src>>5)&63,b=src&31;
   if(r<6 || g<12 || r<=b)continue;
   int fall=64-48*h*h/(p->rx*p->rx)-48*j*j/(p->ry*p->ry);
   if(fall<=0)continue;
   int w=lroundf(f*fall*(5*256+23*pulse)/16384.f);
   dst[pos]=mix(dst[pos],RGB(0xffe694),w);
  }
 }
}
/* A moving penumbra runs along the roof planes. Only their illumination
 * changes. The outline, window lights and steeple stay put. */
static void village_light(pixel *dst,const pixel *paper,float f,float t){
 if(f<=0)return;
 int shift=lroundf(256*t);
 night_light(dst,paper,shift,f);
 for(unsigned k=0;k<sizeof roofs/sizeof *roofs;k++){
  const struct roof_plane *r=roofs+k;
  int h=r->bottom-r->top;
  for(int y=r->top;y<r->bottom;y++){
   int dy=y-r->top;
   int left=(r->x0*(h-dy)+r->x2*dy)/h;
   int right=(r->x1*(h-dy)+r->x3*dy)/h;
   for(int x=left;x<=right;x++){
    pixel *p=&dst[y*360+x];
    int u=(4*x+2*y+3*dy-shift+256)&255;
    // Two lobes meet at zero, including across the phase wrap.
    int shade=104-abs(u-128),edge=abs(u-128)-104;
    // Keep ink strokes dark, including those within the roof mask.
    int light=(*p>>5)&63;
    if(light<6)continue;
    int weight=lroundf(f*r->light);
    if(shade>0)*p=mix(*p,RGB(0x031234),shade*weight/124);
    else if(edge>0)*p=mix(*p,RGB(0xaad5ee),edge*weight/78);
   }
  }
 }
}
/* Move the actual paint on the two sides of the speed readout. Read
 * exclusively from paper, never the previous frame. Two staggered
 * samples crossfade so that the texture keeps travelling through wrap.
 * Radii leave the scale, cypress and km/h label outside the footprint. */
static inline pixel paint_sample(const pixel *paper,float x,float y){
 int i=(int)x,j=(int)y;
 const pixel *p=paper+j*360+i;
 int u=(int)((x-i)*32+.5f),v=(int)((y-j)*32+.5f);
 return mix(mix(p[0],p[1],u),mix(p[360],p[361],u),v);
}
/* Read from the pristine RGB565 painting. The static dial markings
 * have zero displacement. Interpolate in fixed point between knots. */
static void painted_wind(pixel *dst,const pixel *paper,float amount,float t){
 if(amount<=0)return;
 int ca=lroundf(256*amount*cosf(TAU66*t)),sa=lroundf(256*amount*sinf(TAU66*t));
 int16_t rows[2][91][2];
 for(int j=0;j<=66;j++){
  for(int i=0;i<=90;i++){
   const struct wind_knot *k=&wind_grid[j*91+i];
   rows[j&1][i][0]=(ca*k->ax+sa*k->bx)/256;
   rows[j&1][i][1]=(ca*k->ay+sa*k->by)/256;
  }
  if(!j)continue;
  for(int h=0;h<4;h++){
   int y=4*(j-1)+h,dx=0,dy=0;
   for(int i=1;i<=90;i++){
    const int16_t *a=rows[(j-1)&1][i],*b=rows[j&1][i];
    int ex=(4-h)*a[0]+h*b[0],ey=(4-h)*a[1]+h*b[1];
    if(dx||dy||ex||ey)for(int r=0;r<4;r++){
     int x=4*(i-1)+r;
     int sx=(x<<5)+((dx*(4-r)+ex*r+8)>>4);
     int sy=(y<<5)+((dy*(4-r)+ey*r+8)>>4);
     if((unsigned)sx>=359*32u||(unsigned)sy>=359*32u)continue;
     const pixel *p=paper+(sy>>5)*360+(sx>>5);
     dst[y*360+x]=mix(mix(p[0],p[1],sx&31),mix(p[360],p[361],sx&31),sy&31);
    }
    dx=ex;dy=ey;
   }
  }
 }
}
static void drift_paint(pixel *dst,const pixel *paper,int cx,int cy,int rx,int ry,float turn,float f,float phase01){
 float t=wrap66(phase01),u=wrap66(t+.5f);
 int weight=lroundf(16*(1+cosf(TAU66*t)));
 for(int y=-ry;y<=ry;y++){
  float ny=(float)y/ry;
  for(int x=-rx;x<=rx;x++){
   float nx=(float)x/rx,r2=nx*nx+ny*ny;
   if(r2>=1)continue;
   float edge=clamp01((1-r2)*2.1f);
   float k=turn*f*edge*edge*(3-2*edge);
   float dx=-ny*k,dy=nx*k;
   int X=cx+x,Y=cy+y;
   pixel a=paint_sample(paper,X-dx*(t-.5f),Y-dy*(t-.5f));
   pixel b=paint_sample(paper,X-dx*(u-.5f),Y-dy*(u-.5f));
   pixel *out=dst+360*Y+X;
   *out=mix(*out,mix(a,b,weight),lroundf(32*edge));
  }
 }
}
static void sky_star(pixel *dst,int x,int y,float size,float f,float pulse){
 float r=1.25f+size*f*(1+.055f*pulse),h=1.76f*r;
 int bound=(int)h+1;
 for(int j=-bound;j<=bound;j++)for(int i=-bound;i<=bound;i++){
  float d2=i*i+j*j;
  if(d2>=h*h)continue;
  float d=sqrtf(d2)/r;
#ifdef STARRY_DETAIL_BAKE
  float core=clamp01((.48f-d)*5.f);
  pixel col=mix(RGB(0xffb62c),RGB(0xffdf69),lroundf(32*clamp01((.92f-d)*4.f)));
  col=mix(col,RGB(0xfffee2),lroundf(32*core));
  float glow=.78f*(1-d/1.76f);
  dab(dst,x+i,y+j,col,f*(glow+core*(1-glow))*(.94f+.06f*pulse));
#else
  pixel col=d<.37f?RGB(0xfffee2):d<.8f?RGB(0xffdf69):RGB(0xffb62c);
  dab(dst,x+i,y+j,col,f*(d<.37f?1.f:.78f*(1-d/1.76f)));
#endif
 }
 for(int k=0;k<28;k++){
  float a=k*2.39996f+.09f*pulse,cs=cosf(a),sn=sinf(a),rr=r*(.4f+(k%8)*.113f);
  for(int j=-2;j<=2;j++){
   float u=j*rr*.117f;
   sky_brush(dst,x+rr*cs-u*sn,y+rr*sn+u*cs,.58f,
             k%3?RGB(0xffef98):RGB(0xffffe8),f*(.56f-.1f*abs(j)));
  }
 }
 for(int k=-bound;k<=bound;k++){
  #ifdef STARRY_DETAIL_BAKE
float a=f*(.92f+.08f*pulse)*clamp01(1-(float)abs(k)/h);
#else
float a=f*(1-(float)abs(k)/bound);
#endif
  dab(dst,x+k,y,RGB(0xffffdc),a*.9f);dab(dst,x,y+k,WHITE,a);
 }
}
static void star_sky(pixel *dst,float f,float t){
 if(f<=0)return;
 float a=t*TAU66;

 sky_star(dst,108,119,9.2f,f,sinf(a));
 sky_star(dst, 95, 75,6.4f,f,cosf(a));
 sky_star(dst,136, 52,4.6f,f,-sinf(a));
 sky_star(dst, 87,151,3.7f,f,-cosf(a));
}
void starry_sun(pixel *dst,int x,int y,float f,float t,float scale){
 const pixel ochre=RGB(0xef9713),lemon=RGB(0xffd537),cream=RGB(0xfff6ac);
 const float th=t*6.2831853f;
 int radius=lroundf(scale*(10+25*f)),halo=lroundf(scale*(16+32*f));
 if(scale==1.f)halo=radius+6+lroundf(7*f);
 /* Concentric wash with individual tapered impasto strokes above it. */
 for(int j=-halo;j<=halo;j++)for(int i=-halo;i<=halo;i++){
  int d2=i*i+j*j;
  if(d2>halo*halo)continue;
  int d=(int)sqrtf(d2);
  pixel *p=&dst[(y+j)*360+x+i];
  if(d<=radius){
   int u=32*d/radius;
   *p=u<21?mix(cream,lemon,u):mix(lemon,ochre,(u-21)*2);
  }else *p=mix(*p,cream,25*(halo-d)/(halo-radius));
 }
 /* Precomputed directions let adjacent dabs follow the curvature of each orbit. */
 static const pixel pigment[]={RGB(0xffeca0),RGB(0xffc62f),RGB(0xf09c1b),RGB(0xffffcf),
                               RGB(0xffdb43),RGB(0xfffaae),RGB(0xffdc73),RGB(0xafe0cf)};
 unsigned seed=98411;
 float turn=.34f*f+.12f*sinf(th)*f;
 for(int k=0;k<240;k++){
  seed=1664525u*seed+1013904223u;
  float q=(seed&1023)/1024.f;
  float r=k<155?radius*sqrtf(q):radius+(halo-radius)*q;
  float angle=((seed>>10)&1023)*.006135923f+(k<155?turn:-turn);
  float cs=cosf(angle),sn=sinf(angle);
  pixel color=pigment[(seed>>24)%(k<155?7:8)];
  int half=1+(int)(r*(.075f+((seed>>20)&15)*.008f));
  int opacity=k<155?21:26-(int)(17*q);
  for(int j=-half;j<=half;j++){
   float dist=r-.5f*j*j/(r+1)+.12f*j;
#ifdef STARRY_DETAIL_BAKE
   float u=x+dist*cs-j*sn,v=y+dist*sn+j*cs;
   float alpha=opacity*(2*half-abs(j))/(64.f*half);
   sky_brush(dst,u,v,.70f,color,alpha);
   if(abs(j)<half/2)sky_brush(dst,u,v+1,.65f,color,alpha*.5f);
#else
   int i=x+lroundf(dist*cs-j*sn),v=y+lroundf(dist*sn+j*cs);
   int alpha=opacity*(2*half-abs(j))/(2*half);
   pixel *p=&dst[v*360+i];
   *p=mix(*p,color,alpha);
   if(abs(j)<half/2)p[360]=mix(p[360],color,alpha/2);
#endif
  }
 }
}

void starry_background(pixel *dst,const pixel *paper,float amount,float phase,int moon_x,int moon_y){
 // The dual player calls this path only for the parked startup image.
#ifndef DASHBOARD_DUAL_PLAYER
 if(amount>0){
  painted_wind(dst,paper,amount,phase);
  sky_streams(dst,amount,phase);
  drift_paint(dst,paper,120,192,31,34,-10,amount,phase);
  drift_paint(dst,paper,274,169,43,38,14,amount,phase+.27f);
  village_light(dst,paper,amount,phase);
 }
#endif
#ifndef STARRY_CLEAN_PLATE
 starry_sun(dst,moon_x,moon_y,amount,phase,.75f);
 star_sky(dst,amount,phase);
#endif
}
