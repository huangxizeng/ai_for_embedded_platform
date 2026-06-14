#ifndef HAL_H
#define HAL_H

#include "core/types.h"
#include "hal_gpio.h"
#include "hal_uart.h"
#include "hal_flash.h"
#include "hal_timer.h"
#include "hal_ble.h"
#include "hal_network.h"

platform_id_t hal_get_platform(void);
void          hal_init_all(void);
void          hal_deinit_all(void);

#endif
