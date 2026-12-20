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
#define LOGI(...) do { if(0)printf(__VA_ARGS__); } while(0)
static unsigned samples;
static unsigned fault,remaining,bad_addr,hz,erases;
static bool inject(unsigned op,unsigned addr){
    if(op!=fault||!remaining||addr!=bad_addr)return false;
    remaining--;return true;
}
static int bms_spi_nor_set_clock(unsigned v){hz=v;return 0;}
static int bms_spi_nor_wait_ready(void){return 0;}
static int bms_spi_nor_read(unsigned a,uint8_t *p,unsigned len){
    assert(a+len<=sizeof nor&&len==2048);
    if(inject(1,a)||(erases&&inject(4,a)))return -2;
    if(a==bad_addr)samples++;
    if(fault==8&&samples==2&&inject(8,a))return -6;
    memcpy(p,nor+a,len);
    if(inject(6,a)||((samples&1)&&inject(7,a)))p[13]^=1;
    if(erases&&inject(5,a))p[23]^=1;
    return 0;
}
static int bms_spi_nor_erase_image_sector(unsigned a){
    assert(!(a%4096)&&((a>=0x600000&&a<0x681000)||(a>=0x800000&&a<0xea3000)));
    writes++;erases++;
    if(inject(2,a))return -3;
    memset(nor+a,255,4096);return 0;
}
static int bms_spi_nor_program_page(unsigned a,const uint8_t *p,unsigned len){
    assert(len==256&&!(a%256)&&a+len<=sizeof nor);
    if(inject(3,a))return -4;
    memcpy(nor+a,p,len);return 0;
}
#include "whole_ota/install.h"
#undef LOGI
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
    fail_at=1;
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
    for(fault=1;fault<=5;fault++){
        unsigned base=0x680000,n=BASE_BYTES%4096;
        nor[base]^=1;
        memset(nor+base+n,0x5a,4096-n);
        bad_addr=base+(fault==3?256:0);
        remaining=2;erases=0;
        assert(ota_apply(&h,h.total,a,r)&&selection==5);
        assert(!remaining&&u2.retries==2&&hz==1000000&&erases==(fault==1?1:3));
        assert(!memcmp(nor+base,a+0x80000,n));
        for(unsigned i=n;i<4096;i++)assert(nor[base+i]==0x5a);
    }
    nor[0x600000]^=1;nor[0x800000]^=1;
    fault=3;bad_addr=0x800100;remaining=3;
    assert(!ota_apply(&h,h.total,a,r)&&selection==0&&flash[DOWNLOAD]==255);
    assert(u2.failed&&u2.written==1&&u2.retries==2&&!remaining);
    assert(ota_apply(&h,h.total,a,r)&&selection==5&&!u2.failed);
    assert(u2.written==1&&u2.skipped==U2_SECTORS-1&&!u2.retries);
    assert(!memcmp(nor+0x800000,a+BASE_BYTES,ANIM_BYTES));
    puts("PASS U2 read, erase, page, readback, mismatch, downclock, tail, abort and reupload");
    // A silent one-bit read glitch must never cause an erase.
    bad_addr=0x800800;fault=6;remaining=1;samples=erases=0;
    assert(ota_apply(&h,h.total,a,r)&&!erases&&u2.skipped==U2_SECTORS);
    assert(u2.unstable==1&&u2.checks==2&&samples==4&&u2.hz==3250000);
    // No stable pair at any clock: abort before erasing or committing.
    fault=7;remaining=3;samples=0;
    assert(!ota_apply(&h,h.total,a,r)&&!erases&&u2.failed&&selection==0);
    assert(u2.unstable==3&&u2.retries==2&&u2.hz==1000000&&samples==6);
    assert(flash[DOWNLOAD]==255&&!memcmp(nor+0x800000,a+BASE_BYTES,ANIM_BYTES));
    // Real change plus failed confirm: obtain a fresh pair before writing.
    nor[bad_addr]^=1;fault=8;remaining=1;samples=0;
    assert(ota_apply(&h,h.total,a,r)&&erases==1&&u2.written==1);
    assert(u2.read_errors==1&&u2.checks==2&&samples==5&&!u2.unstable);
    assert(!memcmp(nor+0x800000,a+BASE_BYTES,ANIM_BYTES));
    assert(ota_apply(&h,h.total,a,r)&&!u2.written&&!u2.read_errors&&!u2.checks);
    puts("PASS U2 transient bit flip, unstable abort without erase, failed confirmation and clean reupload");
    // Boot erases the program span and can discard the entire download.
    memset(flash+0x11000,255,DOWNLOAD+OTA_CAP-0x11000);
    assert(!memcmp(a+BASE_BYTES+ANIM_BYTES,flash+SCENE_SKY,DETAIL_BYTES));
    assert(!memcmp(a+ART_BYTES-RIM_BYTES,flash+SCENE_RIM,RIM_BYTES));
    assert(!flash[0x4fd000]&&!flash[0x7fa000]);
    puts("PASS HTTP, authentication, truncation, corruption, interrupted write, retry and five readbacks");
    return 0;
}
