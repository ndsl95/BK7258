#include "display_pref.h"
#include <components/system.h>
#include <os/os.h>
#include <driver/i2c.h>
#ifdef DASHBOARD_PCB1_2
#include "dashboard_i2c.h"
#endif
#include <string.h>

/* P20/P21 I2C0. Only the touch worker performs I/O. U10 slots 0x500,
 * 0x510 are outside the binding demo's 0x600 and 0x700 records. */
static uint32_t selection; /* low bit = SOC, upper bits = user revision */
static uint32_t completed;
static unsigned saved;
static uint8_t io[8];
static int active = -1;
static uint8_t sequence;
static bool persisted_soc;

bool display_soc(void) { return __atomic_load_n(&selection, __ATOMIC_ACQUIRE) & 1; }
unsigned display_save_state(void)
{
    if (__atomic_load_n(&selection, __ATOMIC_ACQUIRE) != __atomic_load_n(&completed, __ATOMIC_ACQUIRE))
        return PREF_PENDING;
    return __atomic_load_n(&saved, __ATOMIC_ACQUIRE);
}
void display_choose(bool soc)
{
    uint32_t rev = __atomic_load_n(&selection, __ATOMIC_RELAXED);
    __atomic_store_n(&selection, ((rev & ~1u) + 2u) | soc, __ATOMIC_RELEASE);
}

#ifdef DASHBOARD_PCB1_2
static bool transfer(unsigned slot, bool write)
{
    const i2c_mem_param_t param = {
        .dev_addr = 0x55, .mem_addr = slot * 16, .mem_addr_size = I2C_MEM_ADDR_SIZE_8BIT,
        .data = io, .data_size = sizeof(io), .timeout_ms = 40,
    };
    bk_err_t rc = write ? bk_i2c_memory_write(I2C_ID_0, &param) :
                          bk_i2c_memory_read(I2C_ID_0, &param);
    return dashboard_i2c_done(rc);
}
static bool read_slot(unsigned slot, uint8_t *data)
{
    memset(io, 0, sizeof(io));
    if (!transfer(slot, false)) return false;
    memcpy(data, io, sizeof(io));
    memset(io, 0xff, sizeof(io));
    return transfer(slot, false) && !memcmp(data, io, sizeof(io));
}
static bool valid(const uint8_t *v)
{
    return !memcmp(v, "DSP1", 4) && v[5] <= 1 && (v[4]^v[6]) == 255 && (v[5]^v[7]) == 255;
}
static bool commit(bool soc)
{
    if (active >= 0 && persisted_soc == soc) return true;
    uint8_t old[8], check[8];
    unsigned slot = active == 0 ? 1 : 0;
    if (!read_slot(slot, old)) return false;
    if (!valid(old) && memcmp(old,"DSP1",4)) {
        for (unsigned i=0; i<8; ++i) if (old[i] != 0xff) return false;
    }
    uint8_t seq = sequence + 1;
    uint8_t record[8] = {'D','S','P','1',seq,soc,(uint8_t)~seq,(uint8_t)~(unsigned)soc};
    memcpy(io,record,8);
    if (!transfer(slot,true)) return false;
    rtos_delay_milliseconds(10);
    if (!read_slot(slot,check) || memcmp(check,record,8)) return false;
    active = slot;
    sequence = seq;
    persisted_soc = soc;
    return true;
}
#endif

void display_pref_load(void)
{
#ifdef DASHBOARD_PCB1_2
    uint8_t data[8];
    uint32_t mode = 0;
    for (int i=0; i<2; ++i) {
        if (!read_slot(i,data) || !valid(data)) continue;
        if (active < 0 || (int8_t)(data[4]-sequence)>0) {
            active = i;
            sequence = data[4];
            mode = data[5];
        }
    }
    persisted_soc = mode;
    uint32_t initial = 0;
    if (active >= 0 && __atomic_compare_exchange_n(&selection,&initial,mode,false,__ATOMIC_RELEASE,__ATOMIC_RELAXED)) {
        __atomic_store_n(&completed,mode,__ATOMIC_RELEASE);
    }
    BK_LOGI("display","PREF_LOAD slot=%d soc=%u\r\n",active,(unsigned)mode);
#endif
}

void display_pref_flush(void)
{
    uint32_t value = __atomic_load_n(&selection,__ATOMIC_ACQUIRE);
    if (value == __atomic_load_n(&completed,__ATOMIC_RELAXED)) return;
    bool ok = false;
#ifdef DASHBOARD_PCB1_2
    ok = commit(value & 1);
#endif
    __atomic_store_n(&saved,ok ? PREF_SAVED : PREF_RAM,__ATOMIC_RELEASE);
    __atomic_store_n(&completed,value,__ATOMIC_RELEASE);
    BK_LOGI("display","PREF_SAVE soc=%u storage=%s\r\n",(unsigned)(value&1),ok?"U10":"RAM");
}
