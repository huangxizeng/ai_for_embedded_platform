#include "device/device_state.h"

const device_transition_t device_transitions[] = {
    { "connect",     DEV_STATE_OFFLINE,      DEV_STATE_IDLE },
    { "start",       DEV_STATE_IDLE,         DEV_STATE_RUNNING },
    { "stop",        DEV_STATE_RUNNING,      DEV_STATE_IDLE },
    { "error",       DEV_STATE_RUNNING,      DEV_STATE_ERROR },
    { "error",       DEV_STATE_IDLE,         DEV_STATE_ERROR },
    { "recover",     DEV_STATE_ERROR,        DEV_STATE_IDLE },
    { "maintenance", DEV_STATE_IDLE,         DEV_STATE_MAINTENANCE },
    { "maintenance", DEV_STATE_RUNNING,      DEV_STATE_MAINTENANCE },
    { "restore",     DEV_STATE_MAINTENANCE,  DEV_STATE_IDLE },
    { "disconnect",  DEV_STATE_IDLE,         DEV_STATE_OFFLINE },
    { "disconnect",  DEV_STATE_ERROR,        DEV_STATE_OFFLINE },
    { "disconnect",  DEV_STATE_MAINTENANCE,  DEV_STATE_OFFLINE },
};

const uint32_t device_transitions_count =
    sizeof(device_transitions) / sizeof(device_transitions[0]);
