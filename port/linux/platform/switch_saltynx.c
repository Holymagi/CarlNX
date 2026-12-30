// CarlNX: SaltyNX / NX-FPS overlay reporting (Status Monitor, Ultrahand) for the Switch homebrew build.
//
// Clean-room implementation of the public SaltySD named-port IPC and NX-FPS shared-block protocol:
//   1. Connect to "SaltySD" (fallback "InjectServ") — raising session resource limit or briefly yielding "sm:"
//      on 0x10801 if needed — obtain the 4 KiB shared page (cmd 7), reserve 174 bytes (cmd 6), and immediately
//      end the session (cmd 0 with u64=0 payload) + close our handle so overlays can connect freely.
//   2. If no session is available, walk mapped SharedMem regions via svcQueryMemory as a fallback.
//   3. On every presented frame (zero IPC once attached), verify MAGIC == 0x465053 and refresh FPS, FPSavg,
//      FPSticks[10], frameNumber, API=2 (EGL), proactive renderCalls[0]/viewportCalls[0], and pluginActive.
// Opt-in: everything is a no-op unless settings.ini has SaltyNXOverlay=1, and it turns itself off for the session when
// neither port exists (0xF201: SaltyNX isn't installed or isn't running).
#ifdef __SWITCH__
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <switch.h>

// libnx's serviceDispatchInOut uses C11's static_assert, which newlib's assert.h leaves out under the port's -std=gnu99
#ifndef static_assert
#define static_assert _Static_assert
#endif

extern void PortSwitchLogInfo(const char *format, ...);

#define SALTY_CMD_END_SESSION  0
#define SALTY_CMD_RESERVE      6
#define SALTY_CMD_SHMEM_HANDLE 7

#define SALTY_SHMEM_SIZE  0x1000u
#define SALTY_GUARD       4u         // bytes 0..3 of the shared page are SaltyNX's: never written by us
#define NXFPS_MAGIC       0x465053u  // "SPF\0" little-endian
#define NXFPS_API_EGL     2          // 1 = NVN, 2 = EGL, 3 = Vulkan
#define NXFPS_RES_SLOTS   8
#define NXFPS_RES_REQUEST 0xFFFFu    // an overlay's resolution request, in renderCalls[0].calls
#define NXFPS_FPSAVG_MAX  250.0f     // Status Monitor reads FPSavg >= 254 as "no game running"

#define RC_LIMIT_REACHED  0x10801u   // kernel LimitReached: process session resource limit
#define RC_PORT_NOT_FOUND 0xF201u    // kernel NotFound: no process has registered a port of that name
#define SVC_SET_RES_LIMIT 0x7Eu
#define SALTY_INIT_PASSES 20
#define SALTY_PASS_WAIT_NS 10000000ULL // 10 ms
#define SALTY_MISSING_TRIES 5          // one a second, after the first attempt

typedef struct __attribute__((packed)) {
    uint16_t width;
    uint16_t height;
    uint16_t calls;
} NxFpsResolutionCalls;

// Exact 174-byte NX-FPS shared block expected by SaltyNX / Status-Monitor-Overlay
typedef struct __attribute__((packed)) {
    uint32_t MAGIC;
    uint8_t  FPS;
    float    FPSavg;
    uint8_t  pluginActive;
    uint8_t  FPSlocked;
    uint8_t  FPSmode;
    uint8_t  ZeroSync;
    uint8_t  patchApplied;
    uint8_t  API;
    uint32_t FPSticks[10];
    uint8_t  Buffers;
    uint8_t  SetBuffers;
    uint8_t  ActiveBuffers;
    uint8_t  SetActiveBuffers;
    uint8_t  displaySync;
    NxFpsResolutionCalls renderCalls[NXFPS_RES_SLOTS];
    NxFpsResolutionCalls viewportCalls[NXFPS_RES_SLOTS];
    uint8_t  forceOriginalRefreshRate;
    uint8_t  dontForce60InDocked;
    uint8_t  forceSuspend;
    uint8_t  currentRefreshRate;
    float    readSpeedPerSecond;
    uint8_t  FPSlockedDocked;
    uint64_t frameNumber;
    int8_t   expectedSetBuffers;
} NxFpsSharedBlock;

