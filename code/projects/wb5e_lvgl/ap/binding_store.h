#pragma once
#include "bms_ble.h"

/* Keep the v1 payload byte-compatible with existing EasyFlash entries. */
typedef struct {
    uint8_t version, present, address_type, address[6];
    char name[sizeof(((bms_ble_peer_t *)0)->name)];
} binding_record_t;

enum { STORE_VERSION = 1 };
typedef enum { BIND_IO_ERROR, BIND_BLANK, BIND_VALID, BIND_INVALID } binding_result_t;

/* The BLE service is the sole caller. The I2C0 worker executes the transfers. */
binding_result_t binding_load(bool controller, binding_record_t *out);
bool binding_save(bool controller, const binding_record_t *record);
void binding_store_poll(void);
