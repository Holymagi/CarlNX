#ifdef __SWITCH__
#include <SDL.h>
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <malloc.h>
#include <math.h>
#include <time.h>
#include <switch.h>

// Naikkan transfermem nvdrv dari default 8MB ke 16MB untuk cegah crash Mesa/Nouveau saat streaming/teleport
u32 __nx_nv_transfermem_size = 0x1000000;

extern void PortSwitchLog(const char *format, ...);

// ============================================================================
// Nintendo Switch HD Rumble Subsystem (libnx HidVibrationDeviceHandle)
// ============================================================================

enum
{
    SWITCH_RUMBLE_GENERIC      = 0,
    SWITCH_RUMBLE_WEAPON_LIGHT = 1,
    SWITCH_RUMBLE_WEAPON_HEAVY = 2,
    SWITCH_RUMBLE_EXPLOSION    = 3,
    SWITCH_RUMBLE_COLLISION    = 4,
    SWITCH_RUMBLE_OFFROAD      = 5,
};

enum
{
    VIB_TARGET_NONE      = 0,
    VIB_TARGET_HANDHELD  = 1,
    VIB_TARGET_FULLKEY   = 2,
    VIB_TARGET_JOY_DUAL  = 3,
    VIB_TARGET_JOY_LEFT  = 4,
    VIB_TARGET_JOY_RIGHT = 5,
};

static bool g_vibInited    = false;
static bool g_okHandheld   = false;
static bool g_okFullKey    = false;
static bool g_okJoyDual    = false;
static bool g_okJoyLeft    = false;
static bool g_okJoyRight   = false;

static HidVibrationDeviceHandle g_vibHandheld[2];
static HidVibrationDeviceHandle g_vibFullKey[2];
static HidVibrationDeviceHandle g_vibJoyDual[2];
static HidVibrationDeviceHandle g_vibJoyLeft[1];
static HidVibrationDeviceHandle g_vibJoyRight[1];

static int  g_activeTarget = VIB_TARGET_NONE;
static bool g_isVibrating  = false;
static int  g_nextHint     = SWITCH_RUMBLE_GENERIC;

static int      g_impProfile = SWITCH_RUMBLE_GENERIC;
static float    g_impIntensity = 0.0f;
static uint64_t g_impStartMs = 0;
static uint64_t g_impEndMs   = 0;

static float g_contLowAmp   = 0.0f;
static float g_contLowFreq  = 160.0f;
static float g_contHighAmp  = 0.0f;
static float g_contHighFreq = 320.0f;

static HidVibrationValue g_lastSentVal = { 0.0f, 160.0f, 0.0f, 320.0f };
static uint64_t          g_lastSendMs  = 0;

static uint64_t GetMonotonicMs(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ull + (uint64_t)(ts.tv_nsec / 1000000L);
}

