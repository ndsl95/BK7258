#include "choice.h"
// Two independent erase sectors within usr_config. Keep the previous valid
// record until the new selection has been read back.
typedef struct { uint32_t magic,seq,flags,check; } theme_record;
static theme_record current;
static unsigned active_slot;
static bool basic_mode=true;
bool theme_is_basic(void){return basic_mode;}
bool theme_installed(void){return (current.flags&4)!=0;}
static uint32_t record_check(theme_record r){
    return ~(r.magic^r.seq^(r.flags*0x9e3779b9u));
}
static bool record_valid(theme_record r){
    return r.magic==0x344d4854 && r.flags<8 && r.flags!=3 &&
           r.flags!=1 && r.check==record_check(r);
}
static unsigned record_addr(unsigned i){return 0x4fd000+i*4096;}
static bool choice_save(unsigned flags){
    unsigned slot=active_slot^1;
    theme_record next={0x344d4854,current.seq+1,flags,0},verify;
    next.check=record_check(next);
    unsigned addr=record_addr(slot);
    flash_protect_type_t prev=bk_flash_get_protect_type();
    bool ok=record_valid(next)&&!bk_flash_set_protect_type(FLASH_PROTECT_NONE)&&
        !bk_flash_erase_sector(addr)&&!bk_flash_write_bytes(addr,(uint8_t*)&next,sizeof next)&&
        !bk_flash_read_bytes(addr,(uint8_t*)&verify,sizeof verify)&&!memcmp(&verify,&next,sizeof next);
    bk_flash_set_protect_type(prev);
    if(ok){current=next;active_slot=slot;}
    LOGI("THEME_SAVE flags=%u ok=%u\r\n",flags,(unsigned)ok);
    return ok;
}
static bool choice_boot(void){
    for(unsigned i=0;i<2;i++){
        theme_record r;
        if(!bk_flash_read_bytes(record_addr(i),(uint8_t*)&r,sizeof r)&&record_valid(r)&&
           (!current.magic||(int32_t)(r.seq-current.seq)>0)){current=r;active_slot=i;}
    }
#ifdef OTA_BASIC
    // Factory app never exposes the pending theme if bootloader installation fails.
    current.flags&=2;
#endif
    basic_mode=!(current.flags&1);
    LOGI("THEME_BOOT basic=%u installed=%u wifi=%u\r\n",basic_mode,theme_installed(),!!(current.flags&2));
    if(current.flags&2)return choice_save(current.flags&~2u);
    return false;
}
#include "health.inc"
bool theme_restart(unsigned mode){
    if(mode>THEME_WIFI||(mode==THEME_STAR&&!theme_installed()))return false;
    unsigned flags=mode==THEME_WIFI?(current.flags|2u):((current.flags&4u)|mode);
    if(!claim_restart())return false;
    if(!choice_save(flags)){
        __atomic_store_n(&restarting,0,__ATOMIC_RELEASE);
        return false;
    }
    bk_reboot();
    return true;
}
