#pragma once

#include <common/bk_err.h>
#include <stddef.h>
#include <stdint.h>

#define BMS_SPI_NOR_DEFAULT_CLOCK_HZ 1000000u
#define BMS_SPI_NOR_DATA_CLOCK_HZ 20000000u
#define BMS_SPI_NOR_READ_CHUNK 2048u
#define BMS_SPI_NOR_PAGE_SIZE 256u

bk_err_t bms_spi_nor_open(uint32_t clock_hz, uint32_t *capacity);
bk_err_t bms_spi_nor_wait_ready(void);
bk_err_t bms_spi_nor_set_clock(uint32_t clock_hz);
void bms_spi_nor_close(void);
bk_err_t bms_spi_nor_read(uint32_t address, void *data, size_t size);
bk_err_t bms_spi_nor_program_page(uint32_t address, const void *data, size_t size);
#if !defined(DASHBOARD_BMS_NOR) || defined(DASHBOARD_THEME_HTTP) || defined(WHOLE_OTA)
bk_err_t bms_spi_nor_erase_image_sector(uint32_t address);
#endif
