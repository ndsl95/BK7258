/* Bench build only. Run once on the 8 MiB layout, after PSRAM power-up
 * and before frame-buffer allocation. Never include in a 16 MiB build. */
#include <os/os.h>
_Static_assert(CONFIG_PSRAM_BASE == 0x60000000 && CONFIG_PSRAM_CAPACITY == 0x800000,
               "Probe requires the original 8 MiB layout");
_Static_assert(CONFIG_PSRAM_MEM_SLAB_DISPLAY_ADDR == 0x60190000 &&
               CONFIG_PSRAM_MEM_SLAB_DISPLAY_SIZE == 0x570000, "Unexpected display pool");

static uint32_t probe_pattern(unsigned pass, uint32_t i)
{
    uint32_t v = i * 0x9e3779b1u + 0x17b39d5au;
    switch (pass) {
    case 0: return v;
    case 1: return ~v;
    case 2: return 0xaaaaaaaau;
    case 3: return 0x55555555u;
    case 4: return 0xffffffffu;
    default: return 0;
    }
}

static bool probe_upper(void)
{
    enum { words = 0x800000 / 4, guards = 87, stride = 0x10000 / 4 };
    volatile uint32_t *low = (volatile uint32_t *)CONFIG_PSRAM_MEM_SLAB_DISPLAY_ADDR;
    volatile uint32_t *high = (volatile uint32_t *)0x60800000u;
    uint32_t original[guards];
    bool ok = false;
    LOGI("RAMCHECK begin upper=60800000 bytes=8388608 guards=%u\r\n", guards);
    for (unsigned j = 0; j < guards; j++) {
        original[j] = low[j * stride];
        low[j * stride] = 0x71e20000u + j;
    }
    for (unsigned j = 0; j < guards; j++) {
        unsigned k = 0x190000 / 4 + j * stride;
        high[k] = 0x8e1dffffu - j;
        if (low[j * stride] != 0x71e20000u + j || high[k] != 0x8e1dffffu - j) {
            LOGE("RAMCHECK alias guard=%u\r\n", j);
            goto out;
        }
    }
    LOGI("RAMCHECK alias PASS\r\n");
    for (unsigned pass = 0; pass < 6; pass++) {
        for (uint32_t i = 0; i < words; ++i) {
            high[i] = probe_pattern(pass,i);
            if ((i & 0x1ffff) == 0x1ffff) rtos_delay_milliseconds(1);
        }
        __asm volatile("dsb sy" ::: "memory");
        for (uint32_t i = words; i-- > 0;) {
            uint32_t observed = high[i], expected = probe_pattern(pass,i);
            if (observed != expected) {
                LOGE("RAMCHECK mismatch pass=%u index=%u expected=%08x got=%08x\r\n",
                     pass, (unsigned)i, (unsigned)expected, (unsigned)observed);
                goto out;
            }
            if (!(i & 0x1ffff)) rtos_delay_milliseconds(1);
        }
        for (unsigned j = 0; j < guards; j++) {
            if (low[j * stride] != 0x71e20000u + j) {
                LOGE("RAMCHECK guard changed pass=%u guard=%u\r\n", pass, j);
                goto out;
            }
        }
        LOGI("RAMCHECK pass=%u words=2097152 guards=87 errors=0\r\n", pass);
    }
    ok = true;
out:
    for (unsigned j = 0; j < guards; j++) low[j * stride] = original[j];
    LOGI("RAMCHECK %s\r\n", ok ? "PASS" : "FAIL");
    return ok;
}
