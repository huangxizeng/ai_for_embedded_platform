#ifndef ALERT_TYPES_H
#define ALERT_TYPES_H

#include <stdint.h>

typedef enum {
    ALERT_TYPE_NONE = 0,
    ALERT_TYPE_TEMPERATURE_HIGH,
    ALERT_TYPE_TEMPERATURE_LOW,
    ALERT_TYPE_PRESSURE_HIGH,
    ALERT_TYPE_COMM_LOST,
    ALERT_TYPE_DEVICE_FAULT,
    ALERT_TYPE_USER_DEFINED,
    ALERT_TYPE_MAX,
} alert_type_t;

typedef enum {
    ALERT_LEVEL_INFO = 0,
    ALERT_LEVEL_WARNING,
    ALERT_LEVEL_CRITICAL,
    ALERT_LEVEL_EMERGENCY,
} alert_level_t;

typedef enum {
    ALERT_STATE_ACTIVE = 0,
    ALERT_STATE_ACKNOWLEDGED,
    ALERT_STATE_CLEARED,
} alert_state_t;

typedef struct {
    uint32_t       id;
    alert_type_t   type;
    alert_level_t  level;
    alert_state_t  state;
    uint32_t       timestamp;
    char           message[64];
} alert_record_t;

#endif
