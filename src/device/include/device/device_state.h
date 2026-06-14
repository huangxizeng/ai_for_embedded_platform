#ifndef DEVICE_STATE_H
#define DEVICE_STATE_H

#include <stdint.h>

typedef enum {
    DEV_STATE_OFFLINE = 0,
    DEV_STATE_IDLE,
    DEV_STATE_RUNNING,
    DEV_STATE_ERROR,
    DEV_STATE_MAINTENANCE,
    DEV_STATE_MAX,
} device_state_t;

typedef struct {
    const char      *name;
    device_state_t   from;
    device_state_t   to;
} device_transition_t;

extern const device_transition_t device_transitions[];
extern const uint32_t device_transitions_count;

#endif
