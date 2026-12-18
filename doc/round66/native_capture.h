// For locally compiled, pinned catalog files only. Validate before parsing.
#include "theme_engine/native_format.h"
#include "native_index.inc"
#ifdef DASHBOARD_THEME_HTTP
void theme_wifi_request(void){}
static unsigned preview_rate=2;
unsigned animation_rate(void){return preview_rate;}
void animation_rate_choose(unsigned value){preview_rate=value;}
unsigned animation_rate_state(void){return 0;}
bool sky_enabled(void){return true;}
void sky_choose(bool e){(void)e;}
unsigned sky_save_state(void){return 0;}
#endif
#include <openssl/sha.h>
uint8_t *native_art;
unsigned native_id,native_bar;
static void native_import(const char *path){
#ifdef DASHBOARD_NATIVE
 if(!strcmp(path,"basic")){
  native_art=calloc(1,NATIVE_FIXED);assert(native_art);basic_init();return;
 }
#endif
 native_header hdr;
 FILE *in=fopen(path,"rb");
 assert(in&&fread(&hdr,1,sizeof hdr,in)==sizeof hdr);
 int valid=0;
 for(unsigned i=0;i<N(native_index);i++){
  const native_record *p=&native_index[i];
  if(hdr.id==p->id&&hdr.size==p->size&&hdr.bar==p->bar&&!memcmp(p->sha,hdr.sha,32))valid=1;
 }
 assert(valid&&hdr.magic==0x324e4b42&&hdr.base==KF_SIZE&&hdr.w==360&&hdr.h==360&&!hdr.flags);
 native_art=malloc(hdr.size);native_id=hdr.id;native_bar=hdr.bar;
 assert(native_art&&fread(native_art,1,hdr.size,in)==hdr.size&&fgetc(in)==EOF);fclose(in);
 uint8_t digest[32];SHA256(native_art,hdr.size,digest);
 assert(!memcmp(digest,hdr.sha,32));kf_bundle=native_art;
 assert(r_meta[0]==hdr.id);
#ifndef DASHBOARD_NATIVE
 r_signals=native_art+NATIVE_BASE+NATIVE_BOOT;
 r_pointer=r_signals+NATIVE_SIGNALS;
 r_bar=(const uint16_t*)(native_art+NATIVE_FIXED);r_bar_words=native_bar/2;
#endif
}
