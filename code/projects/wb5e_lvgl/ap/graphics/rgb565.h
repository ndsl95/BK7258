#pragma once
#include <stdint.h>

#define RGB(v) ((((v)>>8)&0xf800)|(((v)>>5)&0x7e0)|(((v)>>3)&31))
enum { INK=RGB(0x061f38), WHITE=RGB(0xfffcf1), GOLD=RGB(0xffcf83),
       RED=RGB(0xad2816), MINT=RGB(0x79ffd3), JADE=RGB(0x006754) };
typedef uint16_t pixel;

/* RGB565, weight in [0,32]. */
static inline pixel mix(pixel a,pixel b,int w){
 uint32_t x=(a|(uint32_t)a<<16)&0x07e0f81f,y=(b|(uint32_t)b<<16)&0x07e0f81f;
 x=(((y-x)*w>>5)+x)&0x07e0f81f;
 return (pixel)(x|(x>>16));
}
static inline float clamp01(float v){return v<0?0:v>1?1:v;}
