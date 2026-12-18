// Optional AP-side service. The SDK forwards Wi-Fi operations to CPU0.
#include "bms_spi_nor.h"
#ifdef DASHBOARD_NATIVE
#include "theme_engine/native_store.h"
#else
#include "theme_engine/theme_slots.h"
#endif
#include "theme_engine/theme_http.h"
#include "theme_web.inc"
#include <modules/wifi.h>
#include <components/netif.h>
#include <driver/trng.h>
#include <lwip/sockets.h>
#include <lwip/inet.h>

extern bool theme_pause_reader(bool);
extern int theme_bus_state(void);
#ifndef DASHBOARD_NATIVE
static wifi_bank bank;
static bool bank_known;
#endif
static bool recovery;
static _Atomic unsigned wifi_busy,wifi_cancel;
static lv_obj_t *wifi_panel,*wifi_label;
static uint32_t wifi_start;
static char wifi_pin[7];

// PCB1_2 uses an active-low wheel switch with an external pull-up.
// Check before touching any user resources. Normal wheel scanning starts later.
static bool recovery_pressed(void){
    const gpio_config_t input={.io_mode=GPIO_INPUT_ENABLE,.pull_mode=GPIO_PULL_DISABLE,
                               .func_mode=GPIO_SECOND_FUNC_DISABLE};
    if(gpio_dev_unmap(GPIO_43)||bk_gpio_set_config(GPIO_43,&input))return false;
    for(int i=0;i<12;i++){
        if(bk_gpio_get_input(GPIO_43))return false;
        rtos_delay_milliseconds(10);
    }
    return true;
}
#ifndef DASHBOARD_NATIVE
static bool read_theme_bank(void){
    uint32_t capacity=0;
    if(bms_spi_nor_open(BMS_SPI_NOR_DEFAULT_CLOCK_HZ,&capacity))return false;
    if(capacity==0x1000000&&!bms_spi_nor_set_clock(6500000)){
        uint8_t *ram=psram_malloc(WIFI_MAX);
        if(ram){
            bank_known=slot_scan(&bank,ram);
            if(!theme_ready())psram_free(ram);
        }
    }
    bms_spi_nor_close();
    return bank_known&&!bank.damaged;
}
static bool write_theme_bank(const uint8_t *data,unsigned n){
    if(!bank_known||wifi_cancel)return false;
    int bus=recovery||theme_ready()?0:theme_bus_state();
    if(bus<0)return false;
    if(bus&&!theme_pause_reader(true))return false;
    uint32_t capacity=0;
    bool opened=!bus&&!bms_spi_nor_open(BMS_SPI_NOR_DEFAULT_CLOCK_HZ,&capacity);
    bool ok=(bus||(opened&&capacity==0x1000000&&!bms_spi_nor_set_clock(6500000)))&&
        slot_install(&bank,data,n);
    if(opened)bms_spi_nor_close();
    if(bus)theme_pause_reader(false);
    return ok;
}
#endif
static void wifi_message(const char *message){
    lv_vendor_disp_lock();
    lv_label_set_text(wifi_label,message);
    lv_vendor_disp_unlock();
}
static bool wifi_active(void){
    return !wifi_cancel&&(uint32_t)(rtos_get_time()-wifi_start)<300000;
}
static int wifi_wait(int fd,int seconds,bool sending){
    fd_set fds;
    FD_ZERO(&fds);FD_SET(fd,&fds);
    struct timeval timeout={seconds,0};
    return select(fd+1,sending?NULL:&fds,sending?&fds:NULL,NULL,&timeout);
}
#ifdef DASHBOARD_NATIVE
#include "native_update.inc"
#endif
#include "theme_engine/theme_client.inc"
static void wifi_worker(beken_thread_arg_t arg){
    (void)arg;
#ifndef DASHBOARD_NATIVE
    if(recovery&&!bank_known){
        read_theme_bank();
        if(!bank_known){
            wifi_message("Check U2 Flash\n16 MiB required");
            rtos_delay_milliseconds(2000);
            lv_vendor_disp_lock();
            lv_obj_delete(wifi_panel);wifi_busy=0;
            lv_vendor_disp_unlock();
            rtos_delete_thread(NULL);
            return;
        }
    }
#endif
    int server=-1;
    bool started=false,done=false;
    char note[192];
    wifi_ap_config_t cfg=WIFI_DEFAULT_AP_CONFIG();
    snprintf((char*)cfg.ssid,sizeof cfg.ssid,"BK7258-%04X",(unsigned)bk_rand()&65535);
    snprintf((char*)cfg.password,sizeof cfg.password,"%06u%06u",
        (unsigned)bk_rand()%1000000,(unsigned)bk_rand()%1000000);
    snprintf(wifi_pin,sizeof wifi_pin,"%06u",(unsigned)bk_rand()%1000000);
    cfg.channel=6;cfg.max_con=1;
    netif_ip4_config_t ip={.ip="192.168.10.1",.mask="255.255.255.0",
                           .gateway="192.168.10.1",.dns="192.168.10.1"};
    if(bk_wifi_ap_set_config(&cfg)||bk_netif_set_ip4_config(NETIF_IF_AP,&ip)||bk_wifi_ap_start())goto fail;
    started=true;
    struct sockaddr_in addr={.sin_family=AF_INET,.sin_port=htons(80)};
    addr.sin_addr.s_addr=inet_addr(ip.ip);
    server=socket(AF_INET,SOCK_STREAM,0);
    if(server<0||bind(server,(struct sockaddr*)&addr,sizeof addr)||listen(server,2))goto fail;
    snprintf(note,sizeof note,"WiFi   %s\nKey   %s\n\nhttp://%s/\nPIN   %s\n\nHold to close",cfg.ssid,cfg.password,ip.ip,wifi_pin);
    wifi_start=rtos_get_time();
    wifi_message(note);
    while(wifi_active()){
        int ready=wifi_wait(server,1,false);
        if(ready<0)goto fail;
        if(!ready)continue;
        int fd=accept(server,NULL,NULL);
        if(fd<0)continue;
        done=wifi_client(fd);
        close(fd);
#ifdef DASHBOARD_NATIVE
        if(native_dirty)break;
#endif
        if(done)break;
        wifi_message(note);
        rtos_delay_milliseconds(150);
    }
    goto cleanup;
fail:
    wifi_message("WiFi unavailable");
    rtos_delay_milliseconds(2200);
cleanup:
    if(server>=0)close(server);
    if(done){
        wifi_message("Verified\nRestarting...");
        rtos_delay_milliseconds(1800);
    }
#ifdef DASHBOARD_NATIVE
    if(native_dirty&&!done){
        wifi_message("Update failed\nStarting basic UI");
        rtos_delay_milliseconds(2200);
        done=true;
    }
#endif
    if(started)bk_wifi_ap_stop();
    if(done)bk_reboot();
    lv_vendor_disp_lock();
    lv_obj_delete(wifi_panel);
    wifi_busy=0;
    lv_vendor_disp_unlock();
    rtos_delete_thread(NULL);
}
static lv_obj_t *plain_panel(lv_obj_t *parent){
    lv_obj_t *obj=lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj,360,360);
    lv_obj_remove_flag(obj,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(obj,lv_color_black(),0);
    lv_obj_set_style_bg_opa(obj,LV_OPA_COVER,0);
    lv_obj_set_style_text_color(obj,lv_color_white(),0);
    lv_obj_set_style_text_align(obj,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_set_style_text_font(obj,&lv_font_montserrat_14,0);
    return obj;
}
// Called with LVGL locked, only by physical menu selection or recovery wheel.
void theme_wifi_request(void){
    if(wifi_busy||(motor_bound&&(!motor.motion_valid||motor.rpm)))return;
    wifi_cancel=0;wifi_busy=1;
    wifi_panel=plain_panel(lv_layer_top());
    wifi_label=lv_label_create(wifi_panel);
    lv_label_set_text(wifi_label,"Starting WiFi...");
    lv_obj_center(wifi_label);
    if(rtos_create_thread(NULL,BEKEN_DEFAULT_WORKER_PRIORITY,"theme_http",wifi_worker,8192,NULL)!=BK_OK){
        lv_obj_delete(wifi_panel);wifi_busy=0;
    }
}
static lv_obj_t *safe_speed,*safe_power;
static void safe_timer(lv_timer_t *timer){
    (void)timer;
    bms_ble_snapshot_t info;
    char text[80];
    if(fd_ble_take(&info)){
        motor=info.motor;motor_bound=info.has_binding;
        if(motor_bound&&(!motor.motion_valid||motor.rpm))wifi_cancel=1;
        if(motor_bound&&motor.motion_valid)
            snprintf(text,sizeof text,"%d",(int)dashboard_kmh_from_rpm(motor.rpm));
        else strcpy(text,"--");
        lv_label_set_text(safe_speed,text);
    }
    if(bms_ble_take(&info)){
        if(info.has_binding&&info.sample.count){
            int a=info.sample.deciamps;
            snprintf(text,sizeof text,"%u.%u V     %s%d.%d A",
                (unsigned)info.sample.pack_mv/1000,(unsigned)info.sample.pack_mv/100%10,
                a<0?"-":"",abs(a)/10,abs(a)%10);
        }else strcpy(text,"-- V      -- A");
        lv_label_set_text(safe_power,text);
    }
}
static void safe_press(unsigned duration){
    if(wifi_busy){if(duration>=700)wifi_cancel=1;return;}
    if(duration>=700){
        lv_vendor_disp_lock();theme_wifi_request();lv_vendor_disp_unlock();
    }
}
static void safe_step(int step){(void)step;}
static lv_obj_t *safe_line(lv_obj_t *root,int y,const char *s){
    lv_obj_t *l=lv_label_create(root);lv_label_set_text(l,s);
    lv_obj_align(l,LV_ALIGN_CENTER,0,y);
    return l;
}
static void safe_start(void){
    recovery=true;
    lv_vendor_disp_lock();
    lv_obj_t *root=plain_panel(lv_layer_top());
    safe_line(root,-99,"BASIC   /   RECOVERY");
    safe_speed=safe_line(root,-40,"--");
    lv_obj_set_style_text_font(safe_speed,&lv_font_montserrat_48,0);
    safe_line(root,0,"km/h");
    safe_power=safe_line(root,42,"-- V      -- A");
    safe_line(root,99,"Hold wheel for WiFi");
    lv_vendor_disp_unlock();
    bms_ble_start();
    lv_vendor_disp_lock();lv_timer_create(safe_timer,200,NULL);lv_vendor_disp_unlock();
    wheel_set_press_callback(safe_press);wheel_input_start(safe_step);
}
