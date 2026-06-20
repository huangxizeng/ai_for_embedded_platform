#ifdef PLATFORM_STM32

#include "hal/hal_ble.h"
#include "core/log.h"
#include <string.h>

#define TAG "HAL_BLE_STM32"

#include "stm32wbxx.h"
#include "stm32wbxx_hal.h"
#include "app_common.h"
#include "stm32_seq.h"
#include "ble.h"
#include "ble_gap.h"
#include "ble_aci.h"
#include "ble_gatt.h"
#include "ble_gatt_aci.h"
#include "ble_gap_aci.h"
#include "shci.h"

#define APP_BLE_GAP_ROLE               GAP_PERIPHERAL_ROLE
#define ADV_INTERVAL_MIN               0x0020
#define ADV_INTERVAL_MAX               0x0040
#define CONN_INTERVAL_MIN              0x0006
#define CONN_INTERVAL_MAX              0x0020
#define SLAVE_LATENCY                  0
#define SUPervISION_TIMEOUT            0x00C8
#define LEN_UUID_16                    2
#define LEN_UUID_128                   16
#define CHARACTERISTIC_VALUE_MAX_LEN   247

static uint16_t s_conn_handle = 0xFFFF;
static bool s_connected = false;
static uint16_t s_service_handle = 0;
static uint16_t s_char_handle = 0;
static uint16_t s_cccd_handle = 0;

static ble_rx_cb s_rx_callback = NULL;
static ble_conn_cb s_conn_callback = NULL;
static void *s_user_data = NULL;
static char s_device_name[32] = "EmbeddedDev";

static uint8_t s_char_value[CHARACTERISTIC_VALUE_MAX_LEN];
static uint8_t s_adv_buffer[28];

static void set_adv_data(void)
{
    uint16_t idx = 0;
    uint16_t uuid = 0x1800;

    s_adv_buffer[idx++] = 2;
    s_adv_buffer[idx++] = AD_TYPE_FLAGS;
    s_adv_buffer[idx++] = FLAG_BIT_0 | FLAG_BIT_1;

    s_adv_buffer[idx++] = 3;
    s_adv_buffer[idx++] = AD_TYPE_16_BITS_SERV_UUID;
    s_adv_buffer[idx++] = uuid & 0xFF;
    s_adv_buffer[idx++] = (uuid >> 8) & 0xFF;

    uint8_t name_len = strlen(s_device_name);
    if (name_len > 20) name_len = 20;
    s_adv_buffer[idx++] = name_len + 1;
    s_adv_buffer[idx++] = AD_TYPE_COMPLETE_LOCAL_NAME;
    memcpy(&s_adv_buffer[idx], s_device_name, name_len);
    idx += name_len;

    aci_gap_set_advertising_data(0, idx, s_adv_buffer);
}

static void user_notify_process(void)
{
    tBleStatus ret;

    if (s_conn_handle != 0xFFFF) {
        ret = aci_gatt_update_char_value(s_service_handle, s_char_handle,
                                          0, 0, NULL);
        if (ret != BLE_STATUS_SUCCESS) {
            LOG_ERROR(TAG, "Update char value failed: 0x%02X", ret);
        }
    }
}

static void hci_notify_asynchronously(void)
{
    UTIL_SEQ_SetTask(1 << CFG_TASK_HCI_ASYNCH_EVT, CFG_SCH_BAR_SOCKET);
}

static void BLE_SVC_GATT_EvtRx(tBleBufferReadEventData *pData)
{
    if (pData->event == EVT_LE_DATA_LENGTH_CHANGE) {
        LOG_INFO(TAG, "Data length changed");
    }
}

