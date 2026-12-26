#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "RenderQueue.h"
#include "RQBuffer.h"
#include "RQBackend.h"
#include "../../../OSWrapper/OS_BASE/OS/OSSemaphore.h"
#include "../../../OSWrapper/OS_BASE/OS/OSThread.h"

// defined in src/texdb/batexdb_runtime.cpp
bool IsLowSpecDevice();
// defined in OS_AND/ANDMain.cpp
extern "C" int IsAndroidPaused;

// PC: the commands are the selected backend's (RQBackend.h, #4685), but for rqFree and rqCopy, this file's
void RQ_Command_rqFree(char *&qData);
void RQ_Command_rqCopy(char *&qData);

bool commandLog;
OSThreadHandle GraphicsThreadHandle;
OSSemaphore GraphicsFlushSemaphore;
OSSemaphore GraphicsFinishSemaphore;
bool KillGraphicsThread;
RenderQueue *renderQueue;
// PC: the backend's caps and bone count, set by its rqInit (rq/es2/RQES2Misc.cpp's or rq/vulkan/RQVKDevice.cpp's), here
// so the backends share them (were RQES2Misc.cpp's)
bool RQCaps[RQC_MAXCAP];
int RQMaxBones;

// PC: $GTASA_PORT_RATE's counters (#4654): what the main thread waited on the queue's thread (flushes, finishes), and
// what the queue's thread spent drawing, swapping (rwmbr_os.cpp's OS_ScreenSwapBuffers) and idle, printed once a real
// second by the queue's thread
static bool rateTrace;
static unsigned int rateFlushes, rateFinishes, rateSleeps;
static unsigned long long rateMainWait, rateIdle;
unsigned long long rqRateSwap;
// PC: platform/platform.h's, for the rate trace's long frames: totals the main thread waited
extern unsigned long long portRateQueueWait;
extern unsigned portRateQueueFlushes, portRateQueueFinishes;
#ifdef __SWITCH__
// CarlNX: the Switch long-frame tracer (osw_linux.cpp) reads the main thread's waits on the queue; portRateTrace is on
// only while it can write (ShowFPS / Debug Menu) or with $GTASA_PORT_RATE, so play with both off times nothing. The
// queue's own once-a-second trace (TraceRate) stays on $GTASA_PORT_RATE
extern bool portRateTrace;
#define RQ_MAIN_WAIT_TRACE (rateTrace || portRateTrace)
// CarlNX v0.7.0: for the same tracer, what the queue's thread spent its time on while the main thread waited. Totals
// since the start, written by the queue's thread alone and read by the main thread. Commands of no kind here (state,
// targets, the vertices sent with a draw) aren't timed: they're most of them and take the least. v0.8.1 has the
// textures' deletes and the vertex and index buffers too: a teleport's 801 ms had 433 ms in none of the others
enum
{
    RQ_TIMED_SHADER,
    RQ_TIMED_TEXTURE,
    RQ_TIMED_DRAW,
    RQ_TIMED_SWAP,
    RQ_TIMED_IDLE,
    RQ_TIMED_DELETE,
    RQ_TIMED_BUFFER,
    RQ_TIMED_KINDS,  // osw_linux.cpp's SWITCH_RQ_KINDS
};
extern unsigned long long portRqTimedNs[RQ_TIMED_KINDS];
extern unsigned portRqTimedCount[RQ_TIMED_KINDS];

static int TimedKind(RQCommand cmd)
{
    switch (cmd)
    {
    case rqBuildShader:
        return RQ_TIMED_SHADER;
    case rqInitTexture:
    case rqTextureMip:
        return RQ_TIMED_TEXTURE;
    case rqDrawIndexed:
    case rqDrawNonIndexed:
        return RQ_TIMED_DRAW;
    case rqSwapBuffers:
        return RQ_TIMED_SWAP;
    case rqDeleteTexture:
        return RQ_TIMED_DELETE;
    case rqVertexBufferCreate:
    case rqVertexBufferUpdate:
    case rqVertexBufferDelete:
    case rqIndexBufferCreate:
    case rqIndexBufferUpdate:
    case rqIndexBufferDelete:
        return RQ_TIMED_BUFFER;
    default:
        return RQ_TIMED_KINDS;
    }
}

