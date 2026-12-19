// Host test of the exact board-side parser and flash transaction.
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <openssl/sha.h>
#include <openssl/hmac.h>
static uint8_t key[32],flash[0x800000],nor[0x1000000];
static unsigned writes,fail_at;
static bool ota_mac(const void *p,unsigned n,uint8_t *out){
    return HMAC(EVP_sha256(),key,32,p,n,out,NULL)!=NULL;
}
static bool ota_hash(const uint8_t *a,unsigned n,const uint8_t *b,unsigned m,uint8_t *out){
    SHA256_CTX c;
    return SHA256_Init(&c)&&SHA256_Update(&c,a,n)&&SHA256_Update(&c,b,m)&&SHA256_Final(out,&c);
}
static bool read_sector(bool ext,unsigned addr,uint8_t *buf){
    assert(!(addr%4096)&&addr<=(ext?sizeof nor:sizeof flash)-4096);
    memcpy(buf,(ext?nor:flash)+addr,4096);return true;
}
static bool write_sector(bool ext,unsigned addr,const uint8_t *buf){
    if(++writes==fail_at)return false;
    if(ext)assert((addr>=0x600000&&addr<0x681000)||(addr>=0x800000&&addr<0xea3000));
    else assert((addr>=0x2fd000&&addr<0x4fd000)||(addr>=0x510000&&addr<0x756000));
    memcpy((ext?nor:flash)+addr,buf,4096);return true;
}
static void ota_progress(const char *note){(void)note;}
static bool invalidate_download(void);
static bool commit_download(const uint8_t *rbl);
#define WHOLE_OTA 1
static unsigned selection;
static bool theme_installed(void){return (selection&4)!=0;}
static bool choice_save(unsigned flags){selection=flags;return true;}
#include "whole_ota/install.h"
#define WIFI_MAX (ART_BYTES+80+RBL_LIMIT)
#include "theme_engine/theme_http.h"
static bool invalidate_download(void){memset(flash+DOWNLOAD,255,4096);return true;}
static bool commit_download(const uint8_t *rbl){return write_sector(false,DOWNLOAD,rbl);}
int main(int argc,char **argv){
    assert(argc==3);
    FILE *f=fopen(argv[1],"rb");assert(f&&fread(key,1,32,f)==32);fclose(f);
    f=fopen(argv[2],"rb");assert(f);
    ota_manifest h;assert(fread(&h,1,80,f)==80);
    assert(authorized(&h,h.total));
    uint8_t *a=malloc(ART_BYTES),*r=malloc(h.rbl_size);
    assert(fread(a,1,ART_BYTES,f)==ART_BYTES&&fread(r,1,h.rbl_size,f)==h.rbl_size&&fgetc(f)==EOF);
    fclose(f);
    char req[256];unsigned size;
    for(int i=0;i<4;i++){
        snprintf(req,sizeof req,"POST /update HTTP/1.1\r\nHost: 192.168.10.1\r\nOrigin: http://%s\r\nX-Theme-Pin: %s\r\nContent-Length: %u\r\n\r\n",
                 i==2?"foreign":"192.168.10.1",i==1?"000000":"123456",i==3?WIFI_MAX+1:h.total);
        assert(parse_request(req,"123456",&size)==(i?INVALID:INSTALL));
    }
    assert(!ota_apply(&h,h.total-1,a,r));
    h.tag[3]^=1;assert(!ota_apply(&h,h.total,a,r));h.tag[3]^=1;
    a[4]^=1;assert(!ota_apply(&h,h.total,a,r));a[4]^=1;
    r[400]^=1;assert(!ota_apply(&h,h.total,a,r));r[400]^=1;
    assert(!writes&&flash[DOWNLOAD]==0);
    fail_at=500;
    assert(!ota_apply(&h,h.total,a,r)&&flash[DOWNLOAD]==255);
    fail_at=0;
    assert(ota_apply(&h,h.total,a,r)&&selection==5);
    assert(!memcmp(r,flash+DOWNLOAD,h.rbl_size));
    assert(!memcmp(a,nor+0x600000,BASE_BYTES)&&!memcmp(a+BASE_BYTES,nor+0x800000,ANIM_BYTES));
    assert(!memcmp(a+BASE_BYTES+ANIM_BYTES,flash+0x510000,DETAIL_BYTES));
    assert(!memcmp(a+ART_BYTES-RIM_BYTES,flash+0x6d2000,RIM_BYTES));
    // An interrupted art replacement must not leave a selectable broken theme.
    flash[SCENE_SKY]^=1;
    fail_at=writes+1;
    assert(!ota_apply(&h,h.total,a,r)&&selection==0&&flash[DOWNLOAD]==255);
    fail_at=0;
    assert(ota_apply(&h,h.total,a,r)&&selection==5);
    writes=0;assert(ota_apply(&h,h.total,a,r)&&writes==1);
    // Boot erases the program span and can discard the entire download.
    memset(flash+0x11000,255,DOWNLOAD+OTA_CAP-0x11000);
    assert(!memcmp(a+BASE_BYTES+ANIM_BYTES,flash+SCENE_SKY,DETAIL_BYTES));
    assert(!memcmp(a+ART_BYTES-RIM_BYTES,flash+SCENE_RIM,RIM_BYTES));
    assert(!flash[0x4fd000]&&!flash[0x7fa000]);
    puts("PASS HTTP, authentication, truncation, corruption, interrupted write, retry and five readbacks");
    return 0;
}
