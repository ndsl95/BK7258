// Run the real staging, range and U2 verification code against memory.
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
static uint8_t flash[0x800000], nor[0x1000000];
static int bk_flash_read_bytes(unsigned addr,uint8_t *p,unsigned n){
    assert(addr+n<=0x4fd000);
    memcpy(p,flash+addr,n);
    return 0;
}
static int bms_spi_nor_read(unsigned addr,uint8_t *p,unsigned n){
    assert(addr+n<=sizeof nor);
    memcpy(p,nor+addr,n);
    return 0;
}
static int bms_spi_nor_erase_image_sector(unsigned addr){
    assert(!(addr&4095)&&((addr>=0x600000&&addr<0x681000)||(addr>=0x800000&&addr<0xea3000)));
    memset(nor+addr,255,4096);
    return 0;
}
static int bms_spi_nor_program_page(unsigned addr,const void *p,unsigned n){
    assert(n==256&&!(addr&255));
    memcpy(nor+addr,p,n);
    return 0;
}
#define bms_spi_nor_wait_ready() 0
#define bms_spi_nor_set_clock(hz) 0
#define rtos_delay_milliseconds(ms) ((void)0)
#define BK_LOGI(...) ((void)0)
#include "serial_bridge.c"

int receive(const uint8_t *block,unsigned size){
    stage_header h;
    if(size<4096||size>STAGE_MAX+4096)return 0;
    memcpy(&h,block,sizeof h);
    if(!stage_valid(&h)||size<4096+h.size)return 0;
    memcpy(flash+STAGE_ADDR,block,size);
    u2=(u2_stats){.hz=6500000};
    return install(&h) && !memcmp(nor+h.addr,block+4096,h.size);
}
