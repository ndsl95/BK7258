#include "bms_ble.h"
#include "binding_store.h"
#include "ant_status.h"

#include <components/bluetooth/bk_dm_bluetooth_types.h>
#include <components/bluetooth/bk_dm_gap_ble.h>
#include <components/bluetooth/bk_dm_gattc.h>
#include <components/system.h>
#include <os/os.h>
#include "easyflash.h"
#include <string.h>

#define TAG "bms_ble"
#define STORE_KEY (is_fd() ? "dash_fd_v1" : "dash_bms_v1")
#define GATT_APP_ID 0
#define SERIAL_SERVICE 0xffe0
#define RETRY_MS 5000u
#define CONNECT_MS 6000u
#define DISCOVER_MS 5000u
#define CLOSE_MS 2500u
#define SCAN_MS 4000u

typedef enum {
    EV_SCAN, EV_BIND, EV_UNBIND, EV_RETRY, EV_SCAN_PARAMS, EV_SCAN_START, EV_SCAN_END,
    EV_LINK_FAILED, EV_CANCELLED, EV_GATT_REG, EV_CONNECTED, EV_DISCONNECTED,
    EV_SERVICE, EV_CHAR, EV_CCCD, EV_DISCOVERED, EV_SUBSCRIBED, EV_DATA,
} event_type_t;

typedef struct {
    event_type_t type;
    bool controller;
    bms_ble_peer_t peer;
    uint16_t id, first, last;
    int status;
    uint8_t bytes[64];
} event_t;

typedef enum { RADIO_IDLE, SCAN_PARAMS, SCAN_STARTING, SCANNING, SCAN_STOPPING,
               LINKING, VERIFYING, CANCELLING, DISCONNECTING } radio_phase_t;
typedef enum { GOAL_AUTO, GOAL_BIND, GOAL_UNBIND } link_goal_t;

/* Only the service task mutates these fields. Callbacks and LVGL send messages. */
static beken_queue_t events, advertisements;
static bool registered, storage_ready;
#ifdef DASHBOARD_PCB1_2
static bool legacy_ready;
#endif
static uint32_t register_by;
static bk_gatt_if_t client_if;
typedef struct {
    beken_queue_t snapshots;
    bms_ble_snapshot_t model;
    bms_ble_peer_t target, live;
    radio_phase_t phase;
    link_goal_t goal;
    uint32_t deadline, retry_at, poll_at, last_status;
    uint16_t conn_id, service_begin, service_end, rx_handle, tx_handle, cccd, rx_start;
    bool has_live, dirty, start_after_close, resume_after_forget_error;
    bool write_nr, subscribed, indicate, opened, resolving, preferred_service;
    ant_stream_t stream;
    fd_stream_t fd;
    uint8_t command[8], config[2];
} link_t;

/* Only the radio worker selects ctx. Callbacks post immutable events. */
static link_t ant, motor, *ctx = &ant;
static bool is_fd(void) { return ctx == &motor; }
static link_t *other(void) { return is_fd() ? &ant : &motor; }

static void request_status(void)
{
    if (is_fd()) {
        fd_command(ctx->command, !ctx->opened);
        int ret = bk_ble_gattc_write_char(client_if, ctx->conn_id, ctx->tx_handle, 8, ctx->command,
            ctx->write_nr ? BK_GATT_WRITE_TYPE_NO_RSP : BK_GATT_WRITE_TYPE_RSP, BK_GATT_AUTH_REQ_NONE);
        if (ret == BK_OK) ctx->opened = true;
        else BK_LOGW(TAG, "FD write failed %d\r\n", ret);
        ctx->poll_at = rtos_get_time() + (ret == BK_OK ? 2000 : 500);
        return;
    }
    static uint8_t request[] = {0x7e,0xa1,0x01,0,0,0xbe,0x18,0x55,0xaa,0x55};
    int ret = bk_ble_gattc_write_char(client_if, ctx->conn_id, ctx->tx_handle, sizeof(request), request,
        ctx->write_nr ? BK_GATT_WRITE_TYPE_NO_RSP : BK_GATT_WRITE_TYPE_RSP, BK_GATT_AUTH_REQ_NONE);
    if (ret != BK_OK) BK_LOGW(TAG, "ANT read request failed %d\r\n", ret);
    ctx->poll_at = rtos_get_time() + 1000;
}
static uint32_t accept_adv;
static uint32_t reports;
static bms_ble_peer_t excluded[BMS_BLE_RESULTS];
static unsigned excluded_count;

static bool same_address(const bms_ble_peer_t *a, const bms_ble_peer_t *b)
{
    return memcmp(a->address, b->address, sizeof(a->address)) == 0;
}

static bool due(uint32_t now, uint32_t at)
{
    return (int32_t)(now - at) >= 0;
}

static void set_state(bms_link_state_t state)
{
    if (ctx->model.state == state) return;
    ctx->model.state = state;
    if (state != BMS_LINK_ONLINE) {
        ctx->model.sample.count = 0;
        ctx->model.motor = (fd_sample_t){0};
    }
    ctx->dirty = true;
    BK_LOGI(TAG, "%s_LINK state=%d retry=%u\r\n", is_fd() ? "FD" : "BMS", state, ctx->model.retry);
}

static void set_job(bms_ble_job_t job)
{
    ctx->model.job = job;
    ctx->model.job_revision++;
    ctx->dirty = true;
}

static void publish(void)
{
    if (!ctx->dirty) return;
    if (rtos_push_to_queue(&ctx->snapshots, &ctx->model, BEKEN_NO_WAIT) != BK_OK) {
        bms_ble_snapshot_t old;
        rtos_pop_from_queue(&ctx->snapshots, &old, BEKEN_NO_WAIT);
        rtos_push_to_queue(&ctx->snapshots, &ctx->model, BEKEN_NO_WAIT);
    }
    ctx->dirty = false;
}

