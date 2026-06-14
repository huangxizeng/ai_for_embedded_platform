#include "comm/comm_dio.h"
#include "hal/hal.h"

typedef struct {
    uint8_t pin;
    bool state;
} dio_ctx_t;

static result_t dio_init(void *ctx)
{
    dio_ctx_t *dctx = (dio_ctx_t *)ctx;
    gpio_config_t cfg = {
        .mode = GPIO_MODE_OUTPUT,
        .pull = GPIO_PULL_NONE,
    };
    return hal_gpio_init(dctx->pin, &cfg);
}

static result_t dio_send(void *ctx, const uint8_t *data, size_t len)
{
    dio_ctx_t *dctx = (dio_ctx_t *)ctx;
    if (len < 1) return RESULT_INVALID_PARAM;
    dctx->state = data[0] != 0;
    return hal_gpio_write(dctx->pin, dctx->state);
}

static result_t dio_receive(void *ctx, uint8_t *buf, size_t len,
                            size_t *actual, uint32_t timeout_ms)
{
    (void)timeout_ms;
    dio_ctx_t *dctx = (dio_ctx_t *)ctx;
    if (len < 1 || !actual) return RESULT_INVALID_PARAM;
    bool state;
    result_t ret = hal_gpio_read(dctx->pin, &state);
    if (ret == RESULT_OK) {
        buf[0] = state ? 1 : 0;
        *actual = 1;
    }
    return ret;
}

static bool dio_is_connected(void *ctx)
{
    (void)ctx;
    return true;
}

static void dio_deinit(void *ctx)
{
    dio_ctx_t *dctx = (dio_ctx_t *)ctx;
    hal_gpio_deinit(dctx->pin);
}

static const comm_ops_t dio_ops = {
    .type = COMM_TYPE_DIO,
    .name = "DIO",
    .init = dio_init,
    .send = dio_send,
    .receive = dio_receive,
    .set_rx_callback = NULL,
    .is_connected = dio_is_connected,
    .deinit = dio_deinit,
};

result_t comm_dio_create(comm_handle_t *handle, uint8_t pin)
{
    if (!handle) return RESULT_INVALID_PARAM;
    static dio_ctx_t ctx;
    ctx.pin = pin;
    ctx.state = false;
    return comm_init(handle, &dio_ops, &ctx);
}
