#include "alert/alert.h"
#include "core/log.h"
#include "hal/hal.h"
#include <string.h>

#define TAG "ALERT"

static event_bus_t *s_event_bus;
static alert_record_t s_history[ALERT_MAX_HISTORY];
static uint32_t s_history_head;
static uint32_t s_history_count;
static uint32_t s_next_alert_id;
static alert_handler_reg_t s_handlers[ALERT_MAX_HANDLERS];
static uint32_t s_handler_count;

result_t alert_init(event_bus_t *bus)
{
    if (!bus) return RESULT_INVALID_PARAM;
    s_event_bus = bus;
    s_history_head = 0;
    s_history_count = 0;
    s_next_alert_id = 1;
    s_handler_count = 0;
    memset(s_history, 0, sizeof(s_history));
    memset(s_handlers, 0, sizeof(s_handlers));
    LOG_INFO(TAG, "Alert system initialized");
    return RESULT_OK;
}

result_t alert_trigger(alert_type_t type, alert_level_t level, const char *message)
{
    uint32_t idx = (s_history_head + s_history_count) % ALERT_MAX_HISTORY;
    if (s_history_count >= ALERT_MAX_HISTORY) {
        s_history_head = (s_history_head + 1) % ALERT_MAX_HISTORY;
    } else {
        s_history_count++;
    }

    alert_record_t *record = &s_history[idx];
    record->id = s_next_alert_id++;
    record->type = type;
    record->level = level;
    record->state = ALERT_STATE_ACTIVE;
    record->timestamp = hal_get_tick_ms();
    if (message) {
        strncpy(record->message, message, sizeof(record->message) - 1);
        record->message[sizeof(record->message) - 1] = '\0';
    } else {
        record->message[0] = '\0';
    }

    for (uint32_t i = 0; i < s_handler_count; i++) {
        if (s_handlers[i].on_alert) {
            s_handlers[i].on_alert(record, s_handlers[i].user_data);
        }
    }

    event_t evt = {
        .type = EVT_ALERT_TRIGGERED,
        .timestamp = hal_get_tick_ms(),
        .source_id = record->id,
    };
    if (s_event_bus) event_bus_publish(s_event_bus, &evt);

    LOG_INFO(TAG, "Alert triggered: id=%u type=%d level=%d msg=%s",
             record->id, type, level, message ? message : "");
    return RESULT_OK;
}

result_t alert_clear(uint32_t alert_id)
{
    for (uint32_t i = 0; i < s_history_count; i++) {
        uint32_t idx = (s_history_head + i) % ALERT_MAX_HISTORY;
        if (s_history[idx].id == alert_id) {
            s_history[idx].state = ALERT_STATE_CLEARED;
            return RESULT_OK;
        }
    }
    return RESULT_NOT_FOUND;
}

result_t alert_acknowledge(uint32_t alert_id)
{
    for (uint32_t i = 0; i < s_history_count; i++) {
        uint32_t idx = (s_history_head + i) % ALERT_MAX_HISTORY;
        if (s_history[idx].id == alert_id) {
            s_history[idx].state = ALERT_STATE_ACKNOWLEDGED;
            return RESULT_OK;
        }
    }
    return RESULT_NOT_FOUND;
}

result_t alert_register_handler(const alert_handler_reg_t *reg)
{
    if (!reg || s_handler_count >= ALERT_MAX_HANDLERS) return RESULT_INVALID_PARAM;
    s_handlers[s_handler_count++] = *reg;
    return RESULT_OK;
}

result_t alert_get_history(alert_record_t *records, uint32_t max_count,
                           uint32_t *actual_count)
{
    if (!records || !actual_count) return RESULT_INVALID_PARAM;

    uint32_t count = (s_history_count < max_count) ? s_history_count : max_count;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t idx = (s_history_head + i) % ALERT_MAX_HISTORY;
        records[i] = s_history[idx];
    }
    *actual_count = count;
    return RESULT_OK;
}

result_t alert_get_active(alert_record_t *records, uint32_t max_count,
                          uint32_t *actual_count)
{
    if (!records || !actual_count) return RESULT_INVALID_PARAM;

    uint32_t found = 0;
    for (uint32_t i = 0; i < s_history_count && found < max_count; i++) {
        uint32_t idx = (s_history_head + i) % ALERT_MAX_HISTORY;
        if (s_history[idx].state == ALERT_STATE_ACTIVE) {
            records[found++] = s_history[idx];
        }
    }
    *actual_count = found;
    return RESULT_OK;
}

uint32_t alert_get_active_count(void)
{
    uint32_t count = 0;
    for (uint32_t i = 0; i < s_history_count; i++) {
        uint32_t idx = (s_history_head + i) % ALERT_MAX_HISTORY;
        if (s_history[idx].state == ALERT_STATE_ACTIVE) count++;
    }
    return count;
}

void alert_deinit(void)
{
    s_event_bus = NULL;
    s_history_head = 0;
    s_history_count = 0;
    s_handler_count = 0;
    memset(s_history, 0, sizeof(s_history));
    memset(s_handlers, 0, sizeof(s_handlers));
}
