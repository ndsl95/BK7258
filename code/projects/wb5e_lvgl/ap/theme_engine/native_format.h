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
    NATIVE_ANIMATION=NATIVE_DATA+NATIVE_FIXED,
    WIFI_MAX=NATIVE_END-NATIVE_DATA+64
};
typedef struct {uint32_t id,size,bar;uint8_t sha[32];} native_record;
typedef struct {uint32_t magic,id,size,bar,base,w,h,flags;uint8_t sha[32];} native_header;
_Static_assert(sizeof(native_header)==64,"BKN2 header");
static inline unsigned native_extra(unsigned flags){
    return flags==2?NATIVE_PHOTO_EXT:flags==1?NATIVE_FONT_EXT:0;
}
extern bool native_photo;
extern uint8_t *native_art;
extern unsigned native_id,native_bar;
bool native_boot(void);
