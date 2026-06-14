#ifndef HAL_FLASH_H
#define HAL_FLASH_H

#include "core/types.h"

typedef enum {
    FLASH_REGION_INTERNAL = 0,
    FLASH_REGION_EXTERNAL,
    FLASH_REGION_MAX,
} flash_region_t;

typedef struct {
    uint32_t total_size;
    uint32_t sector_size;
    uint32_t write_size;
} flash_info_t;

result_t hal_flash_init(flash_region_t region);
result_t hal_flash_read(flash_region_t region, uint32_t addr,
                        uint8_t *buf, size_t len);
result_t hal_flash_write(flash_region_t region, uint32_t addr,
                         const uint8_t *buf, size_t len);
result_t hal_flash_erase(flash_region_t region, uint32_t addr, size_t len);
result_t hal_flash_get_info(flash_region_t region, flash_info_t *info);
void     hal_flash_deinit(flash_region_t region);

#endif
