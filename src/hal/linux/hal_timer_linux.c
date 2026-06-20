#include "hal/hal.h"
#include <string.h>

#ifdef __linux__
#include <time.h>
#include <unistd.h>

uint32_t hal_get_tick_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

void hal_delay_ms(uint32_t ms)
{
    usleep(ms * 1000);
}

#else

#include <windows.h>

uint32_t hal_get_tick_ms(void)
{
    return (uint32_t)GetTickCount();
}

void hal_delay_ms(uint32_t ms)
{
    Sleep(ms);
}

#endif

typedef struct timer_entry {
    bool              active;
    bool              repeat;
    uint32_t          interval_ms;
    uint32_t          last_tick;
    timer_cb          callback;
    void             *user_data;
} timer_entry_t;

static timer_entry_t g_timers[16];

result_t hal_timer_create(const timer_config_t *config, timer_handle_t *handle)
{
    if (!config || !handle) return RESULT_INVALID_PARAM;

    for (int i = 0; i < 16; i++) {
        if (!g_timers[i].active) {
            g_timers[i].interval_ms = config->interval_ms;
            g_timers[i].repeat = config->repeat;
            g_timers[i].callback = config->callback;
            g_timers[i].user_data = config->user_data;
            g_timers[i].last_tick = hal_get_tick_ms();
            *handle = (timer_handle_t)(intptr_t)(i + 1);
            return RESULT_OK;
        }
    }
    return RESULT_NO_MEMORY;
}

result_t hal_timer_start(timer_handle_t handle)
{
    int idx = (int)(intptr_t)handle - 1;
    if (idx < 0 || idx >= 16) return RESULT_INVALID_PARAM;
    g_timers[idx].active = true;
    g_timers[idx].last_tick = hal_get_tick_ms();
    return RESULT_OK;
}

result_t hal_timer_stop(timer_handle_t handle)
{
    int idx = (int)(intptr_t)handle - 1;
    if (idx < 0 || idx >= 16) return RESULT_INVALID_PARAM;
    g_timers[idx].active = false;
    return RESULT_OK;
}

result_t hal_timer_delete(timer_handle_t handle)
{
    int idx = (int)(intptr_t)handle - 1;
    if (idx < 0 || idx >= 16) return RESULT_INVALID_PARAM;
    memset(&g_timers[idx], 0, sizeof(timer_entry_t));
    return RESULT_OK;
}
