#include "comm/comm_http.h"
#include "hal/hal.h"

typedef struct {
    uint16_t port;
} http_comm_ctx_t;

static http_comm_ctx_t s_http_ctx;

static result_t http_comm_init(void *ctx)
{
    http_comm_ctx_t *hctx = (http_comm_ctx_t *)ctx;
    return hal_http_server_start(hctx->port, NULL, NULL);
}

static result_t http_comm_send(void *ctx, const uint8_t *data, size_t len)
{
    (void)ctx;
    (void)data;
    (void)len;
    return RESULT_OK;
}

static result_t http_comm_receive(void *ctx, uint8_t *buf, size_t len,
                                  size_t *actual, uint32_t timeout_ms)
{
    (void)ctx;
    (void)buf;
    (void)len;
    (void)timeout_ms;
    if (actual) *actual = 0;
    return RESULT_OK;
}

static bool http_comm_is_connected(void *ctx)
{
    (void)ctx;
    network_info_t info;
    hal_network_get_info(&info);
    return info.is_connected;
}

static void http_comm_deinit(void *ctx)
{
    (void)ctx;
    hal_http_server_stop();
}

static const comm_ops_t http_ops = {
    .type = COMM_TYPE_HTTP,
    .name = "HTTP",
    .init = http_comm_init,
    .send = http_comm_send,
    .receive = http_comm_receive,
    .set_rx_callback = NULL,
    .is_connected = http_comm_is_connected,
    .deinit = http_comm_deinit,
};

result_t comm_http_create(comm_handle_t *handle, uint16_t port)
{
    if (!handle) return RESULT_INVALID_PARAM;
    s_http_ctx.port = port;
    return comm_init(handle, &http_ops, &s_http_ctx);
}
