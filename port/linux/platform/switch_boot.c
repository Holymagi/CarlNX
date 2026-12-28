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

#ifndef GTASA_NRO_VERSION_STR
#ifdef GTASA_NRO_VERSION
#define GTASA_NRO_VERSION_STR GTASA_NRO_VERSION
#else
#define GTASA_NRO_VERSION_STR "0.9.0"
#endif
#endif

extern void PortSwitchLog(const char *format, ...);
extern void PortSwitchLogInfo(const char *format, ...);
extern void PortSwitchDiagCaptureStderr(void);
extern unsigned char *PortSwitchDecodeSplashRGBA(int splashId, int *outWidth, int *outHeight);
extern void PortSwitchFreeSplashRGBA(unsigned char *pixels);

static SDL_Window *g_switchMainWindow = NULL;

// ============================================================================
// Nintendo Switch HD Rumble Subsystem (libnx HidVibrationDeviceHandle), v0.9.0. Main thread only
//
// Two pulses may play at once, one of each kind (a shot and an explosion), over the engine's and a passing train's
// steady layers. Each frame the louder of them has each band of each side, and one hidSendVibrationValues sends the
// result, only when it changed
// ============================================================================

// platform.h's PortSwitchRumbleProfile
enum
{
    SWITCH_RUMBLE_GENERIC      = 0,
    SWITCH_RUMBLE_WEAPON_LIGHT = 1,
    SWITCH_RUMBLE_WEAPON_HEAVY = 2,
    SWITCH_RUMBLE_EXPLOSION    = 3,
    SWITCH_RUMBLE_COLLISION    = 4,
    SWITCH_RUMBLE_OFFROAD      = 5,
    SWITCH_RUMBLE_SURFACE      = 6,
    SWITCH_RUMBLE_MELEE        = 7,
    SWITCH_RUMBLE_PREVIEW      = 8,
    NUM_RUMBLE_PROFILES
};

enum
{
    PULSE_KICK  = 0,  // shots, blows
    PULSE_THUMP = 1,  // explosions, crashes, the road
    NUM_PULSES
};

typedef struct
{
    float lowFreq, lowFreqEnd;  // Hz, at the pulse's start and end
    float lowAmp;               // at intensity 1, 100% strength
    float highFreq;
    float highAmp;
    float floor;                // what's left of the amplitudes at intensity 0
    int   minMs, maxMs;         // the length at intensity 0 and 1 (the generic one's is the caller's, between them)
    int   attackMs;             // to full, from RUMBLE_ATTACK_START; 0 at once
    int   pulse;
} RumbleProfile;

// ---- all of the tuning on hardware is here ----
static const RumbleProfile kRumbleProfiles[NUM_RUMBLE_PROFILES] = {
    //  low Hz           amp    high Hz amp    floor   ms        attack
    { 130.0f, 130.0f, 0.55f, 260.0f, 0.35f, 0.25f,  50, 450,  0, PULSE_KICK  },  // GENERIC
    { 150.0f, 150.0f, 0.25f, 310.0f, 0.55f, 0.50f,  55,  70,  0, PULSE_KICK  },  // WEAPON_LIGHT
    { 125.0f, 125.0f, 0.70f, 250.0f, 0.65f, 0.50f, 130, 180,  0, PULSE_KICK  },  // WEAPON_HEAVY
    {  90.0f,  75.0f, 0.95f, 190.0f, 0.45f, 0.10f, 350, 500, 25, PULSE_THUMP },  // EXPLOSION
    {  95.0f,  95.0f, 0.80f, 210.0f, 0.40f, 0.15f, 150, 280,  0, PULSE_THUMP },  // COLLISION
    {  90.0f,  90.0f, 0.15f, 190.0f, 0.05f, 0.25f,  45, 110,  0, PULSE_THUMP },  // OFFROAD: a kerb, a landing
    {  85.0f,  85.0f, 0.06f, 190.0f, 0.01f, 0.25f,  60,  60,  0, PULSE_THUMP },  // SURFACE: again every frame on it
    { 140.0f, 140.0f, 0.40f, 270.0f, 0.50f, 0.30f,  70, 110,  0, PULSE_KICK  },  // MELEE
    { 150.0f, 150.0f, 0.45f, 300.0f, 0.60f, 1.00f,  80,  80,  0, PULSE_KICK  },  // PREVIEW: the menu's test
};

#define RUMBLE_ATTACK_START   0.6f
#define RUMBLE_ENGINE_MAX     0.06f    // the engine's low band, with its high band half of that at most
#define RUMBLE_TRAIN_LOW_AMP  0.35f
#define RUMBLE_TRAIN_LOW_HZ   80.0f
#define RUMBLE_TRAIN_HIGH_AMP 0.12f
#define RUMBLE_TRAIN_HIGH_HZ  185.0f
#define RUMBLE_STEADY_MS      80.0f    // the steady layers take about this long to follow a change
#define RUMBLE_PAN_CUT        0.35f    // what the far side loses with the source right at one side
#define RUMBLE_CAP_KNEE       0.5f     // the controllers' limits leave what's under it alone
#define RUMBLE_SILENT         0.004f
#define RUMBLE_MIN_SEND_MS    8        // UpdatePads may run twice in a frame
#define RUMBLE_REFRESH_MS     250      // an unchanged value is sent again
#define RUMBLE_GAP_MS         1000     // no update for longer: the game was away, or loading

enum
{
    VIB_TARGET_NONE      = 0,
    VIB_TARGET_HANDHELD  = 1,
    VIB_TARGET_FULLKEY   = 2,
    VIB_TARGET_JOY_DUAL  = 3,
    VIB_TARGET_JOY_LEFT  = 4,
    VIB_TARGET_JOY_RIGHT = 5,
    NUM_VIB_TARGETS
};

typedef struct
{
    const char              *name;
    HidNpadIdType            id;
    HidNpadStyleTag          style;
    int                      count;  // of handles: left and right, or a Joy-Con on its own
    float                    cap;    // the most it gets: a Joy-Con's rail rattles above
    bool                     ok;
    HidVibrationDeviceHandle handles[2];
} RumbleTarget;

static RumbleTarget g_vib[NUM_VIB_TARGETS] = {
    { "none",                HidNpadIdType_No1,      (HidNpadStyleTag)0,           0, 0.0f,  false, {{0}} },
    { "handheld",            HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld, 2, 0.78f, false, {{0}} },
    { "Pro Controller",      HidNpadIdType_No1,      HidNpadStyleTag_NpadFullKey,  2, 0.95f, false, {{0}} },
    { "dual Joy-Con",        HidNpadIdType_No1,      HidNpadStyleTag_NpadJoyDual,  2, 0.85f, false, {{0}} },
    { "left Joy-Con alone",  HidNpadIdType_No1,      HidNpadStyleTag_NpadJoyLeft,  1, 0.85f, false, {{0}} },
    { "right Joy-Con alone", HidNpadIdType_No1,      HidNpadStyleTag_NpadJoyRight, 1, 0.85f, false, {{0}} },
};

typedef struct
{
    int      profile;
    float    intensity;   // 0: none
    float    pan;         // -1 left to 1 right
    int      durationMs;
    bool     started;     // startMs is set by the first update that sends it, so that none misses its peak
    uint64_t startMs;
} RumblePulse;

static const HidVibrationValue kNeutral = { 0.0f, 160.0f, 0.0f, 320.0f };

static bool        g_vibInited    = false;
static int         g_activeTarget = VIB_TARGET_NONE;
static int         g_nextHint     = SWITCH_RUMBLE_GENERIC;
static float       g_strength     = 0.75f;
static RumblePulse g_pulses[NUM_PULSES];

// the steady layers: what this frame asks for, and what they are at
static HidVibrationValue g_engineWanted = { 0.0f, 80.0f, 0.0f, 190.0f };
static HidVibrationValue g_engine       = { 0.0f, 80.0f, 0.0f, 190.0f };
static float             g_trainWanted = 0.0f, g_trainWantedPan = 0.0f;
static float             g_train = 0.0f, g_trainPan = 0.0f;

static bool              g_isVibrating = false;  // the last value sent isn't neutral
static bool              g_zeroAgain   = false;  // neutral is sent a second time, and then nothing more
static HidVibrationValue g_lastSent[2];
static uint64_t          g_lastSendMs   = 0;
static uint64_t          g_lastUpdateMs = 0;
static bool              g_wasAway      = false;  // OnAppletMessage: the next update starts from nothing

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

static void SendToTarget(int target, const HidVibrationValue *leftRight)
{
    if (target != VIB_TARGET_NONE && g_vib[target].ok)
        hidSendVibrationValues(g_vib[target].handles, leftRight, g_vib[target].count);
}

static void SendNeutral(int target)
{
    HidVibrationValue pair[2];
    pair[0] = pair[1] = kNeutral;
    SendToTarget(target, pair);
}

static void InitTarget(int target)
{
    RumbleTarget *t = &g_vib[target];
    if (target != VIB_TARGET_NONE)
        t->ok = R_SUCCEEDED(hidInitializeVibrationDevices(t->handles, t->count, t->id, t->style));
}

// Asked every frame: the styles are read from the shared memory, with no call to the system
static int SelectActiveVibTarget(void)
{
    const u32 sNo1 = hidGetNpadStyleSet(HidNpadIdType_No1);
    const u32 sHh  = hidGetNpadStyleSet(HidNpadIdType_Handheld);

    // Wireless / USB Player 1 takes priority when connected (Docked, Tabletop, or ProCon in Handheld)
    if (sNo1 & HidNpadStyleTag_NpadFullKey)
        return VIB_TARGET_FULLKEY;
    if (sNo1 & HidNpadStyleTag_NpadJoyDual)
        return VIB_TARGET_JOY_DUAL;
    if (sHh & HidNpadStyleTag_NpadHandheld)
        return VIB_TARGET_HANDHELD;
    if (sNo1 & HidNpadStyleTag_NpadJoyLeft)
        return VIB_TARGET_JOY_LEFT;
    if (sNo1 & HidNpadStyleTag_NpadJoyRight)
        return VIB_TARGET_JOY_RIGHT;
    return VIB_TARGET_NONE;
}

static void ClearRumble(bool keepPreview)
{
    for (int i = 0; i < NUM_PULSES; i++) {
        if (!keepPreview || g_pulses[i].profile != SWITCH_RUMBLE_PREVIEW)
            g_pulses[i].intensity = 0.0f;
    }
    g_engineWanted.amp_low = g_engineWanted.amp_high = 0.0f;
    g_engine.amp_low = g_engine.amp_high = 0.0f;
    g_trainWanted = g_train = 0.0f;
    g_nextHint = SWITCH_RUMBLE_GENERIC;
}