unsigned long long RQ_Nanoseconds();

static void NoteTimed(int kind, unsigned long long start)
{
    __atomic_fetch_add(&portRqTimedNs[kind], RQ_Nanoseconds() - start, __ATOMIC_RELAXED);
    __atomic_fetch_add(&portRqTimedCount[kind], 1u, __ATOMIC_RELAXED);
}
#else
#define RQ_MAIN_WAIT_TRACE rateTrace
#endif

#if defined(_WIN32)
extern "C" __declspec(dllimport) int __stdcall QueryPerformanceCounter(long long *count);
extern "C" __declspec(dllimport) int __stdcall QueryPerformanceFrequency(long long *frequency);
#endif

unsigned long long RQ_Nanoseconds()
{
#if defined(_WIN32)
    // the clang-built Windows exe's (#4688)
    static long long frequency;
    long long count;
    if (!frequency)
        QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&count);
    return (unsigned long long)(count / frequency) * 1000000000ull +
           (unsigned long long)(count % frequency) * 1000000000ull / frequency;
#else
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000000000ull + now.tv_nsec;
#endif
}

static void TraceRate()
{
    static unsigned long long start;
    unsigned long long now = RQ_Nanoseconds();
    if (!start)
        start = now;
    if (now - start < 1000000000ull)
        return;
    double real = (now - start) / 1e9, ms = 1e6 * real;
    unsigned long long busy = (now - start) - rateIdle - rqRateSwap;
    fprintf(stderr,
            "rq: %.0f flushes %.0f finishes a second; main thread waited %.0f ms; queue's thread drew %.0f ms, "
            "swapped %.0f ms, idle %.0f ms (%.0f sleeps)\n",
            rateFlushes / real, rateFinishes / real, rateMainWait / ms, busy / ms, rqRateSwap / ms, rateIdle / ms,
            rateSleeps / real);
    start = now;
    rateFlushes = rateFinishes = rateSleeps = 0;
    rateMainWait = rateIdle = rqRateSwap = 0;
}

RenderQueue::RenderQueue()
    : multiThread(true),
      useMutex(true)
{
    commandMutex = OS_MutexCreate("RenderCommand");
    // 512 KB of commands on low-spec devices, else 1 MB
    queueStart = (char *)malloc(IsLowSpecDevice() ? 0x80000 : 0x100000);
    queueEnd = queueStart + (IsLowSpecDevice() ? 0x80000 : 0x100000);
    renderPointer = queueStart;
    mainPointer = queueStart;
    mainWorkPointer = queueStart;
    flushQueue = false;
    finishQueue = false;
    RQSelectedBackend();  // PC: the first linked, if none was selected
#define RQCOMMAND(name, size) \
    commands[name] = rqBackend.commands[name]; \
    commandSizes[name] = size; \
    commandNames[name] = #name;
#include "RQCommands.inl"
#undef RQCOMMAND
}

RenderQueue::~RenderQueue()
{
    free(queueStart);
    queueStart = queueEnd = NULL;
}

char *RenderQueue::ProcessCommand(char *curPointer)
{
    unsigned int command = *(unsigned int *)curPointer;
    curPointer += sizeof(unsigned int);
    unsigned short flags = command >> 16;
    RQCommand cmd = (RQCommand)(command & 0xffff);
#ifdef __SWITCH__
    if (portRateTrace)
    {
        const int kind = TimedKind(cmd);
        if (kind != RQ_TIMED_KINDS)
        {
            const unsigned long long start = RQ_Nanoseconds();
            commands[cmd](curPointer);
            NoteTimed(kind, start);
            return curPointer;
        }
    }
#endif
    commands[cmd](curPointer);
    return curPointer;
}

