#ifndef COMM_H
#define COMM_H

#include "core/types.h"

typedef enum {
    COMM_TYPE_DIO = 0,
    COMM_TYPE_RS232,
    COMM_TYPE_UART,
    COMM_TYPE_RS485,
    COMM_TYPE_TTL,
    COMM_TYPE_BLE,
    COMM_TYPE_HTTP,
    COMM_TYPE_MAX,
} comm_type_t;

typedef void (*comm_rx_cb)(comm_type_t type, const uint8_t *data,
                           size_t len, void *user_data);

typedef struct comm_ops {
    comm_type_t type;
    const char *name;
    result_t (*init)(void *ctx);
    result_t (*send)(void *ctx, const uint8_t *data, size_t len);
    result_t (*receive)(void *ctx, uint8_t *buf, size_t len,
                        size_t *actual, uint32_t timeout_ms);
    result_t (*set_rx_callback)(void *ctx, comm_rx_cb cb, void *user_data);
    bool     (*is_connected)(void *ctx);
    void     (*deinit)(void *ctx);
} comm_ops_t;

typedef struct {
    const comm_ops_t *ops;
    void *ctx;
    comm_rx_cb rx_cb;
    void *rx_user_data;
} comm_handle_t;

result_t comm_init(comm_handle_t *handle, const comm_ops_t *ops, void *ctx);
result_t comm_send(comm_handle_t *handle, const uint8_t *data, size_t len);
result_t comm_receive(comm_handle_t *handle, uint8_t *buf, size_t len,
                      size_t *actual, uint32_t timeout_ms);
result_t comm_set_rx(comm_handle_t *handle, comm_rx_cb cb, void *user_data);
bool     comm_is_connected(comm_handle_t *handle);

#endif
