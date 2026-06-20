#ifndef PROTOCOL_TCP_H
#define PROTOCOL_TCP_H

#include "protocol/protocol.h"

extern const protocol_codec_t   protocol_tcp_codec;
extern const protocol_handler_t protocol_tcp_handler;
extern const protocol_def_t     protocol_tcp_def;

result_t protocol_tcp_start(uint16_t port);
result_t protocol_tcp_stop(void);
result_t protocol_tcp_send(const uint8_t *data, size_t len);
result_t protocol_tcp_receive(uint8_t *buf, size_t len, size_t *actual, uint32_t timeout_ms);

#endif
