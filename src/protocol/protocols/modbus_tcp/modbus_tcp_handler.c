#include "protocol/protocol.h"
#include "modbus_tcp.h"
#include <string.h>

static result_t modbus_tcp_handle_request(const protocol_frame_t *req,
                                          protocol_frame_t *resp)
{
    resp->header.transaction_id = req->header.transaction_id;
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

static result_t modbus_tcp_handle_response(const protocol_frame_t *resp,
                                           void *user_ctx)
{
    (void)resp;
    (void)user_ctx;
    return RESULT_OK;
}

const protocol_handler_t modbus_tcp_handler = {
    .name            = "MODBUS_TCP",
    .handle_request  = modbus_tcp_handle_request,
    .handle_response = modbus_tcp_handle_response,
};

const protocol_def_t modbus_tcp_def = {
    .name    = "MODBUS_TCP",
    .id      = 0x0200,
    .codec   = &modbus_tcp_codec,
    .handler = &modbus_tcp_handler,
};
