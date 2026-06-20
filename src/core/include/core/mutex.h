#ifndef MUTEX_H
#define MUTEX_H

#include "core/types.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef PLATFORM_WINDOWS
#include <windows.h>
typedef CRITICAL_SECTION mutex_t;
#else
#include <pthread.h>
typedef pthread_mutex_t mutex_t;
#endif

result_t mutex_init(mutex_t *mutex);
result_t mutex_lock(mutex_t *mutex);
result_t mutex_unlock(mutex_t *mutex);
void     mutex_deinit(mutex_t *mutex);

#endif
