#ifndef STORAGE_KV_H
#define STORAGE_KV_H

#include "storage.h"

result_t storage_kv_init(storage_handle_t *backend);
result_t storage_kv_set_u32(const char *key, uint32_t value);
result_t storage_kv_get_u32(const char *key, uint32_t *value);
result_t storage_kv_set_blob(const char *key, const uint8_t *data, size_t len);
result_t storage_kv_get_blob(const char *key, uint8_t *buf,
                             size_t buf_size, size_t *actual_len);
result_t storage_kv_delete(const char *key);

#endif