void PortSwitchRumbleInit(void)
{
    if (g_vibInited)
        return;
    g_vibInited = true;

    for (int i = VIB_TARGET_HANDHELD; i < NUM_VIB_TARGETS; i++) {
        InitTarget(i);
        SendNeutral(i);
    }

    bool permitted = true;
    const bool known = R_SUCCEEDED(hidIsVibrationPermitted(&permitted));
    PortSwitchLog("[HDRumble] Initialized handles: handheld=%d fullkey=%d joydual=%d joyL=%d joyR=%d",
                  g_vib[VIB_TARGET_HANDHELD].ok ? 1 : 0, g_vib[VIB_TARGET_FULLKEY].ok ? 1 : 0,
                  g_vib[VIB_TARGET_JOY_DUAL].ok ? 1 : 0, g_vib[VIB_TARGET_JOY_LEFT].ok ? 1 : 0,
                  g_vib[VIB_TARGET_JOY_RIGHT].ok ? 1 : 0);
    if (known && !permitted)
        PortSwitchLogInfo("[HDRumble] Controller vibration is off in the console's System Settings");
}

void PortSwitchRumbleHint(int profile)
{
    g_nextHint = profile;
}

// Silent at once. Nothing is sent when it was silent already, so it may be called as often as wanted
void PortSwitchRumbleStop(void)
{
    ClearRumble(false);
    if (g_vibInited && (g_isVibrating || g_zeroAgain)) {
        SendNeutral(g_activeTarget);
        g_zeroAgain   = g_isVibrating;
        g_isVibrating = false;
    }
}

// Silent while the main thread is about to load for a while: what still has time left goes on with the next update
void PortSwitchRumbleMute(void)
{
    if (g_isVibrating) {
        SendNeutral(g_activeTarget);
        g_isVibrating = false;
        g_zeroAgain   = true;
    }
}

// Back from the HOME menu or sleep, or after a long gap: every controller is silenced, whatever was sent before, and
// the next update sets up the handles of the one that's there now
static void ResetRumble(void)
{
    ClearRumble(false);
    if (g_vibInited) {
        for (int i = VIB_TARGET_HANDHELD; i < NUM_VIB_TARGETS; i++)
            SendNeutral(i);
    }
    g_isVibrating  = false;
    g_zeroAgain    = false;
    g_activeTarget = VIB_TARGET_NONE;
}

// VIBRATION STRENGTH: everything's share of its amplitude
void PortSwitchRumbleSetStrength(int percent)
{
    g_strength = ClampF(percent * 0.01f, 0.0f, 1.0f);
}

static float PulseTimeLeft(const RumblePulse *pulse, uint64_t now)
{
    if (pulse->intensity <= 0.0f)
        return 0.0f;
    if (!pulse->started)
        return 1.0f;
    return ClampF(1.0f - (float)(now - pulse->startMs) / (float)pulse->durationMs, 0.0f, 1.0f);
}

void PortSwitchRumbleTriggerPan(int profile, float intensity, int durationMs, float pan)
{
    if (!g_vibInited)
        PortSwitchRumbleInit();

    if (profile < 0)
        profile = g_nextHint;
    g_nextHint = SWITCH_RUMBLE_GENERIC;
    if (profile < 0 || profile >= NUM_RUMBLE_PROFILES || intensity <= 0.001f || durationMs <= 0)
        return;

    const RumbleProfile *p = &kRumbleProfiles[profile];
    RumblePulse *pulse = &g_pulses[p->pulse];
    intensity = ClampF(intensity, 0.0f, 1.0f);

    // A shot always starts over, for its own kick each time. Anything else gives way to a pulse of its kind that's
    // still the stronger one
    if (profile != SWITCH_RUMBLE_WEAPON_LIGHT && profile != SWITCH_RUMBLE_WEAPON_HEAVY &&
        profile != SWITCH_RUMBLE_PREVIEW) {
        const RumbleProfile *q = &kRumbleProfiles[pulse->profile];
        const float left  = PulseTimeLeft(pulse, GetMonotonicMs());
        const float now   = (q->lowAmp + q->highAmp) * (q->floor + (1.0f - q->floor) * pulse->intensity) * left * left;
        const float wants = (p->lowAmp + p->highAmp) * (p->floor + (1.0f - p->floor) * intensity);
        if (left > 0.0f && wants < now)
            return;
    }

    if (profile != SWITCH_RUMBLE_GENERIC)
        durationMs = p->minMs + (int)((float)(p->maxMs - p->minMs) * intensity);
    else if (durationMs < p->minMs)
        durationMs = p->minMs;
    else if (durationMs > p->maxMs)
        durationMs = p->maxMs;

    pulse->profile    = profile;
    pulse->intensity  = intensity;
    pulse->pan        = ClampF(pan, -1.0f, 1.0f);
    pulse->durationMs = durationMs;
    pulse->started    = false;
}

void PortSwitchRumbleTrigger(int profile, float intensity, int durationMs)
{
    PortSwitchRumbleTriggerPan(profile, intensity, durationMs, 0.0f);
}

// The menu's test of VIBRATION and VIBRATION STRENGTH, the one pulse that plays outside the game
void PortSwitchRumblePreview(void)
{
    PortSwitchRumbleTriggerPan(SWITCH_RUMBLE_PREVIEW, 1.0f, 1, 0.0f);
}

// The player's engine, for the next update only: with no call the layer fades to nothing
void PortSwitchRumbleSetContinuous(float lowAmp, float lowFreq, float highAmp, float highFreq)
{
    g_engineWanted.amp_low   = ClampF(lowAmp, 0.0f, RUMBLE_ENGINE_MAX);
    g_engineWanted.freq_low  = ClampF(lowFreq, 75.0f, 110.0f);
    g_engineWanted.amp_high  = ClampF(highAmp, 0.0f, RUMBLE_ENGINE_MAX * 0.5f);
    g_engineWanted.freq_high = ClampF(highFreq, 160.0f, 320.0f);
}

// A train nearby, for the next update only: of all its carriages, the nearest one's
void PortSwitchRumbleFeedTrain(float amount, float pan)
{
    if (amount > g_trainWanted) {
        g_trainWanted    = ClampF(amount, 0.0f, 1.0f);
        g_trainWantedPan = ClampF(pan, -1.0f, 1.0f);
    }
}

// the louder one has the band
static void MixInto(HidVibrationValue *side, float gain, float lowAmp, float lowFreq, float highAmp, float highFreq)
{
    if (lowAmp * gain > side->amp_low) {
        side->amp_low  = lowAmp * gain;
        side->freq_low = lowFreq;
    }
    if (highAmp * gain > side->amp_high) {
        side->amp_high  = highAmp * gain;
        side->freq_high = highFreq;
    }
}

static void MixBothSides(HidVibrationValue *leftRight, float pan, float lowAmp, float lowFreq, float highAmp,
                         float highFreq)
{
    MixInto(&leftRight[0], 1.0f - RUMBLE_PAN_CUT * ClampF(pan, 0.0f, 1.0f), lowAmp, lowFreq, highAmp, highFreq);
    MixInto(&leftRight[1], 1.0f - RUMBLE_PAN_CUT * ClampF(-pan, 0.0f, 1.0f), lowAmp, lowFreq, highAmp, highFreq);
}

static void MixPulse(HidVibrationValue *leftRight, RumblePulse *pulse, uint64_t now)
{
    if (pulse->intensity <= 0.0f)
        return;
    if (!pulse->started) {
        pulse->started = true;
        pulse->startMs = now;
    }
    const float left = PulseTimeLeft(pulse, now);
    if (left <= 0.0f) {
        pulse->intensity = 0.0f;
        return;
    }

    const RumbleProfile *p = &kRumbleProfiles[pulse->profile];
    float level = p->floor + (1.0f - p->floor) * pulse->intensity;
    if (p->attackMs > 0)
        level *= RUMBLE_ATTACK_START +
                 (1.0f - RUMBLE_ATTACK_START) * ClampF((float)(now - pulse->startMs) / (float)p->attackMs, 0.0f, 1.0f);
    // the high band falls off fast, for the snap; the low one holds a little and ends as softly as it can
    MixBothSides(leftRight, pulse->pan, p->lowAmp * level * left * left * (3.0f - 2.0f * left),
                 p->lowFreqEnd + (p->lowFreq - p->lowFreqEnd) * left, p->highAmp * level * left * left, p->highFreq);
}

static float Follow(float from, float to, float step)
{
    from += (to - from) * step;
    return to <= 0.0f && from < RUMBLE_SILENT ? 0.0f : from;
}

static float CapAmp(float amp, float cap)
{
    amp *= g_strength;
    if (amp > RUMBLE_CAP_KNEE)
        amp = RUMBLE_CAP_KNEE + (amp - RUMBLE_CAP_KNEE) * (cap - RUMBLE_CAP_KNEE) / (1.0f - RUMBLE_CAP_KNEE);
    return ClampF(amp, 0.0f, cap);
}

static bool ValueChanged(const HidVibrationValue *a, const HidVibrationValue *b)
{
    return fabsf(a->amp_low - b->amp_low) > 0.004f || fabsf(a->amp_high - b->amp_high) > 0.004f ||
           fabsf(a->freq_low - b->freq_low) > 2.0f || fabsf(a->freq_high - b->freq_high) > 2.0f;
}