_Static_assert(sizeof(NxFpsResolutionCalls) == 6, "resolutionCalls ABI");
_Static_assert(offsetof(NxFpsSharedBlock, FPSavg) == 5, "NxFps ABI");
_Static_assert(offsetof(NxFpsSharedBlock, API) == 14, "NxFps ABI");
_Static_assert(offsetof(NxFpsSharedBlock, FPSticks) == 15, "NxFps ABI");
_Static_assert(offsetof(NxFpsSharedBlock, renderCalls) == 60, "NxFps ABI");
_Static_assert(offsetof(NxFpsSharedBlock, viewportCalls) == 108, "NxFps ABI");
_Static_assert(offsetof(NxFpsSharedBlock, readSpeedPerSecond) == 160, "NxFps ABI");
_Static_assert(offsetof(NxFpsSharedBlock, frameNumber) == 165, "NxFps ABI");
_Static_assert(sizeof(NxFpsSharedBlock) == 174, "NxFps ABI: overlay expects 174 bytes");

// Persistent module & shared-memory state
static int            g_enabled;
static int            g_atexitRegistered;
static SharedMemory   g_shmem;
static int            g_mapped;
static int            g_ownsShmem;
static uint8_t       *g_shmemBase;
static size_t         g_shmemBytes;
static NxFpsSharedBlock *volatile g_block; // NULL until attached/valid (fast per-frame guard)
static volatile int   g_inFrame;

// Retry & telemetry state (render thread / init)
static uint64_t g_tickFreq;
static uint64_t g_firstAttemptTick;
static uint64_t g_lastRetryTick;
static int      g_attempts;
static int      g_portsMissingTries; // in a row

static uint64_t g_lastTick;
static uint64_t g_windowStart;
static uint32_t g_windowFrames;
static float    g_frameAvgTicks;
static unsigned g_tickIndex;
static uint64_t g_frameNumber;
static int      g_needsRealTickReseed;
static const volatile NxFpsSharedBlock *g_lastSeenBlock;

// Cached latest metrics for instant seeding when the block attaches mid-game
static uint8_t  g_lastFps;
static float    g_lastFpsAvg;
static uint16_t g_lastRenderW;
static uint16_t g_lastRenderH;
static uint16_t g_lastWindowW;
static uint16_t g_lastWindowH;

// One-time state-transition log guards (no retry spam in carlnx.log)
static int g_loggedPublished;
static int g_loggedNoPort;
static int g_loggedNoShmem;
static int g_loggedNoRoom;
static int g_loggedLimitRaise;
static int g_loggedSmRelease;
static int g_loggedMagicLost;

static int IsValidBlock(const NxFpsSharedBlock *b)
{
    if (!b)
        return 0;
    const volatile NxFpsSharedBlock *vb = b;
    return vb->MAGIC == NXFPS_MAGIC;
}

static void SaltyEndSession(Service *srv, Handle session)
{
    const uint64_t zero = 0;
    Result rc = serviceDispatchIn(srv, SALTY_CMD_END_SESSION, zero, .in_send_pid = true);
    (void)rc; // 0 or PortRemoteClosed (0xF601)
    svcCloseHandle(session);
}

// Scan 4 bytes at a time starting after SaltyNX's 4-byte guard (bytes 0..3)
static NxFpsSharedBlock *FindExistingBlock(uint8_t *base, size_t bytes, uint32_t *outOffset)
{
    if (!base || bytes < SALTY_GUARD + sizeof(NxFpsSharedBlock))
        return NULL;
    for (uint32_t off = SALTY_GUARD; off + sizeof(NxFpsSharedBlock) <= bytes; off += 4) {
        uint32_t magic = 0;
        memcpy(&magic, base + off, sizeof(magic));
        if (magic == NXFPS_MAGIC) {
            if (outOffset)
                *outOffset = off;
            return (NxFpsSharedBlock *)(base + off);
        }
    }
    return NULL;
}

