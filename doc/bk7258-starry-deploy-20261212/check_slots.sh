#!/bin/bash
# Host test for the actual installer sector loop. No serial or hardware access.
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/check.c" "$tmp/check"; rmdir "$tmp"' EXIT
{
cat <<'EOF'
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#define BK_OK 0
#define BK_FAIL -1
#define BMS_SPI_NOR_PAGE_SIZE 256u
#define BK_RETURN_ON_ERR(expr) do { if ((expr)!=0) return BK_FAIL; } while(0)
typedef int bk_err_t;
static uint8_t flash[0x800000],expected[0x800000],src[543552];
static int mismatch;
static int bms_spi_nor_read(uint32_t addr,void *dst,size_t n) {
    assert(n<=2048 && addr+n<=sizeof(flash));
    memcpy(dst,flash+addr,n);
    if (mismatch && --mismatch == 0) ((uint8_t *)dst)[2]^=1;
    return BK_OK;
}
static int bms_spi_nor_erase_image_sector(uint32_t addr) {
    assert(!(addr&4095));
    assert((addr>=0x600000 && addr<0x685000) || (addr>=0x700000 && addr<0x720000));
    memset(flash+addr,255,4096); return 0;
}
static int bms_spi_nor_program_page(uint32_t addr, const void *data,size_t n) {
    assert(n==256 && !(addr&255));
    for (size_t i=0;i<n;i++) flash[addr+i]&=((uint8_t*)data)[i];
    return 0;
}
EOF
sed -n '/^static uint8_t sector/,/^#else/{ /^#else/!p; }' ../../code/projects/bk7258_bms_nor_install/ap/ap_main.c
cat <<'EOF'
static void test(uint32_t address,unsigned size,const char *orig,const char *starry) {
    FILE *f=fopen(orig,"rb"); assert(f && fread(flash+address,1,size,f)==size); fclose(f);
    f=fopen(starry,"rb"); assert(f && fread(src,1,size,f)==size); fclose(f);
    memcpy(expected,flash,sizeof(flash));
    unsigned pages=0;
    assert(!check_slot(address,src));
    assert(check_slot(0x690000,src)!=0);
    mismatch=2;
    assert(replace_image(address,src,size,&pages)!=0);
    assert(!pages && !memcmp(flash,expected,sizeof(flash)));
    memcpy(expected+address,src,size);
    assert(!replace_image(address,src,size,&pages));
    assert(!memcmp(flash,expected,sizeof(flash)));
    printf("PASS %06x, %u writes, all other bytes preserved\n",address,pages);
    pages=0;
    assert(!replace_image(address,src,size,&pages) && !pages);
    printf("PASS %06x, second installation skipped\n",address);
}
int main(void) {
    memset(flash,0xa5,sizeof(flash));
    test(0x600000,543552,"../../firmware/hyperx_dashboard_assets.bin","../bk7258-starry-night-20261212/nor/hyperx_dashboard_assets.bin");
    test(0x700000,130656,"../../firmware/bms_backdrop_assets.bin","../bk7258-starry-night-20261212/nor/bms_backdrop_assets.bin");
    return 0;
}
EOF
} > "$tmp/check.c"
gcc -O2 -Wall -Werror "$tmp/check.c" -o "$tmp/check"
"$tmp/check"
