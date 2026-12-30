#ifdef __SWITCH__
// carlnx.log's back end (CarlNX v0.7.0): the writer thread, stderr's capture and the crash report. The front end that
// formats the lines is settings.cpp's PortSwitchLog*. libnx is only included from C (its alignas(8) isn't C++98).
//
// A log call copies its finished line into a ring in memory and returns: it never waits for the SD card, whose writes
// take up to 400 ms on a real console. One thread of the lowest priority the process may have, on a core the main
// thread isn't on, writes the ring out every DIAG_DRAIN_NS, or at once (with an fsync) after an error. Only a fatal
// line, the shutdown and a crash write on the calling thread.
//
// Locks: s_ringLock is held for a memcpy and never across I/O; s_ioLock is held across I/O, and only the writer, a fatal
// line, the shutdown and the crash report take it. s_ioLock is taken first when both are.
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/iosupport.h>
#include <sys/stat.h>
#include <unistd.h>
#include <switch.h>

#define DIAG_RING_SIZE     (64 * 1024)
#define DIAG_RING_RESERVE  (8 * 1024)  // kept for errors when the rest is full
#define DIAG_CHUNK_SIZE    (8 * 1024)
#define DIAG_DRAIN_NS      2000000000ull
#define DIAG_THREAD_STACK  (32 * 1024)
#define DIAG_SLOW_WRITE_MS 100
#define DIAG_SLOW_EVERY_MS 60000

enum { DIAG_INFO = 0, DIAG_WARN = 1, DIAG_ERROR = 2, DIAG_FATAL = 3 };  // platform.h's PortSwitchLogLevel

extern void PortSwitchLogInfo(const char *format, ...);
extern void PortSwitchLogWarn(const char *format, ...);
extern void PortSwitchLogFatal(const char *format, ...);

static Mutex   s_ringLock;
static CondVar s_ringWake;
static char    s_ring[DIAG_RING_SIZE];
static u32     s_ringHead;  // bytes ever put in and taken out: their difference is what's waiting
static u32     s_ringTail;
static u32     s_ringDropped;
static bool    s_wantSync;
static bool    s_stopWriter;

static Mutex  s_ioLock;
static int    s_logFd = -1;
static char   s_chunk[DIAG_CHUNK_SIZE];
static u32    s_worstWriteMs;    // since the last report
static u32    s_sessionWorstMs;  // since the start: atomic, as is the count of the slow ones
static u32    s_sessionSlowWrites;
static bool   s_writeFailed;     // with s_ioLock: a write or an fsync since the start
static Thread s_writer;
static bool   s_writerRunning;

// ---- the ring and its writer ----

static u64 DiagMilliseconds(void) { return armTicksToNs(armGetSystemTick()) / 1000000ull; }

static void WriteAll(const char *data, size_t size)
{
    while (size > 0)
    {
        ssize_t wrote = write(s_logFd, data, size);
        if (wrote <= 0)
        {
            s_writeFailed = true;
            return;  // a full or removed card: only the shutdown screen can say it
        }
        data += wrote;
        size -= (size_t)wrote;
    }
}

static u32 CopyFromRing(void)
{
    u32 waiting = s_ringHead - s_ringTail;
    u32 count = waiting < DIAG_CHUNK_SIZE ? waiting : DIAG_CHUNK_SIZE;
    u32 at = s_ringTail % DIAG_RING_SIZE;
    u32 first = DIAG_RING_SIZE - at < count ? DIAG_RING_SIZE - at : count;
    memcpy(s_chunk, s_ring + at, first);
    memcpy(s_chunk + first, s_ring, count - first);
    s_ringTail += count;
    return count;
}

