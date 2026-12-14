#!/bin/bash
# Exercise the production preference worker against a byte-addressed mock U10.
set -eu
cd "$(dirname "$0")"
wd=$(mktemp -d)
trap 'rm -rf -- "$wd"' EXIT
mkdir -p "$wd"/{components,os,driver}
printf '#define BK_LOGI(...) ((void)0)\n' > "$wd/components/system.h"
printf '#define rtos_delay_milliseconds(n) ((void)0)\n' > "$wd/os/os.h"
printf '#define bk_delay_us(n) ((void)0)\n' > "$wd/bk_misc.h"
cat > "$wd/driver/i2c.h" <<'EOF'
#pragma once
#include <stdint.h>
#include <string.h>
#include <assert.h>
typedef int bk_err_t;
enum {BK_OK=0, I2C_ID_0=0, I2C_MEM_ADDR_SIZE_8BIT=1};
typedef struct {unsigned dev_addr, mem_addr, mem_addr_size; uint8_t *data; unsigned data_size, timeout_ms;} i2c_mem_param_t;
static uint8_t bank[256];
static unsigned writes;
static int fail;
static int bk_i2c_is_bus_busy(int bus){return 0;}
static int access_slot(const i2c_mem_param_t *p,int write){
    assert(p->dev_addr==0x55 && p->data_size==8 && p->mem_addr<=48 && p->mem_addr%16==0);
    if(fail==2|| (write&&fail==1))return -1;
    if(write){
        writes++;
        memcpy(bank+p->mem_addr,p->data,fail==3?6:8);
    }else memcpy(p->data,bank+p->mem_addr,8);
    return 0;
}
#define bk_i2c_memory_write(bus,p) access_slot(p,1)
#define bk_i2c_memory_read(bus,p) access_slot(p,0)
EOF
cat > "$wd/test.c" <<'EOF'
#include <stdio.h>
#include "display_pref.c"
static preference_t initial_display,initial_vent;
static void reboot(void){
    display=initial_display; vent=initial_vent;fail=0;
    display_pref_load();
}
int main(void){
    initial_display=display;initial_vent=vent;
    memset(bank,255,sizeof(bank));
    uint8_t legacy[]={ 'D','S','P','1',11,1,244,254 };
    memcpy(bank+16,legacy,8);
    reboot();assert(display_soc() && vent_speed()==75 && writes==0);
    vent_choose(17);vent_choose(77);vent_choose(145);
    display_pref_flush();assert(!writes && vent_speed()==75);
    vent_choose(100);assert(vent_save_state()==PREF_PENDING);
    display_pref_flush();assert(vent_save_state()==PREF_SAVED && writes==1);
    assert(!memcmp(legacy,bank+16,8));reboot();assert(vent_speed()==100 && display_soc());
    vent_choose(100);display_pref_flush();assert(writes==1);
    display_choose(false);vent_choose(95);display_pref_flush();
    reboot();assert(vent_speed()==95 && !display_soc());
    bank[48+7]^=1;reboot();assert(vent_speed()==100);
    for(int mode=1;mode<=3;mode++){
        fail=mode;vent_choose(90);display_pref_flush();
        assert(vent_save_state()==PREF_RAM && vent_speed()==90);
        reboot();assert(vent_speed()==100);
    }
    for(int i=0;i<300;i++){
        unsigned value=30+5*(i%23);
        vent_choose(value);display_pref_flush();reboot();
        assert(vent_speed()==value&&!display_soc());
    }
    memset(bank+32,0x44,32);reboot();vent_choose(120);display_pref_flush();
    assert(vent_save_state()==PREF_RAM);
    for(int i=32;i<64;i++)assert(bank[i]==0x44);
    memset(bank+32,255,32);vent_choose(120);display_pref_flush();
    vent=initial_vent;vent_choose(80);display_pref_load();
    assert(vent_speed()==80 && vent_save_state()==PREF_PENDING);
    display_pref_flush();reboot();assert(vent_speed()==80);
    puts("PASS legacy SOC, 75 default, save/reload, bad records, RAM fallback, interrupted writes, 300 saves, foreign slots and early edit");
}
EOF
gcc -std=c11 -O2 -Wall -Werror -DDASHBOARD_PCB1_2 -DDASHBOARD_KAIFENG -I"$wd" -I../../code/projects/wb5e_lvgl/ap "$wd/test.c" -o "$wd/test"
"$wd/test"
