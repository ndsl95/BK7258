#include "bms_spi_nor.h"

#include <components/system.h>
#include <driver/dma.h>
#include <driver/spi.h>
#include <os/os.h>
#include <string.h>

#ifdef DASHBOARD_BMS_NOR
#include "spi_ll.h"
#include "sys_driver.h"
#include "sys_hal.h"
#include "sys_ll.h"
#endif

#define NOR_SPI SPI_ID_0
#define NOR_READ_ID 0x9fu
#define NOR_READ_STATUS 0x05u
#define NOR_WRITE_ENABLE 0x06u
#define NOR_READ_DATA 0x03u
#define NOR_PROGRAM_PAGE 0x02u
#define NOR_BUSY 0x01u
#define NOR_WRITE_LATCH 0x02u

/* The AP background loader or the separate installer owns SPI0 and these buffers. */
static uint8_t tx[4 + BMS_SPI_NOR_READ_CHUNK] __attribute__((aligned(32)));
static uint8_t rx[sizeof(tx)] __attribute__((aligned(32)));
static uint32_t nor_capacity;

#ifdef DASHBOARD_BMS_NOR
/* N for 80 MHz with a 26 MHz reference, using the SDK APLL tuning scale
 * f = 26 MHz * N / (5 * 2^23). SPI0 divides APLL by twice clk_rate. */
#define NOR_APLL_CONFIG 0xc2a0ae86u
#define NOR_APLL_80MHZ_TUNE 0x87b13b14u
#define NOR_APLL_SPI_DIV 2u

static struct {
    uint32_t config;
    uint32_t tuning;
    bool active;
} nor_apll;

static void release_nor_apll(void)
{
    if (!nor_apll.active) return;

    sys_hal_spi_select_clock(NOR_SPI, SPI_CLK_XTAL);
    sys_drv_apll_en(0);
    sys_drv_apll_config_set(nor_apll.config);
    sys_drv_apll_cal_val_set(nor_apll.tuning);
    nor_apll.active = false;
}

static bk_err_t select_nor_20mhz(void)
{
    if (nor_apll.active) return BK_OK;
    if (!sys_ll_get_ana_reg5_pwdaudpll()) {
        BK_LOGW("BMS_SPI", "SPI0 20 MHz needs the idle APLL\r\n");
        return BK_ERR_BUSY;
    }

    nor_apll.config = sys_ll_get_ana_reg25_value();
    nor_apll.tuning = sys_ll_get_ana_reg26_value();
    nor_apll.active = true;
    sys_drv_apll_en(1);
    sys_drv_apll_cal_val_set(NOR_APLL_80MHZ_TUNE);
    sys_drv_apll_config_set(NOR_APLL_CONFIG);
    sys_drv_apll_spi_trigger_set(1);
    rtos_delay_milliseconds(1);
    sys_drv_apll_spi_trigger_set(0);

    spi_hw_t *const spi = (spi_hw_t *)SPI_LL_REG_BASE(NOR_SPI);
    spi_ll_set_clk_div(spi, NOR_APLL_SPI_DIV);
    sys_hal_spi_select_clock(NOR_SPI, SPI_CLK_APLL);
    const uint32_t source = sys_ll_get_cpu_26m_wdt_clk_div_clksel_spi0();
    const uint32_t divider = spi->ctrl.clk_rate;
    const uint32_t tuning = sys_ll_get_ana_reg26_value();
    if (source != SPI_CLK_APLL || divider != NOR_APLL_SPI_DIV || tuning != NOR_APLL_80MHZ_TUNE) {
        release_nor_apll();
        return BK_FAIL;
    }

    BK_LOGI("BMS_SPI", "SPI0 data_clock_hz=%u apll_tuning=%08x divider=%u\r\n",
            (unsigned)BMS_SPI_NOR_DATA_CLOCK_HZ, (unsigned)tuning, (unsigned)divider);
    return BK_OK;
}
#endif