// with s_ioLock held: everything in the ring to the file
static void DrainLocked(bool sync)
{
    if (s_logFd < 0)
        return;
    u64 start = DiagMilliseconds();
    u32 dropped;
    for (;;)
    {
        mutexLock(&s_ringLock);
        u32 count = CopyFromRing();
        dropped = 0;
        if (count == 0)
        {
            dropped = s_ringDropped;
            s_ringDropped = 0;
        }
        mutexUnlock(&s_ringLock);
        if (count == 0)
            break;
        WriteAll(s_chunk, count);
    }
    if (dropped)
    {
        char text[96];
        int length = snprintf(text, sizeof(text), "[--:--.---] [WARN] [Log] %u line(s) dropped: the log buffer was full\n",
                              (unsigned)dropped);
        WriteAll(text, (size_t)length);
    }
    if (sync && fsync(s_logFd) != 0)
        s_writeFailed = true;
    u32 took = (u32)(DiagMilliseconds() - start);
    if (took > s_worstWriteMs)
        s_worstWriteMs = took;
    if (took > __atomic_load_n(&s_sessionWorstMs, __ATOMIC_RELAXED))
        __atomic_store_n(&s_sessionWorstMs, took, __ATOMIC_RELAXED);
    if (took >= DIAG_SLOW_WRITE_MS)
        __atomic_fetch_add(&s_sessionSlowWrites, 1, __ATOMIC_RELAXED);
}

static void WriterMain(void *unused)
{
    u64 lastSlowReport = 0;
    (void)unused;
    for (;;)
    {
        mutexLock(&s_ringLock);
        if (!s_stopWriter && !s_wantSync)
            condvarWaitTimeout(&s_ringWake, &s_ringLock, DIAG_DRAIN_NS);
        bool stop = s_stopWriter;
        bool sync = s_wantSync;
        bool waiting = s_ringHead != s_ringTail || s_ringDropped != 0;
        s_wantSync = false;
        mutexUnlock(&s_ringLock);

        u32 worst = 0;
        if (waiting || sync)
        {
            mutexLock(&s_ioLock);
            DrainLocked(sync);
            u64 now = DiagMilliseconds();
            if (s_worstWriteMs >= DIAG_SLOW_WRITE_MS && (!lastSlowReport || now - lastSlowReport >= DIAG_SLOW_EVERY_MS))
            {
                worst = s_worstWriteMs;
                s_worstWriteMs = 0;
                lastSlowReport = now;
            }
            mutexUnlock(&s_ioLock);
        }
        if (stop)
            return;
        // what the main thread used to wait for
        if (worst)
            PortSwitchLogInfo("[Log] slowest SD write since the last report: %u ms (on the writer thread)", (unsigned)worst);
    }
}

// one finished line, with its newline. Any thread; never waits for the card
void PortSwitchDiagPush(int level, const char *line, unsigned size)
{
    u32 room = level >= DIAG_ERROR ? DIAG_RING_SIZE : DIAG_RING_SIZE - DIAG_RING_RESERVE;
    mutexLock(&s_ringLock);
    if (s_ringHead - s_ringTail + size > room)
    {
        s_ringDropped++;
    }
    else
    {
        u32 at = s_ringHead % DIAG_RING_SIZE;
        u32 first = DIAG_RING_SIZE - at < size ? DIAG_RING_SIZE - at : size;
        memcpy(s_ring + at, line, first);
        memcpy(s_ring, line + first, size - first);
        s_ringHead += size;
    }
    if (level >= DIAG_ERROR)
        s_wantSync = true;
    if (level >= DIAG_ERROR || s_ringHead - s_ringTail > DIAG_RING_SIZE / 2)
        condvarWakeOne(&s_ringWake);
    mutexUnlock(&s_ringLock);
}

// on the calling thread, to the card: a fatal line's and the shutdown's
void PortSwitchDiagFlush(void)
{
    mutexLock(&s_ioLock);
    DrainLocked(true);
    mutexUnlock(&s_ioLock);
}

// The shutdown screen's: everything logged so far to the card, and the file's size there. The size is the open file's:
// the card's file system doesn't open one again that's being written. 1: all of it is there, -1: a write failed in this
// session, 0: there's no log file
int PortSwitchDiagSaved(unsigned long long *outBytes)
{
    struct stat info;
    int result = 0;
    *outBytes = 0;
    mutexLock(&s_ioLock);
    if (s_logFd >= 0)
    {
        DrainLocked(true);
        const bool sized = fstat(s_logFd, &info) == 0;
        if (sized)
            *outBytes = (unsigned long long)info.st_size;
        result = sized && !s_writeFailed ? 1 : -1;
    }
    mutexUnlock(&s_ioLock);
    return result;
}

