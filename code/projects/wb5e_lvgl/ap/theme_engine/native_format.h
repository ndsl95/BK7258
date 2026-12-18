#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// All offsets are device constants. No file-supplied address is used.
enum {
    NATIVE_OWNER=0x100000, NATIVE_COMMIT=0x101000, NATIVE_DATA=0x102000,
    NATIVE_END=0xf00000, NATIVE_BASE=526848, NATIVE_BOOT=58112,
    NATIVE_SIGNALS=14092, NATIVE_POINTER=7748,
    NATIVE_FIXED=NATIVE_BASE+NATIVE_BOOT+NATIVE_SIGNALS+NATIVE_POINTER,
    NATIVE_FONT_OFFSET=3*512+360*360+456*456+240*240,
    NATIVE_FONT_SIZE=32+820*100/2, NATIVE_FONT_EXT=32+NATIVE_FONT_SIZE,
    NATIVE_PHOTO_EXT=NATIVE_FONT_OFFSET+NATIVE_FONT_EXT,
    NATIVE_LAYOUT=525988, NATIVE_LAYOUT_BYTES=448,
    NATIVE_AGENT_EXT=NATIVE_PHOTO_EXT+NATIVE_LAYOUT_BYTES,
    NATIVE_ANIMATION=NATIVE_DATA+NATIVE_FIXED,
    WIFI_MAX=NATIVE_END-NATIVE_DATA+64
};
typedef struct {uint32_t id,size,bar;uint8_t sha[32];} native_record;
typedef struct {uint32_t magic,id,size,bar,base,w,h,flags;uint8_t sha[32];} native_header;
_Static_assert(sizeof(native_header)==64,"BKN2 header");
static inline unsigned native_extra(unsigned flags){
    return flags==3?NATIVE_AGENT_EXT:flags==2?NATIVE_PHOTO_EXT:flags==1?NATIVE_FONT_EXT:0;
}
// The first 218 words match r_meta and r_points. The last six use zero padding.
enum { AG_VERSION=218, AG_GAUGE, AG_MOTION, AG_UX, AG_UY, AG_US };
_Static_assert(NATIVE_LAYOUT+NATIVE_LAYOUT_BYTES<=NATIVE_BASE,"layout range");
static inline bool native_layout_apply(uint8_t *art,const uint8_t *bytes){
    uint16_t v[224];
    memcpy(v,bytes,sizeof v);
    if(v[0]!=32||v[1]>1||v[AG_VERSION]!=1||v[AG_GAUGE]>3||v[AG_MOTION]>2||
       v[AG_UX]>359||v[AG_UY]>359||v[AG_US]<12||v[AG_US]>32||
       v[6]<24||v[6]>115||v[7]<36||v[7]>240||v[10]!=100||
       v[13]<12||v[13]>40||v[18]<12||v[18]>32||!v[24]||v[24]>999||
       !v[25]||v[25]>95)return false;
    for(unsigned i=4;i<218;i++)if(i!=24&&v[i]>359)return false;
    if(art)memcpy(art+NATIVE_LAYOUT,v,sizeof v);
    return true;
}
extern bool native_photo;
extern uint8_t *native_art;
extern unsigned native_id,native_bar;
bool native_boot(void);