static void BLE_SVC_GAP_EvtRx(void *pPayload)
{
    hci_event_pckt *event_pckt = (hci_event_pckt *)(((tHCI_Pkt *)pPayload)->data);
    evt_blecore_aci *blecore_evt = (evt_blecore_aci *)event_pckt->data;

    switch (event_pckt->evt) {
    case EVT_LE_META_EVT:
        switch (blecore_evt->subevent_code) {
        case EVT_LE_CONNECTION_COMPLETE: {
            evt_le_connection_complete *conn_evt = (evt_le_connection_complete *)blecore_evt->data;
            if (conn_evt->status == 0) {
                s_conn_handle = conn_evt->connection_handle;
                s_connected = true;
                LOG_INFO(TAG, "Connected, handle=0x%04X", s_conn_handle);

                if (s_conn_callback) {
                    s_conn_callback(true, s_user_data);
                }

                aci_l2cap_connection_parameter_update_req(s_conn_handle,
                    CONN_INTERVAL_MIN, CONN_INTERVAL_MAX, SLAVE_LATENCY, SUPervision_TIMEOUT);
            }
            break;
        }
        case EVT_LE_DISCONNECTION_COMPLETE: {
            evt_le_disconnection_complete *disc_evt = (evt_le_disconnection_complete *)blecore_evt->data;
            if (disc_evt->connection_handle == s_conn_handle) {
                s_conn_handle = 0xFFFF;
                s_connected = false;
                LOG_INFO(TAG, "Disconnected");

                if (s_conn_callback) {
                    s_conn_callback(false, s_user_data);
                }

                aci_gap_set_non_connectable(ADV_NONCONNECTABLE_IND, ADV_DIRECTED_HIGH_DUTY_CYCLE);
            }
            break;
        }
        default:
            break;
        }
        break;

    case EVT_VENDOR_ACI_GATT_ATTRIBUTE_MODIFIED:
        break;

    case EVT_LE_PHY_UPDATE_COMPLETE:
        LOG_INFO(TAG, "PHY updated");
        break;

    case EVT_LE_DATA_LENGTH_CHANGE:
        LOG_INFO(TAG, "Data length changed");
        break;

    default:
        break;
    }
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

    SHCI_C2_ble_Init();

    aci_hal_set_tx_power_level(0, 4);

    uint16_t gap_service_handle;
    uint16_t dev_name_char_handle;
    uint16_t appearance_char_handle;

    aci_gatt_add_service(UUID_TYPE_128, &gap_service_uuid, PRIMARY_SERVICE,
                          7, &gap_service_handle);

    aci_gatt_add_char(gap_service_handle, UUID_TYPE_128,
                       &dev_name_uuid, 8, ATTR_ATTRBLE,
                       GATT_PERMIT_READ, 0, 16, 1,
                       &dev_name_char_handle);

    aci_gatt_add_char(gap_service_handle, UUID_TYPE_128,
                       &appearance_uuid, 2, ATTR_ATTRBLE,
                       GATT_PERMIT_READ, 0, 2, 1,
                       &appearance_char_handle);

    aci_gap_init(APP_BLE_GAP_ROLE, 0, 0x07, &s_service_handle, &s_char_handle, &s_cccd_handle);

    const uint8_t char_uuid[16] = {
        0xfb, 0x34, 0x9b, 0x5f, 0x80, 0x00, 0x00, 0x80,
        0x00, 0x10, 0x00, 0x00, 0x01, 0x2a, 0x00, 0x00
    };

    aci_gatt_add_char(s_service_handle, UUID_TYPE_128,
                       char_uuid, CHARACTERISTIC_VALUE_MAX_LEN,
                       ATTR_AUTH_FLAG,
                       GATT_PERMIT_READ | GATT_PERMIT_WRITE,
                       GATT_NOTIFY_ATTRIBUTE_WRITE | GATT_NOTIFY_WRITE_REQ_AND_WAIT_FOR_APPL_ANSWER,
                       16, 0, &s_char_handle);

    aci_gap_set_auth_requirement(MITM_PROTECTION_REQUIRED,
                                  OOB_AUTH_DATA_NOT_PRESENT,
                                  NULL, 7, 16,
                                  SECURE_CONNECTION_PAIRING,
                                  USE_FIXED_PIN_FOR_PAIRING,
                                  0x0000,
                                  BONDING);

    set_adv_data();

    aci_gap_set_discoverable(ADV_IND, ADV_INTERVAL_MIN, ADV_INTERVAL_MAX,
                              PUBLIC_ADDR, NO_WHITE_LIST_USED,
                              strlen(s_device_name), s_device_name, 0, NULL, 0, 0);

    LOG_INFO(TAG, "BLE initialized, name=%s", s_device_name);
    return RESULT_OK;
}

result_t hal_ble_send(const uint8_t *data, size_t len)
{
    if (!s_connected || !data || len == 0) return RESULT_ERROR;

    size_t send_len = (len > CHARACTERISTIC_VALUE_MAX_LEN) ? CHARACTERISTIC_VALUE_MAX_LEN : len;
    memcpy(s_char_value, data, send_len);

    tBleStatus ret = aci_gatt_update_char_value_ext(s_conn_handle,
                                                      s_service_handle,
                                                      s_char_handle,
                                                      0, send_len, 0, s_char_value);
    if (ret != BLE_STATUS_SUCCESS) {
        LOG_ERROR(TAG, "Send failed: 0x%02X", ret);
        return RESULT_ERROR;
    }

    return RESULT_OK;
}

result_t hal_ble_start_advertising(void)
{
    set_adv_data();
    tBleStatus ret = aci_gap_set_discoverable(ADV_IND, ADV_INTERVAL_MIN, ADV_INTERVAL_MAX,
                                               PUBLIC_ADDR, NO_WHITE_LIST_USED,
                                               strlen(s_device_name), s_device_name,
                                               0, NULL, 0, 0);
    return (ret == BLE_STATUS_SUCCESS) ? RESULT_OK : RESULT_ERROR;
}

result_t hal_ble_stop_advertising(void)
{
    tBleStatus ret = aci_gap_set_non_connectable(ADV_NONCONNECTABLE_IND, ADV_DIRECTED_HIGH_DUTY_CYCLE);
    return (ret == BLE_STATUS_SUCCESS) ? RESULT_OK : RESULT_ERROR;
}

bool hal_ble_is_connected(void)
{
    return s_connected;
}

void hal_ble_deinit(void)
{
    aci_gap_terminate(s_conn_handle);
    s_connected = false;
    s_conn_handle = 0xFFFF;
    LOG_INFO(TAG, "BLE deinitialized");
}

#endif