// a thread below the main thread (0x2C) and, where the process is allowed one, below pthreads' (0x3B: the render queue's
// and the CD reader's), on the last core it may use that the caller isn't on
static void StartWriter(void)
{
    u64 coreMask = 0, priorityMask = 0;
    s32 mainPriority = 0x2C;
    int core = -2, priority = 0x3B;
    int here = (int)svcGetCurrentProcessorNumber();

    svcGetThreadPriority(&mainPriority, CUR_THREAD_HANDLE);
    if (R_SUCCEEDED(svcGetInfo(&coreMask, InfoType_CoreMask, CUR_PROCESS_HANDLE, 0)))
        for (int i = 0; i < 3; i++)  // not core 3, the system's
            if ((coreMask & BIT(i)) && i != here)
                core = i;
    if (R_SUCCEEDED(svcGetInfo(&priorityMask, InfoType_PriorityMask, CUR_PROCESS_HANDLE, 0)))
        for (int i = 0x3F; i > mainPriority; i--)
            if (priorityMask & BITL(i))
            {
                priority = i;
                break;
            }

    Result rc = threadCreate(&s_writer, WriterMain, NULL, NULL, DIAG_THREAD_STACK, priority, core);
    if (R_SUCCEEDED(rc))
    {
        rc = threadStart(&s_writer);
        if (R_FAILED(rc))
            threadClose(&s_writer);
    }
    s_writerRunning = R_SUCCEEDED(rc);
    if (s_writerRunning)
        PortSwitchLogInfo("[Log] writer thread: core %d, priority 0x%02X (main: core %d, 0x%02X)", core, priority, here,
                          (int)mainPriority);
    else
        PortSwitchLogWarn("[Log] no writer thread (0x%x): the log is written at errors and at the end only", (unsigned)rc);
}

// the log file, made anew; `header` is its first line. What was logged before is in the ring and follows it
bool PortSwitchDiagOpen(const char *path, const char *header)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0)
        return false;
    mutexLock(&s_ioLock);
    s_logFd = fd;
    WriteAll(header, strlen(header));
    mutexUnlock(&s_ioLock);
    StartWriter();
    return true;
}

void PortSwitchDiagLogSummary(void)
{
    PortSwitchLogInfo("[Log] slowest SD write this session: %u ms (%u of %d ms or longer)",
                      (unsigned)__atomic_load_n(&s_sessionWorstMs, __ATOMIC_RELAXED),
                      (unsigned)__atomic_load_n(&s_sessionSlowWrites, __ATOMIC_RELAXED), DIAG_SLOW_WRITE_MS);
}

void PortSwitchDiagClose(void)
{
    if (s_writerRunning)
    {
        mutexLock(&s_ringLock);
        s_stopWriter = true;
        condvarWakeOne(&s_ringWake);
        mutexUnlock(&s_ringLock);
        threadWaitForExit(&s_writer);
        threadClose(&s_writer);
        s_writerRunning = false;
    }
    mutexLock(&s_ioLock);
    DrainLocked(true);
    if (s_logFd >= 0)
        close(s_logFd);
    s_logFd = -1;
    mutexUnlock(&s_ioLock);
}

// ---- stderr: the port's own messages, SDL's, mesa's and newlib's asserts. Each line goes to carlnx.log once; a line
// said again is counted, and logged at its 10th, 100th, ... time ----

#define STDERR_LINE 512
#define STDERR_SEEN 64

static Mutex s_stderrLock;
static char  s_stderrLine[STDERR_LINE];
static u32   s_stderrLength;
static u32   s_stderrHash[STDERR_SEEN];
static u32   s_stderrCount[STDERR_SEEN];
static u32   s_stderrNext;

static bool IsPowerOfTen(u32 n)
{
    while (n >= 10 && n % 10 == 0)
        n /= 10;
    return n == 1;
}

// the start's own report, not a problem: diagnostics.cpp's summary and window_sdl2.cpp's line for each pad it opened
// ("SDL2: pad 0: <name> (<ids>, type <type>), ..."). A pad that failed to open has no type, and stays a warning
static bool IsInformational(const char *line)
{
    if (strncmp(line, "diagnostics: ", 13) == 0)
        return true;
    return strncmp(line, "SDL2: pad ", 10) == 0 && strstr(line, ", type ") != NULL;
}

