#ifndef DEVICE_H
#define DEVICE_H

#include "core/types.h"
#include "device_state.h"
#include "core/event_bus.h"

#define DEVICE_MAX_COUNT  32
#define DEVICE_NAME_LEN   32

typedef struct {
    uint32_t        id;
    char            name[DEVICE_NAME_LEN];
    device_state_t  state;
    uint32_t        last_seen;
    uint32_t        error_count;
    void           *user_data;
} device_record_t;

typedef struct device_ops {
    result_t (*on_state_change)(device_record_t *dev,
                                device_state_t from, device_state_t to);
    result_t (*on_error)(device_record_t *dev, const char *msg);
} device_ops_t;

result_t device_init(event_bus_t *bus);
result_t device_register(uint32_t id, const char *name,
                         const device_ops_t *ops, void *user_data);
result_t device_unregister(uint32_t id);
result_t device_set_state(uint32_t id, device_state_t new_state);
result_t device_get_state(uint32_t id, device_state_t *state);
result_t device_get_record(uint32_t id, device_record_t *record);
result_t device_get_all(device_record_t *records, uint32_t max_count,
                        uint32_t *actual_count);
result_t device_record_error(uint32_t id, const char *msg);
void     device_deinit(void);

#endif