static bk_err_t transfer(const uint8_t *command, size_t command_size,
                         const void *write_data, void *read_data, size_t size)
{
    const size_t total = command_size + size;
    memcpy(tx, command, command_size);
    if (write_data) memcpy(tx + command_size, write_data, size);
    else memset(tx + command_size, 0, size);
    memset(rx, 0, total);
    BK_RETURN_ON_ERR(bk_spi_dma_duplex_xfer(NOR_SPI, tx, total, rx, total));
    if (read_data) memcpy(read_data, rx + command_size, size);
    return BK_OK;
}

static bk_err_t read_status(uint8_t *status)
{
    const uint8_t command = NOR_READ_STATUS;
    return transfer(&command, 1, NULL, status, 1);
}

bk_err_t bms_spi_nor_open(uint32_t clock_hz, uint32_t *capacity)
{
    const spi_config_t config = {
        .role = SPI_ROLE_MASTER, .bit_width = SPI_BIT_WIDTH_8BITS,
        .polarity = SPI_POLARITY_LOW, .phase = SPI_PHASE_1ST_EDGE,
        .wire_mode = SPI_4WIRE_MODE, .baud_rate = BMS_SPI_NOR_DEFAULT_CLOCK_HZ, .bit_order = SPI_MSB_FIRST,
        .dma_mode = SPI_DMA_MODE_ENABLE, .spi_tx_dma_width = DMA_DATA_WIDTH_8BITS,
        .spi_rx_dma_width = DMA_DATA_WIDTH_8BITS,
    };
    BK_RETURN_ON_ERR(bk_dma_driver_init());
    BK_RETURN_ON_ERR(bk_spi_driver_init());
    BK_RETURN_ON_ERR(bk_spi_init(NOR_SPI, &config));
    bk_err_t result = bk_spi_dma_duplex_init(NOR_SPI);
    if (result != BK_OK) {
        bk_spi_deinit(NOR_SPI);
        return result;
    }

    if (clock_hz != BMS_SPI_NOR_DEFAULT_CLOCK_HZ) {
        result = bms_spi_nor_set_clock(clock_hz);
        if (result != BK_OK) {
            bms_spi_nor_close();
            return result;
        }
    }

    const uint8_t read_id = NOR_READ_ID;
    uint8_t id[3] = {0};
    result = transfer(&read_id, 1, NULL, id, sizeof(id));
    if (result == BK_OK && id[0] == 0xef && id[1] == 0x40 && (id[2] == 0x17 || id[2] == 0x18)) {
        nor_capacity = 1u << id[2];
        *capacity = nor_capacity;
        BK_LOGI("BMS_SPI", "JEDEC=%02x %02x %02x capacity=%u requested_hz=%u\r\n",
                id[0], id[1], id[2], (unsigned)nor_capacity, (unsigned)clock_hz);
        return BK_OK;
    }

    BK_LOGE("BMS_SPI", "read ID failed %02x %02x %02x result=%d\r\n", id[0], id[1], id[2], result);
    bms_spi_nor_close();
    return result == BK_OK ? BK_FAIL : result;
}

bk_err_t bms_spi_nor_set_clock(uint32_t clock_hz)
{
#ifdef DASHBOARD_BMS_NOR
    if (clock_hz == BMS_SPI_NOR_DATA_CLOCK_HZ) return select_nor_20mhz();
    release_nor_apll();
#endif
    return bk_spi_set_baud_rate(NOR_SPI, clock_hz);
}

void bms_spi_nor_close(void)
{
    nor_capacity = 0;
#ifdef DASHBOARD_BMS_NOR
    release_nor_apll();
#endif
    bk_spi_dma_duplex_deinit(NOR_SPI);
    bk_spi_deinit(NOR_SPI);
}

bk_err_t bms_spi_nor_read(uint32_t address, void *data, size_t size)
{
    if (!data || !size || size > BMS_SPI_NOR_READ_CHUNK ||
        address >= nor_capacity || size > nor_capacity - address) return BK_ERR_PARAM;
    const uint8_t command[] = { NOR_READ_DATA, address >> 16, address >> 8, address };
    return transfer(command, sizeof(command), NULL, data, size);
}

#if !defined(DASHBOARD_BMS_NOR) || defined(DASHBOARD_THEME_HTTP) || defined(WHOLE_OTA)
bk_err_t bms_spi_nor_wait_ready(void)
{
    uint32_t start = rtos_get_time();
    do {
        uint8_t status;
        rtos_delay_milliseconds(2);
        BK_RETURN_ON_ERR(read_status(&status));
        if (!(status & NOR_BUSY)) return BK_OK;
    } while (rtos_get_time() - start < 1000u);
    return BK_FAIL;
}

