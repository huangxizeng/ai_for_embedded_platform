#include "protocol/protocol.h"
#include "modbus_tcp.h"
#include <string.h>

#define MODBUS_TCP_MBAP_LEN  7

static uint16_t modbus_tcp_calc_crc(const uint8_t *data, size_t len)
{
    (void)data;
    (void)len;
    return 0;
}

static result_t modbus_tcp_encode(const protocol_frame_t *frame, uint8_t *buf,
                                  size_t buf_size, size_t *out_len)
{
    size_t total = MODBUS_TCP_MBAP_LEN + frame->payload_len + 1;
    if (total > buf_size) return RESULT_NO_MEMORY;

    uint16_t proto_id = 0;
    uint16_t length = (uint16_t)(frame->payload_len + 2);

    buf[0] = (uint8_t)(frame->header.transaction_id >> 8);
    buf[1] = (uint8_t)(frame->header.transaction_id & 0xFF);
    buf[2] = (uint8_t)(proto_id >> 8);
    buf[3] = (uint8_t)(proto_id & 0xFF);
    buf[4] = (uint8_t)(length >> 8);
    buf[5] = (uint8_t)(length & 0xFF);
    buf[6] = (uint8_t)frame->header.dest_addr;
    buf[7] = frame->header.function_code;

    if (frame->payload_len > 0) {
        memcpy(&buf[8], frame->payload, frame->payload_len);
    }

    *out_len = total;
    return RESULT_OK;
}

static result_t modbus_tcp_decode(const uint8_t *buf, size_t len,
                                  protocol_frame_t *frame)
{
    if (len < MODBUS_TCP_MBAP_LEN + 1) return RESULT_INVALID_PARAM;

    frame->header.transaction_id = ((uint16_t)buf[0] << 8) | buf[1];
    frame->header.dest_addr = buf[6];
    frame->header.function_code = buf[7];

    uint16_t length = ((uint16_t)buf[4] << 8) | buf[5];
    if (length < 1 || (size_t)(length - 1) > len - MODBUS_TCP_MBAP_LEN) {
        return RESULT_INVALID_PARAM;
    }
    frame->payload_len = length - 1;

    if (frame->payload_len > 0 && frame->payload_len <= sizeof(frame->payload)) {
        memcpy(frame->payload, &buf[8], frame->payload_len);
    }
    return RESULT_OK;
}

const protocol_codec_t modbus_tcp_codec = {
    .name     = "MODBUS_TCP",
    .encode   = modbus_tcp_encode,
    .decode   = modbus_tcp_decode,
    .calc_crc = modbus_tcp_calc_crc,
};
