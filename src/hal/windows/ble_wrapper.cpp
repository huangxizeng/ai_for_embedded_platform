#include "ble_wrapper.h"
#include <Windows.h>
#include <functional>
#include <string>
#include <vector>
#include <mutex>

#ifdef _WIN64
typedef unsigned long long ULONG_PTR;
#else
typedef unsigned long ULONG_PTR;
#endif

#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Devices.Bluetooth.h>
#include <winrt/Windows.Devices.Bluetooth.GenericAttributeProfile.h>
#include <winrt/Windows.Devices.Bluetooth.Advertisement.h>
#include <winrt/Windows.Storage.Streams.h>

using namespace winrt;
using namespace Windows::Foundation;
using namespace Windows::Devices::Bluetooth;
using namespace Windows::Devices::Bluetooth::GenericAttributeProfile;
using namespace Windows::Devices::Bluetooth::Advertisement;
using namespace Windows::Storage::Streams;

static bool s_initialized = false;
static bool s_connected = false;
static std::mutex s_mutex;

static ble_rx_cb_wrapper s_rx_callback = nullptr;
static ble_conn_cb_wrapper s_conn_callback = nullptr;
static void *s_user_data = nullptr;

static GattServiceProvider sServiceProvider{nullptr};
static GattLocalCharacteristic sTxCharacteristic{nullptr};
static GattLocalCharacteristic sRxCharacteristic{nullptr};
static BluetoothLEAdvertisementPublisher sPublisher{nullptr};

static GUID UUID_SERVICE = {0x00001800, 0x0000, 0x1000, {0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB}};
static GUID UUID_TX_CHAR = {0x00002A00, 0x0000, 0x1000, {0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB}};
static GUID UUID_RX_CHAR = {0x00002A01, 0x0000, 0x1000, {0x80, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB}};

static winrt::fire_and_forget OnCharacteristicRead(
    GattServiceProvider const& serviceProvider,
    GattLocalCharacteristicReadEventArgs const& args)
{
    co_return;
}

static winrt::fire_and_forget OnCharacteristicWritten(
    GattServiceProvider const& serviceProvider,
    GattLocalCharacteristicWrittenEventArgs const& args)
{
    auto reader = DataReader::FromBuffer(args.Value());
    std::vector<uint8_t> data(reader.UnconsumedBufferLength());
    reader.ReadBytes(data);

    if (s_rx_callback) {
        s_rx_callback(data.data(), data.size(), s_user_data);
    }
}

static winrt::fire_and_forget OnAdvertisementStatusChanged(
    BluetoothLEAdvertisementPublisher const& publisher,
    BluetoothLEAdvertisementPublisherStatusChangedEventArgs const& args)
{
    auto status = args.Status();
    if (status == BluetoothLEAdvertisementPublisherStatus::Started) {
        OutputDebugStringA("BLE: Advertising started\n");
    } else if (status == BluetoothLEAdvertisementPublisherStatus::Stopped) {
        OutputDebugStringA("BLE: Advertising stopped\n");
    }
}

extern "C" {

int ble_init_wrapper(const ble_config_wrapper_t *config)
{
    if (!config || s_initialized) return -1;

    try {
        winrt::init_apartment();

        s_rx_callback = config->rx_callback;
        s_conn_callback = config->conn_callback;
        s_user_data = config->user_data;

        GattServiceProviderResult serviceResult = GattServiceProvider::CreateAsync(UUID_SERVICE).get();
        if (serviceResult.Error() != BluetoothError::Success) {
            OutputDebugStringA("BLE: Failed to create GATT service\n");
            return -1;
        }
        sServiceProvider = serviceResult.ServiceProvider();

        GattLocalCharacteristicParameters txParams;
        txParams.CharacteristicProperties(
            GattCharacteristicProperties::Read |
            GattCharacteristicProperties::Notify);
        txParams.WriteProtectionLevel(GattProtectionLevel::Plain);

        auto txResult = sServiceProvider.Service().CreateCharacteristicAsync(UUID_TX_CHAR, txParams).get();
        if (txResult.Error() != BluetoothError::Success) {
            OutputDebugStringA("BLE: Failed to create TX characteristic\n");
            return -1;
        }
        sTxCharacteristic = txResult.Characteristic();
        sTxCharacteristic.ReadRequested(OnCharacteristicRead);

        GattLocalCharacteristicParameters rxParams;
        rxParams.CharacteristicProperties(
            GattCharacteristicProperties::Write |
            GattCharacteristicProperties::WriteWithoutResponse);
        rxParams.WriteProtectionLevel(GattProtectionLevel::Plain);

        auto rxResult = sServiceProvider.Service().CreateCharacteristicAsync(UUID_RX_CHAR, rxParams).get();
        if (rxResult.Error() != BluetoothError::Success) {
            OutputDebugStringA("BLE: Failed to create RX characteristic\n");
            return -1;
        }
        sRxCharacteristic = rxResult.Characteristic();
        sRxCharacteristic.Written(OnCharacteristicWritten);

        sPublisher = BluetoothLEAdvertisementPublisher();

        auto advertisement = sPublisher.Advertisement();
        advertisement.LocalName(config->device_name ? config->device_name : "EmbeddedDev");

        auto serviceUuids = advertisement.ServiceUuids();
        serviceUuids.Append(winrt::guid(UUID_SERVICE));

        sPublisher.StatusChanged(OnAdvertisementStatusChanged);

        s_initialized = true;
        OutputDebugStringA("BLE: Initialized successfully\n");
        return 0;
    }
    catch (winrt::hresult_error const& ex) {
        OutputDebugStringA(("BLE: Init failed: " + winrt::to_string(ex.message()) + "\n").c_str());
        return -1;
    }
}

int ble_send_wrapper(const uint8_t *data, size_t len)
{
    if (!s_initialized || !s_connected || !data || len == 0) return -1;

    try {
        auto writer = DataWriter();
        writer.WriteBytes(winrt::array_view<const uint8_t>(data, len));
        auto buffer = writer.DetachBuffer();

        sTxCharacteristic.NotifyValueAsync(buffer).get();
        return 0;
    }
    catch (winrt::hresult_error const&) {
        return -1;
    }
}

int ble_start_advertising_wrapper(void)
{
    if (!s_initialized) return -1;

    try {
        sServiceProvider.StartAdvertising();
        sPublisher.Start();
        OutputDebugStringA("BLE: Advertising started\n");
        return 0;
    }
    catch (winrt::hresult_error const& ex) {
        OutputDebugStringA(("BLE: Start advertising failed: " + winrt::to_string(ex.message()) + "\n").c_str());
        return -1;
    }
}

int ble_stop_advertising_wrapper(void)
{
    if (!s_initialized) return -1;

    try {
        sPublisher.Stop();
        sServiceProvider.StopAdvertising();
        OutputDebugStringA("BLE: Advertising stopped\n");
        return 0;
    }
    catch (winrt::hresult_error const&) {
        return -1;
    }
}

bool ble_is_connected_wrapper(void)
{
    return s_connected;
}

void ble_deinit_wrapper(void)
{
    if (!s_initialized) return;

    try {
        sPublisher.Stop();
        sServiceProvider.StopAdvertising();
    }
    catch (...) {}

    sTxCharacteristic = nullptr;
    sRxCharacteristic = nullptr;
    sServiceProvider = nullptr;
    sPublisher = nullptr;

    s_initialized = false;
    s_connected = false;
    s_rx_callback = nullptr;
    s_conn_callback = nullptr;
    s_user_data = nullptr;

    OutputDebugStringA("BLE: Deinitialized\n");
}

} // extern "C"
