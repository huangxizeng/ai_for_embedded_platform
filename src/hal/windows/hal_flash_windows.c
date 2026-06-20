#ifdef _WIN32
#include <windows.h>
#endif
#include "hal/hal.h"
#include "core/log.h"
#include <string.h>
#include <stdio.h>

#define TAG "HAL_FLASH"
#define FLASH_FILE "flash_sim.bin"
#define FLASH_SIZE (256 * 1024)

static flash_info_t s_flash_info = { FLASH_SIZE, 4096, 1 };
static uint8_t s_flash_buf[FLASH_SIZE];
static bool s_loaded = false;

static void ensure_loaded(void)
{
    if (s_loaded) return;
    memset(s_flash_buf, 0xFF, sizeof(s_flash_buf));
    FILE *f = fopen(FLASH_FILE, "rb");
    if (f) {
        fread(s_flash_buf, 1, sizeof(s_flash_buf), f);
        fclose(f);
        LOG_INFO(TAG, "Flash loaded from %s", FLASH_FILE);
    }
    s_loaded = true;
}

static void save_to_file(void)
{
    FILE *f = fopen(FLASH_FILE, "wb");
    if (f) {
        fwrite(s_flash_buf, 1, sizeof(s_flash_buf), f);
        fclose(f);
    }
}

result_t hal_flash_init(flash_region_t region)
{
    (void)region;
    ensure_loaded();
    return RESULT_OK;
}

result_t hal_flash_read(flash_region_t region, uint32_t addr,
                        uint8_t *buf, size_t len)
{
    (void)region;
    if (!buf) return RESULT_INVALID_PARAM;
    ensure_loaded();
    if (addr + len > FLASH_SIZE) return RESULT_INVALID_PARAM;
    memcpy(buf, &s_flash_buf[addr], len);
    return RESULT_OK;
}

result_t hal_flash_write(flash_region_t region, uint32_t addr,
                         const uint8_t *buf, size_t len)
{
    (void)region;
    if (!buf || len == 0) return RESULT_INVALID_PARAM;
    ensure_loaded();
    if (addr + len > FLASH_SIZE) return RESULT_INVALID_PARAM;
    memcpy(&s_flash_buf[addr], buf, len);
    save_to_file();
    return RESULT_OK;
}

result_t hal_flash_erase(flash_region_t region, uint32_t addr, size_t len)
{
    (void)region;
    ensure_loaded();
    if (addr + len > FLASH_SIZE) return RESULT_INVALID_PARAM;
    memset(&s_flash_buf[addr], 0xFF, len);
    save_to_file();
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
    save_to_file();
}
