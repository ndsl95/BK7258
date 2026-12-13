#include "binding_store.h"
#include <components/system.h>
#include <os/os.h>
#include "dashboard_i2c.h"
#include <string.h>

/* FT24C16A: ANT at 0x000/040, FarDriver at 0x100/140. No page crosses a
 * 16-byte boundary. Commit the CRC page last and verify the entire slot. */
typedef struct {
    uint8_t magic[4], controller, seq;
    binding_record_t record;
    uint8_t reserved[4];
    uint32_t crc;
} slot_t;
_Static_assert(sizeof(slot_t) == 48, "U10 binding format");

static uint32_t checksum(const slot_t *slot)
{
    const uint8_t *bytes = (const uint8_t *)slot;
    uint32_t crc = ~0u;
    for (unsigned i = 0; i < sizeof(*slot) - sizeof(slot->crc); ++i) {
        crc ^= bytes[i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0);
    }
    return ~crc;
}

static bool empty(const slot_t *slot)
{
    const uint8_t *p = (const uint8_t *)slot;
    for (unsigned i = 0; i < sizeof(*slot); ++i) if (p[i] != 0xff) return false;
    return true;
}

static bool valid(const slot_t *slot, bool controller)
{
    return !memcmp(slot->magic, "BLE1", 4) && slot->controller == controller &&
           slot->record.version == STORE_VERSION && slot->record.present <= 1 &&
           slot->crc == checksum(slot);
}

static bool transfer(bool controller, unsigned index, slot_t *slot, bool write)
{
    static uint8_t io[16];
    uint8_t *bytes = (uint8_t *)slot;
    for (unsigned offset = 0; offset < sizeof(*slot); offset += sizeof(io)) {
        const i2c_mem_param_t p = {
            .dev_addr = controller ? 0x51 : 0x50, .mem_addr = index * 64 + offset,
            .mem_addr_size = I2C_MEM_ADDR_SIZE_8BIT, .data = io,
            .data_size = sizeof(io), .timeout_ms = 40,
        };
        if (write) {
            memcpy(io, bytes + offset, sizeof(io));
            if (!dashboard_i2c_done(bk_i2c_memory_write(I2C_ID_0, &p))) return false;
            rtos_delay_milliseconds(10);
        } else {
            /* A timed-out SDK read can return OK without filling the buffer. */
            memset(io, 0, sizeof(io));
            if (!dashboard_i2c_done(bk_i2c_memory_read(I2C_ID_0, &p))) return false;
            memcpy(bytes + offset, io, sizeof(io));
            memset(io, 0xff, sizeof(io));
            if (!dashboard_i2c_done(bk_i2c_memory_read(I2C_ID_0, &p)) ||
                memcmp(bytes + offset, io, sizeof(io))) return false;
        }
    }
    return true;
}

static binding_result_t access_record(bool controller, binding_record_t *record, bool write)
{
    slot_t data[2];
    int active = -1;
    for (int i = 0; i < 2; ++i) {
        if (!transfer(controller, i, &data[i], false)) return BIND_IO_ERROR;
        if (valid(&data[i], controller) &&
            (active < 0 || (int8_t)(data[i].seq - data[active].seq) > 0)) active = i;
    }
    if (!write) {
        if (active < 0) return empty(&data[0]) && empty(&data[1]) ? BIND_BLANK : BIND_INVALID;
        *record = data[active].record;
        return BIND_VALID;
    }
    if (active >= 0 && !memcmp(record, &data[active].record, sizeof(*record))) return BIND_VALID;
    unsigned next = active == 0 ? 1 : 0;
    if (!empty(&data[next]) && (memcmp(data[next].magic, "BLE1", 4) ||
                                data[next].controller != controller)) return BIND_INVALID;
    slot_t fresh = { .magic = "BLE1", .controller = controller,
                     .seq = active < 0 ? 1 : data[active].seq + 1, .record = *record };
    fresh.crc = checksum(&fresh);
    if (!transfer(controller, next, &fresh, true) ||
        !transfer(controller, next, &data[next], false) ||
        memcmp(&fresh, &data[next], sizeof(fresh))) return BIND_IO_ERROR;
    /* After a verified unbind, retire the old ID too. Losing one copy later
     * should not turn a forgotten peer back into the automatic target. */
    if (!record->present && active >= 0 && data[active].record.present) {
        fresh.seq--;
        fresh.crc = checksum(&fresh);
        if (!transfer(controller, active, &fresh, true) ||
            !transfer(controller, active, &data[active], false) ||
            memcmp(&fresh, &data[active], sizeof(fresh)))
            BK_LOGW("ble_store", "U10 unbound, old slot cleanup failed\r\n");
    }
    return BIND_VALID;
}

/* No pointers to the caller's stack cross cores. Cancel only requests that
 * have not started, so a failed bind cannot be committed after its timeout. */
enum { IDLE, PENDING, RUNNING, DONE };
static struct {
    unsigned state;
    bool controller, write;
    binding_record_t record;
    binding_result_t result;
} job;

void binding_store_poll(void)
{
    unsigned pending = PENDING;
    if (!__atomic_compare_exchange_n(&job.state, &pending, RUNNING, false,
                                     __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) return;
    job.result = access_record(job.controller, &job.record, job.write);
    __atomic_store_n(&job.state, DONE, __ATOMIC_RELEASE);
}

static binding_result_t request(bool controller, binding_record_t *record, bool write)
{
    job.controller = controller;
    job.write = write;
    if (write) job.record = *record;
    uint32_t start = rtos_get_time();
    __atomic_store_n(&job.state, PENDING, __ATOMIC_RELEASE);
    while (__atomic_load_n(&job.state, __ATOMIC_ACQUIRE) != DONE) {
        unsigned pending = PENDING;
        if ((uint32_t)(rtos_get_time() - start) >= 1200 &&
            __atomic_compare_exchange_n(&job.state, &pending, IDLE, false,
                                         __ATOMIC_ACQ_REL, __ATOMIC_RELAXED)) return BIND_IO_ERROR;
        rtos_delay_milliseconds(5);
    }
    if (!write && job.result == BIND_VALID) *record = job.record;
    __atomic_store_n(&job.state, IDLE, __ATOMIC_RELEASE);
    return job.result;
}

binding_result_t binding_load(bool controller, binding_record_t *out)
{
    return request(controller, out, false);
}

bool binding_save(bool controller, const binding_record_t *record)
{
    binding_record_t copy = *record;
    return request(controller, &copy, true) == BIND_VALID;
}
