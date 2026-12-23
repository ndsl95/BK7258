#include "display_pref.h"
#include <components/system.h>
#include <os/os.h>
#include <driver/i2c.h>
#ifdef DASHBOARD_PCB1_2
#include "dashboard_i2c.h"
#endif
#include <string.h>

/* P20/P21 I2C0. Only the touch worker touches U10. Each preference
 * alternates two 16-byte slots. Leave the binding banks at 0x600/700 alone. */
typedef struct {
    const char *magic;
    uint8_t first, minimum, maximum, step;
    bool allow_zero;
    int active;
    uint8_t sequence, persisted;
    uint32_t selection, completed; /* low byte = value, upper bytes = revision */
    unsigned saved;
} preference_t;
static preference_t display = {.magic="DSP1", .first=0, .maximum=1, .step=1, .active=-1};
#ifdef DASHBOARD_KAIFENG
static preference_t vent = {
    .magic="KFV1", .first=2, .minimum=VENT_MIN, .maximum=VENT_MAX, .step=VENT_STEP,
    .active=-1, .selection=VENT_DEFAULT, .completed=VENT_DEFAULT
};
#endif

#ifdef DASHBOARD_STARRY_FIVE
#ifdef DASHBOARD_DUAL_PLAYER
/* U10 bank 0x55 offsets 0x80/0x90. Keep SKY1 backward compatible. */
static preference_t rate={.magic="ANM1",.first=8,.minimum=2,.maximum=4,.step=1,.active=-1,.selection=2,.completed=2};
static preference_t sky={.magic="SKY1",.first=6,.maximum=1,.step=1,.active=-1,.selection=1,.completed=1};
#endif
/* U10 bank 0x55, offsets 0x40 / 0x50. Never overwrite a foreign record. */
static preference_t brightness = {
    .magic="SBL1", .first=4, .minimum=STAR_LIGHT_MIN, .maximum=STAR_LIGHT_MAX,
    .step=STAR_LIGHT_STEP, .allow_zero=true, .active=-1,
    .selection=STAR_LIGHT_AUTO, .completed=STAR_LIGHT_AUTO
};
/* Independent U10 bank 0x55 offsets 0xa0 / 0xb0. */
static preference_t sensitivity = {
    .magic="SNS1", .first=10, .maximum=STAR_LIGHT_SENS_MAX, .step=1, .active=-1,
    .selection=STAR_LIGHT_SENS_DEFAULT, .completed=STAR_LIGHT_SENS_DEFAULT
};
#endif

static bool allowed(const preference_t *p, unsigned value)
{
    return (p->allow_zero && value == 0) ||
           (value >= p->minimum && value <= p->maximum && (value-p->minimum)%p->step == 0);
}
static unsigned state(const preference_t *p)
{
    if (__atomic_load_n(&p->selection, __ATOMIC_ACQUIRE) != __atomic_load_n(&p->completed, __ATOMIC_ACQUIRE))
        return PREF_PENDING;
    return __atomic_load_n(&p->saved, __ATOMIC_ACQUIRE);
}
static void choose(preference_t *p, unsigned value)
{
    if (!allowed(p,value)) return;
    uint32_t rev = __atomic_load_n(&p->selection, __ATOMIC_RELAXED);
    __atomic_store_n(&p->selection, ((rev & ~255u) + 256u) | value, __ATOMIC_RELEASE);
}
#ifdef DASHBOARD_STARRY_FIVE
#ifdef DASHBOARD_DUAL_PLAYER
unsigned animation_rate(void){return __atomic_load_n(&rate.selection,__ATOMIC_ACQUIRE)&255;}
void animation_rate_choose(unsigned half_steps){choose(&rate,half_steps);}
unsigned animation_rate_state(void){return state(&rate);}
bool sky_enabled(void){return __atomic_load_n(&sky.selection,__ATOMIC_ACQUIRE)&1;}
void sky_choose(bool enabled){choose(&sky,enabled);}
unsigned sky_save_state(void){return state(&sky);}
#endif
unsigned star_light(void) { return __atomic_load_n(&brightness.selection,__ATOMIC_ACQUIRE) & 255; }
void star_light_choose(unsigned value) { choose(&brightness,value); }
unsigned star_light_state(void) { return state(&brightness); }
unsigned star_light_sensitivity(void) { return __atomic_load_n(&sensitivity.selection, __ATOMIC_ACQUIRE) & 255; }
void star_light_sensitivity_choose(unsigned value) { choose(&sensitivity,value); }
unsigned star_light_sensitivity_state(void) { return state(&sensitivity); }
#endif
bool display_soc(void) { return __atomic_load_n(&display.selection, __ATOMIC_ACQUIRE) & 1; }
unsigned display_save_state(void) { return state(&display); }
void display_choose(bool soc) { choose(&display,soc); }
#ifdef DASHBOARD_KAIFENG
unsigned vent_speed(void) { return __atomic_load_n(&vent.selection, __ATOMIC_ACQUIRE) & 255; }
unsigned vent_save_state(void) { return state(&vent); }
void vent_choose(unsigned speed) { choose(&vent,speed); }
#endif

