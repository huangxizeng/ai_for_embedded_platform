#include "device/device.h"
#include "core/log.h"
#include <string.h>

#define TAG "DEVICE_REGISTRY"

static device_record_t s_devices[DEVICE_MAX_COUNT];
static device_ops_t s_ops[DEVICE_MAX_COUNT];
static uint32_t s_device_count = 0;

result_t device_registry_init(void)
{
    s_device_count = 0;
    memset(s_devices, 0, sizeof(s_devices));
    memset(s_ops, 0, sizeof(s_ops));
    LOG_INFO(TAG, "Device registry initialized");
    return RESULT_OK;
}

result_t device_registry_add(uint32_t id, const char *name,
                             device_state_t state, const device_ops_t *ops)
{
    if (s_device_count >= DEVICE_MAX_COUNT) return RESULT_NO_MEMORY;
    if (!name) return RESULT_INVALID_PARAM;

    for (uint32_t i = 0; i < s_device_count; i++) {
        if (s_devices[i].id == id) return RESULT_BUSY;
    }

    device_record_t *dev = &s_devices[s_device_count];
    dev->id = id;
    strncpy(dev->name, name, DEVICE_NAME_LEN - 1);
    dev->name[DEVICE_NAME_LEN - 1] = '\0';
    dev->state = state;
    dev->last_seen = 0;
    dev->error_count = 0;

    if (ops) {
        s_ops[s_device_count] = *ops;
    }

    s_device_count++;
    LOG_INFO(TAG, "Device registered: id=%u name=%s state=%d", id, name, state);
    return RESULT_OK;
}

result_t device_registry_remove(uint32_t id)
{
    for (uint32_t i = 0; i < s_device_count; i++) {
        if (s_devices[i].id == id) {
            s_devices[i] = s_devices[s_device_count - 1];
            s_ops[i] = s_ops[s_device_count - 1];
            s_device_count--;
            LOG_INFO(TAG, "Device removed: id=%u", id);
            return RESULT_OK;
        }
    }
    return RESULT_NOT_FOUND;
}

result_t device_registry_get(uint32_t id, device_record_t **record)
{
    if (!record) return RESULT_INVALID_PARAM;
    for (uint32_t i = 0; i < s_device_count; i++) {
        if (s_devices[i].id == id) {
            *record = &s_devices[i];
            return RESULT_OK;
        }
    }
    return RESULT_NOT_FOUND;
}

result_t device_registry_get_all(device_record_t *records, uint32_t max_count,
                                 uint32_t *actual_count)
{
    if (!records || !actual_count) return RESULT_INVALID_PARAM;
    uint32_t count = (s_device_count < max_count) ? s_device_count : max_count;
    memcpy(records, s_devices, count * sizeof(device_record_t));
    *actual_count = count;
    return RESULT_OK;
}

uint32_t device_registry_get_count(void)
{
    return s_device_count;
}

result_t device_registry_set_state(uint32_t id, device_state_t state)
{
    for (uint32_t i = 0; i < s_device_count; i++) {
        if (s_devices[i].id == id) {
            device_state_t old = s_devices[i].state;
            s_devices[i].state = state;
            s_devices[i].last_seen = hal_get_tick_ms();
            if (s_ops[i].on_state_change) {
                s_ops[i].on_state_change(&s_devices[i], old, state);
            }
            return RESULT_OK;
        }
    }
    return RESULT_NOT_FOUND;
}

result_t device_registry_record_error(uint32_t id, const char *msg)
{
    for (uint32_t i = 0; i < s_device_count; i++) {
        if (s_devices[i].id == id) {
            s_devices[i].error_count++;
            s_devices[i].last_seen = hal_get_tick_ms();
            if (s_ops[i].on_error) {
                s_ops[i].on_error(&s_devices[i], msg);
            }
            return RESULT_OK;
        }
    }
    return RESULT_NOT_FOUND;
}
