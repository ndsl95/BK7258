#pragma once
#include "generated/rim.inc"
enum { RIM_POSES=16, RIM_N=sizeof(rim_field)/3 };
static pixel *rim_cache;
// Expand the PC-built field once. Each 24-bit sample contains four signed
// six-bit components in eighths of a pixel.
static void rim_init(pixel *cache,const pixel *art){
 if(!cache)return;
 for(int k=0;k<RIM_POSES;k++){
  float angle=6.283185307f*k/RIM_POSES;
  int ca=lroundf(256*cosf(angle)),sa=lroundf(256*sinf(angle));
  const uint8_t *v=rim_field;
  pixel *dst=cache+RIM_N*k;
  for(unsigned j=0;j<sizeof(rim_runs)/sizeof(*rim_runs);j++){
   unsigned pos=rim_runs[j]&131071u,end=pos+(rim_runs[j]>>17);
   for(;pos<end;pos++,v+=3){
    unsigned q=v[0]|v[1]<<8|v[2]<<16;
    int ax=(int)(q&63)-32,ay=(int)((q>>6)&63)-32;
    int bx=(int)((q>>12)&63)-32,by=(int)(q>>18)-32;
    int dx=(ca*ax+sa*bx+32)>>6,dy=(ca*ay+sa*by+32)>>6;
    int x=32*(int)(pos%360)+dx,y=32*(int)(pos/360)+dy;
    if((unsigned)x>=359*32u||(unsigned)y>=359*32u){*dst++=art[pos];continue;}
    const pixel *s=art+(x>>5)+360*(y>>5);
    *dst++=mix(mix(s[0],s[1],x&31),mix(s[360],s[361],x&31),y&31);
   }
  }
 }
 rim_cache=cache;
}
static void rim_draw(pixel *a,pixel *b,const pixel *art,float speed_fraction,float cycle){
 if(!rim_cache||speed_fraction<=0)return;
 unsigned t=(unsigned)(cycle*(RIM_POSES*32)+.5f);
 const pixel *left=rim_cache+((t>>5)%RIM_POSES)*RIM_N;
 const pixel *right=rim_cache+(((t>>5)+1)%RIM_POSES)*RIM_N;
 int w=t&31,amount=lroundf(speed_fraction*32);
 for(unsigned j=0;j<sizeof(rim_runs)/sizeof(*rim_runs);j++){
  unsigned pos=rim_runs[j]&131071u,end=pos+(rim_runs[j]>>17);
  for(;pos<end;pos++){
   pixel c=mix(*left++,*right++,w);
   if(amount<32)c=mix(art[pos],c,amount);
   pixel enc=wire(c);a[pos]=enc;
   if(b)b[pos]=enc;
  }
 }
}