static bool usable(const binding_record_t *record)
{
    static const uint8_t zero[6], erased[6] = {255,255,255,255,255,255};
    return record->version == STORE_VERSION && record->present == 1 &&
           record->address_type <= BLE_ADDR_TYPE_RANDOM &&
           memcmp(record->address, zero, 6) && memcmp(record->address, erased, 6);
}

static bool read_legacy(binding_record_t *record)
{
    size_t stored = 0;
    return ef_get_env_blob(STORE_KEY, record, sizeof(*record), &stored) == sizeof(*record) &&
           stored == sizeof(*record) && usable(record);
}

static void read_binding(void)
{
    binding_record_t record = {0};
#ifdef DASHBOARD_PCB1_2
    binding_result_t result = binding_load(is_fd(), &record);
    /* Only a completely erased pair may import the old EasyFlash key.
     * A saved unbind, malformed slot or read failure must never revive it. */
    if (result == BIND_BLANK && legacy_ready) {
        if (!read_legacy(&record)) record = (binding_record_t){.version = STORE_VERSION};
        result = binding_save(is_fd(), &record) ? BIND_VALID : BIND_IO_ERROR;
        BK_LOGI(TAG, "%s U10_IMPORT present=%u ok=%u\r\n", is_fd() ? "FD" : "ANT",
                record.present, result == BIND_VALID);
    }
    ctx->model.storage_error = result != BIND_VALID ||
                               (record.present && !usable(&record));
    BK_LOGI(TAG, "%s U10_LOAD result=%u bound=%u\r\n", is_fd() ? "FD" : "ANT",
            (unsigned)result, (unsigned)(result == BIND_VALID && usable(&record)));
    if (result != BIND_VALID || !usable(&record)) return;
#else
    if (!storage_ready || !read_legacy(&record)) return;
#endif
    memcpy(ctx->model.bound.address, record.address, sizeof(record.address));
    memcpy(ctx->model.bound.name, record.name, sizeof(record.name) - 1);
    ctx->model.bound.address_type = record.address_type;
    ctx->model.has_binding = true;
    set_state(BMS_LINK_CONNECTING);
}

static bool store_binding(const bms_ble_peer_t *peer)
{
    if (!storage_ready) return false;
    binding_record_t record = { .version = STORE_VERSION, .present = peer != NULL };
    if (peer) {
        record.address_type = peer->address_type;
        memcpy(record.address, peer->address, sizeof(record.address));
        memcpy(record.name, peer->name, sizeof(record.name) - 1);
    }
    if (peer && !usable(&record)) return false;
#ifdef DASHBOARD_PCB1_2
    bool ok = binding_save(is_fd(), &record);
    if (ok) ctx->model.storage_error = false;
    BK_LOGI(TAG, "%s U10_SAVE present=%u ok=%u\r\n", is_fd() ? "FD" : "ANT", record.present, ok);
    return ok;
#else
    EfErrCode ret = ef_set_env_blob(STORE_KEY, &record, sizeof(record));
    if (ret != EF_NO_ERR) BK_LOGE(TAG, "BMS_STORE error=%d\r\n", ret);
    return ret == EF_NO_ERR;
#endif
}

static bool contains_ascii(const uint8_t *s, unsigned n, const char *word)
{
    for (unsigned i = 0, len = strlen(word); i + len <= n; i++) {
        unsigned j = 0;
        while (j < len) {
            uint8_t c = s[i + j];
            if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
            if (c != (uint8_t)word[j]) break;
            j++;
        }
        if (j == len) return true;
    }
    return false;
}

static bool is_controller(const bms_ble_peer_t *peer)
{
    const uint8_t *name = (const uint8_t *)peer->name;
    unsigned n = strlen(peer->name);
    return contains_ascii(name, n, "yuanqu") || contains_ascii(name, n, "dm60") ||
           contains_ascii(name, n, "fardriver") || contains_ascii(name, n, "control");
}

static void on_advertisement(const bk_ble_gap_ext_adv_reprot_t *report)
{
    if (!__atomic_load_n(&accept_adv, __ATOMIC_RELAXED)) return;
    __atomic_fetch_add(&reports, 1, __ATOMIC_RELAXED);
    if (!(report->event_type & 0x09u) || report->addr_type > BLE_ADDR_TYPE_RANDOM) return;
    bms_ble_peer_t peer = { .rssi = report->rssi, .address_type = report->addr_type };
    bool candidate = false;
    for (unsigned i = 0, n = report->adv_data_len; i < n;) {
        unsigned len = report->adv_data[i++];
        if (!len || i + len > n) break;
        uint8_t type = report->adv_data[i];
        const uint8_t *value = report->adv_data + i + 1;
        unsigned size = len - 1;
        if (type == 0x08 || type == 0x09) {
            candidate |= contains_ascii(value, size, "bms") || contains_ascii(value, size, "ant");
            for (unsigned j = 0; j < size && j < sizeof(peer.name) - 1; ++j)
                peer.name[j] = value[j] >= 0x20 && value[j] <= 0x7e ? (char)value[j] : '?';
        } else if (type == 0x02 || type == 0x03 || type == 0x16) {
            for (unsigned j = 0; j + 1 < size; j += 2) {
                if ((value[j] | ((unsigned)value[j + 1] << 8)) == SERIAL_SERVICE) candidate = true;
                if (type == 0x16) break;
            }
        }
        i += len;
    }
    if (!candidate && !is_controller(&peer)) return;
    memcpy(peer.address, report->addr, sizeof(peer.address));
    rtos_push_to_queue(&advertisements, &peer, BEKEN_NO_WAIT);
}

static void send_event(event_t *e)
{
    if (rtos_push_to_queue(&events, e, BEKEN_NO_WAIT) != BK_OK)
        BK_LOGW(TAG, "BMS_EVENT queue full type=%d\r\n", e->type);
}