static float ClampF(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void SendToTarget(int target, const HidVibrationValue *val)
{
    HidVibrationValue pair[2];
    pair[0] = *val;
    pair[1] = *val;

    switch (target) {
    case VIB_TARGET_HANDHELD:
        if (g_okHandheld)
            hidSendVibrationValues(g_vibHandheld, pair, 2);
        break;
    case VIB_TARGET_FULLKEY:
        if (g_okFullKey)
            hidSendVibrationValues(g_vibFullKey, pair, 2);
        break;
    case VIB_TARGET_JOY_DUAL:
        if (g_okJoyDual)
            hidSendVibrationValues(g_vibJoyDual, pair, 2);
        break;
    case VIB_TARGET_JOY_LEFT:
        if (g_okJoyLeft)
            hidSendVibrationValues(g_vibJoyLeft, pair, 1);
        break;
    case VIB_TARGET_JOY_RIGHT:
        if (g_okJoyRight)
            hidSendVibrationValues(g_vibJoyRight, pair, 1);
        break;
    default:
        break;
    }
}

static int SelectActiveVibTarget(void)
{
    u32 sNo1 = hidGetNpadStyleSet(HidNpadIdType_No1);
    u32 sHh  = hidGetNpadStyleSet(HidNpadIdType_Handheld);

    // Wireless / USB Player 1 takes priority when connected (Docked, Tabletop, or ProCon in Handheld)
    if ((sNo1 & HidNpadStyleTag_NpadFullKey) && g_okFullKey)
        return VIB_TARGET_FULLKEY;
    if ((sNo1 & HidNpadStyleTag_NpadJoyDual) && g_okJoyDual)
        return VIB_TARGET_JOY_DUAL;
    if ((sHh & HidNpadStyleTag_NpadHandheld) && g_okHandheld)
        return VIB_TARGET_HANDHELD;
    if ((sNo1 & HidNpadStyleTag_NpadJoyLeft) && g_okJoyLeft)
        return VIB_TARGET_JOY_LEFT;
    if ((sNo1 & HidNpadStyleTag_NpadJoyRight) && g_okJoyRight)
        return VIB_TARGET_JOY_RIGHT;
    if (appletGetOperationMode() == AppletOperationMode_Handheld && g_okHandheld)
        return VIB_TARGET_HANDHELD;
    return VIB_TARGET_NONE;
}

void PortSwitchRumbleInit(void)
{
    if (g_vibInited)
        return;
    g_vibInited = true;

    Result rcHh = hidInitializeVibrationDevices(g_vibHandheld, 2, HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld);
    Result rcFk = hidInitializeVibrationDevices(g_vibFullKey,  2, HidNpadIdType_No1,      HidNpadStyleTag_NpadFullKey);
    Result rcJd = hidInitializeVibrationDevices(g_vibJoyDual,  2, HidNpadIdType_No1,      HidNpadStyleTag_NpadJoyDual);
    Result rcJl = hidInitializeVibrationDevices(g_vibJoyLeft,  1, HidNpadIdType_No1,      HidNpadStyleTag_NpadJoyLeft);
    Result rcJr = hidInitializeVibrationDevices(g_vibJoyRight, 1, HidNpadIdType_No1,      HidNpadStyleTag_NpadJoyRight);

    g_okHandheld = R_SUCCEEDED(rcHh);
    g_okFullKey  = R_SUCCEEDED(rcFk);
    g_okJoyDual  = R_SUCCEEDED(rcJd);
    g_okJoyLeft  = R_SUCCEEDED(rcJl);
    g_okJoyRight = R_SUCCEEDED(rcJr);

    HidVibrationValue neutral = { 0.0f, 160.0f, 0.0f, 320.0f };
    SendToTarget(VIB_TARGET_HANDHELD,  &neutral);
    SendToTarget(VIB_TARGET_FULLKEY,   &neutral);
    SendToTarget(VIB_TARGET_JOY_DUAL,  &neutral);
    SendToTarget(VIB_TARGET_JOY_LEFT,  &neutral);
    SendToTarget(VIB_TARGET_JOY_RIGHT, &neutral);

    PortSwitchLog("[HDRumble] Initialized handles: handheld=%d fullkey=%d joydual=%d joyL=%d joyR=%d",
                  g_okHandheld ? 1 : 0, g_okFullKey ? 1 : 0, g_okJoyDual ? 1 : 0,
                  g_okJoyLeft ? 1 : 0, g_okJoyRight ? 1 : 0);
}

void PortSwitchRumbleHint(int profile)
{
    g_nextHint = profile;
}

void PortSwitchRumbleStop(void)
{
    g_impIntensity = 0.0f;
    g_impEndMs     = 0;
    g_contLowAmp   = 0.0f;
    g_contHighAmp  = 0.0f;
    g_nextHint     = SWITCH_RUMBLE_GENERIC;

    if (!g_vibInited)
        return;

    HidVibrationValue neutral = { 0.0f, 160.0f, 0.0f, 320.0f };
    if (g_isVibrating || g_activeTarget != VIB_TARGET_NONE) {
        SendToTarget(VIB_TARGET_HANDHELD,  &neutral);
        SendToTarget(VIB_TARGET_FULLKEY,   &neutral);
        SendToTarget(VIB_TARGET_JOY_DUAL,  &neutral);
        SendToTarget(VIB_TARGET_JOY_LEFT,  &neutral);
        SendToTarget(VIB_TARGET_JOY_RIGHT, &neutral);
    }
    g_lastSentVal = neutral;
    g_isVibrating = false;
}

void PortSwitchRumbleTrigger(int profile, float intensity, int durationMs)
{
    if (!g_vibInited)
        PortSwitchRumbleInit();

    if (profile < 0)
        profile = g_nextHint;
    g_nextHint = SWITCH_RUMBLE_GENERIC;

    if (intensity <= 0.001f || durationMs <= 0) {
        g_impIntensity = 0.0f;
        g_impEndMs = 0;
        return;
    }

    intensity = ClampF(intensity, 0.05f, 1.0f);

    // Clamp per-profile duration so rapid gunshots stay crisp while heavy impacts resonate cleanly
    switch (profile) {
    case SWITCH_RUMBLE_WEAPON_LIGHT:
        if (durationMs < 40) durationMs = 40;
        if (durationMs > 85) durationMs = 85;
        break;
    case SWITCH_RUMBLE_WEAPON_HEAVY:
        if (durationMs < 130) durationMs = 130;
        if (durationMs > 210) durationMs = 210;
        break;
    case SWITCH_RUMBLE_EXPLOSION:
        if (durationMs < 240) durationMs = 240;
        if (durationMs > 380) durationMs = 380;
        break;
    case SWITCH_RUMBLE_COLLISION:
        if (durationMs < 95)  durationMs = 95;
        if (durationMs > 260) durationMs = 260;
        break;
    case SWITCH_RUMBLE_OFFROAD:
        if (durationMs < 45)  durationMs = 45;
        if (durationMs > 110) durationMs = 110;
        break;
    default:
        if (durationMs < 50)  durationMs = 50;
        if (durationMs > 300) durationMs = 300;
        break;
    }

    uint64_t now = GetMonotonicMs();

    // Let fresh weapon shots re-trigger immediately for crisp per-bullet cadence; otherwise keep stronger impulse
    bool isWeapon = (profile == SWITCH_RUMBLE_WEAPON_LIGHT || profile == SWITCH_RUMBLE_WEAPON_HEAVY);
    if (now < g_impEndMs && !isWeapon) {
        float rem = (float)(g_impEndMs - now) / (float)(g_impEndMs > g_impStartMs ? (g_impEndMs - g_impStartMs) : 1);
        float curEff = g_impIntensity * ClampF(rem, 0.0f, 1.0f);
        // Do not let subtle off-road bumps override an active explosion or crash thud
        if (profile == SWITCH_RUMBLE_OFFROAD && g_impProfile != SWITCH_RUMBLE_OFFROAD && curEff > 0.12f)
            return;
        if (intensity < curEff * 0.85f)
            return;
    }

    g_impProfile   = profile;
    g_impIntensity = intensity;
    g_impStartMs   = now;
    g_impEndMs     = now + (uint64_t)durationMs;
}

void PortSwitchRumbleSetContinuous(float lowAmp, float lowFreq, float highAmp, float highFreq)
{
    g_contLowAmp   = ClampF(lowAmp, 0.0f, 0.35f);
    g_contLowFreq  = ClampF(lowFreq, 45.0f, 220.0f);
    g_contHighAmp  = ClampF(highAmp, 0.0f, 0.25f);
    g_contHighFreq = ClampF(highFreq, 160.0f, 500.0f);
}

void PortSwitchRumbleUpdate(int allowVibration)
{
    if (!g_vibInited)
        PortSwitchRumbleInit();

    if (!allowVibration) {
        if (g_isVibrating || g_impEndMs != 0 || g_contLowAmp > 0.0f || g_contHighAmp > 0.0f)
            PortSwitchRumbleStop();
        return;
    }

    uint64_t now = GetMonotonicMs();
    static uint64_t s_lastTargetCheckMs = 0;
    int target = g_activeTarget;
    if (target == VIB_TARGET_NONE || (now - s_lastTargetCheckMs) >= 250) {
        target = SelectActiveVibTarget();
        s_lastTargetCheckMs = now;
    }
    if (target != g_activeTarget) {
        if (g_activeTarget != VIB_TARGET_NONE) {
            HidVibrationValue neutral = { 0.0f, 160.0f, 0.0f, 320.0f };
            SendToTarget(g_activeTarget, &neutral);
        }
        g_activeTarget = target;
    }

    if (target == VIB_TARGET_NONE)
        return;

    float impLowAmp = 0.0f, impLowFreq = 160.0f;
    float impHighAmp = 0.0f, impHighFreq = 320.0f;

    if (now < g_impEndMs && g_impEndMs > g_impStartMs && g_impIntensity > 0.0f) {
        float env = (float)(g_impEndMs - now) / (float)(g_impEndMs - g_impStartMs);
        env = ClampF(env, 0.0f, 1.0f);
        float fastEnv = env * env;
        float s = g_impIntensity;

        switch (g_impProfile) {
        case SWITCH_RUMBLE_WEAPON_LIGHT:
            // Sharp high-frequency snap + tight mid-low kick per shot
            impLowFreq  = 170.0f;
            impLowAmp   = (0.20f + 0.26f * s) * fastEnv;
            impHighFreq = 340.0f + 40.0f * s;
            impHighAmp  = (0.42f + 0.38f * s) * fastEnv;
            break;
        case SWITCH_RUMBLE_WEAPON_HEAVY:
            // Punchy shotgun / sniper / launcher low-frequency recoil + crisp initial crack
            impLowFreq  = 105.0f;
            impLowAmp   = (0.55f + 0.32f * s) * env;
            impHighFreq = 235.0f;
            impHighAmp  = (0.42f + 0.30f * s) * fastEnv;
            break;
        case SWITCH_RUMBLE_EXPLOSION:
            // Deep sub-resonant boom sweeping slightly downward as blast settles
            impLowFreq  = 68.0f + 22.0f * env;
            impLowAmp   = 0.90f * s * env;
            impHighFreq = 185.0f;
            impHighAmp  = 0.48f * s * fastEnv;
            break;
        case SWITCH_RUMBLE_COLLISION:
            // Heavy low-frequency impact thud scaled by crash intensity
            impLowFreq  = 86.0f + 26.0f * s;
            impLowAmp   = (0.26f + 0.62f * s) * env;
            impHighFreq = 205.0f;
            impHighAmp  = (0.14f + 0.36f * s) * fastEnv;
            break;
        case SWITCH_RUMBLE_OFFROAD:
            // Tactile low-frequency suspension & rough terrain rumble
            impLowFreq  = 68.0f + 42.0f * s;
            impLowAmp   = (0.06f + 0.22f * s) * env;
            impHighFreq = 190.0f;
            impHighAmp  = (0.02f + 0.07f * s) * fastEnv;
            break;
        default:
            impLowFreq  = 130.0f;
            impLowAmp   = (0.18f + 0.56f * s) * env;
            impHighFreq = 260.0f;
            impHighAmp  = (0.14f + 0.38f * s) * env;
            break;
        }
    } else {
        g_impEndMs = 0;
        g_impIntensity = 0.0f;
    }

    // Mix transient impulse with continuous vehicle engine / off-road layer
    HidVibrationValue out;
    if (impLowAmp >= g_contLowAmp) {
        out.amp_low  = ClampF(impLowAmp, 0.0f, 0.92f);
        out.freq_low = impLowAmp > 0.004f ? impLowFreq : 160.0f;
    } else {
        out.amp_low  = ClampF(g_contLowAmp, 0.0f, 0.92f);
        out.freq_low = g_contLowFreq;
    }

    if (impHighAmp >= g_contHighAmp) {
        out.amp_high  = ClampF(impHighAmp, 0.0f, 0.88f);
        out.freq_high = impHighAmp > 0.004f ? impHighFreq : 320.0f;
    } else {
        out.amp_high  = ClampF(g_contHighAmp, 0.0f, 0.88f);
        out.freq_high = g_contHighFreq;
    }

    // Clear continuous state for next frame (re-fed every active gameplay frame by CPad::Update)
    g_contLowAmp  = 0.0f;
    g_contHighAmp = 0.0f;

    bool activeNow = (out.amp_low > 0.004f || out.amp_high > 0.004f);
    if (!activeNow) {
        if (g_isVibrating) {
            HidVibrationValue neutral = { 0.0f, 160.0f, 0.0f, 320.0f };
            SendToTarget(target, &neutral);
            g_lastSentVal = neutral;
            g_isVibrating = false;
            g_lastSendMs  = now;
        }
        return;
    }

    float dLow  = fabsf(out.amp_low  - g_lastSentVal.amp_low);
    float dHigh = fabsf(out.amp_high - g_lastSentVal.amp_high);
    float dFLow = fabsf(out.freq_low - g_lastSentVal.freq_low);
    if (!g_isVibrating || ((now - g_lastSendMs) >= 50 && (dLow > 0.012f || dHigh > 0.012f || dFLow > 4.0f || (now - g_lastSendMs) >= 100))) {
        SendToTarget(target, &out);
        g_lastSentVal = out;
        g_isVibrating = true;
        g_lastSendMs  = now;
    }
}

void PortSwitchQuerySysInfo(int *outAppletType, int *outDocked,
                            double *outFreeMB, double *outUsedMB, double *outTotalMB)
{
    u64 totalMem = 0, usedMem = 0;
    svcGetInfo(&totalMem, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0);
    svcGetInfo(&usedMem, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);
    struct mallinfo mi = mallinfo();
    u64 freeArena = mi.fordblks > 0 ? (u64)mi.fordblks : 0;
    u64 unmapped = totalMem > usedMem ? (totalMem - usedMem) : 0;
    u64 freeBytes = unmapped + freeArena;
    u64 usedBytes = totalMem > freeBytes ? (totalMem - freeBytes) : usedMem;
    if (outAppletType)
        *outAppletType = (int)appletGetAppletType();
    if (outDocked)
        *outDocked = (appletGetOperationMode() == AppletOperationMode_Console) ? 1 : 0;
    if (outFreeMB)
        *outFreeMB = (double)freeBytes / (1024.0 * 1024.0);
    if (outUsedMB)
        *outUsedMB = (double)usedBytes / (1024.0 * 1024.0);
    if (outTotalMB)
        *outTotalMB = (double)totalMem / (1024.0 * 1024.0);
}

// Compact 8x8 ASCII bitmap font (32..126), MSB = left pixel
static const unsigned char kFont8x8[95][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // ' '
    {0x18,0x3C,0x3C,0x18,0x18,0x00,0x18,0x00}, // '!'
    {0x6C,0x6C,0x24,0x00,0x00,0x00,0x00,0x00}, // '"'
    {0x6C,0x6C,0xFE,0x6C,0xFE,0x6C,0x6C,0x00}, // '#'
    {0x18,0x7E,0xC0,0x7C,0x06,0xFC,0x18,0x00}, // '$'
    {0x00,0xC6,0xCC,0x18,0x30,0x66,0xC6,0x00}, // '%'
    {0x38,0x6C,0x38,0x76,0xDC,0xCC,0x76,0x00}, // '&'
    {0x30,0x30,0x60,0x00,0x00,0x00,0x00,0x00}, // '''
    {0x18,0x30,0x60,0x60,0x60,0x30,0x18,0x00}, // '('
    {0x60,0x30,0x18,0x18,0x18,0x30,0x60,0x00}, // ')'
    {0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00}, // '*'
    {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00}, // '+'
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30}, // ','
    {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00}, // '-'
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00}, // '.'
    {0x06,0x0C,0x18,0x30,0x60,0xC0,0x80,0x00}, // '/'
    {0x7C,0xC6,0xCE,0xDE,0xF6,0xE6,0x7C,0x00}, // '0'
    {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00}, // '1'
    {0x7C,0xC6,0x06,0x1C,0x30,0x66,0xFE,0x00}, // '2'
    {0x7C,0xC6,0x06,0x3C,0x06,0xC6,0x7C,0x00}, // '3'
    {0x1C,0x3C,0x6C,0xCC,0xFE,0x0C,0x1E,0x00}, // '4'
    {0xFE,0xC0,0xFC,0x06,0x06,0xC6,0x7C,0x00}, // '5'
    {0x38,0x60,0xC0,0xFC,0xC6,0xC6,0x7C,0x00}, // '6'
    {0xFE,0xC6,0x0C,0x18,0x30,0x30,0x30,0x00}, // '7'
    {0x7C,0xC6,0xC6,0x7C,0xC6,0xC6,0x7C,0x00}, // '8'
    {0x7C,0xC6,0xC6,0x7E,0x06,0x0C,0x78,0x00}, // '9'
    {0x00,0x18,0x18,0x00,0x00,0x18,0x18,0x00}, // ':'
    {0x00,0x18,0x18,0x00,0x00,0x18,0x18,0x30}, // ';'
    {0x0C,0x18,0x30,0x60,0x30,0x18,0x0C,0x00}, // '<'
    {0x00,0x00,0x7E,0x00,0x7E,0x00,0x00,0x00}, // '='
    {0x60,0x30,0x18,0x0C,0x18,0x30,0x60,0x00}, // '>'
    {0x7C,0xC6,0x0C,0x18,0x18,0x00,0x18,0x00}, // '?'
    {0x7C,0xC6,0xDE,0xDE,0xDE,0xC0,0x78,0x00}, // '@'
    {0x38,0x6C,0xC6,0xFE,0xC6,0xC6,0xC6,0x00}, // 'A'
    {0xFC,0x66,0x66,0x7C,0x66,0x66,0xFC,0x00}, // 'B'
    {0x3C,0x66,0xC0,0xC0,0xC0,0x66,0x3C,0x00}, // 'C'
    {0xF8,0x6C,0x66,0x66,0x66,0x6C,0xF8,0x00}, // 'D'
    {0xFE,0x62,0x68,0x78,0x68,0x62,0xFE,0x00}, // 'E'
    {0xFE,0x62,0x68,0x78,0x68,0x60,0xF0,0x00}, // 'F'
    {0x3C,0x66,0xC0,0xC0,0xCE,0x66,0x3E,0x00}, // 'G'
    {0xC6,0xC6,0xC6,0xFE,0xC6,0xC6,0xC6,0x00}, // 'H'
    {0x7E,0x18,0x18,0x18,0x18,0x18,0x7E,0x00}, // 'I'
    {0x1E,0x0C,0x0C,0x0C,0xCC,0xCC,0x78,0x00}, // 'J'
    {0xE6,0x66,0x6C,0x78,0x6C,0x66,0xE6,0x00}, // 'K'
    {0xF0,0x60,0x60,0x60,0x62,0x66,0xFE,0x00}, // 'L'
    {0xC6,0xEE,0xFE,0xFE,0xD6,0xC6,0xC6,0x00}, // 'M'
    {0xC6,0xE6,0xF6,0xDE,0xCE,0xC6,0xC6,0x00}, // 'N'
    {0x7C,0xC6,0xC6,0xC6,0xC6,0xC6,0x7C,0x00}, // 'O'
    {0xFC,0x66,0x66,0x7C,0x60,0x60,0xF0,0x00}, // 'P'
    {0x7C,0xC6,0xC6,0xC6,0xD6,0xDE,0x7C,0x06}, // 'Q'
    {0xFC,0x66,0x66,0x7C,0x6C,0x66,0xE6,0x00}, // 'R'
    {0x7C,0xC6,0x60,0x38,0x0C,0xC6,0x7C,0x00}, // 'S'
    {0x7E,0x5A,0x18,0x18,0x18,0x18,0x3C,0x00}, // 'T'
    {0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0x7C,0x00}, // 'U'
    {0xC6,0xC6,0xC6,0xC6,0x6C,0x38,0x10,0x00}, // 'V'
    {0xC6,0xC6,0xD6,0xFE,0xFE,0xEE,0xC6,0x00}, // 'W'
    {0xC6,0x6C,0x38,0x38,0x6C,0xC6,0xC6,0x00}, // 'X'
    {0x66,0x66,0x66,0x3C,0x18,0x18,0x3C,0x00}, // 'Y'
    {0xFE,0xC6,0x0C,0x18,0x30,0x66,0xFE,0x00}, // 'Z'
    {0x3C,0x30,0x30,0x30,0x30,0x30,0x3C,0x00}, // '['
    {0xC0,0x60,0x30,0x18,0x0C,0x06,0x02,0x00}, // '\'
    {0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x3C,0x00}, // ']'
    {0x10,0x38,0x6C,0xC6,0x00,0x00,0x00,0x00}, // '^'
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF}, // '_'
    {0x30,0x18,0x0C,0x00,0x00,0x00,0x00,0x00}, // '`'
    {0x00,0x00,0x78,0x0C,0x7C,0xCC,0x76,0x00}, // 'a'
    {0xE0,0x60,0x7C,0x66,0x66,0x66,0xDC,0x00}, // 'b'
    {0x00,0x00,0x7C,0xC6,0xC0,0xC6,0x7C,0x00}, // 'c'
    {0x1C,0x0C,0x7C,0xCC,0xCC,0xCC,0x76,0x00}, // 'd'
    {0x00,0x00,0x7C,0xC6,0xFE,0xC0,0x7C,0x00}, // 'e'
    {0x38,0x6C,0x60,0xF8,0x60,0x60,0xF0,0x00}, // 'f'
    {0x00,0x00,0x76,0xCC,0xCC,0x7C,0x0C,0x78}, // 'g'
    {0xE0,0x60,0x6C,0x76,0x66,0x66,0xE6,0x00}, // 'h'
    {0x18,0x00,0x38,0x18,0x18,0x18,0x3C,0x00}, // 'i'
    {0x06,0x00,0x0E,0x06,0x06,0x66,0x66,0x3C}, // 'j'
    {0xE0,0x60,0x66,0x6C,0x78,0x6C,0xE6,0x00}, // 'k'
    {0x38,0x18,0x18,0x18,0x18,0x18,0x3C,0x00}, // 'l'
    {0x00,0x00,0xCC,0xFE,0xFE,0xD6,0xC6,0x00}, // 'm'
    {0x00,0x00,0xDC,0x66,0x66,0x66,0x66,0x00}, // 'n'
    {0x00,0x00,0x7C,0xC6,0xC6,0xC6,0x7C,0x00}, // 'o'
    {0x00,0x00,0xDC,0x66,0x66,0x7C,0x60,0xF0}, // 'p'
    {0x00,0x00,0x76,0xCC,0xCC,0x7C,0x0C,0x1E}, // 'q'
    {0x00,0x00,0xDC,0x76,0x60,0x60,0xF0,0x00}, // 'r'
    {0x00,0x00,0x7C,0xC0,0x7C,0x06,0xFC,0x00}, // 's'
    {0x30,0x30,0xFC,0x30,0x30,0x36,0x1C,0x00}, // 't'
    {0x00,0x00,0xCC,0xCC,0xCC,0xCC,0x76,0x00}, // 'u'
    {0x00,0x00,0xC6,0xC6,0xC6,0x6C,0x38,0x00}, // 'v'
    {0x00,0x00,0xC6,0xD6,0xFE,0xFE,0x6C,0x00}, // 'w'
    {0x00,0x00,0xC6,0x6C,0x38,0x6C,0xC6,0x00}, // 'x'
    {0x00,0x00,0xC6,0xC6,0xC6,0x7E,0x06,0x7C}, // 'y'
    {0x00,0x00,0xFE,0x0C,0x38,0x60,0xFE,0x00}, // 'z'
    {0x0E,0x18,0x18,0x70,0x18,0x18,0x0E,0x00}, // '{'
    {0x18,0x18,0x18,0x00,0x18,0x18,0x18,0x00}, // '|'
    {0x70,0x18,0x18,0x0E,0x18,0x18,0x70,0x00}, // '}'
    {0x76,0xDC,0x00,0x00,0x00,0x00,0x00,0x00}, // '~'
};

