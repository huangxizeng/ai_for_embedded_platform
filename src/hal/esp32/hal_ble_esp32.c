#ifdef PLATFORM_ESP32

#include "hal/hal_ble.h"
#include "core/log.h"
#include <string.h>

#define TAG "HAL_BLE_ESP32"

#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "esp_bt_defs.h"

static uint16_t s_gatts_if = ESP_GATT_IF_NONE;
static uint16_t s_conn_id = 0;
static bool s_connected = false;
static bool s_advertising = false;
static bool s_scanning = false;
static ble_role_t s_role = BLE_ROLE_SLAVE;

static ble_rx_cb s_rx_callback = NULL;
static ble_conn_cb s_conn_callback = NULL;
static void *s_user_data = NULL;
static char s_device_name[32] = "EmbeddedDev";
static char s_service_uuid_str[BLE_UUID_LEN] = "00001800-0000-1000-8000-00805f9b34fb";
static char s_tx_uuid_str[BLE_UUID_LEN] = "00002a00-0000-1000-8000-00805f9b34fb";
static char s_rx_uuid_str[BLE_UUID_LEN] = "00002a01-0000-1000-8000-00805f9b34fb";
static uint16_t s_mtu_size = 247;
static uint16_t s_adv_interval = 0x0040;

static esp_bt_uuid_t s_service_uuid;
static esp_bt_uuid_t s_tx_uuid;
static esp_bt_uuid_t s_rx_uuid;

static uint16_t s_service_handle = 0;
static uint16_t s_tx_handle = 0;
static uint16_t s_rx_handle = 0;

static esp_ble_adv_params_t s_adv_params = {
    .adv_int_min = 0x0020,
    .adv_int_max = 0x0040,
    .adv_type = ADV_TYPE_IND,
    .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
    .channel_map = ADV_CHNL_ALL,
    .adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY,
};

static esp_ble_scan_params_t s_scan_params = {
    .scan_type = BLE_SCAN_TYPE_PASSIVE,
    .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
    .scan_filter_policy = BLE_SCAN_FILTER_ALLOW_ALL,
    .scan_interval = 0x0050,
    .scan_window = 0x0030,
};

static uint8_t parse_uuid_str(const char *str, esp_bt_uuid_t *uuid)
{
    if (!str || !uuid) return 1;

    uint32_t d1, d2, d3, d4;
    uint16_t d5;
    if (sscanf(str, "%08x-%04hx-%04hx-%04hx-%04hx%08x",
               &d1, &d5, &d5, &d5, &d5, &d4) >= 1) {
        if (strlen(str) == 4) {
            uuid->len = 2;
            uuid->uuid.uuid16 = (uint16_t)strtol(str, NULL, 16);
        } else if (strlen(str) == 8) {
            uuid->len = 4;
            uuid->uuid.uuid32 = (uint32_t)strtol(str, NULL, 16);
        } else {
            uuid->len = 16;
            uint8_t *p = (uint8_t *)&uuid->uuid.uuid128;
            for (int i = 0; i < 16; i++) {
                p[i] = 0;
            }
        }
        return 0;
    }
    return 1;
}

static void gap_event_handler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param)
{
    switch (event) {
    case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
        if (param->adv_start_cmpl.status == ESP_BT_STATUS_SUCCESS) {
            s_advertising = true;
            LOG_INFO(TAG, "Advertising started");
        } else {
            LOG_ERROR(TAG, "Advertising start failed: %d", param->adv_start_cmpl.status);
        }
        break;
    case ESP_GAP_BLE_ADV_STOP_COMPLETE_EVT:
        s_advertising = false;
        LOG_INFO(TAG, "Advertising stopped");
        break;
    case ESP_GAP_BLE_SCAN_RESULT_EVT:
        if (param->scan_rst.search_evt == ESP_GAP_SEARCH_INQ_RES_EVT) {
            LOG_INFO(TAG, "Device found: %02X:%02X:%02X:%02X:%02X:%02X",
                     param->scan_rst.bda[0], param->scan_rst.bda[1],
                     param->scan_rst.bda[2], param->scan_rst.bda[3],
                     param->scan_rst.bda[4], param->scan_rst.bda[5]);
        } else if (param->scan_rst.search_evt == ESP_GAP_SEARCH_INQ_CMPL_EVT) {
            s_scanning = false;
            LOG_INFO(TAG, "Scan complete");
        }
        break;
    case ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT:
        LOG_INFO(TAG, "Scan params set");
        break;
    case ESP_GAP_BLE_UPDATE_CONN_PARAMS_EVT:
        LOG_INFO(TAG, "Connection params updated, status=%d", param->update_conn_params.status);
        break;
    default:
        break;
    }
}

