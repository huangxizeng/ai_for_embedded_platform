#include "protocol/protocol.h"
#include "modbus_rtu.h"
#include <string.h>

static result_t modbus_rtu_handle_request(const protocol_frame_t *req,
                                          protocol_frame_t *resp)
{
    resp->header.function_code = req->header.function_code;
    resp->header.source_addr   = req->header.dest_addr;
    resp->header.dest_addr     = req->header.source_addr;

    switch (req->header.function_code) {
    case 0x01:
    case 0x02: {
        resp->payload[0] = 0x02;
        resp->payload[1] = 0x00;
        resp->payload_len = 2;
        break;
    }
    case 0x03:
    case 0x04: {
        resp->payload[0] = 0x04;
        resp->payload[1] = 0x00;
        resp->payload[2] = 0x01;
        resp->payload[3] = 0x00;
        resp->payload_len = 4;
        break;
    }
    case 0x05:
    case 0x06: {
        resp->payload_len = 0;
        break;
    }
    default: {
        resp->header.function_code = req->header.function_code | 0x80;
        resp->payload[0] = 0x01;
        resp->payload_len = 1;
        break;
    }
    }
    return RESULT_OK;
}

static result_t modbus_rtu_handle_response(const protocol_frame_t *resp,
                                           void *user_ctx)
{
    (void)resp;
    (void)user_ctx;
    return RESULT_OK;
}

const protocol_handler_t modbus_rtu_handler = {
    .name            = "MODBUS_RTU",
    .handle_request  = modbus_rtu_handle_request,
    .handle_response = modbus_rtu_handle_response,
};

const protocol_def_t modbus_rtu_def = {
    .name    = "MODBUS_RTU",
    .id      = 0x0100,
    .codec   = &modbus_rtu_codec,
    .handler = &modbus_rtu_handler,
};