static int FindOwnSharedMemory(void)
{
    uint64_t address = 0;
    for (int regions = 0; regions < 4096; regions++) {
        MemoryInfo info;
        u32 pageinfo = 0;
        memset(&info, 0, sizeof(info));
        if (R_FAILED(svcQueryMemory(&info, &pageinfo, address)))
            return 0;
        if (info.size == 0)
            return 0;
        if (info.type == MemType_SharedMem && (info.perm & Perm_Rw) == Perm_Rw && info.size >= SALTY_SHMEM_SIZE) {
            uint8_t *base = (uint8_t *)(uintptr_t)info.addr;
            size_t bytes = (size_t)info.size < 0x10000u ? (size_t)info.size : 0x10000u;
            if (FindExistingBlock(base, bytes, NULL) != NULL) {
                g_shmemBase = base;
                g_shmemBytes = bytes;
                g_mapped = 1;
                g_ownsShmem = 0;
                return 1;
            }
        }
        uint64_t next = info.addr + info.size;
        if (next <= address)
            return 0;
        address = next;
    }
    return 0;
}

static Handle OpenResourceLimit(void)
{
    u64 raw = 0;
    if (R_SUCCEEDED(svcGetInfo(&raw, InfoType_ResourceLimit, INVALID_HANDLE, 0)))
        return (Handle)raw;
    if (R_SUCCEEDED(svcGetInfo(&raw, InfoType_ResourceLimit, CUR_PROCESS_HANDLE, 0)))
        return (Handle)raw;
    return INVALID_HANDLE;
}

static int RoomForOneSession(Handle limit)
{
    s64 used = 0;
    s64 max = 0;
    if (R_FAILED(svcGetResourceLimitCurrentValue(&used, limit, LimitableResource_Sessions)) ||
        R_FAILED(svcGetResourceLimitLimitValue(&max, limit, LimitableResource_Sessions)))
        return 1;
    return used < max;
}

// Handle 0x10801 session-limit exhaustion on NSP forwarders: raise resource limit via SVC 0x7E if hinted,
// or briefly release "sm:" for a single non-sleeping IPC pass and immediately re-initialize it.
static int MakeRoom(int *outSmReleased, int allowReleaseSm)
{
    *outSmReleased = 0;
    Handle limit = OpenResourceLimit();
    if (limit == INVALID_HANDLE)
        return 1;

    int room = RoomForOneSession(limit);
    if (!room && envIsSyscallHinted(SVC_SET_RES_LIMIT)) {
        s64 max = 0;
        if (R_SUCCEEDED(svcGetResourceLimitLimitValue(&max, limit, LimitableResource_Sessions))) {
            Result rc = svcSetResourceLimitLimitValue(limit, LimitableResource_Sessions, (u64)(max + 4));
            if (R_SUCCEEDED(rc)) {
                room = RoomForOneSession(limit);
                if (!g_loggedLimitRaise) {
                    g_loggedLimitRaise = 1;
                    PortSwitchLogInfo("[SaltyNX] Raised process session limit %lld -> %lld",
                                      (long long)max, (long long)(max + 4));
                }
            } else if (!g_loggedLimitRaise) {
                g_loggedLimitRaise = 1;
                PortSwitchLogInfo("[SaltyNX] Failed to raise session limit (rc=0x%X)", rc);
            }
        }
    }

    if (!room && allowReleaseSm) {
        smExit();
        if (RoomForOneSession(limit)) {
            *outSmReleased = 1;
            room = 1;
            if (!g_loggedSmRelease) {
                g_loggedSmRelease = 1;
                PortSwitchLogInfo("[SaltyNX] Temporarily released 'sm:' session to connect");
            }
        } else {
            smInitialize();
        }
    }

    svcCloseHandle(limit);
    return room;
}

