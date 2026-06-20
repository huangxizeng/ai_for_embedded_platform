#ifndef LOG_H
#define LOG_H

#include "core/types.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    LOG_LEVEL_NONE = 0,
    LOG_LEVEL_FATAL,
    LOG_LEVEL_ERROR,
    LOG_LEVEL_WARN,
    LOG_LEVEL_INFO,
    LOG_LEVEL_DEBUG,
    LOG_LEVEL_MAX,
} log_level_t;

typedef enum {
    LOG_TARGET_CONSOLE = (1 << 0),
    LOG_TARGET_FILE    = (1 << 1),
    LOG_TARGET_UART    = (1 << 2),
    LOG_TARGET_ALL     = 0xFF,
} log_target_t;

typedef struct {
    log_level_t  level;
    uint8_t      targets;
    char         file_path[128];
    uint32_t     file_max_size;
    uint8_t      uart_port;
    uint32_t     uart_baudrate;
    bool         show_timestamp;
    bool         show_module;
} log_config_t;

result_t log_init(const log_config_t *config);
result_t log_set_level(log_level_t level);
result_t log_set_targets(uint8_t targets);
result_t log_set_file(const char *path, uint32_t max_size);
result_t log_set_uart(uint8_t port, uint32_t baudrate);
result_t log_get_config(log_config_t *config);
void     log_output(log_level_t level, const char *tag, const char *fmt, ...);
void     log_flush(void);
void     log_deinit(void);

#define LOG_FATAL(tag, fmt, ...) log_output(LOG_LEVEL_FATAL, tag, fmt, ##__VA_ARGS__)
#define LOG_ERROR(tag, fmt, ...) log_output(LOG_LEVEL_ERROR, tag, fmt, ##__VA_ARGS__)
#define LOG_WARN(tag, fmt, ...)  log_output(LOG_LEVEL_WARN,  tag, fmt, ##__VA_ARGS__)
#define LOG_INFO(tag, fmt, ...)  log_output(LOG_LEVEL_INFO,  tag, fmt, ##__VA_ARGS__)
#define LOG_DEBUG(tag, fmt, ...) log_output(LOG_LEVEL_DEBUG, tag, fmt, ##__VA_ARGS__)

#endif
