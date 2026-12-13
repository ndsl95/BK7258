#include "sc7a20.h"
#include <components/system.h>
#include <driver/i2c.h>
#include <os/os.h>
#include <string.h>
#include "dashboard_i2c.h"

enum {
    ADDR = 0x18, WHO_AM_I = 0x0f, CTRL1 = 0x20, CTRL4 = 0x23,
    STATUS = 0x27, AUTO_INC = 0x80, XYZ_READY = 0x08,
    ODR_50HZ_XYZ = 0x47, BDU_HR_2G = 0x88,
};
static uint8_t io[7]; /* A late SDK interrupt must not reference stack storage. */
static sc7a20_sample_t latest;
static uint8_t last_reg;

static bool transfer(uint8_t reg, unsigned size, bool write)
{
    const i2c_mem_param_t p = {
        .dev_addr = ADDR, .mem_addr = reg, .mem_addr_size = I2C_MEM_ADDR_SIZE_8BIT,
        .data = io, .data_size = size, .timeout_ms = 20,
    };
    last_reg = reg;
    if (!write) memset(io, 0, sizeof(io));
    bk_err_t rc = write ? bk_i2c_memory_write(I2C_ID_0, &p) : bk_i2c_memory_read(I2C_ID_0, &p);
    return dashboard_i2c_done(rc);
}

static bool configure(uint8_t reg, uint8_t value)
{
    io[0] = value;
    return transfer(reg, 1, true) && transfer(reg, 1, false) && io[0] == value;
}

static int16_t axis(const uint8_t *p)
{
    /* Left-aligned 12-bit two's complement, 1 mg/LSB at +/-2 g. */
    return (int16_t)((uint16_t)p[1] << 8 | p[0]) >> 4;
}

void sc7a20_poll(void)
{
    static uint32_t next, started;
    static bool configured, scheduled;
    uint32_t now = rtos_get_time();
    if (scheduled && (int32_t)(now - next) < 0) return;
    scheduled = true;
    next = now + 40;
    if (!configured) {
        if (!transfer(WHO_AM_I, 1, false) || io[0] != 0x11 ||
            !configure(CTRL4, BDU_HR_2G) || !configure(CTRL1, ODR_50HZ_XYZ)) goto fail;
        configured = true;
        started = now;
        BK_LOGI("imu", "U8 SC7A20 id=0x11 addr=0x18 odr=50Hz range=2g\r\n");
        return;
    }
    if (!transfer(STATUS | AUTO_INC, sizeof(io), false)) goto fail;
    if (!(io[0] & XYZ_READY)) {
        if (now - started > 250) goto fail;
        return;
    }
    started = now;
    uint32_t key = rtos_enter_critical();
    latest.x_mg = axis(io + 1);
    latest.y_mg = axis(io + 3);
    latest.z_mg = axis(io + 5);
    latest.timestamp_ms = now;
    latest.samples++;
    rtos_exit_critical(key);
    return;
fail:
    configured = false;
    next = now + 3000;
    key = rtos_enter_critical();
    uint32_t errors = ++latest.errors;
    rtos_exit_critical(key);
    if (errors <= 3) BK_LOGW("imu", "U8 retry reg=0x%02x data=0x%02x busy=%u\r\n",
                             last_reg, io[0], (unsigned)bk_i2c_is_bus_busy(I2C_ID_0));
}

bool sc7a20_latest(sc7a20_sample_t *sample)
{
    uint32_t key = rtos_enter_critical();
    *sample = latest;
    rtos_exit_critical(key);
    return sample->samples && (uint32_t)(rtos_get_time() - sample->timestamp_ms) <= 250;
}
