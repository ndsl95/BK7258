// Standalone maintenance boot. Never start the animation reader or BLE clients here.
#include "generated.inc"
#include "layout.h"
#include "bms_spi_nor.h"
#include <mbedtls/md.h>
#include <mbedtls/sha256.h>
#include <driver/flash.h>
#include <driver/flash_partition.h>
#include <modules/wifi.h>
#include <components/netif.h>
#include <driver/trng.h>
#include <lwip/sockets.h>
#include <lwip/inet.h>
#include "choice.inc"
static lv_obj_t *ota_label;
static void ota_progress(const char *text){
    if(!strchr(text,10))LOGI("OTA_STAGE %s\r\n",text);
    lv_vendor_disp_lock();
    lv_label_set_text(ota_label,text);
    lv_obj_center(ota_label);
    lv_vendor_disp_unlock();
}
static bool ota_mac(const void *in,unsigned n,uint8_t *out){
    const mbedtls_md_info_t *md=mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    return md&&!mbedtls_md_hmac(md,ota_key,sizeof ota_key,in,n,out);
}
static bool ota_hash(const uint8_t *a,unsigned n,const uint8_t *b,unsigned m,uint8_t *out){
    mbedtls_sha256_context c;
    mbedtls_sha256_init(&c);
    bool ok=!mbedtls_sha256_starts(&c,0);
    for(unsigned i=0;i<2;i++){
        while(n&&ok){
            unsigned count=n>32768?32768:n;
            ok=!mbedtls_sha256_update(&c,a,count);
            n-=count;a+=count;
            rtos_delay_milliseconds(1);
        }
        a=b;n=m;
    }
    ok=ok&&!mbedtls_sha256_finish(&c,out);
    mbedtls_sha256_free(&c);
    return ok;
}
static bool read_sector(bool ext,unsigned addr,uint8_t *buf){
    if(!ext)return !bk_flash_read_bytes(addr,buf,4096);
    return !bms_spi_nor_read(addr,buf,2048)&&!bms_spi_nor_read(addr+2048,buf+2048,2048);
}
static uint8_t ota_check[4096] __attribute__((aligned(32)));
static bool write_sector(bool ext,unsigned addr,const uint8_t *buf){
    if(ext){
        if(bms_spi_nor_erase_image_sector(addr))return false;
        for(unsigned j=0;j<4096;j+=256)
            if(bms_spi_nor_program_page(addr+j,buf+j,256))return false;
        return true;
    }
    if(addr%4096||!((addr>=SCENE_SKY&&addr<SCENE_END)||(addr>DOWNLOAD&&addr<DOWNLOAD+OTA_CAP)))return false;
    for(unsigned attempt=0;attempt<3;attempt++){
        if(!bk_flash_erase_sector(addr)&&!bk_flash_write_bytes(addr,buf,4096)&&
           read_sector(false,addr,ota_check)&&!memcmp(ota_check,buf,4096))return true;
        LOGI("OTA_RETRY sector=%x attempt=%u\r\n",addr,attempt+1);
        rtos_delay_milliseconds(10);
    }
    return false;
}
static bool invalidate_download(void);
static bool commit_download(const uint8_t *);
#include "install.h"
static bool invalidate_download(void){
    if(bk_flash_erase_sector(DOWNLOAD)||!read_sector(false,DOWNLOAD,original))return false;
    for(unsigned i=0;i<4096;i++)if(original[i]!=255)return false;
    return true;
}
static bool commit_download(const uint8_t *rbl){
    memcpy(updated,rbl,4096);
    if(bk_flash_write_bytes(DOWNLOAD+32,updated+32,4064)||
       !read_sector(false,DOWNLOAD,original)||memcmp(original+32,updated+32,4064))return false;
    return !bk_flash_write_bytes(DOWNLOAD,updated,32)&&read_sector(false,DOWNLOAD,original)&&
           !memcmp(original,updated,4096);
}
enum { WIFI_MAX=ART_BYTES+RBL_LIMIT+80 };
#include "theme_engine/theme_http.h"
static bool ota_requested(void){
    bool requested=choice_boot();
#ifdef OTA_OCEAN
    const bool default_mode=true;
#else
    const bool default_mode=false;
#endif
    const gpio_config_t cfg={.io_mode=GPIO_INPUT_ENABLE,.pull_mode=GPIO_PULL_DISABLE,
                             .func_mode=GPIO_SECOND_FUNC_DISABLE};
    if(gpio_dev_unmap(GPIO_43)||bk_gpio_set_config(GPIO_43,&cfg))return default_mode;
    if(requested)return true;
    for(int i=0;i<20;i++){
        if(bk_gpio_get_input(GPIO_43))return default_mode;
        rtos_delay_milliseconds(10);
    }
    return !default_mode;
}
#include "http.inc"
static void ota_worker(beken_thread_arg_t arg){
    (void)arg;
    rtos_delay_milliseconds(1300);
    const bk_logic_partition_t *part=bk_flash_partition_get_info(BK_PARTITION_OTA);
    LOGI("OTA_LAYOUT %x %x\r\n",part?part->partition_start_addr:0,part?part->partition_length:0);
    const bk_logic_partition_t *scene=bk_flash_partition_get_info(BK_PARTITION_SCENE);
    if(!scene||scene->partition_start_addr!=SCENE_SKY||scene->partition_length!=SCENE_END-SCENE_SKY||
       !part||part->partition_start_addr!=DOWNLOAD||part->partition_length!=OTA_CAP){ota_progress("Check Flash layout");goto stop;}
    wifi_ap_config_t cfg=WIFI_DEFAULT_AP_CONFIG();
    char pin[7],note[192];
    snprintf((char*)cfg.ssid,sizeof cfg.ssid,"BK7258-%04X",(unsigned)bk_rand()&65535);
    snprintf((char*)cfg.password,sizeof cfg.password,"12345678");
    snprintf(pin,sizeof pin,"%06u",(unsigned)bk_rand()%1000000);
    cfg.channel=6;cfg.max_con=1;
    netif_ip4_config_t ip={.ip="192.168.10.1",.mask="255.255.255.0",.gateway="192.168.10.1",.dns="192.168.10.1"};
    int rc=bk_wifi_ap_set_config(&cfg);
    if(!rc)rc=bk_netif_set_ip4_config(NETIF_IF_AP,&ip);
    if(!rc)rc=bk_wifi_ap_start();
    LOGI("OTA_AP rc=%d\r\n",rc);
    if(rc){ota_progress("WiFi unavailable");goto stop;}
    rtos_delay_milliseconds(900);
    struct sockaddr_in addr={.sin_family=AF_INET,.sin_port=htons(80)};
    addr.sin_addr.s_addr=inet_addr(ip.ip);
    int server=socket(AF_INET,SOCK_STREAM,0);
    if(server<0||bind(server,(struct sockaddr*)&addr,sizeof addr)||listen(server,2)){
        LOGE("OTA bind failed\r\n");ota_progress("HTTP unavailable");
        if(server>=0)close(server);
        bk_wifi_ap_stop();goto stop;
    }
    snprintf(note,sizeof note,"THEME   /   OTA 05\n\nWiFi   %s\nKey   %s\n\nhttp://%s/\nPIN   %s\n\nHold wheel to exit",cfg.ssid,cfg.password,ip.ip,pin);
    ota_progress(note);
    LOGI("OTA_HTTP_READY port=80\r\n");
    bool released=false;
    unsigned held=0;
    for(;;){
        if(bk_gpio_get_input(GPIO_43)){released=true;held=0;}
        else if(released&&++held>=3){
            close(server);bk_wifi_ap_stop();bk_reboot();return;
        }
        fd_set set;FD_ZERO(&set);FD_SET(server,&set);
        struct timeval delay={0,100000};
        int ready=select(server+1,&set,NULL,NULL,&delay);
        if(ready<0){rtos_delay_milliseconds(100);continue;}
        if(!ready)continue;
        int fd=accept(server,NULL,NULL);
        if(fd<0){rtos_delay_milliseconds(100);continue;}
        bool done=ota_client(fd,pin);
        close(fd);
        if(done)break;
        ota_progress(note);
    }
    close(server);ota_progress("Verified\nRestarting...\nKeep power on");
    rtos_delay_milliseconds(2000);bk_wifi_ap_stop();bk_reboot();
stop:
    rtos_delete_thread(NULL);
}
static void ota_start(void){
    lv_vendor_disp_lock();
    lv_obj_t *screen=lv_screen_active();
    lv_obj_set_style_bg_color(screen,lv_color_hex(0x042338),0);
    lv_obj_t *ring=lv_obj_create(screen);
    lv_obj_remove_style_all(ring);
    lv_obj_set_size(ring,344,344);lv_obj_center(ring);
    lv_obj_set_style_radius(ring,LV_RADIUS_CIRCLE,0);
    lv_obj_set_style_border_color(ring,lv_color_hex(0x20d7b7),0);
    lv_obj_set_style_border_width(ring,4,0);
    ota_label=lv_label_create(screen);
    lv_obj_set_style_text_font(ota_label,&lv_font_montserrat_14,0);
    lv_obj_set_style_text_color(ota_label,lv_color_hex(0x90ffe3),0);
    lv_obj_set_style_text_align(ota_label,LV_TEXT_ALIGN_CENTER,0);
    lv_vendor_disp_unlock();
    ota_progress("THEME\nStarting WiFi...");
    if(rtos_create_thread(NULL,BEKEN_DEFAULT_WORKER_PRIORITY,"ota_http",ota_worker,12288,NULL)!=BK_OK)
        ota_progress("No worker memory");
}
