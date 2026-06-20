#include "comm/comm_ble.h"
#include "comm/comm.h"
#include "hal/hal.h"
#include "core/config.h"
#include "core/log.h"
#include <string.h>

#define TAG "COMM_BLE"

typedef struct {
    char name[32];
    ble_role_t role;
    char service_uuid[37];
    char tx_uuid[37];
    char rx_uuid[37];
    uint16_t mtu_size;
    uint16_t adv_interval;
    uint8_t rx_buf[512];
    size_t rx_len;
} ble_comm_ctx_t;

static ble_comm_ctx_t s_ble_ctx;

static void ble_rx_handler(const uint8_t *data, size_t len, void *user_data)
{
    ble_comm_ctx_t *ctx = (ble_comm_ctx_t *)user_data;
    if (len > sizeof(ctx->rx_buf)) len = sizeof(ctx->rx_buf);
    memcpy(ctx->rx_buf, data, len);
    ctx->rx_len = len;
    LOG_DEBUG(TAG, "RX [%zu bytes]", len);
}

static void ble_conn_handler(bool connected, void *user_data)
{
    (void)user_data;
    LOG_INFO(TAG, "Connection state: %s", connected ? "connected" : "disconnected");
}

static result_t ble_comm_init(void *ctx)
{
    ble_comm_ctx_t *bctx = (ble_comm_ctx_t *)ctx;
    const app_config_t *cfg = config_get();

    ble_config_t ble_cfg;
    memset(&ble_cfg, 0, sizeof(ble_cfg));
    ble_cfg.device_name = bctx->name[0] ? bctx->name : cfg->ble.device_name;
    ble_cfg.role = bctx->role;
    strncpy(ble_cfg.service_uuid, bctx->service_uuid, BLE_UUID_LEN - 1);
    strncpy(ble_cfg.tx_uuid, bctx->tx_uuid, BLE_UUID_LEN - 1);
    strncpy(ble_cfg.rx_uuid, bctx->rx_uuid, BLE_UUID_LEN - 1);
    ble_cfg.mtu_size = bctx->mtu_size;
    ble_cfg.adv_interval = bctx->adv_interval;
    ble_cfg.rx_callback = ble_rx_handler;
    ble_cfg.conn_callback = ble_conn_handler;
    ble_cfg.user_data = bctx;

    result_t ret = hal_ble_init(&ble_cfg);
    if (ret != RESULT_OK) return ret;

    if (bctx->role == BLE_ROLE_SLAVE) {
        return hal_ble_start_advertising();
    }
    return RESULT_OK;
}

static result_t ble_comm_send(void *ctx, const uint8_t *data, size_t len)
{
    (void)ctx;
    return hal_ble_send(data, len);
}

static result_t ble_comm_receive(void *ctx, uint8_t *buf, size_t len,
                                 size_t *actual, uint32_t timeout_ms)
{
    (void)ctx;
    return hal_ble_receive(buf, len, actual, timeout_ms);
}

static result_t ble_comm_set_rx(void *ctx, comm_rx_cb cb, void *user_data)
{
    (void)ctx;
    (void)cb;
    (void)user_data;
    return RESULT_OK;
}

static bool ble_comm_is_connected(void *ctx)
{
    (void)ctx;
    return hal_ble_is_connected();
}

static void ble_comm_deinit(void *ctx)
{
    (void)ctx;
    hal_ble_stop_advertising();
    hal_ble_stop_scan();
    hal_ble_disconnect();
    hal_ble_deinit();
}

static const comm_ops_t ble_ops = {
    .type = COMM_TYPE_BLE,
    .name = "BLE",
    .init = ble_comm_init,
    .send = ble_comm_send,
    .receive = ble_comm_receive,
    .set_rx_callback = ble_comm_set_rx,
    .is_connected = ble_comm_is_connected,
    .deinit = ble_comm_deinit,
};

result_t comm_ble_create(comm_handle_t *handle, const char *device_name)
{
    if (!handle) return RESULT_INVALID_PARAM;

    const app_config_t *cfg = config_get();

    memset(&s_ble_ctx, 0, sizeof(ble_comm_ctx_t));
    if (device_name) {
        strncpy(s_ble_ctx.name, device_name, sizeof(s_ble_ctx.name) - 1);
    }
    s_ble_ctx.role = (cfg->ble.mode == BLE_MODE_MASTER) ? BLE_ROLE_MASTER : BLE_ROLE_SLAVE;
    strncpy(s_ble_ctx.service_uuid, cfg->ble.service_uuid, sizeof(s_ble_ctx.service_uuid) - 1);
    strncpy(s_ble_ctx.tx_uuid, cfg->ble.tx_uuid, sizeof(s_ble_ctx.tx_uuid) - 1);
    strncpy(s_ble_ctx.rx_uuid, cfg->ble.rx_uuid, sizeof(s_ble_ctx.rx_uuid) - 1);
    s_ble_ctx.mtu_size = cfg->ble.mtu_size;
    s_ble_ctx.adv_interval = cfg->ble.adv_interval;

    LOG_INFO(TAG, "BLE comm created: name=%s role=%s uuid=%s",
             s_ble_ctx.name,
             s_ble_ctx.role == BLE_ROLE_MASTER ? "Master" : "Slave",
             s_ble_ctx.service_uuid);

    return comm_init(handle, &ble_ops, &s_ble_ctx);
}