static void SeedBlock(NxFpsSharedBlock *b, int reused)
{
    volatile NxFpsSharedBlock *vb = b;
    uint32_t seedTicks = g_lastFps > 0 ? (uint32_t)(g_tickFreq / g_lastFps) : (uint32_t)(g_tickFreq / 60ULL);
    if (seedTicks == 0)
        seedTicks = 320000u;

    // Seed FPSticks[0..9] with non-zero frame durations so Status Monitor never computes "inf"
    if (!reused || vb->FPSticks[0] == 0) {
        for (int i = 0; i < 10; i++)
            vb->FPSticks[i] = seedTicks;
        g_needsRealTickReseed = 1;
    }

    for (int i = 1; i < NXFPS_RES_SLOTS; i++) {
        vb->renderCalls[i].width = 0;
        vb->renderCalls[i].height = 0;
        vb->renderCalls[i].calls = 0;
        vb->viewportCalls[i].width = 0;
        vb->viewportCalls[i].height = 0;
        vb->viewportCalls[i].calls = 0;
    }

    if (g_lastRenderW > 0 && g_lastRenderH > 0) {
        uint16_t calls = g_lastFps > 0 ? (uint16_t)g_lastFps : 1u;
        uint16_t winW = g_lastWindowW > 0 ? g_lastWindowW : g_lastRenderW;
        uint16_t winH = g_lastWindowH > 0 ? g_lastWindowH : g_lastRenderH;
        vb->viewportCalls[0].width = winW;
        vb->viewportCalls[0].height = winH;
        vb->viewportCalls[0].calls = calls;
        vb->renderCalls[0].width = g_lastRenderW;
        vb->renderCalls[0].height = g_lastRenderH;
        vb->renderCalls[0].calls = calls;
    } else if (vb->renderCalls[0].calls == NXFPS_RES_REQUEST) {
        vb->renderCalls[0].calls = 0;
    }

    // Only write our telemetry fields; leave SaltyNX control fields (FPSlocked*, displaySync, etc.) untouched
    vb->FPS = g_lastFps;
    vb->FPSavg = g_lastFpsAvg;
    vb->patchApplied = 0;
    vb->readSpeedPerSecond = 0.0f;
    vb->frameNumber = g_frameNumber;
    vb->API = NXFPS_API_EGL;
    vb->pluginActive = 1;
    __atomic_thread_fence(__ATOMIC_RELEASE);
    vb->MAGIC = NXFPS_MAGIC;
}

// Only once g_block is NULL and no frame uses it
static void ReleaseSharedPage(void)
{
    if (g_ownsShmem) {
        shmemClose(&g_shmem);
        g_ownsShmem = 0;
    }
    g_mapped = 0;
    g_shmemBase = NULL;
    g_shmemBytes = 0;
}

// 1: the block was given up, 0: there was none, -1: a frame was still using it, so it's left as it is
static int GiveUpBlock(void)
{
    NxFpsSharedBlock *b = __atomic_exchange_n(&g_block, (NxFpsSharedBlock *)NULL, __ATOMIC_SEQ_CST);
    if (!b)
        return 0;
    // Let the render thread finish its current frame before clearing/unmapping
    int idle = 0;
    for (int i = 0; i < 50; i++) {
        if (__atomic_load_n(&g_inFrame, __ATOMIC_SEQ_CST) == 0) {
            idle = 1;
            break;
        }
        svcSleepThread(1000000ULL);
    }
    if (!idle)
        return -1;
    volatile NxFpsSharedBlock *vb = b;
    vb->pluginActive = 0;
    vb->FPS = 0;
    vb->FPSavg = 0.0f;
    __atomic_thread_fence(__ATOMIC_RELEASE);
    ReleaseSharedPage();
    return 1;
}

static void ExitHandler(void)
{
    GiveUpBlock();
}

// The overlay's block marked as no longer in use, at the end: osw_linux.cpp's QuitToHome, which runs no atexit handlers,
// and the shutdown screen, which says how it went. GiveUpBlock's result, the first call's however often it's asked
int PortSwitchSaltyNXStop(void)
{
    static bool stopped;
    static int result;
    if (!stopped) {
        stopped = true;
        __atomic_store_n(&g_enabled, 0, __ATOMIC_RELAXED);
        result = GiveUpBlock();
    }
    return result;
}

// The boot screen's (switch_pcb.c): 1 the overlay's block is in use, 0 SaltyNX isn't running or settings.ini has it off,
// -1 still trying
int PortSwitchSaltyNXState(void)
{
    if (__atomic_load_n(&g_block, __ATOMIC_ACQUIRE))
        return 1;
    return __atomic_load_n(&g_enabled, __ATOMIC_RELAXED) ? -1 : 0;
}

