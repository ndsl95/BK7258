#include "nor_asset_loader.c"
bk_err_t bms_spi_nor_erase_image_sector(uint32_t a);
#include "installer.inc"
static uint8_t slot[KF_END-KF_BASE];
static int fail_after=-1, faults, erases, opens;
static FILE *movie;
static uint32_t previous;
bk_err_t bms_spi_nor_open(uint32_t hz,uint32_t *cap){++opens;*cap=0x800000;return 0;}
bk_err_t bms_spi_nor_set_clock(uint32_t hz){return 0;}
void bms_spi_nor_close(void){}
bk_err_t bms_spi_nor_read(uint32_t a,void *out,size_t n){
 assert(a>=KF_BASE && a+n<=KF_END && n<=2048);
 memcpy(out,slot+a-KF_BASE,n);
 if(movie){
  assert(verified_bytes>=previous && verified_bytes<=KF_SIZE);
  previous=verified_bytes;
  lv_tick_inc(2);
  lv_timer_handler();
  fwrite(paper,2,360*360,movie);
 }
 if(faults && a==KF_BASE+32+8192){((uint8_t*)out)[0]^=1;--faults;}
 return 0;
}
bk_err_t bms_spi_nor_erase_image_sector(uint32_t a){
 assert(a>=KF_BASE && a+4096<=KF_END && a%4096==0);
 memset(slot+a-KF_BASE,255,4096);++erases;return 0;
}
bk_err_t bms_spi_nor_program_page(uint32_t a,const void *data,size_t n){
 assert(a>=KF_BASE && a+n<=KF_END && a%256==0 && n<=256);
 if(!fail_after)return BK_FAIL;
 --fail_after;
 assert(blank(slot+a-KF_BASE,n));memcpy(slot+a-KF_BASE,data,n);
 return 0;
}
static void test_nor(void){
 unsigned writes=0;
 memset(slot,255,sizeof slot);
 slot[200000]=0;
 assert(install(KF_END,&writes)!=0 && !writes && !erases);
 slot[200000]=255;
 assert(install(KF_END-1,&writes)!=0 && !writes);
 fail_after=100;
 assert(install(KF_END,&writes)!=0 && writes==100 && blank(slot,PAGE));
 fail_after=-1;
 assert(!install(KF_END,&writes) && !memcmp(slot,image,sizeof image));
 writes=0;
 assert(!install(KF_END,&writes) && !writes && !erases);
 memset(slot,19,sizeof slot);
 assert(install(KF_END,&writes)!=0 && !writes && !erases);
 uint32_t old[4]={0,1,0,543520};
 memcpy(slot,old,sizeof old);memcpy(slot,"HXPI",4);
 assert(!install(KF_END,&writes) && !memcmp(slot,image,sizeof image));
 assert(erases==(sizeof(image)+4095)/4096 && slot[erases*4096]==19);
 puts("PASS slot bounds, interrupted install, resume, idempotence, recognized image replacement");
 uint32_t hz;
 uint8_t *temp=malloc(KF_SIZE);
 nor_asset_t asset={.address=KF_BASE,.size=KF_SIZE,.header=kf_header,.prefix_crc=kf_checks,.verified=verified};
 slot[0]^=1;
 assert(nor_asset_load(&asset,temp,NULL,&hz)!=0 && verified_bytes==0);slot[0]^=1;
 slot[KF_SIZE+31]^=1;
 assert(nor_asset_load(&asset,temp,NULL,&hz)!=0 && verified_bytes<KF_SIZE);
 slot[KF_SIZE+31]^=1;
 verified_bytes=0;faults=5;opens=0;
 assert(!nor_asset_load(&asset,temp,NULL,&hz) && opens==2 && verified_bytes==KF_SIZE);
 assert(!memcmp(temp,image+32,KF_SIZE));free(temp);
 verified(512);assert(verified_bytes==KF_SIZE);
 puts("PASS wrong theme, bad final block, CRC retry and safe-clock restart");
 assert(!landscape && kf_boot_begin());
 movie=fopen("boot.raw","wb");assert(movie);
 faults=1;
 assert(kf_boot_read() && verified_bytes==KF_SIZE && !memcmp(kf_bundle,image+32,KF_SIZE));
 assert(lv_tick_elaps(started)==SUNRISE_MS);
 fwrite(paper,2,360*360,movie);fclose(movie);movie=NULL;
 pixel *initial=paper;
 kf_boot_finish();
 assert(initial==paper && !landscape);
 puts("PASS progress, splash buffer reuse and lazy attitude background");
}
