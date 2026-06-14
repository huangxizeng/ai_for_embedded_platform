#ifdef _WIN32
#include <windows.h>
#include <stdio.h>
#endif
#include "hal/hal.h"

platform_id_t hal_get_platform(void)
{
    return PID_WINDOWS;
}

void hal_init_all(void)
{
}

void hal_deinit_all(void)
{
}
