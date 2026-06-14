#ifndef MODULE_H
#define MODULE_H

#include "types.h"
#include "event_bus.h"

typedef struct module_ops {
    const char *name;
    result_t (*init)(void *ctx);
    result_t (*start)(void *ctx);
    result_t (*stop)(void *ctx);
    result_t (*deinit)(void *ctx);
} module_ops_t;

typedef struct module {
    const module_ops_t *ops;
    module_state_t      state;
    void               *ctx;
    event_bus_t        *event_bus;
} module_t;

result_t module_init(module_t *mod, const module_ops_t *ops,
                     void *ctx, event_bus_t *bus);
result_t module_start(module_t *mod);
result_t module_stop(module_t *mod);
result_t module_deinit(module_t *mod);

#endif
