#include "comm/comm_ble.h"
#include "hal/hal.h"
#include <string.h>

typedef struct {
    char name[32];
} ble_comm_ctx_t;

static ble_comm_ctx_t s_ble_ctx;

static result_t ble_comm_init(void *ctx)
{
    ble_comm_ctx_t *bctx = (ble_comm_ctx_t *)ctx;
    ble_config_t cfg = {
        .device_name = bctx->name,
    };
    return hal_ble_init(&cfg);
}

static result_t ble_comm_send(void *ctx, const uint8_t *data, size_t len)
{
    (void)ctx;
    return hal_ble_send(data, len);
}

static result_t ble_comm_receive(void *ctx, uint8_t *buf, size_t len,
                                 size_t *actual, uint32_t timeout_ms)
{
    (void)ctx;
    (void)buf;
    (void)len;
    (void)timeout_ms;
    if (actual) *actual = 0;
    return RESULT_OK;
}

static bool ble_comm_is_connected(void *ctx)
{
    (void)ctx;
    return hal_ble_is_connected();
}

static void ble_comm_deinit(void *ctx)
{
    (void)ctx;
    hal_ble_deinit();
}

static const comm_ops_t ble_ops = {
    .type = COMM_TYPE_BLE,
    .name = "BLE",
    .init = ble_comm_init,
    .send = ble_comm_send,
    .receive = ble_comm_receive,
    .set_rx_callback = NULL,
    .is_connected = ble_comm_is_connected,
    .deinit = ble_comm_deinit,
};

result_t comm_ble_create(comm_handle_t *handle, const char *device_name)
{
    if (!handle) return RESULT_INVALID_PARAM;
    memset(&s_ble_ctx, 0, sizeof(ble_comm_ctx_t));
    if (device_name) {
        strncpy(s_ble_ctx.name, device_name, sizeof(s_ble_ctx.name) - 1);
    }
    return comm_init(handle, &ble_ops, &s_ble_ctx);
}
