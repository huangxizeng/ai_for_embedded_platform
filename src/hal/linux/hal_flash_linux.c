#include "hal/hal.h"
#include <stdio.h>
#include <string.h>

#define FLASH_FILE_INTERNAL "/tmp/embedded_flash_internal.bin"
#define FLASH_FILE_EXTERNAL "/tmp/embedded_flash_external.bin"
#define FLASH_TOTAL_SIZE    (256 * 1024)
#define FLASH_SECTOR_SIZE   4096

typedef struct {
    bool initialized;
    FILE *fp;
    const char *path;
} flash_ctx_t;

static flash_ctx_t g_flash_ctx[FLASH_REGION_MAX] = {
    { .path = FLASH_FILE_INTERNAL },
    { .path = FLASH_FILE_EXTERNAL },
};

result_t hal_flash_init(flash_region_t region)
{
    if (region >= FLASH_REGION_MAX) return RESULT_INVALID_PARAM;

    flash_ctx_t *ctx = &g_flash_ctx[region];
    ctx->fp = fopen(ctx->path, "a+b");
    if (!ctx->fp) return RESULT_ERROR;

    fseek(ctx->fp, 0, SEEK_END);
    long size = ftell(ctx->fp);
    if (size < FLASH_TOTAL_SIZE) {
        uint8_t buf[64];
        memset(buf, 0xFF, sizeof(buf));
        long remaining = FLASH_TOTAL_SIZE - size;
        while (remaining > 0) {
            size_t to_write = remaining > (long)sizeof(buf) ? sizeof(buf) : (size_t)remaining;
            fwrite(buf, 1, to_write, ctx->fp);
            remaining -= to_write;
        }
        fflush(ctx->fp);
    }
    ctx->initialized = true;
    return RESULT_OK;
}

result_t hal_flash_read(flash_region_t region, uint32_t addr,
                        uint8_t *buf, size_t len)
{
    if (region >= FLASH_REGION_MAX || !buf) return RESULT_INVALID_PARAM;
    flash_ctx_t *ctx = &g_flash_ctx[region];
    if (!ctx->initialized || !ctx->fp) return RESULT_ERROR;
    if (addr + len > FLASH_TOTAL_SIZE) return RESULT_INVALID_PARAM;

    fseek(ctx->fp, addr, SEEK_SET);
    size_t read = fread(buf, 1, len, ctx->fp);
    return (read == len) ? RESULT_OK : RESULT_ERROR;
}

result_t hal_flash_write(flash_region_t region, uint32_t addr,
                         const uint8_t *buf, size_t len)
{
    if (region >= FLASH_REGION_MAX || !buf) return RESULT_INVALID_PARAM;
    flash_ctx_t *ctx = &g_flash_ctx[region];
    if (!ctx->initialized || !ctx->fp) return RESULT_ERROR;
    if (addr + len > FLASH_TOTAL_SIZE) return RESULT_INVALID_PARAM;

    fseek(ctx->fp, addr, SEEK_SET);
    size_t written = fwrite(buf, 1, len, ctx->fp);
    fflush(ctx->fp);
    return (written == len) ? RESULT_OK : RESULT_ERROR;
}

result_t hal_flash_erase(flash_region_t region, uint32_t addr, size_t len)
{
    if (region >= FLASH_REGION_MAX) return RESULT_INVALID_PARAM;
    flash_ctx_t *ctx = &g_flash_ctx[region];
    if (!ctx->initialized || !ctx->fp) return RESULT_ERROR;

    uint8_t buf[64];
    memset(buf, 0xFF, sizeof(buf));
    size_t remaining = len;
    uint32_t cur_addr = addr;

    while (remaining > 0) {
        size_t to_write = remaining > sizeof(buf) ? sizeof(buf) : remaining;
        fseek(ctx->fp, cur_addr, SEEK_SET);
        fwrite(buf, 1, to_write, ctx->fp);
        cur_addr += to_write;
        remaining -= to_write;
    }
    fflush(ctx->fp);
    return RESULT_OK;
}

result_t hal_flash_get_info(flash_region_t region, flash_info_t *info)
{
    if (region >= FLASH_REGION_MAX || !info) return RESULT_INVALID_PARAM;
    info->total_size = FLASH_TOTAL_SIZE;
    info->sector_size = FLASH_SECTOR_SIZE;
    info->write_size = 1;
    return RESULT_OK;
}

void hal_flash_deinit(flash_region_t region)
{
    if (region < FLASH_REGION_MAX && g_flash_ctx[region].fp) {
        fclose(g_flash_ctx[region].fp);
        g_flash_ctx[region].fp = NULL;
        g_flash_ctx[region].initialized = false;
    }
}
