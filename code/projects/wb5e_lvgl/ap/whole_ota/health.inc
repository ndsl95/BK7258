#include "health.h"
static unsigned health;
static unsigned restarting;
static bool claim_restart(void){
    return !__atomic_exchange_n(&restarting,1,__ATOMIC_ACQ_REL);
}
void theme_report(enum theme_health result){
    if(theme_is_basic())return;
    unsigned state=__atomic_load_n(&health,__ATOMIC_ACQUIRE);
    while(state<TH_PASSED){
        if(result==TH_TIMEOUT&&state!=TH_LOADING)return;
        if(__atomic_compare_exchange_n(&health,&state,(unsigned)result,0,
                                       __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
    }
}
// Run outside LVGL and SPI locks. Never reboot into the same broken selection.
static void theme_fallback(unsigned reason){
    if(theme_is_basic()||!claim_restart())return;
    LOGI("THEME_CHECK failed=%u\r\n",reason);
    for(int i=0;i<3;i++){
        if(choice_save(0)){
            LOGI("THEME_FALLBACK BASIC\r\n");
            rtos_delay_milliseconds(80);
            bk_reboot();
            return;
        }
        rtos_delay_milliseconds(100);
    }
    LOGI("THEME_FALLBACK save failed, reboot suppressed\r\n");
    __atomic_store_n(&restarting,0,__ATOMIC_RELEASE);
}
static void theme_monitor(beken_thread_arg_t arg){
    (void)arg;
    unsigned start=rtos_get_time();
    for(;;){
        unsigned elapsed=(unsigned)rtos_get_time()-start;
        if(elapsed>=THEME_BOOT_LIMIT_MS)theme_report(TH_TIMEOUT);
        unsigned state=__atomic_load_n(&health,__ATOMIC_ACQUIRE);
        if(state>TH_PASSED){theme_fallback(state);break;}
        if(state==TH_PASSED){LOGI("THEME_CHECK ok ms=%u\r\n",elapsed);break;}
        rtos_delay_milliseconds(100);
    }
    rtos_delete_thread(NULL);
}