// Once a frame, from CPad::UpdatePads. Without allowVibration (a menu, a cutscene, away) only the menu's test plays
void PortSwitchRumbleUpdate(int allowVibration)
{
    if (!g_vibInited)
        PortSwitchRumbleInit();

    const uint64_t now = GetMonotonicMs();
    if (g_wasAway || (g_lastUpdateMs != 0 && now - g_lastUpdateMs > RUMBLE_GAP_MS))
        ResetRumble();
    const float step = ClampF((float)(now - g_lastUpdateMs) / RUMBLE_STEADY_MS, 0.0f, 1.0f);
    g_wasAway      = false;
    g_lastUpdateMs = now;

    // another controller, or the same one again: the old one is silenced, and the new one's handles are set up anew
    const int target = SelectActiveVibTarget();
    if (target != g_activeTarget) {
        SendNeutral(g_activeTarget);
        ClearRumble(false);
        InitTarget(target);
        SendNeutral(target);
        PortSwitchLogInfo("[HDRumble] Controller: %s -> %s%s", g_vib[g_activeTarget].name, g_vib[target].name,
                          target != VIB_TARGET_NONE && !g_vib[target].ok ? " (no vibration handle)" : "");
        g_activeTarget = target;
        g_isVibrating  = false;
        g_zeroAgain    = false;
    }

    if (!allowVibration)
        ClearRumble(true);
    if (target == VIB_TARGET_NONE)
        return;

    g_engine.amp_low   = Follow(g_engine.amp_low, g_engineWanted.amp_low, step);
    g_engine.amp_high  = Follow(g_engine.amp_high, g_engineWanted.amp_high, step);
    g_engine.freq_low  = Follow(g_engine.freq_low, g_engineWanted.freq_low, step);
    g_engine.freq_high = g_engineWanted.freq_high;
    g_train            = Follow(g_train, g_trainWanted, step);
    g_trainPan         = g_trainPan + (g_trainWantedPan - g_trainPan) * step;
    g_engineWanted.amp_low = g_engineWanted.amp_high = 0.0f;
    g_trainWanted = 0.0f;

    HidVibrationValue out[2];
    out[0] = out[1] = kNeutral;
    MixBothSides(out, 0.0f, g_engine.amp_low, g_engine.freq_low, g_engine.amp_high, g_engine.freq_high);
    MixBothSides(out, g_trainPan, RUMBLE_TRAIN_LOW_AMP * g_train, RUMBLE_TRAIN_LOW_HZ, RUMBLE_TRAIN_HIGH_AMP * g_train,
                 RUMBLE_TRAIN_HIGH_HZ);
    for (int i = 0; i < NUM_PULSES; i++)
        MixPulse(out, &g_pulses[i], now);

    bool active = false;
    for (int i = 0; i < 2; i++) {
        out[i].amp_low  = CapAmp(out[i].amp_low, g_vib[target].cap);
        out[i].amp_high = CapAmp(out[i].amp_high, g_vib[target].cap);
        if (out[i].amp_low > RUMBLE_SILENT || out[i].amp_high > RUMBLE_SILENT)
            active = true;
    }

    if (!active) {
        if (g_isVibrating || g_zeroAgain) {
            SendNeutral(target);
            g_zeroAgain   = g_isVibrating;
            g_isVibrating = false;
        }
        return;
    }

    if (g_isVibrating) {
        const uint64_t since = now - g_lastSendMs;
        if (since < RUMBLE_MIN_SEND_MS)
            return;
        if (since < RUMBLE_REFRESH_MS && !ValueChanged(&out[0], &g_lastSent[0]) && !ValueChanged(&out[1], &g_lastSent[1]))
            return;
    }
    SendToTarget(target, out);
    g_lastSent[0] = out[0];
    g_lastSent[1] = out[1];
    g_lastSendMs  = now;
    g_isVibrating = true;
    g_zeroAgain   = false;
}

// ============================================================================
// Gyro aiming (libnx HidSixAxisSensorState): the turn the controller made since the last frame, for the aim cameras
// (Camera.cpp, through osw_linux.cpp's CarlNXGyroAimTurn). Main thread only
// ============================================================================

// ---- the sensor's units and axes, all in one place for tuning on hardware ----
// The controller held flat: x to the right, y away from the player, z up; a turn is right-handed about each. A positive
// yaw turns the view left and a positive pitch turns it up, as the cameras' Beta and Alpha do
#define GYRO_UNIT_TO_RAD  6.28318531f  // angular_velocity's unit is a revolution a second
#define GYRO_SIGN_PITCH   1.0f
#define GYRO_SIGN_YAW     1.0f
#define GYRO_ACCEL_TO_UP  (-1.0f)      // acceleration at rest points down
#define GYRO_DELTA_TO_SEC 1.0e-9f      // delta_time's unit is a nanosecond

#define GYRO_DEG              0.01745329f
#define GYRO_DEADZONE         (0.5f * GYRO_DEG)     // rad/s: nothing under it, everything from GYRO_DEADZONE_END up
#define GYRO_DEADZONE_END     (1.5f * GYRO_DEG)
#define GYRO_SMOOTH_FULL      (4.0f * GYRO_DEG)     // rad/s: smoothed under it, not at all from GYRO_SMOOTH_NONE up
#define GYRO_SMOOTH_NONE      (10.0f * GYRO_DEG)
#define GYRO_SMOOTH_TIME      0.04f                 // s
#define GYRO_GRAVITY_TIME     0.25f                 // s
#define GYRO_MAX_SPEED        (2000.0f * GYRO_DEG)  // rad/s: the sensor's range
#define GYRO_YAW_RELAX        1.41f                 // how far off gravity's axis a turn still counts whole
#define GYRO_MAX_GAP_MS       250                   // a longer time between two reads is dropped
#define GYRO_STYLE_CHECK_MS   250
#define GYRO_MAX_STATES       16

enum
{
    GYRO_TARGET_NONE     = 0,
    GYRO_TARGET_HANDHELD = 1,
    GYRO_TARGET_FULLKEY  = 2,
    GYRO_TARGET_JOY_DUAL = 3,  // the right Joy-Con's
};

extern bool PortSwitchLogDue(unsigned count);
extern void PortSwitchLogWarn(const char *format, ...);

static int                    g_gyroTarget      = GYRO_TARGET_NONE;  // the one started
static HidSixAxisSensorHandle g_gyroHandle;
static int                    g_gyroLoggedTarget = -1;
static bool                   g_gyroLoggedSample = false;
static unsigned               g_gyroErrors       = 0;
static uint64_t               g_gyroCheckMs      = 0;
static bool                   g_gyroPrimed       = false;  // g_gyroLastSample and g_gyroUp are set
static uint64_t               g_gyroLastSample   = 0;
static uint64_t               g_gyroLastReadMs   = 0;
static float                  g_gyroUp[3];
static float                  g_gyroSmoothYaw    = 0.0f;  // rad/s
static float                  g_gyroSmoothPitch  = 0.0f;
static float                  g_gyroYaw          = 0.0f;  // this frame's turn, rad
static float                  g_gyroPitch        = 0.0f;

static const char *GyroTargetName(int target)
{
    switch (target) {
    case GYRO_TARGET_HANDHELD: return "handheld";
    case GYRO_TARGET_FULLKEY:  return "Pro Controller";
    case GYRO_TARGET_JOY_DUAL: return "dual Joy-Con (right)";
    default:                   return "none (no controller with a supported gyro)";
    }
}

// SelectActiveVibTarget's order. A Joy-Con on its own is held sideways, with other axes: not supported
static int SelectGyroTarget(void)
{
    u32 sNo1 = hidGetNpadStyleSet(HidNpadIdType_No1);
    if (sNo1 & HidNpadStyleTag_NpadFullKey)
        return GYRO_TARGET_FULLKEY;
    if (sNo1 & HidNpadStyleTag_NpadJoyDual)
        return GYRO_TARGET_JOY_DUAL;
    if (hidGetNpadStyleSet(HidNpadIdType_Handheld) & HidNpadStyleTag_NpadHandheld)
        return GYRO_TARGET_HANDHELD;
    return GYRO_TARGET_NONE;
}

// Whether the player's controller is a Pro Controller now, for the Controller Setup screen, which asks each frame (the
// styles are read from the shared memory, with no call to the system). SelectGyroTarget's order; a Joy-Con on its own is
// a Joy-Con too. With none connected, as for a moment when one is changed for another, it's still the last one
int PortSwitchIsProController(void)
{
    static int s_isPro = 0;
    const u32 sNo1 = hidGetNpadStyleSet(HidNpadIdType_No1);
    if (sNo1 & HidNpadStyleTag_NpadFullKey)
        s_isPro = 1;
    else if ((sNo1 & (HidNpadStyleTag_NpadJoyDual | HidNpadStyleTag_NpadJoyLeft | HidNpadStyleTag_NpadJoyRight)) ||
             (hidGetNpadStyleSet(HidNpadIdType_Handheld) & HidNpadStyleTag_NpadHandheld))
        s_isPro = 0;
    return s_isPro;
}

static void GyroForgetMotion(void)
{
    g_gyroPrimed      = false;
    g_gyroSmoothYaw   = 0.0f;
    g_gyroSmoothPitch = 0.0f;
    g_gyroYaw         = 0.0f;
    g_gyroPitch       = 0.0f;
}

void PortSwitchGyroStop(void)
{
    GyroForgetMotion();
    g_gyroCheckMs = 0;
    if (g_gyroTarget == GYRO_TARGET_NONE)
        return;
    hidStopSixAxisSensor(g_gyroHandle);  // fails for a controller that has gone, which is as good
    g_gyroTarget = GYRO_TARGET_NONE;
}

static void GyroStart(int target)
{
    HidSixAxisSensorHandle handles[2];
    Result rc;
    memset(handles, 0, sizeof(handles));
    if (target == GYRO_TARGET_FULLKEY)
        rc = hidGetSixAxisSensorHandles(handles, 1, HidNpadIdType_No1, HidNpadStyleTag_NpadFullKey);
    else if (target == GYRO_TARGET_JOY_DUAL)
        rc = hidGetSixAxisSensorHandles(handles, 2, HidNpadIdType_No1, HidNpadStyleTag_NpadJoyDual);
    else
        rc = hidGetSixAxisSensorHandles(handles, 1, HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld);

    HidSixAxisSensorHandle handle = handles[target == GYRO_TARGET_JOY_DUAL ? 1 : 0];
    if (R_SUCCEEDED(rc))
        rc = hidStartSixAxisSensor(handle);
    if (R_FAILED(rc)) {
        // tried again at the next style check
        if (PortSwitchLogDue(++g_gyroErrors))
            PortSwitchLogWarn("[Gyro] %s: the sensor didn't start (0x%x), %u time(s)", GyroTargetName(target),
                              (unsigned)rc, g_gyroErrors);
        return;
    }
    g_gyroHandle = handle;
    g_gyroTarget = target;
}

