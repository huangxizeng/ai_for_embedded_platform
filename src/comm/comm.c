#include "comm/comm.h"
#include "core/log.h"
#include <string.h>

#define TAG "COMM"

result_t comm_init(comm_handle_t *handle, const comm_ops_t *ops, void *ctx)
{
    if (!handle || !ops) return RESULT_INVALID_PARAM;
    memset(handle, 0, sizeof(comm_handle_t));
    handle->ops = ops;
    handle->ctx = ctx;
    if (ops->init) {
        return ops->init(ctx);
    }
    return RESULT_OK;
}

result_t comm_send(comm_handle_t *handle, const uint8_t *data, size_t len)
{
    if (!handle || !handle->ops || !handle->ops->send) return RESULT_INVALID_PARAM;
    return handle->ops->send(handle->ctx, data, len);
}

result_t comm_receive(comm_handle_t *handle, uint8_t *buf, size_t len,
                      size_t *actual, uint32_t timeout_ms)
{
    if (!handle || !handle->ops || !handle->ops->receive) return RESULT_INVALID_PARAM;
    return handle->ops->receive(handle->ctx, buf, len, actual, timeout_ms);
}

result_t comm_set_rx(comm_handle_t *handle, comm_rx_cb cb, void *user_data)
{
    if (!handle) return RESULT_INVALID_PARAM;
    handle->rx_cb = cb;
    handle->rx_user_data = user_data;
    if (handle->ops && handle->ops->set_rx_callback) {
        return handle->ops->set_rx_callback(handle->ctx, cb, user_data);
    }
    return RESULT_OK;
}

bool comm_is_connected(comm_handle_t *handle)
{
    if (!handle || !handle->ops || !handle->ops->is_connected) return false;
    return handle->ops->is_connected(handle->ctx);
}