static void gap_cb(bk_ble_gap_cb_event_t type, bk_ble_gap_cb_param_t *p)
{
    event_t e = {0};
    switch (type) {
    case BK_BLE_GAP_EXT_ADV_REPORT_EVT: on_advertisement(&p->ext_adv_report.params); return;
    case BK_BLE_GAP_EXT_SCAN_PARAMS_SET_COMPLETE_EVT:
    case BK_BLE_GAP_SCAN_PARAM_SET_COMPLETE_EVT:
        e.type = EV_SCAN_PARAMS; e.status = p->scan_params_set.status; break;
    case BK_BLE_GAP_EXT_SCAN_START_COMPLETE_EVT:
    case BK_BLE_GAP_SCAN_START_COMPLETE_EVT:
        e.type = EV_SCAN_START; e.status = p->scan_start.status; break;
    case BK_BLE_GAP_EXT_SCAN_STOP_COMPLETE_EVT:
    case BK_BLE_GAP_SCAN_STOP_COMPLETE_EVT:
        e.type = EV_SCAN_END; e.status = p->scan_stop.status; break;
    case BK_BLE_GAP_SCAN_TIMEOUT_EVT:
        e.type = EV_SCAN_END; break;
    case BK_BLE_GAP_CONNECT_COMPLETE_EVT:
        if (!p->connect_complete.status) return; /* Success is reported by GATTC. */
        e.type = EV_LINK_FAILED; e.status = p->connect_complete.status;
        break;
    case BK_BLE_GAP_CONNECT_CANCEL_EVT:
        e.type = EV_CANCELLED; e.status = p->connect_cancel.status; break;
    default: return;
    }
    send_event(&e);
}

static bool matches_uuid(const bk_bt_uuid_t *uuid, uint16_t value)
{
    const uint8_t ant128[] = {0xfb,0x34,0x9b,0x5f,0x80,0,0,0x80,0,0x10,0,0,value & 255,value >> 8,0,0};
    return (uuid->len == BK_UUID_LEN_16 && uuid->uuid.uuid16 == value) ||
           (uuid->len == BK_UUID_LEN_128 && !memcmp(uuid->uuid.uuid128, ant128, sizeof(ant128)));
}

static int32_t gatt_cb(bk_gattc_cb_event_t type, bk_gatt_if_t iface, bk_ble_gattc_cb_param_t *p)
{
    (void)iface;
    event_t e = {0};
    switch (type) {
    case BK_GATTC_REG_EVT:
        BK_LOGI(TAG, "ANT register app=%u status=%d iface=%u\r\n", p->reg.app_id, p->reg.status, iface);
        if (p->reg.app_id != GATT_APP_ID) return 0;
        e.type = EV_GATT_REG; e.id = p->reg.gatt_if; e.status = p->reg.status; break;
    case BK_GATTC_CONNECT_EVT:
        if (p->connect.link_role != 0) return 0;
        e.type = EV_CONNECTED; e.id = p->connect.conn_id;
        memcpy(e.peer.address, p->connect.remote_bda, sizeof(e.peer.address)); break;
    case BK_GATTC_DISCONNECT_EVT:
        e.type = EV_DISCONNECTED; e.id = p->disconnect.conn_id;
        memcpy(e.peer.address, p->disconnect.remote_bda, sizeof(e.peer.address)); break;
    case BK_GATTC_DIS_RES_SERVICE_EVT:
        for (unsigned i = 0; i < p->dis_res_service.count; ++i) {
            const typeof(*p->dis_res_service.array) *item = &p->dis_res_service.array[i];
            const bk_bt_uuid_t *uuid = &item->srvc_id.uuid;
            /* Prefer FFE0. Only named controllers may try a vendor-specific service. */
            e.status = !matches_uuid(uuid, SERIAL_SERVICE);
            if (e.status && uuid->len != BK_UUID_LEN_128 &&
                !(uuid->len == BK_UUID_LEN_16 && uuid->uuid.uuid16 >= 0xf000)) continue;
            e.type = EV_SERVICE; e.id = p->dis_res_service.conn_id;
            e.first = item->start_handle; e.last = item->end_handle;
            send_event(&e);
        }
        return 0;
    case BK_GATTC_DIS_RES_CHAR_EVT:
        for (unsigned i = 0; i < p->dis_res_char.count; ++i) {
            const typeof(*p->dis_res_char.array) *item = &p->dis_res_char.array[i];
            if (!(item->prop & (BK_GATT_CHAR_PROP_BIT_NOTIFY | BK_GATT_CHAR_PROP_BIT_INDICATE | BK_GATT_CHAR_PROP_BIT_WRITE |
                                BK_GATT_CHAR_PROP_BIT_WRITE_NR))) continue;
            e.type = EV_CHAR; e.id = p->dis_res_char.conn_id;
            e.last = item->start_handle;
            e.bytes[0] = matches_uuid(&item->uuid.uuid, 0xffe1);
            e.first = item->char_value_handle; e.status = item->prop;
            send_event(&e);
        }
        return 0;
    case BK_GATTC_DIS_RES_CHAR_DESC_EVT:
        for (unsigned i = 0; i < p->dis_res_char_desc.count; ++i) {
            const typeof(*p->dis_res_char_desc.array) *item = &p->dis_res_char_desc.array[i];
            if (!matches_uuid(&item->uuid.uuid, 0x2902)) continue;
            e.type = EV_CCCD;
            e.id = p->dis_res_char_desc.conn_id;
            e.first = item->char_handle;
            e.last = item->desc_handle;
            send_event(&e);
        }
        return 0;
    case BK_GATTC_WRITE_DESCR_EVT:
        e.type = EV_SUBSCRIBED;
        e.id = p->write.conn_id;
        e.first = p->write.handle;
        e.status = p->write.status;
        break;
    case BK_GATTC_NOTIFY_EVT:
        e.type = EV_DATA;
        e.id = p->notify.conn_id;
        e.first = p->notify.handle;
        for (unsigned i = 0; i < p->notify.value_len; i += sizeof(e.bytes)) {
            unsigned remaining = p->notify.value_len - i;
            e.last = remaining < sizeof(e.bytes) ? remaining : sizeof(e.bytes);
            memcpy(e.bytes, p->notify.value + i, e.last);
            send_event(&e);
        }
        return 0;
    case BK_GATTC_DIS_SRVC_CMPL_EVT:
        e.type = EV_DISCOVERED; e.id = p->dis_srvc_cmpl.conn_id;
        e.status = p->dis_srvc_cmpl.status; break;
    default: return 0;
    }
    send_event(&e);
    return 0;
}

