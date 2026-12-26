#include "levikno_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdarg.h>

#define STBI_MALLOC(sz)           lvn_calloc(sz)
#define STBI_REALLOC(p,newsz)     lvn_realloc((p),(newsz))
#define STBI_FREE(p)              lvn_free(p)

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"


// custom memory allocators
#define LVN_CMA_MALLOC(sz)    lvn_calloc(sz)
#define LVN_CMA_FREE(ptr)     lvn_free(ptr)
#define LVN_CMA_ASSERT(x, str) LVN_ASSERT(x, str)

#define LVN_CMA_IMPL
#include "lvn_cma.h"


// ansi color terminal logging support on windows
#ifdef LVN_PLATFORM_WINDOWS
#include <windows.h>
#endif

#define LVN_DEFAULT_LOG_PATTERN "[%Y-%m-%d] [%T] [%#%l%^] %n: %v%$"
#define LVN_DEFAULT_APP_NAME "levikno"

// log month/day names
static const char* const s_LvnMonthName[12] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
static const char* const s_LvnMonthNameShort[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
static const char* const s_LvnWeekDayName[7] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
static const char* const s_LvnWeekDayNameShort[7] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };

// memory
static void*   mallocWrapper(size_t size, void* userData)               { (void)userData; return malloc(size); }
static void    freeWrapper(void* ptr, void* userData)                   { (void)userData; free(ptr); }
static void*   reallocWrapper(void* ptr, size_t size, void* userData)   { (void)userData; return realloc(ptr, size); }
static LvnMemAllocFn s_LvnMemAllocFnCallback = mallocWrapper;
static LvnMemFreeFn s_LvnMemFreeFnCallback = freeWrapper;
static LvnMemReallocFn s_LvnMemReallocFnCallback = reallocWrapper;
static void* s_LvnMemUserData = NULL;

// logging
static void    printWrapper(const LvnLogMessage* outmsg) { printf("%s", outmsg->msg); }