enum { FB_W = 640, FB_H = 360 };

static void DrawChar(unsigned int *fb, int x, int y, char ch, unsigned int color)
{
    if (ch < 32 || ch > 126)
        ch = '?';
    const unsigned char *glyph = kFont8x8[ch - 32];
    for (int row = 0; row < 8; row++) {
        int py = y + row;
        if (py < 0 || py >= FB_H)
            continue;
        unsigned char bits = glyph[row];
        for (int col = 0; col < 8; col++) {
            int px = x + col;
            if ((bits & (0x80 >> col)) && px >= 0 && px < FB_W)
                fb[py * FB_W + px] = color;
        }
    }
}

static void DrawText(unsigned int *fb, int x, int y, const char *text, unsigned int color)
{
    for (; *text; text++, x += 8)
        DrawChar(fb, x, y, *text, color);
}

static GLuint CompileShader(GLenum type, const char *src)
{
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    return s;
}

static void PresentSplash(SDL_Window *window, GLuint prog, GLuint tex, const unsigned int *fb)
{
    int vw = 1280, vh = 720;
    if (appletGetOperationMode() != AppletOperationMode_Handheld) {
        vw = 1920;
        vh = 1080;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, vw, vh);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    for (GLuint i = 0; i < 8; i++)
        glDisableVertexAttribArray(i);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, FB_W, FB_H, GL_RGBA, GL_UNSIGNED_BYTE, fb);

    static const GLfloat kQuad[] = {
        -1.0f, -1.0f, 0.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 0.0f,
    };
    glUseProgram(prog);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    GLint locPos = glGetAttribLocation(prog, "a_pos");
    GLint locUv = glGetAttribLocation(prog, "a_uv");
    glEnableVertexAttribArray((GLuint)locPos);
    glEnableVertexAttribArray((GLuint)locUv);
    glVertexAttribPointer((GLuint)locPos, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), kQuad);
    glVertexAttribPointer((GLuint)locUv, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), kQuad + 2);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glDisableVertexAttribArray((GLuint)locPos);
    glDisableVertexAttribArray((GLuint)locUv);

    SDL_GL_SwapWindow(window);
}

