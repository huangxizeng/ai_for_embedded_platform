#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
#endif
#include "hal/hal.h"
#include "core/log.h"
#include <string.h>
#include <stdio.h>

#define TAG "HAL_NETWORK"

static network_info_t s_net_info = { "127.0.0.1", 80, false };
static http_request_cb s_http_handler = NULL;
static void *s_http_ctx = NULL;
static SOCKET s_server_socket = INVALID_SOCKET;
static bool s_server_running = false;

result_t hal_network_init(void)
{
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    return RESULT_OK;
}

result_t hal_network_connect(void)
{
    s_net_info.is_connected = true;
    LOG_INFO(TAG, "Network connected");
    return RESULT_OK;
}

result_t hal_network_disconnect(void)
{
    s_net_info.is_connected = false;
    LOG_INFO(TAG, "Network disconnected");
    return RESULT_OK;
}

result_t hal_network_get_info(network_info_t *info)
{
    if (!info) return RESULT_INVALID_PARAM;
    *info = s_net_info;
    return RESULT_OK;
}

static void handle_http_request(SOCKET client)
{
    char buf[4096];
    int n = recv(client, buf, sizeof(buf) - 1, 0);
    if (n <= 0) { closesocket(client); return; }
    buf[n] = '\0';

    char method[16] = {0}, path[256] = {0};
    sscanf(buf, "%15s %255s", method, path);

    if (s_http_handler) {
        const char *body = strstr(buf, "\r\n\r\n");
        size_t body_len = body ? (n - (body - buf) - 4) : 0;
        s_http_handler(method, path, (const uint8_t *)body, body_len, s_http_ctx);
    }

    const char *response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Connection: close\r\n"
        "Content-Length: 2\r\n"
        "\r\n"
        "{}";
    send(client, response, (int)strlen(response), 0);
    closesocket(client);
}

result_t hal_http_server_start(uint16_t port, http_request_cb handler, void *ctx)
{
    s_http_handler = handler;
    s_http_ctx = ctx;
    s_net_info.port = port;

    s_server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s_server_socket == INVALID_SOCKET) {
        LOG_ERROR(TAG, "Failed to create socket");
        return RESULT_ERROR;
    }

    int opt = 1;
    setsockopt(s_server_socket, SOL_SOCKET, SO_REUSEADDR, (char *)&opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(s_server_socket, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        LOG_ERROR(TAG, "Bind failed on port %u", port);
        closesocket(s_server_socket);
        s_server_socket = INVALID_SOCKET;
        return RESULT_ERROR;
    }

    listen(s_server_socket, 5);
    s_server_running = true;
    LOG_INFO(TAG, "HTTP server started on port %u", port);
    return RESULT_OK;
}

result_t hal_http_server_stop(void)
{
    s_server_running = false;
    if (s_server_socket != INVALID_SOCKET) {
        closesocket(s_server_socket);
        s_server_socket = INVALID_SOCKET;
    }
    s_http_handler = NULL;
    s_http_ctx = NULL;
    LOG_INFO(TAG, "HTTP server stopped");
    return RESULT_OK;
}

void hal_network_deinit(void)
{
    hal_http_server_stop();
#ifdef _WIN32
    WSACleanup();
#endif
    s_net_info.is_connected = false;
}
