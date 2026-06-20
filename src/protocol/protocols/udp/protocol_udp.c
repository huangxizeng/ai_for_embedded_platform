#include "protocol/protocol.h"
#include "protocol_udp.h"
#include "hal/hal.h"
#include "core/log.h"
#include <string.h>

#define TAG "PROTO_UDP"

static uint16_t s_udp_port = 0;
static bool s_running = false;

static result_t udp_encode(const protocol_frame_t *frame, uint8_t *buf,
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

static result_t udp_decode(const uint8_t *buf, size_t len,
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

static uint16_t udp_calc_crc(const uint8_t *data, size_t len)
{
    uint16_t crc = 0;
    for (size_t i = 0; i < len; i++) {
        crc += data[i];
    }
    return crc;
}

static result_t udp_handle_request(const protocol_frame_t *req,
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

static result_t udp_handle_response(const protocol_frame_t *resp, void *user_ctx)
{
    (void)resp;
    (void)user_ctx;
    return RESULT_OK;
}

const protocol_codec_t protocol_udp_codec = {
    .name     = "UDP",
    .encode   = udp_encode,
    .decode   = udp_decode,
    .calc_crc = udp_calc_crc,
};

const protocol_handler_t protocol_udp_handler = {
    .name            = "UDP",
    .handle_request  = udp_handle_request,
    .handle_response = udp_handle_response,
};

const protocol_def_t protocol_udp_def = {
    .name    = "UDP",
    .id      = 0x0600,
    .codec   = &protocol_udp_codec,
    .handler = &protocol_udp_handler,
};

result_t protocol_udp_start(uint16_t port)
{
    s_udp_port = port;
    s_running = true;
    LOG_INFO(TAG, "UDP server started on port %u", port);
    return RESULT_OK;
}

result_t protocol_udp_stop(void)
{
    s_running = false;
    LOG_INFO(TAG, "UDP server stopped");
    return RESULT_OK;
}

result_t protocol_udp_send(const uint8_t *data, size_t len,
                           const char *dest_ip, uint16_t dest_port)
{
    if (!s_running || !data || len == 0) return RESULT_ERROR;
    LOG_DEBUG(TAG, "UDP send to %s:%u [%zu bytes]", dest_ip ? dest_ip : "?", dest_port, len);
    return RESULT_OK;
}

result_t protocol_udp_receive(uint8_t *buf, size_t len, size_t *actual,
                              uint32_t timeout_ms)
{
    if (!s_running || !buf || !actual) return RESULT_INVALID_PARAM;
    *actual = 0;
    (void)timeout_ms;
    return RESULT_OK;
}
