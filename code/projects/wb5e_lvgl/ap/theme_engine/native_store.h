#pragma once
#include "native_format.h"
#include "native_index.inc"
#ifdef NATIVE_TEST
#include <openssl/sha.h>
#else
#include <mbedtls/sha256.h>
#endif

static const char owner[]="BK7258-BKN2-100000-E00000-v1";
static uint8_t native_block[2048] __attribute__((aligned(32)));
static bool native_dirty;
_Static_assert((NATIVE_AGENT_EXT-32)%sizeof native_block>=NATIVE_LAYOUT_BYTES,"agent layout spans blocks");

static bool native_allowed(const native_header *h){
    if(h->magic!=0x324e4b42 || h->base!=NATIVE_BASE || h->w!=360 || h->h!=360 ||
       h->flags>3 || (h->flags==3&&h->id!=32) || (h->flags==2&&h->id!=43) || h->size>WIFI_MAX-64 || h->bar>200000 || h->bar%6 ||
       h->size!=native_extra(h->flags)+NATIVE_FIXED+h->bar+(h->id==1?9335488u:0u))return false;
    for(unsigned i=0;i<sizeof native_index/sizeof native_index[0];i++){
        const native_record *r=&native_index[i];
        if(r->id==h->id)return r->size+native_extra(h->flags)==h->size&&r->bar==h->bar&&!memcmp(r->sha,h->sha,32);
    }
    return false;
}
static bool native_owned(void){
    return !bms_spi_nor_read(NATIVE_OWNER,native_block,sizeof owner)&&
           !memcmp(native_block,owner,sizeof owner);
}
static bool native_claim(void){
    if(native_owned())return true;
    // Blank media only. An unrecognised v1 board needs an offline migration.
    for(unsigned addr=NATIVE_OWNER;addr<NATIVE_END;addr+=sizeof native_block){
        if(bms_spi_nor_read(addr,native_block,sizeof native_block))return false;
        for(unsigned i=0;i<sizeof native_block;i++)if(native_block[i]!=255)return false;
    }
    return !bms_spi_nor_program_page(NATIVE_OWNER,owner,sizeof owner)&&native_owned();
}
static bool native_header_read(native_header *h){
    return native_owned()&&!bms_spi_nor_read(NATIVE_COMMIT,h,sizeof *h)&&native_allowed(h);
}
static bool native_hash_range(unsigned start,unsigned bytes,const uint8_t *expected,uint8_t *art,unsigned keep){
    uint8_t hash[32];
#ifdef NATIVE_TEST
    SHA256_CTX c;
    bool ok=SHA256_Init(&c)==1;
#else
    mbedtls_sha256_context c;mbedtls_sha256_init(&c);
    bool ok=mbedtls_sha256_starts(&c,0)==0;
#endif
    for(unsigned i=0;ok&&i<bytes;i+=sizeof native_block){
        unsigned n=bytes-i;
        if(n>sizeof native_block)n=sizeof native_block;
        if(bms_spi_nor_read(start+i,native_block,n)){ok=false;break;}
        if(bytes==NATIVE_AGENT_EXT-32&&i+n==bytes){
            // The layout is wholly contained in the final hashed chunk.
            if(n<NATIVE_LAYOUT_BYTES||!native_layout_apply(art,native_block+n-NATIVE_LAYOUT_BYTES)){ok=false;break;}
        }
        if(art&&i<keep)memcpy(art+i,native_block,n<keep-i?n:keep-i);
#ifdef NATIVE_TEST
        ok=SHA256_Update(&c,native_block,n)==1;
#else
        ok=mbedtls_sha256_update(&c,native_block,n)==0;
#endif
    }
#ifdef NATIVE_TEST
    ok=ok&&SHA256_Final(hash,&c)==1;
#else
    ok=ok&&mbedtls_sha256_finish(&c,hash)==0;
    mbedtls_sha256_free(&c);
#endif
    return ok&&!memcmp(hash,expected,32);
}
static bool native_check(const native_header *h,uint8_t *art){
    if(!native_allowed(h))return false;
    // Keep the original text glyph tables and all pointer/signal assets immutable.
    unsigned original=h->size-native_extra(h->flags);
    if(!native_hash_range(NATIVE_DATA,original,h->sha,art,NATIVE_FIXED+h->bar))return false;
    if(!h->flags)return true;
    uint8_t digest[32];
    unsigned start=NATIVE_DATA+original;
    if(bms_spi_nor_read(start,digest,sizeof digest))return false;
    unsigned bytes=native_extra(h->flags)-32;
    unsigned dest=h->flags>=2?0:NATIVE_FONT_OFFSET;
    if(!native_hash_range(start+32,bytes,digest,art?art+dest:NULL,bytes>NATIVE_PHOTO_EXT-32?NATIVE_PHOTO_EXT-32:bytes))return false;
    if(art&&h->flags>=2)memcpy(art+NATIVE_BASE,art+NATIVE_FONT_OFFSET-NATIVE_BOOT,NATIVE_BOOT);
    return true;
}
static bool native_begin(void){
    if(!native_claim())return false;
    native_dirty=true;
    return !bms_spi_nor_erase_image_sector(NATIVE_COMMIT);
}
static bool native_write(unsigned offset,const uint8_t *data,unsigned n){
    if(!native_dirty||offset%4096||!n||n>4096||offset>NATIVE_END-NATIVE_DATA-n)return false;
    unsigned addr=NATIVE_DATA+offset;
    if(bms_spi_nor_erase_image_sector(addr))return false;
    for(unsigned i=0;i<n;i+=256){
        unsigned take=n-i<256?n-i:256;
        if(bms_spi_nor_program_page(addr+i,data+i,take))return false;
    }
    return true;
}
static bool native_finish(const native_header *h){
    native_header readback;
    return native_dirty&&native_check(h,NULL)&&
        !bms_spi_nor_program_page(NATIVE_COMMIT,h,sizeof *h)&&
        native_header_read(&readback)&&!memcmp(h,&readback,sizeof *h);
}
