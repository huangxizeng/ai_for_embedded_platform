#include "hal/hal.h"

platform_id_t hal_get_platform(void)
{
#if defined(PLATFORM_LINUX)
    return PID_LINUX;
#elif defined(PLATFORM_STM32)
    return PID_STM32;
#elif defined(PLATFORM_ESP32)
    return PID_ESP32;
#else
    return PID_LINUX;
#endif
}

void hal_init_all(void)
{
}

void hal_deinit_all(void)
{
}
