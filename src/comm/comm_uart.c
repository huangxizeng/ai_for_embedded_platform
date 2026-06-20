#include "comm/comm_uart.h"
#include "hal/hal.h"

typedef struct {
    uart_port_t      port;
    uart_interface_t interface;
    uint8_t          de_pin;
} uart_comm_ctx_t;

static result_t uart_comm_init(void *ctx)
{
    (void)ctx;
    return RESULT_OK;
}

static result_t uart_comm_send(void *ctx, const uint8_t *data, size_t len)
{
    uart_comm_ctx_t *uctx = (uart_comm_ctx_t *)ctx;

    if (uctx->interface == UART_IF_RS485 && uctx->de_pin != 0xFF) {
        hal_gpio_write(uctx->de_pin, true);
    }

    result_t ret = hal_uart_send(uctx->port, data, len, 1000);

    if (uctx->interface == UART_IF_RS485 && uctx->de_pin != 0xFF) {
        hal_gpio_write(uctx->de_pin, false);
    }

    return ret;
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
    if (uctx->de_pin != 0xFF) {
        hal_gpio_deinit(uctx->de_pin);
    }
    hal_uart_deinit(uctx->port);
}

static const comm_ops_t rs232_ops = {
    .type = COMM_TYPE_RS232,
    .name = "RS232",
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

static const comm_ops_t ttl_ops = {
    .type = COMM_TYPE_TTL,
    .name = "TTL",
    .init = uart_comm_init,
    .send = uart_comm_send,
    .receive = uart_comm_receive,
    .set_rx_callback = uart_comm_set_rx,
    .is_connected = uart_comm_is_connected,
    .deinit = uart_comm_deinit,
};

result_t comm_uart_create(comm_handle_t *handle, uart_port_t port,
                          const uart_config_t *uart_cfg, uart_interface_t interface)
{
    if (!handle) return RESULT_INVALID_PARAM;
    static uart_comm_ctx_t ctx;
    ctx.port = port;
    ctx.interface = interface;
    ctx.de_pin = uart_cfg->de_pin;

    result_t ret = hal_uart_init(port, uart_cfg);
    if (ret != RESULT_OK) return ret;

    if (interface == UART_IF_RS485 && ctx.de_pin != 0xFF) {
        gpio_config_t gpio_cfg = {
            .mode = GPIO_MODE_OUTPUT,
            .pull = GPIO_PULL_NONE,
            .irq_mode = GPIO_IRQ_NONE,
        };
        hal_gpio_init(ctx.de_pin, &gpio_cfg);
        hal_gpio_write(ctx.de_pin, false);
    }

    const comm_ops_t *ops;
    switch (interface) {
    case UART_IF_RS485: ops = &rs485_ops; break;
    case UART_IF_TTL:   ops = &ttl_ops;   break;
    case UART_IF_RS232:
    default:            ops = &rs232_ops;  break;
    }

    return comm_init(handle, ops, &ctx);
}
