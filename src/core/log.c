#include "core/log.h"
#include <stdio.h>
#include <stdarg.h>

static log_level_t g_log_level = LOG_LEVEL_DEBUG;

static const char *level_strings[] = {
    "D", "I", "W", "E", "F"
};

void log_set_level(log_level_t level)
{
    g_log_level = level;
}

void log_output(log_level_t level, const char *tag, const char *fmt, ...)
{
    if (level < g_log_level) return;

    printf("[%s/%s] ", level_strings[level], tag ? tag : "?");

    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);

    printf("\n");
    fflush(stdout);
}
