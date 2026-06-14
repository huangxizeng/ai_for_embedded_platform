#ifndef EVENT_BUS_H
#define EVENT_BUS_H

#include "types.h"
#include "event_types.h"

#define EVENT_BUS_MAX_HANDLERS  32
#define EVENT_BUS_MAX_QUEUE     64

typedef struct event {
    event_type_t type;
    uint32_t     timestamp;
    uint32_t     source_id;
    uint8_t      data[64];
    size_t       data_len;
} event_t;

typedef void (*event_handler_fn)(const event_t *event, void *user_data);

typedef struct event_subscription {
    event_type_t      type;
    event_handler_fn  handler;
    void             *user_data;
    bool              active;
} event_subscription_t;

typedef struct event_bus {
    event_subscription_t subscriptions[EVENT_BUS_MAX_HANDLERS];
    event_t              queue[EVENT_BUS_MAX_QUEUE];
    volatile uint32_t    queue_head;
    volatile uint32_t    queue_tail;
    uint32_t             handler_count;
} event_bus_t;

result_t event_bus_init(event_bus_t *bus);
result_t event_bus_subscribe(event_bus_t *bus, event_type_t type,
                             event_handler_fn handler, void *user_data);
result_t event_bus_unsubscribe(event_bus_t *bus, event_handler_fn handler);
result_t event_bus_publish(event_bus_t *bus, const event_t *event);
result_t event_bus_process(event_bus_t *bus);
void     event_bus_deinit(event_bus_t *bus);

#endif
