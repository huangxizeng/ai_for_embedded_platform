#ifdef _WIN32
#include <winsock2.h>
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
#endif
#include "hal/hal.h"
#include <string.h>

static network_info_t s_net_info = { "127.0.0.1", 80, false };
static http_request_cb s_http_handler = NULL;
static void *s_http_ctx = NULL;

result_t hal_network_init(void)
{
    return RESULT_OK;
}

result_t hal_network_connect(void)
{
    s_net_info.is_connected = true;
    return RESULT_OK;
}

result_t hal_network_disconnect(void)
{
    s_net_info.is_connected = false;
    return RESULT_OK;
}

result_t hal_network_get_info(network_info_t *info)
{
    if (!info) return RESULT_INVALID_PARAM;
    *info = s_net_info;
    return RESULT_OK;
}

result_t hal_http_server_start(uint16_t port, http_request_cb handler, void *ctx)
{
    s_http_handler = handler;
    s_http_ctx = ctx;
    s_net_info.port = port;
    return RESULT_OK;
}

result_t hal_http_server_stop(void)
{
    s_http_handler = NULL;
    s_http_ctx = NULL;
    return RESULT_OK;
}

void hal_network_deinit(void)
{
    s_http_handler = NULL;
    s_http_ctx = NULL;
    s_net_info.is_connected = false;
}
