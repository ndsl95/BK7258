#include "veml7700.h"
#include <components/system.h>
#include <os/os.h>
#include "dashboard_i2c.h"

enum {
    VEML_ADDR = 0x10, VEML_CONF = 0x00, VEML_ALS = 0x04, VEML_ID = 0x07,
    VEML_ID_VALUE = 0xc481,
    VEML_ACTIVE = 0x1000, /* 1/8 gain, 100 ms integration, ALS enabled. */
    VEML_TIMEOUT_MS = 20, VEML_POLL_MS = 250, VEML_RETRY_MS = 3000, VEML_FRESH_MS = 1000,
};

static uint8_t io[2]; /* The SDK interrupt handler retains the buffer address. */
static veml7700_sample_t latest;

static bool transfer(uint8_t reg, bool write)
{
    const i2c_mem_param_t param = {
        .dev_addr = VEML_ADDR, .mem_addr = reg, .mem_addr_size = I2C_MEM_ADDR_SIZE_8BIT,
        .data = io, .data_size = sizeof(io), .timeout_ms = VEML_TIMEOUT_MS,
    };
    uint32_t started = rtos_get_time();
    bk_err_t rc = write ? bk_i2c_memory_write(I2C_ID_0, &param) : bk_i2c_memory_read(I2C_ID_0, &param);
    /* Some SDK timeout paths report BK_OK even without a complete read. */
    return dashboard_i2c_done(rc) && rtos_get_time() - started < VEML_TIMEOUT_MS;
}

static uint16_t word(void)
{
    return (uint16_t)io[0] | ((uint16_t)io[1] << 8);
}

static bool configure(void)
{
    io[0] = io[1] = 0;
    if (!transfer(VEML_ID, false) || word() != VEML_ID_VALUE) return false;
    io[0] = VEML_ACTIVE & 0xff;
    io[1] = VEML_ACTIVE >> 8;
    if (!transfer(VEML_CONF, true)) return false;
    io[0] = io[1] = 0;
    return transfer(VEML_CONF, false) && word() == VEML_ACTIVE;
}

void veml7700_poll(void)
{
    static uint32_t next;
    static bool scheduled, configured, filter_ready;
    uint32_t now = rtos_get_time();
    if (scheduled && (int32_t)(now - next) < 0) return;
    scheduled = true;
    next = now + VEML_POLL_MS;
    if (!configured) {
        configured = configure();
        if (configured) {
            BK_LOGI("als", "U9 VEML7700 addr=0x10 id=0xc481\r\n");
            return;
        }
    } else if (transfer(VEML_ALS, false)) {
        uint16_t raw = word();
        uint32_t key = rtos_enter_critical();
        latest.raw = raw;
        latest.filtered = filter_ready ? (3u * latest.filtered + raw + 2) / 4 : raw;
        latest.timestamp_ms = now;
        latest.samples++;
        rtos_exit_critical(key);
        filter_ready = true;
        return;
    }

    configured = filter_ready = false;
    next = now + VEML_RETRY_MS;
    uint32_t key = rtos_enter_critical();
    unsigned errors = ++latest.errors;
    rtos_exit_critical(key);
    if (errors <= 3) BK_LOGW("als", "U9 communication failed, retrying\r\n");
}

bool veml7700_latest(veml7700_sample_t *sample)
{
    uint32_t key = rtos_enter_critical();
    *sample = latest;
    rtos_exit_critical(key);
    return sample->samples && (uint32_t)(rtos_get_time() - sample->timestamp_ms) <= VEML_FRESH_MS;
}
