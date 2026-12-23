#include <components/system.h>
#include <driver/gpio.h>
#include <driver/i2c.h>
#include <os/os.h>
#include <string.h>
#include "bk_misc.h"
#include "gpio_driver.h"
#include "cst816_touch.h"
#include "display_pref.h"
#ifdef DASHBOARD_PCB1_2
#include "sc7a20.h"
#include "veml7700.h"
#ifdef DASHBOARD_DEVICE_LINKS
#include "device_links/binding_store.h"
#endif
#include <soc/soc.h>
#include "i2c_struct.h"
#endif

#define TAG "wb5e_touch"
#define TP_ADDR 0x15
#define TP_SCL GPIO_20
#define TP_SDA GPIO_21
/* PCB1 RevA: TP_RST_N = P28（pad 11）、TP_INT = P9（pad 16）。
 * 旧 WB5E 台架板的中断是 P13，改板时加 -DLCD_BOARD_OLD_CARRIER。 */
#ifdef LCD_BOARD_OLD_CARRIER
#define TP_IRQ GPIO_13  /* WB5E pad 25 */
#else
#define TP_IRQ GPIO_9   /* PCB1: TP_INT, WB5E pad 16 */
#endif
#ifdef DASHBOARD_PCB1_2
#define TP_RST GPIO_22
static const bool allow_legacy_bus = false;
#else
#define TP_RST GPIO_28  /* WB5E pad 11 */
static const bool allow_legacy_bus = true;
#endif
#define TP_SIZE 360
#define TP_TIMEOUT_MS 20

#define CST_REG_FRAME 0x00
#define CST_REG_ID 0xA7
#define CST_REG_REPORT_PERIOD 0xEE
#define CST_REG_IRQ_MODE 0xFA
#define CST_REG_DISABLE_SLEEP 0xFE

typedef struct {
    uint16_t x, y;
    bool down, cancelled;
} touch_point_t;

static beken_queue_t points;
static beken_semaphore_t irq_sem;
static cst816_touch_sample_cb_t sample_cb;
/* Keep the SDK's ISR buffers alive even if its semaphore wait times out. */
static uint8_t rx[7], tx;
static uint32_t irq_count, frame_count, error_count, probe_id, legacy_active;
/* The original bench harness may have P20/P21 reversed. Try its wiring
 * only when I2C0 did not find the controller. Never drive either line high. */
static bool legacy_bus;

static bool legacy_raise_clock(void)
{
    bk_gpio_disable_output(TP_SDA); /* P21 is SCL on the legacy harness. */
    for (unsigned i = 0; i < 40; ++i) {
        bk_delay_us(5);
        if (bk_gpio_get_input(TP_SDA)) return true;
    }
    return false;
}

static int legacy_clock(bool bit)
{
    if (bit) bk_gpio_disable_output(TP_SCL);
    else bk_gpio_enable_output(TP_SCL); /* P20 is SDA on the legacy harness. */
    bk_delay_us(5);
    if (!legacy_raise_clock()) return -1;
    int input = bk_gpio_get_input(TP_SCL);
    bk_gpio_enable_output(TP_SDA);
    return input;
}

static bool legacy_start(void)
{
    bk_gpio_disable_output(TP_SCL);
    bk_delay_us(5);
    if (!legacy_raise_clock() || !bk_gpio_get_input(TP_SCL)) return false;
    bk_gpio_enable_output(TP_SCL);
    bk_delay_us(5);
    bk_gpio_enable_output(TP_SDA);
    return true;
}

static bool legacy_send(uint8_t byte)
{
    for (unsigned mask = 0x80; mask; mask >>= 1) {
        if (legacy_clock((byte & mask) != 0) < 0) return false;
    }
    return legacy_clock(true) == 0;
}

