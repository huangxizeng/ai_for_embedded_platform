#ifndef PROTOCOL_HTTP_H
#define PROTOCOL_HTTP_H

#include "protocol/protocol.h"

extern const protocol_codec_t   protocol_http_codec;
extern const protocol_handler_t protocol_http_handler;
extern const protocol_def_t     protocol_http_def;

result_t protocol_http_start(uint16_t port);
result_t protocol_http_stop(void);

#endif
