#pragma once
// Layout v3. Addresses are firmware constants, never supplied by the browser.
#include "layout.h"
enum { RBL_LIMIT=0x1e0000,
       BASE_BYTES=526880, ANIM_BYTES=6955944, DETAIL_BYTES=1839568,
       RIM_BYTES=539976, ART_BYTES=BASE_BYTES+ANIM_BYTES+DETAIL_BYTES+RIM_BYTES };
_Static_assert((unsigned)RBL_LIMIT<=OTA_CAP && DOWNLOAD+OTA_CAP<=SCENE_SKY &&
               SCENE_SKY+DETAIL_BYTES<=SCENE_RIM && SCENE_RIM+RIM_BYTES<=SCENE_END &&
               SCENE_END<=0x7fa000,"OTA and asset boundaries");
typedef struct {
    unsigned char magic[8];
    uint32_t total,rbl_size;
    unsigned char digest[32],tag[32];
} ota_manifest;
_Static_assert(sizeof(ota_manifest)==80,"manifest size");

// The authenticated format selects one of two fixed layouts, never an address.
static unsigned art_size(const ota_manifest *h){
    return !memcmp(h->magic,"BK21OTA6",8)?BASE_BYTES:ART_BYTES;
}
static bool authorized(const ota_manifest *h,unsigned total){
    uint8_t expected[32];
    if((memcmp(h->magic,"BK21OTA5",8)&&memcmp(h->magic,"BK21OTA6",8))||h->total!=total||
       h->rbl_size<=4096||h->rbl_size>RBL_LIMIT||
       total!=sizeof(*h)+art_size(h)+h->rbl_size||!ota_mac(h,48,expected))return false;
    unsigned mismatch=0;
    for(unsigned i=0;i<32;i++)mismatch|=expected[i]^h->tag[i];
    return !mismatch;
}

// Preserve the unused tail of the last sector and skip unchanged artwork.
static uint8_t original[4096] __attribute__((aligned(32)));
static uint8_t updated[4096] __attribute__((aligned(32)));
#include "u2_retry.h"
static bool put_range(bool ext,unsigned addr,const uint8_t *data,unsigned size){
    while(size){
        unsigned n=size>4096?4096:size;
        if(ext){
            if(!u2_sector(addr,data,n))return false;
        }else if(!read_sector(false,addr,original))return false;
        else if(memcmp(original,data,n)){
            memcpy(updated,original,4096);
            memcpy(updated,data,n);
            if(!write_sector(ext,addr,updated)||!read_sector(ext,addr,original)||
               memcmp(original,updated,4096))return false;
        }
        data+=n;addr+=4096;size-=n;
    }
    return true;
}

// No erase before complete authentication. RBL magic is the final commit.
static bool ota_apply(const ota_manifest *h,unsigned total,uint8_t *art,uint8_t *rbl){
    uint8_t digest[32];
    if(!authorized(h,total)||memcmp(rbl,"RBL\0",4)||memcmp(rbl+12,"app\0",4)||
       !ota_hash(art,art_size(h),rbl,h->rbl_size,digest)||memcmp(h->digest,digest,32))return false;
    if(!invalidate_download())return false;
    ota_progress("Program");
    if(!put_range(false,DOWNLOAD+4096,rbl+4096,h->rbl_size-4096))return false;
#ifdef WHOLE_OTA
    // Keep BASIC bootable if an artwork write is interrupted.
    if(theme_installed()&&!choice_save(0))return false;
#endif
    ota_progress("Animation");
    u2=(u2_stats){.hz=6500000};
    u2_total=art_size(h)==BASE_BYTES?(BASE_BYTES+4095)/4096:U2_SECTORS;
    u2_progress();
    bool complete=put_range(true,0x600000,art,BASE_BYTES)&&
                  (art_size(h)==BASE_BYTES||put_range(true,0x800000,art+BASE_BYTES,ANIM_BYTES));
    LOGI("OTA_U2 summary ok=%u written=%u skipped=%u retries=%u hz=%u\r\n",
         complete,u2.written,u2.skipped,u2.retries,u2.hz);
    LOGI("OTA_U2 reads checks=%u unstable=%u read_errors=%u\r\n",
         u2.checks,u2.unstable,u2.read_errors);
    if(!complete)return false;
    if(art_size(h)==ART_BYTES){
        ota_progress("Sky and dial");
        if(!put_range(false,SCENE_SKY,art+BASE_BYTES+ANIM_BYTES,DETAIL_BYTES)||
           !put_range(false,SCENE_RIM,art+ART_BYTES-RIM_BYTES,RIM_BYTES))return false;
    }
    ota_progress("Commit");
    if(!commit_download(rbl))return false;
#ifdef WHOLE_OTA
    if(!choice_save(5)){invalidate_download();return false;}
#endif
    return true;
}