static void EmitStderrLine(void)
{
    u32 hash = 2166136261u;
    u32 count = 1;
    u32 i;
    while (s_stderrLength > 0 && (s_stderrLine[s_stderrLength - 1] == '\r' || s_stderrLine[s_stderrLength - 1] == ' '))
        s_stderrLength--;
    if (s_stderrLength == 0)
        return;
    s_stderrLine[s_stderrLength] = '\0';
    for (i = 0; i < s_stderrLength; i++)
        hash = (hash ^ (u8)s_stderrLine[i]) * 16777619u;
    s_stderrLength = 0;

    for (i = 0; i < STDERR_SEEN; i++)
        if (s_stderrCount[i] && s_stderrHash[i] == hash)
            break;
    if (i < STDERR_SEEN)
    {
        count = ++s_stderrCount[i];
    }
    else
    {
        s_stderrHash[s_stderrNext] = hash;
        s_stderrCount[s_stderrNext] = 1;
        s_stderrNext = (s_stderrNext + 1) % STDERR_SEEN;
    }
    if (IsInformational(s_stderrLine))
    {
        if (count == 1)
            PortSwitchLogInfo("[stderr] %s", s_stderrLine);
        else if (IsPowerOfTen(count))
            PortSwitchLogInfo("[stderr] (%u times) %s", (unsigned)count, s_stderrLine);
    }
    else if (count == 1)
        PortSwitchLogWarn("[stderr] %s", s_stderrLine);
    else if (IsPowerOfTen(count))
        PortSwitchLogWarn("[stderr] (%u times) %s", (unsigned)count, s_stderrLine);
}

static ssize_t StderrWrite(struct _reent *r, void *fd, const char *text, size_t size)
{
    (void)r;
    (void)fd;
    mutexLock(&s_stderrLock);
    for (size_t i = 0; i < size; i++)
    {
        if (text[i] == '\n')
            EmitStderrLine();
        else
        {
            if (s_stderrLength == STDERR_LINE - 1)
                EmitStderrLine();
            s_stderrLine[s_stderrLength++] = text[i];
        }
    }
    mutexUnlock(&s_stderrLock);
    return (ssize_t)size;
}

static const devoptab_t s_stderrDevice = {
    .name    = "carlnxerr",
    .write_r = StderrWrite,
};

void PortSwitchDiagCaptureStderr(void)
{
    devoptab_list[STD_ERR] = &s_stderrDevice;
    setvbuf(stderr, NULL, _IONBF, 0);
}

// ---- breadcrumbs: the last things the game began, for the crash report. `what` is a literal: only its address is kept ----

#define CRUMBS 32

typedef struct
{
    const char *what;
    u64         tick;
    s32         a, b;
} Crumb;

static Crumb s_crumbs[CRUMBS];
static u32   s_crumbNext;

void PortSwitchBreadcrumb(const char *what, int a, int b)
{
    Crumb *crumb = &s_crumbs[__atomic_fetch_add(&s_crumbNext, 1, __ATOMIC_RELAXED) % CRUMBS];
    crumb->tick = armGetSystemTick();
    crumb->a = a;
    crumb->b = b;
    crumb->what = what;
}

// ---- the crash report ----

// libnx's exception entry runs the handler on this stack; its own default has 1 KB
u8  __nx_exception_stack[0x8000] __attribute__((aligned(16)));
u64 __nx_exception_stack_size = sizeof(__nx_exception_stack);

extern char __code_start[] __attribute__((visibility("hidden")));   // switch.ld: the ELF's address 0
extern char __relro_start[] __attribute__((visibility("hidden")));  // switch.ld: after .note.gnu.build-id

#define BACKTRACE_MAX 24

static char s_report[12 * 1024];
static u32  s_reportLength;
static u32  s_crashing;

__attribute__((format(printf, 1, 2))) static void Report(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int length = vsnprintf(s_report + s_reportLength, sizeof(s_report) - s_reportLength, format, args);
    va_end(args);
    if (length > 0)
        s_reportLength += (u32)length;
    if (s_reportLength >= sizeof(s_report))
        s_reportLength = sizeof(s_report) - 1;
}

static bool IsReadable(u64 address, u64 size)
{
    MemoryInfo info;
    u32 page;
    return R_SUCCEEDED(svcQueryMemory(&info, &page, address)) && (info.perm & Perm_R) &&
           address + size <= info.addr + info.size;
}

