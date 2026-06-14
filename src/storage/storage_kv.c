#include "storage/storage_kv.h"
#include "core/log.h"
#include <string.h>

#define TAG "STORAGE_KV"

static storage_handle_t *s_backend;

result_t storage_register(storage_handle_t *handle,
                          const storage_ops_t *ops, void *ctx)
{
    if (!handle || !ops) return RESULT_INVALID_PARAM;
    handle->ops = ops;
    handle->ctx = ctx;
    return RESULT_OK;
}

result_t storage_read(storage_handle_t *handle, uint32_t key,
                      uint8_t *buf, size_t len, size_t *read_len)
{
    if (!handle || !handle->ops || !handle->ops->read) return RESULT_INVALID_PARAM;
    return handle->ops->read(handle->ctx, key, buf, len, read_len);
}

result_t storage_write(storage_handle_t *handle, uint32_t key,
                       const uint8_t *buf, size_t len)
{
    if (!handle || !handle->ops || !handle->ops->write) return RESULT_INVALID_PARAM;
    return handle->ops->write(handle->ctx, key, buf, len);
}

result_t storage_erase(storage_handle_t *handle, uint32_t key)
{
    if (!handle || !handle->ops || !handle->ops->erase) return RESULT_INVALID_PARAM;
    return handle->ops->erase(handle->ctx, key);
}

typedef struct kv_header {
    uint32_t key;
    uint32_t data_len;
    uint32_t hash;
} kv_header_t;

static uint32_t kv_hash(const char *str)
{
    uint32_t hash = 5381;
    while (*str) {
        hash = ((hash << 5) + hash) + (uint8_t)*str++;
    }
    return hash;
}

result_t storage_kv_init(storage_handle_t *backend)
{
    if (!backend) return RESULT_INVALID_PARAM;
    s_backend = backend;
    LOG_INFO(TAG, "KV storage initialized with backend: %s",
             backend->ops ? backend->ops->name : "unknown");
    return RESULT_OK;
}

result_t storage_kv_set_u32(const char *key, uint32_t value)
{
    return storage_kv_set_blob(key, (const uint8_t *)&value, sizeof(value));
}

result_t storage_kv_get_u32(const char *key, uint32_t *value)
{
    if (!value) return RESULT_INVALID_PARAM;
    size_t actual;
    result_t ret = storage_kv_get_blob(key, (uint8_t *)value, sizeof(*value), &actual);
    return ret;
}

result_t storage_kv_set_blob(const char *key, const uint8_t *data, size_t len)
{
    if (!s_backend || !key || !data) return RESULT_INVALID_PARAM;
    uint32_t hash = kv_hash(key);
    return storage_write(s_backend, hash, data, len);
}

result_t storage_kv_get_blob(const char *key, uint8_t *buf,
                             size_t buf_size, size_t *actual_len)
{
    if (!s_backend || !key || !buf) return RESULT_INVALID_PARAM;
    uint32_t hash = kv_hash(key);
    return storage_read(s_backend, hash, buf, buf_size, actual_len);
}

result_t storage_kv_delete(const char *key)
{
    if (!s_backend || !key) return RESULT_INVALID_PARAM;
    uint32_t hash = kv_hash(key);
    return storage_erase(s_backend, hash);
}
