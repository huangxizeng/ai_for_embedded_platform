#ifndef EMBEDDED_TYPES_H
#define EMBEDDED_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef enum {
    PID_LINUX = 0,
    PID_STM32 = 1,
    PID_ESP32 = 2,
    PID_WINDOWS = 3,
    PID_HARMONYOS = 4,
} platform_id_t;

typedef enum {
    MODULE_STATE_UNINITIALIZED = 0,
    MODULE_STATE_INITIALIZED,
    MODULE_STATE_RUNNING,
    MODULE_STATE_SUSPENDED,
    MODULE_STATE_ERROR,
} module_state_t;

typedef enum {
    RESULT_OK = 0,
    RESULT_ERROR,
    RESULT_TIMEOUT,
    RESULT_BUSY,
    RESULT_NOT_FOUND,
    RESULT_NO_MEMORY,
    RESULT_INVALID_PARAM,
} result_t;

typedef void (*callback_fn)(void *ctx, const void *data, size_t len);

#endif