static bk_err_t legacy_transfer(uint8_t reg, uint8_t size, bool read)
{
    bool ok = legacy_start() && legacy_send(TP_ADDR << 1) && legacy_send(reg);
    if (ok && read) {
        ok = legacy_start() && legacy_send((TP_ADDR << 1) | 1);
        for (uint8_t i = 0; ok && i < size; ++i) {
            uint8_t byte = 0;
            for (unsigned n = 0; n < 8; ++n) {
                int bit = legacy_clock(true);
                if (bit < 0) { ok = false; break; }
                byte = (byte << 1) | bit;
            }
            if (ok) ok = legacy_clock(i + 1 == size) >= 0;
            if (ok) rx[i] = byte;
        }
    } else if (ok) {
        ok = legacy_send(tx);
    }
    /* STOP, then leave both GPIOs released even if SCL is held low. */
    bk_gpio_enable_output(TP_SDA);
    bk_gpio_enable_output(TP_SCL);
    bk_delay_us(5);
    bool stopped = legacy_raise_clock();
    bk_gpio_disable_output(TP_SCL);
    bk_delay_us(5);
    return !stopped ? BK_ERR_I2C_SCL_TIMEOUT : ok ? BK_OK : BK_ERR_I2C_ACK_TIMEOUT;
}

static bk_err_t touch_read(uint8_t reg, uint8_t size)
{
    memset(rx, 0xff, sizeof(rx));
    if (legacy_bus) return legacy_transfer(reg, size, true);
    const i2c_mem_param_t p = {
        .dev_addr = TP_ADDR, .mem_addr = reg, .mem_addr_size = I2C_MEM_ADDR_SIZE_8BIT,
        .data = rx, .data_size = size, .timeout_ms = TP_TIMEOUT_MS,
    };
    return bk_i2c_memory_read(I2C_ID_0, &p);
}

static bk_err_t touch_write(uint8_t reg, uint8_t value)
{
    tx = value;
    if (legacy_bus) return legacy_transfer(reg, 1, false);
    const i2c_mem_param_t p = {
        .dev_addr = TP_ADDR, .mem_addr = reg, .mem_addr_size = I2C_MEM_ADDR_SIZE_8BIT,
        .data = &tx, .data_size = 1, .timeout_ms = TP_TIMEOUT_MS,
    };
    return bk_i2c_memory_write(I2C_ID_0, &p);
}

static void touch_irq(gpio_id_t pin)
{
    (void)pin;
    __atomic_add_fetch(&irq_count, 1, __ATOMIC_RELAXED);
    rtos_set_semaphore(&irq_sem);
}

static void push_point(const touch_point_t *point)
{
    if (rtos_push_to_queue(&points, (void *)point, BEKEN_NO_WAIT) != BK_OK) {
        touch_point_t discarded;
        rtos_pop_from_queue(&points, &discarded, BEKEN_NO_WAIT);
        rtos_push_to_queue(&points, (void *)point, BEKEN_NO_WAIT);
    }
}

static bool start_hardware_bus(void)
{
    const i2c_config_t config = {
        .baud_rate = I2C_BAUD_RATE_100KHZ, .addr_mode = I2C_ADDR_MODE_7BIT,
    };
    /* CONFIG_GPIO_DEFAULT_SET_SUPPORT skips pin mux in bk_i2c_init(). */
    gpio_dev_unmap(TP_SCL);
    gpio_dev_unmap(TP_SDA);
    bk_err_t scl = gpio_dev_map(TP_SCL, GPIO_DEV_I2C0_SCL);
    bk_err_t sda = gpio_dev_map(TP_SDA, GPIO_DEV_I2C0_SDA);
    bk_gpio_pull_up(TP_SCL);
    bk_gpio_pull_up(TP_SDA);
    bk_err_t bus = bk_i2c_init(I2C_ID_0, &config);
    if (scl != BK_OK || sda != BK_OK || bus != BK_OK) {
        BK_LOGE(TAG, "TOUCH_BUS init scl=%d sda=%d i2c=%d\r\n", scl, sda, bus);
        return false;
    }
#ifdef DASHBOARD_PCB1_2
    /* RevC shared bus: release SDA for high bits, as in the V6 board test. */
    i2c_typedef_t *hw = (i2c_typedef_t *)SOC_I2C0_REG_BASE;
    hw->sm_bus_ex_cfg.addr_h_outen = 0;
    hw->sm_bus_ex_cfg.data_h_outen = 0;
#endif
    return true;
}

static bool known_id(uint8_t id)
{
    return id >= 0xb4 && id <= 0xb6;
}