#ifdef DASHBOARD_PCB1_2
static uint8_t io[8];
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
static bool valid(const preference_t *p, const uint8_t *v)
{
    return !memcmp(v,p->magic,4) && allowed(p,v[5]) && (v[4]^v[6]) == 255 && (v[5]^v[7]) == 255;
}
static bool commit(preference_t *p, uint8_t value)
{
    if (p->active >= 0 && p->persisted == value) return true;
    uint8_t old[8], check[8];
    unsigned slot = p->first + (p->active == p->first);
    if (!read_slot(slot,old)) return false;
    if (memcmp(old,p->magic,4)) {
        for (unsigned i=0; i<8; ++i) if (old[i] != 0xff) return false;
    }
    uint8_t seq = p->sequence + 1;
    uint8_t record[8] = {0,0,0,0,seq,value,(uint8_t)~seq,(uint8_t)~value};
    memcpy(record,p->magic,4);
    memcpy(io,record,8);
    if (!transfer(slot,true)) return false;
    rtos_delay_milliseconds(10);
    if (!read_slot(slot,check) || memcmp(check,record,8)) return false;
    p->active = slot;
    p->sequence = seq;
    p->persisted = value;
    return true;
}

static void load_pref(preference_t *p, uint32_t initial)
{
    uint8_t data[8];
    for (int i=p->first; i<p->first+2; ++i) {
        if (!read_slot(i,data) || !valid(p,data)) continue;
        if (p->active < 0 || (int8_t)(data[4]-p->sequence)>0) {
            p->active=i;
            p->sequence=data[4];
            p->persisted=data[5];
        }
    }
    if (p->active >= 0 && __atomic_compare_exchange_n(&p->selection,&initial,p->persisted,false,__ATOMIC_RELEASE,__ATOMIC_RELAXED))
        __atomic_store_n(&p->completed,p->persisted,__ATOMIC_RELEASE);
}
#endif

void display_pref_load(void)
{
#ifdef DASHBOARD_PCB1_2
    load_pref(&display,0);
#ifdef DASHBOARD_STARRY_FIVE
    load_pref(&brightness,STAR_LIGHT_AUTO);
    load_pref(&sensitivity,STAR_LIGHT_SENS_DEFAULT);
#ifdef DASHBOARD_DUAL_PLAYER
    load_pref(&sky,1);
    load_pref(&rate,2);
#endif
#endif
    BK_LOGI("display","PREF_LOAD slot=%d soc=%u\r\n",display.active,(unsigned)display_soc());
#ifdef DASHBOARD_KAIFENG
    load_pref(&vent,VENT_DEFAULT);
    BK_LOGI("display","VENT_LOAD slot=%d speed=%u\r\n",vent.active,vent_speed());
#endif
#endif
}

static void flush_pref(preference_t *p, const char *label)
{
    uint32_t value = __atomic_load_n(&p->selection,__ATOMIC_ACQUIRE);
    if (value == __atomic_load_n(&p->completed,__ATOMIC_RELAXED)) return;
    bool ok = false;
#ifdef DASHBOARD_PCB1_2
    ok = commit(p,value & 255);
#endif
    __atomic_store_n(&p->saved,ok ? PREF_SAVED : PREF_RAM,__ATOMIC_RELEASE);
    __atomic_store_n(&p->completed,value,__ATOMIC_RELEASE);
    BK_LOGI("display","%s=%u storage=%s\r\n",label,(unsigned)(value&255),ok?"U10":"RAM");
}

void display_pref_flush(void)
{
    flush_pref(&display,"PREF_SAVE soc");
#ifdef DASHBOARD_STARRY_FIVE
    flush_pref(&brightness,"PREF_SAVE brightness");
    flush_pref(&sensitivity,"PREF_SAVE light_sensitivity");
#ifdef DASHBOARD_DUAL_PLAYER
    flush_pref(&sky,"PREF_SAVE sky");
    flush_pref(&rate,"PREF_SAVE animation_half_steps");
#endif
#endif
#ifdef DASHBOARD_KAIFENG
    flush_pref(&vent,"VENT_SAVE speed");
#endif
}
