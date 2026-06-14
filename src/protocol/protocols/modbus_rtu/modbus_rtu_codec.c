#include "protocol/protocol.h"
#include "modbus_rtu.h"
#include <string.h>

#define MODBUS_RTU_SOF      0x00
#define MODBUS_RTU_MIN_LEN  4
#define MODBUS_RTU_MAX_DATA 252

static uint16_t modbus_rtu_calc_crc(const uint8_t *data, size_t len)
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

static result_t modbus_rtu_encode(const protocol_frame_t *frame, uint8_t *buf,
                                  size_t buf_size, size_t *out_len)
{
    size_t total = 4 + frame->payload_len + 2;
    if (total > buf_size) return RESULT_NO_MEMORY;

    buf[0] = (uint8_t)frame->header.dest_addr;
    buf[1] = frame->header.function_code;
    if (frame->payload_len > 0) {
        memcpy(&buf[2], frame->payload, frame->payload_len);
    }

    uint16_t crc = modbus_rtu_calc_crc(buf, 2 + frame->payload_len);
    buf[2 + frame->payload_len]     = (uint8_t)(crc & 0xFF);
    buf[3 + frame->payload_len]     = (uint8_t)(crc >> 8);

    *out_len = total;
    return RESULT_OK;
}

static result_t modbus_rtu_decode(const uint8_t *buf, size_t len,
                                  protocol_frame_t *frame)
{
    if (len < MODBUS_RTU_MIN_LEN) return RESULT_INVALID_PARAM;

    uint8_t data_len = (uint8_t)(len - 4);
    uint16_t crc_calc = modbus_rtu_calc_crc(buf, len - 2);
    uint16_t crc_recv = (uint16_t)buf[len - 2] | ((uint16_t)buf[len - 1] << 8);

    if (crc_calc != crc_recv) return RESULT_ERROR;

    frame->header.dest_addr = buf[0];
    frame->header.function_code = buf[1];
    frame->payload_len = data_len;
    if (data_len > 0) {
        memcpy(frame->payload, &buf[2], data_len);
    }
    return RESULT_OK;
}

const protocol_codec_t modbus_rtu_codec = {
    .name     = "MODBUS_RTU",
    .encode   = modbus_rtu_encode,
    .decode   = modbus_rtu_decode,
    .calc_crc = modbus_rtu_calc_crc,
};
