// Compile the production theme journal with simulated sectors.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef int flash_protect_type_t;
#define FLASH_PROTECT_NONE 0
#define LOGI(...) do { if(0)printf(__VA_ARGS__); } while(0)
static unsigned char memory[8192];
static int resets,fail;
static void bk_reboot(void){resets++;}
static int bk_flash_get_protect_type(void){return 1;}
static int bk_flash_set_protect_type(int p){(void)p;return 0;}
static unsigned index_of(unsigned addr){
    assert(addr==0x4fd000||addr==0x4fe000);
    return addr-0x4fd000;
}
static int bk_flash_read_bytes(unsigned addr,uint8_t *p,unsigned n){
    memcpy(p,memory+index_of(addr),n);return 0;
}
static int bk_flash_erase_sector(unsigned addr){
    memset(memory+index_of(addr),255,4096);return 0;
}
static int bk_flash_write_bytes(unsigned addr,uint8_t *p,unsigned n){
    memcpy(memory+index_of(addr),p,fail?5:n);return fail;
}
typedef void *beken_thread_arg_t;
static unsigned now;
static unsigned rtos_get_time(void){return now;}
static void rtos_delay_milliseconds(unsigned ms){now+=ms;}
static void rtos_delete_thread(void *p){(void)p;}
#include "whole_ota/choice.inc"
static bool boot(void){
    restarting=0;health=TH_LOADING;now=0;
    memset(&current,0,sizeof current);active_slot=0;
    return choice_boot();
}
int main(void){
    (void)theme_monitor;
    memset(memory,0x57,sizeof memory);
    assert(!boot()&&theme_is_basic()&&!theme_installed());
    assert(!theme_restart(THEME_STAR)&&!resets);
    assert(theme_restart(THEME_WIFI)&&boot()&&!boot()&&theme_is_basic());
    assert(choice_save(5));
#ifdef OTA_BASIC
    assert(!boot()&&theme_is_basic()&&!theme_installed());
#else
    assert(!boot()&&theme_installed()&&!theme_is_basic());
    assert(theme_restart(THEME_WIFI)&&boot()&&!boot()&&!theme_is_basic());
    assert(theme_restart(THEME_MONO)&&!boot()&&theme_is_basic()&&theme_installed());
    fail=1;
    assert(!theme_restart(THEME_STAR)&&!boot()&&theme_is_basic()&&theme_installed());
    fail=0;
    assert(theme_restart(THEME_STAR)&&!boot()&&!theme_is_basic());
    theme_report(TH_LOADED);
    theme_report(TH_TIMEOUT);
    assert(health==TH_LOADED);
    theme_report(TH_PASSED);
    theme_monitor(NULL);
    assert(!boot()&&!theme_is_basic());
    for(unsigned code=TH_SPLASH;code<=TH_TIMEOUT;code++){
        assert(choice_save(5)&&!boot()&&!theme_is_basic());
        int before=resets;
        if(code==TH_PIXELS)theme_report(TH_LOADED);
        if(code!=TH_TIMEOUT)theme_report((enum theme_health)code);
        theme_monitor(NULL);
        if(code==TH_TIMEOUT)assert(now>=THEME_BOOT_LIMIT_MS);
        assert(resets==before+1);
        assert(!boot()&&theme_is_basic()&&!theme_installed());
        theme_fallback(code);
        assert(resets==before+1);
    }
    assert(choice_save(5)&&!boot());
    int before=resets;
    fail=1;
    theme_report(TH_ANIMATION);theme_monitor(NULL);
    assert(resets==before&&!boot()&&!theme_is_basic());
    fail=0;
    puts("PASS theme check: loader errors, frame mismatch, timeout, failed journal and no reboot loop");
#endif
    puts("PASS theme selection, restart, maintenance and recovery");
}
