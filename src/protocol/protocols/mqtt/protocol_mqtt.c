#include "protocol/protocol.h"
#include "protocol_mqtt.h"
#include "core/log.h"
#include "hal/hal.h"
#include <string.h>
#include <stdio.h>

#define TAG "PROTO_MQTT"

#define MQTT_CONNECT     0x10
#define MQTT_PUBLISH     0x30
#define MQTT_SUBSCRIBE   0x82
#define MQTT_DISCONNECT  0xE0
#define MQTT_CONNACK     0x20

static bool s_connected = false;
static char s_broker[64] = {0};
static uint16_t s_port = 1883;

static result_t mqtt_encode(const protocol_frame_t *frame, uint8_t *buf,
                            size_t buf_size, size_t *out_len)
{
    size_t total = 2 + frame->payload_len;
    if (total > buf_size) return RESULT_NO_MEMORY;

    buf[0] = frame->header.function_code;
    buf[1] = (uint8_t)frame->payload_len;

    if (frame->payload_len > 0 && frame->payload_len <= sizeof(frame->payload)) {
        memcpy(&buf[2], frame->payload, frame->payload_len);
    }

    *out_len = total;
    return RESULT_OK;
}

static result_t mqtt_decode(const uint8_t *buf, size_t len,
                            protocol_frame_t *frame)
{
    if (!buf || len < 2) return RESULT_INVALID_PARAM;

    frame->header.function_code = buf[0];
    frame->payload_len = buf[1];

    if (frame->payload_len > 0 && len >= 2 + frame->payload_len) {
        if (frame->payload_len > sizeof(frame->payload))
            frame->payload_len = sizeof(frame->payload);
        memcpy(frame->payload, &buf[2], frame->payload_len);
    }

    return RESULT_OK;
}

static uint16_t mqtt_calc_crc(const uint8_t *data, size_t len)
{
    (void)data;
    (void)len;
    return 0;
}

static result_t mqtt_handle_request(const protocol_frame_t *req,
                                    protocol_frame_t *resp)
{
    resp->header.function_code = req->header.function_code;

    switch (req->header.function_code) {
    case MQTT_CONNECT:
        resp->header.function_code = MQTT_CONNACK;
        resp->payload[0] = 0x00;
        resp->payload[1] = 0x00;
        resp->payload_len = 2;
        s_connected = true;
        LOG_INFO(TAG, "MQTT connected");
        break;
    case MQTT_PUBLISH:
        resp->payload_len = 0;
        break;
    case MQTT_SUBSCRIBE:
        resp->payload[0] = 0x00;
        resp->payload_len = 1;
        break;
    case MQTT_DISCONNECT:
        s_connected = false;
        resp->payload_len = 0;
        LOG_INFO(TAG, "MQTT disconnected");
        break;
    default:
        resp->payload[0] = 0x80;
        resp->payload_len = 1;
        break;
    }
    return RESULT_OK;
}

static result_t mqtt_handle_response(const protocol_frame_t *resp, void *user_ctx)
{
    (void)resp;
    (void)user_ctx;
    return RESULT_OK;
}

const protocol_codec_t protocol_mqtt_codec = {
    .name     = "MQTT",
    .encode   = mqtt_encode,
    .decode   = mqtt_decode,
    .calc_crc = mqtt_calc_crc,
};

const protocol_handler_t protocol_mqtt_handler = {
    .name            = "MQTT",
    .handle_request  = mqtt_handle_request,
    .handle_response = mqtt_handle_response,
};

const protocol_def_t protocol_mqtt_def = {
    .name    = "MQTT",
    .id      = 0x0700,
    .codec   = &protocol_mqtt_codec,
    .handler = &protocol_mqtt_handler,
};

result_t mqtt_connect(const char *broker, uint16_t port)
{
    if (!broker) return RESULT_INVALID_PARAM;
    strncpy(s_broker, broker, sizeof(s_broker) - 1);
    s_port = port;
    LOG_INFO(TAG, "MQTT connect to %s:%u", broker, port);
    return RESULT_OK;
}

result_t mqtt_publish(const char *topic, const uint8_t *data, size_t len)
{
    if (!topic || !data || len == 0) return RESULT_INVALID_PARAM;
    LOG_INFO(TAG, "MQTT publish to %s [%zu bytes]", topic, len);
    return RESULT_OK;
}

result_t mqtt_subscribe(const char *topic)
{
    if (!topic) return RESULT_INVALID_PARAM;
    LOG_INFO(TAG, "MQTT subscribe to %s", topic);
    return RESULT_OK;
}

result_t mqtt_disconnect(void)
{
    s_connected = false;
    LOG_INFO(TAG, "MQTT disconnected");
    return RESULT_OK;
}
