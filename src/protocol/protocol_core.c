#include "protocol/protocol.h"
#include "core/log.h"
#include "hal/hal.h"
#include <string.h>

#define TAG "PROTOCOL"

static event_bus_t *s_event_bus;
static const protocol_def_t *s_protocols[PROTOCOL_MAX_PROTOS];
static uint32_t s_protocol_count;

result_t protocol_init(event_bus_t *bus)
{
    s_event_bus = bus;
    s_protocol_count = 0;
    memset(s_protocols, 0, sizeof(s_protocols));
    LOG_INFO(TAG, "Protocol framework initialized");
    return RESULT_OK;
}

result_t protocol_register(const protocol_def_t *def)
{
    if (!def || s_protocol_count >= PROTOCOL_MAX_PROTOS) return RESULT_INVALID_PARAM;

    for (uint32_t i = 0; i < s_protocol_count; i++) {
        if (s_protocols[i]->id == def->id) return RESULT_BUSY;
    }

    s_protocols[s_protocol_count++] = def;
    LOG_INFO(TAG, "Protocol registered: %s (id=0x%04x)", def->name, def->id);
    return RESULT_OK;
}

result_t protocol_unregister(uint16_t protocol_id)
{
    for (uint32_t i = 0; i < s_protocol_count; i++) {
        if (s_protocols[i]->id == protocol_id) {
            s_protocols[i] = s_protocols[s_protocol_count - 1];
            s_protocols[s_protocol_count - 1] = NULL;
            s_protocol_count--;
            return RESULT_OK;
        }
    }
    return RESULT_NOT_FOUND;
}

const protocol_def_t *protocol_find(uint16_t protocol_id)
{
    for (uint32_t i = 0; i < s_protocol_count; i++) {
        if (s_protocols[i]->id == protocol_id) {
            return s_protocols[i];
        }
    }
    return NULL;
}

result_t protocol_process_frame(uint16_t protocol_id,
                                const uint8_t *raw_data, size_t raw_len,
                                protocol_frame_t *response)
{
    const protocol_def_t *def = protocol_find(protocol_id);
    if (!def || !def->codec || !def->handler) return RESULT_NOT_FOUND;

    protocol_frame_t request;
    memset(&request, 0, sizeof(request));

    result_t ret = def->codec->decode(raw_data, raw_len, &request);
    if (ret != RESULT_OK) return ret;

    if (s_event_bus) {
        event_t evt = {
            .type = EVT_PROTOCOL_FRAME_DECODED,
            .timestamp = hal_get_tick_ms(),
        };
        event_bus_publish(s_event_bus, &evt);
    }

    return def->handler->handle_request(&request, response);
}

result_t protocol_encode_response(uint16_t protocol_id,
                                  const protocol_frame_t *response,
                                  uint8_t *buf, size_t buf_size,
                                  size_t *out_len)
{
    const protocol_def_t *def = protocol_find(protocol_id);
    if (!def || !def->codec) return RESULT_NOT_FOUND;
    return def->codec->encode(response, buf, buf_size, out_len);
}

void protocol_deinit(void)
{
    s_event_bus = NULL;
    s_protocol_count = 0;
    memset(s_protocols, 0, sizeof(s_protocols));
}
