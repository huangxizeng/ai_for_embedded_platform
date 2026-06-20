#include "storage/storage.h"
#include "hal/hal.h"
#include "core/log.h"
#include <string.h>

#define TAG "STORAGE_FLASH"

typedef struct {
    uint32_t base_addr;
    uint32_t size;
    flash_region_t region;
} flash_backend_ctx_t;

static flash_backend_ctx_t s_internal_ctx = { 0, 64 * 1024, FLASH_REGION_INTERNAL };

static result_t flash_backend_init(void *ctx)
{
    flash_backend_ctx_t *fctx = (flash_backend_ctx_t *)ctx;
    return hal_flash_init(fctx->region);
}

static result_t flash_backend_read(void *ctx, uint32_t key, uint8_t *buf,
                                   size_t len, size_t *read_len)
{
    flash_backend_ctx_t *fctx = (flash_backend_ctx_t *)ctx;
    uint32_t addr = fctx->base_addr + (key % (fctx->size / 256)) * 256;
    result_t ret = hal_flash_read(fctx->region, addr, buf, len);
    if (ret == RESULT_OK && read_len) {
        *read_len = len;
    }
    return ret;
}

static result_t flash_backend_write(void *ctx, uint32_t key,
                                    const uint8_t *buf, size_t len)
{
    if (len > 256) return RESULT_INVALID_PARAM;
    flash_backend_ctx_t *fctx = (flash_backend_ctx_t *)ctx;
    uint32_t addr = fctx->base_addr + (key % (fctx->size / 256)) * 256;
    hal_flash_erase(fctx->region, addr, 256);
    return hal_flash_write(fctx->region, addr, buf, len);
}

static result_t flash_backend_erase(void *ctx, uint32_t key)
{
    flash_backend_ctx_t *fctx = (flash_backend_ctx_t *)ctx;
    uint32_t addr = fctx->base_addr + (key % (fctx->size / 256)) * 256;
    return hal_flash_erase(fctx->region, addr, 256);
}

static result_t flash_backend_erase_all(void *ctx)
{
    flash_backend_ctx_t *fctx = (flash_backend_ctx_t *)ctx;
    return hal_flash_erase(fctx->region, fctx->base_addr, fctx->size);
}

static void flash_backend_deinit(void *ctx)
{
    flash_backend_ctx_t *fctx = (flash_backend_ctx_t *)ctx;
    hal_flash_deinit(fctx->region);
}

const storage_ops_t storage_flash_ops = {
    .name       = "flash",
    .init       = flash_backend_init,
    .read       = flash_backend_read,
    .write      = flash_backend_write,
    .erase      = flash_backend_erase,
    .erase_all  = flash_backend_erase_all,
    .get_used   = NULL,
    .get_free   = NULL,
    .deinit     = flash_backend_deinit,
};

result_t storage_flash_create(storage_handle_t *handle)
{
    if (!handle) return RESULT_INVALID_PARAM;
    return storage_register(handle, &storage_flash_ops, &s_internal_ctx);
}
