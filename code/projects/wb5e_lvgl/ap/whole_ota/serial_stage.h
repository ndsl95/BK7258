#pragma once
#include "layout.h"
// BKFIL writes a temporary batch after the invalid (erased) OTA commit sector.
enum { STAGE_ADDR=DOWNLOAD+4096, STAGE_MAX=OTA_CAP-8192 };
typedef struct { uint32_t magic,addr,size,crc,header_crc; } stage_header;
_Static_assert(sizeof(stage_header)==20,"serial stage ABI");
static uint32_t stage_crc(uint32_t crc,const uint8_t *p,unsigned n){
    crc=~crc;
    while(n--){
        crc^=*p++;
        for(unsigned j=0;j<8;j++)crc=(crc>>1)^(0xedb88320u & -(crc&1u));
    }
    return ~crc;
}
static bool stage_valid(const stage_header *h){
    if(h->magic!=0x32553242||!h->size||h->size>STAGE_MAX||(h->addr&4095)||
       h->header_crc!=stage_crc(0,(const uint8_t *)h,16))return false;
    return (h->addr==0x600000&&h->size==526880)||
           (h->addr>=0x800000&&h->addr<0x800000+6955944&&
            h->size<=0x800000+6955944-h->addr);
}
