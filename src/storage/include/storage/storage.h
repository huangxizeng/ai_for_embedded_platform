#ifndef STORAGE_H
#define STORAGE_H

#include "core/types.h"

typedef struct storage_ops {
    const char *name;
    result_t (*init)(void *ctx);
    result_t (*read)(void *ctx, uint32_t key, uint8_t *buf,
                     size_t len, size_t *read_len);
    result_t (*write)(void *ctx, uint32_t key,
                      const uint8_t *buf, size_t len);
    result_t (*erase)(void *ctx, uint32_t key);
    result_t (*erase_all)(void *ctx);
    result_t (*get_used)(void *ctx, uint32_t *bytes);
    result_t (*get_free)(void *ctx, uint32_t *bytes);
    void     (*deinit)(void *ctx);
} storage_ops_t;

typedef struct {
    const storage_ops_t *ops;
    void *ctx;
} storage_handle_t;

result_t storage_register(storage_handle_t *handle,
                          const storage_ops_t *ops, void *ctx);
result_t storage_read(storage_handle_t *handle, uint32_t key,
                      uint8_t *buf, size_t len, size_t *read_len);
result_t storage_write(storage_handle_t *handle, uint32_t key,
                       const uint8_t *buf, size_t len);
result_t storage_erase(storage_handle_t *handle, uint32_t key);

#endif