void RenderQueue::Reset()
{
    if (useMutex)
        OS_MutexObtain(commandMutex);
    __sync_fetch_and_sub((u_native *)&mainPointer, mainPointer - queueStart);
    __sync_fetch_and_sub((u_native *)&mainWorkPointer, mainWorkPointer - queueStart);
    __sync_fetch_and_sub((u_native *)&renderPointer, renderPointer - queueStart);
    if (useMutex)
        OS_MutexRelease(commandMutex);
}

bool RenderQueue::Process()
{
    bool ret = false;
    while (true)
    {
        if (useMutex)
            OS_MutexObtain(commandMutex);
        if (renderPointer >= mainPointer)
        {
            if (useMutex)
                OS_MutexRelease(commandMutex);
            break;
        }
        if (useMutex)
            OS_MutexRelease(commandMutex);
        renderPointer = ProcessCommand(renderPointer);
        ret = true;
    }
    return ret;
}

void RenderQueue::Flush()
{
    if (multiThread)
    {
        unsigned long long start = RQ_MAIN_WAIT_TRACE ? RQ_Nanoseconds() : 0;
        // PC: seen by the queue's thread before it sleeps, or it's woken (#4654)
        __atomic_store_n(&flushQueue, true, __ATOMIC_SEQ_CST);
        PortRenderQueueWake();
        OS_SemaphoreWait(GraphicsFlushSemaphore);
        if (RQ_MAIN_WAIT_TRACE)
        {
            unsigned long long waited = RQ_Nanoseconds() - start;
            rateFlushes++;
            rateMainWait += waited;
            portRateQueueFlushes++;
            portRateQueueWait += waited;
        }
    }
    else
        Reset();
}

#ifdef __SWITCH__
extern "C" void PortSwitchLogWarn(const char *format, ...);
extern "C" void PortSwitchLogError(const char *format, ...);
extern "C" void PortSwitchLogFatal(const char *format, ...);

// CarlNX: a larger queue, for PrepareFor. Only after a Flush: the queue is empty, the main thread is here, and the
// queue's thread has copied what it still needs from it (SetSafe) and reads the pointers under the mutex
void RenderQueue::Grow(unsigned int size)
{
    size_t capacity = ((size_t)size + 0x1ffff) & ~(size_t)0xffff;
    char *newStart = (char *)malloc(capacity);
    if (!newStart)
    {
        PortSwitchLogFatal("[RenderQueue] no memory for a %u byte command: stopping before it overruns the heap", size);
        abort();
    }
    if (useMutex)
        OS_MutexObtain(commandMutex);
    char *oldStart = queueStart;
    PortSwitchLogWarn("[RenderQueue] grown from %u to %u bytes for a %u byte command",
                      (unsigned int)(queueEnd - queueStart), (unsigned int)capacity, size);
    queueStart = newStart;
    queueEnd = newStart + capacity;
    renderPointer = newStart;
    mainPointer = newStart;
    mainWorkPointer = newStart;
    if (useMutex)
        OS_MutexRelease(commandMutex);
    free(oldStart);
}

void RenderQueue::ReportOverrun()
{
    static bool reported;
    if (reported)
        return;
    reported = true;
    PortSwitchLogError("[RenderQueue] OVERRUN: %s wrote %u bytes past the queue's end", commandNames[curQueueingCommand],
                       (unsigned int)(mainWorkPointer - queueEnd));
}
#endif

void RenderQueue::Finish()
{
    if (multiThread)
    {
        unsigned long long start = RQ_MAIN_WAIT_TRACE ? RQ_Nanoseconds() : 0;
        // PC: seen by the queue's thread before it sleeps, or it's woken (#4654)
        __atomic_store_n(&finishQueue, true, __ATOMIC_SEQ_CST);
        PortRenderQueueWake();
        OS_SemaphoreWait(GraphicsFinishSemaphore);
        if (RQ_MAIN_WAIT_TRACE)
        {
            unsigned long long waited = RQ_Nanoseconds() - start;
            rateFinishes++;
            rateMainWait += waited;
            portRateQueueFinishes++;
            portRateQueueWait += waited;
        }
    }
}

