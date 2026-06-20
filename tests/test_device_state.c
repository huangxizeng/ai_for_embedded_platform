#include "unity.h"
#include "device/device.h"
#include "core/event_bus.h"

static event_bus_t g_bus;

void setUp(void)
{
    event_bus_init(&g_bus);
    device_init(&g_bus);
}

void tearDown(void)
{
    device_deinit();
    event_bus_deinit(&g_bus);
}

void test_device_register(void)
{
    TEST_ASSERT_EQUAL(RESULT_OK,
        device_register(1, "Sensor1", NULL, NULL));

    device_state_t state;
    TEST_ASSERT_EQUAL(RESULT_OK, device_get_state(1, &state));
    TEST_ASSERT_EQUAL(DEV_STATE_OFFLINE, state);
}

void test_device_state_transition(void)
{
    device_register(1, "Sensor1", NULL, NULL);

    TEST_ASSERT_EQUAL(RESULT_OK, device_set_state(1, DEV_STATE_IDLE));
    device_state_t state;
    device_get_state(1, &state);
    TEST_ASSERT_EQUAL(DEV_STATE_IDLE, state);

    TEST_ASSERT_EQUAL(RESULT_OK, device_set_state(1, DEV_STATE_RUNNING));
    device_get_state(1, &state);
    TEST_ASSERT_EQUAL(DEV_STATE_RUNNING, state);
}

void test_device_invalid_transition(void)
{
    device_register(1, "Sensor1", NULL, NULL);

    TEST_ASSERT_EQUAL(RESULT_ERROR, device_set_state(1, DEV_STATE_RUNNING));
}

void test_device_get_all(void)
{
    device_register(1, "Dev1", NULL, NULL);
    device_register(2, "Dev2", NULL, NULL);

    device_record_t records[10];
    uint32_t count = 0;
    TEST_ASSERT_EQUAL(RESULT_OK, device_get_all(records, 10, &count));
    TEST_ASSERT_EQUAL(2, count);


int main(void)
{
    UNITY_BEGIN();
    return UNITY_END();
}