static void gatts_event_handler(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if,
                                 esp_ble_gatts_cb_param_t *param)
{
    switch (event) {
    case ESP_GATTS_REG_EVT:
        if (param->reg.status == ESP_GATT_OK) {
            s_gatts_if = gatts_if;
        }
        esp_ble_gap_set_device_name(s_device_name);
        break;

    case ESP_GATTS_CREAT_ATTR_TAB_EVT:
        if (param->add_attr_tab.status == ESP_GATT_OK &&
            param->add_attr_tab.num_handle == 3) {
            s_service_handle = param->add_attr_tab.handles[0];
            s_tx_handle = param->add_attr_tab.handles[1];
            s_rx_handle = param->add_attr_tab.handles[2];
            LOG_INFO(TAG, "Attribute table created: svc=%d tx=%d rx=%d",
                     s_service_handle, s_tx_handle, s_rx_handle);
        }
        break;

    case ESP_GATTS_CONNECT_EVT:
        s_conn_id = param->connect.conn_id;
        s_gatts_if = param->connect.gatts_if;
        s_connected = true;
        LOG_INFO(TAG, "Client connected, conn_id=%d", s_conn_id);
        if (s_conn_callback) s_conn_callback(true, s_user_data);
        break;

    case ESP_GATTS_DISCONNECT_EVT:
        s_connected = false;
        LOG_INFO(TAG, "Client disconnected");
        esp_ble_gap_start_advertising(&s_adv_params);
        if (s_conn_callback) s_conn_callback(false, s_user_data);
        break;

    case ESP_GATTS_WRITE_EVT:
        if (!param->write.is_prep && param->write.handle == s_rx_handle) {
            if (s_rx_callback) {
                s_rx_callback(param->write.value, param->write.len, s_user_data);
            }
        }
        break;

    case ESP_GATTS_MTU_EVT:
        s_mtu_size = param->mtu.mtu;
        LOG_INFO(TAG, "MTU updated to %d", s_mtu_size);
        break;

    default:
        break;
    }
}

