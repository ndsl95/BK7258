#include "bms_ble.h"

/* The startup demo waits for one initial snapshot from each data source. */
static bool battery_pending, motor_pending;

bool bms_ble_start(void)
{
    battery_pending = motor_pending = true;
    return true;
}

static bool take_offline(bool *pending, bms_ble_snapshot_t *out)
{
    if (!*pending || !out) return false;
    *pending = false;
    *out = (bms_ble_snapshot_t){
        .state = BMS_LINK_UNBOUND,
        .job = BMS_JOB_UNAVAILABLE,
        .job_revision = 1,
    };
    return true;
}

bool bms_ble_take(bms_ble_snapshot_t *out)
{
    return take_offline(&battery_pending, out);
}

bool fd_ble_take(bms_ble_snapshot_t *out)
{
    return take_offline(&motor_pending, out);
}

bool bms_ble_request(bms_ble_action_t action, const bms_ble_peer_t *peer)
{
    (void)action;
    (void)peer;
    return false;
}

bool fd_ble_request(bms_ble_action_t action, const bms_ble_peer_t *peer)
{
    (void)action;
    (void)peer;
    return false;
}
