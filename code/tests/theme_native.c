// HTTP + U2 + reboot using the actual BKN2 writer. No serial or network access.
#define NATIVE_TEST
#define DASHBOARD_NATIVE
#define OPENSSL_API_COMPAT 0x10100000L
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "native_format.h"
static uint8_t flash[0x1000000],body[WIFI_MAX+1024],ram[NATIVE_FIXED+200000];
static unsigned len,cursor,limit,writes,fail_at,capacity=sizeof flash;
static uint8_t *at(unsigned address,unsigned n){
    assert(address>=NATIVE_OWNER&&address<NATIVE_END&&n<=NATIVE_END-address);
    return flash+address;
}
static int bms_spi_nor_read(unsigned addr,void *p,unsigned n){
    assert(n<=2048);memcpy(p,at(addr,n),n);return 0;
}
static int bms_spi_nor_program_page(unsigned addr,const void *p,unsigned n){
    assert((addr%256)+n<=256);
    if(++writes==fail_at)return 1;
    for(unsigned i=0;i<n;i++)at(addr,n)[i]&=((const uint8_t*)p)[i];
    return 0;
}
static int bms_spi_nor_erase_image_sector(unsigned addr){
    assert(!(addr%4096)&&addr>=NATIVE_COMMIT);
    if(++writes==fail_at)return 1;
    memset(at(addr,4096),255,4096);return 0;
}
#include "native_store.h"
#include "theme_http.h"
#define BMS_SPI_NOR_DEFAULT_CLOCK_HZ 1000000
#define BMS_SPI_NOR_DATA_CLOCK_HZ 20000000
static bool wifi_cancel,recovery;
static unsigned wifi_start;
static const char wifi_pin[]="234567",theme_page[]="test";
static bool wifi_active(void){return true;}
static void wifi_message(const char *s){assert(s);}
static int wifi_wait(int fd,int sec,bool tx){(void)fd;(void)sec;(void)tx;return 1;}
static int recv(int fd,void *dst,unsigned n,int flags){
    (void)fd;(void)flags;
    n=n>limit?limit:n;
    if(n>len-cursor)n=len-cursor;
    memcpy(dst,body+cursor,n);cursor+=n;return n;
}
static int send(int fd,const void *src,unsigned n,int flags){
    (void)fd;(void)src;(void)flags;return n;
}
static int rtos_get_time(void){return 0;}
static int theme_bus_state(void){return 1;}
static bool theme_pause_reader(bool stop){(void)stop;return true;}
static int bms_spi_nor_open(unsigned hz,uint32_t *cap){(void)hz;*cap=capacity;return 0;}
static int bms_spi_nor_set_clock(unsigned hz){(void)hz;return 0;}
static void bms_spi_nor_close(void){}
typedef struct {uint8_t *frame;} frame_buffer_t;
static frame_buffer_t store={ram};
static frame_buffer_t *frame_buffer_display_malloc(unsigned size){assert(size<=sizeof ram);return &store;}
static void frame_buffer_display_free(frame_buffer_t *p){assert(p==&store);}
#include "native_update.inc"
#include "theme_client.inc"