// Each frame, before the cameras. `wanted`: gyro aiming is on and the player is in play
void PortSwitchGyroUpdate(int wanted)
{
    g_gyroYaw   = 0.0f;
    g_gyroPitch = 0.0f;
    if (!wanted) {
        PortSwitchGyroStop();
        return;
    }

    uint64_t now = GetMonotonicMs();
    if (g_gyroCheckMs == 0 || now - g_gyroCheckMs >= GYRO_STYLE_CHECK_MS) {
        int target = SelectGyroTarget();
        if (target != g_gyroTarget) {
            PortSwitchGyroStop();
            if (target != GYRO_TARGET_NONE)
                GyroStart(target);
        }
        g_gyroCheckMs = now;
        // a pause stops the sensor and play starts it again: only a change of controller is logged
        if (target == g_gyroTarget && target != g_gyroLoggedTarget) {
            PortSwitchLogInfo("[Gyro] Controller: %s", GyroTargetName(target));
            g_gyroLoggedTarget = target;
            g_gyroLoggedSample = false;
        }
    }
    if (g_gyroTarget == GYRO_TARGET_NONE)
        return;

    HidSixAxisSensorState states[GYRO_MAX_STATES];
    size_t count = hidGetSixAxisSensorStates(g_gyroHandle, states, GYRO_MAX_STATES);
    if (count > GYRO_MAX_STATES)
        count = GYRO_MAX_STATES;

    // the turn the new samples add up to, whichever order they come in
    uint64_t newest = 0;
    int   used = 0;
    float seconds = 0.0f;
    float turn[3]  = { 0.0f, 0.0f, 0.0f };
    float accel[3] = { 0.0f, 0.0f, 0.0f };
    for (size_t i = 0; i < count; i++) {
        const HidSixAxisSensorState *s = &states[i];
        if (!(s->attributes & HidSixAxisSensorAttribute_IsConnected))
            continue;
        if (s->sampling_number > newest)
            newest = s->sampling_number;
        if (g_gyroPrimed && s->sampling_number <= g_gyroLastSample)
            continue;
        float dt = (float)s->delta_time * GYRO_DELTA_TO_SEC;
        if (!(dt >= 0.001f && dt <= 0.02f))
            dt = 0.005f;  // the sensor's usual period
        turn[0] += ClampF(s->angular_velocity.x * GYRO_UNIT_TO_RAD, -GYRO_MAX_SPEED, GYRO_MAX_SPEED) * dt;
        turn[1] += ClampF(s->angular_velocity.y * GYRO_UNIT_TO_RAD, -GYRO_MAX_SPEED, GYRO_MAX_SPEED) * dt;
        turn[2] += ClampF(s->angular_velocity.z * GYRO_UNIT_TO_RAD, -GYRO_MAX_SPEED, GYRO_MAX_SPEED) * dt;
        accel[0] += s->acceleration.x;
        accel[1] += s->acceleration.y;
        accel[2] += s->acceleration.z;
        seconds += dt;
        used++;
    }
    if (newest == 0) {  // no connected sample
        GyroForgetMotion();
        return;
    }
    if (g_gyroPrimed && (newest < g_gyroLastSample || now - g_gyroLastReadMs > GYRO_MAX_GAP_MS))
        GyroForgetMotion();  // the count began again, or the game stood still: what's here isn't this frame's
    if (g_gyroPrimed && used == 0)
        return;

    // which way is up, for the console held flat, upright or between
    float up[3];
    float length = 0.0f;
    if (used > 0) {
        for (int i = 0; i < 3; i++)
            up[i] = accel[i] / (float)used * GYRO_ACCEL_TO_UP;
        length = sqrtf(up[0] * up[0] + up[1] * up[1] + up[2] * up[2]);
    }
    // a shake isn't gravity, and neither is a NaN
    bool gravity = length > 0.5f && length < 1.5f;

    if (!g_gyroPrimed) {
        // the first samples may be old: they only say which way is up
        g_gyroLastSample = newest;
        g_gyroLastReadMs = now;
        if (!gravity)
            return;
        for (int i = 0; i < 3; i++)
            g_gyroUp[i] = up[i] / length;
        g_gyroPrimed = true;
        if (!g_gyroLoggedSample) {
            g_gyroLoggedSample = true;
            PortSwitchLogInfo("[Gyro] First sample: up=(%.2f %.2f %.2f) speed=(%.3f %.3f %.3f) delta_time=%llu states=%d",
                              (double)g_gyroUp[0], (double)g_gyroUp[1], (double)g_gyroUp[2],
                              (double)states[0].angular_velocity.x, (double)states[0].angular_velocity.y,
                              (double)states[0].angular_velocity.z, (unsigned long long)states[0].delta_time, (int)count);
        }
        return;
    }
    g_gyroLastSample = newest;
    g_gyroLastReadMs = now;

    if (gravity) {
        float share = 1.0f - expf(-seconds / GYRO_GRAVITY_TIME);
        for (int i = 0; i < 3; i++)
            g_gyroUp[i] += (up[i] / length - g_gyroUp[i]) * share;
        length = sqrtf(g_gyroUp[0] * g_gyroUp[0] + g_gyroUp[1] * g_gyroUp[1] + g_gyroUp[2] * g_gyroUp[2]);
        if (length > 0.01f) {
            for (int i = 0; i < 3; i++)
                g_gyroUp[i] /= length;
        }
    }

    // Yaw is the turn about gravity's axis, less the part about the controller's own x, which is the pitch: flat it's z's,
    // upright it's y's ("player space" gyro)
    float yaw = turn[1] * g_gyroUp[1] + turn[2] * g_gyroUp[2];
    float most = sqrtf(turn[1] * turn[1] + turn[2] * turn[2]);
    float size = fabsf(yaw) * GYRO_YAW_RELAX;
    if (size > most)
        size = most;
    yaw = (yaw < 0.0f ? -size : size) / seconds * GYRO_SIGN_YAW;
    float pitch = turn[0] / seconds * GYRO_SIGN_PITCH;

    float speed = sqrtf(yaw * yaw + pitch * pitch);
    float keep = ClampF((speed - GYRO_DEADZONE) / (GYRO_DEADZONE_END - GYRO_DEADZONE), 0.0f, 1.0f);
    yaw   *= keep;
    pitch *= keep;

    // a hand's tremor is smoothed, a real turn isn't delayed
    float direct = ClampF((speed - GYRO_SMOOTH_FULL) / (GYRO_SMOOTH_NONE - GYRO_SMOOTH_FULL), 0.0f, 1.0f);
    float ease = 1.0f - expf(-seconds / GYRO_SMOOTH_TIME);
    g_gyroSmoothYaw   += (yaw   * (1.0f - direct) - g_gyroSmoothYaw)   * ease;
    g_gyroSmoothPitch += (pitch * (1.0f - direct) - g_gyroSmoothPitch) * ease;
    g_gyroYaw   = (yaw   * direct + g_gyroSmoothYaw)   * seconds;
    g_gyroPitch = (pitch * direct + g_gyroSmoothPitch) * seconds;
}

// this frame's turn in radians: a positive yaw is to the left and a positive pitch up
void PortSwitchGyroGetDelta(float *outYaw, float *outPitch)
{
    *outYaw   = g_gyroYaw;
    *outPitch = g_gyroPitch;
}

// The heap's bounds (libsysbase's sbrk). The homebrew loader gives the whole of it to the process before main, so the
// system counts all of it as used, and mallinfo only knows the part malloc has asked sbrk for: up to v0.8.0 the rest
// was in neither number and free_heap was a few MB from the first line on
extern char *fake_heap_start;
extern char *fake_heap_end;