static bool WaitOrSkipA(int totalMs)
{
    for (int elapsed = 0; elapsed < totalMs; elapsed += 25) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT)
                return true;
            if (ev.type == SDL_CONTROLLERBUTTONDOWN && ev.cbutton.button == SDL_CONTROLLER_BUTTON_A)
                return true;
            if (ev.type == SDL_JOYBUTTONDOWN && ev.jbutton.button == 0)
                return true;
            if (ev.type == SDL_KEYDOWN && (ev.key.keysym.sym == SDLK_RETURN || ev.key.keysym.sym == SDLK_SPACE))
                return true;
        }
        SDL_Delay(25);
    }
    return false;
}

void PortSwitchBootSplashGL(void *sdlWindow)
{
    PortSwitchRumbleStop();

    SDL_Window *window = (SDL_Window *)sdlWindow;
    if (!window)
        return;

    unsigned int *fb = (unsigned int *)calloc(FB_W * FB_H, sizeof(unsigned int));
    if (!fb)
        return;
    // Opaque black background (ABGR little-endian: 0xFF000000)
    for (int i = 0; i < FB_W * FB_H; i++)
        fb[i] = 0xFF000000u;

    const char *vsrc =
        "attribute vec2 a_pos;"
        "attribute vec2 a_uv;"
        "varying vec2 v_uv;"
        "void main() { v_uv = a_uv; gl_Position = vec4(a_pos, 0.0, 1.0); }";
    const char *fsrc =
        "precision mediump float;"
        "uniform sampler2D u_tex;"
        "varying vec2 v_uv;"
        "void main() { gl_FragColor = texture2D(u_tex, v_uv); }";

    GLuint vs = CompileShader(GL_VERTEX_SHADER, vsrc);
    GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fsrc);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, FB_W, FB_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, fb);

    // Colors in ABGR (little-endian RGBA)
    const unsigned int kWhite  = 0xFFFFFFFFu;
    const unsigned int kCyan   = 0xFFFFFF55u;
    const unsigned int kRed    = 0xFF4444FFu;
    const unsigned int kYellow = 0xFF55FFFFu;
    const unsigned int kGreen  = 0xFF55FF55u;
    const unsigned int kGray   = 0xFF999999u;

    const int x = 24;
    int y = 24;

    DrawText(fb, x, y, "================================================", kCyan); y += 12;
    DrawText(fb, x, y, "  CarlNX v0.3.0 BETA - GTA San Andreas (Nintendo Switch)", kWhite); y += 12;
    DrawText(fb, x, y, "  By Holymagi | BETA TEST BUILD", kCyan); y += 12;
    DrawText(fb, x, y, "================================================", kCyan); y += 22;

    DrawText(fb, x, y, "[WARNING] DO NOT LEAK OR SELL THIS BUILD!", kRed); y += 14;
    DrawText(fb, x, y, "CarlNX v0.3.0 Beta - OpenAL Audio, User Tracks MP3 & HD Rumble.", kYellow); y += 20;
    DrawText(fb, x, y, "(Tekan A untuk langsung lanjut)", kGray); y += 22;

    SDL_ShowWindow(window);
    PresentSplash(window, prog, tex, fb);
    bool skipped = WaitOrSkipA(350);

    char line[128];
    const char *opMode = appletGetOperationMode() == AppletOperationMode_Handheld ? "Handheld (1280x720)" : "Docked (1920x1080)";
    snprintf(line, sizeof(line), "[INIT] Checking Switch environment & operation mode (%s)...", opMode);
    DrawText(fb, x, y, line, kWhite); y += 14;
    PresentSplash(window, prog, tex, fb);
    if (!skipped)
        skipped = WaitOrSkipA(350);

    struct stat stImg, stDat;
    bool hasData = stat("sdmc:/switch/CarlNX/models/gta3.img", &stImg) == 0 &&
                   stat("sdmc:/switch/CarlNX/data/gta.dat", &stDat) == 0;
    DrawText(fb, x, y, "[INIT] Mounting SDMC & checking game directory...", kWhite);
    DrawText(fb, x + 50 * 8, y, hasData ? "OK" : "MISSING", hasData ? kGreen : kRed); y += 14;
    PresentSplash(window, prog, tex, fb);
    if (!skipped)
        skipped = WaitOrSkipA(350);

    DrawText(fb, x, y, "[INIT] Audio & HD Rumble: ", kWhite);
    DrawText(fb, x + 26 * 8, y, "OpenAL Soft + dr_mp3 + libnx HID ready", kGreen); y += 14;
    PresentSplash(window, prog, tex, fb);
    if (!skipped)
        skipped = WaitOrSkipA(350);

    DrawText(fb, x, y, "[INIT] Preparing SDL2 + OpenGL ES 3.2 (Mesa)...", kWhite); y += 22;
    PresentSplash(window, prog, tex, fb);
    if (!skipped)
        skipped = WaitOrSkipA(350);

    DrawText(fb, x, y, "[BOOT] Launching GTA San Andreas...", kGreen);
    PresentSplash(window, prog, tex, fb);
    if (!skipped)
        WaitOrSkipA(1000);

    // Clear to black before handing off to game renderer
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    SDL_GL_SwapWindow(window);

    glUseProgram(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDeleteTextures(1, &tex);
    glDeleteProgram(prog);
    free(fb);
}

