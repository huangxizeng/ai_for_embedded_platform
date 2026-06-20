#ifdef PLATFORM_LINUX

#include "hal/hal_ble.h"
#include "core/log.h"
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <pthread.h>

#define TAG "HAL_BLE_LINUX"

#include <bluetooth/bluetooth.h>
#include <bluetooth/hci.h>
#include <bluetooth/hci_lib.h>
#include <bluetooth/gatt.h>
#include <bluetooth/uuid.h>
#include <bluetooth/bluetooth.h>

#define ATT_MTU_DEFAULT 23
#define ATT_MTU_MAX 517

static int s_dev_id = -1;
static int s_socket = -1;
static bool s_connected = false;
static bdaddr_t s_peer_addr;
static uint16_t s_conn_handle = 0;
static uint16_t s_mtu = ATT_MTU_DEFAULT;

static ble_rx_cb s_rx_callback = NULL;
static ble_conn_cb s_conn_callback = NULL;
static void *s_user_data = NULL;
static char s_device_name[32] = "EmbeddedDev";

static pthread_t s_scan_thread;
static volatile bool s_scan_running = false;

static void *advertising_thread(void *arg)
{
    (void)arg;
    struct hci_request rq;
    struct hci_request ble_rq;

    uint8_t status;
    uint8_t adv_handle = 0x00;
    uint8_t enable = 0x01;

    memset(&rq, 0, sizeof(rq));
    rq.ogf = OGF_LE_CTL;
    rq.ocf = OCF_LE_SET_ADVERTISE_ENABLE;
    rq.cparam = &enable;
    rq.clen = sizeof(enable);
    rq.rparam = &status;
    rq.rlen = sizeof(status);

    if (hci_send_req(s_dev_id, &rq, 1000) < 0) {
        LOG_ERROR(TAG, "Failed to enable advertising");
        return NULL;
    }

    struct hci_request adv_params_rq;
    struct hci_request adv_data_rq;

    memset(&adv_params_rq, 0, sizeof(adv_params_rq));
    adv_params_rq.ogf = OGF_LE_CTL;
    adv_params_rq.ocf = OCF_LE_SET_ADV_PARAMS;
    uint16_t adv_min = htobs(0x0800);
    uint16_t adv_max = htobs(0x0800);
    uint8_t adv_type = 0x00;
    uint8_t own_addr_type = 0x00;
    uint8_t peer_addr_type = 0x00;
    uint8_t adv_ch_map = 0x07;
    uint8_t adv_filter = 0x00;
    uint8_t adv_params[15];
    memcpy(adv_params, &adv_min, 2);
    memcpy(adv_params + 2, &adv_max, 2);
    adv_params[4] = adv_type;
    adv_params[5] = own_addr_type;
    adv_params[6] = peer_addr_type;
    memset(adv_params + 7, 0, 6);
    adv_params[13] = adv_ch_map;
    adv_params[14] = adv_filter;
    adv_params_rq.cparam = adv_params;
    adv_params_rq.clen = sizeof(adv_params);
    adv_params_rq.rparam = &status;
    adv_params_rq.rlen = sizeof(status);
    hci_send_req(s_dev_id, &adv_params_rq, 1000);

    while (s_scan_running) {
        usleep(100000);
    }

    enable = 0x00;
    memset(&rq, 0, sizeof(rq));
    rq.ogf = OGF_LE_CTL;
    rq.ocf = OCF_LE_SET_ADVERTISE_ENABLE;
    rq.cparam = &enable;
    rq.clen = sizeof(enable);
    rq.rparam = &status;
    rq.rlen = sizeof(status);
    hci_send_req(s_dev_id, &rq, 1000);

    return NULL;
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

    s_dev_id = hci_get_route(NULL);
    if (s_dev_id < 0) {
        LOG_ERROR(TAG, "No BLE adapter found");
        return RESULT_ERROR;
    }

    s_socket = hci_open_dev(s_dev_id);
    if (s_socket < 0) {
        LOG_ERROR(TAG, "Cannot open BLE socket: %s", strerror(errno));
        return RESULT_ERROR;
    }

    struct hci_request rq;
    uint8_t status;

    memset(&rq, 0, sizeof(rq));
    rq.ogf = OGF_LE_CTL;
    rq.ocf = OCF_LE_SET_EVENT_MASK;
    uint8_t event_mask[8] = {0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    rq.cparam = event_mask;
    rq.clen = sizeof(event_mask);
    rq.rparam = &status;
    rq.rlen = sizeof(status);
    hci_send_req(s_dev_id, &rq, 1000);

    memset(&rq, 0, sizeof(rq));
    rq.ogf = OGF_LE_CTL;
    rq.ocf = OCF_LE_SET_SCAN_PARAMETERS;
    uint8_t scan_type = 0x00;
    uint16_t scan_interval = htobs(0x0010);
    uint16_t scan_window = htobs(0x0010);
    uint8_t own_addr_type = 0x00;
    uint8_t filter_policy = 0x00;
    uint8_t params[7];
    params[0] = scan_type;
    memcpy(params + 1, &scan_interval, 2);
    memcpy(params + 3, &scan_window, 2);
    params[5] = own_addr_type;
    params[6] = filter_policy;
    rq.cparam = params;
    rq.clen = sizeof(params);
    rq.rparam = &status;
    rq.rlen = sizeof(status);
    hci_send_req(s_dev_id, &rq, 1000);

    LOG_INFO(TAG, "BLE initialized, name=%s, dev_id=%d", s_device_name, s_dev_id);
    return RESULT_OK;
}

result_t hal_ble_send(const uint8_t *data, size_t len)
{
    if (!s_connected || !data || len == 0) return RESULT_ERROR;

    struct hci_request rq;
    uint8_t status;

    memset(&rq, 0, sizeof(rq));
    rq.ogf = OGF_LE_CTL;
    rq.ocf = OCF_LE_SET_ADV_DATA;
    uint8_t adv_data[31];
    memset(adv_data, 0, sizeof(adv_data));
    uint8_t data_len = (len > 27) ? 27 : len;
    adv_data[0] = data_len + 1;
    adv_data[1] = 0xFF;
    memcpy(adv_data + 2, data, data_len);
    rq.cparam = adv_data;
    rq.clen = sizeof(adv_data);
    rq.rparam = &status;
    rq.rlen = sizeof(status);

    if (hci_send_req(s_dev_id, &rq, 1000) < 0) {
        LOG_ERROR(TAG, "Failed to send data");
        return RESULT_ERROR;
    }

    return RESULT_OK;
}

result_t hal_ble_start_advertising(void)
{
    s_scan_running = true;
    pthread_create(&s_scan_thread, NULL, advertising_thread, NULL);
    LOG_INFO(TAG, "Advertising started");
    return RESULT_OK;
}

result_t hal_ble_stop_advertising(void)
{
    s_scan_running = false;
    pthread_join(s_scan_thread, NULL);
    LOG_INFO(TAG, "Advertising stopped");
    return RESULT_OK;
}

bool hal_ble_is_connected(void)
{
    return s_connected;
}

void hal_ble_deinit(void)
{
    if (s_scan_running) {
        hal_ble_stop_advertising();
    }

    if (s_socket >= 0) {
        close(s_socket);
        s_socket = -1;
    }

    s_connected = false;
    LOG_INFO(TAG, "BLE deinitialized");
}

#endif