void PortSwitchQuerySysInfo(int *outAppletType, int *outDocked,
                            double *outFreeMB, double *outUsedMB, double *outTotalMB)
{
    u64 totalMem = 0, usedMem = 0;
    svcGetInfo(&totalMem, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0);
    svcGetInfo(&usedMem, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);
    struct mallinfo mi = mallinfo();
    u64 freeArena = mi.fordblks > 0 ? (u64)mi.fordblks : 0;
    u64 unmapped = totalMem > usedMem ? (totalMem - usedMem) : 0;
    // what sbrk hasn't handed out yet, from malloc's own count. Not from sbrk(0): it writes the break back, so it could
    // undo another thread's malloc growing the heap at that moment
    u64 heapSize = fake_heap_end > fake_heap_start ? (u64)(fake_heap_end - fake_heap_start) : 0;
    u64 untouched = heapSize > (u64)mi.arena ? heapSize - (u64)mi.arena : 0;
    u64 freeBytes = unmapped + untouched + freeArena;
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

// The touchscreen, for CarlNXTouch.cpp (which can't include libnx): the fingers on the panel now, at most maxPoints, in
// the panel's 1280 x 720. Always 0 outside handheld mode
int PortSwitchTouchPoll(int *outIds, int *outX, int *outY, int maxPoints)
{
    static bool s_touchInited = false;
    if (appletGetOperationMode() != AppletOperationMode_Handheld)
        return 0;
    if (!s_touchInited) {
        hidInitializeTouchScreen();
        s_touchInited = true;
    }
    HidTouchScreenState state;
    memset(&state, 0, sizeof(state));
    if (hidGetTouchScreenStates(&state, 1) == 0)
        return 0;
    int count = state.count < maxPoints ? state.count : maxPoints;
    if (count < 0)
        count = 0;
    for (int i = 0; i < count; i++) {
        outIds[i] = (int)state.touches[i].finger_id;
        outX[i] = (int)state.touches[i].x;
        outY[i] = (int)state.touches[i].y;
    }
    return count;
}

// Debug Menu header (CarlNXDebugMenu.cpp): CPU / GPU clocks, SoC temperature and battery. Each service is opened once,
// on the menu's first poll; one that fails (emulators, missing permissions) is never retried, and its value reads -1.
// Everything opened here is closed at exit.
enum { kHwSvcUntried = 0, kHwSvcReady = 1, kHwSvcFailed = -1 };
static int s_hwClockState = kHwSvcUntried;
static int s_hwTempState  = kHwSvcUntried;
static int s_hwPsmState   = kHwSvcUntried;
static int s_hwUseClkrst  = 0;
static int s_hwUseTsSession = 0;
static int s_hwAtexitRegistered = 0;
static ClkrstSession s_hwCpuSession;
static ClkrstSession s_hwGpuSession;
static TsSession     s_hwTsSession;

static void PortSwitchHwInfoExit(void)
{
    if (s_hwClockState == kHwSvcReady)
    {
        if (s_hwUseClkrst)
        {
            clkrstCloseSession(&s_hwGpuSession);
            clkrstCloseSession(&s_hwCpuSession);
            clkrstExit();
        }
        else
        {
            pcvExit();
        }
    }
    if (s_hwTempState == kHwSvcReady)
    {
        if (s_hwUseTsSession)
            tsSessionClose(&s_hwTsSession);
        tsExit();
    }
    if (s_hwPsmState == kHwSvcReady)
        psmExit();
    s_hwClockState = s_hwTempState = s_hwPsmState = kHwSvcFailed;
}

static void PortSwitchHwInfoInit(void)
{
    if (!s_hwAtexitRegistered)
    {
        s_hwAtexitRegistered = 1;
        atexit(PortSwitchHwInfoExit);
    }

    if (s_hwClockState == kHwSvcUntried)
    {
        s_hwClockState = kHwSvcFailed;
        if (hosversionAtLeast(8, 0, 0))
        {
            // pcv's clock calls are gone on 8.0.0+: clkrst sessions per module
            if (R_SUCCEEDED(clkrstInitialize()))
            {
                if (R_SUCCEEDED(clkrstOpenSession(&s_hwCpuSession, PcvModuleId_CpuBus, 3)))
                {
                    if (R_SUCCEEDED(clkrstOpenSession(&s_hwGpuSession, PcvModuleId_GPU, 3)))
                    {
                        s_hwUseClkrst  = 1;
                        s_hwClockState = kHwSvcReady;
                    }
                    else
                    {
                        clkrstCloseSession(&s_hwCpuSession);
                    }
                }
                if (s_hwClockState != kHwSvcReady)
                    clkrstExit();
            }
        }
        else if (R_SUCCEEDED(pcvInitialize()))
        {
            s_hwUseClkrst  = 0;
            s_hwClockState = kHwSvcReady;
        }
    }

    if (s_hwTempState == kHwSvcUntried)
    {
        s_hwTempState = kHwSvcFailed;
        if (R_SUCCEEDED(tsInitialize()))
        {
            s_hwTempState = kHwSvcReady;
            // tsSessionGetTemperature is 10.0.0+; older firmware keeps the location API
            if (hosversionAtLeast(10, 0, 0))
                s_hwUseTsSession = R_SUCCEEDED(tsOpenSession(&s_hwTsSession, TsDeviceCode_LocationExternal)) ? 1 : 0;
        }
    }

    if (s_hwPsmState == kHwSvcUntried)
        s_hwPsmState = R_SUCCEEDED(psmInitialize()) ? kHwSvcReady : kHwSvcFailed;
}

void PortSwitchQueryHwInfo(int *outCpuMHz, int *outGpuMHz, int *outTempC, int *outBatteryPct)
{
    u32 hz = 0;
    PortSwitchHwInfoInit();

    if (outCpuMHz)
    {
        *outCpuMHz = -1;
        if (s_hwClockState == kHwSvcReady &&
            R_SUCCEEDED(s_hwUseClkrst ? clkrstGetClockRate(&s_hwCpuSession, &hz) : pcvGetClockRate(PcvModule_CpuBus, &hz)))
            *outCpuMHz = (int)(hz / 1000000u);
    }
    if (outGpuMHz)
    {
        *outGpuMHz = -1;
        if (s_hwClockState == kHwSvcReady &&
            R_SUCCEEDED(s_hwUseClkrst ? clkrstGetClockRate(&s_hwGpuSession, &hz) : pcvGetClockRate(PcvModule_GPU, &hz)))
            *outGpuMHz = (int)(hz / 1000000u);
    }
    if (outTempC)
    {
        *outTempC = -1;
        if (s_hwTempState == kHwSvcReady)
        {
            if (s_hwUseTsSession)
            {
                float t = 0.0f;
                if (R_SUCCEEDED(tsSessionGetTemperature(&s_hwTsSession, &t)))
                    *outTempC = (int)(t + 0.5f);
            }
            else
            {
                s32 t = 0;
                if (R_SUCCEEDED(tsGetTemperature(TsLocation_External, &t)))
                    *outTempC = (int)t;
            }
        }
    }
    if (outBatteryPct)
    {
        u32 pct = 0;
        *outBatteryPct = -1;
        if (s_hwPsmState == kHwSvcReady && R_SUCCEEDED(psmGetBatteryChargePercentage(&pct)))
            *outBatteryPct = (int)pct;
    }
}

// ---- v0.7.0: what the game runs on, for carlnx.log's [Boot] lines. The serial number is only classed here, and wiped ----

enum { kSplExosphereApiVersion = 65000, kSplExosphereEmummcType = 65007 };  // Atmosphere's splGetConfig items

static const char *ClassifySerial(const char *serial, size_t size)
{
    size_t length = strnlen(serial, size);
    size_t digits = 0, zeros = 0;
    if (length == 0)
        return "blanked";
    for (size_t i = 0; i < length; i++)
    {
        if (serial[i] < 0x20 || serial[i] > 0x7E)
            return "blanked";
        if (serial[i] >= '0' && serial[i] <= '9')
        {
            digits++;
            zeros += serial[i] == '0';
        }
    }
    // the emulators' made-up ones (XAW10000000000, XAW00000000000, XAW70000000000): all zeros, or all but one digit.
    // A real console with its PRODINFO blanked by Exosphere can look the same: env= goes by Exosphere first
    if (digits >= 8 && zeros + 1 >= digits)
        return "emu_default";
    return digits >= 8 ? "valid" : "unrecognised";
}

static void WipeBytes(void *data, size_t size)
{
    volatile unsigned char *bytes = (volatile unsigned char *)data;
    while (size--)
        *bytes++ = 0;
}

// v0.9.0: the benchmark's name for it, without the chip's brackets, and what PortSwitchLogFingerprint found at the start
static const char *g_deviceName = "Nintendo Switch";
static char g_deviceFirmware[0x19] = "";
static int  g_deviceIsEmulator = 0;

static const char *DeviceName(SetSysProductModel model)
{
    switch (model)
    {
    case SetSysProductModel_Nx:
    case SetSysProductModel_Copper: return "Switch V1 Erista";
    case SetSysProductModel_Iowa:
    case SetSysProductModel_Calcio: return "Switch V2 Mariko";
    case SetSysProductModel_Hoag:   return "Switch Lite";
    case SetSysProductModel_Aula:   return "Switch OLED";
    default:                        return "Nintendo Switch";
    }
}

static const char *ProductModelName(SetSysProductModel model)
{
    switch (model)
    {
    case SetSysProductModel_Nx:     return "Switch V1 (Erista)";
    case SetSysProductModel_Copper: return "Copper (Erista)";
    case SetSysProductModel_Iowa:   return "Switch V2 (Mariko)";
    case SetSysProductModel_Hoag:   return "Switch Lite (Mariko)";
    case SetSysProductModel_Calcio: return "Calcio (Mariko)";
    case SetSysProductModel_Aula:   return "Switch OLED (Mariko)";
    default:                        return "unknown";
    }
}

// -1 when the clock services aren't there
static int QueryEmcMHz(void)
{
    u32 hz = 0;
    PortSwitchHwInfoInit();
    if (s_hwClockState != kHwSvcReady)
        return -1;
    if (!s_hwUseClkrst)
        return R_SUCCEEDED(pcvGetClockRate(PcvModule_EMC, &hz)) ? (int)(hz / 1000000u) : -1;
    ClkrstSession session;
    if (R_FAILED(clkrstOpenSession(&session, PcvModuleId_EMC, 3)))
        return -1;
    Result rc = clkrstGetClockRate(&session, &hz);
    clkrstCloseSession(&session);
    return R_SUCCEEDED(rc) ? (int)(hz / 1000000u) : -1;
}

// One module's clock through a session of its own. PortSwitchHwInfoInit gives up every clock when the CPU's or the GPU's
// session fails, and a real console mustn't be taken for an emulator over one of them. -1 when it can't be read
static int QueryClockAloneMHz(PcvModuleId module)
{
    ClkrstSession session;
    u32 hz = 0;
    int mhz = -1;
    if (!hosversionAtLeast(8, 0, 0) || R_FAILED(clkrstInitialize()))
        return -1;
    if (R_SUCCEEDED(clkrstOpenSession(&session, module, 3)))
    {
        if (R_SUCCEEDED(clkrstGetClockRate(&session, &hz)))
            mhz = (int)(hz / 1000000u);
        clkrstCloseSession(&session);
    }
    clkrstExit();
    return mhz;
}

void PortSwitchLogFingerprint(void)
{
    char firmwareText[0x19] = "unknown";
    char atmosphereText[64] = "none";
    const char *modelText = "unknown";
    const char *serialText = "unavailable";
    const char *storage = "unknown";
    const char *env;
    bool exosphere = false;

    if (R_SUCCEEDED(setsysInitialize()))
    {
        SetSysFirmwareVersion firmware;
        SetSysProductModel model = SetSysProductModel_Invalid;
        SetSysSerialNumber serial;
        if (R_SUCCEEDED(setsysGetFirmwareVersion(&firmware)))
        {
            snprintf(firmwareText, sizeof(firmwareText), "%u.%u.%u", firmware.major, firmware.minor, firmware.micro);
            snprintf(g_deviceFirmware, sizeof(g_deviceFirmware), "%s", firmwareText);
        }
        if (R_SUCCEEDED(setsysGetProductModel(&model)))
        {
            modelText = ProductModelName(model);
            g_deviceName = DeviceName(model);
        }
        memset(&serial, 0, sizeof(serial));
        if (R_SUCCEEDED(setsysGetSerialNumber(&serial)))
            serialText = ClassifySerial(serial.number, sizeof(serial.number));
        WipeBytes(&serial, sizeof(serial));
        setsysExit();
    }

    if (R_SUCCEEDED(splInitialize()))
    {
        u64 version = 0, emummc = 0;
        if (R_SUCCEEDED(splGetConfig((SplConfigItem)kSplExosphereApiVersion, &version)) && version != 0)
        {
            exosphere = true;
            snprintf(atmosphereText, sizeof(atmosphereText), "%u.%u.%u", (unsigned)(version >> 56) & 0xFF,
                     (unsigned)(version >> 48) & 0xFF, (unsigned)(version >> 40) & 0xFF);
            if (R_SUCCEEDED(splGetConfig((SplConfigItem)kSplExosphereEmummcType, &emummc)))
                storage = emummc ? "emuMMC" : "sysMMC";
        }
        splExit();
    }

    int cpuMHz = -1, gpuMHz = -1;
    PortSwitchQueryHwInfo(&cpuMHz, &gpuMHz, NULL, NULL);
    int emcMHz = QueryEmcMHz();
    if (cpuMHz <= 0)
        cpuMHz = QueryClockAloneMHz(PcvModuleId_CpuBus);
    if (gpuMHz <= 0)
        gpuMHz = QueryClockAloneMHz(PcvModuleId_GPU);
    if (emcMHz <= 0)
        emcMHz = QueryClockAloneMHz(PcvModuleId_EMC);

    // No clock at all is an emulator, whatever else it says it is (v0.8.1): a real console's always run, also with its
    // serial number blanked by Exosphere. The model stays as reported
    const char *verdict;
    if (cpuMHz <= 0 && gpuMHz <= 0 && emcMHz <= 0)
    {
        env = "emulator";
        verdict = "EMULATOR (CPU/GPU/EMC clocks all 0 or N/A)";
    }
    else if (exosphere)
    {
        env = "hardware";
        verdict = "REAL SWITCH";
    }
    else if (strcmp(serialText, "emu_default") == 0 || strcmp(serialText, "blanked") == 0)
    {
        env = "emulator";
        verdict = "EMULATOR (no Exosphere, made-up serial)";
    }
    else
    {
        env = "unknown";
        verdict = "UNKNOWN (no Exosphere)";
    }
    // an emulator says it is whatever model it's set to: the benchmark's result must not pass for that console's
    g_deviceIsEmulator = strcmp(env, "emulator") == 0;
    if (g_deviceIsEmulator)
        g_deviceName = "Switch Emulator";

    // GantonLauncher's device_report.cpp reads env= and clocks= from this line
    PortSwitchLogInfo("[Boot] env=%s hos=%s model=%s ams=%s storage=%s serial=%s clocks=cpu:%d/gpu:%d/emc:%d MHz", env,
                      firmwareText, modelText, atmosphereText, storage, serialText, cpuMHz, gpuMHz, emcMHz);
    PortSwitchLogInfo("[Boot] Environment: %s", verdict);
}

// The benchmark's (CarlNXBenchmark.cpp). The device and the firmware ("" when not known) were read once, at the start.
// Returns 1 on an emulator
int PortSwitchGetDevice(const char **outName, const char **outFirmware)
{
    *outName = g_deviceName;
    *outFirmware = g_deviceFirmware;
    return g_deviceIsEmulator;
}

int PortSwitchIsDocked(void)
{
    return appletGetOperationMode() == AppletOperationMode_Console ? 1 : 0;
}

// CPU, GPU and memory clocks in MHz, only ever read; -1 for one that can't be, and for all of them on an emulator
void PortSwitchQueryClocks(int *outCpuMHz, int *outGpuMHz, int *outMemMHz)
{
    *outCpuMHz = *outGpuMHz = *outMemMHz = -1;
    if (g_deviceIsEmulator)
        return;
    PortSwitchQueryHwInfo(outCpuMHz, outGpuMHz, NULL, NULL);
    *outMemMHz = QueryEmcMHz();
    if (*outCpuMHz <= 0)
        *outCpuMHz = -1;
    if (*outGpuMHz <= 0)
        *outGpuMHz = -1;
    if (*outMemMHz <= 0)
        *outMemMHz = -1;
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
    g_switchMainWindow = window;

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
    DrawText(fb, x, y, "  CarlNX v" GTASA_NRO_VERSION_STR " BETA - GTA San Andreas (Nintendo Switch)", kWhite); y += 12;
    DrawText(fb, x, y, "  By Holymagi | BETA TEST BUILD", kCyan); y += 12;
    DrawText(fb, x, y, "================================================", kCyan); y += 22;

    DrawText(fb, x, y, "[WARNING] DO NOT LEAK OR SELL THIS BUILD!", kRed); y += 14;
    DrawText(fb, x, y, "CarlNX v" GTASA_NRO_VERSION_STR " Beta - OpenAL Audio, User Tracks MP3 & HD Rumble.", kYellow); y += 20;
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

// ---- CarlNX v0.8.0: libnx's applet messages, and the controllers ----
//
// SDL's event pump reads the applet messages (appletMainLoop) on the main thread; they're taken one at a time off the
// system's queue, so nothing else may read them. A libnx hook is told of each instead
static AppletHookCookie g_appletHook;
static bool             g_exitRequested = false;  // closed from the HOME menu
static unsigned         g_awayCount     = 0;

static void OnAppletMessage(AppletHookType hook, void *param)
{
    (void)param;
    if (hook == AppletHookType_OnExitRequest)
        g_exitRequested = true;
    else if (hook == AppletHookType_OnResume) {
        g_awayCount++;
        // HOME and sleep stop the process without a word: what the motors were sent before is undone here, and once more
        // by the next update, when the controllers are surely back
        ResetRumble();
        g_wasAway = true;
    } else if (hook == AppletHookType_OnFocusState) {
        if (appletGetFocusState() == AppletFocusState_InFocus)
            g_wasAway = true;
        else
            PortSwitchRumbleStop();
    }
}

void PortSwitchAppletInit(void)
{
    static bool done = false;
    if (done)
        return;
    done = true;
    appletHook(&g_appletHook, OnAppletMessage, NULL);
    // the HOME menu and sleep suspend the whole process, with no focus event: this has the system say so on return
    Result rc = appletSetRestartMessageEnabled(true);
    if (R_FAILED(rc))
        PortSwitchLogInfo("[Lifecycle] no resume messages (0x%x): a short HOME stay logs as a long frame", rc);
}

void PortSwitchNoteAway(void)
{
    g_awayCount++;
}

unsigned PortSwitchAwayCount(void)
{
    return g_awayCount;
}

// Each controller's own connection, read past SDL, which goes on giving a disconnected one's last buttons and sticks
unsigned PortSwitchPadMask(void)
{
    enum { NUM_IDS = 9 };
    static PadState states[NUM_IDS];
    static bool inited = false;
    unsigned mask = 0;
    for (int i = 0; i < NUM_IDS; i++) {
        if (!inited)
            padInitializeWithMask(&states[i], 1ull << (i < 8 ? i : (int)HidNpadIdType_Handheld));
        padUpdate(&states[i]);
        if (padIsConnected(&states[i]))
            mask |= 1u << i;
    }
    inited = true;
    return mask;
}

// SDL's Switch joystick driver opens the system's controller screen itself when a controller changes kind, from inside
// its event pump: the game's timer and sounds went on behind it. The linker's --wrap sends that call here (the only one
// in the .nro), and it does nothing; the game shows the screen with PortSwitchShowControllerApplet
Result __wrap_hidLaShowControllerSupportForSystem(HidLaControllerSupportResultInfo *result_info,
                                                  const HidLaControllerSupportArg *arg, bool flag)
{
    (void)arg;
    (void)flag;
    if (result_info)
        memset(result_info, 0, sizeof(*result_info));
    return 0;
}

// The system's screen to connect a controller, for one player. A blocking library applet, as swkbd is: the caller
// (osw_linux.cpp's loop, between frames) pauses the game around it. 1: closed with a controller, 0: cancelled or failed
int PortSwitchShowControllerApplet(void)
{
    HidLaControllerSupportArg arg;
    hidLaCreateControllerSupportArg(&arg);
    arg.hdr.player_count_min = 1;
    arg.hdr.player_count_max = 1;
    arg.hdr.enable_single_mode = 1;  // allows handheld mode
    Result rc = hidLaShowControllerSupport(NULL, &arg);
    if (R_FAILED(rc))
        PortSwitchLogInfo("[Controls] controller screen cancelled or not shown (0x%x)", rc);
    return R_SUCCEEDED(rc) ? 1 : 0;
}

// ---- CarlNX v0.8.1: the game's end ----
//
// A title (title override or an NSP forwarder: applet type 0) goes to the HOME menu, and its process ends there: the
// system takes back the memory, the GPU's too, all at once. In the applet mode the homebrew menu's process lives on and
// gets its heap back, so there everything is still taken down piece by piece
int PortSwitchQuitsToHome(void)
{
    return appletGetAppletType() == AppletType_Application;
}

// libnx's own way out for a title: with the exit mode at 1 an .nro too sends the system's Exit command, where it would
// return to its loader otherwise, and waits to be closed (svcExitProcess only if the command fails). _exit rather than
// exit: the handlers of atexit, Mesa's among them, would take down what the process's end does anyway. __appExit still
// runs, and unmounts the SD card. The log is closed by now
extern u32 __nx_applet_exit_mode;

void PortSwitchQuitToHome(void)
{
    __nx_applet_exit_mode = 1;
    _exit(0);
}

void PortSwitchShutdownSplashGL(void *sdlWindow)
{
    PortSwitchRumbleStop();

    // closed from the HOME menu: nobody sees the splash, and its time only keeps the system waiting
    if (g_exitRequested) {
        PortSwitchLogInfo("[Lifecycle] closed from the HOME menu: no shutdown splash");
        return;
    }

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

    // on the way to the HOME menu nothing is left to wait for behind it: 0.55 s in all, not 1.65
    const bool toHome = PortSwitchQuitsToHome() != 0;
    const int stepMs = toHome ? 50 : 200;
    const int lastMs = toHome ? 250 : 450;

    DrawText(fb, x, y, "CarlNX Shutdown Sequence initiated...", kCyan); y += 22;
    PresentSplash(window, prog, tex, fb);
    bool skipped = WaitOrSkipA(stepMs);

    const char *const kSteps[] = {
        "Stopped GTA San Andreas Engine & HD Rumble.",
        "Stopped Audio Subsystem (OpenAL Soft).",
        "Flushed SDMC save & config buffers.",
        "Unmounted game data directory.",
        "Released OpenGL ES 3.2 (Mesa) context.",
        toHome ? "Reached target Returning to HOME Menu." : "Reached target Returning to hbmenu.",
    };
    const int nSteps = (int)(sizeof(kSteps) / sizeof(kSteps[0]));
    for (int i = 0; i < nSteps; i++) {
        DrawSystemdOk(fb, x, y, kSteps[i], kWhite, kGreen, kGray);
        y += 16;
        PresentSplash(window, prog, tex, fb);
        if (!skipped)
            skipped = WaitOrSkipA(i == nSteps - 1 ? lastMs : stepMs);
    }

    glUseProgram(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDeleteTextures(1, &tex);
    glDeleteProgram(prog);
    free(fb);
}

// ============================================================================
// Embedded Custom Intro Screens (Community QR + Optional EAX Watermark)
// ============================================================================

// Exact 29x29 QR Version 3 module matrix extracted from community_qr.svg (bit 28 = col 0 .. bit 0 = col 28)
enum { kQrModules = 29, kQrQuietModules = 3, kQrTexDim = 29 + 2 * 3 };

static const uint32_t kCommunityQrRows[29] = {
    0x1FD8377Fu, /* #######.##.....##.###.####### */
    0x10406441u, /* #.....#.......##..#...#.....# */
    0x1753E15Du, /* #.###.#.#..#####....#.#.###.# */
    0x175A105Du, /* #.###.#.##.#....#.....#.###.# */
    0x175E8E5Du, /* #.###.#.####.#...###..#.###.# */
    0x10494C41u, /* #.....#..#..#.#..##...#.....# */
    0x1FD5557Fu, /* #######.#.#.#.#.#.#.#.####### */
    0x000ACF00u, /* .........#.#.##..####........ */
    0x1E50DB9Du, /* ####..#.#....##.##.###..###.# */
    0x0F1836DAu, /* .####...##.....##.##.##.##.#. */
    0x19C0649Au, /* ##..###.......##..#..#..##.#. */
    0x0C03E022u, /* .##........#####.......#...#. */
    0x19FA0D70u, /* ##..######.#.....##.#.###.... */
    0x009E8F2Cu, /* .....#..####.#...####..#.##.. */
    0x1D455CD4u, /* ###.#.#...#.#.#.###..##.#.#.. */
    0x0C01A7F3u, /* .##.........##.#..#######..## */
    0x077A1DD6u, /* ..###.####.#....###.###.#.##. */
    0x0C19A502u, /* .##.....##..##.#..#.#......#. */
    0x10EF0A0Du, /* #....###.####....#.#.....##.# */
    0x05B522C6u, /* ..#.##.##.#.#..#...#.##...##. */
    0x0BF797F5u, /* .#.######.####..#.#######.#.# */
    0x0019E712u, /* ........##..####..###...#..#. */
    0x1FCB915Au, /* #######..#.###..#...#.#.##.#. */
    0x10402B1Cu, /* #.....#........#.#.##...###.. */
    0x174D6BF7u, /* #.###.#..##.#.##.#.######.### */
    0x17534856u, /* #.###.#.#..##.#..#....#.#.##. */
    0x175A8C7Du, /* #.###.#.##.#.#...##...#####.# */
    0x105E540Du, /* #.....#.####..#.#.#......##.# */
    0x1FD15A6Au, /* #######.#...#.#.##.#..##.#.#. */
};

static bool IsAnySplashInputHeld(void)
{
    int numJoysticks = SDL_NumJoysticks();
    for (int j = 0; j < numJoysticks; ++j) {
        if (SDL_IsGameController(j)) {
            SDL_GameController *gc = SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(j));
            if (gc) {
                for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; ++b) {
                    if (SDL_GameControllerGetButton(gc, (SDL_GameControllerButton)b))
                        return true;
                }
            }
        }
        SDL_Joystick *joy = SDL_JoystickFromInstanceID(SDL_JoystickGetDeviceInstanceID(j));
        if (joy) {
            int nb = SDL_JoystickNumButtons(joy);
            for (int b = 0; b < nb; ++b) {
                if (SDL_JoystickGetButton(joy, b))
                    return true;
            }
        }
    }
    return false;
}

static bool DrainSplashEventsCheckPress(bool *outQuit)
{
    bool pressed = false;
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            if (outQuit)
                *outQuit = true;
            return true;
        }
        if (ev.type == SDL_CONTROLLERBUTTONDOWN || ev.type == SDL_JOYBUTTONDOWN ||
            ev.type == SDL_KEYDOWN || ev.type == SDL_FINGERDOWN || ev.type == SDL_MOUSEBUTTONDOWN) {
            pressed = true;
        }
    }
    return pressed;
}

