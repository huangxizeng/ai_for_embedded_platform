#include "protocol/protocol.h"
#include "custom_binary.h"
#include <string.h>

#define CUSTOM_SOF  0xAA
#define CUSTOM_MIN_LEN 5

static uint16_t custom_calc_crc(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : (crc >> 1);
        }
    }
    return crc;
}

static result_t custom_encode(const protocol_frame_t *frame, uint8_t *buf,
                              size_t buf_size, size_t *out_len)
{
    size_t total = 5 + frame->payload_len;
    if (total > buf_size) return RESULT_NO_MEMORY;

    buf[0] = CUSTOM_SOF;
    buf[1] = (uint8_t)(frame->payload_len + 1);
    buf[2] = frame->header.function_code;

    if (frame->payload_len > 0) {
        memcpy(&buf[3], frame->payload, frame->payload_len);
    }

    uint16_t crc = custom_calc_crc(buf, 3 + frame->payload_len);
    buf[3 + frame->payload_len] = (uint8_t)(crc >> 8);
    buf[4 + frame->payload_len] = (uint8_t)(crc & 0xFF);

    *out_len = total;
    return RESULT_OK;
}

static result_t custom_decode(const uint8_t *buf, size_t len,
                              protocol_frame_t *frame)
{
    if (len < CUSTOM_MIN_LEN || buf[0] != CUSTOM_SOF) return RESULT_INVALID_PARAM;
    if (buf[1] < 1) return RESULT_INVALID_PARAM;

    uint16_t data_len = buf[1] - 1;
    if (len < (size_t)(2 + data_len + 2)) return RESULT_INVALID_PARAM;

    uint16_t crc_calc = custom_calc_crc(buf, 2 + data_len);
    uint16_t crc_recv = ((uint16_t)buf[2 + data_len] << 8) | buf[3 + data_len];

    if (crc_calc != crc_recv) return RESULT_ERROR;

    frame->header.function_code = buf[2];
    frame->payload_len = data_len;
    if (data_len > 0 && data_len <= sizeof(frame->payload)) {
        memcpy(frame->payload, &buf[3], data_len);
    }
    return RESULT_OK;
}

const protocol_codec_t custom_binary_codec = {
    .name     = "CUSTOM_BINARY",
    .encode   = custom_encode,
    .decode   = custom_decode,
    .calc_crc = custom_calc_crc,
};