static void begin_connection(link_goal_t reason, const bms_ble_peer_t *peer);

static void schedule_retry(void)
{
    if (ctx->model.retry == BMS_BLE_RETRIES) {
        set_state(BMS_LINK_FAILED);
        return;
    }
    ctx->retry_at = rtos_get_time() + RETRY_MS;
    ctx->model.seconds = RETRY_MS / 1000;
    set_state(BMS_LINK_WAITING);
    ctx->dirty = true;
}

static void finish_unbind(void)
{
    ctx->goal = GOAL_AUTO;
    ctx->model.retry = 0;
    if (store_binding(NULL)) {
        ctx->model.has_binding = false;
        memset(&ctx->model.bound, 0, sizeof(ctx->model.bound));
        set_state(BMS_LINK_UNBOUND);
        set_job(BMS_JOB_UNBOUND);
    } else {
        set_job(BMS_JOB_UNBIND_ERROR);
        set_state(BMS_LINK_FAILED);
        ctx->resume_after_forget_error = true;
    }
}

static void finish_failure(void)
{
    ctx->phase = RADIO_IDLE;
    if (ctx->goal == GOAL_BIND) {
        set_job(BMS_JOB_BIND_ERROR);
        ctx->goal = GOAL_AUTO;
        ctx->model.retry = 0;
        if (!ctx->model.has_binding) set_state(BMS_LINK_UNBOUND);
        else if (ctx->has_live && same_address(&ctx->live, &ctx->model.bound)) set_state(BMS_LINK_ONLINE);
        else schedule_retry();
    } else if (ctx->goal == GOAL_UNBIND) {
        finish_unbind();
    } else {
        schedule_retry();
    }
}

static bool close_link(bool then_connect)
{
    if (bk_ble_gap_disconnect(ctx->live.address) != BK_OK) return false;
    ctx->phase = DISCONNECTING;
    ctx->start_after_close = then_connect;
    ctx->deadline = rtos_get_time() + CLOSE_MS;
    return true;
}

static void begin_connection(link_goal_t reason, const bms_ble_peer_t *peer)
{
#ifdef DASHBOARD_PCB1_2
    if (reason == GOAL_AUTO && (!ctx->model.has_binding ||
        !same_address(peer, &ctx->model.bound) || peer->address_type != ctx->model.bound.address_type)) return;
#endif
    ctx->target = *peer;
    ctx->goal = reason;
    if (reason == GOAL_AUTO) set_state(BMS_LINK_CONNECTING);
    const uint32_t now = rtos_get_time();
    bk_gap_create_conn_params_t cfg = {
        .scan_interval = 0x60, .scan_window = 0x30, .local_addr_type = BLE_ADDR_TYPE_PUBLIC,
        .peer_addr_type = ctx->target.address_type, .conn_interval_min = 24, .conn_interval_max = 40,
        .supervision_timeout = 300,
    };
    memcpy(cfg.peer_addr, ctx->target.address, sizeof(cfg.peer_addr));
    int ret = bk_ble_gap_connect(&cfg);
    BK_LOGI(TAG, "BMS_CONNECT goal=%d retry=%u ret=%d\r\n", ctx->goal, ctx->model.retry, ret);
    if (ret != BK_OK) { finish_failure(); return; }
    ctx->phase = LINKING;
    ctx->deadline = now + CONNECT_MS;
}

static void stop_discovery_link(void)
{
    if (!close_link(false)) {
        /* Keep the live handle; do not attempt another link over an unverified one. */
        ctx->phase = RADIO_IDLE;
        set_state(ctx->model.has_binding ? BMS_LINK_FAILED : BMS_LINK_UNBOUND);
        if (ctx->goal == GOAL_BIND) set_job(BMS_JOB_BIND_ERROR);
        ctx->goal = GOAL_AUTO;
    }
}

static void end_scan(bool ok)
{
    __atomic_store_n(&accept_adv, 0, __ATOMIC_RELAXED);
    ctx->phase = RADIO_IDLE;
    if (ctx->resolving) {
        ctx->resolving = false;
        set_job(BMS_JOB_NONE);
        const bms_ble_peer_t *match = NULL;
        for (unsigned i = 0; ok && i < ctx->model.count; ++i) {
            bms_ble_peer_t *peer = &ctx->model.results[i];
            if (peer->address_type != BLE_ADDR_TYPE_RANDOM ||
                strcmp(peer->name, ctx->model.bound.name)) continue;
            if (match) { match = NULL; break; }
            match = peer;
        }
        if (match && ctx->model.count < BMS_BLE_RESULTS) begin_connection(GOAL_AUTO, match);
        else schedule_retry();
        return;
    }
    set_job(ok ? BMS_JOB_SCAN_DONE : BMS_JOB_SCAN_ERROR);
    BK_LOGI(TAG, "%s_SCAN complete=%u count=%u reports=%u excluded=%u\r\n",
            is_fd() ? "FD" : "BMS", (unsigned)ok, ctx->model.count, (unsigned)__atomic_load_n(&reports, __ATOMIC_RELAXED), excluded_count);
}

