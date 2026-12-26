#ifndef HG_LVN_INTERNAL_H
#define HG_LVN_INTERNAL_H

#include "levikno.h"


#define LVN_RESIZE_MULTIPLIER (2)

#define LVN_HASHMAP_INITIAL_CAPACITY (16)
#define LVN_HASHMAP_LOAD_FACTOR (0.5)
#define LVN_HASHMAP_TOMBSTONE_LOAD_FACTOR (0.75)
#define LVN_HASHMAP_INSERT_FAILURE (0)
#define LVN_HASHMAP_INSERT_SUCCESS (1)
#define LVN_HASHMAP_INSERT_UPDATED (2)

typedef enum LvnHashMapState
{
    Lvn_HashMapState_Empty = 0,
    Lvn_HashMapState_Alive,
    Lvn_HashMapState_Tombstone,
} LvnHashMapState;

typedef struct LvnArrayList
{
    uint8_t*    pData;
    size_t      capacity;
    size_t      size;
    size_t      stride;
} LvnArrayList;

typedef struct LvnHashMapSlot
{
    uint64_t           key;
    LvnHashMapState    state;
} LvnHashMapSlot;

typedef struct LvnHashMap
{
    LvnHashMapSlot*    pSlots;
    uint8_t*           pData;
    uint64_t           size;
    uint64_t           capacity;
    uint64_t           stride;
    uint64_t           tombstoneCount;
} LvnHashMap;

typedef struct LvnThread
{
    void* handle;
} LvnThread;

typedef struct LvnMutex
{
    void* handle;
} LvnMutex;

struct LvnLogger
{
    const LvnContext*    ctx;                 /* pointer to context */
    char*                loggerName;          /* the name of the logger */
    char*                logPatternFormat;    /* string representation of log pattern format */
    LvnLogLevel          logLevel;            /* log level enum */
    LvnLogPattern*       pLogPatterns;        /* array containing the log patterns */
    uint32_t             logPatternCount;     /* size of log patterns array */
    LvnSink*             pSinks;              /* array containing the sinks */
    uint32_t             sinkCount;           /* size of the sink array */
    bool                 logging;             /* whether the logger should log to the sinks or not */
};

struct LvnContext
{
    char*             appName;
    LvnLogger         coreLogger;             /* the core logger for the context */
    LvnLogPattern*    pUserLogPatterns;       /* array of log patterns for the core logger */
    uint32_t          userLogPatternCount;    /* number of log patterns in the array */
    bool              enableLogging;          /* enable/disable logging for all loggers created from the context */
};

typedef void* (*LvnProc)(void);
typedef void* (*LvnThreadFn)(void* arg);


void*                    lvn_calloc(size_t size);
void                     lvn_free(void* ptr);
void*                    lvn_realloc(void* ptr, size_t size);

char*                    lvn_strdup(const char* str);

LvnArrayList             lvn_arrayListCreate(size_t size, size_t stride);
void                     lvn_arrayListDestroy(LvnArrayList* al);
void                     lvn_arrayListReserve(LvnArrayList* al, size_t size);
void                     lvn_arrayListAppend(LvnArrayList* al, void* elem);
void*                    lvn_arrayListAt(LvnArrayList* al, size_t index);

uint64_t                 lvn_hash(uint64_t k);
bool                     lvn_hashMapCreate(LvnHashMap* hm, uint64_t stride);
void                     lvn_hashMapDestroy(LvnHashMap* hm);
void                     lvn_hashMapResize(LvnHashMap* hm, uint64_t size);
int                      lvn_hashMapInsert(LvnHashMap* hm, uint64_t key, void* elem);
bool                     lvn_hashMapGet(const LvnHashMap* hm, uint64_t key, void* ret);
bool                     lvn_hashMapRemove(LvnHashMap* hm, uint64_t key);

LvnWindowPlatformSupport lvn_getWindowPlatform(void);

void                     lvn_threadCreate(LvnThread* thread, LvnThreadFn fn, void* arg);
void                     lvn_threadJoin(LvnThread* thread, void** retval);
LvnResult                lvn_threadDetach(LvnThread* thread);

void                     lvn_mutexCreate(LvnMutex* mutex);
void                     lvn_mutexDestroy(LvnMutex* mutex);
LvnResult                lvn_mutexLock(LvnMutex* mutex);
LvnResult                lvn_mutexUnlock(LvnMutex* mutex);
LvnResult                lvn_mutexTryLock(LvnMutex* mutex);

void*                    lvn_platformLoadModule(const char* path);
void                     lvn_platformFreeModule(void* handle);
LvnProc                  lvn_platformGetModuleSymbol(void* handle, const char* name);

#endif // !HG_LVN_INTERNAL_H