static void TryAttachOrConnect(int isInit)
{
    if (g_tickFreq == 0)
        g_tickFreq = armGetSystemTickFreq();
    if (g_firstAttemptTick == 0)
        g_firstAttemptTick = armGetSystemTick();

    uint32_t offset = 0;
    NxFpsSharedBlock *b = NULL;
    int reused = 0;

    // Fast path if page is already mapped: scan without IPC first
    if (g_mapped) {
        b = FindExistingBlock(g_shmemBase, g_shmemBytes, &offset);
        if (b)
            reused = 1;
    }

    Result rcPort = 0;
    Result rcHandle = 0;
    Result rcReserve = 0;
    int portsMissing = 0; // neither port was there in the last pass
    const char *connectedPort = NULL;

    if (!b) {
        int allowReleaseSm = g_attempts >= 3 && (g_attempts < 15 || (g_attempts % 60) == 0);
        int smReleased = 0;
        int hasRoom = MakeRoom(&smReleased, allowReleaseSm);
        int passes = smReleased ? 1 : ((isInit && g_attempts == 0) ? SALTY_INIT_PASSES : 1);
        int done = 0;

        static const char *const kPorts[2] = {"SaltySD", "InjectServ"};

        for (int i = 0; i < passes && !done && hasRoom; i++) {
            int notFound = 0;
            rcPort = 0;
            for (int p = 0; p < 2; p++) {
                const char *portName = kPorts[p];
                Handle session = INVALID_HANDLE;
                Result rc = svcConnectToNamedPort(&session, portName);
                if (R_FAILED(rc)) {
                    // the log's: any other failure tells more than a port that isn't there
                    if (rc == RC_PORT_NOT_FOUND)
                        notFound++;
                    if (rcPort == 0 || rcPort == RC_PORT_NOT_FOUND)
                        rcPort = rc;
                    continue;
                }

                Service srv;
                serviceCreate(&srv, session);

                if (!g_mapped) {
                    Handle shmemHandle = INVALID_HANDLE;
                    rcHandle = serviceDispatch(&srv, SALTY_CMD_SHMEM_HANDLE, .in_send_pid = true,
                                               .out_handle_attrs = {SfOutHandleAttr_HipcCopy},
                                               .out_handles = &shmemHandle);
                    if (R_SUCCEEDED(rcHandle)) {
                        shmemLoadRemote(&g_shmem, shmemHandle, SALTY_SHMEM_SIZE, Perm_Rw);
                        Result rcMap = shmemMap(&g_shmem);
                        if (R_SUCCEEDED(rcMap)) {
                            g_shmemBase = (uint8_t *)shmemGetAddr(&g_shmem);
                            g_shmemBytes = SALTY_SHMEM_SIZE;
                            g_mapped = 1;
                            g_ownsShmem = 1;
                        } else {
                            shmemClose(&g_shmem);
                            rcHandle = rcMap;
                        }
                    }
                }

                if (g_mapped) {
                    done = 1;
                    connectedPort = portName;
                    b = FindExistingBlock(g_shmemBase, g_shmemBytes, &offset);
                    if (b) {
                        reused = 1;
                    } else {
                        uint64_t size = sizeof(NxFpsSharedBlock);
                        uint64_t reserved = 0;
                        rcReserve = serviceDispatchInOut(&srv, SALTY_CMD_RESERVE, size, reserved, .in_send_pid = true);
                        if (R_SUCCEEDED(rcReserve) && reserved >= SALTY_GUARD &&
                            reserved + size <= g_shmemBytes) {
                            offset = (uint32_t)reserved;
                            b = (NxFpsSharedBlock *)(g_shmemBase + offset);
                            memset(b, 0, sizeof(*b));
                            reused = 0;
                        }
                    }
                }

                SaltyEndSession(&srv, session); // always free the single-session port immediately
                if (done)
                    break;
            }
            portsMissing = notFound == 2;
            if (!done && i + 1 < passes)
                svcSleepThread(SALTY_PASS_WAIT_NS);
        }

        if (smReleased)
            smInitialize();

        if (!g_mapped && FindOwnSharedMemory()) {
            b = FindExistingBlock(g_shmemBase, g_shmemBytes, &offset);
            reused = (b != NULL);
            connectedPort = "OwnSharedMem";
        }
    }

    // Neither port is registered: SaltyNX isn't installed, or isn't running. The first attempt has already waited
    // SALTY_INIT_PASSES for it; later (the page was lost, or had no room) a port may be away for a moment
    if (!b && portsMissing) {
        g_portsMissingTries++;
        if (isInit || g_portsMissingTries >= SALTY_MISSING_TRIES) {
            __atomic_store_n(&g_enabled, 0, __ATOMIC_RELAXED);
            ReleaseSharedPage();
            PortSwitchLogInfo("[SaltyNX] Not running (both ports rc=0x%X): overlay reporting off for this session",
                              RC_PORT_NOT_FOUND);
            return;
        }
    } else {
        g_portsMissingTries = 0;
    }

    if (!g_mapped) {
        g_attempts++;
        if (R_FAILED(rcHandle) && !g_loggedNoShmem) {
            g_loggedNoShmem = 1;
            PortSwitchLogInfo("[SaltyNX] Shared memory query/map failed (rc=0x%X); retrying once per second",
                              rcHandle);
        } else if (!g_loggedNoPort) {
            g_loggedNoPort = 1;
            if (rcPort == RC_LIMIT_REACHED)
                PortSwitchLogInfo("[SaltyNX] IPC session limit reached (rc=0x%X); retrying once per second", rcPort);
            else
                PortSwitchLogInfo("[SaltyNX] Ports unavailable (rc=0x%X); retrying once per second", rcPort);
        }
        return;
    }

    if (!b) {
        g_attempts++;
        if (!g_loggedNoRoom) {
            g_loggedNoRoom = 1;
            PortSwitchLogInfo("[SaltyNX] No room in shared page (rc=0x%X); retrying once per second", rcReserve);
        }
        return;
    }

    SeedBlock(b, reused);
    if (!g_atexitRegistered) {
        g_atexitRegistered = 1;
        atexit(ExitHandler);
    }
    __atomic_store_n(&g_block, b, __ATOMIC_RELEASE);
    g_attempts = 0;
    g_loggedMagicLost = 0;

    if (!g_loggedPublished) {
        g_loggedPublished = 1;
        PortSwitchLogInfo(
            "[SaltyNX] NX-FPS block %s via %s at shmem+0x%03X (174B, API=EGL); Status Monitor/Ultrahand ready",
            reused ? "reused" : "reserved", connectedPort ? connectedPort : "shmem", (unsigned)offset);
    }
}