// an address in this .nro's code as the ELF's, which is what addr2line takes
static bool ToOffset(u64 address, u64 *offset)
{
    static u64 codeSize;
    u64 base = (u64)__code_start;
    if (!codeSize)
    {
        MemoryInfo info;
        u32 page;
        if (R_FAILED(svcQueryMemory(&info, &page, base)))
            return false;
        codeSize = info.addr + info.size - base;
    }
    if (address < base || address - base >= codeSize)
        return false;
    *offset = address - base;
    return true;
}

static void ReportAddress(const char *name, u64 address)
{
    u64 offset;
    if (ToOffset(address, &offset))
        Report("[CRASH] %s = gta_sa+0x%llx\n", name, (unsigned long long)offset);
    else
        Report("[CRASH] %s = 0x%llx (not in gta_sa.nro)\n", name, (unsigned long long)address);
}

static void ReportBuildId(void)
{
    static const u8 noteHead[] = {4, 0, 0, 0, 20, 0, 0, 0, 3, 0, 0, 0, 'G', 'N', 'U', 0};
    const u8 *end = (const u8 *)__relro_start;
    for (u32 back = sizeof(noteHead) + 20; back < 0x4000; back += 4)
    {
        const u8 *note = end - back;
        if (memcmp(note, noteHead, sizeof(noteHead)) != 0)
            continue;
        Report("[CRASH] build id ");
        for (int i = 0; i < 20; i++)
            Report("%02x", note[sizeof(noteHead) + i]);
        Report("\n");
        return;
    }
    Report("[CRASH] build id unknown\n");
}

// the frame records from `fp` up (each return address less 4, its call), then one line for addr2line
static void ReportBacktrace(u64 pc, u64 lr, u64 fp, u64 sp)
{
    u64 offsets[BACKTRACE_MAX];
    int count = 0;
    u64 offset;

    if (ToOffset(pc, &offset))
        offsets[count++] = offset;
    if (ToOffset(lr, &offset) && offset >= 4)
        offsets[count++] = offset - 4;
    while (count < BACKTRACE_MAX && fp && !(fp & 7) && IsReadable(fp, 16))
    {
        u64 next = ((const u64 *)fp)[0];
        u64 from = ((const u64 *)fp)[1];
        if (ToOffset(from, &offset) && offset >= 4 && (count == 0 || offsets[count - 1] != offset - 4))
            offsets[count++] = offset - 4;
        if (next <= fp)
            break;
        fp = next;
    }
    Report("[CRASH] aarch64-none-elf-addr2line -Cfipe gta_sa.elf");
    for (int i = 0; i < count; i++)
        Report(" 0x%llx", (unsigned long long)offsets[i]);
    Report("\n");

    // what the stack holds that could be a return address: for a broken frame chain. Not all of them were calls
    count = 0;
    sp &= ~7ull;
    for (int i = 0; sp && i < 256 && count < 16 && IsReadable(sp + i * 8, 8); i++)
    {
        if (!ToOffset(((const u64 *)sp)[i], &offset) || offset < 4)
            continue;
        Report(count ? " 0x%llx" : "[CRASH] stack scan (guesses): 0x%llx", (unsigned long long)(offset - 4));
        count++;
    }
    if (count)
        Report("\n");
}

static void ReportBreadcrumbs(void)
{
    u64 now = armGetSystemTick();
    u32 next = __atomic_load_n(&s_crumbNext, __ATOMIC_RELAXED);
    Report("[CRASH] breadcrumbs, the latest first:\n");
    for (u32 i = 1; i <= CRUMBS && i <= next; i++)
    {
        const Crumb *crumb = &s_crumbs[(next - i) % CRUMBS];
        if (crumb->what)
            Report("[CRASH]   -%llu ms %s (%d, %d)\n",
                   (unsigned long long)(armTicksToNs(now - crumb->tick) / 1000000ull), crumb->what, (int)crumb->a,
                   (int)crumb->b);
    }
}

// the crashed thread may hold a lock itself: tried for half a second (the other threads go on meanwhile), then done without
static bool TryLockFor(Mutex *lock)
{
    for (int i = 0; i < 500; i++)
    {
        if (mutexTryLock(lock))
            return true;
        svcSleepThread(1000000ll);
    }
    return false;
}

