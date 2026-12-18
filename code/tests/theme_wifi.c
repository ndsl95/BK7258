// Compile the actual HTTP handler, decoder and dual-slot logic against fake I/O.
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "animation_player.h"

static unsigned char nor[1<<20];
static int fail_at=-1,ops;
static bool block_commit;
static bool fail(void){return ops++==fail_at;}
static uint8_t *location(unsigned addr,unsigned n){
    assert(addr>=0xf00000&&addr<0x1000000&&n<=0x1000000-addr);
    return nor+addr-0xf00000;
}
static int bms_spi_nor_read(unsigned addr,void *buf,unsigned n){
    assert(n<=2048);
    memcpy(buf,location(addr,n),n);
    return 0;
}
static int bms_spi_nor_program_page(unsigned addr,const void *buf,unsigned n){
    assert((addr%256)+n<=256);
    if(fail()||(block_commit&&addr%0x80000==20))return 1;
    uint8_t *p=location(addr,n);
    for(unsigned i=0;i<n;i++)p[i]&=((const uint8_t*)buf)[i];
    return 0;
}
static int bms_spi_nor_erase_image_sector(unsigned addr){
    assert(!(addr%4096));
    if(fail())return 1;
    memset(location(addr,4096),255,4096);
    return 0;
}
#include "theme_slots.h"
#include "theme_http.h"
#include "theme_web.inc"

static wifi_bank bank;
static uint8_t ram[WIFI_MAX],request[WIFI_MAX+1024],response[16384],blob[WIFI_MAX];
static unsigned left,pos,out,chunk;
static char wifi_pin[]="123456";
static bool wifi_active(void){return true;}
static void wifi_message(const char *msg){assert(msg);}
static bool write_theme_bank(const uint8_t *p,unsigned n){return slot_install(&bank,p,n);}
#define psram_malloc malloc
#define psram_free free
static int wifi_wait(int fd,int t,bool writing){(void)fd;(void)t;(void)writing;return 1;}
static int recv(int fd,void *buf,unsigned n,int flags){
    (void)fd;(void)flags;
    if(n>chunk)n=chunk;
    if(n>left)n=left;
    memcpy(buf,request+pos,n);pos+=n;left-=n;return n;
}
static int send(int fd,const char *buf,unsigned n,int flags){
    (void)fd;(void)flags;
    if(n>103)n=103;
    assert(out+n<sizeof response);
    memcpy(response+out,buf,n);out+=n;response[out]=0;return n;
}
#include "theme_client.inc"
static void boot(void){
    theme_mount(NULL,0);
    assert(slot_scan(&bank,ram));
}
static bool http(const char *path,const char *pin,unsigned size,unsigned sent){
    out=pos=0;
    left=snprintf((char*)request,1024,"%s HTTP/1.1\r\nHost: 192.168.10.1\r\n%s%s%sContent-Length: %u\r\n\r\n",path,*pin?"X-Theme-Pin: ":"",pin,*pin?"\r\n":"",size);
    memcpy(request+left,blob,sent);
    left+=sent;
    return wifi_client(0);
}
int main(int argc,char **argv){
    memset(nor,255,sizeof nor);boot();
    assert(bank.active<0&&!bank.damaged);
    chunk=7;
    assert(!http("GET /","",0,0)&&strstr((char*)response,"Content-Encoding: gzip"));
    unsigned n=259224;
    memcpy(blob,"TAP1\x68\x01\x68\x01",8);
    for(int i=16;i<24;i+=2)blob[i]=1;
    uint32_t crc=wifi_crc(blob+24,n-24);
    memcpy(blob+12,&crc,4);
    if(argc==2){
        FILE *f=fopen(argv[1],"rb");assert(f);
        n=fread(blob,1,sizeof blob,f);assert(fgetc(f)==EOF);fclose(f);
    }
    assert(theme_validate(blob,n));
    assert(!http("POST /theme","000000",n,n));
    assert(!http("POST /theme",wifi_pin,n,n-1));
    assert(!http("POST /theme",wifi_pin,WIFI_MAX+1,0));
    assert(!http("POST /theme","123456\r\nContent-Length: 0",n,n));
    assert(!http("POST /theme","123456\r\nOrigin: http://unknown",n,n));
    assert(!http("POST /theme","123456\r\nTransfer-Encoding: chunked",n,n));
    blob[24]^=1;assert(!http("POST /theme",wifi_pin,n,n));blob[24]^=1;
    assert(!ops);
    nor[65535]=0;
    assert(!http("POST /theme",wifi_pin,n,n)&&!ops);
    nor[65535]=255;
    ops=0;fail_at=4;assert(!http("POST /theme",wifi_pin,n,n));
    boot();assert(bank.damaged&&!theme_ready());
    ops=0;fail_at=-1;assert(http("POST /theme",wifi_pin,n,n));
    int count=ops;
    boot();assert(bank.active==0&&theme_ready());
    static uint16_t image[360*360];
    assert(theme_render(image,0,0)&&!memcmp(image,blob+24,sizeof image));
    assert(theme_render(image,1,0.7f));
    chunk=1500;
    int failures[]={0,1,2,33,count/2,count-1};
    for(unsigned i=0;i<sizeof failures/sizeof failures[0];i++){
        ops=0;fail_at=failures[i];
        assert(!http("POST /theme",wifi_pin,n,n));
        boot();assert(bank.active==0&&bank.seq==1&&theme_ready());
    }
    ops=0;fail_at=-1;block_commit=true;
    assert(!http("POST /theme",wifi_pin,n,n));
    boot();assert(bank.active==0&&bank.seq==1);
    block_commit=false;
    assert(http("POST /theme",wifi_pin,n,n));
    boot();assert(bank.active==1&&bank.seq==2);
    nor[WIFI_SLOT+512]^=1;boot();assert(bank.active==0);
    blob[0]=1;
    assert(http("POST /restore",wifi_pin,1,1));
    boot();assert(bank.active==1&&!theme_ready()&&!bank.damaged);
    nor[WIFI_SLOT+20]^=1;nor[512]^=1;boot();
    assert(bank.damaged&&!theme_ready());
    printf("PASS HTTP, %u-byte TAP1, fragmented input, interrupted writes, rollback and recovery\n",n);
}
