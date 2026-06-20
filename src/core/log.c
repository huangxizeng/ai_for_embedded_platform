#include "core/log.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

#ifdef PLATFORM_WINDOWS
#include <windows.h>
#include <io.h>
#define fileno _fileno
#define isatty _isatty
#else
#include <unistd.h>
#include <sys/stat.h>
#endif

#define LOG_BUF_SIZE 512

static log_config_t s_config = {
    .level = LOG_LEVEL_DEBUG,
    .targets = LOG_TARGET_CONSOLE,
    .file_path = "embedded.log",
    .file_max_size = 5 * 1024 * 1024,
    .uart_port = 0,
    .uart_baudrate = 115200,
    .show_timestamp = true,
    .show_module = true,
};

static FILE *s_log_file = NULL;
static uint32_t s_file_size = 0;
static bool s_file_deleted = false;

static const char *s_level_names[] = {
    "NONE", "FATAL", "ERROR", "WARN", "INFO", "DEBUG"
};

static const char *s_level_colors[] = {
    "", "\033[1;31m", "\033[0;31m", "\033[0;33m", "\033[0;32m", "\033[0;36m"
};

static void open_log_file(void)
{
    if (s_log_file) {
        fclose(s_log_file);
        s_log_file = NULL;
    }
    s_log_file = fopen(s_config.file_path, "a");
    if (s_log_file) {
        fseek(s_log_file, 0, SEEK_END);
        s_file_size = (uint32_t)ftell(s_log_file);
        s_file_deleted = false;
    } else {
        s_file_deleted = true;
    }
}

static void rotate_log_file(void)
{
    if (!s_log_file) return;
    fclose(s_log_file);
    s_log_file = NULL;

    char old_path[160];
    snprintf(old_path, sizeof(old_path), "%s.1", s_config.file_path);
    remove(old_path);
    rename(s_config.file_path, old_path);

    s_file_size = 0;
    open_log_file();
}

static void write_to_file(const char *msg, size_t len)
{
    if (!(s_config.targets & LOG_TARGET_FILE)) return;

    if (s_file_deleted) {
        open_log_file();
        if (!s_log_file) return;
    }

    if (s_log_file) {
        if (s_file_size + len > s_config.file_max_size) {
            rotate_log_file();
        }
        if (s_log_file) {
            fwrite(msg, 1, len, s_log_file);
            fflush(s_log_file);
            s_file_size += (uint32_t)len;
        }
    }
}

static void write_to_console(const char *msg, size_t len, log_level_t level)
{
    if (!(s_config.targets & LOG_TARGET_CONSOLE)) return;
    (void)len;

    if (isatty(fileno(stdout))) {
        printf("%s%s\033[0m\n", s_level_colors[level], msg);
    } else {
        printf("%s\n", msg);
    }
    fflush(stdout);
}

static void write_to_uart(const char *msg, size_t len)
{
    if (!(s_config.targets & LOG_TARGET_UART)) return;
    (void)msg;
    (void)len;
}

result_t log_init(const log_config_t *config)
{
    if (config) {
        memcpy(&s_config, config, sizeof(log_config_t));
    }

    if (s_config.targets & LOG_TARGET_FILE) {
        open_log_file();
    }

    return RESULT_OK;
}

result_t log_set_level(log_level_t level)
{
    if (level >= LOG_LEVEL_MAX) return RESULT_INVALID_PARAM;
    s_config.level = level;
    return RESULT_OK;
}

result_t log_set_targets(uint8_t targets)
{
    s_config.targets = targets;
    if ((targets & LOG_TARGET_FILE) && !s_log_file) {
        open_log_file();
    }
    return RESULT_OK;
}

result_t log_set_file(const char *path, uint32_t max_size)
{
    if (!path) return RESULT_INVALID_PARAM;
    strncpy(s_config.file_path, path, sizeof(s_config.file_path) - 1);
    s_config.file_max_size = max_size;
    s_file_size = 0;
    open_log_file();
    return RESULT_OK;
}

result_t log_set_uart(uint8_t port, uint32_t baudrate)
{
    s_config.uart_port = port;
    s_config.uart_baudrate = baudrate;
    return RESULT_OK;
}

result_t log_get_config(log_config_t *config)
{
    if (!config) return RESULT_INVALID_PARAM;
    memcpy(config, &s_config, sizeof(log_config_t));
    return RESULT_OK;
}

void log_output(log_level_t level, const char *tag, const char *fmt, ...)
{
    if (level > s_config.level || level == LOG_LEVEL_NONE) return;

    char msg[LOG_BUF_SIZE];
    int offset = 0;

    if (s_config.show_timestamp) {
        time_t now = time(NULL);
        struct tm *t = localtime(&now);
        offset += snprintf(msg + offset, LOG_BUF_SIZE - offset,
                          "[%02d:%02d:%02d] ", t->tm_hour, t->tm_min, t->tm_sec);
    }

    offset += snprintf(msg + offset, LOG_BUF_SIZE - offset,
                      "[%s] ", s_level_names[level]);

    if (s_config.show_module && tag) {
        offset += snprintf(msg + offset, LOG_BUF_SIZE - offset,
                          "[%s] ", tag);
    }

    va_list args;
    va_start(args, fmt);
    offset += vsnprintf(msg + offset, LOG_BUF_SIZE - offset, fmt, args);
    va_end(args);

    size_t len = (size_t)offset;

    write_to_console(msg, len, level);
    write_to_file(msg, len);
    write_to_uart(msg, len);
}

void log_flush(void)
{
    if (s_log_file) {
        fflush(s_log_file);
    }
    fflush(stdout);
}

void log_deinit(void)
{
    if (s_log_file) {
        fclose(s_log_file);
        s_log_file = NULL;
    }
}
