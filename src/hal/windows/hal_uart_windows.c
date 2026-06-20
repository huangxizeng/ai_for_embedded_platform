#ifdef _WIN32
#include <windows.h>
#endif
#include "hal/hal.h"
#include <string.h>

typedef struct {
    bool         initialized;
    uart_config_t config;
    uart_rx_cb   rx_callback;
    void        *rx_user_data;
} uart_ctx_t;

static uart_ctx_t g_uart_ctx[UART_PORT_MAX];

result_t hal_uart_init(uart_port_t port, const uart_config_t *config)
{
    if (port >= UART_PORT_MAX || !config) return RESULT_INVALID_PARAM;
    g_uart_ctx[port].initialized = true;
    g_uart_ctx[port].config = *config;
    return RESULT_OK;
}

result_t hal_uart_send(uart_port_t port, const uint8_t *data,
                       size_t len, uint32_t timeout_ms)
{
    (void)timeout_ms;
    if (port >= UART_PORT_MAX || !g_uart_ctx[port].initialized) return RESULT_INVALID_PARAM;
    return RESULT_OK;
}

result_t hal_uart_receive(uart_port_t port, uint8_t *buf, size_t len,
                          size_t *received, uint32_t timeout_ms)
{
    (void)timeout_ms;
    if (port >= UART_PORT_MAX || !g_uart_ctx[port].initialized) return RESULT_INVALID_PARAM;
    if (!buf || !received) return RESULT_INVALID_PARAM;
    *received = 0;
    return RESULT_OK;
}

result_t hal_uart_set_rx_callback(uart_port_t port, uart_rx_cb cb, void *user_data)
{
    if (port >= UART_PORT_MAX) return RESULT_INVALID_PARAM;
    g_uart_ctx[port].rx_callback = cb;
    g_uart_ctx[port].rx_user_data = user_data;
    return RESULT_OK;
}

result_t hal_uart_simulate_rx(uart_port_t port, uint8_t byte)
{
    if (port >= UART_PORT_MAX || !g_uart_ctx[port].initialized) return RESULT_INVALID_PARAM;
    if (g_uart_ctx[port].rx_callback) {
        g_uart_ctx[port].rx_callback(port, byte, g_uart_ctx[port].rx_user_data);
    }
    return RESULT_OK;
}

void hal_uart_deinit(uart_port_t port)
{
    if (port < UART_PORT_MAX) {
        memset(&g_uart_ctx[port], 0, sizeof(uart_ctx_t));
    }
}
