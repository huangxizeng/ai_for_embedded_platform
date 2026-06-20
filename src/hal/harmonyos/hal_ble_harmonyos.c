#ifdef PLATFORM_HARMONYOS

#include "hal/hal_ble.h"
#include "core/log.h"
#include <string.h>

#define TAG "HAL_BLE_HARMONYOS"

#include "ohos_bt_gatt.h"
#include "ohos_bt_adapter.h"
#include "ohos_types.h"

static uint16_t s_conn_id = 0;
static bool s_connected = false;
static uint16_t s_service_id = 0;
static uint16_t s_char_id = 0;

static ble_rx_cb s_rx_callback = NULL;
static ble_conn_cb s_conn_callback = NULL;
static void *s_user_data = NULL;
static char s_device_name[32] = "EmbeddedDev";

static BtGattRegisterCallback s_register_cb = NULL;
static BtGattConnectionStateCallback s_conn_state_cb = NULL;
static BtGattConnectCallback s_connect_cb = NULL;
static BtGattServerReadCallback s_read_cb = NULL;
static BtGattServerWriteCallback s_write_cb = NULL;
static BtGattServerIndSendCallback s_ind_send_cb = NULL;

static void gatt_register_cb(int status, int serverId)
{
    if (status == 0) {
        LOG_INFO(TAG, "GATT server registered, serverId=%d", serverId);
    } else {
        LOG_ERROR(TAG, "GATT server registration failed: %d", status);
    }
}

static void gatt_conn_state_cb(int connId, int state, int reason)
{
    if (state == OHOS_BT_CONN_STATE_CONNECTED) {
        s_conn_id = connId;
        s_connected = true;
        LOG_INFO(TAG, "Client connected, connId=%d", connId);

        if (s_conn_callback) {
            s_conn_callback(true, s_user_data);
        }
    } else if (state == OHOS_BT_CONN_STATE_DISCONNECTED) {
        s_connected = false;
        LOG_INFO(TAG, "Client disconnected, reason=%d", reason);

        if (s_conn_callback) {
            s_conn_callback(false, s_user_data);
        }
    }
}

static void gatt_connect_cb(int connId, int state)
{
    LOG_INFO(TAG, "GATT connect event, connId=%d state=%d", connId, state);
}

static void gatt_read_cb(int connId, int transId, BtGattReadReq *readReq)
{
    if (!readReq) return;
    LOG_INFO(TAG, "Read request from connId=%d, handle=%d", connId, readReq->handle);
}

static void gatt_write_cb(int connId, int transId, BtGattWriteReq *writeReq)
{
    if (!writeReq) return;
    LOG_INFO(TAG, "Write request from connId=%d, handle=%d, len=%d",
             connId, writeReq->handle, writeReq->length);

    if (s_rx_callback && writeReq->value && writeReq->length > 0) {
        s_rx_callback(writeReq->value, writeReq->length, s_user_data);
    }
}

static void gatt_ind_send_cb(int connId, int status)
{
    LOG_DEBUG(TAG, "Indication sent, connId=%d status=%d", connId, status);
}

result_t hal_ble_init(const ble_config_t *config)
{
    if (!config) return RESULT_INVALID_PARAM;

    if (config->device_name) {
        strncpy(s_device_name, config->device_name, sizeof(s_device_name) - 1);
    }
    s_rx_callback = config->rx_callback;
    s_conn_callback = config->conn_callback;
    s_user_data = config->user_data;

    s_register_cb = gatt_register_cb;
    s_conn_state_cb = gatt_conn_state_cb;
    s_connect_cb = gatt_connect_cb;
    s_read_cb = gatt_read_cb;
    s_write_cb = gatt_write_cb;
    s_ind_send_cb = gatt_ind_send_cb;

    BtGattServerStartAdvertisingParameter advParam = {
        .advData = NULL,
        .advDataLen = 0,
        .scanRspData = NULL,
        .scanRspDataLen = 0,
        .minInterval = 0x0020,
        .maxInterval = 0x0040,
    };

    int ret = BleGattsRegisterCallbacks(s_register_cb, s_conn_state_cb,
                                         s_connect_cb, s_read_cb,
                                         s_write_cb, s_ind_send_cb);
    if (ret != BT_SUCCESS) {
        LOG_ERROR(TAG, "GATT register callbacks failed: %d", ret);
        return RESULT_ERROR;
    }

    ret = BleGattsStartService(s_service_id);
    if (ret != BT_SUCCESS) {
        LOG_ERROR(TAG, "Start service failed: %d", ret);
        return RESULT_ERROR;
    }

    ret = BleStartAdv(&advParam);
    if (ret != BT_SUCCESS) {
        LOG_ERROR(TAG, "Start advertising failed: %d", ret);
        return RESULT_ERROR;
    }

    LOG_INFO(TAG, "BLE initialized, name=%s", s_device_name);
    return RESULT_OK;
}

result_t hal_ble_send(const uint8_t *data, size_t len)
{
    if (!s_connected || !data || len == 0) return RESULT_ERROR;

    BtGattServerResponse response = {
        .attrValue = (uint8_t *)data,
        .attrLen = len,
        .attrHandle = s_char_id,
    };

    int ret = BleGattsSendResponse(s_conn_id, 0, BT_SUCCESS, &response);
    if (ret != BT_SUCCESS) {
        LOG_ERROR(TAG, "Send response failed: %d", ret);
        return RESULT_ERROR;
    }

    return RESULT_OK;
}

result_t hal_ble_start_advertising(void)
{
    BtGattServerStartAdvertisingParameter advParam = {
        .advData = NULL,
        .advDataLen = 0,
        .scanRspData = NULL,
        .scanRspDataLen = 0,
        .minInterval = 0x0020,
        .maxInterval = 0x0040,
    };

    int ret = BleStartAdv(&advParam);
    return (ret == BT_SUCCESS) ? RESULT_OK : RESULT_ERROR;
}

result_t hal_ble_stop_advertising(void)
{
    int ret = BleStopAdv();
    return (ret == BT_SUCCESS) ? RESULT_OK : RESULT_ERROR;
}

bool hal_ble_is_connected(void)
{
    return s_connected;
}

void hal_ble_deinit(void)
{
    BleStopAdv();
    s_connected = false;
    s_conn_id = 0;
    LOG_INFO(TAG, "BLE deinitialized");
}

#endif
