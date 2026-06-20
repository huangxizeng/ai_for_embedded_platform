#include "core/mutex.h"

#ifdef PLATFORM_WINDOWS
#include <windows.h>

result_t mutex_init(mutex_t *mutex)
{
    if (!mutex) return RESULT_INVALID_PARAM;
    InitializeCriticalSection(mutex);
    return RESULT_OK;
}

result_t mutex_lock(mutex_t *mutex)
{
    if (!mutex) return RESULT_INVALID_PARAM;
    EnterCriticalSection(mutex);
    return RESULT_OK;
}

result_t mutex_unlock(mutex_t *mutex)
{
    if (!mutex) return RESULT_INVALID_PARAM;
    LeaveCriticalSection(mutex);
    return RESULT_OK;
}

void mutex_deinit(mutex_t *mutex)
{
    if (!mutex) return;
    DeleteCriticalSection(mutex);
}

#elif defined(PLATFORM_LINUX) || defined(PLATFORM_HARMONYOS)
#include <pthread.h>

result_t mutex_init(mutex_t *mutex)
{
    if (!mutex) return RESULT_INVALID_PARAM;
    return pthread_mutex_init(mutex, NULL) == 0 ? RESULT_OK : RESULT_ERROR;
}

result_t mutex_lock(mutex_t *mutex)
{
    if (!mutex) return RESULT_INVALID_PARAM;
    return pthread_mutex_lock(mutex) == 0 ? RESULT_OK : RESULT_ERROR;
}

result_t mutex_unlock(mutex_t *mutex)
{
    if (!mutex) return RESULT_INVALID_PARAM;
    return pthread_mutex_unlock(mutex) == 0 ? RESULT_OK : RESULT_ERROR;
}

void mutex_deinit(mutex_t *mutex)
{
    if (!mutex) return;
    pthread_mutex_destroy(mutex);
}

#else

result_t mutex_init(mutex_t *mutex)
{
    (void)mutex;
    return RESULT_OK;
}

result_t mutex_lock(mutex_t *mutex)
{
    (void)mutex;
    return RESULT_OK;
}

result_t mutex_unlock(mutex_t *mutex)
{
    (void)mutex;
    return RESULT_OK;
}

void mutex_deinit(mutex_t *mutex)
{
    (void)mutex;
}

#endif
