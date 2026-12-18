// For locally compiled, pinned catalog files only. Validate before parsing.
#include "theme_engine/native_format.h"
#include "native_index.inc"
#ifdef DASHBOARD_THEME_HTTP
void theme_wifi_request(void){}
bool sky_enabled(void){return true;}
void sky_choose(bool e){(void)e;}
unsigned sky_save_state(void){return 0;}
#endif
#include <openssl/sha.h>
bool native_photo;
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
  if(hdr.id==p->id&&hdr.size==p->size+native_extra(hdr.flags)&&hdr.bar==p->bar&&!memcmp(p->sha,hdr.sha,32))valid=1;
 }
 assert(valid&&hdr.magic==0x324e4b42&&hdr.base==KF_SIZE&&hdr.w==360&&hdr.h==360&&hdr.flags<=3&&(hdr.flags!=3||hdr.id==32)&&(hdr.flags!=2||hdr.id==43));
 native_art=malloc(hdr.size);native_id=hdr.id;native_bar=hdr.bar;
 assert(native_art&&fread(native_art,1,hdr.size,in)==hdr.size&&fgetc(in)==EOF);fclose(in);
 unsigned base=hdr.size-native_extra(hdr.flags);
 uint8_t digest[32];SHA256(native_art,base,digest);
 assert(!memcmp(digest,hdr.sha,32));kf_bundle=native_art;
 if(hdr.flags){
  uint8_t *font=native_art+base+32;
  unsigned size=native_extra(hdr.flags)-32;
  SHA256(font,size,digest);assert(!memcmp(digest,font-32,32));
  native_photo=hdr.flags==2;
  if(hdr.flags==3){
   size-=NATIVE_LAYOUT_BYTES;
   assert(native_layout_apply(native_art,font+size));
   assert((const uint8_t*)r_meta==native_art+NATIVE_LAYOUT);
  }
  memcpy(native_art+(hdr.flags>=2?0:NATIVE_FONT_OFFSET),font,size);
  if(hdr.flags>=2)memcpy(native_art+NATIVE_BASE,native_art+NATIVE_FONT_OFFSET-NATIVE_BOOT,NATIVE_BOOT);
 }
 assert(kf_digits==native_art+NATIVE_FONT_OFFSET+32);
 assert(r_meta[0]==hdr.id);
#ifndef DASHBOARD_NATIVE
 r_signals=native_art+NATIVE_BASE+NATIVE_BOOT;
 r_pointer=r_signals+NATIVE_SIGNALS;
 r_bar=(const uint16_t*)(native_art+NATIVE_FIXED);r_bar_words=native_bar/2;
#endif
}
static int native_capture(const char *path){
 FILE *file=fopen(path,"wb");assert(file);
 bms_sample_t b={.count=32,.soc=76,.pack_mv=105250,.spread_mv=18,.deciamps=184,.low_index=17,.high_index=27};
 for(int i=0;i<32;i++)b.cell_mv[i]=3283+i*7%16;
 b.cell_mv[17]=3282;b.cell_mv[27]=3300;
 bms_page_create(&b);bms_bluetooth_page_create(NULL);controller_page_create(NULL);
 dashboard_diag_create();dashboard_settings_create(NULL);fc_imu_create();kf_vent_create();
 fd_sample_t m=motor;dashboard_utility_update(&m,&b);
 advance();
 for(int n=0;n<32;n++){
  speed=n==0?0:n==1?-1:n==2?68:n==3?138:n<28?104:0;
  elapsed=n*120;phase=(n%24)/24.f;
#if defined(DASHBOARD_NATIVE) || ROUND_THEME_ID==40
  if(native_id==40)volcano_step(120);
#endif
  refresh(1);
  assert(fwrite(page[1].buf,1,259200,file)==259200);
 }
#ifdef DASHBOARD_NATIVE
 char clean[1024];assert(strlen(path)+7<sizeof clean);
 snprintf(clean,sizeof clean,"%s.clean",path);
 FILE *empty=fopen(clean,"wb");assert(empty);
 omit_speed=true;
 for(int n=0;n<3;n++){
  speed=n==0?0:n==1?68:138;
  refresh(1);assert(fwrite(page[1].buf,1,259200,empty)==259200);
 }
 omit_speed=false;speed=0;fclose(empty);
#endif
 for(int i=1;i<5;i++){
  wheel(1);assert(current==sf_order[i]);refresh(current);
  assert(fwrite(page[current].buf,1,259200,file)==259200);
 }
#ifdef DASHBOARD_NATIVE
 if(native_id==43&&!native_photo){
  snprintf(clean,sizeof clean,"%s.masks",path);
  FILE *masks=fopen(clean,"wb");assert(masks);
  native_photo=true;omit_speed=true;
  for(int i=0;i<7;i++){
   speed=i==0?0:i==1?68:138;
   int view=i<3?1:sf_order[i-2];
   memset(proof_digit,0,sizeof proof_digit);
   for(int pass=0;pass<2;pass++){
    proof_fill=pass*255;refresh(view);
    assert(fwrite(page[view].buf,1,259200,masks)==259200);
   }
   assert(fwrite(proof_digit,1,20,masks)==20);
  }
  fclose(masks);
 }
#endif
 fclose(file);return 0;
}
