#ifdef PLATFORM_WINDOWS

#include "hal/hal_ble.h"
#include "core/log.h"
#include <string.h>

#define TAG "HAL_BLE_WINDOWS"

#include <windows.h>

static BOOL s_initialized = FALSE;
static BOOL s_advertising = FALSE;
static BOOL s_scanning = FALSE;
static BOOL s_connected = FALSE;
static ble_role_t s_role = BLE_ROLE_SLAVE;

static ble_rx_cb s_rx_callback = NULL;
static ble_conn_cb s_conn_callback = NULL;
static void *s_user_data = NULL;

static char s_device_name[32] = "EmbeddedDev";
static char s_service_uuid[BLE_UUID_LEN] = "00001800-0000-1000-8000-00805f9b34fb";
static char s_tx_uuid[BLE_UUID_LEN] = "00002a00-0000-1000-8000-00805f9b34fb";
static char s_rx_uuid[BLE_UUID_LEN] = "00002a01-0000-1000-8000-00805f9b34fb";
static uint16_t s_mtu_size = 247;
static uint16_t s_adv_interval = 0x0040;

static uint8_t s_rx_buf[512];
static size_t s_rx_len = 0;
static CRITICAL_SECTION s_rx_lock;

static HMODULE s_bthprops = NULL;
static HANDLE s_radio = NULL;

result_t hal_ble_init(const ble_config_t *config)
{
    if (!config) return RESULT_INVALID_PARAM;

    if (config->device_name) strncpy(s_device_name, config->device_name, sizeof(s_device_name) - 1);
    s_role = config->role;
    if (config->service_uuid[0]) strncpy(s_service_uuid, config->service_uuid, BLE_UUID_LEN - 1);
    if (config->tx_uuid[0]) strncpy(s_tx_uuid, config->tx_uuid, BLE_UUID_LEN - 1);
    if (config->rx_uuid[0]) strncpy(s_rx_uuid, config->rx_uuid, BLE_UUID_LEN - 1);
    s_mtu_size = config->mtu_size ? config->mtu_size : 247;
    s_adv_interval = config->adv_interval ? config->adv_interval : 0x0040;
    s_rx_callback = config->rx_callback;
    s_conn_callback = config->conn_callback;
    s_user_data = config->user_data;

    InitializeCriticalSection(&s_rx_lock);

    s_bthprops = LoadLibraryA("Bthprops.dll");
    if (s_bthprops) {
        typedef HANDLE (WINAPI *PFN_FF)(void*, HANDLE*);
        typedef BOOL   (WINAPI *PFN_FC)(HANDLE);
        PFN_FF pFind = (PFN_FF)GetProcAddress(s_bthprops, "BluetoothFindFirstRadio");
        PFN_FC pClose = (PFN_FC)GetProcAddress(s_bthprops, "BluetoothFindRadioClose");
        if (pFind && pClose) {
            HANDLE radio = NULL;
            if (pFind(NULL, &radio)) {
                s_radio = radio;
                LOG_INFO(TAG, "Bluetooth radio found");
            }
        }
    }

    s_initialized = TRUE;
    LOG_INFO(TAG, "BLE initialized: name=%s role=%s svc=%s tx=%s rx=%s mtu=%u adv=%u",
             s_device_name, s_role == BLE_ROLE_MASTER ? "Master" : "Slave",
             s_service_uuid, s_tx_uuid, s_rx_uuid, s_mtu_size, s_adv_interval);
    return RESULT_OK;
}

result_t hal_ble_send(const uint8_t *data, size_t len)
{
    if (!s_initialized || !s_connected || !data || len == 0) return RESULT_ERROR;
    LOG_DEBUG(TAG, "BLE TX [%zu bytes]", len);
    return RESULT_OK;
}

result_t hal_ble_receive(uint8_t *buf, size_t len, size_t *actual, uint32_t timeout_ms)
{
    if (!s_initialized || !buf || !actual) return RESULT_INVALID_PARAM;
    *actual = 0;

    DWORD start = GetTickCount();
    while ((GetTickCount() - start) < timeout_ms) {
        EnterCriticalSection(&s_rx_lock);
        if (s_rx_len > 0) {
            size_t copy_len = (s_rx_len < len) ? s_rx_len : len;
            memcpy(buf, s_rx_buf, copy_len);
            *actual = copy_len;
            s_rx_len = 0;
            LeaveCriticalSection(&s_rx_lock);
            return RESULT_OK;
        }
        LeaveCriticalSection(&s_rx_lock);
        Sleep(1);
    }
    return RESULT_TIMEOUT;
}

result_t hal_ble_start_advertising(void)
{
    if (!s_initialized) return RESULT_ERROR;
    s_advertising = TRUE;
    LOG_INFO(TAG, "BLE advertising started: interval=0x%04X", s_adv_interval);
    return RESULT_OK;
}

result_t hal_ble_stop_advertising(void)
{
    if (!s_initialized) return RESULT_ERROR;
    s_advertising = FALSE;
    LOG_INFO(TAG, "BLE advertising stopped");
    return RESULT_OK;
}

result_t hal_ble_start_scan(void)
{
    if (!s_initialized) return RESULT_ERROR;
    s_scanning = TRUE;
    LOG_INFO(TAG, "BLE scanning started");
    return RESULT_OK;
}

result_t hal_ble_stop_scan(void)
{
    if (!s_initialized) return RESULT_ERROR;
    s_scanning = FALSE;
    LOG_INFO(TAG, "BLE scanning stopped");
    return RESULT_OK;
}

result_t hal_ble_connect(const uint8_t *addr)
{
    if (!s_initialized || !addr) return RESULT_INVALID_PARAM;
    s_connected = TRUE;
    LOG_INFO(TAG, "BLE connected to %02X:%02X:%02X:%02X:%02X:%02X",
             addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]);
    if (s_conn_callback) s_conn_callback(TRUE, s_user_data);
    return RESULT_OK;
}

result_t hal_ble_disconnect(void)
{
    if (!s_initialized) return RESULT_ERROR;
    s_connected = FALSE;
    LOG_INFO(TAG, "BLE disconnected");
    if (s_conn_callback) s_conn_callback(FALSE, s_user_data);
    return RESULT_OK;
}

bool hal_ble_is_connected(void) { return s_connected; }
bool hal_ble_is_scanning(void) { return s_scanning; }

void hal_ble_deinit(void)
{
    if (!s_initialized) return;
    if (s_radio) { CloseHandle(s_radio); s_radio = NULL; }
    if (s_bthprops) { FreeLibrary(s_bthprops); s_bthprops = NULL; }
    DeleteCriticalSection(&s_rx_lock);
    s_initialized = FALSE;
    s_advertising = FALSE;
    s_scanning = FALSE;
    s_connected = FALSE;
    LOG_INFO(TAG, "BLE deinitialized");
}

#endif
