#include "core/module.h"
#include <string.h>

result_t module_init(module_t *mod, const module_ops_t *ops,
                     void *ctx, event_bus_t *bus)
{
    if (!mod || !ops) return RESULT_INVALID_PARAM;

    mod->ops = ops;
    mod->ctx = ctx;
    mod->event_bus = bus;
    mod->state = MODULE_STATE_UNINITIALIZED;

    if (ops->init) {
        result_t ret = ops->init(ctx);
        if (ret != RESULT_OK) return ret;
    }

    mod->state = MODULE_STATE_INITIALIZED;
    return RESULT_OK;
}

result_t module_start(module_t *mod)
{
    if (!mod || !mod->ops) return RESULT_INVALID_PARAM;
    if (mod->state != MODULE_STATE_INITIALIZED) return RESULT_ERROR;

    if (mod->ops->start) {
        result_t ret = mod->ops->start(mod->ctx);
        if (ret != RESULT_OK) {
            mod->state = MODULE_STATE_ERROR;
            return ret;
        }
    }

    mod->state = MODULE_STATE_RUNNING;
    return RESULT_OK;
}

result_t module_stop(module_t *mod)
{
    if (!mod || !mod->ops) return RESULT_INVALID_PARAM;
    if (mod->state != MODULE_STATE_RUNNING) return RESULT_ERROR;

    if (mod->ops->stop) {
        result_t ret = mod->ops->stop(mod->ctx);
        if (ret != RESULT_OK) return ret;
    }

    mod->state = MODULE_STATE_SUSPENDED;
    return RESULT_OK;
}

result_t module_deinit(module_t *mod)
{
    if (!mod || !mod->ops) return RESULT_INVALID_PARAM;

    if (mod->state == MODULE_STATE_RUNNING) {
        module_stop(mod);
    }

    if (mod->ops->deinit) {
        result_t ret = mod->ops->deinit(mod->ctx);
        if (ret != RESULT_OK) return ret;
    }

    mod->state = MODULE_STATE_UNINITIALIZED;
    return RESULT_OK;
}