static unsigned request(const char *path,const char *file){
    FILE *f=file?fopen(file,"rb"):NULL;
    unsigned n=1;
    if(file){assert(f);fseek(f,0,SEEK_END);n=ftell(f);rewind(f);}
    assert(n<=WIFI_MAX);
    unsigned h=snprintf((char*)body,512,"POST /%s HTTP/1.1\r\nHost: 192.168.10.1\r\nX-Theme-Pin: %s\r\nContent-Length: %u\r\n\r\n",path,wifi_pin,n);
    if(f){assert(fread(body+h,1,n,f)==n);fclose(f);}else body[h]=1;
    len=h+n;cursor=0;limit=1379;
    return h;
}
static unsigned boot(void){
    native_dirty=false;native_art=NULL;native_id=native_bar=0;
    assert(native_boot()==(native_id!=0));
    return native_id;
}
int main(int argc,char **argv){
    assert(argc>1);
    memset(flash,255,sizeof flash);
    assert(boot()==0);
    unsigned off=request("theme",argv[1]);
    capacity/=2;assert(!wifi_client(0)&&!writes);capacity*=2;
    flash[0x600000]=0;cursor=0;assert(!wifi_client(0)&&!writes);flash[0x600000]=255;
    body[off+32]^=1;cursor=0;assert(!wifi_client(0)&&!writes);body[off+32]^=1;
    limit=7;cursor=0;assert(wifi_client(0));assert(boot()==body[off+4]);
    cursor=0;len-=10;assert(!wifi_client(0));assert(!boot());
    off=request("theme",argv[1]);fail_at=writes+9;assert(!wifi_client(0));assert(!boot());
    cursor=0;body[off+99]^=1;assert(!wifi_client(0));assert(!boot());
    for(int i=1;i<argc;i++){
        off=request("theme",argv[i]);assert(wifi_client(0));assert(boot()==body[off+4]);
        native_header loaded;
        memcpy(&loaded,body+off,sizeof loaded);
        if(loaded.flags>=2){
            uint8_t *payload=body+off+64;
            unsigned end=NATIVE_PHOTO_EXT-32;
            assert(native_photo==(loaded.flags==2));
            unsigned last=loaded.size-(loaded.flags==3?NATIVE_LAYOUT_BYTES:0);
            assert(!memcmp(ram,payload+last-end,end));
            if(loaded.flags==3){
                assert(!memcmp(ram+NATIVE_LAYOUT,payload+last,NATIVE_LAYOUT_BYTES));
                uint8_t *bad=flash+NATIVE_DATA+last;
                bad[50]=255;
                SHA256(bad-end,end+NATIVE_LAYOUT_BYTES,bad-end-32);
                assert(!boot()); // Reject invalid point count even with a matching hash.
                memcpy(bad-end-32,payload+last-end-32,loaded.size-last+end+32);
                assert(boot()==loaded.id);
            }
            assert(!memcmp(ram+end,payload+end,NATIVE_LAYOUT-end));
            assert(!memcmp(ram+NATIVE_BASE,ram+NATIVE_FONT_OFFSET-NATIVE_BOOT,NATIVE_BOOT));
            flash[NATIVE_DATA+loaded.size-1024]^=1;assert(!boot());
        }else if(loaded.flags){
            uint8_t *payload=body+off+64;
            assert(!memcmp(ram,payload,NATIVE_FONT_OFFSET));
            assert(!memcmp(ram+NATIVE_FONT_OFFSET,payload+loaded.size-NATIVE_FONT_SIZE,NATIVE_FONT_SIZE));
            unsigned end=NATIVE_FONT_OFFSET+NATIVE_FONT_SIZE;
            assert(!memcmp(ram+end,payload+end,NATIVE_FIXED+native_bar-end));
        }else assert(!memcmp(ram,body+off+64,NATIVE_FIXED+native_bar));
    }
    // A custom sheet can replace exactly the original palette and numeral pixels.
    off=request("theme",argv[1]);
    native_header h;
    memcpy(&h,body+off,sizeof h);
    unsigned original=h.size;
    uint8_t *font=body+off+64+original+32;
    memset(font,0x77,NATIVE_FONT_SIZE);
    SHA256(font,NATIVE_FONT_SIZE,font-32);
    h.flags=1;h.size+=NATIVE_FONT_EXT;
    assert(native_allowed(&h)&&native_begin());
    for(unsigned pos=0;pos<h.size;pos+=4096){
        unsigned take=h.size-pos;
        assert(native_write(pos,body+off+64+pos,take<4096?take:4096));
    }
    assert(native_finish(&h)&&boot()==h.id);
    assert(!memcmp(ram+NATIVE_FONT_OFFSET,font,NATIVE_FONT_SIZE));
    assert(!memcmp(ram,body+off+64,NATIVE_FONT_OFFSET));
    flash[NATIVE_DATA+original+100]^=1;assert(!boot());
    flash[NATIVE_DATA+original+100]^=1;
    flash[NATIVE_DATA+551]^=1;assert(!boot());
    request("theme",argv[1]);assert(wifi_client(0)&&boot());
    request("restore",NULL);assert(wifi_client(0)&&!boot());
    printf("PASS %d native installs, digest, power loss, foreign partition, restore\n",argc-1);
}
