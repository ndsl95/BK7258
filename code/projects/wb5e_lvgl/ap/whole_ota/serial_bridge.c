// Temporary program only. No host-supplied address can target unrelated U2 areas.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifndef SERIAL_HOST_TEST
#include <bk_private/bk_init.h>
#include <components/system.h>
#include <os/os.h>
#include <driver/flash.h>
#include "bms_spi_nor.h"
#endif
#include "serial_stage.h"
#define LOGI(...) BK_LOGI("stage",__VA_ARGS__)
enum { BASE_BYTES=526880, ANIM_BYTES=6955944 };
static uint8_t original[4096] __attribute__((aligned(32)));
static uint8_t updated[4096] __attribute__((aligned(32)));
static uint8_t data[4096] __attribute__((aligned(32)));
static void ota_progress(const char *s){(void)s;}
#include "u2_retry.h"

static bool install(const stage_header *h){
    uint32_t crc=0;
    // Validate the complete staged data before erasing any sector.
    for(unsigned pass=0;pass<2;pass++){
        crc=0;
        for(unsigned i=0;i<h->size;i+=4096){
            unsigned n=h->size-i>4096?4096:h->size-i;
            if(bk_flash_read_bytes(STAGE_ADDR+4096+i,data,n))return false;
            crc=stage_crc(crc,data,n);
            if(pass&&!u2_sector(h->addr+i,data,n))return false;
            if(!(i%65536))rtos_delay_milliseconds(1);
        }
        if(crc!=h->crc)return false;
    }
    // Fresh read of the whole range detects any skipped or incorrectly written page.
    crc=0;
    for(unsigned i=0;i<h->size;i+=2048){
        unsigned n=h->size-i>2048?2048:h->size-i;
        if(bms_spi_nor_read(h->addr+i,data,n))return false;
        crc=stage_crc(crc,data,n);
    }
    return crc==h->crc;
}
#ifndef SERIAL_HOST_TEST
static void task(beken_thread_arg_t arg){
    (void)arg;
    stage_header h={0};
    uint32_t cap=0;
    bool ok=false;
    u2.hz=6500000;
    if(!bk_flash_read_bytes(STAGE_ADDR,(uint8_t *)&h,sizeof h)&&stage_valid(&h)&&
       !bms_spi_nor_open(u2.hz,&cap)){
        if(cap==0x1000000){
            for(unsigned i=0;i<3&&!ok;i++){
                if(i){
                    u2.hz=1000000;
                    if(bms_spi_nor_set_clock(u2.hz))break;
                }
                ok=install(&h);
                if(u2.failed)break;
            }
        }
        bms_spi_nor_close();
    }
    for(;;){
        LOGI("SERIAL_U2 %s %x %u %08x\r\n",ok?"PASS":"FAIL",h.addr,h.size,h.crc);
        rtos_delay_milliseconds(1200);
    }
}
int main(void){
    bk_init();
    if(rtos_core0_create_thread(NULL,BEKEN_DEFAULT_WORKER_PRIORITY,"stage",task,6144,NULL)!=BK_OK)
        LOGI("SERIAL_U2 FAIL task\r\n");
    return 0;
}
#endif