/* Installer only. Never erase font, binding or unrelated sectors. */
bk_err_t bms_spi_nor_erase_image_sector(uint32_t address)
{
#ifdef WHOLE_OTA
    if(nor_capacity!=0x1000000 || !((address>=0x600000 && address<0x681000) ||
       (address>=0x800000 && address<0xea3000)) || (address&4095))return BK_ERR_PARAM;
#elif defined(DASHBOARD_NATIVE)
    if(nor_capacity!=0x1000000 || address<0x101000 || address>=0xf00000 || (address&4095u))
        return BK_ERR_PARAM;
#elif defined(DASHBOARD_THEME_HTTP)
    if (nor_capacity!=0x1000000 || address<0xf00000 || address>=nor_capacity || (address&4095u))
        return BK_ERR_PARAM;
#else
    if ((address & 4095u) || address >= nor_capacity ||
        !((address >= 0x600000 && address < 0x685000) ||
          (address >= 0x700000 && address < 0x720000))) return BK_ERR_PARAM;
#endif
    const uint8_t enable = NOR_WRITE_ENABLE;
    uint8_t status;
    BK_RETURN_ON_ERR(transfer(&enable, 1, NULL, NULL, 0));
    BK_RETURN_ON_ERR(read_status(&status));
    if ((status & (NOR_BUSY | NOR_WRITE_LATCH)) != NOR_WRITE_LATCH) return BK_FAIL;
    const uint8_t erase[] = {0x20, address >> 16, address >> 8, address};
    BK_RETURN_ON_ERR(transfer(erase, sizeof(erase), NULL, NULL, 0));
    uint32_t start = rtos_get_time();
    do {
        rtos_delay_milliseconds(2);
        BK_RETURN_ON_ERR(read_status(&status));
        if (!(status & NOR_BUSY)) return (status & NOR_WRITE_LATCH) ? BK_FAIL : BK_OK;
    } while (rtos_get_time() - start < 1000u);
    return BK_FAIL;
}
#endif

bk_err_t bms_spi_nor_program_page(uint32_t address, const void *data, size_t size)
{
#ifdef WHOLE_OTA
    if(nor_capacity!=0x1000000 || !((address>=0x600000 && address<0x681000) ||
       (address>=0x800000 && address<0xea3000)))return BK_ERR_PARAM;
#elif defined(DASHBOARD_NATIVE)
    if(nor_capacity!=0x1000000 || address<0x100000 || address>=0xf00000 || size>0xf00000-address)
        return BK_ERR_PARAM;
#elif defined(DASHBOARD_THEME_HTTP)
    if(nor_capacity!=0x1000000 || address<0xf00000)return BK_ERR_PARAM;
#endif
    const size_t page_remaining = BMS_SPI_NOR_PAGE_SIZE - address % BMS_SPI_NOR_PAGE_SIZE;
    if (!data || !size || size > page_remaining || address >= nor_capacity ||
        size > nor_capacity - address) return BK_ERR_PARAM;

    const uint8_t enable = NOR_WRITE_ENABLE;
    uint8_t status;
    BK_RETURN_ON_ERR(transfer(&enable, 1, NULL, NULL, 0));
    BK_RETURN_ON_ERR(read_status(&status));
    if ((status & (NOR_BUSY | NOR_WRITE_LATCH)) != NOR_WRITE_LATCH) return BK_FAIL;

    const uint8_t command[] = { NOR_PROGRAM_PAGE, address >> 16, address >> 8, address };
    BK_RETURN_ON_ERR(transfer(command, sizeof(command), data, NULL, size));
    const uint32_t started = rtos_get_time();
    do {
        BK_RETURN_ON_ERR(read_status(&status));
        if (!(status & NOR_BUSY)) return (status & NOR_WRITE_LATCH) ? BK_FAIL : BK_OK;
        rtos_delay_milliseconds(1);
    } while (rtos_get_time() - started < 25u);
    return BK_FAIL;
}