static void start_scan(void)
{
    BK_LOGI(TAG, "BLE scan ready=%u phase=%d\r\n", registered, ctx->phase);
    if (!registered || ctx->phase != RADIO_IDLE) { set_job(BMS_JOB_SCAN_ERROR); return; }
    excluded_count = 0;
    __atomic_store_n(&reports, 0, __ATOMIC_RELAXED);
    bms_ble_peer_t stale;
    while (rtos_pop_from_queue(&advertisements, &stale, BEKEN_NO_WAIT) == BK_OK) {}
    ctx->model.count = 0;
    ctx->dirty = true;
    const bk_ble_ext_scan_params_t cfg = {
        .own_addr_type = BLE_ADDR_TYPE_PUBLIC, .filter_policy = BLE_SCAN_FILTER_ALLOW_ALL,
        .scan_duplicate = BLE_SCAN_DUPLICATE_ENABLE, .cfg_mask = BK_BLE_GAP_EXT_SCAN_CFG_UNCODE_MASK,
        .uncoded_cfg = { .scan_type = BLE_SCAN_TYPE_ACTIVE, .scan_interval = 0x70, .scan_window = 0x45 },
    };
    if (bk_ble_gap_set_scan_params(&cfg) != BK_OK) { end_scan(false); return; }
    ctx->phase = SCAN_PARAMS;
    ctx->deadline = rtos_get_time() + 1500;
    set_job(BMS_JOB_SCANNING);
}

static void add_scan_result(const bms_ble_peer_t *peer)
{
    if (other()->model.has_binding && same_address(peer, &other()->model.bound)) return;
    /* FFE0 can arrive before the controller name in a separate scan response. */
    for (unsigned i = 0; i < excluded_count; ++i)
        if (same_address(peer, &excluded[i])) return;
    const uint8_t *name = (const uint8_t *)peer->name;
    unsigned length = strlen(peer->name);
    bool battery = contains_ascii(name, length, "bms") || contains_ascii(name, length, "ant");
    if (is_fd() ? battery : is_controller(peer)) {
        if (excluded_count < BMS_BLE_RESULTS) excluded[excluded_count++] = *peer;
        for (unsigned i = 0; i < ctx->model.count; ++i) {
            if (!same_address(peer, &ctx->model.results[i])) continue;
            --ctx->model.count;
            memmove(&ctx->model.results[i], &ctx->model.results[i+1], (ctx->model.count-i)*sizeof(*peer));
            ctx->dirty = true;
            break;
        }
        return;
    }
    for (unsigned i = 0; i < ctx->model.count; ++i) {
        if (!same_address(peer, &ctx->model.results[i])) continue;
        if (peer->name[0] && !ctx->model.results[i].name[0]) {
            ctx->model.results[i] = *peer;
            ctx->dirty = true;
        }
        return;
    }
    if (ctx->model.count < BMS_BLE_RESULTS) {
        ctx->model.results[ctx->model.count++] = *peer;
        BK_LOGI(TAG, "BLE candidate %u name=%.24s rssi=%d tail=%02x%02x\r\n",
                ctx->model.count, peer->name, peer->rssi, peer->address[1], peer->address[0]);
        ctx->dirty = true;
    }
}

static void start_unbind(void)
{
    if (!ctx->model.has_binding || !storage_ready || ctx->goal != GOAL_AUTO ||
        (ctx->phase != RADIO_IDLE && ctx->phase != LINKING && ctx->phase != VERIFYING)) {
        set_job(BMS_JOB_UNBIND_ERROR);
        return;
    }
    ctx->goal = GOAL_UNBIND;
    set_job(BMS_JOB_UNBINDING);
    if (ctx->phase == LINKING) {
        bk_ble_gap_cancel_connect();
        ctx->phase = CANCELLING;
        ctx->deadline = rtos_get_time() + CLOSE_MS;
    } else if (ctx->has_live) {
        if (!close_link(false)) { ctx->phase = RADIO_IDLE; ctx->goal = GOAL_AUTO; set_job(BMS_JOB_UNBIND_ERROR); }
    } else {
        finish_unbind();
    }
}

static void start_bind(const bms_ble_peer_t *peer)
{
    if (!registered || !storage_ready || ctx->phase != RADIO_IDLE ||
        (other()->model.has_binding && same_address(peer, &other()->model.bound)) ||
        (ctx->model.has_binding && same_address(peer, &ctx->model.bound))) {
        set_job(BMS_JOB_BIND_ERROR);
        return;
    }
    set_job(BMS_JOB_BINDING);
    if (ctx->has_live) {
        /* Some controller variants expose only one link. Keep the saved old peer
         * until the candidate passes discovery and the new record is committed. */
        ctx->target = *peer;
        ctx->goal = GOAL_BIND;
        if (!close_link(true)) finish_failure();
        else if (ctx->model.has_binding) set_state(BMS_LINK_CONNECTING);
    } else {
        begin_connection(GOAL_BIND, peer);
        if (ctx->phase == LINKING) set_state(BMS_LINK_CONNECTING);
    }
}

