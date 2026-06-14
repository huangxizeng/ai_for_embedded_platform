#ifdef _WIN32
#include <windows.h>
#endif
#include "hal/hal.h"
#include <string.h>

static flash_info_t s_flash_info = { 256 * 1024, 4096, 1 };

result_t hal_flash_init(flash_region_t region)
{
    (void)region;
    return RESULT_OK;
}

result_t hal_flash_read(flash_region_t region, uint32_t addr,
                        uint8_t *buf, size_t len)
{
    (void)region; (void)addr;
    if (!buf) return RESULT_INVALID_PARAM;
    memset(buf, 0xFF, len);
    return RESULT_OK;
}

result_t hal_flash_write(flash_region_t region, uint32_t addr,
                         const uint8_t *buf, size_t len)
{
    (void)region; (void)addr; (void)buf; (void)len;
    return RESULT_OK;
}

result_t hal_flash_erase(flash_region_t region, uint32_t addr, size_t len)
{
    (void)region; (void)addr; (void)len;
    return RESULT_OK;
}

result_t hal_flash_get_info(flash_region_t region, flash_info_t *info)
{
    (void)region;
    if (!info) return RESULT_INVALID_PARAM;
    *info = s_flash_info;
    return RESULT_OK;
}

void hal_flash_deinit(flash_region_t region)
{
    (void)region;
}
