#include "core/event_bus.h"
#include <string.h>

result_t event_bus_init(event_bus_t *bus)
{
    if (!bus) return RESULT_INVALID_PARAM;
    memset(bus, 0, sizeof(event_bus_t));
    bus->queue_head = 0;
    bus->queue_tail = 0;
    bus->handler_count = 0;
    return RESULT_OK;
}

result_t event_bus_subscribe(event_bus_t *bus, event_type_t type,
                             event_handler_fn handler, void *user_data)
{
    if (!bus || !handler) return RESULT_INVALID_PARAM;
    if (bus->handler_count >= EVENT_BUS_MAX_HANDLERS) return RESULT_NO_MEMORY;

    for (uint32_t i = 0; i < EVENT_BUS_MAX_HANDLERS; i++) {
        if (!bus->subscriptions[i].active) {
            bus->subscriptions[i].type = type;
            bus->subscriptions[i].handler = handler;
            bus->subscriptions[i].user_data = user_data;
            bus->subscriptions[i].active = true;
            bus->handler_count++;
            return RESULT_OK;
        }
    }
    return RESULT_NO_MEMORY;
}

result_t event_bus_unsubscribe(event_bus_t *bus, event_handler_fn handler)
{
    if (!bus || !handler) return RESULT_INVALID_PARAM;

    for (uint32_t i = 0; i < EVENT_BUS_MAX_HANDLERS; i++) {
        if (bus->subscriptions[i].active &&
            bus->subscriptions[i].handler == handler) {
            bus->subscriptions[i].active = false;
            bus->handler_count--;
            return RESULT_OK;
        }
    }
    return RESULT_NOT_FOUND;
}

result_t event_bus_publish(event_bus_t *bus, const event_t *event)
{
    if (!bus || !event) return RESULT_INVALID_PARAM;

    uint32_t next_head = (bus->queue_head + 1) % EVENT_BUS_MAX_QUEUE;
    if (next_head == bus->queue_tail) return RESULT_BUSY;

    bus->queue[bus->queue_head] = *event;
    bus->queue_head = next_head;
    return RESULT_OK;
}

result_t event_bus_process(event_bus_t *bus)
{
    if (!bus) return RESULT_INVALID_PARAM;

    while (bus->queue_tail != bus->queue_head) {
        event_t *evt = &bus->queue[bus->queue_tail];
        bus->queue_tail = (bus->queue_tail + 1) % EVENT_BUS_MAX_QUEUE;

        for (uint32_t i = 0; i < EVENT_BUS_MAX_HANDLERS; i++) {
            if (bus->subscriptions[i].active &&
                bus->subscriptions[i].handler &&
                (bus->subscriptions[i].type == evt->type ||
                 bus->subscriptions[i].type == EVT_NONE)) {
                bus->subscriptions[i].handler(evt,
                    bus->subscriptions[i].user_data);
            }
        }
    }
    return RESULT_OK;
}

void event_bus_deinit(event_bus_t *bus)
{
    if (!bus) return;
    memset(bus, 0, sizeof(event_bus_t));
}
