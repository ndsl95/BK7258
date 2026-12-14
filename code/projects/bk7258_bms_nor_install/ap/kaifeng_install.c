/* Install only the selected theme in the PCB1_2 image slot. */
#include <stdbool.h>
#include <bk_private/bk_init.h>
#include <components/system.h>
#include <os/os.h>
#include <string.h>
#include "bms_spi_nor.h"
#define KF_INSTALLER
#include "kaifeng_nor_pack.h"

#define TAG "KF_INSTALL"
static const uint8_t image[] = {
#include "kaifeng_bytes.inc"
};
_Static_assert(sizeof(image) == KF_SIZE + 32 && KF_BASE == 0x600000 &&
               KF_BASE + sizeof(image) <= KF_END && KF_END == 0x685000, "Kaifeng slot");
enum { PAGE = BMS_SPI_NOR_PAGE_SIZE, SECTOR = 4096 };

static bool blank(const uint8_t *buf, size_t n)
{
    for (size_t i = 0; i < n; ++i)
        if (buf[i] != 0xff) return false;
    return true;
}

/* The image slot is exclusive to the installed theme. Reject unrecognized
 * headers and check every occupied page on a blank/partially written chip. */
static bk_err_t install(uint32_t capacity, unsigned *written)
{
    uint8_t buf[PAGE];
    uint32_t header[8];
    if (capacity < KF_END) return BK_ERR_PARAM;
    BK_RETURN_ON_ERR(bms_spi_nor_read(KF_BASE, header, sizeof(header)));
    bool known = header[1] == 1 &&
        ((!memcmp(header, "HXPI", 4) && header[3] == 543520) ||
         (!memcmp(header, "KFNR", 4) && header[2] <= KF_END - KF_BASE - 32 &&
          header[5] == 360 && header[6] == 456));
    if (!known && !blank((const uint8_t *)header, sizeof(header))) return BK_FAIL;
    enum { used = (sizeof(image) + SECTOR - 1) / SECTOR };
    bool update[used] = {0}, erase[used] = {0};
    for (unsigned pos = 0; pos < used * SECTOR; pos += PAGE) {
        size_t n = pos < sizeof(image) ? sizeof(image) - pos : 0;
        if (n > PAGE) n = PAGE;
        BK_RETURN_ON_ERR(bms_spi_nor_read(KF_BASE + pos, buf, PAGE));
        if ((!n || !memcmp(buf, image + pos, n)) && blank(buf + n, PAGE - n)) continue;
        update[pos / SECTOR] = true;
        if (!blank(buf, PAGE)) {
            if (!known) return BK_FAIL;
            erase[pos / SECTOR] = true;
        }
    }
    /* Replace only affected sectors. Program the header last, so interrupted
     * updates can never display unchecked artwork. */
    for (int i = used - 1; i >= 0; --i) {
        if (!update[i]) continue;
        if (erase[i]) {
            BK_RETURN_ON_ERR(bms_spi_nor_erase_image_sector(KF_BASE + i * SECTOR));
        }
        for (int j = SECTOR - PAGE; j >= 0; j -= PAGE) {
            unsigned pos = i * SECTOR + j;
            if (pos >= sizeof(image)) continue;
            size_t n = sizeof(image) - pos;
            if (n > PAGE) n = PAGE;
            BK_RETURN_ON_ERR(bms_spi_nor_read(KF_BASE + pos, buf, n));
            if (!memcmp(buf, image + pos, n)) continue;
            if (!blank(buf, n)) return BK_FAIL;
            BK_RETURN_ON_ERR(bms_spi_nor_program_page(KF_BASE + pos, image + pos, n));
            ++*written;
        }
    }
    for (unsigned pos = 0; pos < sizeof(image); pos += PAGE) {
        size_t n = sizeof(image) - pos;
        if (n > PAGE) n = PAGE;
        BK_RETURN_ON_ERR(bms_spi_nor_read(KF_BASE + pos, buf, n));
        if (memcmp(buf, image + pos, n)) return BK_FAIL;
    }
    return BK_OK;
}

static void task(beken_thread_arg_t arg)
{
    (void)arg;
    unsigned pages = 0;
    uint32_t capacity = 0;
    bk_err_t rc = bms_spi_nor_open(BMS_SPI_NOR_DEFAULT_CLOCK_HZ, &capacity);
    if (rc == BK_OK) {
        rc = install(capacity, &pages);
        bms_spi_nor_close();
    }
    for (;;) {
        BK_LOGI(TAG, "KF_NOR_VERIFY %s rc=%d pages=%u bytes=%u crc=%08x\r\n",
                rc == BK_OK ? "PASS" : "FAIL", rc, pages, KF_SIZE, KF_CRC);
        rtos_delay_milliseconds(3000);
    }
}

int main(void)
{
    bk_init();
    if (rtos_core0_create_thread(NULL, BEKEN_DEFAULT_WORKER_PRIORITY, "kf_install",
                                 task, 3072, NULL) != BK_OK)
        BK_LOGE(TAG, "KF_NOR_VERIFY FAIL task\r\n");
    return 0;
}
