"""Compile the actual preference implementation against an in-memory U10."""
from pathlib import Path
from tempfile import TemporaryDirectory
from subprocess import run
ap=Path(__file__).resolve().parents[3]/'code/projects/wb5e_lvgl/ap'
with TemporaryDirectory() as temp:
    d=Path(temp)
    for f in ['driver/i2c.h','os/os.h','components/system.h','bk_misc.h']:
        (d/f).parent.mkdir(exist_ok=True)
        (d/f).touch()
    (d/'test.c').write_text(r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#define DASHBOARD_KAIFENG
#define DASHBOARD_STARRY_FIVE
#define DASHBOARD_PCB1_2
#define BK_LOGI(...)
#define BK_OK 0
#define I2C_ID_0 0
#define I2C_MEM_ADDR_SIZE_8BIT 1
#define bk_i2c_is_bus_busy(x) 0
#define bk_delay_us(x)
#define rtos_delay_milliseconds(x)
typedef int bk_err_t;
typedef struct {int dev_addr,mem_addr,mem_addr_size; uint8_t *data;int data_size,timeout_ms;} i2c_mem_param_t;
static uint8_t bank[256];
static int writes;
static int access_slot(const i2c_mem_param_t *p,int write){
 assert(p->dev_addr==0x55 && p->mem_addr<=0xb0 && p->mem_addr%16==0 && p->data_size==8);
 if(write){writes++;memcpy(bank+p->mem_addr,p->data,8);}
 else memcpy(p->data,bank+p->mem_addr,8);
 return 0;
}
#define bk_i2c_memory_write(id,p) access_slot(p,1)
#define bk_i2c_memory_read(id,p) access_slot(p,0)
#include "display_pref.c"
int main(void){
 memset(bank,255,sizeof bank);
 preference_t old_light=brightness,old_sens=sensitivity,old_vent=vent,old_display=display;
 display_pref_load();assert(star_light()==STAR_LIGHT_AUTO&&!display_soc()&&vent_speed()==75);
 assert(star_light_sensitivity()==STAR_LIGHT_SENS_DEFAULT);
 star_light_choose(8);star_light_choose(93);star_light_choose(105);
 display_pref_flush();assert(!writes);
 star_light_choose(10);display_choose(true);vent_choose(130);
 assert(star_light_state()==PREF_PENDING);
 display_pref_flush();assert(writes==3&&star_light_state()==PREF_SAVED);
 star_light_choose(100);display_pref_flush();assert(writes==4);
 brightness=old_light;vent=old_vent;display=old_display;display_pref_load();
 assert(star_light()==100&&vent_speed()==130&&display_soc());
 bank[0x57]^=1;
 brightness=old_light;display_pref_load();assert(star_light()==10);
 memcpy(bank+0x50,"USED",4);
 star_light_choose(90);display_pref_flush();
 assert(star_light_state()==PREF_RAM&&star_light()==90&&writes==4&&!memcmp(bank+0x50,"USED",4));
 star_light_sensitivity_choose(STAR_LIGHT_SENS_MAX+1);display_pref_flush();assert(writes==4);
 star_light_sensitivity_choose(0);display_pref_flush();
 assert(star_light_sensitivity_state()==PREF_SAVED&&writes==5&&!memcmp(bank+0xa0,"SNS1",4));
 star_light_sensitivity_choose(STAR_LIGHT_SENS_MAX);display_pref_flush();assert(writes==6);
 sensitivity=old_sens;display_pref_load();assert(star_light_sensitivity()==STAR_LIGHT_SENS_MAX);
 bank[0xb7]^=1;sensitivity=old_sens;display_pref_load();assert(star_light_sensitivity()==0);
 assert(!memcmp(bank+0x50,"USED",4));
 puts("PASS U10 simulated reload, ranges, corruption recovery and foreign data protection");
}
''')
    run(['cc','-std=c11','-I',d,'-I',ap,d/'test.c','-o',d/'test'],check=True)
    run([d/'test'],check=True)
