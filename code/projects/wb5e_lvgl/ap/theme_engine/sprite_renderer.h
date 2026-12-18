#pragma once
#include <stdint.h>
#include <math.h>
#include "layout.h"

#include "motion_filter.h"
typedef struct {int x,y,r,phase;} sprite_spec;
#define SPRITE(x,y,r,p) {x,y,r,p},
static const sprite_spec spec[]={
#include "../themes/001-starry-night/sprites.def"
};
#undef SPRITE
enum { SPRITE_COUNT=sizeof(spec)/sizeof(*spec) };
static const unsigned sky_offsets[]=SKY_OFFSETS;
_Static_assert(sizeof(sky_offsets)/sizeof(*sky_offsets)==SPRITE_COUNT,"sprite count");
static uint32_t sky_lut[SPRITE_COUNT][256];
static const uint8_t *sky_tex[SPRITE_COUNT];
static inline unsigned sky_lerp(unsigned a,unsigned b,unsigned w){
    return ((a*(8-w)+b*w+0x04040404u)>>3)&0x1f1f1f1fu;
}
static void sky_init(const uint8_t *blob){
    for(int j=0;j<SPRITE_COUNT;j++){
        memcpy(sky_lut[j],blob+sky_offsets[j],1024);
        sky_tex[j]=blob+sky_offsets[j]+1024;
    }
}
static inline uint16_t sky_blend(uint16_t base,unsigned p,unsigned strength){
    unsigned alpha=p>>24;
    if(alpha==0)return base;
    if(strength!=32){
        unsigned lo=(((p&0x001f001fu)*strength+0x00100010u)>>5)&0x001f001fu;
        unsigned hi=((((p>>8)&0x001f001fu)*strength+0x00100010u)>>5)&0x001f001fu;
        p=lo|(hi<<8);
        alpha=p>>24;
    }
    unsigned r=p&31,g=(p>>8)&31,b=(p>>16)&31;
    g=g*2+(g>>4);
    if(alpha<31){
        unsigned bg=wire(base),left=32-alpha-(alpha>>4);
        r+=((bg>>11)*left+16)>>5;
        g+=(((bg>>5)&63)*left+16)>>5;
        b+=((bg&31)*left+16)>>5;
    }
    return wire(((r>31?31:r)<<11)|((g>63?63:g)<<5)|(b>31?31:b));
}
// Caller supplies private scratch, since the preview and CPU2 may run concurrently.
typedef struct {
 uint8_t tex[87*87];
 uint16_t row[88];
} sprite_scratch;
#ifdef SPRITE_SPANS
#include "sprite_spans.inc"
// Decode the exact fixed point coordinates once per axis. No scale quantisation.
static inline void scaled_rows(uint16_t *a,int cx,int cy,int width,int first,int delta,
 int pitch,const uint8_t *img,const uint32_t *pal,unsigned strength,const uint16_t *spans,uint16_t *line){
 uint8_t ix[88],weight[88],lower[88];
 int n=0;
 for(int s=first;n<=2*width && s<((pitch-1)<<16);s+=delta,n++){
  ix[n]=s>>16;weight[n]=(s>>13)&7;
 }
 for(int i=0,u=0;i<pitch;i++){
  while(u<n&&ix[u]<i)u++;
  lower[i]=u;
 }
 for(int y=0;y<n;y++){
  unsigned limits=spans[ix[y]];
  int l=lower[limits&255],end=lower[limits>>8];
  if(l>=end)continue;
  const uint8_t *row=img+ix[y]*pitch;
  unsigned wy=weight[y];
  uint16_t *dest=a+(cy+y-width)*360+cx-width;
  memcpy(line+l,dest+l,2*(end-l));
  if(delta==65536){
   for(int x=l;x<end;x++)if(row[ix[x]])line[x]=sky_blend(line[x],pal[row[ix[x]]],strength);
  }else for(int x=l;x<end;x++){
   const uint8_t *u=row+ix[x];
   if(!(u[0]|u[1]|u[pitch]|u[pitch+1]))continue;
   unsigned wx=weight[x];
   unsigned top=sky_lerp(pal[u[0]],pal[u[1]],wx);
   unsigned bot=sky_lerp(pal[u[pitch]],pal[u[pitch+1]],wx);
   line[x]=sky_blend(line[x],sky_lerp(top,bot,wy),strength);
  }
  memcpy(dest+l,line+l,2*(end-l));
 }
}
#endif
static void sky_draw_range(uint16_t *a,uint16_t *b,float f,float phase,sprite_scratch *scratch,
                           unsigned begin,unsigned end,int worker){
    (void)worker;
    unsigned tick=(unsigned)(phase*144+.5f)+36;
    for(unsigned k=begin;k<end;k++){
        unsigned strength=k?(unsigned)(32*f+.5f):32;
#ifdef THEME_BENCH
        if(worker&&k>begin)split_bg(4+k);
#endif
        if(!strength)continue;
        int cx=spec[k].x,cy=spec[k].y,r=spec[k].r,pitch=2*r+1;
        unsigned j=(tick+spec[k].phase)%144;
        if(j>72)j=144-j;
        const uint8_t *img=sky_tex[k]+j*pitch*pitch;
        int buffered=scratch&&pitch<=87&&!b;
        if(buffered){
            memcpy(scratch->tex,img,pitch*pitch);
            img=scratch->tex;
        }
        const uint32_t *pal=sky_lut[k];
        float scale=k?.22f+.78f*f:(8.f+18.f*f)/26.f;
        int width=(int)(r*scale);
        int delta=(int)(65536.f/scale+.5f);
        int first=(r<<16)-delta*width;
        if(first<0){width--;first+=delta;}
#ifdef SPRITE_SPANS
        if(buffered&&(SCENE_FLAGS&1)){
            scaled_rows(a,cx,cy,width,first,delta,pitch,img,pal,strength,
                        span_rows+span_base[k]+j*(pitch-1),scratch->row);
            continue;
        }
#endif
        int edge_limit=(pitch-1)<<16;
        for(int y=-width,sy=first;y<=width;y++,sy+=delta){
            if(sy>=edge_limit)continue;
            const uint8_t *row=img+(sy>>16)*pitch;
            unsigned wy=(sy>>13)&7;
            int start=(cy+y)*360+cx-width;
            int at=buffered?0:start;
            uint16_t *line=buffered?scratch->row:a;
            if(buffered)memcpy(line,a+start,(width*2+1)*sizeof(*line));
            for(int x=-width,sx=first;x<=width;x++,sx+=delta,at++){
                if(sx>=edge_limit)continue;
                const uint8_t *u=row+(sx>>16);
                if(delta==65536){
                    if(*u){
                        uint16_t val=sky_blend(line[at],pal[*u],strength);
                        line[at]=val;if(b)b[at]=val;
                    }
                    continue;
                }
                if(!(u[0]|u[1]|u[pitch]|u[pitch+1]))continue;
                unsigned wx=(sx>>13)&7;
                unsigned v=sky_lerp(sky_lerp(pal[u[0]],pal[u[1]],wx),
                    sky_lerp(pal[u[pitch]],pal[u[pitch+1]],wx),wy);
                uint16_t val=sky_blend(line[at],v,strength);
                line[at]=val;
                if(b)b[at]=val;
            }
            if(buffered)memcpy(a+start,line,(width*2+1)*sizeof(*line));
        }
    }
}
static inline void sky_draw_buffered(uint16_t *a,uint16_t *b,float f,float phase,sprite_scratch *scratch){
    sky_draw_range(a,b,f,phase,scratch,0,SPRITE_COUNT,0);
}
static void sky_draw(uint16_t *a,uint16_t *b,float f,float phase){
    sky_draw_buffered(a,b,f,phase,NULL);
}
