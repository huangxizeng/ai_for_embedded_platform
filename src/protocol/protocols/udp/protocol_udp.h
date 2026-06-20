#ifndef PROTOCOL_UDP_H
#define PROTOCOL_UDP_H

#include "protocol/protocol.h"

extern const protocol_codec_t   protocol_udp_codec;
extern const protocol_handler_t protocol_udp_handler;
extern const protocol_def_t     protocol_udp_def;

result_t protocol_udp_start(uint16_t port);
result_t protocol_udp_stop(void);
result_t protocol_udp_send(const uint8_t *data, size_t len,
                           const char *dest_ip, uint16_t dest_port);
result_t protocol_udp_receive(uint8_t *buf, size_t len, size_t *actual,
                              uint32_t timeout_ms);

#endif
