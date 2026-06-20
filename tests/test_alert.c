#include "unity.h"
#include "alert/alert.h"
#include "core/event_bus.h"

static event_bus_t g_bus;

void setUp(void)
{
    event_bus_init(&g_bus);
    alert_init(&g_bus);
}

void tearDown(void)
{
    alert_deinit();
    event_bus_deinit(&g_bus);
}

void test_alert_trigger(void)
{
    TEST_ASSERT_EQUAL(RESULT_OK,
        alert_trigger(ALERT_TYPE_TEMPERATURE_HIGH, ALERT_LEVEL_WARNING, "Too hot"));

    alert_record_t records[10];
    uint32_t count = 0;
    TEST_ASSERT_EQUAL(RESULT_OK, alert_get_history(records, 10, &count));
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(ALERT_TYPE_TEMPERATURE_HIGH, records[0].type);
    TEST_ASSERT_EQUAL(ALERT_LEVEL_WARNING, records[0].level);
    TEST_ASSERT_EQUAL(ALERT_STATE_ACTIVE, records[0].state);
}

void test_alert_clear(void)
{
    alert_trigger(ALERT_TYPE_COMM_LOST, ALERT_LEVEL_CRITICAL, "Comm lost");
    alert_record_t records[10];
    uint32_t count = 0;
    alert_get_history(records, 10, &count);
    uint32_t id = records[0].id;

    TEST_ASSERT_EQUAL(RESULT_OK, alert_clear(id));

    alert_get_active(records, 10, &count);
    TEST_ASSERT_EQUAL(0, count);
}

void test_alert_acknowledge(void)
{
    alert_trigger(ALERT_TYPE_DEVICE_FAULT, ALERT_LEVEL_EMERGENCY, "Fault");
    alert_record_t records[10];
    uint32_t count = 0;
    alert_get_history(records, 10, &count);
    uint32_t id = records[0].id;

    TEST_ASSERT_EQUAL(RESULT_OK, alert_acknowledge(id));

    alert_get_history(records, 10, &count);
    TEST_ASSERT_EQUAL(ALERT_STATE_ACKNOWLEDGED, records[0].state);


int main(void)
{
    UNITY_BEGIN();
    return UNITY_END();
}