void PortSwitchSaltyNXInit(int enabled)
{
    g_tickFreq = armGetSystemTickFreq();
    g_lastRetryTick = armGetSystemTick();
    __atomic_store_n(&g_enabled, enabled ? 1 : 0, __ATOMIC_RELAXED);

    if (!enabled) {
        PortSwitchLogInfo("[SaltyNX] Overlay reporting disabled (settings.ini SaltyNXOverlay=0)");
        return;
    }
    TryAttachOrConnect(1);
}

static void UpdateBlock(volatile NxFpsSharedBlock *b, int renderW, int renderH, int windowW, int windowH)
{
    if (g_lastSeenBlock != b) {
        g_lastSeenBlock = b;
        g_lastTick = 0;
    }

    uint64_t now = armGetSystemTick();
    if (g_lastTick == 0) {
        g_lastTick = g_windowStart = now;
        g_windowFrames = 0;
    } else {
        uint64_t delta = now - g_lastTick;
        g_lastTick = now;
        if (delta > g_tickFreq) {
            // > 1 s: HOME menu / sleep resume / load stall: clamp and restart averages
            b->FPSticks[g_tickIndex] = (uint32_t)g_tickFreq;
            g_frameAvgTicks = 0.0f;
            g_windowStart = now;
            g_windowFrames = 0;
        } else {
            if (g_needsRealTickReseed && delta > 0) {
                for (int i = 0; i < 10; i++)
                    b->FPSticks[i] = (uint32_t)delta;
                g_needsRealTickReseed = 0;
            } else {
                b->FPSticks[g_tickIndex] = (uint32_t)delta;
            }
            if (delta > 0) {
                g_frameAvgTicks = g_frameAvgTicks > 0.0f ? (9.0f * g_frameAvgTicks + (float)delta) / 10.0f
                                                         : (float)delta;
                float avg = (float)g_tickFreq / g_frameAvgTicks;
                if (avg > NXFPS_FPSAVG_MAX)
                    avg = NXFPS_FPSAVG_MAX;
                b->FPSavg = avg;
                g_lastFpsAvg = avg;
            }
            g_windowFrames++;
            uint64_t elapsed = now - g_windowStart;
            if (elapsed >= g_tickFreq) {
                uint64_t fps = (g_windowFrames * g_tickFreq + elapsed / 2) / elapsed;
                uint8_t clampedFps = (uint8_t)(fps > (uint64_t)NXFPS_FPSAVG_MAX ? (uint64_t)NXFPS_FPSAVG_MAX : fps);
                b->FPS = clampedFps;
                g_lastFps = clampedFps;
                g_windowStart = now;
                g_windowFrames = 0;
            }
        }
        g_tickIndex = (g_tickIndex + 1) % 10;
    }

    b->frameNumber = ++g_frameNumber;
    b->API = NXFPS_API_EGL;

    // Proactively report render & viewport resolutions every frame so Status Monitor shows RES even if opened mid-game
    if (renderW > 0 && renderH > 0) {
        uint16_t calls = b->FPS > 0 ? (uint16_t)b->FPS : 1u;
        uint16_t winW = (uint16_t)(windowW > 0 ? windowW : renderW);
        uint16_t winH = (uint16_t)(windowH > 0 ? windowH : renderH);
        b->viewportCalls[0].width = winW;
        b->viewportCalls[0].height = winH;
        b->viewportCalls[0].calls = calls;
        b->renderCalls[0].width = (uint16_t)renderW;
        b->renderCalls[0].height = (uint16_t)renderH;
        __atomic_thread_fence(__ATOMIC_RELEASE);
        b->renderCalls[0].calls = calls; // overwrites any 0xFFFF request immediately
    }

    b->pluginActive = 1;
}

