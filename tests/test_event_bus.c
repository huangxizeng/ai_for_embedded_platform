#include "unity.h"
#include "core/event_bus.h"

static int g_handler_called = 0;
static event_type_t g_last_event_type = EVT_NONE;

static void test_handler(const event_t *event, void *user_data)
{
    (void)user_data;
    g_handler_called++;
    g_last_event_type = event->type;
}

void setUp(void) { g_handler_called = 0; g_last_event_type = EVT_NONE; }
void tearDown(void) {}

void test_event_bus_init(void)
{
    event_bus_t bus;
    TEST_ASSERT_EQUAL(RESULT_OK, event_bus_init(&bus));
    event_bus_deinit(&bus);
}

void test_event_bus_publish_subscribe(void)
{
    event_bus_t bus;
    event_bus_init(&bus);

    TEST_ASSERT_EQUAL(RESULT_OK,
        event_bus_subscribe(&bus, EVT_SYSTEM_STARTUP, test_handler, NULL));

    event_t evt = { .type = EVT_SYSTEM_STARTUP };
    TEST_ASSERT_EQUAL(RESULT_OK, event_bus_publish(&bus, &evt));
    TEST_ASSERT_EQUAL(RESULT_OK, event_bus_process(&bus));

    TEST_ASSERT_EQUAL(1, g_handler_called);
    TEST_ASSERT_EQUAL(EVT_SYSTEM_STARTUP, g_last_event_type);

    event_bus_deinit(&bus);
}

void test_event_bus_unsubscribe(void)
{
    event_bus_t bus;
    event_bus_init(&bus);

    event_bus_subscribe(&bus, EVT_SYSTEM_STARTUP, test_handler, NULL);
    event_bus_unsubscribe(&bus, test_handler);

    event_t evt = { .type = EVT_SYSTEM_STARTUP };
    event_bus_publish(&bus, &evt);
    event_bus_process(&bus);

    TEST_ASSERT_EQUAL(0, g_handler_called);

    event_bus_deinit(&bus);
}

void test_event_bus_queue_full(void)
{
    event_bus_t bus;
    event_bus_init(&bus);

    event_t evt = { .type = EVT_SYSTEM_TICK };
    for (int i = 0; i < EVENT_BUS_MAX_QUEUE; i++) {
        event_bus_publish(&bus, &evt);
    }
    TEST_ASSERT_EQUAL(RESULT_BUSY, event_bus_publish(&bus, &evt));

    event_bus_deinit(&bus);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_event_bus_init);
    RUN_TEST(test_event_bus_subscribe);
    RUN_TEST(test_event_bus_publish);
    RUN_TEST(test_event_bus_unsubscribe);
    RUN_TEST(test_event_bus_queue_full);
    return UNITY_END();
}
