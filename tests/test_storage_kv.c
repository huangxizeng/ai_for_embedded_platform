#include "unity.h"
#include "storage/storage_kv.h"
#include "storage/backends/storage_flash.h"

static storage_handle_t s_backend;

void setUp(void)
{
    storage_flash_create(&s_backend);
    storage_kv_init(&s_backend);
}

void tearDown(void)
{
}

void test_kv_set_get_u32(void)
{
    TEST_ASSERT_EQUAL(RESULT_OK, storage_kv_set_u32("test_key", 42));
    uint32_t value = 0;
    TEST_ASSERT_EQUAL(RESULT_OK, storage_kv_get_u32("test_key", &value));
    TEST_ASSERT_EQUAL_UINT32(42, value);
}

void test_kv_set_get_blob(void)
{
    uint8_t data[] = { 0x01, 0x02, 0x03, 0x04 };
    TEST_ASSERT_EQUAL(RESULT_OK, storage_kv_set_blob("blob_key", data, sizeof(data)));

    uint8_t buf[16] = {0};
    size_t actual = 0;
    TEST_ASSERT_EQUAL(RESULT_OK, storage_kv_get_blob("blob_key", buf, sizeof(buf), &actual));
    TEST_ASSERT_EQUAL_UINT32(4, actual);
    TEST_ASSERT_EQUAL_UINT8(0x01, buf[0]);
    TEST_ASSERT_EQUAL_UINT8(0x04, buf[3]);
}

void test_kv_delete(void)
{
    storage_kv_set_u32("del_key", 100);
    TEST_ASSERT_EQUAL(RESULT_OK, storage_kv_delete("del_key"));


int main(void)
{
    UNITY_BEGIN();
    return UNITY_END();
}