typedef struct SwitchSavedGLState
{
    GLint program;
    GLint activeTex;
    GLint tex2d;
    GLint arrayBuf;
    GLint elemBuf;
    GLint fbo;
    GLint viewport[4];
    GLint unpackAlign;
    GLboolean depthTest;
    GLboolean blend;
    GLboolean scissorTest;
    GLboolean cullFace;
    GLboolean stencilTest;
    GLint blendSrcRgb;
    GLint blendDstRgb;
    GLint blendSrcAlpha;
    GLint blendDstAlpha;
} SwitchSavedGLState;

static void SaveSwitchGLState(SwitchSavedGLState *st)
{
    memset(st, 0, sizeof(*st));
    glGetIntegerv(GL_CURRENT_PROGRAM, &st->program);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &st->activeTex);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &st->tex2d);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &st->arrayBuf);
    glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &st->elemBuf);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &st->fbo);
    glGetIntegerv(GL_VIEWPORT, st->viewport);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &st->unpackAlign);
    st->depthTest   = glIsEnabled(GL_DEPTH_TEST);
    st->blend       = glIsEnabled(GL_BLEND);
    st->scissorTest = glIsEnabled(GL_SCISSOR_TEST);
    st->cullFace    = glIsEnabled(GL_CULL_FACE);
    st->stencilTest = glIsEnabled(GL_STENCIL_TEST);
    glGetIntegerv(GL_BLEND_SRC_RGB,   &st->blendSrcRgb);
    glGetIntegerv(GL_BLEND_DST_RGB,   &st->blendDstRgb);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &st->blendSrcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &st->blendDstAlpha);
}

