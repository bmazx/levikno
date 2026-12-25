#include "levikno_internal.h"

#if defined(LVN_PLATFORM_UNIX)

#include <pthread.h>
#include <dlfcn.h>

void lvn_threadCreate(LvnThread* thread, LvnThreadFn fn, void* arg)
{
    LVN_ASSERT(thread && fn, "thread and fn cannot be null");
    LVN_ASSERT(thread->handle == NULL, "thread->handle must be null");
    pthread_t* handle = (pthread_t*) lvn_calloc(sizeof(pthread_t));
    if (!handle) { return; }
    if (pthread_create(handle, NULL, fn, arg) != 0)
    {
        lvn_free(handle);
        return;
    }
    thread->handle = handle;
}

void lvn_threadJoin(LvnThread* thread, void** retval)
{
    LVN_ASSERT(thread, "thread cannot be null");
    LVN_ASSERT(thread->handle, "thread->handle cannot be null");
    pthread_join(*(pthread_t*)thread->handle, retval);
    lvn_free(thread->handle);
    thread->handle = NULL;
}

LvnResult lvn_threadDetach(LvnThread* thread)
{
    LVN_ASSERT(thread, "thread cannot be null");
    LVN_ASSERT(thread->handle, "thread->handle cannot be null");
    int result = pthread_detach(*(pthread_t*)thread->handle);
    lvn_free(thread->handle);
    thread->handle = NULL;
    return result ? Lvn_Result_Failure : Lvn_Result_Success;
}

void lvn_mutexCreate(LvnMutex* mutex)
{
    LVN_ASSERT(mutex, "mutex cannot be null");
    LVN_ASSERT(mutex->handle == NULL, "mutex->handle must be null");
    pthread_mutex_t* handle = (pthread_mutex_t*) lvn_calloc(sizeof(pthread_mutex_t));
    if (!handle) { return; }
    if (pthread_mutex_init(handle, NULL) != 0)
    {
        lvn_free(handle);
        return;
    }
    mutex->handle = handle;
}

void lvn_mutexDestroy(LvnMutex* mutex)
{
    LVN_ASSERT(mutex, "mutex cannot be null");
    LVN_ASSERT(mutex->handle, "mutex handle cannot be null");
    if (pthread_mutex_destroy((pthread_mutex_t*)mutex->handle) != 0) { return; }
    lvn_free(mutex->handle);
    mutex->handle = NULL;
}

LvnResult lvn_mutexLock(LvnMutex* mutex)
{
    LVN_ASSERT(mutex, "mutex cannot be null");
    LVN_ASSERT(mutex->handle, "mutex handle cannot be null");
    return (pthread_mutex_lock((pthread_mutex_t*)mutex->handle) != 0) ? Lvn_Result_Failure : Lvn_Result_Success;
}

LvnResult lvn_mutexUnlock(LvnMutex* mutex)
{
    LVN_ASSERT(mutex, "mutex cannot be null");
    LVN_ASSERT(mutex->handle, "mutex handle cannot be null");
    return (pthread_mutex_unlock((pthread_mutex_t*)mutex->handle) != 0) ? Lvn_Result_Failure : Lvn_Result_Success;
}

LvnResult lvn_mutexTryLock(LvnMutex* mutex)
{
    LVN_ASSERT(mutex, "mutex cannot be null");
    LVN_ASSERT(mutex->handle, "mutex handle cannot be null");
    return (pthread_mutex_unlock((pthread_mutex_t*)mutex->handle) != 0) ? Lvn_Result_Failure : Lvn_Result_Success;
}

void* lvn_platformLoadModule(const char* path)
{
    return dlopen(path, RTLD_LAZY | RTLD_LOCAL);
}

void lvn_platformFreeModule(void* handle)
{
    dlclose(handle);
}

LvnProc lvn_platformGetModuleSymbol(void* handle, const char* name)
{
    LvnProc proc = NULL;
    *(void**) &proc = dlsym(handle, name); // cast to (void**) to avoid ISO C warning in gcc
    return proc;
}

#elif defined(LVN_PLATFORM_WINDOWS)

#include <windows.h>

void* lvn_platformLoadModule(const char* path)
{
    return LoadLibraryA(path);
}

void lvn_platformFreeModule(void* handle)
{
    FreeLibrary((HMODULE) handle);
}

LvnProc lvn_platformGetModuleSymbol(void* handle, const char* name)
{
    return (LvnProc) GetProcAddress((HMODULE) handle, name);
}

#endif