// utils
static const char*    lvn_getLogLevelName(LvnLogLevel level);
static const char*    lvn_getLogLevelColor(LvnLogLevel level);
static char*          lvn_logPatternStrNewLine(const LvnLogMessage* msg);
static char*          lvn_logPatternStrLoggerName(const LvnLogMessage* msg);
static char*          lvn_logPatternStrLogLevelName(const LvnLogMessage* msg);
static char*          lvn_logPatternStrLogLevelColor(const LvnLogMessage* msg);
static char*          lvn_logPatternStrLogLevelReset(const LvnLogMessage* msg);
static char*          lvn_logPatternStrMsg(const LvnLogMessage* msg);
static char*          lvn_logPatternStrPercent(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateMonthName(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateMonthNameShort(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateDayName(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateDayNameShort(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateTimeMeridiem(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateTimeMeridiemLower(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateTimeHHMMSS(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateTimeHHMMSS12(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateYear(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateYear02d(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateMonth(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateDay(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateHour(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateHour12(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateMinute(const LvnLogMessage* msg);
static char*          lvn_logPatternStrDateSecond(const LvnLogMessage* msg);
static LvnLogPattern* lvn_logParseFormat(const LvnContext* ctx, const char* fmt, uint32_t* logPatternCount);
static void           lvn_logOutputMessage(const LvnLogger* logger, const LvnLogMessage* msg);
static uint32_t       lvn_logFormatMessage(const LvnLogger* logger, char* dst, uint32_t length, LvnLogLevel level, const char* msg);


#ifdef LVN_PLATFORM_WINDOWS
static void lvn_enableLogANSIcodeColors()
{
    DWORD consoleMode;
    HANDLE outputHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (GetConsoleMode(outputHandle, &consoleMode))
    {
        SetConsoleMode(outputHandle, consoleMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
}
#endif

static const char* lvn_getLogLevelName(LvnLogLevel level)
{
    switch (level)
    {
        case Lvn_LogLevel_None:     { return "none"; }
        case Lvn_LogLevel_Trace:    { return "trace"; }
        case Lvn_LogLevel_Debug:    { return "debug"; }
        case Lvn_LogLevel_Info:     { return "info"; }
        case Lvn_LogLevel_Warn:     { return "warn"; }
        case Lvn_LogLevel_Error:    { return "error"; }
        case Lvn_LogLevel_Fatal:    { return "fatal"; }
        case LVN_LOGLEVEL_ENUM_MAX: { break; }
    }

    return NULL;
}

static const char* lvn_getLogLevelColor(LvnLogLevel level)
{
    switch (level)
    {
        case Lvn_LogLevel_None:     { return LVN_LOG_COLOR_RESET; }
        case Lvn_LogLevel_Trace:    { return LVN_LOG_COLOR_TRACE; }
        case Lvn_LogLevel_Debug:    { return LVN_LOG_COLOR_DEBUG; }
        case Lvn_LogLevel_Info:     { return LVN_LOG_COLOR_INFO; }
        case Lvn_LogLevel_Warn:     { return LVN_LOG_COLOR_WARN; }
        case Lvn_LogLevel_Error:    { return LVN_LOG_COLOR_ERROR; }
        case Lvn_LogLevel_Fatal:    { return LVN_LOG_COLOR_FATAL; }
        case LVN_LOGLEVEL_ENUM_MAX: { break; }
    }

    return NULL;
}

static char* lvn_logPatternStrNewLine(const LvnLogMessage* msg) { return lvn_strdup("\n"); }
static char* lvn_logPatternStrLoggerName(const LvnLogMessage* msg) { return lvn_strdup(msg->loggerName); }
static char* lvn_logPatternStrLogLevelName(const LvnLogMessage* msg) { return lvn_strdup(lvn_getLogLevelName(msg->level)); }
static char* lvn_logPatternStrLogLevelColor(const LvnLogMessage* msg) { return lvn_strdup(lvn_getLogLevelColor(msg->level)); }
static char* lvn_logPatternStrLogLevelReset(const LvnLogMessage* msg) { return lvn_strdup(LVN_LOG_COLOR_RESET); }
static char* lvn_logPatternStrMsg(const LvnLogMessage* msg) { return lvn_strdup(msg->msg); }
static char* lvn_logPatternStrPercent(const LvnLogMessage* msg) { return lvn_strdup("%"); }
static char* lvn_logPatternStrDateMonthName(const LvnLogMessage* msg) { return lvn_strdup(lvnDateGetMonthName()); }
static char* lvn_logPatternStrDateMonthNameShort(const LvnLogMessage* msg) { return lvn_strdup(lvnDateGetMonthNameShort()); }
static char* lvn_logPatternStrDateDayName(const LvnLogMessage* msg) { return lvn_strdup(lvnDateGetDayName()); }
static char* lvn_logPatternStrDateDayNameShort(const LvnLogMessage* msg) { return lvn_strdup(lvnDateGetDayNameShort()); }
static char* lvn_logPatternStrDateTimeMeridiem(const LvnLogMessage* msg) { return lvn_strdup(lvnDateGetTimeMeridiem()); }
static char* lvn_logPatternStrDateTimeMeridiemLower(const LvnLogMessage* msg) { return lvn_strdup(lvnDateGetTimeMeridiemLower()); }

static char* lvn_logPatternStrDateTimeHHMMSS(const LvnLogMessage* msg)
{
    char buff[9];
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    snprintf(buff, 9, "%02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
    return lvn_strdup(buff);
}

static char* lvn_logPatternStrDateTimeHHMMSS12(const LvnLogMessage* msg)
{
    // make buff size larger to supress gcc truncate warning
    char buff[16];
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    snprintf(buff, 16, "%02d:%02d:%02d", ((tm.tm_hour + 11) % 12) + 1, tm.tm_min, tm.tm_sec);
    return lvn_strdup(buff);
}

static char* lvn_logPatternStrDateYear(const LvnLogMessage* msg)
{
    char buff[5];
    snprintf(buff, 5, "%d", lvnDateGetYear());
    return lvn_strdup(buff);
}

static char* lvn_logPatternStrDateYear02d(const LvnLogMessage* msg)
{
    char buff[3];
    snprintf(buff, 3, "%d", lvnDateGetYear02d());
    return lvn_strdup(buff);
}

static char* lvn_logPatternStrDateMonth(const LvnLogMessage* msg)
{
    char buff[3];
    snprintf(buff, 3, "%02d", lvnDateGetMonth());
    return lvn_strdup(buff);
}

static char* lvn_logPatternStrDateDay(const LvnLogMessage* msg)
{
    char buff[3];
    snprintf(buff, 3, "%02d", lvnDateGetDay());
    return lvn_strdup(buff);
}

static char* lvn_logPatternStrDateHour(const LvnLogMessage* msg)
{
    char buff[3];
    snprintf(buff, 3, "%02d", lvnDateGetHour());
    return lvn_strdup(buff);
}

static char* lvn_logPatternStrDateHour12(const LvnLogMessage* msg)
{
    char buff[3];
    snprintf(buff, 3, "%02d", lvnDateGetHour12());
    return lvn_strdup(buff);
}

static char* lvn_logPatternStrDateMinute(const LvnLogMessage* msg)
{
    char buff[3];
    snprintf(buff, 3, "%02d", lvnDateGetMinute());
    return lvn_strdup(buff);
}

static char* lvn_logPatternStrDateSecond(const LvnLogMessage* msg)
{
    char buff[3];
    snprintf(buff, 3, "%02d", lvnDateGetSecond());
    return lvn_strdup(buff);
}

static LvnLogPattern s_LvnLogPatterns[] =
{
    { .symbol = '$', .func = lvn_logPatternStrNewLine },
    { .symbol = 'n', .func = lvn_logPatternStrLoggerName },
    { .symbol = 'l', .func = lvn_logPatternStrLogLevelName },
    { .symbol = '#', .func = lvn_logPatternStrLogLevelColor },
    { .symbol = '^', .func = lvn_logPatternStrLogLevelReset },
    { .symbol = 'v', .func = lvn_logPatternStrMsg },
    { .symbol = '%', .func = lvn_logPatternStrPercent },
    { .symbol = 'T', .func = lvn_logPatternStrDateTimeHHMMSS },
    { .symbol = 't', .func = lvn_logPatternStrDateTimeHHMMSS12 },
    { .symbol = 'Y', .func = lvn_logPatternStrDateYear },
    { .symbol = 'y', .func = lvn_logPatternStrDateYear02d },
    { .symbol = 'm', .func = lvn_logPatternStrDateMonth },
    { .symbol = 'B', .func = lvn_logPatternStrDateMonthName },
    { .symbol = 'b', .func = lvn_logPatternStrDateMonthNameShort },
    { .symbol = 'd', .func = lvn_logPatternStrDateDay },
    { .symbol = 'A', .func = lvn_logPatternStrDateDayName },
    { .symbol = 'a', .func = lvn_logPatternStrDateDayNameShort },
    { .symbol = 'H', .func = lvn_logPatternStrDateHour },
    { .symbol = 'h', .func = lvn_logPatternStrDateHour12 },
    { .symbol = 'M', .func = lvn_logPatternStrDateMinute },
    { .symbol = 'S', .func = lvn_logPatternStrDateSecond },
    { .symbol = 'P', .func = lvn_logPatternStrDateTimeMeridiem },
    { .symbol = 'p', .func = lvn_logPatternStrDateTimeMeridiemLower },
};

static LvnLogPattern* lvn_logParseFormat(const LvnContext* ctx, const char* fmt, uint32_t* logPatternCount)
{
    LVN_ASSERT(ctx && fmt && logPatternCount && fmt[0] != '\0', "ctx and fmt and logPatternCount cannot not be null or empty");

    LvnLogPattern* patterns = NULL;
    uint32_t patternCount = 0;

    for (uint32_t i = 0; i < strlen(fmt) - 1; i++)
    {
        if (fmt[i] != '%') // other characters in format
        {
            LvnLogPattern pattern = { .symbol = fmt[i], .func = NULL };
            patterns = lvn_realloc(patterns, ++patternCount * sizeof(LvnLogPattern));
            memcpy(&patterns[patternCount - 1], &pattern, sizeof(LvnLogPattern));
            continue;
        }

        // find pattern with matching symbol
        bool skip = false;
        for (uint32_t j = 0; j < LVN_ARRAY_LEN(s_LvnLogPatterns); j++)
        {
            if (fmt[i + 1] == s_LvnLogPatterns[j].symbol)
            {
                patterns = lvn_realloc(patterns, ++patternCount * sizeof(LvnLogPattern));
                memcpy(&patterns[patternCount - 1], &s_LvnLogPatterns[j], sizeof(LvnLogPattern));
                skip = true;
                break;
            }
        }

        if (skip)
        {
            i++;
            continue;
        }

        // find and add user defined patterns
        for (uint32_t j = 0; j < ctx->userLogPatternCount; j++)
        {
            if (fmt[i + 1] == ctx->pUserLogPatterns[j].symbol)
            {
                patterns = lvn_realloc(patterns, ++patternCount * sizeof(LvnLogPattern));
                memcpy(&patterns[patternCount - 1], &ctx->pUserLogPatterns[j], sizeof(LvnLogPattern));
                break;
            }
        }

        i++; // incramant past symbol on next character in format
    }

    *logPatternCount = patternCount;

    return patterns;
}

static void lvn_logOutputMessage(const LvnLogger* logger, const LvnLogMessage* msg)
{
    LVN_ASSERT(logger && msg, "logger and msg cannot be null");

    if (!logger->logging) { return; }

    char* msgstr = NULL;
    size_t msglen = 0;

    for (uint32_t i = 0; i < logger->logPatternCount; i++)
    {
        if (!logger->pLogPatterns[i].func) // no special format character '%' found
        {
            msgstr = lvn_realloc(msgstr, ++msglen * sizeof(char) + 1);
            memcpy(&msgstr[msglen - 1], &logger->pLogPatterns[i].symbol, sizeof(char));
        }
        else // call func of special format
        {
            char* logmsg = logger->pLogPatterns[i].func(msg);
            size_t loglen = strlen(logmsg);
            msglen += loglen;
            msgstr = lvn_realloc(msgstr, msglen * sizeof(char) + 1);
            memcpy(&msgstr[msglen - loglen], logmsg, loglen * sizeof(char));
            lvn_free(logmsg);
        }
    }

    if (!msgstr)
        return;
    msgstr[msglen] = '\0';

    // output log message to sinks
    LvnLogMessage outmsg = *msg;
    outmsg.msg = msgstr;

    for (uint32_t i = 0; i < logger->sinkCount; i++)
        logger->pSinks[i].logFunc(&outmsg);

    lvn_free(msgstr);
}

static uint32_t lvn_logFormatMessage(const LvnLogger* logger, char* dst, uint32_t length, LvnLogLevel level, const char* msg)
{
    LVN_ASSERT(logger && msg, "logger and msg cannot be null");

    LvnLogMessage logMsg =
    {
        .msg = msg,
        .loggerName = logger->loggerName,
        .level = level,
        .timeEpoch = lvnDateGetSecondsSinceEpoch(),
    };

    char* msgstr = NULL;
    int msglen = 0;

    for (uint32_t i = 0; i < logger->logPatternCount; i++)
    {
        if (!logger->pLogPatterns[i].func) // no special format character '%' found
        {
            msgstr = lvn_realloc(msgstr, ++msglen * sizeof(char));
            memcpy(&msgstr[msglen - 1], &logger->pLogPatterns[i].symbol, sizeof(char));
        }
        else // call func of special format
        {
            char* logmsg = logger->pLogPatterns[i].func(&logMsg);
            int loglen = strlen(logmsg);
            msglen += loglen;
            msgstr = lvn_realloc(msgstr, msglen * sizeof(char));
            memcpy(&msgstr[msglen - loglen], logmsg, loglen * sizeof(char));
            lvn_free(logmsg);
        }
    }

    if (dst)
        memcpy(dst, msgstr, length < msglen ? length * sizeof(char) : msglen * sizeof(char));

    lvn_free(msgstr);
    return msglen;
}


LvnFile lvnLoadFileSrc(const char* filepath)
{
    return lvnLoadFile(filepath, Lvn_FileType_Src);
}

LvnFile lvnLoadFileBin(const char* filepath)
{
    return lvnLoadFile(filepath, Lvn_FileType_Bin);
}

LvnFile lvnLoadFile(const char* filepath, LvnFileType type)
{
    LVN_ASSERT(filepath, "filepath cannot be null");

    LvnFile file = {0};

    const char* mode = "r";
    if (type == Lvn_FileType_Src)
        mode = "r";
    else if (type == Lvn_FileType_Bin)
        mode = "rb";

    FILE* fileptr = fopen(filepath, mode);

    if (!fileptr)
        return file;

    fseek(fileptr, 0, SEEK_END);
    size_t filesize = ftell(fileptr);
    fseek(fileptr, 0, SEEK_SET);

    file.data = (uint8_t*) lvn_calloc(filesize + 1);
    if (!file.data) { goto fail_cleanup; }
    file.size = filesize;

    fread(file.data, sizeof(uint8_t), filesize, fileptr);
    fclose(fileptr);

    file.data[filesize] = '\0';
    return file;

fail_cleanup:
    lvn_free(file.data);
    file.data = NULL;
    file.size = 0;
    fclose(fileptr);
    return file;
}

void lvnUnloadFile(LvnFile* file)
{
    if (!file) return;
    lvn_free(file->data);
    file->data = NULL;
    file->size = 0;
}

LvnImage lvnLoadImage(const LvnLoadImageInfo* loadInfo)
{
    LVN_ASSERT(loadInfo, "loadInfo cannot not be null");
    LVN_ASSERT(loadInfo->forceChannels >= 0 && loadInfo->forceChannels <= 4, "loadInfo->forceChannels must be between 0 and 4");

    LvnImage image = {0};

    stbi_set_flip_vertically_on_load(loadInfo->flipVertically);
    int imageWidth, imageHeight, imageChannels;
    stbi_uc* pixels = stbi_load(loadInfo->filepath, &imageWidth, &imageHeight, &imageChannels, loadInfo->forceChannels);
    if (!pixels) { goto fail_cleanup; }

    void* data = lvn_calloc(imageWidth * imageHeight * (loadInfo->forceChannels ? loadInfo->forceChannels : imageChannels));
    if (!data)
    {
        stbi_image_free(pixels);
        goto fail_cleanup;
    }

    uint32_t channels = (loadInfo->forceChannels ? loadInfo->forceChannels : imageChannels);
    memcpy(data, pixels, imageWidth * imageHeight * channels);

    image.width = imageWidth;
    image.height = imageHeight;
    image.channels = channels;
    image.data = data;

    stbi_image_free(pixels);

    return image;

fail_cleanup:
    lvn_free(image.data);
    image.data = NULL;
    image.width = 0;
    image.height = 0;
    image.channels = 0;
    return image;
}

void lvnUnloadImage(LvnImage* image)
{
    if (!image) return;
    lvn_free(image->data);
    image->data = NULL;
    image->width = 0;
    image->height = 0;
    image->channels = 0;
}

LvnWindowPlatformSupport lvnGetWindowPlatformSupport(void)
{
    return lvn_getWindowPlatform();
}

LvnResult lvnCreateContext(LvnContext** ctx, const LvnContextCreateInfo* createInfo)
{
    if (!ctx)
        return Lvn_Result_Failure;

    *ctx = (LvnContext*) lvn_calloc(sizeof(LvnContext));

    if (!*ctx) { goto fail_cleanup; }

    memset(*ctx, 0, sizeof(LvnContext));
    LvnContext* ctxPtr = *ctx;

#ifdef LVN_PLATFORM_WINDOWS
    lvn_enableLogANSIcodeColors();
#endif

    if (createInfo)
    {
        ctxPtr->enableLogging = createInfo->logging.enableLogging;
        ctxPtr->coreLogger.logLevel = createInfo->logging.coreLogLevel;
    }
    else
    {
        ctxPtr->enableLogging = false;
        ctxPtr->coreLogger.logLevel = Lvn_LogLevel_None;
    }

    // app
    if (createInfo && createInfo->appName)
        ctxPtr->appName = lvn_strdup(createInfo->appName);
    else
        ctxPtr->appName = lvn_strdup(LVN_DEFAULT_APP_NAME);

    if (!ctxPtr->appName) { goto fail_cleanup; }

    // logging
    if (createInfo && createInfo->logging.coreLogFormat)
        ctxPtr->coreLogger.logPatternFormat = lvn_strdup(createInfo->logging.coreLogFormat);
    else
        ctxPtr->coreLogger.logPatternFormat = lvn_strdup(LVN_DEFAULT_LOG_PATTERN);

    if (!ctxPtr->coreLogger.logPatternFormat) { goto fail_cleanup; }

    if (createInfo && createInfo->logging.pCoreSinks)
    {
        ctxPtr->coreLogger.pSinks = (LvnSink*) lvn_calloc(sizeof(LvnSink) * createInfo->logging.coreSinkCount);
        if (!ctxPtr->coreLogger.pSinks) { goto fail_cleanup; }
        memcpy(ctxPtr->coreLogger.pSinks, createInfo->logging.pCoreSinks, sizeof(LvnSink) * createInfo->logging.coreSinkCount);
        ctxPtr->coreLogger.sinkCount = createInfo->logging.coreSinkCount;
    }
    else
    {
        ctxPtr->coreLogger.pSinks = (LvnSink*) lvn_calloc(sizeof(LvnSink));
        if (!ctxPtr->coreLogger.pSinks) { goto fail_cleanup; }
        ctxPtr->coreLogger.pSinks->logFunc = printWrapper;
        ctxPtr->coreLogger.sinkCount = 1;
    }

    ctxPtr->coreLogger.ctx = ctxPtr;
    ctxPtr->coreLogger.loggerName = lvn_strdup("CORE");
    if (!ctxPtr->coreLogger.loggerName) { goto fail_cleanup; }
    ctxPtr->coreLogger.pLogPatterns = lvn_logParseFormat(ctxPtr, LVN_DEFAULT_LOG_PATTERN, &ctxPtr->coreLogger.logPatternCount);
    ctxPtr->coreLogger.logging = true;

    LVN_LOG_TRACE(&ctxPtr->coreLogger, "levikno context created: (%p)", *ctx);
    return Lvn_Result_Success;

fail_cleanup:
    lvnDestroyContext(*ctx);
    *ctx = NULL;
    return Lvn_Result_Failure;
}

void lvnDestroyContext(LvnContext* ctx)
{
    if (!ctx) return;

    LVN_LOG_TRACE(&ctx->coreLogger, "terminating levikno context: (%p)", ctx);

    if (ctx->appName)
        lvn_free(ctx->appName);
    if (ctx->coreLogger.loggerName)
        lvn_free(ctx->coreLogger.loggerName);
    if (ctx->coreLogger.logPatternFormat)
        lvn_free(ctx->coreLogger.logPatternFormat);
    if (ctx->coreLogger.pSinks)
        lvn_free(ctx->coreLogger.pSinks);
    if (ctx->coreLogger.pLogPatterns)
        lvn_free(ctx->coreLogger.pLogPatterns);
    if (ctx->pUserLogPatterns)
        lvn_free(ctx->pUserLogPatterns);

    lvn_free(ctx);
}

LvnResult lvnSetMemAllocCallbacks(LvnMemAllocFn allocFn, LvnMemFreeFn freeFn, LvnMemReallocFn reallocFn, void* userData)
{
    if (!allocFn || !freeFn || !reallocFn)
        return Lvn_Result_Failure;

    s_LvnMemAllocFnCallback = allocFn;
    s_LvnMemFreeFnCallback = freeFn;
    s_LvnMemReallocFnCallback = reallocFn;
    s_LvnMemUserData = userData;

    return Lvn_Result_Success;
}

int lvnDateGetYear(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    return tm.tm_year + 1900;
}

int lvnDateGetYear02d(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    return (tm.tm_year + 1900) % 100;
}

int lvnDateGetMonth(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    return tm.tm_mon + 1;
}

int lvnDateGetDay(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    return tm.tm_mday;
}

int lvnDateGetHour(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    return tm.tm_hour;
}

int lvnDateGetHour12(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    return ((tm.tm_hour + 11) % 12) + 1;
}

int lvnDateGetMinute(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    return tm.tm_min;
}

int lvnDateGetSecond(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    return tm.tm_sec;
}

size_t lvnDateGetSecondsSinceEpoch(void)
{
    return time(NULL);
}

const char* lvnDateGetMonthName(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    return s_LvnMonthName[tm.tm_mon];
}

const char* lvnDateGetMonthNameShort(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    return s_LvnMonthNameShort[tm.tm_mon];
}

const char* lvnDateGetDayName(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    return s_LvnWeekDayName[tm.tm_wday];
}

const char* lvnDateGetDayNameShort(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    return s_LvnWeekDayNameShort[tm.tm_wday];
}

const char* lvnDateGetTimeMeridiem(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    if (tm.tm_hour < 12)
        return "AM";
    else
        return "PM";
}

const char* lvnDateGetTimeMeridiemLower(void)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    if (tm.tm_hour < 12)
        return "am";
    else
        return "pm";
}

LvnLogger* lvnCtxGetCoreLogger(LvnContext* ctx)
{
    LVN_ASSERT(ctx, "ctx cannot be null");
    return &ctx->coreLogger;
}

void lvnCtxEnableLogging(LvnContext* ctx, bool enable)
{
    LVN_ASSERT(ctx, "ctx cannot be null");
    ctx->enableLogging = enable;
}

void lvnCtxAddLogPatterns(LvnContext* ctx, const LvnLogPattern* pLogPatterns, uint32_t logPatternCount)
{
    LVN_ASSERT(ctx, "ctx cannot be null");

    if (!logPatternCount || !pLogPatterns)
        return;

    ctx->pUserLogPatterns = lvn_realloc(ctx->pUserLogPatterns, (ctx->userLogPatternCount + logPatternCount) * sizeof(LvnLogPattern));
    memcpy(ctx->pUserLogPatterns + ctx->userLogPatternCount, pLogPatterns, logPatternCount * sizeof(LvnLogPattern));
    ctx->userLogPatternCount += logPatternCount;
}

void lvnLogEnableLogging(LvnLogger* logger, bool enable)
{
    LVN_ASSERT(logger, "logger cannot be null");
    logger->logging = enable;
}

const char* lvnLogGetANSIcodeColor(LvnLogLevel level)
{
    switch (level)
    {
        case Lvn_LogLevel_None: { return LVN_LOG_COLOR_RESET; }
        case Lvn_LogLevel_Trace: { return LVN_LOG_COLOR_TRACE; }
        case Lvn_LogLevel_Debug: { return LVN_LOG_COLOR_DEBUG; }
        case Lvn_LogLevel_Info: { return LVN_LOG_COLOR_INFO; }
        case Lvn_LogLevel_Warn: { return LVN_LOG_COLOR_WARN; }
        case Lvn_LogLevel_Error: { return LVN_LOG_COLOR_ERROR; }
        case Lvn_LogLevel_Fatal: { return LVN_LOG_COLOR_FATAL; }
        case LVN_LOGLEVEL_ENUM_MAX: { break; }
    }

    return NULL;
}

uint32_t lvnLogFormatMessage(const LvnLogger* logger, char* dst, uint32_t length, LvnLogLevel level, const char* fmt, ...)
{
    LVN_ASSERT(logger && fmt, "logger and fmt cannot be null");

    char* buff;

    va_list argptr, argcopy;
    va_start(argptr, fmt);
    va_copy(argcopy, argptr);

    int len = vsnprintf(NULL, 0, fmt, argptr);
    buff = lvn_calloc((len + 1) * sizeof(char));
    if (!buff) { return 0; }
    vsnprintf(buff, len + 1, fmt, argcopy);
    uint32_t msglen = lvn_logFormatMessage(logger, dst, length, level, buff);

    va_end(argcopy);
    va_end(argptr);

    lvn_free(buff);

    return msglen;
}

void lvnLogParseLogPatternFormat(LvnLogger* logger, const char* fmt)
{
    LVN_ASSERT(logger && fmt, "logger and fmt cannot be null");

    const LvnContext* ctx = logger->ctx;

    lvn_free(logger->pLogPatterns);
    logger->pLogPatterns = lvn_logParseFormat(ctx, fmt, &logger->logPatternCount);
}

void lvnLogMessage(const LvnLogger* logger, LvnLogLevel level, const char* msg)
{
    LVN_ASSERT(logger && msg, "logger and msg cannot be null");

    if (!logger->logging) { return; }

    LvnLogMessage logMsg =
    {
        .msg = msg,
        .loggerName = logger->loggerName,
        .level = level,
        .timeEpoch = lvnDateGetSecondsSinceEpoch(),
    };

    lvn_logOutputMessage(logger, &logMsg);
}

bool lvnLogCheckLevel(const LvnLogger* logger, LvnLogLevel level)
{
    LVN_ASSERT(logger, "logger cannot be null");
    return (level >= logger->logLevel);
}

void lvnLogSetLevel(LvnLogger* logger, LvnLogLevel level)
{
    LVN_ASSERT(logger, "logger cannot be null");
    logger->logLevel = level;
}

void lvnLogMessageTrace(const LvnLogger* logger, const char* fmt, ...)
{
    LVN_ASSERT(logger && fmt, "logger and fmt cannot be null");

    if (!logger->logging || !logger->ctx->enableLogging) { return; }
    if (!lvnLogCheckLevel(logger, Lvn_LogLevel_Trace)) { return; }

    char* buff;

    va_list argptr, argcopy;
    va_start(argptr, fmt);
    va_copy(argcopy, argptr);

    int len = vsnprintf(NULL, 0, fmt, argptr);
    buff = lvn_calloc((len + 1) * sizeof(char));
    if (!buff) { return; }
    vsnprintf(buff, len + 1, fmt, argcopy);
    lvnLogMessage(logger, Lvn_LogLevel_Trace, buff);

    va_end(argcopy);
    va_end(argptr);

    lvn_free(buff);
}

void lvnLogMessageDebug(const LvnLogger* logger, const char* fmt, ...)
{
    LVN_ASSERT(logger && fmt, "logger and fmt cannot be null");

    if (!logger->logging || !logger->ctx->enableLogging) { return; }
    if (!lvnLogCheckLevel(logger, Lvn_LogLevel_Debug)) { return; }

    char* buff;

    va_list argptr, argcopy;
    va_start(argptr, fmt);
    va_copy(argcopy, argptr);

    int len = vsnprintf(NULL, 0, fmt, argptr);
    buff = lvn_calloc((len + 1) * sizeof(char));
    if (!buff) { return; }
    vsnprintf(buff, len + 1, fmt, argcopy);
    lvnLogMessage(logger, Lvn_LogLevel_Debug, buff);

    va_end(argcopy);
    va_end(argptr);

    lvn_free(buff);
}

void lvnLogMessageInfo(const LvnLogger* logger, const char* fmt, ...)
{

    LVN_ASSERT(logger && fmt, "logger and fmt cannot be null");

    if (!logger->logging || !logger->ctx->enableLogging) { return; }
    if (!lvnLogCheckLevel(logger, Lvn_LogLevel_Info)) { return; }

    char* buff;

    va_list argptr, argcopy;
    va_start(argptr, fmt);
    va_copy(argcopy, argptr);

    int len = vsnprintf(NULL, 0, fmt, argptr);
    buff = lvn_calloc((len + 1) * sizeof(char));
    if (!buff) { return; }
    vsnprintf(buff, len + 1, fmt, argcopy);
    lvnLogMessage(logger, Lvn_LogLevel_Info, buff);

    va_end(argcopy);
    va_end(argptr);

    lvn_free(buff);
}

void lvnLogMessageWarn(const LvnLogger* logger, const char* fmt, ...)
{

    LVN_ASSERT(logger && fmt, "logger and fmt cannot be null");

    if (!logger->logging || !logger->ctx->enableLogging) { return; }
    if (!lvnLogCheckLevel(logger, Lvn_LogLevel_Warn)) { return; }

    char* buff;

    va_list argptr, argcopy;
    va_start(argptr, fmt);
    va_copy(argcopy, argptr);

    int len = vsnprintf(NULL, 0, fmt, argptr);
    buff = lvn_calloc((len + 1) * sizeof(char));
    if (!buff) { return; }
    vsnprintf(buff, len + 1, fmt, argcopy);
    lvnLogMessage(logger, Lvn_LogLevel_Warn, buff);

    va_end(argcopy);
    va_end(argptr);

    lvn_free(buff);
}

void lvnLogMessageError(const LvnLogger* logger, const char* fmt, ...)
{
    LVN_ASSERT(logger && fmt, "logger and fmt cannot be null");

    if (!logger->logging || !logger->ctx->enableLogging) { return; }
    if (!lvnLogCheckLevel(logger, Lvn_LogLevel_Error)) { return; }

    char* buff;

    va_list argptr, argcopy;
    va_start(argptr, fmt);
    va_copy(argcopy, argptr);

    int len = vsnprintf(NULL, 0, fmt, argptr);
    buff = lvn_calloc((len + 1) * sizeof(char));
    if (!buff) { return; }
    vsnprintf(buff, len + 1, fmt, argcopy);
    lvnLogMessage(logger, Lvn_LogLevel_Error, buff);

    va_end(argcopy);
    va_end(argptr);

    lvn_free(buff);
}

void lvnLogMessageFatal(const LvnLogger* logger, const char* fmt, ...)
{
    LVN_ASSERT(logger && fmt, "logger and fmt cannot be null");

    if (!logger->logging || !logger->ctx->enableLogging) { return; }
    if (!lvnLogCheckLevel(logger, Lvn_LogLevel_Fatal)) { return; }

    char* buff;

    va_list argptr, argcopy;
    va_start(argptr, fmt);
    va_copy(argcopy, argptr);

    int len = vsnprintf(NULL, 0, fmt, argptr);
    buff = lvn_calloc((len + 1) * sizeof(char));
    if (!buff) { return; }
    vsnprintf(buff, len + 1, fmt, argcopy);
    lvnLogMessage(logger, Lvn_LogLevel_Fatal, buff);

    va_end(argcopy);
    va_end(argptr);

    lvn_free(buff);
}

char* lvnLogCreateOneShotStrMsg(const char* str)
{
    return lvn_strdup(str);
}

LvnResult lvnCreateLogger(const LvnContext* ctx, LvnLogger** logger, const LvnLoggerCreateInfo* createInfo)
{
    LVN_ASSERT(logger && createInfo, "logger and createInfo cannot be null");
    LVN_ASSERT(createInfo->name, "createInfo->name cannot be null");
    LVN_ASSERT(createInfo->format, "createInfo->format cannot be null");

    *logger = (LvnLogger*) lvn_calloc(sizeof(LvnLogger));

    if (!*logger)
    {
        LVN_LOG_ERROR(&ctx->coreLogger, "failed to allocate memory for logger at %p", logger);
        goto fail_cleanup;
    }

    LvnLogger* loggerPtr = *logger;
    loggerPtr->ctx = ctx;
    loggerPtr->logging = true;
    loggerPtr->logLevel = createInfo->level;
    loggerPtr->sinkCount = createInfo->sinkCount;
    loggerPtr->logging = true;

    loggerPtr->loggerName = lvn_strdup(createInfo->name);
    if (!loggerPtr->loggerName) { goto fail_cleanup; }

    loggerPtr->logPatternFormat = lvn_strdup(createInfo->format);
    if (!loggerPtr->logPatternFormat) { goto fail_cleanup; }

    loggerPtr->pLogPatterns = lvn_logParseFormat(ctx, createInfo->format, &loggerPtr->logPatternCount);
    if (!loggerPtr->pLogPatterns) { goto fail_cleanup;}

    loggerPtr->pSinks = lvn_calloc(createInfo->sinkCount * sizeof(LvnSink));
    if (!loggerPtr->pSinks) { goto fail_cleanup; }
    memcpy(loggerPtr->pSinks, createInfo->pSinks, createInfo->sinkCount * sizeof(LvnSink));

    return Lvn_Result_Success;

fail_cleanup:
    lvnDestroyLogger(*logger);
    *logger = NULL;
    return Lvn_Result_OutOfMemory;
}

void lvnDestroyLogger(LvnLogger* logger)
{
    if (!logger) return;

    if (logger->loggerName)
        lvn_free(logger->loggerName);
    if (logger->logPatternFormat)
        lvn_free(logger->logPatternFormat);
    if (logger->pLogPatterns)
        lvn_free(logger->pLogPatterns);
    if (logger->pSinks)
        lvn_free(logger->pSinks);

    lvn_free(logger);
}

void* lvn_calloc(size_t size)
{
    void* result = s_LvnMemAllocFnCallback(size, s_LvnMemUserData);
    if (!result) { return NULL; }
    memset(result, 0, size);
    return result;
}

void lvn_free(void* ptr)
{
    s_LvnMemFreeFnCallback(ptr, s_LvnMemUserData);
}

void* lvn_realloc(void* ptr, size_t size)
{
    return s_LvnMemReallocFnCallback(ptr, size, s_LvnMemUserData);
}

char* lvn_strdup(const char* str)
{
    LVN_ASSERT(str, "str cannot be null");
    const size_t length = strlen(str) + 1;
    char* result = (char*) lvn_calloc(length);
    if (!result) { return NULL; }
    memcpy(result, str, length);
    return result;
}

LvnArrayList lvn_arrayListCreate(size_t size, size_t stride)
{
    LVN_ASSERT(stride != 0, "stride cannot be zero");

    LvnArrayList al = {
        .size = 0,
        .capacity = size,
        .stride = stride,
        .pData = lvn_calloc(size * stride),
    };
    return al;
}

void lvn_arrayListDestroy(LvnArrayList* al)
{
    LVN_ASSERT(al, "al cannot be null");
    lvn_free(al->pData);
    memset(al, 0, sizeof(LvnArrayList));
}

void lvn_arrayListReserve(LvnArrayList* al, size_t size)
{
    if (size <= al->capacity)
        return;

    void* temp = lvn_calloc(size * al->stride);
    if (!temp) { return; }
    memcpy(temp, al->pData, al->size * al->stride);

    lvn_free(al->pData);
    al->pData = NULL;

    al->pData = temp;
    al->capacity = size;
}

void lvn_arrayListAppend(LvnArrayList* al, void* elem)
{
    LVN_ASSERT(al && elem, "al and elem cannot be null");

    if (al->size >= al->capacity)
        lvn_arrayListReserve(al, al->capacity * LVN_RESIZE_MULTIPLIER);

    LVN_ASSERT(al->size < al->capacity, "size is not less than capacity in array list");

    memcpy(&al->pData[al->size * al->stride], elem, al->stride);
    al->size++;
}

void* lvn_arrayListAt(LvnArrayList* al, size_t index)
{
    LVN_ASSERT(al, "al cannot be null");
    LVN_ASSERT(index < al->size, "index cannot be greater than size of array list");

    return &al->pData[index * al->stride];
}

uint64_t lvn_hash(uint64_t k)
{
    // SplitMix64 hash
    k += 0x9e3779b97f4a7c15;
    k = (k ^ (k >> 30)) * 0xbf58476d1ce4e5b9;
    k = (k ^ (k >> 27)) * 0x94d049bb133111eb;
    k = k ^ (k >> 31);
    return k;
}

bool lvn_hashMapCreate(LvnHashMap* hm, uint64_t stride)
{
    LVN_ASSERT(hm, "hm cannot be null");
    LVN_ASSERT(stride != 0, "stride cannot be zero");

    LvnHashMapSlot* pSlots = NULL;
    uint8_t* pData = NULL;

    pSlots = (LvnHashMapSlot*) lvn_calloc(LVN_HASHMAP_INITIAL_CAPACITY * sizeof(LvnHashMapSlot));
    if (!pSlots) { goto fail_cleanup; }

    pData = lvn_calloc(LVN_HASHMAP_INITIAL_CAPACITY * stride);
    if (!pData) { goto fail_cleanup; }

    *hm = (LvnHashMap){
        .pSlots = pSlots,
        .pData = pData,
        .size = 0,
        .capacity = LVN_HASHMAP_INITIAL_CAPACITY,
        .stride = stride,
        .tombstoneCount = 0,
    };

    LVN_ASSERT(hm->capacity > 0, "hash map capacity must be greater than zero");
    return true;

fail_cleanup:
    lvn_free(pData);
    lvn_free(pSlots);
    return false;
}

void lvn_hashMapDestroy(LvnHashMap* hm)
{
    LVN_ASSERT(hm, "hm cannot be null");
    lvn_free(hm->pData);
    lvn_free(hm->pSlots);
    hm->pData = NULL;
    hm->pSlots = NULL;
    hm->size = 0;
    hm->capacity = 0;
    hm->stride = 0;
    hm->tombstoneCount = 0;
}

void lvn_hashMapResize(LvnHashMap* hm, uint64_t size)
{
    LVN_ASSERT(hm, "hm cannot be null");
    if (size < hm->capacity) { return; }

    const uint64_t oldCapacity = hm->capacity;
    LvnHashMapSlot* oldSlots = hm->pSlots;
    uint8_t* oldData = hm->pData;

    hm->pSlots = NULL;
    hm->pData = NULL;
    hm->pSlots = (LvnHashMapSlot*) lvn_calloc(size * sizeof(LvnHashMapSlot));
    if (!hm->pSlots) { goto fail_cleanup; }
    hm->pData = lvn_calloc(size * hm->stride);
    if (!hm->pData) { goto fail_cleanup; }

    hm->size = 0;
    hm->tombstoneCount = 0;
    hm->capacity = size;

    for (uint64_t i = 0; i < oldCapacity; i++)
    {
        if (oldSlots[i].state == Lvn_HashMapState_Alive)
        {
            int result = lvn_hashMapInsert(hm, oldSlots[i].key, &oldData[i * hm->stride]);
            LVN_ASSERT(result == LVN_HASHMAP_INSERT_SUCCESS, "hash map insert failure on map resize");
        }
    }

    lvn_free(oldData);
    lvn_free(oldSlots);

    return;

fail_cleanup:
    lvn_free(hm->pSlots);
    hm->pSlots = oldSlots;
    lvn_free(hm->pData);
    hm->pData = oldData;
}

int lvn_hashMapInsert(LvnHashMap* hm, uint64_t key, void* elem)
{
    LVN_ASSERT(hm && elem, "hm and elem cannot be null");

    if ((hm->size + 1) / (double)hm->capacity > LVN_HASHMAP_LOAD_FACTOR)
        lvn_hashMapResize(hm, hm->capacity * LVN_RESIZE_MULTIPLIER);
    else if ((hm->size + hm->tombstoneCount + 1) / (double)hm->capacity > LVN_HASHMAP_TOMBSTONE_LOAD_FACTOR)
        lvn_hashMapResize(hm, hm->capacity);

    LVN_ASSERT((double)hm->size / hm->capacity <= LVN_HASHMAP_LOAD_FACTOR, "load factor too high in hash map");

    uint64_t hash = lvn_hash(key) % hm->capacity;

    uint64_t tombstoneIndex = UINT64_MAX;
    bool tombstoneFound = false;

    for (uint64_t i = 0; i < hm->capacity; i++)
    {
        uint64_t index = (hash + i) % hm->capacity;

        if (hm->pSlots[index].state == Lvn_HashMapState_Alive && hm->pSlots[index].key == key)
        {
            memcpy(&hm->pData[index * hm->stride], elem, hm->stride);
            return LVN_HASHMAP_INSERT_UPDATED;
        }
        else if (hm->pSlots[index].state == Lvn_HashMapState_Tombstone)
        {
            if (!tombstoneFound)
            {
                tombstoneFound = true;
                tombstoneIndex = index;
            }
        }
        else if (hm->pSlots[index].state == Lvn_HashMapState_Empty)
        {
            if (tombstoneFound)
            {
                index = tombstoneIndex;
                hm->tombstoneCount--;
            }

            memcpy(&hm->pData[index * hm->stride], elem, hm->stride);
            hm->pSlots[index].state = Lvn_HashMapState_Alive;
            hm->pSlots[index].key = key;
            hm->size++;
            return LVN_HASHMAP_INSERT_SUCCESS;
        }
    }

    if (tombstoneFound)
    {
        memcpy(&hm->pData[tombstoneIndex * hm->stride], elem, hm->stride);
        hm->pSlots[tombstoneIndex].state = Lvn_HashMapState_Alive;
        hm->pSlots[tombstoneIndex].key = key;
        hm->size++;
        hm->tombstoneCount--;
        return LVN_HASHMAP_INSERT_SUCCESS;
    }

    return LVN_HASHMAP_INSERT_FAILURE;
}

bool lvn_hashMapGet(const LvnHashMap* hm, uint64_t key, void* ret)
{
    LVN_ASSERT(hm, "hm cannot be null");

    uint64_t hash = lvn_hash(key) % hm->capacity;

    for (uint64_t i = 0; i < hm->capacity; i++)
    {
        uint64_t index = (hash + i) % hm->capacity;

        if (hm->pSlots[index].state == Lvn_HashMapState_Empty)
            return false;
        else if (hm->pSlots[index].state == Lvn_HashMapState_Tombstone)
            continue;
        else if (hm->pSlots[index].state == Lvn_HashMapState_Alive && hm->pSlots[index].key == key)
        {
            if (ret)
                memcpy(ret, &hm->pData[index * hm->stride], hm->stride);
            return true;
        }
    }

    return false;
}

bool lvn_hashMapRemove(LvnHashMap* hm, uint64_t key)
{
    LVN_ASSERT(hm, "hm cannot be null");

    uint64_t hash = lvn_hash(key) % hm->capacity;

    for (uint64_t i = 0; i < hm->capacity; i++)
    {
        uint64_t index = (hash + i) % hm->capacity;

        if (hm->pSlots[index].state == Lvn_HashMapState_Empty)
            return false;
        else if (hm->pSlots[index].state == Lvn_HashMapState_Tombstone)
            continue;
        else if (hm->pSlots[index].state == Lvn_HashMapState_Alive && hm->pSlots[index].key == key)
        {
            memset(&hm->pData[index * hm->stride], 0, hm->stride);
            hm->pSlots[index].state = Lvn_HashMapState_Tombstone;
            hm->pSlots[index].key = 0;
            hm->size--;
            hm->tombstoneCount++;
            return true;
        }
    }

    return false;
}

LvnWindowPlatformSupport lvn_getWindowPlatform(void)
{
    LvnWindowPlatformSupport wps = {0};

#if defined(LVN_INCLUDE_WAYLAND) || defined(LVN_INCLUDE_X11)
    const char* session = getenv("XDG_SESSION_TYPE");
    if (session && (strcmp(session, "wayland") == 0 || strcmp(session, "x11") == 0))
    {
        if (strcmp(session, "wayland") == 0)
            wps.wayland = true;
        else if (strcmp(session, "x11") == 0)
            wps.x11 = true;
    }
    else
    {
        const char* waylandenv = getenv("WAYLAND_DISPLAY");
        const char* x11env = getenv("DISPLAY");
        if (waylandenv)
            wps.wayland = true;
        else if (x11env)
            wps.x11 = true;
    }

#if !defined(LVN_INCLUDE_WAYLAND)
    wps.wayland = false;
#endif
#if !defined(LVN_INCLUDE_X11)
    wps.x11 = false;
#endif

#elif defined(LVN_INCLUDE_WIN32)
    wps.win32 = true;
#endif

    return wps;
}