// PC: what wakes the queue's thread (rwmbr_os.cpp's PortRenderQueueSleep, #4654): commands, a flush, a finish or the
// kill, each stored before the main thread's PortRenderQueueWake
static bool GraphicsThreadHasWork()
{
    return __atomic_load_n(&KillGraphicsThread, __ATOMIC_SEQ_CST) ||
           __atomic_load_n(&renderQueue->flushQueue, __ATOMIC_SEQ_CST) ||
           __atomic_load_n(&renderQueue->finishQueue, __ATOMIC_SEQ_CST) ||
           __atomic_load_n(&renderQueue->renderPointer, __ATOMIC_SEQ_CST) <
               __atomic_load_n(&renderQueue->mainPointer, __ATOMIC_SEQ_CST);
}

unsigned int GraphicsThread(void *data)
{
    OS_ThreadMakeCurrent();
    OS_ThreadSetValue(renderQueue);
    while (!KillGraphicsThread)
    {
        if (IsAndroidPaused)
        {
            OS_ThreadUnmakeCurrent();
            while (IsAndroidPaused)
                OS_ThreadSleep(10000);
            OS_ThreadMakeCurrent();
        }
        bool processed = renderQueue->Process();
        if (renderQueue->flushQueue)
        {
            renderQueue->Process();
            RQIndexBuffer::SetSafe();
            RQVertexBuffer::SetSafe();
            renderQueue->Reset();
            renderQueue->flushQueue = false;
            OS_SemaphorePost(GraphicsFlushSemaphore);
        }
        if (renderQueue->finishQueue)
        {
            renderQueue->Process();
            renderQueue->finishQueue = false;
            OS_SemaphorePost(GraphicsFinishSemaphore);
        }
        if (!processed)
        {
            unsigned long long start = RQ_MAIN_WAIT_TRACE ? RQ_Nanoseconds() : 0;
            // PC: sleeps until there is work (Android's: OS_ThreadSleep(30))
            PortRenderQueueSleep(GraphicsThreadHasWork);
#ifdef __SWITCH__
            if (start && portRateTrace)
                NoteTimed(RQ_TIMED_IDLE, start);
#endif
            if (rateTrace)
            {
                rateSleeps++;
                rateIdle += RQ_Nanoseconds() - start;
            }
        }
        if (rateTrace)
            TraceRate();
    }
    OS_ThreadUnmakeCurrent();
    return 0;
}

void RenderQueue::Initialize()
{
    renderQueue = new RenderQueue();
    rateTrace = getenv("GTASA_PORT_RATE") != NULL;
    if (renderQueue->multiThread)
    {
        OS_ThreadUnmakeCurrent();
        GraphicsFlushSemaphore = OS_SemaphoreCreate();
        GraphicsFinishSemaphore = OS_SemaphoreCreate();
        GraphicsThreadHandle = OS_ThreadLaunch(GraphicsThread, NULL, 2, "RenderQueue", 0, OSTP_MAX);
    }
}

void RenderQueue::Kill()
{
    if (renderQueue->multiThread)
    {
        __atomic_store_n(&KillGraphicsThread, true, __ATOMIC_SEQ_CST);
        PortRenderQueueWake();  // PC: #4654
        OS_ThreadWait(GraphicsThreadHandle);
        OS_ThreadClose(GraphicsThreadHandle);
        GraphicsThreadHandle = NULL;
    }
    delete renderQueue;
}

void RQ_CheckThread()
{
}

void RQ_Command_rqFree(char *&qData)
{
    void *ptr = RQ_PopFromQueue<void *>(qData);
    free(ptr);
}

void RQ_Command_rqCopy(char *&qData)
{
    void *destPtr = RQ_PopFromQueue<void *>(qData);
    void *srcPtr = RQ_PopFromQueue<void *>(qData);
    unsigned int size = RQ_PopFromQueue<unsigned int>(qData);
    memcpy(destPtr, srcPtr, size);
}