static void configure_cst816d(void)
{
    /* CST816D settings from the SDK; unknown variants keep their defaults. */
    bk_err_t report = touch_write(CST_REG_REPORT_PERIOD, 0x02);
    bk_err_t irq_mode = touch_write(CST_REG_IRQ_MODE, 0x60);
    bk_err_t sleep = touch_write(CST_REG_DISABLE_SLEEP, 0x01);
    BK_LOGI(TAG, "TOUCH_CONFIG report=%d irq=%d sleep=%d\r\n", report, irq_mode, sleep);
}

static bool decode_frame(touch_point_t *point)
{
    unsigned fingers = rx[2] & 0x0f;
    unsigned event = rx[3] >> 6;
    unsigned x = ((rx[3] & 0x0f) << 8) | rx[4];
    unsigned y = ((rx[5] & 0x0f) << 8) | rx[6];
    if (fingers > 2 || rx[5] == 0xff ||
        (fingers && event != 1 && (event == 3 || x >= TP_SIZE || y >= TP_SIZE))) return false;
    point->down = fingers != 0 && event != 1;
    point->cancelled = false;
    if (point->down) {
        point->x = x;
        point->y = y;
    }
    return true;
}

static bool try_legacy_bus(bool on_irq)
{
    bk_i2c_deinit(I2C_ID_0);
    const gpio_id_t pins[] = {TP_SCL, TP_SDA};
    for (unsigned i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i) {
        gpio_dev_unmap(pins[i]);
        bk_gpio_disable_output(pins[i]);
        bk_gpio_set_output_low(pins[i]);
        bk_gpio_enable_input(pins[i]);
        bk_gpio_pull_up(pins[i]);
    }
    legacy_bus = true;
    bk_err_t probe = touch_read(CST_REG_ID, 1);
    uint8_t id = rx[0];
    bool identified = probe == BK_OK && known_id(id);
    touch_point_t first = {0};
    bool active = identified || (on_irq && touch_read(CST_REG_FRAME, sizeof(rx)) == BK_OK &&
                                  decode_frame(&first) && first.down);
    BK_LOGI(TAG, "TOUCH_PROBE bus=legacy scl=P21 sda=P20 id=0x%02x ret=%d selected=%u\r\n",
            id, probe, (unsigned)active);
    if (!active) {
        legacy_bus = false;
        start_hardware_bus();
        return false;
    }
    __atomic_store_n(&legacy_active, 1, __ATOMIC_RELAXED);
    if (identified) __atomic_store_n(&probe_id, id, __ATOMIC_RELAXED);
    if (identified && id == 0xb6) configure_cst816d();
    return true;
}

