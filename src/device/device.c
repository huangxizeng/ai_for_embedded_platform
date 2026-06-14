#include "device/device.h"
#include "core/log.h"
#include "hal/hal.h"
#include <string.h>

#define TAG "DEVICE"

static event_bus_t *s_event_bus;
static device_record_t s_devices[DEVICE_MAX_COUNT];
static device_ops_t s_device_ops[DEVICE_MAX_COUNT];
static uint32_t s_device_count;

static device_record_t *find_device(uint32_t id)
{
    for (uint32_t i = 0; i < s_device_count; i++) {
        if (s_devices[i].id == id) return &s_devices[i];
    }
    return NULL;
}

static device_ops_t *find_ops(uint32_t id)
{
    for (uint32_t i = 0; i < s_device_count; i++) {
        if (s_devices[i].id == id) return &s_device_ops[i];
    }
    return NULL;
}

static bool is_valid_transition(device_state_t from, device_state_t to)
{
    for (uint32_t i = 0; i < device_transitions_count; i++) {
        if (device_transitions[i].from == from && device_transitions[i].to == to) {
            return true;
        }
    }
    return false;
}

result_t device_init(event_bus_t *bus)
{
    s_event_bus = bus;
    s_device_count = 0;
    memset(s_devices, 0, sizeof(s_devices));
    memset(s_device_ops, 0, sizeof(s_device_ops));
    LOG_INFO(TAG, "Device manager initialized");
    return RESULT_OK;
}

result_t device_register(uint32_t id, const char *name,
                         const device_ops_t *ops, void *user_data)
{
    if (s_device_count >= DEVICE_MAX_COUNT) return RESULT_NO_MEMORY;
    if (find_device(id)) return RESULT_BUSY;

    device_record_t *dev = &s_devices[s_device_count];
    dev->id = id;
    dev->state = DEV_STATE_OFFLINE;
    dev->last_seen = hal_get_tick_ms();
    dev->error_count = 0;
    dev->user_data = user_data;
    if (name) {
        strncpy(dev->name, name, DEVICE_NAME_LEN - 1);
        dev->name[DEVICE_NAME_LEN - 1] = '\0';
    } else {
        dev->name[0] = '\0';
    }

    if (ops) {
        s_device_ops[s_device_count] = *ops;
    }

    s_device_count++;

    if (s_event_bus) {
        event_t evt = {
            .type = EVT_DEVICE_REGISTERED,
            .timestamp = dev->last_seen,
            .source_id = id,
        };
        event_bus_publish(s_event_bus, &evt);
    }

    LOG_INFO(TAG, "Device registered: id=%u name=%s", id, name ? name : "");
    return RESULT_OK;
}

result_t device_unregister(uint32_t id)
{
    for (uint32_t i = 0; i < s_device_count; i++) {
        if (s_devices[i].id == id) {
            s_devices[i] = s_devices[s_device_count - 1];
            s_device_ops[i] = s_device_ops[s_device_count - 1];
            s_device_count--;
            return RESULT_OK;
        }
    }
    return RESULT_NOT_FOUND;
}

result_t device_set_state(uint32_t id, device_state_t new_state)
{
    device_record_t *dev = find_device(id);
    if (!dev) return RESULT_NOT_FOUND;

    if (!is_valid_transition(dev->state, new_state)) {
        LOG_WARN(TAG, "Invalid state transition: %u -> %u", dev->state, new_state);
        return RESULT_ERROR;
    }

    device_state_t old_state = dev->state;
    dev->state = new_state;
    dev->last_seen = hal_get_tick_ms();

    device_ops_t *ops = find_ops(id);
    if (ops && ops->on_state_change) {
        ops->on_state_change(dev, old_state, new_state);
    }

    if (s_event_bus) {
        event_t evt = {
            .type = EVT_DEVICE_STATE_CHANGED,
            .timestamp = dev->last_seen,
            .source_id = id,
            .data_len = sizeof(new_state),
        };
        memcpy(evt.data, &new_state, sizeof(new_state));
        event_bus_publish(s_event_bus, &evt);
    }

    LOG_INFO(TAG, "Device %u state: %u -> %u", id, old_state, new_state);
    return RESULT_OK;
}

result_t device_get_state(uint32_t id, device_state_t *state)
{
    device_record_t *dev = find_device(id);
    if (!dev || !state) return RESULT_NOT_FOUND;
    *state = dev->state;
    return RESULT_OK;
}

result_t device_get_record(uint32_t id, device_record_t *record)
{
    device_record_t *dev = find_device(id);
    if (!dev || !record) return RESULT_NOT_FOUND;
    *record = *dev;
    return RESULT_OK;
}

result_t device_get_all(device_record_t *records, uint32_t max_count,
                        uint32_t *actual_count)
{
    if (!records || !actual_count) return RESULT_INVALID_PARAM;
    uint32_t count = s_device_count < max_count ? s_device_count : max_count;
    memcpy(records, s_devices, count * sizeof(device_record_t));
    *actual_count = count;
    return RESULT_OK;
}

result_t device_record_error(uint32_t id, const char *msg)
{
    device_record_t *dev = find_device(id);
    if (!dev) return RESULT_NOT_FOUND;

    dev->error_count++;
    dev->last_seen = hal_get_tick_ms();

    device_ops_t *ops = find_ops(id);
    if (ops && ops->on_error) {
        ops->on_error(dev, msg);
    }

    LOG_WARN(TAG, "Device %u error: %s (count=%u)", id, msg ? msg : "", dev->error_count);
    return RESULT_OK;
}

void device_deinit(void)
{
    s_event_bus = NULL;
    s_device_count = 0;
    memset(s_devices, 0, sizeof(s_devices));
    memset(s_device_ops, 0, sizeof(s_device_ops));
}
