#ifndef COMM_UART_H
#define COMM_UART_H

#include "comm.h"
#include "hal/hal_uart.h"
#include "core/config.h"

result_t comm_uart_create(comm_handle_t *handle, uart_port_t port,
                          const uart_config_t *uart_cfg, uart_interface_t interface);

#endif
