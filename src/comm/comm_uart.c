#include "comm/comm_uart.h"
#include "hal/hal.h"

typedef struct {
    uart_port_t port;
    bool rs485_mode;
} uart_comm_ctx_t;

static result_t uart_comm_init(void *ctx)
{
    (void)ctx;
    return RESULT_OK;
}

static result_t uart_comm_send(void *ctx, const uint8_t *data, size_t len)
{
    uart_comm_ctx_t *uctx = (uart_comm_ctx_t *)ctx;
    return hal_uart_send(uctx->port, data, len, 1000);
}

static result_t uart_comm_receive(void *ctx, uint8_t *buf, size_t len,
                                  size_t *actual, uint32_t timeout_ms)
{
    uart_comm_ctx_t *uctx = (uart_comm_ctx_t *)ctx;
    return hal_uart_receive(uctx->port, buf, len, actual, timeout_ms);
}

static result_t uart_comm_set_rx(void *ctx, comm_rx_cb cb, void *user_data)
{
    (void)ctx;
    (void)cb;
    (void)user_data;
    return RESULT_OK;
}

static bool uart_comm_is_connected(void *ctx)
{
    (void)ctx;
    return true;
}

static void uart_comm_deinit(void *ctx)
{
    uart_comm_ctx_t *uctx = (uart_comm_ctx_t *)ctx;
    hal_uart_deinit(uctx->port);
}

static const comm_ops_t uart_ops = {
    .type = COMM_TYPE_UART,
    .name = "UART",
    .init = uart_comm_init,
    .send = uart_comm_send,
    .receive = uart_comm_receive,
    .set_rx_callback = uart_comm_set_rx,
    .is_connected = uart_comm_is_connected,
    .deinit = uart_comm_deinit,
};

static const comm_ops_t rs485_ops = {
    .type = COMM_TYPE_RS485,
    .name = "RS485",
    .init = uart_comm_init,
    .send = uart_comm_send,
    .receive = uart_comm_receive,
    .set_rx_callback = uart_comm_set_rx,
    .is_connected = uart_comm_is_connected,
    .deinit = uart_comm_deinit,
};

result_t comm_uart_create(comm_handle_t *handle, uart_port_t port,
                          const uart_config_t *uart_cfg, bool rs485_mode)
{
    if (!handle) return RESULT_INVALID_PARAM;
    static uart_comm_ctx_t ctx;
    ctx.port = port;
    ctx.rs485_mode = rs485_mode;

    result_t ret = hal_uart_init(port, uart_cfg);
    if (ret != RESULT_OK) return ret;

    return comm_init(handle, rs485_mode ? &rs485_ops : &uart_ops, &ctx);
}
