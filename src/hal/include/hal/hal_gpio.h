#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include "core/types.h"

typedef enum {
    GPIO_MODE_INPUT  = 0,
    GPIO_MODE_OUTPUT = 1,
    GPIO_MODE_AF     = 2,
    GPIO_MODE_ANALOG = 3,
} gpio_mode_t;

typedef enum {
    GPIO_PULL_NONE = 0,
    GPIO_PULL_UP,
    GPIO_PULL_DOWN,
} gpio_pull_t;

typedef enum {
    GPIO_IRQ_NONE = 0,
    GPIO_IRQ_RISING,
    GPIO_IRQ_FALLING,
    GPIO_IRQ_BOTH,
} gpio_irq_mode_t;

typedef void (*gpio_irq_cb)(uint8_t pin, void *user_data);

typedef struct {
    gpio_mode_t     mode;
    gpio_pull_t     pull;
    gpio_irq_mode_t irq_mode;
    gpio_irq_cb     irq_callback;
    void           *irq_user_data;
} gpio_config_t;

result_t hal_gpio_init(uint8_t pin, const gpio_config_t *config);
result_t hal_gpio_write(uint8_t pin, bool state);
result_t hal_gpio_read(uint8_t pin, bool *state);
result_t hal_gpio_toggle(uint8_t pin);
void     hal_gpio_deinit(uint8_t pin);

#endif
