#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H

#include "protocol/protocol.h"

extern const protocol_codec_t   modbus_rtu_codec;
extern const protocol_handler_t modbus_rtu_handler;
extern const protocol_def_t     modbus_rtu_def;

#endif