static void WriteReport(void)
{
    svcOutputDebugString(s_report, s_reportLength);
    bool io = TryLockFor(&s_ioLock);
    if (s_logFd >= 0)
    {
        bool ring = TryLockFor(&s_ringLock);
        u32 count;
        // the lines before the crash first
        while ((count = CopyFromRing()) != 0)
            WriteAll(s_chunk, count);
        if (ring)
            mutexUnlock(&s_ringLock);
        WriteAll(s_report, s_reportLength);
        fsync(s_logFd);
    }
    if (io)
        mutexUnlock(&s_ioLock);
}

static const char *ExceptionName(u32 description)
{
    switch (description)
    {
    case ThreadExceptionDesc_InstructionAbort: return "instruction abort";
    case ThreadExceptionDesc_MisalignedPC:     return "misaligned PC";
    case ThreadExceptionDesc_MisalignedSP:     return "misaligned SP";
    case ThreadExceptionDesc_SError:           return "SError";
    case ThreadExceptionDesc_BadSVC:           return "bad SVC";
    case ThreadExceptionDesc_Trap:             return "trap";
    case ThreadExceptionDesc_Other:            return "data abort or other";
    default:                                   return "unknown";
    }
}

static void BeginReport(const char *what)
{
    u64 threadId = 0;
    svcGetThreadId(&threadId, CUR_THREAD_HANDLE);
    s_reportLength = 0;
    Report("[CRASH] ==== %s ==== (CarlNX v%s, thread %llu, core %u)\n", what, GTASA_NRO_VERSION_STR,
           (unsigned long long)threadId, (unsigned)svcGetCurrentProcessorNumber());
    ReportBuildId();
}

// libnx calls this on an exception and ends the process when it returns. No malloc, no FILE
void __libnx_exception_handler(ThreadExceptionDump *ctx)
{
    if (__atomic_exchange_n(&s_crashing, 1, __ATOMIC_SEQ_CST))
        return;  // a crash in the report, or a second thread's
    BeginReport("exception");
    Report("[CRASH] error 0x%x (%s), esr 0x%08x, far 0x%llx\n", (unsigned)ctx->error_desc,
           ExceptionName(ctx->error_desc), (unsigned)ctx->esr, (unsigned long long)ctx->far.x);
    ReportAddress("PC", ctx->pc.x);
    ReportAddress("LR", ctx->lr.x);
    Report("[CRASH] SP = 0x%llx, FP = 0x%llx, gta_sa at 0x%llx\n", (unsigned long long)ctx->sp.x,
           (unsigned long long)ctx->fp.x, (unsigned long long)(u64)__code_start);
    for (int i = 0; i < 29; i++)
        Report("%sx%d=%llx%s", i % 5 == 0 ? "[CRASH] " : " ", i, (unsigned long long)ctx->cpu_gprs[i].x,
               i % 5 == 4 || i == 28 ? "\n" : "");
    ReportBacktrace(ctx->pc.x, ctx->lr.x, ctx->fp.x, ctx->sp.x);
    ReportBreadcrumbs();
    Report("[CRASH] ==== end ====\n");
    WriteReport();
}

static void ReportStop(const char *what, u64 from, u64 frame)
{
    if (__atomic_exchange_n(&s_crashing, 1, __ATOMIC_SEQ_CST))
        return;
    BeginReport(what);
    ReportAddress("called from", from);
    ReportBacktrace(0, from, frame, frame);
    ReportBreadcrumbs();
    Report("[CRASH] ==== end ====\n");
    WriteReport();
}

// abort raises no exception (it exits). The linker's --wrap=abort sends every call here: failed asserts, `new` out of
// memory, pure virtual calls, the render queue's
void NX_NORETURN __real_abort(void);
void NX_NORETURN __wrap_abort(void)
{
    ReportStop("abort()", (u64)__builtin_return_address(0), (u64)__builtin_frame_address(0));
    __real_abort();
}

// libnx's own fatal errors, in place of its weak one, which makes the same svcBreak
void NX_NORETURN diagAbortWithResult(Result res)
{
    char what[64];
    snprintf(what, sizeof(what), "libnx fatal 0x%x (%04d-%04d)", (unsigned)res, 2000 + (int)R_MODULE(res),
             (int)R_DESCRIPTION(res));
    ReportStop(what, (u64)__builtin_return_address(0), (u64)__builtin_frame_address(0));
    svcBreak(BreakReason_Panic, (uintptr_t)&res, sizeof(res));
    __builtin_unreachable();
}
#endif
