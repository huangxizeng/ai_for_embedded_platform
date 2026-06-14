#ifndef HAL_TIMER_H
#define HAL_TIMER_H

#include "core/types.h"

typedef void (*timer_cb)(void *user_data);

typedef struct {
    uint32_t  interval_ms;
    bool      repeat;
    timer_cb  callback;
    void     *user_data;
} timer_config_t;

typedef void *timer_handle_t;

result_t hal_timer_create(const timer_config_t *config, timer_handle_t *handle);
result_t hal_timer_start(timer_handle_t handle);
result_t hal_timer_stop(timer_handle_t handle);
result_t hal_timer_delete(timer_handle_t handle);
uint32_t hal_get_tick_ms(void);
void     hal_delay_ms(uint32_t ms);

#endif
