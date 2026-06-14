#include "hal/hal.h"
#include <string.h>

static network_info_t g_net_info = { "192.168.1.100", 80, false };
static http_request_cb g_http_handler = NULL;
static void *g_http_ctx = NULL;

result_t hal_network_init(void)
{
    return RESULT_OK;
}

result_t hal_network_connect(void)
{
    g_net_info.is_connected = true;
    return RESULT_OK;
}

result_t hal_network_disconnect(void)
{
    g_net_info.is_connected = false;
    return RESULT_OK;
}

result_t hal_network_get_info(network_info_t *info)
{
    if (!info) return RESULT_INVALID_PARAM;
    *info = g_net_info;
    return RESULT_OK;
}

result_t hal_http_server_start(uint16_t port, http_request_cb handler, void *ctx)
{
    g_http_handler = handler;
    g_http_ctx = ctx;
    g_net_info.port = port;
    return RESULT_OK;
}

result_t hal_http_server_stop(void)
{
    g_http_handler = NULL;
    g_http_ctx = NULL;
    return RESULT_OK;
}

void hal_network_deinit(void)
{
    g_http_handler = NULL;
    g_http_ctx = NULL;
    g_net_info.is_connected = false;
}
