#ifdef _WIN32
#include <windows.h>
#endif
#include "hal/hal.h"
#include <string.h>

typedef struct {
    bool         initialized;
    gpio_mode_t  mode;
    bool         state;
    gpio_irq_cb  irq_callback;
    void        *irq_user_data;
} gpio_ctx_t;

static gpio_ctx_t g_gpio_ctx[256];

static void trigger_irq(uint8_t pin)
{
    if (g_gpio_ctx[pin].irq_callback) {
        g_gpio_ctx[pin].irq_callback(pin, g_gpio_ctx[pin].irq_user_data);
    }
}

result_t hal_gpio_init(uint8_t pin, const gpio_config_t *config)
{
    if (!config) return RESULT_INVALID_PARAM;
    g_gpio_ctx[pin].initialized = true;
    g_gpio_ctx[pin].mode = config->mode;
    g_gpio_ctx[pin].state = false;
    g_gpio_ctx[pin].irq_callback = config->irq_callback;
    g_gpio_ctx[pin].irq_user_data = config->irq_user_data;
    return RESULT_OK;
}

result_t hal_gpio_write(uint8_t pin, bool state)
{
    if (!g_gpio_ctx[pin].initialized) return RESULT_INVALID_PARAM;
    bool old_state = g_gpio_ctx[pin].state;
    g_gpio_ctx[pin].state = state;

    if (g_gpio_ctx[pin].mode == GPIO_MODE_OUTPUT &&
        g_gpio_ctx[pin].irq_callback) {
        if (state != old_state) {
            trigger_irq(pin);
        }
    }
    return RESULT_OK;
}

result_t hal_gpio_read(uint8_t pin, bool *state)
{
    if (!g_gpio_ctx[pin].initialized || !state) return RESULT_INVALID_PARAM;
    *state = g_gpio_ctx[pin].state;
    return RESULT_OK;
}

result_t hal_gpio_toggle(uint8_t pin)
{
    if (!g_gpio_ctx[pin].initialized) return RESULT_INVALID_PARAM;
    g_gpio_ctx[pin].state = !g_gpio_ctx[pin].state;
    if (g_gpio_ctx[pin].irq_callback) {
        trigger_irq(pin);
    }
    return RESULT_OK;
}

void hal_gpio_deinit(uint8_t pin)
{
    memset(&g_gpio_ctx[pin], 0, sizeof(gpio_ctx_t));
}