static void service_event(const event_t *e)
{
    const uint32_t now = rtos_get_time();
    switch (e->type) {
    case EV_SCAN: start_scan(); break;
    case EV_BIND: start_bind(&e->peer); break;
    case EV_UNBIND: start_unbind(); break;
    case EV_RETRY:
        if (registered && ctx->model.has_binding && ctx->phase == RADIO_IDLE && ctx->model.state == BMS_LINK_FAILED) {
            ctx->model.retry = 0;
            ctx->resume_after_forget_error = false;
            if (ctx->has_live) {
                ctx->target = ctx->model.bound;
                ctx->goal = GOAL_AUTO;
                if (close_link(true)) set_state(BMS_LINK_CONNECTING);
            } else begin_connection(GOAL_AUTO, &ctx->model.bound);
        }
        break;
    case EV_GATT_REG:
        register_by = 0;
        registered = !e->status;
        if (registered) {
            client_if = e->id;
            BK_LOGI(TAG, "%s client ready bound=%u storage=%u\r\n", is_fd() ? "FD" : "ANT", ctx->model.has_binding, storage_ready);
            set_job(BMS_JOB_NONE);
            if (ctx->model.has_binding && other()->phase == RADIO_IDLE) begin_connection(GOAL_AUTO, &ctx->model.bound);
        } else {
            set_job(BMS_JOB_UNAVAILABLE);
            if (ctx->model.has_binding) set_state(BMS_LINK_FAILED);
        }
        break;
    case EV_SCAN_PARAMS:
        if (ctx->phase == SCAN_PARAMS) {
            if (e->status || bk_ble_gap_start_scan(SCAN_MS / 10, 0) != BK_OK) { end_scan(false); break; }
            __atomic_store_n(&accept_adv, 1, __ATOMIC_RELAXED);
            ctx->phase = SCAN_STARTING;
            ctx->deadline = now + 1500;
        }
        break;
    case EV_SCAN_START:
        if (ctx->phase == SCAN_STARTING) {
            if (e->status) end_scan(false);
            else { ctx->phase = SCANNING; ctx->deadline = now + SCAN_MS + 500; }
        }
        break;
    case EV_SCAN_END:
        if (ctx->phase == SCANNING || ctx->phase == SCAN_STOPPING || ctx->phase == SCAN_STARTING) end_scan(!e->status);
        break;
    case EV_LINK_FAILED:
        if (ctx->phase == LINKING || ctx->phase == CANCELLING) finish_failure();
        break;
    case EV_CANCELLED:
        if (ctx->phase == CANCELLING && !e->status) finish_failure();
        break;
    case EV_CONNECTED:
        if (!same_address(&e->peer, &ctx->target)) break;
        if (ctx->phase == LINKING) {
            ctx->has_live = true; ctx->live = ctx->target; ctx->conn_id = e->id;
            ctx->service_begin = ctx->service_end = 0;
            ctx->preferred_service = false;
            ctx->rx_handle = ctx->tx_handle = ctx->cccd = ctx->rx_start = 0;
            ctx->subscribed = false;
            ctx->stream.used = 0;
            ctx->opened = false;
            ctx->fd = (fd_stream_t){0};
            ctx->model.motor = (fd_sample_t){0};
            ctx->phase = VERIFYING;
            ctx->deadline = now + DISCOVER_MS;
            if (bk_ble_gattc_discover(client_if, ctx->conn_id, BK_GATT_AUTH_REQ_NONE) != BK_OK)
                stop_discovery_link();
        } else if (ctx->phase == CANCELLING) {
            ctx->has_live = true; ctx->live = ctx->target; ctx->conn_id = e->id;
            if (!close_link(false)) {
                ctx->phase = RADIO_IDLE;
                if (ctx->goal == GOAL_UNBIND) set_job(BMS_JOB_UNBIND_ERROR);
                else if (ctx->goal == GOAL_BIND) set_job(BMS_JOB_BIND_ERROR);
                set_state(ctx->model.has_binding ? BMS_LINK_FAILED : BMS_LINK_UNBOUND);
                ctx->goal = GOAL_AUTO;
            }
        } else if (!ctx->has_live) {
            /* The connection won a race with cancellation. It is not a binding. */
            bk_bd_addr_t address;
            memcpy(address, e->peer.address, sizeof(address));
            bk_ble_gap_disconnect(address);
        }
        break;
    case EV_DISCONNECTED:
        if (!ctx->has_live || e->id != ctx->conn_id || !same_address(&e->peer, &ctx->live)) break;
        ctx->has_live = false;
        ctx->subscribed = false;
        ctx->model.sample.count = 0;
        ctx->model.motor = (fd_sample_t){0};
        if (ctx->phase == DISCONNECTING && ctx->start_after_close) begin_connection(ctx->goal, &ctx->target);
        else if (ctx->phase == VERIFYING || ctx->phase == DISCONNECTING) finish_failure();
        else if (ctx->model.has_binding && !ctx->resume_after_forget_error) {
            ctx->model.retry = 0;
            schedule_retry();
        }
        break;
    case EV_SERVICE:
        if (ctx->phase != VERIFYING || ctx->conn_id != e->id || ctx->preferred_service) break;
        if (e->status && (!is_fd() || !is_controller(&ctx->target) || ctx->service_begin)) break;
        ctx->preferred_service = !e->status;
        ctx->service_begin = e->first;
        ctx->service_end = e->last;
        ctx->rx_handle = ctx->tx_handle = ctx->cccd = ctx->rx_start = 0;
        break;
    case EV_CHAR:
        if (ctx->phase == VERIFYING && ctx->conn_id == e->id && ctx->service_begin && e->first > ctx->service_begin && e->first <= ctx->service_end) {
            if ((!ctx->rx_handle || e->bytes[0]) && (e->status & (BK_GATT_CHAR_PROP_BIT_NOTIFY | BK_GATT_CHAR_PROP_BIT_INDICATE))) {
                ctx->rx_handle = e->first;
                ctx->rx_start = e->last;
                ctx->indicate = !(e->status & BK_GATT_CHAR_PROP_BIT_NOTIFY);
                ctx->cccd = 0;
            }
            if ((!ctx->tx_handle || e->bytes[0]) && (e->status & (BK_GATT_CHAR_PROP_BIT_WRITE | BK_GATT_CHAR_PROP_BIT_WRITE_NR))) {
                ctx->tx_handle = e->first;
                ctx->write_nr = (e->status & BK_GATT_CHAR_PROP_BIT_WRITE_NR) != 0;
            }
        }
        break;
    case EV_CCCD:
        if (ctx->phase == VERIFYING && e->id == ctx->conn_id && ctx->rx_handle &&
            (e->first == ctx->rx_handle || e->first == ctx->rx_start) && e->last > ctx->rx_handle && e->last <= ctx->service_end)
            ctx->cccd = e->last;
        break;
    case EV_DISCOVERED: {
        if (ctx->phase != VERIFYING || ctx->conn_id != e->id) break;
        uint8_t *config = ctx->config;
        config[0] = ctx->indicate ? 2 : 1;
        BK_LOGI(TAG, "BLE service rx=%u tx=%u cccd=%u status=%d\r\n", ctx->rx_handle, ctx->tx_handle, ctx->cccd, e->status);
        if (e->status || !ctx->rx_handle || !ctx->tx_handle || !ctx->cccd ||
            bk_ble_gattc_write_char_descr(client_if, ctx->conn_id, ctx->cccd, 2, config,
                BK_GATT_WRITE_TYPE_RSP, BK_GATT_AUTH_REQ_NONE) != BK_OK) stop_discovery_link();
        break;
    }
    case EV_SUBSCRIBED:
        if (ctx->phase != VERIFYING || e->id != ctx->conn_id || !ctx->cccd || e->first != ctx->cccd) break;
        if (e->status) { stop_discovery_link(); break; }
        ctx->subscribed = true;
        ctx->deadline = now + (is_fd() ? 10000 : DISCOVER_MS);
        request_status();
        break;
    case EV_DATA:
        if (!ctx->has_live || !ctx->subscribed || e->id != ctx->conn_id || e->first != ctx->rx_handle ||
            ctx->phase == DISCONNECTING || (ctx->phase != VERIFYING && ctx->model.state != BMS_LINK_ONLINE)) break;
        bms_sample_t sample = {0};
        if (is_fd()) {
            fd_sample_t before = ctx->model.motor;
            if (!fd_feed(&ctx->fd, e->bytes, e->last, now, &ctx->model.motor)) {
                /* Temperature alone must not authorize binding or extend the watchdog. */
                if (ctx->model.state == BMS_LINK_ONLINE &&
                    memcmp(&before, &ctx->model.motor, sizeof(before))) ctx->dirty = true;
                break;
            }
        } else if (!ant_feed(&ctx->stream, e->bytes, e->last, now, &sample)) break;
        ctx->last_status = now;
        if (ctx->phase == VERIFYING && ctx->goal == GOAL_BIND && !store_binding(&ctx->target)) {
            stop_discovery_link();
            break;
        }
        ctx->model.sample = sample;
        ctx->dirty = true;
        if (ctx->phase != VERIFYING) break;
        if (is_fd()) {
            BK_LOGI(TAG, "FD valid rpm=%d gear=%u dv=%u\r\n", ctx->model.motor.rpm,
                    ctx->model.motor.gear, ctx->model.motor.decivolts);
        } else BK_LOGI(TAG, "ANT valid cells=%u pack_mv=%u soc=%u\r\n", sample.count, (unsigned)sample.pack_mv, sample.soc);
        if (ctx->goal == GOAL_BIND) {
            ctx->model.bound = ctx->target;
            ctx->model.has_binding = true;
            set_job(BMS_JOB_BOUND);
        }
        if (is_fd() && ctx->goal == GOAL_AUTO) ctx->model.bound = ctx->target;
        ctx->goal = GOAL_AUTO;
        ctx->phase = RADIO_IDLE;
        ctx->model.retry = 0;
        ctx->resume_after_forget_error = false;
        set_state(BMS_LINK_ONLINE);
        break;
    }
}

