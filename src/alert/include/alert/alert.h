#ifndef ALERT_H
#define ALERT_H

#include "core/types.h"
#include "alert_types.h"
#include "core/event_bus.h"

#define ALERT_MAX_HISTORY  64
#define ALERT_MAX_HANDLERS 8

typedef void (*alert_handler_fn)(const alert_record_t *record, void *user_data);

typedef struct {
    alert_handler_fn on_alert;
    void            *user_data;
} alert_handler_reg_t;

result_t alert_init(event_bus_t *bus);
result_t alert_trigger(alert_type_t type, alert_level_t level, const char *message);
result_t alert_clear(uint32_t alert_id);
result_t alert_acknowledge(uint32_t alert_id);
result_t alert_register_handler(const alert_handler_reg_t *reg);
result_t alert_get_history(alert_record_t *records, uint32_t max_count,
                           uint32_t *actual_count);
result_t alert_get_active(alert_record_t *records, uint32_t max_count,
                          uint32_t *actual_count);
uint32_t alert_get_active_count(void);
void     alert_deinit(void);

#endif
