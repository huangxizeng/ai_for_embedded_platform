#include "hal/hal.h"
#include <string.h>

platform_id_t hal_get_platform(void)
{
    return PID_STM32;
}

void hal_init_all(void)
{
}

void hal_deinit_all(void)
{
}

/* ===== GPIO ===== */

typedef struct {
    bool initialized;
    gpio_mode_t mode;
    bool state;
} gpio_ctx_t;

static gpio_ctx_t g_gpio_ctx[16];

result_t hal_gpio_init(uint8_t pin, const gpio_config_t *config)
{
    if (!config || pin >= 16) return RESULT_INVALID_PARAM;
    g_gpio_ctx[pin].initialized = true;
    g_gpio_ctx[pin].mode = config->mode;
    return RESULT_OK;
}

result_t hal_gpio_write(uint8_t pin, bool state)
{
    if (pin >= 16 || !g_gpio_ctx[pin].initialized) return RESULT_INVALID_PARAM;
    g_gpio_ctx[pin].state = state;
    return RESULT_OK;
}

result_t hal_gpio_read(uint8_t pin, bool *state)
{
    if (pin >= 16 || !g_gpio_ctx[pin].initialized || !state) return RESULT_INVALID_PARAM;
    *state = g_gpio_ctx[pin].state;
    return RESULT_OK;
}

result_t hal_gpio_toggle(uint8_t pin)
{
    if (pin >= 16 || !g_gpio_ctx[pin].initialized) return RESULT_INVALID_PARAM;
    g_gpio_ctx[pin].state = !g_gpio_ctx[pin].state;
    return RESULT_OK;
}

void hal_gpio_deinit(uint8_t pin)
{
    if (pin < 16) memset(&g_gpio_ctx[pin], 0, sizeof(gpio_ctx_t));
}

/* ===== UART ===== */

typedef struct {
    bool initialized;
    uart_config_t config;
} uart_ctx_t;

static uart_ctx_t g_uart_ctx[UART_PORT_MAX];

result_t hal_uart_init(uart_port_t port, const uart_config_t *config)
{
    if (port >= UART_PORT_MAX || !config) return RESULT_INVALID_PARAM;
    g_uart_ctx[port].initialized = true;
    g_uart_ctx[port].config = *config;
    return RESULT_OK;
}

result_t hal_uart_send(uart_port_t port, const uint8_t *data, size_t len, uint32_t timeout_ms)
{
    (void)timeout_ms;
    if (port >= UART_PORT_MAX || !g_uart_ctx[port].initialized) return RESULT_INVALID_PARAM;
    (void)data; (void)len;
    return RESULT_OK;
}

result_t hal_uart_receive(uart_port_t port, uint8_t *buf, size_t len, size_t *received, uint32_t timeout_ms)
{
    (void)timeout_ms;
    if (port >= UART_PORT_MAX || !g_uart_ctx[port].initialized) return RESULT_INVALID_PARAM;
    if (!buf || !received) return RESULT_INVALID_PARAM;
    *received = 0;
    return RESULT_OK;
}

result_t hal_uart_set_rx_callback(uart_port_t port, uart_rx_cb cb, void *user_data)
{
    (void)port; (void)cb; (void)user_data;
    return RESULT_OK;
}

void hal_uart_deinit(uart_port_t port)
{
    if (port < UART_PORT_MAX) memset(&g_uart_ctx[port], 0, sizeof(uart_ctx_t));
}

/* ===== Flash ===== */

result_t hal_flash_init(flash_region_t region) { (void)region; return RESULT_OK; }
result_t hal_flash_read(flash_region_t region, uint32_t addr, uint8_t *buf, size_t len)
{ (void)region; (void)addr; memset(buf, 0xFF, len); return RESULT_OK; }
result_t hal_flash_write(flash_region_t region, uint32_t addr, const uint8_t *buf, size_t len)
{ (void)region; (void)addr; (void)buf; (void)len; return RESULT_OK; }
result_t hal_flash_erase(flash_region_t region, uint32_t addr, size_t len)
{ (void)region; (void)addr; (void)len; return RESULT_OK; }
result_t hal_flash_get_info(flash_region_t region, flash_info_t *info)
{
    (void)region;
    if (!info) return RESULT_INVALID_PARAM;
    info->total_size = 512 * 1024;
    info->sector_size = 16 * 1024;
    info->write_size = 1;
    return RESULT_OK;
}
void hal_flash_deinit(flash_region_t region) { (void)region; }