static void tick(void)
{
    uint32_t now = rtos_get_time();
    if (is_fd() && fd_expire(&ctx->fd, now, &ctx->model.motor)) ctx->dirty = true;
    if (ctx->subscribed && ctx->has_live && ctx->phase != DISCONNECTING &&
        (ctx->phase == VERIFYING || ctx->model.state == BMS_LINK_ONLINE)) {
        if (ctx->model.state == BMS_LINK_ONLINE && now - ctx->last_status > (is_fd() ? 10000u : 5000u)) {
            if (other()->phase != RADIO_IDLE) {
                if (ctx->model.sample.count) {
                    ctx->model.sample.count = 0;
                    ctx->dirty = true;
                }
                return;
            }
            if (ctx->phase != RADIO_IDLE) {
                bk_ble_gap_stop_scan();
                end_scan(false);
            }
            set_state(BMS_LINK_CONNECTING);
            stop_discovery_link();
        } else if (due(now, ctx->poll_at)) request_status();
    }
    if (ctx->phase != RADIO_IDLE && due(now, ctx->deadline)) {
        switch (ctx->phase) {
        case SCAN_PARAMS: end_scan(false); break;
        case SCAN_STARTING:
        case SCANNING:
            bk_ble_gap_stop_scan(); ctx->phase = SCAN_STOPPING; ctx->deadline = now + 1500; break;
        case SCAN_STOPPING: end_scan(false); break;
        case LINKING:
            bk_ble_gap_cancel_connect(); ctx->phase = CANCELLING; ctx->deadline = now + CLOSE_MS; break;
        case CANCELLING:
            if (ctx->goal == GOAL_UNBIND) { ctx->phase = RADIO_IDLE; ctx->goal = GOAL_AUTO; set_state(BMS_LINK_FAILED); set_job(BMS_JOB_UNBIND_ERROR); }
            else finish_failure();
            break;
        case VERIFYING: stop_discovery_link(); break;
        case DISCONNECTING:
            ctx->phase = RADIO_IDLE;
            if (ctx->goal == GOAL_BIND) {
                if (ctx->start_after_close) finish_failure(); /* Old verified link may still be live. */
                else { ctx->goal = GOAL_AUTO; set_job(BMS_JOB_BIND_ERROR); set_state(ctx->model.has_binding ? BMS_LINK_FAILED : BMS_LINK_UNBOUND); }
            } else if (ctx->goal == GOAL_UNBIND) {
                ctx->goal = GOAL_AUTO;
                set_job(BMS_JOB_UNBIND_ERROR);
                set_state(BMS_LINK_FAILED);
            } else set_state(BMS_LINK_FAILED);
            break;
        default: break;
        }
    }
    if (registered && ctx->model.state == BMS_LINK_CONNECTING && ctx->model.has_binding &&
        !ctx->has_live && ctx->phase == RADIO_IDLE && other()->phase == RADIO_IDLE) {
        begin_connection(GOAL_AUTO, &ctx->model.bound);
        return;
    }
    if (ctx->model.state != BMS_LINK_WAITING || !ctx->model.has_binding) return;
    uint8_t seconds = due(now, ctx->retry_at) ? 0 : (ctx->retry_at - now + 999) / 1000;
    if (seconds != ctx->model.seconds) { ctx->model.seconds = seconds; ctx->dirty = true; }
    if (!seconds && ctx->phase == RADIO_IDLE && other()->phase == RADIO_IDLE && !ctx->has_live) {
        ctx->model.retry++;
#ifndef DASHBOARD_PCB1_2
        if (is_fd() && ctx->model.bound.address_type == BLE_ADDR_TYPE_RANDOM && is_controller(&ctx->model.bound)) {
            ctx->resolving = true;
            set_state(BMS_LINK_CONNECTING);
            start_scan();
            return;
        }
#endif
        begin_connection(GOAL_AUTO, &ctx->model.bound);
    }
}

