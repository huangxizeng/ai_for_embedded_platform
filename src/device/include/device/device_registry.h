#ifndef DEVICE_REGISTRY_H
#define DEVICE_REGISTRY_H

#include "device/device.h"

result_t device_registry_init(void);
result_t device_registry_add(uint32_t id, const char *name,
                             device_state_t state, const device_ops_t *ops);
result_t device_registry_remove(uint32_t id);
result_t device_registry_get(uint32_t id, device_record_t **record);
result_t device_registry_get_all(device_record_t *records, uint32_t max_count,
                                 uint32_t *actual_count);
uint32_t device_registry_get_count(void);
result_t device_registry_set_state(uint32_t id, device_state_t state);
result_t device_registry_record_error(uint32_t id, const char *msg);

#endif