/* ===== Timer ===== */

uint32_t hal_get_tick_ms(void)
{
    static uint32_t tick = 0;
    tick += 1;
    return tick;
}

void hal_delay_ms(uint32_t ms)
{
    for (volatile uint32_t i = 0; i < ms * 120000; i++) { __asm volatile("nop"); }
}

typedef struct {
    bool active;
    uint32_t interval_ms;
    timer_cb callback;
    void *user_data;
} timer_entry_t;

static timer_entry_t g_timers[8];

result_t hal_timer_create(const timer_config_t *config, timer_handle_t *handle)
{
    if (!config || !handle) return RESULT_INVALID_PARAM;
    for (int i = 0; i < 8; i++) {
        if (!g_timers[i].active) {
            g_timers[i].interval_ms = config->interval_ms;
            g_timers[i].callback = config->callback;
            g_timers[i].user_data = config->user_data;
            *handle = (timer_handle_t)(intptr_t)(i + 1);
            return RESULT_OK;
        }
    }
    return RESULT_NO_MEMORY;
}

result_t hal_timer_start(timer_handle_t handle)
{
    int idx = (int)(intptr_t)handle - 1;
    if (idx < 0 || idx >= 8) return RESULT_INVALID_PARAM;
    g_timers[idx].active = true;
    return RESULT_OK;
}

result_t hal_timer_stop(timer_handle_t handle)
{
    int idx = (int)(intptr_t)handle - 1;
    if (idx < 0 || idx >= 8) return RESULT_INVALID_PARAM;
    g_timers[idx].active = false;
    return RESULT_OK;
}

result_t hal_timer_delete(timer_handle_t handle)
{
    int idx = (int)(intptr_t)handle - 1;
    if (idx < 0 || idx >= 8) return RESULT_INVALID_PARAM;
    memset(&g_timers[idx], 0, sizeof(timer_entry_t));
    return RESULT_OK;
}

#if !defined(STM32WB)
/* BLE stub when STM32WB not available */
result_t hal_ble_init(const ble_config_t *config) { (void)config; return RESULT_OK; }
result_t hal_ble_send(const uint8_t *data, size_t len) { (void)data; (void)len; return RESULT_OK; }
result_t hal_ble_receive(uint8_t *buf, size_t len, size_t *actual, uint32_t timeout_ms) { (void)buf; (void)len; (void)timeout_ms; if(actual)*actual=0; return RESULT_OK; }
result_t hal_ble_start_advertising(void) { return RESULT_OK; }
result_t hal_ble_stop_advertising(void) { return RESULT_OK; }
result_t hal_ble_start_scan(void) { return RESULT_OK; }
result_t hal_ble_stop_scan(void) { return RESULT_OK; }
result_t hal_ble_connect(const uint8_t *addr) { (void)addr; return RESULT_OK; }
result_t hal_ble_disconnect(void) { return RESULT_OK; }
bool hal_ble_is_connected(void) { return false; }
bool hal_ble_is_scanning(void) { return false; }
void hal_ble_deinit(void) {}
#endif

/* ===== Network ===== */

result_t hal_network_init(void) { return RESULT_OK; }
result_t hal_network_connect(void) { return RESULT_OK; }
result_t hal_network_disconnect(void) { return RESULT_OK; }
result_t hal_network_get_info(network_info_t *info)
{
    if (!info) return RESULT_INVALID_PARAM;
    memset(info, 0, sizeof(network_info_t));
    return RESULT_OK;
}
result_t hal_http_server_start(uint16_t port, http_request_cb handler, void *ctx)
{ (void)port; (void)handler; (void)ctx; return RESULT_OK; }
result_t hal_http_server_stop(void) { return RESULT_OK; }
void hal_network_deinit(void) {}