static void RestoreSwitchGLState(const SwitchSavedGLState *st)
{
    glUseProgram((GLuint)st->program);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, (GLuint)st->tex2d);
    glActiveTexture((GLenum)st->activeTex);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)st->arrayBuf);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, (GLuint)st->elemBuf);
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)st->fbo);
    glViewport(st->viewport[0], st->viewport[1], st->viewport[2], st->viewport[3]);
    glPixelStorei(GL_UNPACK_ALIGNMENT, st->unpackAlign > 0 ? st->unpackAlign : 4);
    if (st->depthTest)   glEnable(GL_DEPTH_TEST);   else glDisable(GL_DEPTH_TEST);
    if (st->blend)       glEnable(GL_BLEND);        else glDisable(GL_BLEND);
    if (st->scissorTest) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
    if (st->cullFace)    glEnable(GL_CULL_FACE);    else glDisable(GL_CULL_FACE);
    if (st->stencilTest) glEnable(GL_STENCIL_TEST); else glDisable(GL_STENCIL_TEST);
    glBlendFuncSeparate((GLenum)st->blendSrcRgb, (GLenum)st->blendDstRgb,
                        (GLenum)st->blendSrcAlpha, (GLenum)st->blendDstAlpha);
}

static void DrawIntroFrame(SDL_Window *window, GLuint prog, GLint locPos, GLint locUv, GLint locAlpha,
                           GLuint bgTex, GLuint qrTex, float alpha)
{
    int vw = 1280, vh = 720;
    if (appletGetOperationMode() != AppletOperationMode_Handheld) {
        vw = 1920;
        vh = 1080;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, vw, vh);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(prog);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glUniform1f(locAlpha, alpha);

    static const GLfloat kFullQuad[] = {
        -1.0f, -1.0f, 0.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 0.0f,
    };

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, bgTex);
    glEnableVertexAttribArray((GLuint)locPos);
    glEnableVertexAttribArray((GLuint)locUv);
    glVertexAttribPointer((GLuint)locPos, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), kFullQuad);
    glVertexAttribPointer((GLuint)locUv,  2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), kFullQuad + 2);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    if (qrTex != 0) {
        // Snap exact 35x35 QR texture (29x29 modules + 3-module white quiet zone) onto integer viewport pixels
        // matching splash_nvidia_qr.jpeg's white card (x=907..1812, y=312..1217 in 2720x1530, module ~25.83 px).
        const float boxCenterX = (907.0f + 1813.0f) * 0.5f / 2720.0f;
        const float boxCenterY = (312.0f + 1218.0f) * 0.5f / 1530.0f;
        const float targetBoxPx = (906.0f / 1530.0f) * (float)vh;
        int modPx = (int)(targetBoxPx / (float)kQrTexDim);
        if (modPx < 8)
            modPx = 8;
        const int qrDrawPx = modPx * kQrTexDim;
        const int cxPx = (int)(boxCenterX * (float)vw + 0.5f);
        const int cyPx = (int)(boxCenterY * (float)vh + 0.5f);
        const int leftPx   = cxPx - qrDrawPx / 2;
        const int rightPx  = leftPx + qrDrawPx;
        const int topPx    = cyPx - qrDrawPx / 2;
        const int bottomPx = topPx + qrDrawPx;

        // Convert top-down screen pixel coordinates to OpenGL NDC (-1..+1, Y up)
        const float x0 = ((float)leftPx   / (float)vw) * 2.0f - 1.0f;
        const float x1 = ((float)rightPx  / (float)vw) * 2.0f - 1.0f;
        const float yTop = 1.0f - ((float)topPx    / (float)vh) * 2.0f;
        const float yBot = 1.0f - ((float)bottomPx / (float)vh) * 2.0f;

        const GLfloat qrQuad[] = {
            x0, yBot, 0.0f, 1.0f,
            x1, yBot, 1.0f, 1.0f,
            x0, yTop, 0.0f, 0.0f,
            x1, yTop, 1.0f, 0.0f,
        };

        // White background card from splash_nvidia_qr.jpeg stays intact around the snapped QR quiet zone
        glBindTexture(GL_TEXTURE_2D, qrTex);
        glVertexAttribPointer((GLuint)locPos, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), qrQuad);
        glVertexAttribPointer((GLuint)locUv,  2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), qrQuad + 2);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    glDisableVertexAttribArray((GLuint)locPos);
    glDisableVertexAttribArray((GLuint)locUv);
    SDL_GL_SwapWindow(window);
}

