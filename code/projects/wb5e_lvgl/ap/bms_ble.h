#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "dashboard_model.h"
#include "motor_sample.h"

#define BMS_BLE_RESULTS 9
#define BMS_BLE_RETRIES 3

typedef enum {
    BMS_LINK_UNBOUND, BMS_LINK_CONNECTING, BMS_LINK_WAITING, BMS_LINK_ONLINE, BMS_LINK_FAILED,
} bms_link_state_t;

typedef enum {
    BMS_JOB_NONE, BMS_JOB_SCANNING, BMS_JOB_SCAN_DONE, BMS_JOB_SCAN_ERROR,
    BMS_JOB_BINDING, BMS_JOB_BOUND, BMS_JOB_BIND_ERROR,
    BMS_JOB_UNBINDING, BMS_JOB_UNBOUND, BMS_JOB_UNBIND_ERROR, BMS_JOB_UNAVAILABLE,
} bms_ble_job_t;

typedef struct {
    uint8_t address[6];
    uint8_t address_type;
    int8_t rssi;
    char name[25];
} bms_ble_peer_t;

typedef struct {
    bms_ble_peer_t bound, results[BMS_BLE_RESULTS];
    bms_link_state_t state;
    bms_ble_job_t job;
    uint32_t job_revision;
    uint8_t count, retry, seconds;
    bool has_binding, storage_error;
    bms_sample_t sample;
    fd_sample_t motor;
} bms_ble_snapshot_t;

typedef enum { BMS_BLE_SCAN, BMS_BLE_BIND, BMS_BLE_UNBIND, BMS_BLE_RETRY } bms_ble_action_t;

bool bms_ble_start(void);
bool bms_ble_request(bms_ble_action_t action, const bms_ble_peer_t *peer);
bool bms_ble_take(bms_ble_snapshot_t *snapshot);
bool fd_ble_request(bms_ble_action_t action, const bms_ble_peer_t *peer);
bool fd_ble_take(bms_ble_snapshot_t *snapshot);