result_t hal_ble_init(const ble_config_t *config)
{
    if (!config) return RESULT_INVALID_PARAM;

    if (config->device_name) strncpy(s_device_name, config->device_name, sizeof(s_device_name) - 1);
    s_role = config->role;
    if (config->service_uuid[0]) strncpy(s_service_uuid_str, config->service_uuid, BLE_UUID_LEN - 1);
    if (config->tx_uuid[0]) strncpy(s_tx_uuid_str, config->tx_uuid, BLE_UUID_LEN - 1);
    if (config->rx_uuid[0]) strncpy(s_rx_uuid_str, config->rx_uuid, BLE_UUID_LEN - 1);
    s_mtu_size = config->mtu_size ? config->mtu_size : 247;
    s_adv_interval = config->adv_interval ? config->adv_interval : 0x0040;
    s_rx_callback = config->rx_callback;
    s_conn_callback = config->conn_callback;
    s_user_data = config->user_data;

    parse_uuid_str(s_service_uuid_str, &s_service_uuid);
    parse_uuid_str(s_tx_uuid_str, &s_tx_uuid);
    parse_uuid_str(s_rx_uuid_str, &s_rx_uuid);

    s_adv_params.adv_int_min = s_adv_interval;
    s_adv_params.adv_int_max = s_adv_interval + 0x0010;

    ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));

    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&bt_cfg));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BLE));
    ESP_ERROR_CHECK(esp_bluedroid_init());
    ESP_ERROR_CHECK(esp_bluedroid_enable());

    ESP_ERROR_CHECK(esp_ble_gap_register_callback(gap_event_handler));
    ESP_ERROR_CHECK(esp_ble_gatts_register_callback(gatts_event_handler));
    ESP_ERROR_CHECK(esp_ble_gatts_app_register(0x01));
    ESP_ERROR_CHECK(esp_ble_gatt_set_local_mtu(s_mtu_size));

    esp_gatts_attr_db_t svc_db[] = {
        {{2, (uint8_t *)&s_service_uuid}, ESP_GATT_PERMIT_READ, 0, 0},
        {{2, (uint8_t *)&s_tx_uuid}, ESP_GATT_PERMIT_READ, ESP_GATT_CHAR_PROP_READ | ESP_GATT_CHAR_PROP_NOTIFY, 0},
        {{2, (uint8_t *)&s_rx_uuid}, ESP_GATT_PERMIT_WRITE, ESP_GATT_CHAR_PROP_WRITE | ESP_GATT_CHAR_PROP_WRITE_NR, 0},
    };
    esp_ble_gatts_create_attr_tab(svc_db, s_gatts_if, 3, 0);

    LOG_INFO(TAG, "BLE initialized: name=%s role=%s svc=%s tx=%s rx=%s mtu=%u",
             s_device_name, s_role == BLE_ROLE_MASTER ? "Master" : "Slave",
             s_service_uuid_str, s_tx_uuid_str, s_rx_uuid_str, s_mtu_size);
    return RESULT_OK;
}

result_t hal_ble_send(const uint8_t *data, size_t len)
{
    if (!s_connected || !data || len == 0) return RESULT_ERROR;
    esp_ble_gatts_send_indicate(s_gatts_if, s_conn_id, s_tx_handle, len, (uint8_t *)data, false);
    return RESULT_OK;
}

result_t hal_ble_receive(uint8_t *buf, size_t len, size_t *actual, uint32_t timeout_ms)
{
    (void)buf; (void)len; (void)timeout_ms;
    if (actual) *actual = 0;
    return RESULT_OK;
}

result_t hal_ble_start_advertising(void)
{
    esp_err_t ret = esp_ble_gap_start_advertising(&s_adv_params);
    return (ret == ESP_OK) ? RESULT_OK : RESULT_ERROR;
}

result_t hal_ble_stop_advertising(void)
{
    esp_err_t ret = esp_ble_gap_stop_advertising();
    return (ret == ESP_OK) ? RESULT_OK : RESULT_ERROR;
}

result_t hal_ble_start_scan(void)
{
    esp_err_t ret = esp_ble_gap_set_scan_params(&s_scan_params);
    if (ret != ESP_OK) return RESULT_ERROR;
    ret = esp_ble_gap_start_scanning(0);
    s_scanning = (ret == ESP_OK);
    return (ret == ESP_OK) ? RESULT_OK : RESULT_ERROR;
}

result_t hal_ble_stop_scan(void)
{
    esp_err_t ret = esp_ble_gap_stop_scanning();
    s_scanning = false;
    return (ret == ESP_OK) ? RESULT_OK : RESULT_ERROR;
}

result_t hal_ble_connect(const uint8_t *addr)
{
    (void)addr;
    return RESULT_OK;
}

result_t hal_ble_disconnect(void)
{
    if (s_connected) {
        esp_ble_gatts_close(s_gatts_if, s_conn_id);
    }
    return RESULT_OK;
}

bool hal_ble_is_connected(void) { return s_connected; }
bool hal_ble_is_scanning(void) { return s_scanning; }

void hal_ble_deinit(void)
{
    esp_bluedroid_disable();
    esp_bluedroid_deinit();
    esp_bt_controller_disable();
    esp_bt_controller_deinit();
    s_connected = false;
    s_advertising = false;
    s_scanning = false;
    LOG_INFO(TAG, "BLE deinitialized");
}

#endif
