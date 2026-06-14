#ifndef MODBUS_TCP_H
#define MODBUS_TCP_H

#include "protocol/protocol.h"

extern const protocol_codec_t   modbus_tcp_codec;
extern const protocol_handler_t modbus_tcp_handler;
extern const protocol_def_t     modbus_tcp_def;

#endif