/* GAP scan/connect procedures are serialized. Established links keep receiving
 * notifications by connection ID while the other peer is being discovered. */
static link_t *procedure_owner(void)
{
    return motor.phase != RADIO_IDLE ? &motor : &ant;
}

static void route_event(const event_t *e)
{
    if (e->type == EV_GATT_REG) {
        ctx = &ant; service_event(e);
        ctx = &motor; service_event(e);
        return;
    }
    if (e->type <= EV_RETRY) {
        ctx = e->controller ? &motor : &ant;
        if (other()->phase != RADIO_IDLE) {
            if (e->type == EV_UNBIND) set_job(BMS_JOB_UNBIND_ERROR);
            if (e->type == EV_SCAN) set_job(BMS_JOB_SCAN_ERROR);
            if (e->type == EV_BIND) set_job(BMS_JOB_BIND_ERROR);
            if (e->type == EV_RETRY && ctx->model.state == BMS_LINK_FAILED) {
                ctx->model.retry = 0;
                schedule_retry();
            }
            return;
        }
    } else if (e->type >= EV_DISCONNECTED) {
        if (motor.has_live && motor.conn_id == e->id) ctx = &motor;
        else if (ant.has_live && ant.conn_id == e->id) ctx = &ant;
        else return;
    } else ctx = procedure_owner();
    service_event(e);
}

static void drain_reports(unsigned limit)
{
    ctx = procedure_owner();
    bms_ble_peer_t result;
    while (limit-- && rtos_pop_from_queue(&advertisements, &result, BEKEN_NO_WAIT) == BK_OK)
        if (ctx->model.job == BMS_JOB_SCANNING) add_scan_result(&result);
}

static void service_task(beken_thread_arg_t arg)
{
    (void)arg;
#ifdef DASHBOARD_PCB1_2
    legacy_ready = easyflash_init() == EF_NO_ERR;
    storage_ready = true; /* U10 operations report success independently of EasyFlash. */
#else
    storage_ready = easyflash_init() == EF_NO_ERR;
#endif
    ctx = &ant; read_binding();
    ctx = &motor; read_binding();
    int ret = bk_ble_gap_register_callback(gap_cb);
    if (ret == BK_OK) ret = bk_ble_gattc_register_callback(gatt_cb);
    if (ret == BK_OK) ret = bk_ble_gattc_app_register(GATT_APP_ID);
    BK_LOGI(TAG, "BLE init ret=%d storage=%u\r\n", ret, storage_ready);
    if (ret != BK_OK) route_event(&(event_t){.type=EV_GATT_REG, .status=ret});
    else register_by = rtos_get_time() + 3000;
    ant.dirty = motor.dirty = true;
    for (;;) {
        event_t e;
        if (rtos_pop_from_queue(&events, &e, 50) == BK_OK) {
            if (e.type == EV_SCAN_END) drain_reports(32);
            route_event(&e);
        }
        drain_reports(8);
        if (register_by && due(rtos_get_time(), register_by))
            route_event(&(event_t){.type=EV_GATT_REG, .status=-1});
        ctx = &ant; tick(); publish();
        ctx = &motor; tick(); publish();
    }
}

bool bms_ble_start(void)
{
    if (rtos_init_queue(&events, "bms_evt", sizeof(event_t), 20) != BK_OK) return false;
    if (rtos_init_queue(&advertisements, "bms_adv", sizeof(bms_ble_peer_t), 16) != BK_OK) goto fail_events;
    if (rtos_init_queue(&ant.snapshots, "bms_view", sizeof(bms_ble_snapshot_t), 1) != BK_OK) goto fail_adv;
    if (rtos_init_queue(&motor.snapshots, "fd_view", sizeof(bms_ble_snapshot_t), 1) != BK_OK) goto fail_ant;
    if (rtos_core1_create_thread(NULL, 4, "bms_ble", service_task, 4096, NULL) == BK_OK) return true;
    rtos_deinit_queue(&motor.snapshots);
fail_ant:
    rtos_deinit_queue(&ant.snapshots);
fail_adv:
    rtos_deinit_queue(&advertisements);
fail_events:
    rtos_deinit_queue(&events);
    return false;
}

static bool enqueue_action(bool controller, bms_ble_action_t action, const bms_ble_peer_t *peer)
{
    static const event_type_t types[] = {EV_SCAN, EV_BIND, EV_UNBIND, EV_RETRY};
    if (!events || (unsigned)action >= sizeof(types) / sizeof(types[0]) || (action == BMS_BLE_BIND && !peer)) return false;
    event_t e = { .type = types[action], .controller = controller };
    if (peer) e.peer = *peer;
    return rtos_push_to_queue(&events, &e, BEKEN_NO_WAIT) == BK_OK;
}

bool bms_ble_take(bms_ble_snapshot_t *out)
{
    return ant.snapshots && rtos_pop_from_queue(&ant.snapshots, out, BEKEN_NO_WAIT) == BK_OK;
}

bool fd_ble_take(bms_ble_snapshot_t *out)
{
    return motor.snapshots && rtos_pop_from_queue(&motor.snapshots, out, BEKEN_NO_WAIT) == BK_OK;
}

bool bms_ble_request(bms_ble_action_t action, const bms_ble_peer_t *peer)
{
    return enqueue_action(false, action, peer);
}

bool fd_ble_request(bms_ble_action_t action, const bms_ble_peer_t *peer)
{
    return enqueue_action(true, action, peer);
}