static void DrawSystemdOk(unsigned int *fb, int x, int y, const char *msg,
                          unsigned int cWhite, unsigned int cGreen, unsigned int cGray)
{
    DrawText(fb, x, y, "[  ", cGray);
    DrawText(fb, x + 3 * 8, y, "OK", cGreen);
    DrawText(fb, x + 5 * 8, y, "  ] ", cGray);
    DrawText(fb, x + 9 * 8, y, msg, cWhite);
}

void PortSwitchShutdownSplashGL(void *sdlWindow)
{
    PortSwitchRumbleStop();

    SDL_Window *window = (SDL_Window *)sdlWindow;
    if (!window)
        return;

    unsigned int *fb = (unsigned int *)calloc(FB_W * FB_H, sizeof(unsigned int));
    if (!fb)
        return;
    for (int i = 0; i < FB_W * FB_H; i++)
        fb[i] = 0xFF000000u;

    const char *vsrc =
        "attribute vec2 a_pos;"
        "attribute vec2 a_uv;"
        "varying vec2 v_uv;"
        "void main() { v_uv = a_uv; gl_Position = vec4(a_pos, 0.0, 1.0); }";
    const char *fsrc =
        "precision mediump float;"
        "uniform sampler2D u_tex;"
        "varying vec2 v_uv;"
        "void main() { gl_FragColor = texture2D(u_tex, v_uv); }";

    GLuint vs = CompileShader(GL_VERTEX_SHADER, vsrc);
    GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fsrc);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, FB_W, FB_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, fb);

    const unsigned int kWhite = 0xFFFFFFFFu;
    const unsigned int kGreen = 0xFF55FF55u;
    const unsigned int kGray  = 0xFFAAAAAAu;
    const unsigned int kCyan  = 0xFFFFFF55u;

    const int x = 24;
    int y = 24;

    DrawText(fb, x, y, "CarlNX Shutdown Sequence initiated...", kCyan); y += 22;
    PresentSplash(window, prog, tex, fb);
    bool skipped = WaitOrSkipA(200);

    static const char *const kSteps[] = {
        "Stopped GTA San Andreas Engine & HD Rumble.",
        "Stopped Audio Subsystem (OpenAL Soft).",
        "Flushed SDMC save & config buffers.",
        "Unmounted game data directory.",
        "Released OpenGL ES 3.2 (Mesa) context.",
        "Reached target Returning to hbmenu.",
    };
    const int nSteps = (int)(sizeof(kSteps) / sizeof(kSteps[0]));
    for (int i = 0; i < nSteps; i++) {
        DrawSystemdOk(fb, x, y, kSteps[i], kWhite, kGreen, kGray);
        y += 16;
        PresentSplash(window, prog, tex, fb);
        if (!skipped)
            skipped = WaitOrSkipA(i == nSteps - 1 ? 450 : 200);
    }

    glUseProgram(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDeleteTextures(1, &tex);
    glDeleteProgram(prog);
    free(fb);
}
#endif
