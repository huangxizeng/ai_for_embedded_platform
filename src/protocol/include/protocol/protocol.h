#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "core/types.h"
#include "core/event_bus.h"

#define PROTOCOL_MAX_FRAME_SIZE  512
#define PROTOCOL_MAX_PROTOS      16

typedef struct {
    uint32_t source_addr;
    uint32_t dest_addr;
    uint8_t  function_code;
    uint16_t transaction_id;
} protocol_header_t;

typedef struct {
    protocol_header_t header;
    uint8_t  payload[PROTOCOL_MAX_FRAME_SIZE - sizeof(protocol_header_t)];
    size_t   payload_len;
} protocol_frame_t;

typedef struct protocol_codec {
    const char *name;
    result_t (*encode)(const protocol_frame_t *frame, uint8_t *buf,
                       size_t buf_size, size_t *out_len);
    result_t (*decode)(const uint8_t *buf, size_t len,
                       protocol_frame_t *frame);
    uint16_t (*calc_crc)(const uint8_t *data, size_t len);
} protocol_codec_t;

typedef struct protocol_handler {
    const char *name;
    result_t (*handle_request)(const protocol_frame_t *request,
                               protocol_frame_t *response);
    result_t (*handle_response)(const protocol_frame_t *response,
                                void *user_ctx);
} protocol_handler_t;

typedef struct protocol_def {
    const char              *name;
    uint16_t                 id;
    const protocol_codec_t  *codec;
    const protocol_handler_t *handler;
} protocol_def_t;

result_t protocol_init(event_bus_t *bus);
result_t protocol_register(const protocol_def_t *def);
result_t protocol_unregister(uint16_t protocol_id);
const protocol_def_t *protocol_find(uint16_t protocol_id);
result_t protocol_process_frame(uint16_t protocol_id,
                                const uint8_t *raw_data, size_t raw_len,
                                protocol_frame_t *response);
result_t protocol_encode_response(uint16_t protocol_id,
                                  const protocol_frame_t *response,
                                  uint8_t *buf, size_t buf_size,
                                  size_t *out_len);
void     protocol_deinit(void);

#endif
