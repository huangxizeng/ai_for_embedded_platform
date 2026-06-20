#include "protocol/protocol.h"
#include "protocol_tcp.h"
#include "hal/hal.h"
#include "core/log.h"
#include <string.h>

#define TAG "PROTO_TCP"

static uint16_t s_tcp_port = 0;
static bool s_running = false;

static result_t tcp_encode(const protocol_frame_t *frame, uint8_t *buf,
                           size_t buf_size, size_t *out_len)
{
    size_t total = 4 + frame->payload_len;
    if (total > buf_size) return RESULT_NO_MEMORY;

    buf[0] = (uint8_t)(frame->header.transaction_id >> 8);
    buf[1] = (uint8_t)(frame->header.transaction_id & 0xFF);
    buf[2] = (uint8_t)frame->header.function_code;
    buf[3] = (uint8_t)frame->payload_len;

    if (frame->payload_len > 0) {
        memcpy(&buf[4], frame->payload, frame->payload_len);
    }

    *out_len = total;
    return RESULT_OK;
}

static result_t tcp_decode(const uint8_t *buf, size_t len,
                           protocol_frame_t *frame)
{
    if (!buf || len < 4) return RESULT_INVALID_PARAM;

    frame->header.transaction_id = ((uint16_t)buf[0] << 8) | buf[1];
    frame->header.function_code = buf[2];
    frame->payload_len = buf[3];

    if (frame->payload_len > 0 && len >= 4 + frame->payload_len) {
        if (frame->payload_len > sizeof(frame->payload))
            frame->payload_len = sizeof(frame->payload);
        memcpy(frame->payload, &buf[4], frame->payload_len);
    }

    return RESULT_OK;
}

static uint16_t tcp_calc_crc(const uint8_t *data, size_t len)
{
    uint16_t crc = 0;
    for (size_t i = 0; i < len; i++) {
        crc += data[i];
    }
    return crc;
}

static result_t tcp_handle_request(const protocol_frame_t *req,
                                   protocol_frame_t *resp)
{
    resp->header.transaction_id = req->header.transaction_id;
    resp->header.function_code = req->header.function_code;
    resp->header.source_addr = req->header.dest_addr;
    resp->header.dest_addr = req->header.source_addr;

    switch (req->header.function_code) {
    case 0x01:
        resp->payload[0] = 0x00;
        resp->payload_len = 1;
        break;
    case 0x02:
        if (req->payload_len > 0 && req->payload_len <= sizeof(resp->payload)) {
            memcpy(resp->payload, req->payload, req->payload_len);
            resp->payload_len = req->payload_len;
        }
        break;
    default:
        resp->header.function_code = req->header.function_code | 0x80;
        resp->payload[0] = 0x01;
        resp->payload_len = 1;
        break;
    }
    return RESULT_OK;
}

static result_t tcp_handle_response(const protocol_frame_t *resp, void *user_ctx)
{
    (void)resp;
    (void)user_ctx;
    return RESULT_OK;
}

const protocol_codec_t protocol_tcp_codec = {
    .name     = "TCP",
    .encode   = tcp_encode,
    .decode   = tcp_decode,
    .calc_crc = tcp_calc_crc,
};

const protocol_handler_t protocol_tcp_handler = {
    .name            = "TCP",
    .handle_request  = tcp_handle_request,
    .handle_response = tcp_handle_response,
};

const protocol_def_t protocol_tcp_def = {
    .name    = "TCP",
    .id      = 0x0500,
    .codec   = &protocol_tcp_codec,
    .handler = &protocol_tcp_handler,
};

result_t protocol_tcp_start(uint16_t port)
{
    s_tcp_port = port;
    s_running = true;
    LOG_INFO(TAG, "TCP server started on port %u", port);
    return RESULT_OK;
}

result_t protocol_tcp_stop(void)
{
    s_running = false;
    LOG_INFO(TAG, "TCP server stopped");
    return RESULT_OK;
}

result_t protocol_tcp_send(const uint8_t *data, size_t len)
{
    if (!s_running || !data || len == 0) return RESULT_ERROR;
    LOG_DEBUG(TAG, "TCP send: %zu bytes", len);
    return RESULT_OK;
}

result_t protocol_tcp_receive(uint8_t *buf, size_t len, size_t *actual, uint32_t timeout_ms)
{
    if (!s_running || !buf || !actual) return RESULT_INVALID_PARAM;
    *actual = 0;
    (void)timeout_ms;
    return RESULT_OK;
}