int PortSwitchShowCustomSplash(int splashId)
{
    // Delegate intro splashes (eax + nvidia QR) to native RenderWare loadscs.txd
    // patched by CarlNX Installer to avoid GLES2/RWMBR state conflicts.
    if (splashId == 0 || splashId == 1)
        return 0;

    SDL_Window *window = g_switchMainWindow ? g_switchMainWindow : SDL_GL_GetCurrentWindow();
    if (!window)
        PortSwitchLogInfo("[Splash] Skip id=%d: SDL window is NULL", splashId);
    if (!window || !appletMainLoop())
        return 0;

    int imgW = 0, imgH = 0;
    unsigned char *rgba = PortSwitchDecodeSplashRGBA(splashId, &imgW, &imgH);
    if (!rgba || imgW <= 0 || imgH <= 0) {
        if (rgba)
            PortSwitchFreeSplashRGBA(rgba);
        return 0;
    }

    PortSwitchLogInfo("[Splash] Showing custom intro screen id=%d (%dx%d)", splashId, imgW, imgH);

    SwitchSavedGLState savedGL;
    SaveSwitchGLState(&savedGL);

    for (GLuint i = 0; i < 8; ++i)
        glDisableVertexAttribArray(i);

    const char *vsrc =
        "attribute vec2 a_pos;"
        "attribute vec2 a_uv;"
        "varying vec2 v_uv;"
        "void main() { v_uv = a_uv; gl_Position = vec4(a_pos, 0.0, 1.0); }";
    const char *fsrc =
        "precision mediump float;"
        "uniform sampler2D u_tex;"
        "uniform float u_alpha;"
        "varying vec2 v_uv;"
        "void main() {"
        "  vec4 c = texture2D(u_tex, v_uv);"
        "  gl_FragColor = vec4(c.rgb, c.a * u_alpha);"
        "}";

    GLuint vs = CompileShader(GL_VERTEX_SHADER, vsrc);
    GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fsrc);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint locPos   = glGetAttribLocation(prog, "a_pos");
    GLint locUv    = glGetAttribLocation(prog, "a_uv");
    GLint locTex   = glGetUniformLocation(prog, "u_tex");
    GLint locAlpha = glGetUniformLocation(prog, "u_alpha");
    glUseProgram(prog);
    if (locTex >= 0)
        glUniform1i(locTex, 0);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    GLuint bgTex = 0;
    glGenTextures(1, &bgTex);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, bgTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, imgW, imgH, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);

    // Free the decoded RGBA CPU buffer immediately after uploading to VRAM
    PortSwitchFreeSplashRGBA(rgba);
    rgba = NULL;

    GLuint qrTex = 0;
    if (splashId == 1) {
        uint32_t qrPixels[kQrTexDim * kQrTexDim];
        for (int i = 0; i < kQrTexDim * kQrTexDim; ++i)
            qrPixels[i] = 0xFFFFFFFFu;
        for (int r = 0; r < kQrModules; ++r) {
            uint32_t rowBits = kCommunityQrRows[r];
            for (int c = 0; c < kQrModules; ++c) {
                bool dark = ((rowBits >> (kQrModules - 1 - c)) & 1u) != 0;
                qrPixels[(r + kQrQuietModules) * kQrTexDim + (c + kQrQuietModules)] =
                    dark ? 0xFF000000u : 0xFFFFFFFFu;
            }
        }
        glGenTextures(1, &qrTex);
        glBindTexture(GL_TEXTURE_2D, qrTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, kQrTexDim, kQrTexDim, 0, GL_RGBA, GL_UNSIGNED_BYTE, qrPixels);
    }

    bool quitRequested = false;

    // Fade in (~320 ms at 60 Hz)
    const int kFadeSteps = 20;
    for (int i = 1; i <= kFadeSteps && appletMainLoop() && !quitRequested; ++i) {
        DrainSplashEventsCheckPress(&quitRequested);
        float alpha = (float)i / (float)kFadeSteps;
        DrawIntroFrame(window, prog, locPos, locUv, locAlpha, bgTex, qrTex, alpha);
        SDL_Delay(16);
    }

    // Button-release debounce: wait until any button held from boot/previous splash is released
    // (capped at 1500 ms so a stuck controller can never softlock boot)
    uint64_t debounceStart = GetMonotonicMs();
    while (appletMainLoop() && !quitRequested) {
        SDL_PumpEvents();
        DrainSplashEventsCheckPress(&quitRequested);
        if (!IsAnySplashInputHeld() || (GetMonotonicMs() - debounceStart) >= 1500ull)
            break;
        DrawIntroFrame(window, prog, locPos, locUv, locAlpha, bgTex, qrTex, 1.0f);
        SDL_Delay(16);
    }
    // Clear any residual queued press events right after release
    DrainSplashEventsCheckPress(&quitRequested);

    if (splashId == 1) {
        // Community QR screen: wait for explicit button press ("PRESS ANY BUTTON TO CONTINUE"),
        // with a 45-second safety timeout so unattended boots still proceed cleanly.
        const uint64_t holdStart = GetMonotonicMs();
        while (appletMainLoop() && !quitRequested) {
            DrawIntroFrame(window, prog, locPos, locUv, locAlpha, bgTex, qrTex, 1.0f);
            if (DrainSplashEventsCheckPress(&quitRequested))
                break;
            if ((GetMonotonicMs() - holdStart) >= 45000ull)
                break;
            SDL_Delay(16);
        }
        // Debounce release of the continue button (up to 400 ms) so it does not skip Logo.mpg unintentionally
        uint64_t relStart = GetMonotonicMs();
        while (appletMainLoop() && !quitRequested && (GetMonotonicMs() - relStart) < 400ull) {
            SDL_PumpEvents();
            DrainSplashEventsCheckPress(&quitRequested);
            if (!IsAnySplashInputHeld())
                break;
            SDL_Delay(16);
        }
    } else {
        // EAX watermark splash: hold for ~2.4 seconds or skip immediately on button press
        const uint64_t holdStart = GetMonotonicMs();
        while (appletMainLoop() && !quitRequested && (GetMonotonicMs() - holdStart) < 2400ull) {
            DrawIntroFrame(window, prog, locPos, locUv, locAlpha, bgTex, qrTex, 1.0f);
            if (DrainSplashEventsCheckPress(&quitRequested))
                break;
            SDL_Delay(16);
        }
    }

    // Fade out (~280 ms)
    for (int i = kFadeSteps - 1; i >= 0 && appletMainLoop() && !quitRequested; --i) {
        DrainSplashEventsCheckPress(&quitRequested);
        float alpha = (float)i / (float)kFadeSteps;
        DrawIntroFrame(window, prog, locPos, locUv, locAlpha, bgTex, qrTex, alpha);
        SDL_Delay(14);
    }

    // Clear backbuffer to black before returning to RenderWare
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    SDL_GL_SwapWindow(window);

    // Free all temporary GL resources and restore previous GL state cleanly
    glUseProgram(0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (qrTex != 0)
        glDeleteTextures(1, &qrTex);
    if (bgTex != 0)
        glDeleteTextures(1, &bgTex);
    if (prog != 0)
        glDeleteProgram(prog);

    RestoreSwitchGLState(&savedGL);
    return 1;
}

// ---- OpenAL Soft's output rate ----
//
// OpenAL Soft 1.21.1's SDL2 backend opens SDL's device in alcOpenDevice, before it reads alsoft.ini's "frequency", at
// its built-in 44100 Hz, and afterwards keeps the rate it got: no setting changes it. The console's output is 48000 Hz,
// so every sound was resampled to 44100 and back. The linker's --wrap=SDL_OpenAudioDevice sends OpenAL's call here (the
// only one in the .nro); it's told the rate it got in `obtained`, as by SDL, and mixes at that
SDL_AudioDeviceID __real_SDL_OpenAudioDevice(const char *device, int iscapture, const SDL_AudioSpec *desired,
                                             SDL_AudioSpec *obtained, int allowedChanges);
SDL_AudioDeviceID __wrap_SDL_OpenAudioDevice(const char *device, int iscapture, const SDL_AudioSpec *desired,
                                             SDL_AudioSpec *obtained, int allowedChanges)
{
    // without `obtained` the caller couldn't learn the rate
    if (!iscapture && desired && obtained && desired->freq == 44100) {
        SDL_AudioSpec native = *desired;
        native.freq = 48000;
        SDL_AudioDeviceID id = __real_SDL_OpenAudioDevice(device, iscapture, &native, obtained, allowedChanges);
        if (id != 0) {
            PortSwitchLogInfo("[OpenAL] SDL output opened at %d Hz, %u frames a buffer (OpenAL Soft asked for %d Hz)",
                              obtained->freq, (unsigned)obtained->samples, desired->freq);
            return id;
        }
        PortSwitchLogInfo("[OpenAL] SDL output didn't open at 48000 Hz (%s): trying %d Hz", SDL_GetError(),
                          desired->freq);
    }
    return __real_SDL_OpenAudioDevice(device, iscapture, desired, obtained, allowedChanges);
}

// ---- CarlNX v0.8.1: the start's error screen, for an install with files missing ----
//
// libnx's text console takes the default window, so this is only for a start that ends here: SDL has no window yet, and
// main returns after it. The system's error applet would do too, but it writes an error report to the console's log
void PortSwitchShowMissingFiles(const char *files)
{
    PadState pad;

    consoleInit(NULL);
    printf("\n  \x1b[36;1mCarlNX v" GTASA_NRO_VERSION_STR " BETA\x1b[0m\n\n");
    if (files && *files) {
        printf("  \x1b[31;1mGAME FILES MISSING OR EMPTY / FILE GAME HILANG ATAU KOSONG\x1b[0m\n\n");
        while (*files) {
            size_t length = strcspn(files, ",");
            printf("    \x1b[33;1m- %.*s\x1b[0m\n", (int)length, files);
            files += length;
            files += strspn(files, ", ");
        }
    } else {
        printf("  \x1b[31;1mGAME FOLDER NOT FOUND / FOLDER GAME TIDAK DITEMUKAN\x1b[0m\n");
    }
    printf("\n  The game can't start. Copy these folders from GTA San Andreas\n"
           "  PC v1.0 again, or run the CarlNX Installer:\n\n"
           "  Game tidak bisa dimulai. Salin ulang folder berikut dari GTA San\n"
           "  Andreas PC v1.0, atau jalankan CarlNX Installer:\n\n"
           "    anim  audio  data  models  text\n"
           "    -> sdmc:/switch/CarlNX/\n\n"
           "  Log: sdmc:/switch/CarlNX/user/carlnx.log\n\n"
           "  \x1b[32;1mPress A or + to exit / Tekan A atau + untuk keluar\x1b[0m\n");
    consoleUpdate(NULL);

    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    padInitializeAny(&pad);
    padUpdate(&pad);  // the A that started the game may still be down
    while (appletMainLoop()) {
        padUpdate(&pad);
        if (padGetButtonsDown(&pad) & (HidNpadButton_A | HidNpadButton_Plus))
            break;
        consoleUpdate(NULL);
    }
    consoleExit(NULL);
    PortSwitchDiagCaptureStderr();  // the console took it
}

// ---- CarlNX v0.7.0: the system keyboard for a PC cheat code (CarlNXDebugMenu.cpp) ----
//
// swkbd is a blocking library applet: the caller (osw_linux.cpp's loop, between frames) pauses the game timer around
// it. Writes the typed UTF-8 text to `out` (always NUL-terminated). Returns 1 when the text was confirmed, 0 when the
// keyboard was cancelled, -1 when the applet couldn't be created or shown. The typed text is never logged
int PortSwitchShowCheatKeyboard(char *out, int outSize)
{
    SwkbdConfig kbd;
    Result rc;

    if (!out || outSize < 2)
        return -1;
    out[0] = '\0';

    rc = swkbdCreate(&kbd, 0);
    if (R_FAILED(rc)) {
        PortSwitchLog("[Cheats] Keyboard applet couldn't be created (rc=0x%x)", (unsigned)rc);
        return -1;
    }
    swkbdConfigMakePresetDefault(&kbd);
    swkbdConfigSetType(&kbd, SwkbdType_QWERTY);
    swkbdConfigSetKeySetDisableBitmask(&kbd, SwkbdKeyDisableBitmask_At | SwkbdKeyDisableBitmask_Percent |
                                                 SwkbdKeyDisableBitmask_ForwardSlash |
                                                 SwkbdKeyDisableBitmask_Backslash);
    swkbdConfigSetTextDrawType(&kbd, SwkbdTextDrawType_Line);
    swkbdConfigSetHeaderText(&kbd, "Enter PC Cheat Code");
    swkbdConfigSetSubText(&kbd, "Any GTA San Andreas PC cheat, e.g. HESOYAM, AEZAKMI, ROCKETMAN");
    swkbdConfigSetGuideText(&kbd, "Cheat code");
    swkbdConfigSetOkButtonText(&kbd, "Activate");
    swkbdConfigSetStringLenMax(&kbd, 32);
    swkbdConfigSetReturnButtonFlag(&kbd, 0);  // single line

    rc = swkbdShow(&kbd, out, (size_t)outSize);
    swkbdClose(&kbd);
    out[outSize - 1] = '\0';

    if (R_SUCCEEDED(rc))
        return 1;
    out[0] = '\0';
    // libnx reports the user's cancel as a bad exit of the applet
    if (rc == MAKERESULT(Module_Libnx, LibnxError_LibAppletBadExit))
        return 0;
    PortSwitchLog("[Cheats] Keyboard applet failed (rc=0x%x)", (unsigned)rc);
    return -1;
}
#endif