static void touch_task(beken_thread_arg_t arg)
{
    (void)arg;
    if (!start_hardware_bus()) {
        rtos_delete_thread(NULL);
        return;
    }

    gpio_dev_unmap(TP_RST);
    bk_gpio_enable_output(TP_RST);
    bk_gpio_set_output_low(TP_RST);
    rtos_delay_milliseconds(20);
    bk_gpio_set_output_high(TP_RST);
    rtos_delay_milliseconds(120);

    gpio_dev_unmap(TP_IRQ);
    bk_gpio_disable_output(TP_IRQ);
    bk_gpio_enable_input(TP_IRQ);
    bk_gpio_pull_up(TP_IRQ);
    if (bk_gpio_register_isr(TP_IRQ, touch_irq) != BK_OK ||
        bk_gpio_set_interrupt_type(TP_IRQ, GPIO_INT_TYPE_FALLING_EDGE) != BK_OK ||
        bk_gpio_enable_interrupt(TP_IRQ) != BK_OK) {
        BK_LOGE(TAG, "TOUCH_IRQ init failed on P%u\r\n", (unsigned)TP_IRQ);
        rtos_delete_thread(NULL);
        return;
    }

    bk_err_t probe = touch_read(CST_REG_ID, 1);
    uint8_t id = rx[0];
    if (probe == BK_OK && id == 0xff) probe = BK_FAIL;
    __atomic_store_n(&probe_id, id, __ATOMIC_RELAXED);
    BK_LOGI(TAG, "TOUCH_PROBE bus=I2C0 scl=P20 sda=P21 rst=P%u irq=P%u addr=0x15 id=0x%02x ret=%d\r\n",
            (unsigned)TP_RST, (unsigned)TP_IRQ, id, probe);
    bool bus_verified = probe == BK_OK && known_id(id);
    if (bus_verified) {
        if (id == 0xb6) configure_cst816d();
    } else if (allow_legacy_bus) {
        bus_verified = try_legacy_bus(false);
    }

    display_pref_load();
    touch_point_t point = {0};
    unsigned failures = 0;
    bool tried_legacy_on_irq = false;
    for (;;) {
        /* IRQ also allows firmware that only answers I2C during a touch.
         * Check for a missed release while a finger is down. */
        display_pref_flush();
#ifdef DASHBOARD_PCB1_2
        sc7a20_poll();
        veml7700_poll();
#ifdef DASHBOARD_DEVICE_LINKS
        binding_store_poll();
#endif
        const uint32_t idle_ms = 40;
#else
        const uint32_t idle_ms = 120;
#endif
        if (rtos_get_semaphore(&irq_sem, point.down ? 60 : idle_ms) != BK_OK && !point.down) continue;
        bk_err_t result = touch_read(CST_REG_FRAME, sizeof(rx));
        touch_point_t next = point;
        if (allow_legacy_bus && result != BK_OK && !bus_verified && !tried_legacy_on_irq) {
            tried_legacy_on_irq = true;
            if (try_legacy_bus(true)) {
                bus_verified = true;
                result = touch_read(CST_REG_FRAME, sizeof(rx));
            }
        }
        if (result != BK_OK || !decode_frame(&next)) {
            uint32_t errors = __atomic_add_fetch(&error_count, 1, __ATOMIC_RELAXED);
            if (errors == 1) BK_LOGW(TAG, "TOUCH_FRAME invalid ret=%d\r\n", result);
            if (point.down && ++failures >= 2) {
                point.down = false;
                point.cancelled = true;
                push_point(&point);
            }
            if (!bus_verified) rtos_delay_milliseconds(60);
            continue;
        }
        bus_verified = true;
        failures = 0;
        if (point.down != next.down) {
            BK_LOGI(TAG, "TOUCH_POINT %s raw=%u,%u\r\n", next.down ? "down" : "up", next.x, next.y);
        }
        __atomic_add_fetch(&frame_count, 1, __ATOMIC_RELAXED);
        if (point.down || next.down) push_point(&next);
        point = next;
    }
}

static void read_pointer(lv_indev_t *indev, lv_indev_data_t *data)
{
    static touch_point_t last;
    data->continue_reading = rtos_pop_from_queue(&points, &last, BEKEN_NO_WAIT) == BK_OK;
    /* The LVGL display already has ROTATE_90; LVGL rotates native points. */
    data->point.x = last.x;
    data->point.y = last.y;
    data->state = last.down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    if (data->continue_reading && sample_cb) sample_cb(indev, data, last.cancelled);
}

void cst816_touch_start(lv_display_t *display, cst816_touch_sample_cb_t on_sample)
{
    if (rtos_init_queue(&points, "touch_pts", sizeof(touch_point_t), 8) != BK_OK) goto fail;
    if (rtos_init_semaphore_ex(&irq_sem, 1, 0) != BK_OK) goto fail_queue;
    lv_indev_t *indev = lv_indev_create();
    if (!indev) goto fail_sem;
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_display(indev, display);
    lv_indev_set_read_cb(indev, read_pointer);
    sample_cb = on_sample;
    if (rtos_core0_create_thread(NULL, 4, "cst816", touch_task, 3072, NULL) == BK_OK) return;
    lv_indev_delete(indev);
fail_sem:
    rtos_deinit_semaphore(&irq_sem);
fail_queue:
    rtos_deinit_queue(&points);
fail:
    BK_LOGE(TAG, "TOUCH_START failed\r\n");
}

void cst816_touch_log_status(void)
{
    BK_LOGI(TAG, "TOUCH_STATUS bus=%s id=0x%02x irq=%u frames=%u errors=%u\r\n",
            __atomic_load_n(&legacy_active, __ATOMIC_RELAXED) ? "legacy" : "I2C0",
            (unsigned)__atomic_load_n(&probe_id, __ATOMIC_RELAXED),
            (unsigned)__atomic_load_n(&irq_count, __ATOMIC_RELAXED),
            (unsigned)__atomic_load_n(&frame_count, __ATOMIC_RELAXED),
            (unsigned)__atomic_load_n(&error_count, __ATOMIC_RELAXED));
}
