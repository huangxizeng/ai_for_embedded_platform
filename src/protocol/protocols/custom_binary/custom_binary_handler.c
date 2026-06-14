#include "protocol/protocol.h"
#include "custom_binary.h"
#include <string.h>

static result_t custom_handle_request(const protocol_frame_t *req,
                                      protocol_frame_t *resp)
{
    resp->header.function_code = req->header.function_code;
    resp->header.source_addr   = req->header.dest_addr;
    resp->header.dest_addr     = req->header.source_addr;

    switch (req->header.function_code) {
    case 0x01:
        resp->payload[0] = 0x00;
        resp->payload_len = 1;
        break;
    case 0x02:
        resp->payload[0] = 0x00;
        resp->payload_len = 1;
        break;
    default:
        resp->payload[0] = 0xFF;
        resp->payload_len = 1;
        break;
    }
    return RESULT_OK;
}

static result_t custom_handle_response(const protocol_frame_t *resp,
                                       void *user_ctx)
{
    (void)resp;
    (void)user_ctx;
    return RESULT_OK;
}

const protocol_handler_t custom_binary_handler = {
    .name            = "CUSTOM_BINARY",
    .handle_request  = custom_handle_request,
    .handle_response = custom_handle_response,
};

const protocol_def_t custom_binary_def = {
    .name    = "CUSTOM_BINARY",
    .id      = 0x0001,
    .codec   = &custom_binary_codec,
    .handler = &custom_binary_handler,
};
