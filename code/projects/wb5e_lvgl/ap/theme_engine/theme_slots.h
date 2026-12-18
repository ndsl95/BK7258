#pragma once
#include <stdint.h>
#include <string.h>
#include "animation_player.h"

// One page for local metadata. Network files never contain an address.
enum { WIFI_SLOT=0x80000, WIFI_MAX=WIFI_SLOT-256, WIFI_BASE=0xf00000 };
typedef struct { uint32_t magic,seq,size,crc,check,commit; } wifi_record;
typedef struct { int active; uint32_t seq; bool damaged; } wifi_bank;
enum { RECORD_MAGIC=0x31535742, RECORD_OK=0x4b4f4b42 };

static uint32_t wifi_crc(const void *src,size_t len){
    const uint8_t *p=src;
    uint32_t v=~0u;
    while(len--){
        v^=*p++;
        for(int j=0;j<8;j++)v=(v>>1)^(0xedb88320u & (0u-(v&1)));
    }
    return ~v;
}
static unsigned wifi_addr(int slot){return WIFI_BASE+slot*WIFI_SLOT;}
static bool owned(const wifi_record *h){
    return h->magic==RECORD_MAGIC && h->size<=WIFI_MAX &&
           h->check==wifi_crc(h,16);
}
// The caller holds exclusive bus ownership. All reads use DMA-safe staging.
static bool slot_read(unsigned addr,void *dst,unsigned n){
    static uint8_t part[2048] __attribute__((aligned(32)));
    for(unsigned i=0;i<n;){
        unsigned take=n-i>sizeof part?sizeof part:n-i;
        if(bms_spi_nor_read(addr+i,part,take))return false;
        memcpy((uint8_t*)dst+i,part,take);
        i+=take;
    }
    return true;
}
static bool slot_scan(wifi_bank *bank,uint8_t *ram){
    wifi_record h[2];
    *bank=(wifi_bank){.active=-1};
    for(int i=0;i<2;i++){
        if(!slot_read(wifi_addr(i),&h[i],sizeof h[i]))return false;
        if(h[i].magic==RECORD_MAGIC||h[i].commit==RECORD_OK)bank->damaged=true;
    }
    int first=(int32_t)(h[1].seq-h[0].seq)>0;
    for(int j=0;j<2;j++){
        int i=first^j;
        wifi_record r=h[i];
        if(!owned(&r)||r.commit!=RECORD_OK)continue;
        if(!slot_read(wifi_addr(i)+256,ram,r.size))return false;
        if(wifi_crc(ram,r.size)!=r.crc || (r.size&&!theme_validate(ram,r.size)))continue;
        bank->active=i;bank->seq=r.seq;bank->damaged=false;
        return !r.size||theme_mount(ram,r.size);
    }
    return true;
}
static bool slot_free(unsigned base){
    wifi_record h;
    if(!slot_read(base,&h,sizeof h))return false;
    if(owned(&h)){
        // Retire the previous payload before replacing its ownership header.
        // A cut during this sweep still leaves an identifiable inactive slot.
        for(unsigned i=4096;i<h.size+256;i+=4096)
            if(bms_spi_nor_erase_image_sector(base+i))return false;
        return true;
    }
    // Never claim unknown pre-existing data, even behind an empty first page.
    uint8_t block[512];
    for(unsigned i=0;i<WIFI_SLOT;i+=sizeof block){
        if(!slot_read(base+i,block,sizeof block))return false;
        for(unsigned k=0;k<sizeof block;k++)if(block[k]!=255)return false;
    }
    return true;
}
static bool slot_install(const wifi_bank *bank,const uint8_t *data,unsigned size){
    if(size>WIFI_MAX || (size&&!theme_validate(data,size)))return false;
    unsigned base=wifi_addr(bank->active==0?1:0);
    if(!slot_free(base))return false;
    wifi_record r={RECORD_MAGIC,bank->seq+1,size,wifi_crc(data,size),0,RECORD_OK};
    r.check=wifi_crc(&r,16);
    // A valid intent identifies interrupted transfers. Commit word is written last.
    if(bms_spi_nor_erase_image_sector(base) ||
       bms_spi_nor_program_page(base,&r,20))return false;
    uint8_t page[256] __attribute__((aligned(32)));
    for(unsigned i=0;i<size;i+=256){
        unsigned addr=base+256+i,n=size-i>256?256:size-i;
        // The previous payload or the blank-slot scan covered these pages.
        memcpy(page,data+i,n);
        if(bms_spi_nor_program_page(addr,page,n)||!slot_read(addr,page,n)||
           memcmp(page,data+i,n))return false;
    }
    wifi_record check;
    if(!slot_read(base,&check,20)||memcmp(&check,&r,20))return false;
    return !bms_spi_nor_program_page(base+20,&r.commit,4) &&
           slot_read(base,&check,sizeof check)&&!memcmp(&check,&r,sizeof r);
}
