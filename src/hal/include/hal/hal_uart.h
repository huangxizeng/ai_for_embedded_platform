#ifndef HAL_UART_H
#define HAL_UART_H

#include "core/types.h"

typedef enum {
    UART_PORT_0 = 0,
    UART_PORT_1,
    UART_PORT_MAX,
} uart_port_t;

typedef struct {
    uint32_t baudrate;
    uint8_t  data_bits;
    uint8_t  stop_bits;
    uint8_t  parity;
    bool     flow_control;
    uint8_t  de_pin;
} uart_config_t;

typedef void (*uart_rx_cb)(uart_port_t port, uint8_t byte, void *user_data);

result_t hal_uart_init(uart_port_t port, const uart_config_t *config);
result_t hal_uart_send(uart_port_t port, const uint8_t *data,
                       size_t len, uint32_t timeout_ms);
result_t hal_uart_receive(uart_port_t port, uint8_t *buf, size_t len,
                          size_t *received, uint32_t timeout_ms);
result_t hal_uart_set_rx_callback(uart_port_t port,
                                  uart_rx_cb cb, void *user_data);
void     hal_uart_deinit(uart_port_t port);

#endif