void PortSwitchSaltyNXFrame(int renderW, int renderH, int windowW, int windowH)
{
    if (!__atomic_load_n(&g_enabled, __ATOMIC_RELAXED))
        return;

    if (renderW > 0 && renderH > 0) {
        g_lastRenderW = (uint16_t)renderW;
        g_lastRenderH = (uint16_t)renderH;
        g_lastWindowW = (uint16_t)(windowW > 0 ? windowW : renderW);
        g_lastWindowH = (uint16_t)(windowH > 0 ? windowH : renderH);
    }

    __atomic_add_fetch(&g_inFrame, 1, __ATOMIC_SEQ_CST);
    NxFpsSharedBlock *b = __atomic_load_n(&g_block, __ATOMIC_ACQUIRE);

    if (!IsValidBlock(b)) {
        if (b != NULL) {
            __atomic_store_n(&g_block, (NxFpsSharedBlock *)NULL, __ATOMIC_RELEASE);
            g_lastTick = 0;
            g_loggedPublished = 0;
            if (!g_loggedMagicLost) {
                g_loggedMagicLost = 1;
                PortSwitchLogInfo("[SaltyNX] Shared block magic lost; re-acquiring");
            }
        }
        uint64_t now = armGetSystemTick();
        if (g_tickFreq == 0)
            g_tickFreq = armGetSystemTickFreq();
        if (now - g_lastRetryTick >= g_tickFreq) {
            g_lastRetryTick = now;
            TryAttachOrConnect(0);
            b = __atomic_load_n(&g_block, __ATOMIC_ACQUIRE);
        }
    }

    if (IsValidBlock(b))
        UpdateBlock(b, renderW, renderH, windowW, windowH);

    __atomic_sub_fetch(&g_inFrame, 1, __ATOMIC_SEQ_CST);
}
#endif
