#ifndef PROTOCOL_MQTT_H
#define PROTOCOL_MQTT_H

#include "protocol/protocol.h"

extern const protocol_codec_t   protocol_mqtt_codec;
extern const protocol_handler_t protocol_mqtt_handler;
extern const protocol_def_t     protocol_mqtt_def;

result_t mqtt_connect(const char *broker, uint16_t port);
result_t mqtt_publish(const char *topic, const uint8_t *data, size_t len);
result_t mqtt_subscribe(const char *topic);
result_t mqtt_disconnect(void);

#endif
