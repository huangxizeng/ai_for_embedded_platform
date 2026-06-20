#include "unity.h"
#include "protocol/protocol.h"
#include "protocol/protocols/modbus_rtu/modbus_rtu.h"
#include "protocol/protocols/modbus_tcp/modbus_tcp.h"
#include "protocol/protocols/custom_binary/custom_binary.h"
#include "core/event_bus.h"

static event_bus_t g_bus;

void setUp(void)
{
    event_bus_init(&g_bus);
    protocol_init(&g_bus);
    protocol_register(&modbus_rtu_def);
    protocol_register(&modbus_tcp_def);
    protocol_register(&custom_binary_def);
}

void tearDown(void)
{
    protocol_deinit();
    event_bus_deinit(&g_bus);
}

void test_protocol_find(void)
{
    const protocol_def_t *def = protocol_find(0x0100);
    TEST_ASSERT_NOT_NULL(def);
    TEST_ASSERT_EQUAL_STRING("MODBUS_RTU", def->name);
}

void test_custom_binary_encode_decode(void)
{
    protocol_frame_t frame;
    memset(&frame, 0, sizeof(frame));
    frame.header.function_code = 0x01;
    frame.payload_len = 2;
    frame.payload[0] = 0x10;
    frame.payload[1] = 0x20;

    uint8_t buf[64];
    size_t out_len = 0;
    TEST_ASSERT_EQUAL(RESULT_OK,
        custom_binary_codec.encode(&frame, buf, sizeof(buf), &out_len));
    TEST_ASSERT_EQUAL(7, out_len);
    TEST_ASSERT_EQUAL_UINT8(0xAA, buf[0]);

    protocol_frame_t decoded;
    memset(&decoded, 0, sizeof(decoded));
    TEST_ASSERT_EQUAL(RESULT_OK,
        custom_binary_codec.decode(buf, out_len, &decoded));
    TEST_ASSERT_EQUAL_UINT8(0x01, decoded.header.function_code);
    TEST_ASSERT_EQUAL(2, decoded.payload_len);
    TEST_ASSERT_EQUAL_UINT8(0x10, decoded.payload[0]);
    TEST_ASSERT_EQUAL_UINT8(0x20, decoded.payload[1]);
}

void test_modbus_rtu_process(void)
{
    uint8_t frame[] = { 0x01, 0x03, 0x00, 0x00, 0x00, 0x01 };
    uint16_t crc = 0xFFFF;
    for (int i = 0; i < 6; i++) {
        crc ^= frame[i];
        for (int j = 0; j < 8; j++) {
            crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : (crc >> 1);
        }
    }
    frame[6] = (uint8_t)(crc & 0xFF);
    frame[7] = (uint8_t)(crc >> 8);

    protocol_frame_t response;
    TEST_ASSERT_EQUAL(RESULT_OK,
        protocol_process_frame(0x0100, frame, 8, &response));
    TEST_ASSERT_EQUAL_UINT8(0x03, response.header.function_code);


int main(void)
{
    UNITY_BEGIN();
    return UNITY_END();
}

