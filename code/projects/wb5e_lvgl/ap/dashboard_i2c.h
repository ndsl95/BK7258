#pragma once
#include <driver/i2c.h>
#include "bk_misc.h"

/* The SDK wakes the caller after requesting STOP, which can precede BUSY
 * clearing. Bound the wait because a semaphore timeout can also return OK. */
static inline bool dashboard_i2c_done(bk_err_t rc)
{
    if (rc != BK_OK) return false;
    for (unsigned i = 0; i < 20; ++i) {
        if (!bk_i2c_is_bus_busy(I2C_ID_0)) return true;
        bk_delay_us(5);
    }
    return !bk_i2c_is_bus_busy(I2C_ID_0);
}
