#ifndef HAL_NETWORK_H
#define HAL_NETWORK_H

#include "core/types.h"

typedef struct {
    char     ip[16];
    uint16_t port;
    bool     is_connected;
} network_info_t;

typedef void (*http_request_cb)(const char *method, const char *path,
                                const uint8_t *body, size_t body_len,
                                void *ctx);

result_t hal_network_init(void);
result_t hal_network_connect(void);
result_t hal_network_disconnect(void);
result_t hal_network_get_info(network_info_t *info);
result_t hal_http_server_start(uint16_t port, http_request_cb handler, void *ctx);
result_t hal_http_server_stop(void);
void     hal_network_deinit(void);

#endif
