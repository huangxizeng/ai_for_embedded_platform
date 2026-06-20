#include "protocol/protocol.h"
#include "protocol_http.h"
#include "hal/hal.h"
#include "core/log.h"
#include <string.h>
#include <stdio.h>

#define TAG "PROTO_HTTP"

static uint16_t s_http_port = 80;
static bool s_running = false;

static result_t http_encode(const protocol_frame_t *frame, uint8_t *buf,
                            size_t buf_size, size_t *out_len)
{
    const char *http_response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Connection: close\r\n"
        "Content-Length: %d\r\n"
        "\r\n"
        "%s";

    size_t payload_len = frame->payload_len;
    if (payload_len == 0) {
        const char *empty = "{\"status\":\"ok\"}";
        payload_len = strlen(empty);
        int written = snprintf((char *)buf, buf_size, http_response, (int)payload_len, empty);
        if (written < 0 || (size_t)written >= buf_size) return RESULT_NO_MEMORY;
        *out_len = (size_t)written;
    } else {
        int written = snprintf((char *)buf, buf_size, http_response,
                               (int)payload_len, (const char *)frame->payload);
        if (written < 0 || (size_t)written >= buf_size) return RESULT_NO_MEMORY;
        *out_len = (size_t)written;
    }
    return RESULT_OK;
}

static result_t http_decode(const uint8_t *buf, size_t len,
                            protocol_frame_t *frame)
{
    if (!buf || len < 4) return RESULT_INVALID_PARAM;

    if (strncmp((const char *)buf, "GET ", 4) == 0) {
        frame->header.function_code = 0x01;
    } else if (strncmp((const char *)buf, "POST ", 5) == 0) {
        frame->header.function_code = 0x02;
    } else if (strncmp((const char *)buf, "PUT ", 4) == 0) {
        frame->header.function_code = 0x03;
    } else if (strncmp((const char *)buf, "DELETE ", 7) == 0) {
        frame->header.function_code = 0x04;
    } else {
        frame->header.function_code = 0x00;
    }

    const char *body = strstr((const char *)buf, "\r\n\r\n");
    if (body) {
        body += 4;
        size_t body_len = len - (body - (const char *)buf);
        if (body_len > sizeof(frame->payload)) body_len = sizeof(frame->payload);
        memcpy(frame->payload, body, body_len);
        frame->payload_len = body_len;
    } else {
        frame->payload_len = 0;
    }

    return RESULT_OK;
}

static uint16_t http_calc_crc(const uint8_t *data, size_t len)
{
    (void)data;
    (void)len;
    return 0;
}

static result_t http_handle_request(const protocol_frame_t *req,
                                    protocol_frame_t *resp)
{
    resp->header.function_code = req->header.function_code;

    const char *json_resp = "{\"status\":\"ok\",\"method\":";
    switch (req->header.function_code) {
    case 0x01: json_resp = "{\"status\":\"ok\",\"method\":\"GET\"}"; break;
    case 0x02: json_resp = "{\"status\":\"ok\",\"method\":\"POST\"}"; break;
    case 0x03: json_resp = "{\"status\":\"ok\",\"method\":\"PUT\"}"; break;
    case 0x04: json_resp = "{\"status\":\"ok\",\"method\":\"DELETE\"}"; break;
    default:   json_resp = "{\"status\":\"error\",\"method\":\"UNKNOWN\"}"; break;
    }

    resp->payload_len = strlen(json_resp);
    if (resp->payload_len > sizeof(resp->payload)) resp->payload_len = sizeof(resp->payload);
    memcpy(resp->payload, json_resp, resp->payload_len);

    return RESULT_OK;
}

static result_t http_handle_response(const protocol_frame_t *resp, void *user_ctx)
{
    (void)resp;
    (void)user_ctx;
    return RESULT_OK;
}

const protocol_codec_t protocol_http_codec = {
    .name     = "HTTP",
    .encode   = http_encode,
    .decode   = http_decode,
    .calc_crc = http_calc_crc,
};

const protocol_handler_t protocol_http_handler = {
    .name            = "HTTP",
    .handle_request  = http_handle_request,
    .handle_response = http_handle_response,
};

const protocol_def_t protocol_http_def = {
    .name    = "HTTP",
    .id      = 0x0400,
    .codec   = &protocol_http_codec,
    .handler = &protocol_http_handler,
};

result_t protocol_http_start(uint16_t port)
{
    s_http_port = port;
    result_t ret = hal_http_server_start(port, NULL, NULL);
    if (ret == RESULT_OK) {
        s_running = true;
        LOG_INFO(TAG, "HTTP server started on port %u", port);
    }
    return ret;
}

result_t protocol_http_stop(void)
{
    result_t ret = hal_http_server_stop();
    s_running = false;
    LOG_INFO(TAG, "HTTP server stopped");
    return ret;
}
