// v0.9.0: the benchmark (CarlNXBenchmark.h)

#include "CarlNXBenchmark.h"

#if defined(__SWITCH__) || defined(CARLNX_FEATURE_COMMON)

#include "../Animation/CutsceneMgr.h"
#include "../Buildings/IplStore.h"
#include "../Collision/ColStore.h"
#include "../Control/carctrl.h"
#include "../Control/entryexits.h"
#include "../Control/pathfind.h"
#include "../Control/replay.h"
#include "../Control/script.h"
#include "../Core/Camera.h"
#include "../Core/Clock.h"
#include "../Core/Game.h"
#include "../Core/Pools.h"
#include "../Core/Timer.h"
#include "../Core/Wanted.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/population.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/font.h"
#include "../Renderer/sprite2d.h"
#include "../Renderer/weather.h"
#include "../Vehicles/Vehicle.h"
#include "Frontend.h"
#include "menusystem.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned long long PortNanoseconds();  // osw_linux.cpp
int32 GetFrameLimit();                 // Frontend_PC.cpp: the menu's frame limit, 0 when off

#ifdef __SWITCH__
bool8 GetVSyncSetting();               // Frontend_PC.cpp
extern "C" {
void PortSwitchLogInfo(const char *format, ...) __attribute__((format(printf, 1, 2)));
int  PortSwitchGetDevice(const char **outName, const char **outFirmware);
int  PortSwitchIsDocked(void);
void PortSwitchQueryClocks(int *outCpuMHz, int *outGpuMHz, int *outMemMHz);
int  PortSwitchAppendReport(const char *name, const char *text);
unsigned PortSwitchAwayCount(void);
void PortSwitchKeepShaderList(void);  // osw_linux.cpp
const char *PortUpscalerDescription();  // rwmbr_os.cpp
}
#define BENCH_LOG PortSwitchLogInfo
#define BENCH_UPSCALER PortUpscalerDescription()
#else
#define BENCH_LOG BenchLogLine
#define BENCH_UPSCALER "OFF"
static void BenchLogLine(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    putchar('\n');
}
#endif

#ifdef GTASA_NRO_VERSION_STR
#define BENCH_VERSION GTASA_NRO_VERSION_STR
#else
#define BENCH_VERSION "1.0.0-rc1"
#endif

#define BENCH_REPORT_NAME "carlnx_benchmark.txt"

namespace {

// ---------------------------------------------------------------------------------------------------------------------
// The passes
// ---------------------------------------------------------------------------------------------------------------------

struct Pass
{
    const char *name;
    float x, y, z;         // on the ground
    bool  road;            // drives along the game's car nodes from there; the others turn on the spot
    float speed;           // m/s on the road
    float panFrom, panTo;  // headings in degrees, 0 north and 90 west
    float height;          // the camera's, over the ground or the road
    int   hour, minute;    // the minute is also how far the weather is from the old one to the new one
    int16 oldWeather, newWeather;
    float rain;
    float seconds;
};

const int kPassCount = 5;
const Pass kPasses[kPassCount] = {
    { "GROVE STREET", 2495.0f, -1687.0f, 13.5f, false, 0.0f, -90.0f, 120.0f, 3.5f, 10, 0,
      WEATHER_EXTRASUNNY_LA, WEATHER_EXTRASUNNY_LA, 0.0f, 12.0f },
    { "VINEWOOD", 872.5f, -1157.5f, 23.8f, true, 11.0f, 0.0f, 240.0f, 3.0f, 13, 0,
      WEATHER_SUNNY_LA, WEATHER_SUNNY_LA, 0.0f, 15.0f },
    { "DOWNTOWN LS", 1484.0f, -1691.0f, 14.0f, true, 11.0f, 0.0f, 240.0f, 4.0f, 15, 0,
      WEATHER_SUNNY_LA, WEATHER_SUNNY_LA, 0.0f, 13.0f },
    { "GANT BRIDGE", -2689.0f, 1700.0f, 67.5f, false, 0.0f, 20.0f, -200.0f, 4.0f, 17, 30,
      WEATHER_RAINY_SF, WEATHER_FOGGY_SF, 0.45f, 13.0f },
    { "LV STRIP", 2037.2f, 1343.2f, 10.8f, true, 11.0f, 0.0f, 240.0f, 4.0f, 22, 30,
      WEATHER_EXTRASUNNY_VEGAS, WEATHER_SUNNY_VEGAS, 0.0f, 15.0f },
};

const float kWarmupSeconds = 2.5f;
const float kBlackSeconds  = 0.9f;  // of the warmup: the first traffic appears behind it
const int   kSpawnFrames   = 25;    // from the load to that traffic, so its models are in
const float kLookAhead     = 24.0f;
const float kPi            = 3.14159265f;
const float kFrozenOkSpeed = 0.04f;  // 2 m/s: the physics' unit is a metre in a 50th of a second
const int   kSkipFrames    = 3;      // of a pass, not measured: what the warmup's end left behind isn't the scene's
const uint32 kMaxFpsWindow = 250000; // microseconds: MAX is the best average over as long

// ---------------------------------------------------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------------------------------------------------

enum State
{
    ST_IDLE,
    ST_STARTING,  // the menu is closing and Freecam, if it was on, gives the camera back
    ST_PLACE,     // black, with the camera on its way to the pass
    ST_WARMUP,
    ST_RUN,
    ST_RESULTS,
    ST_THAW,      // over: CJ is let go once his ground is there, the pad once its buttons are up
};

State              s_state      = ST_IDLE;
int                s_stateTicks = 0;
unsigned long long s_stateNs    = 0;
unsigned long long s_lastTickNs = 0;
int                s_pass       = 0;
bool               s_keysArmed  = false;  // A and B were up once since the screen they act on came
char               s_notice[72] = "";

// what is measured. Fixed size: nothing is allocated while a pass runs
struct Stats
{
    int   frames;
    float avgFps, lowFps, minFps, maxFps, avgMs;
    float peakRamMB;
    float loadMs;
};

const int kMaxSamples = 48000;  // 68 s at 700 FPS
uint32    s_samples[kMaxSamples];  // microseconds
uint32    s_sorted[kMaxSamples];
int       s_sampleCount = 0;
int       s_passFirst   = 0;
Stats     s_results[kPassCount + 1];  // the last one is all of them together

#ifdef __SWITCH__
// what a pass's frames spent their time on, from the totals at its first measured frame and its last
CarlNXFrameTotals s_passTotals;
CarlNXFrameTotals s_lastTotals;
struct Spent
{
    int    frames, gpuFrames;
    double game, draw, limit, render, swap, gpu;  // milliseconds in all
};
Spent s_spent[kPassCount + 1];

// the frames that took long, and what they waited for. All of a pass's are kept until it ends (FinishHitches)
const uint32 kHitchUs = 50000;
const int    kMaxHitches = 40;       // in the report
const int    kMaxPassHitches = 320;  // of 50 ms, in a pass of 15 s
struct Hitch
{
    int      pass;
    float    at;  // seconds into the pass
    unsigned ms, game, draw, card, shader, texture, buffer, swap;
    unsigned shaders, textures, texturesNew, textureKB, cardReads;
};
Hitch s_hitches[kMaxHitches + kMaxPassHitches];
int   s_hitchCount = 0;
int   s_hitchKept  = 0;  // of those, from the passes before
int   s_hitchFound = 0;  // may be more than are kept
#endif

// the live 1% low: how many frames took each tenth of a millisecond
const int kBuckets = 2000;
uint16    s_buckets[kBuckets];
uint32    s_passSumUs = 0;
float     s_liveLow   = 0.0f;
float     s_liveMs    = 0.0f;  // smoothed over about 175 ms, for the eye only
float     s_shownFps  = 0.0f;
float     s_shownMs   = 0.0f;
float     s_nextShow  = 0.0f;
float     s_nextLow   = 0.0f;
float     s_elapsed   = 0.0f;

// the machine
bool     s_docked     = false;
unsigned s_awayCount  = 0;
char     s_deviceLine[96] = "";
unsigned long long s_clocksNs = 0;
int      s_clock[3]    = { -1, -1, -1 };  // CPU, GPU, RAM now
int      s_clockMin[3] = { -1, -1, -1 };  // over the measured parts
int      s_clockMax[3] = { -1, -1, -1 };
int      s_frameLimit = 0;
bool     s_wideScreen = false;
bool     s_vsync      = true;
int      s_reportState = 0;  // 0 not yet, 1 written, -1 couldn't be

// the camera
const int kMaxNodes = 72;
const int kMaxPath  = 200;
const float kPathStep = 2.0f;
float s_path[kMaxPath][3];
int   s_pathCount  = 0;
float s_pathTravel = 0.0f;  // metres the camera goes in the pass, 0 to turn on the spot
float s_lift       = 0.0f;  // over the pass's height, where a building is in the way
bool  s_tookCamera = false;
bool  s_hasCamera  = false;
int   s_cameraTicks = 0;
CVector s_cameraPos(0.0f, 0.0f, 0.0f);
CVector s_cameraLook(0.0f, 1.0f, 0.0f);

// ---------------------------------------------------------------------------------------------------------------------
// What is put back
// ---------------------------------------------------------------------------------------------------------------------

// CPhysical's own flags for being held still and unhurt, as they were
struct SavedPhysical
{
    bool frozen, infiniteMass, infiniteMassFixed;
    bool bullets, flames, collisions, melee, explosions;
};

const int kMaxVehicles = 3;  // CJ's, and what it tows or is towed by
struct SavedVehicle
{
    int32         ref;
    SavedPhysical flags;
    bool          locked;
    float         health;
};

bool          s_held   = false;  // the world is changed and has to be put back
bool          s_frozen = false;
CPlayerPed   *s_ped    = NULL;
SavedPhysical s_pedFlags;
float         s_pedHealth = 0.0f, s_pedArmour = 0.0f;
SavedVehicle  s_vehicles[kMaxVehicles];
int           s_vehicleCount = 0;
CVector       s_home(0.0f, 0.0f, 0.0f);

int16  s_timeLastEaten  = 0;
bool   s_eatenPending   = false;
float  s_timeScale      = 1.0f;
float  s_carDensity     = 1.0f, s_pedDensity = 1.0f;
bool   s_aroundCamera   = false;

uint8  s_clockMonths, s_clockDays, s_clockHours, s_clockMinutes, s_clockDay;
uint32 s_clockSinceMinute;

int16  s_weatherOld, s_weatherNew, s_weatherForced;
int32  s_weatherInList;
float  s_weatherInterpolation, s_weatherRain, s_weatherSandstorm;

int32        s_wantedPoints = 0;
eWantedLevel s_wantedLevel  = WANTED_CLEAN;
bool8        s_wantedCounting = false;
uint32       s_wantedChase  = 0;

// ---------------------------------------------------------------------------------------------------------------------

float SecondsBetween(unsigned long long from, unsigned long long to)
{
    return (float)((double)(to - from) / 1000000000.0);
}

void SetState(State state)
{
    s_state      = state;
    s_stateTicks = 0;
    s_stateNs    = PortNanoseconds();
}

int QueryDocked()
{
#ifdef __SWITCH__
    return PortSwitchIsDocked();
#else
    return 0;
#endif
}

unsigned QueryAwayCount()
{
#ifdef __SWITCH__
    return PortSwitchAwayCount();
#else
    return 0;
#endif
}

void MakeDeviceLine()
{
#ifdef __SWITCH__
    const char *name, *firmware;
    PortSwitchGetDevice(&name, &firmware);
    char system[40] = "";
    if (firmware[0])
        snprintf(system, sizeof(system), " - HOS %s", firmware);
    snprintf(s_deviceLine, sizeof(s_deviceLine), "%s%s - %s %dp", name, system, s_docked ? "Docked" : "Handheld",
             (int)RsGlobal.screenHeight);
#else
    snprintf(s_deviceLine, sizeof(s_deviceLine), "CarlNX PC Native - Win64 - %dx%d", (int)RsGlobal.screenWidth,
             (int)RsGlobal.screenHeight);
#endif
}

// once a second. Only read, never set; one that can't be read stays -1 and isn't shown
void PollClocks(unsigned long long now, bool measured)
{
#ifdef __SWITCH__
    if (s_clocksNs != 0 && SecondsBetween(s_clocksNs, now) < 1.0f)
        return;
    s_clocksNs = now;
    PortSwitchQueryClocks(&s_clock[0], &s_clock[1], &s_clock[2]);
    for (int i = 0; measured && i < 3; i++)
    {
        if (s_clock[i] <= 0)
            continue;
        if (s_clockMin[i] < 0 || s_clock[i] < s_clockMin[i])
            s_clockMin[i] = s_clock[i];
        if (s_clock[i] > s_clockMax[i])
            s_clockMax[i] = s_clock[i];
    }
#else
    (void)now;
    (void)measured;
#endif
}

float GetRamMB()
{
    return (float)CStreaming::CarlNXGetMemoryUsed() / (1024.0f * 1024.0f);
}

float GetRamBudgetMB()
{
    return (float)CStreaming::ms_memoryAvailable / (1024.0f * 1024.0f);
}

// ---------------------------------------------------------------------------------------------------------------------
// Whether it may run
// ---------------------------------------------------------------------------------------------------------------------

// asked every frame too: what ends a test that is on
const char *GetWorldError(CPlayerPed *pPed)
{
    if (!pPed)
        return "No player!";
    if (CCutsceneMgr::IsCutsceneRunning() || CCutsceneMgr::IsCutsceneProcessing())
        return "Unavailable during cutscene!";
    if (CTheScripts::IsPlayerOnAMission() || CTheScripts::bAlreadyRunningAMissionScript)
        return "Benchmark: free roam only, no missions";
    if (CGame::currArea != AREA_MAIN_MAP)
        return "Benchmark: go outside first";
    if (CWorld::Players[0].PlayerState != CPlayerInfo::PLAYERSTATE_PLAYING || !pPed->IsAlive())
        return "Player is wasted / busted!";
    if (CReplay::Mode == REPLAY_MODE_PLAYBACK)
        return "Unavailable during a replay";
    if (CMenuSystem::NumMenusInUse() > 0)
        return "Close the shop's menu first";
#ifdef __SWITCH__
    if (CEntryExitManager::CarlNXTransitionActive())
        return "Going through a door: wait";
#endif
    if (TheCamera.GetFading() || TheCamera.GetScreenFadeStatus() != CLEAR_SCREEN)
        return "Wait until the screen is clear";
    if (TheCamera.m_WideScreenOn)
        return "The game uses the camera right now";
    return NULL;
}

// the vehicle CJ is in, or the last one he used if it still stands near: it would fall and be cleared away with nobody
// near it
CVehicle *FindVehicleToKeep(CPlayerPed *pPed)
{
    CVehicle *pVehicle = pPed->m_pMyVehicle;
    if (!pVehicle)
        return NULL;
    if (!pPed->m_nPedFlags.bInVehicle && (pVehicle->GetPosition() - pPed->GetPosition()).Magnitude() > 60.0f)
        return NULL;
    return pVehicle;
}

// CJ is held where he is, so he has to stand, or his vehicle has to
const char *GetPlayerError(CPlayerPed *pPed)
{
    if (!pPed->CanPlayerStartMission() || CWorld::Players[0].pRemoteVehicle)
        return "Benchmark: CJ has to stand still first";
    if (pPed->GetPedIntelligence()->GetTaskSwim())
        return "Benchmark: get out of the water first";
    // they would be left behind
    if (CPedGroups::ms_groups[0].GetGroupMembership()->CountMembersExcludingLeader() > 0)
        return "Benchmark: dismiss your group first";

    if (!pPed->m_nPedFlags.bInVehicle || !pPed->m_pMyVehicle)
        return pPed->GetMoveSpeed().Magnitude() > 0.15f ? "Benchmark: CJ has to stand still first" : NULL;

    CVehicle *pVehicle = pPed->m_pMyVehicle;
    if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN)
        return "Benchmark: get off the train first";
    if (pVehicle->GetMoveSpeed().Magnitude() > kFrozenOkSpeed)
        return "Benchmark: stop the vehicle first";
    if (pVehicle->m_pFire || pVehicle->m_nHealth < 250.0f)
        return "Benchmark: this vehicle is on fire";
    if (pVehicle->GetBaseVehicleType() != VEHICLE_TYPE_BOAT)
    {
        const CVector &pos = pVehicle->GetPosition();
        bool found = false;
        const float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &found, NULL);
        if (!found || pos.z - ground > 5.0f)
            return "Benchmark: land first";
    }
    return NULL;
}

const char *GetStartError(CPlayerPed *pPed)
{
    const char *err = GetWorldError(pPed);
    return err ? err : GetPlayerError(pPed);
}

// ---------------------------------------------------------------------------------------------------------------------
// CJ and his vehicle
// ---------------------------------------------------------------------------------------------------------------------

void SavePhysical(CPhysical *pPhysical, SavedPhysical *pSaved)
{
    pSaved->frozen            = pPhysical->m_nPhysicalFlags.bCoorsFrozenByScript != 0;
    pSaved->infiniteMass      = pPhysical->m_nPhysicalFlags.bInfiniteMass != 0;
    pSaved->infiniteMassFixed = pPhysical->m_nPhysicalFlags.bInfiniteMassFixed != 0;
    pSaved->bullets           = pPhysical->m_nPhysicalFlags.bNotDamagedByBullets != 0;
    pSaved->flames            = pPhysical->m_nPhysicalFlags.bNotDamagedByFlames != 0;
    pSaved->collisions        = pPhysical->m_nPhysicalFlags.bNotDamagedByCollisions != 0;
    pSaved->melee             = pPhysical->m_nPhysicalFlags.bNotDamagedByMelee != 0;
    pSaved->explosions        = pPhysical->m_nPhysicalFlags.bIgnoresExplosions != 0;
}

// as FREEZE_CHAR_POSITION and FREEZE_CAR_POSITION do
void HoldPhysical(CPhysical *pPhysical, bool vehicle)
{
    pPhysical->m_nPhysicalFlags.bCoorsFrozenByScript    = 1;
    pPhysical->m_nPhysicalFlags.bNotDamagedByBullets    = 1;
    pPhysical->m_nPhysicalFlags.bNotDamagedByFlames     = 1;
    pPhysical->m_nPhysicalFlags.bNotDamagedByCollisions = 1;
    pPhysical->m_nPhysicalFlags.bNotDamagedByMelee      = 1;
    pPhysical->m_nPhysicalFlags.bIgnoresExplosions      = 1;
    if (vehicle)
    {
        pPhysical->m_nPhysicalFlags.bInfiniteMass      = 1;
        pPhysical->m_nPhysicalFlags.bInfiniteMassFixed = 1;
        pPhysical->SkipPhysics();
        pPhysical->SetTurnSpeed(0.0f, 0.0f, 0.0f);
    }
    pPhysical->SetMoveSpeed(0.0f, 0.0f, 0.0f);
}

void ReleasePhysical(CPhysical *pPhysical, const SavedPhysical &saved)
{
    pPhysical->SetMoveSpeed(0.0f, 0.0f, 0.0f);
    pPhysical->m_nPhysicalFlags.bCoorsFrozenByScript    = saved.frozen ? 1 : 0;
    pPhysical->m_nPhysicalFlags.bInfiniteMass           = saved.infiniteMass ? 1 : 0;
    pPhysical->m_nPhysicalFlags.bInfiniteMassFixed      = saved.infiniteMassFixed ? 1 : 0;
    pPhysical->m_nPhysicalFlags.bNotDamagedByBullets    = saved.bullets ? 1 : 0;
    pPhysical->m_nPhysicalFlags.bNotDamagedByFlames     = saved.flames ? 1 : 0;
    pPhysical->m_nPhysicalFlags.bNotDamagedByCollisions = saved.collisions ? 1 : 0;
    pPhysical->m_nPhysicalFlags.bNotDamagedByMelee      = saved.melee ? 1 : 0;
    pPhysical->m_nPhysicalFlags.bIgnoresExplosions      = saved.explosions ? 1 : 0;
}

void KeepVehicle(CVehicle *pVehicle)
{
    if (!pVehicle || s_vehicleCount >= kMaxVehicles)
        return;
    SavedVehicle &saved = s_vehicles[s_vehicleCount++];
    saved.ref    = CPools::GetVehicleRef(pVehicle);
    saved.locked = pVehicle->m_nVehicleFlags.bIsLocked != 0;
    saved.health = pVehicle->m_nHealth;
    SavePhysical(pVehicle, &saved.flags);
}

void HoldPlayer(CPlayerPed *pPed)
{
    HoldPhysical(pPed, false);
    pPed->m_nHealth = s_pedHealth;
    pPed->m_nArmour = s_pedArmour;
    for (int i = 0; i < s_vehicleCount; i++)
    {
        CVehicle *pVehicle = CPools::GetVehicle(s_vehicles[i].ref);
        if (!pVehicle)
            continue;
        HoldPhysical(pVehicle, true);
        pVehicle->m_nVehicleFlags.bIsLocked = true;  // what the traffic's clean-up asks: the camera is far from it
        pVehicle->m_nHealth = s_vehicles[i].health;
    }
}

void ReleasePlayer()
{
    if (!s_frozen)
        return;
    s_frozen = false;
    CPlayerPed *pPed = FindPlayerPed();
    if (pPed && pPed == s_ped)
        ReleasePhysical(pPed, s_pedFlags);
    for (int i = 0; i < s_vehicleCount; i++)
    {
        CVehicle *pVehicle = CPools::GetVehicle(s_vehicles[i].ref);
        if (!pVehicle)
            continue;
        pVehicle->SetTurnSpeed(0.0f, 0.0f, 0.0f);
        ReleasePhysical(pVehicle, s_vehicles[i].flags);
        pVehicle->m_nVehicleFlags.bIsLocked = s_vehicles[i].locked;
    }
    s_vehicleCount = 0;
}

// ---------------------------------------------------------------------------------------------------------------------
// The world
// ---------------------------------------------------------------------------------------------------------------------

void SaveWorld(CPlayerPed *pPed)
{
    s_ped       = pPed;
    s_pedHealth = pPed->m_nHealth;
    s_pedArmour = pPed->m_nArmour;
    SavePhysical(pPed, &s_pedFlags);
    s_vehicleCount = 0;
    CVehicle *pVehicle = FindVehicleToKeep(pPed);
    if (pVehicle)
    {
        KeepVehicle(pVehicle);
        KeepVehicle(pVehicle->m_pVehicleBeingTowed);
        KeepVehicle(pVehicle->m_pTowingVehicle);
    }
    s_home = pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle ? pPed->m_pMyVehicle->GetPosition()
                                                               : pPed->GetPosition();

    // the adrenaline pill's slow motion isn't the world's: CPlayerPed sets it each frame, and 1 when the pill ends
    s_timeScale     = pPed->GetPlayerData()->m_bAdrenaline ? 1.0f : CTimer::GetTimeScale();
    s_carDensity    = CCarCtrl::CarDensityMultiplier;
    s_pedDensity    = CPopulation::PedDensityMultiplier;
    s_aroundCamera  = CCarCtrl::bCarsGeneratedAroundCamera;
    // the hours the passes jump over aren't hours without food
    s_timeLastEaten = CWorld::Players[0].TimeLastEaten;
    s_eatenPending  = true;

    s_clockMonths      = CClock::ms_nGameClockMonths;
    s_clockDays        = CClock::ms_nGameClockDays;
    s_clockHours       = CClock::ms_nGameClockHours;
    s_clockMinutes     = CClock::ms_nGameClockMinutes;
    s_clockDay         = CClock::CurrentDay;
    s_clockSinceMinute = CTimer::GetTimeInMilliseconds() - CClock::ms_nLastClockTick;

    s_weatherOld           = CWeather::OldWeatherType;
    s_weatherNew           = CWeather::NewWeatherType;
    s_weatherForced        = CWeather::ForcedWeatherType;
    s_weatherInList        = CWeather::WeatherTypeInList;
    s_weatherInterpolation = CWeather::InterpolationValue;
    s_weatherRain          = CWeather::Rain;
    s_weatherSandstorm     = CWeather::Sandstorm;

    // set aside by hand: the game's own ways to clear them count in the stats
    CWanted *pWanted = FindPlayerWanted();
    s_wantedPoints   = pWanted->m_nWantedLevel;
    s_wantedLevel    = pWanted->m_WantedLevel;
    s_wantedCounting = pWanted->m_bTimeCounting;
    s_wantedChase    = pWanted->current_chase_time;

    s_held   = true;
    s_frozen = true;
}

void HoldWanted()
{
    CWanted *pWanted = FindPlayerWanted();
    pWanted->m_nWantedLevel  = 0;
    pWanted->m_WantedLevel   = WANTED_CLEAN;
    pWanted->m_bTimeCounting = false;
    pWanted->ClearQdCrimes();
}

void HoldWorld(const Pass &pass)
{
    CTimer::SetTimeScale(1.0f);
    CCarCtrl::CarDensityMultiplier       = 1.0f;
    CPopulation::PedDensityMultiplier    = 1.0f;
    CCarCtrl::bCarsGeneratedAroundCamera = true;
    CWorld::Players[0].TimeLastEaten     = 1;  // not 0: that is a meal just eaten (WorkOutEnergyFromHunger)

    // CClock::Update and CWeather::Update come after this in the frame
    CClock::ms_nGameClockHours   = (uint8)pass.hour;
    CClock::ms_nGameClockMinutes = (uint8)pass.minute;
    CClock::ms_nLastClockTick    = CTimer::GetTimeInMilliseconds();
    CWeather::OldWeatherType     = pass.oldWeather;
    CWeather::NewWeatherType     = pass.newWeather;
    CWeather::ForcedWeatherType  = pass.newWeather;
    CWeather::InterpolationValue = pass.minute / 60.0f;
    HoldWanted();
}

void RestoreWorld()
{
    CTimer::SetTimeScale(s_timeScale > 0.0f ? s_timeScale : 1.0f);
    CCarCtrl::CarDensityMultiplier       = s_carDensity;
    CPopulation::PedDensityMultiplier    = s_pedDensity;
    CCarCtrl::bCarsGeneratedAroundCamera = s_aroundCamera;

    CClock::ms_nGameClockMonths  = s_clockMonths;
    CClock::ms_nGameClockDays    = s_clockDays;
    CClock::ms_nGameClockHours   = s_clockHours;
    CClock::ms_nGameClockMinutes = s_clockMinutes;
    CClock::CurrentDay           = s_clockDay;
    CClock::ms_nLastClockTick    = CTimer::GetTimeInMilliseconds() - s_clockSinceMinute;

    CWeather::OldWeatherType     = s_weatherOld;
    CWeather::NewWeatherType     = s_weatherNew;
    CWeather::ForcedWeatherType  = s_weatherForced;
    CWeather::WeatherTypeInList  = s_weatherInList;
    CWeather::InterpolationValue = s_weatherInterpolation;
    CWeather::Rain               = s_weatherRain;
    CWeather::Sandstorm          = s_weatherSandstorm;

    CPlayerPed *pPed = FindPlayerPed();
    if (!pPed || pPed != s_ped)
        return;
    pPed->m_nHealth = s_pedHealth;
    pPed->m_nArmour = s_pedArmour;
    if (s_wantedLevel != WANTED_CLEAN || s_wantedPoints > 0)
    {
        // the level is set ahead of UpdateWantedLevel, which counts only a change of it
        CWanted *pWanted = FindPlayerWanted();
        pWanted->m_nWantedLevel             = s_wantedPoints;
        pWanted->m_WantedLevel              = s_wantedLevel;
        pWanted->m_bTimeCounting            = s_wantedCounting;
        pWanted->current_chase_time         = s_wantedChase;
        pWanted->current_chase_time_counter = CTimer::GetTimeInMilliseconds();
        pWanted->UpdateWantedLevel();
    }
}

// Everything round `pos`, as the menu's teleport loads it, with CJ's own ground kept: the store's extra position is for
// that. The clear-out before it lets every run load the same
void LoadAround(const CVector &pos)
{
    const uint32 kKeepFlags = STRFLAG_DONTDELETE | STRFLAG_MISSION_REQUIRED | STRFLAG_FORCE_LOAD |
                              STRFLAG_PRIORITY_LOAD | STRFLAG_LOADSCENE;
    CTimer::Suspend();
    CStreaming::FlushRequestList();
    CStreaming::DeleteAllRwObjects();
    for (int i = 0; i < 256; i++)
    {
        if (!CStreaming::RemoveLeastUsedModel(kKeepFlags))
            break;
    }
    CColStore::AddCollisionNeededAtPosn(s_home);
    CIplStore::AddIplsNeededAtPosn(s_home);
    CColStore::RequestCollision(pos, AREA_MAIN_MAP);
    CStreaming::LoadSceneCollision(pos);
    CStreaming::LoadScene(pos);
    CTimer::Resume();
}

// ---------------------------------------------------------------------------------------------------------------------
// The camera's way
// ---------------------------------------------------------------------------------------------------------------------

float FlatDistance(const float *a, const float *b)
{
    return sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]));
}

void GetNode(CNodeAddress address, float *out)
{
    const CVector pos = ThePaths.FindNodePointer(address)->GetCoors();
    out[0] = pos.x;
    out[1] = pos.y;
    out[2] = pos.z;
}

// From one node over the next, always the link that goes on the straightest, until `needed` metres or a sharp corner.
// Returns the length, and in *pTurn the turns of it in radians
float TraceRoad(CNodeAddress from, CNodeAddress next, float needed, float nodes[kMaxNodes][3], int *pCount, float *pTurn)
{
    int   count  = 0;
    float length = 0.0f;
    float turn   = 0.0f;
    GetNode(from, nodes[count++]);
    CNodeAddress previous = from, current = next;
    while (count < kMaxNodes)
    {
        GetNode(current, nodes[count]);
        const float step = FlatDistance(nodes[count], nodes[count - 1]);
        if (step > 0.5f)
        {
            length += step;
            count++;
        }
        if (length >= needed || count < 2)
            break;

        const float *a = nodes[count - 2], *b = nodes[count - 1];
        const float span = FlatDistance(a, b);
        const float dirX = (b[0] - a[0]) / span, dirY = (b[1] - a[1]) / span;
        const CPathNode *pNode = ThePaths.FindNodePointer(current);
        CNodeAddress best;
        float bestDot = 0.5f;  // no corner over 60 degrees
        for (int i = 0; i < pNode->NumberAdjNodes; i++)
        {
            const CNodeAddress link = ThePaths.pAdjacentNodes[current.GetRegion()][pNode->IndexAdjacentNodes + i];
            if (link.IsEmpty() || link == previous || !ThePaths.IsRegionLoaded(link))
                continue;
            float to[3];
            GetNode(link, to);
            const float distance = FlatDistance(to, b);
            if (distance < 0.5f)
                continue;
            const float dot = ((to[0] - b[0]) * dirX + (to[1] - b[1]) * dirY) / distance;
            if (dot > bestDot)
            {
                bestDot = dot;
                best    = link;
            }
        }
        if (best.IsEmpty())
            break;
        turn += acosf(bestDot > 1.0f ? 1.0f : bestDot);
        previous = current;
        current  = best;
    }
    *pCount = count;
    *pTurn  = turn;
    return length;
}

void SamplePath(float metres, float *out)
{
    float at = metres / kPathStep;
    if (at < 0.0f)
        at = 0.0f;
    if (at > (float)(s_pathCount - 1))
        at = (float)(s_pathCount - 1);
    int index = (int)at;
    if (index > s_pathCount - 2)
        index = s_pathCount - 2;
    const float part = at - index;
    for (int k = 0; k < 3; k++)
        out[k] = s_path[index][k] + (s_path[index + 1][k] - s_path[index][k]) * part;
}

// the nodes as points 2 m apart, with the corners rounded off
void MakePath(const float nodes[kMaxNodes][3], int count)
{
    static float raw[kMaxPath][3];
    int   used  = 0;
    int   node  = 0;
    float start = 0.0f;  // of the stretch from `node`, along the road
    for (int i = 0; i < kMaxPath; i++)
    {
        const float at = i * kPathStep;
        while (node < count - 1 && at > start + FlatDistance(nodes[node], nodes[node + 1]))
        {
            start += FlatDistance(nodes[node], nodes[node + 1]);
            node++;
        }
        if (node >= count - 1)
            break;
        const float part = (at - start) / FlatDistance(nodes[node], nodes[node + 1]);
        for (int k = 0; k < 3; k++)
            raw[i][k] = nodes[node][k] + (nodes[node + 1][k] - nodes[node][k]) * part;
        used++;
    }

    const int kReach = 5;  // 10 m either way
    for (int i = 0; i < used; i++)
    {
        int reach = kReach;
        if (i < reach)
            reach = i;
        if (used - 1 - i < reach)
            reach = used - 1 - i;
        for (int k = 0; k < 3; k++)
        {
            float sum = 0.0f;
            for (int j = i - reach; j <= i + reach; j++)
                sum += raw[j][k];
            s_path[i][k] = sum / (float)(2 * reach + 1);
        }
    }
    s_pathCount = used;
}

void GetCameraAt(const Pass &pass, float part, CVector *pPos, CVector *pLook)
{
    if (s_pathTravel > 0.0f)
    {
        float pos[3], look[3];
        SamplePath(s_pathTravel * part, pos);
        SamplePath(s_pathTravel * part + kLookAhead, look);
        *pPos  = CVector(pos[0], pos[1], pos[2] + pass.height + s_lift);
        *pLook = CVector(look[0], look[1], look[2] + pass.height * 0.6f + s_lift * 0.5f);
        return;
    }
    const float heading = (pass.panFrom + (pass.panTo - pass.panFrom) * part) * kPi / 180.0f;
    *pPos  = CVector(pass.x, pass.y, pass.z + pass.height + s_lift);
    *pLook = *pPos + CVector(-sinf(heading) * 20.0f, cosf(heading) * 20.0f, -1.6f);
}

bool IsClear(const CVector &from, const CVector &to)
{
    return CWorld::GetIsLineOfSightClear(from, to, true, false, false, false, false, false, true);
}

// how many of the way's stretches (or of the views round the spot) go through a building
int CountBlocked(const Pass &pass)
{
    const int kSteps = 32;
    int blocked = 0;
    CVector last, pos, look;
    GetCameraAt(pass, 0.0f, &last, &look);
    for (int i = 0; i <= kSteps; i++)
    {
        GetCameraAt(pass, (float)i / kSteps, &pos, &look);
        if (s_pathTravel > 0.0f)
        {
            if (i > 0 && !IsClear(last, pos))
                blocked++;
        }
        else
        {
            CVector ahead = look - pos;
            ahead.Normalise();
            if (!IsClear(pos, pos + ahead * 6.0f))
                blocked++;
        }
        last = pos;
    }
    return blocked;
}

// the pass's way, once its nodes and collision are in. Only the game's files tell where the road goes, so the way found is
// in the log
void PlanCamera(const Pass &pass)
{
    s_pathCount  = 0;
    s_pathTravel = 0.0f;
    s_lift       = 0.0f;
    if (pass.road)
    {
        const float travel = pass.speed * pass.seconds;
        const float needed = travel + kLookAhead + 2.0f * kPathStep;
        const CNodeAddress first = ThePaths.FindNodeClosestToCoors(CVector(pass.x, pass.y, pass.z), PFGRAPH_CARS,
                                                                   120.0f, true, false, false, false, true);
        float bestScore = 0.0f;
        if (!first.IsEmpty() && ThePaths.IsRegionLoaded(first))
        {
            static float nodes[kMaxNodes][3];
            const CPathNode *pNode = ThePaths.FindNodePointer(first);
            for (int i = 0; i < pNode->NumberAdjNodes; i++)
            {
                const CNodeAddress link = ThePaths.pAdjacentNodes[first.GetRegion()][pNode->IndexAdjacentNodes + i];
                if (link.IsEmpty() || !ThePaths.IsRegionLoaded(link))
                    continue;
                int   count;
                float turn;
                const float length = TraceRoad(first, link, needed, nodes, &count, &turn);
                const float score  = (length < needed ? length : needed) - turn * 10.0f;
                if (length > 60.0f && score > bestScore)
                {
                    bestScore = score;
                    MakePath(nodes, count);
                }
            }
        }
        if (s_pathCount > 2)
        {
            const float length = (s_pathCount - 1) * kPathStep - kLookAhead;
            s_pathTravel = length < travel ? length : travel;
        }
        if (s_pathTravel < 30.0f)
            s_pathTravel = 0.0f;  // turns on the spot instead
    }

    int blocked = CountBlocked(pass);
    const int blockedAtFirst = blocked;
    float bestLift = 0.0f;
    for (int i = 1; blocked > 0 && i <= 4; i++)
    {
        s_lift = i * 1.5f;
        const int count = CountBlocked(pass);
        if (count < blocked)
        {
            blocked  = count;
            bestLift = s_lift;
        }
    }
    s_lift = bestLift;

    CVector from, to, look;
    GetCameraAt(pass, 0.0f, &from, &look);
    GetCameraAt(pass, 1.0f, &to, &look);
    BENCH_LOG("[Benchmark] %s camera: %s %.0fm (%.0f, %.0f, %.0f) to (%.0f, %.0f, %.0f) blocked=%d->%d lift=%.1f",
              pass.name, s_pathTravel > 0.0f ? "road" : (pass.road ? "no road found, turns" : "turns"), s_pathTravel,
              from.x, from.y, from.z, to.x, to.y, to.z, blockedAtFirst, blocked, s_lift);
}

void PlaceCamera()
{
    const CVector noOffset(0.0f, 0.0f, 0.0f);
    if (!s_tookCamera)
    {
        s_tookCamera  = true;
        s_hasCamera   = false;
        s_cameraTicks = 0;
        TheCamera.SetCamPositionForFixedMode(s_cameraPos, noOffset);
        TheCamera.TakeControlNoEntity(s_cameraLook, CCamera::TRANS_JUMP_CUT, SCRIPT_CAM_CONTROL);
    }
    TheCamera.m_vecFixedModeSource   = s_cameraPos;
    TheCamera.m_vecFixedModeVector   = s_cameraLook;
    TheCamera.m_vecFixedModeUpOffSet = noOffset;
    if (s_hasCamera)
    {
        CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
        cam.m_cvecCamFixedModeSource   = s_cameraPos;
        cam.m_cvecCamFixedModeVector   = s_cameraLook;
        cam.m_cvecCamFixedModeUpOffSet = noOffset;
    }
    // the streaming loads round CJ each frame, and round this too
    CColStore::AddCollisionNeededAtPosn(s_cameraPos);
    CIplStore::AddIplsNeededAtPosn(s_cameraPos);
    ThePaths.SetPathsNeededAtPosition(s_cameraPos);
}

// false: a script or the game has the camera now
bool CheckCamera()
{
    if (!s_tookCamera)
        return true;
    s_cameraTicks++;
    const bool hasCamera = TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FIXED &&
                           TheCamera.WhoIsInControlOfTheCamera == SCRIPT_CAM_CONTROL;
    if (hasCamera)
        s_hasCamera = true;
    else if (s_hasCamera || s_cameraTicks > 10)
        return false;
    const CVector &placed = TheCamera.m_vecFixedModeSource;
    return placed.x == s_cameraPos.x && placed.y == s_cameraPos.y && placed.z == s_cameraPos.z;
}

// ---------------------------------------------------------------------------------------------------------------------
// The numbers
// ---------------------------------------------------------------------------------------------------------------------

int CompareSamples(const void *a, const void *b)
{
    const uint32 left = *(const uint32 *)a, right = *(const uint32 *)b;
    return left < right ? -1 : (left > right ? 1 : 0);
}

// MAX: the best average over kMaxFpsWindow. One frame's own time isn't a rate anyone sees: after a hitch the game may
// have two frames on their way at once, and the second one's time then said 160 FPS
float GetMaxFps(int first, int count, float average)
{
    float best = 0.0f;
    uint32 sum = 0;
    int start = first;
    for (int i = first; i < first + count; i++)
    {
        sum += s_samples[i];
        while (sum - s_samples[start] >= kMaxFpsWindow)
            sum -= s_samples[start++];
        const float fps = (i - start + 1) * 1000000.0f / (float)sum;
        if (sum >= kMaxFpsWindow && fps > best)
            best = fps;
    }
    return best > 0.0f ? best : average;
}

// 1% low: the average of the slowest hundredth of the frames, as FPS
void WorkOutStats(int first, int count, Stats *pStats)
{
    pStats->frames = count;
    pStats->avgFps = pStats->lowFps = pStats->minFps = pStats->maxFps = pStats->avgMs = 0.0f;
    if (count <= 0)
        return;
    memcpy(s_sorted, s_samples + first, count * sizeof(s_samples[0]));
    qsort(s_sorted, count, sizeof(s_sorted[0]), CompareSamples);
    double sum = 0.0, slowSum = 0.0;
    int slow = count / 100;
    if (slow < 1)
        slow = 1;
    for (int i = 0; i < count; i++)
    {
        sum += s_sorted[i];
        if (i >= count - slow)
            slowSum += s_sorted[i];
    }
    pStats->avgMs  = (float)(sum / count / 1000.0);
    pStats->avgFps = (float)(count * 1000000.0 / sum);
    pStats->lowFps = (float)(slow * 1000000.0 / slowSum);
    pStats->minFps = 1000000.0f / (float)s_sorted[count - 1];
    pStats->maxFps = GetMaxFps(first, count, pStats->avgFps);
}

#ifdef __SWITCH__
double ToMs(unsigned long long from, unsigned long long to)
{
    return (double)(to - from) / 1000000.0;
}

void StartSpent()
{
    CarlNXGetFrameTotals(&s_passTotals);
    s_lastTotals = s_passTotals;
}

// a long frame, with what the threads did meanwhile. The game's and the
// drawing's times are the last finished frame's, which is most of this one: a tick comes early in the game's part
void NoteHitch(uint32 us)
{
    CarlNXFrameTotals now;
    CarlNXGetFrameTotals(&now);
    const CarlNXFrameTotals last = s_lastTotals;
    s_lastTotals = now;
    if (us < kHitchUs || s_hitchCount >= kMaxHitches + kMaxPassHitches)
        return;
    Hitch &hitch    = s_hitches[s_hitchCount++];
    hitch.pass      = s_pass;
    hitch.at        = s_elapsed;
    hitch.ms        = us / 1000;
    hitch.game      = (unsigned)ToMs(last.gameNs, now.gameNs);
    hitch.draw      = (unsigned)ToMs(last.drawNs, now.drawNs);
    hitch.card      = (unsigned)ToMs(last.cdWaitNs, now.cdWaitNs);
    hitch.shader    = (unsigned)ToMs(last.shaderNs, now.shaderNs);
    hitch.texture   = (unsigned)ToMs(last.textureNs, now.textureNs);
    hitch.buffer    = (unsigned)ToMs(last.bufferNs, now.bufferNs);
    hitch.swap      = (unsigned)ToMs(last.swapNs, now.swapNs);
    hitch.shaders   = now.shaders - last.shaders;
    hitch.textures  = now.textures - last.textures;
    hitch.texturesNew = now.texturesNew - last.texturesNew;
    hitch.textureKB = (unsigned)((now.textureBytes - last.textureBytes) / 1024);
    hitch.cardReads = now.cdReads - last.cdReads;
}

// of the pass's long frames, those that stand out from its own average are hitches; on a slow pass every frame may be
// long. Asked once the pass is over: against the frames just before it, one right after another went unseen
void FinishHitches(float averageMs)
{
    int kept = s_hitchKept;
    for (int i = s_hitchKept; i < s_hitchCount; i++)
    {
        if (s_hitches[i].ms < averageMs * 1.6f)
            continue;
        s_hitchFound++;
        if (kept < kMaxHitches)
            s_hitches[kept++] = s_hitches[i];
    }
    s_hitchKept = s_hitchCount = kept;
}

void FinishSpent(int frames, float averageMs)
{
    CarlNXFrameTotals now;
    CarlNXGetFrameTotals(&now);
    Spent &spent    = s_spent[s_pass];
    spent.frames    = frames;
    spent.gpuFrames = (int)(now.gpuFrames - s_passTotals.gpuFrames);
    spent.game      = ToMs(s_passTotals.gameNs, now.gameNs);
    // without its waits for the render thread, which has a time of its own
    spent.draw      = ToMs(s_passTotals.drawNs, now.drawNs) - ToMs(s_passTotals.queueWaitNs, now.queueWaitNs);
    spent.limit     = ToMs(s_passTotals.limitNs, now.limitNs);
    spent.swap      = ToMs(s_passTotals.swapNs, now.swapNs);
    spent.render    = (double)averageMs * frames - ToMs(s_passTotals.idleNs, now.idleNs) - spent.swap;
    spent.gpu       = ToMs(s_passTotals.gpuNs, now.gpuNs);
    if (spent.draw < 0.0)
        spent.draw = 0.0;
    if (spent.render < 0.0)
        spent.render = 0.0;
    Spent &all = s_spent[kPassCount];
    all.frames += spent.frames;
    all.gpuFrames += spent.gpuFrames;
    all.game += spent.game;
    all.draw += spent.draw;
    all.limit += spent.limit;
    all.swap += spent.swap;
    all.render += spent.render;
    all.gpu += spent.gpu;
}

// a frame's part, in milliseconds
float PerFrame(double total, int frames)
{
    return frames > 0 ? (float)(total / frames) : 0.0f;
}

// what kept the frames from being shorter. The swap waits only when the GPU is behind or for the screen's next refresh;
// the GPU's time says which. With vsync off a wait is the GPU's, but a short one in most frames, or a long one in a few,
// doesn't make it what the pass was limited by: only when it's longer than what either thread worked. The GPU's time
// can't say it there: at the Gant Bridge it's half of a frame that gets shorter with every step of the upscaler
const char *GetLimitedBy(const Spent &spent, float frameMs)
{
    const float gpu = PerFrame(spent.gpu, spent.gpuFrames), swap = PerFrame(spent.swap, spent.frames);
    if (PerFrame(spent.limit, spent.frames) > frameMs * 0.1f)
        return "limiter";
    if (s_vsync && swap > frameMs * 0.1f)
        return spent.gpuFrames == 0 ? "GPU or vsync" : (gpu > frameMs * 0.8f ? "GPU" : "vsync");
    const double gameThread = spent.game + spent.draw;
    if (!s_vsync && spent.swap > spent.render && spent.swap > gameThread)
        return "GPU";
    return spent.render > gameThread ? "CPU, render thread" : "CPU, game thread";
}
#endif

void ResetLive()
{
    memset(s_buckets, 0, sizeof(s_buckets));
    s_passSumUs = 0;
    s_liveLow   = 0.0f;
    s_nextLow   = 0.5f;
    s_nextShow  = 0.0f;
}

void AddSample(uint32 us)
{
    if (us < 1)
        us = 1;
    if (s_sampleCount < kMaxSamples)
        s_samples[s_sampleCount++] = us;
    s_passSumUs += us;
    int bucket = (int)(us / 100);
    if (bucket > kBuckets - 1)
        bucket = kBuckets - 1;
    s_buckets[bucket]++;

    const float ram = GetRamMB();
    if (ram > s_results[s_pass].peakRamMB)
        s_results[s_pass].peakRamMB = ram;

    if (s_elapsed >= s_nextLow)
    {
        s_nextLow = s_elapsed + 0.5f;
        int left = (s_sampleCount - s_passFirst) / 100;
        if (left < 1)
            left = 1;
        const int slow = left;
        double slowUs = 0.0;
        for (int i = kBuckets - 1; i >= 0 && left > 0; i--)
        {
            const int take = s_buckets[i] < left ? s_buckets[i] : left;
            slowUs += take * (i * 100.0 + 50.0);
            left -= take;
        }
        s_liveLow = (float)(slow * 1000000.0 / slowUs);
    }
}

void UpdateShown(float seconds)
{
    const float ms = seconds * 1000.0f;
    if (s_liveMs <= 0.0f)
        s_liveMs = ms;
    s_liveMs += (ms - s_liveMs) * (1.0f - expf(-ms / 175.0f));
    s_nextShow -= seconds;
    if (s_nextShow <= 0.0f && s_liveMs > 0.0f)
    {
        s_nextShow = 0.1f;
        s_shownMs  = s_liveMs;
        s_shownFps = 1000.0f / s_liveMs;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// The report
// ---------------------------------------------------------------------------------------------------------------------

const char *GetWideScreenText()
{
    return s_wideScreen ? "ON" : "OFF";
}

const char *GetVSyncText()
{
    return s_vsync ? "ON" : "OFF";
}

void GetLimiterText(char *out, int size)
{
    if (s_frameLimit > 0)
        snprintf(out, size, "%d FPS", s_frameLimit);
    else
        snprintf(out, size, "OFF");
}

// "CPU 1020 MHz", or both ends if it changed during the test. "" when it isn't known
void GetClockText(int index, char *out, int size)
{
    static const char *const kNames[3] = { "CPU", "GPU", "RAM" };
    if (s_clockMin[index] <= 0)
        snprintf(out, size, "%s", "");
    else if (s_clockMin[index] == s_clockMax[index])
        snprintf(out, size, "%s %d MHz", kNames[index], s_clockMax[index]);
    else
        snprintf(out, size, "%s %d-%d MHz", kNames[index], s_clockMin[index], s_clockMax[index]);
}

void GetClocksLine(char *out, int size)
{
    out[0] = '\0';
    for (int i = 0; i < 3; i++)
    {
        char text[40];
        GetClockText(i, text, sizeof(text));
        if (!text[0])
            continue;
        const int used = (int)strlen(out);
        snprintf(out + used, size - used, "%s%s", used ? ", " : "", text);
    }
    if (!out[0])
        snprintf(out, size, "%s", "not available");
}

const char *GetResultName(int row)
{
    return row < kPassCount ? kPasses[row].name : "OVERALL";
}

void Append(char *out, int size, const char *format, ...) __attribute__((format(printf, 3, 4)));
void Append(char *out, int size, const char *format, ...)
{
    const int used = (int)strlen(out);
    if (used >= size - 1)
        return;
    va_list args;
    va_start(args, format);
    vsnprintf(out + used, size - used, format, args);
    va_end(args);
}

void WriteReport()
{
    static char report[12288];
    char limiter[16], clocks[128];
    GetLimiterText(limiter, sizeof(limiter));
    GetClocksLine(clocks, sizeof(clocks));
    SYSTEMTIME now;
    GetLocalTime(&now);

    report[0] = '\0';
    Append(report, sizeof(report), "CarlNX v%s benchmark - %04d-%02d-%02d %02d:%02d:%02d\r\n", BENCH_VERSION,
           (int)now.wYear, (int)now.wMonth, (int)now.wDay, (int)now.wHour, (int)now.wMinute, (int)now.wSecond);
    Append(report, sizeof(report), "Device: %s\r\n", s_deviceLine);
    Append(report, sizeof(report), "Clocks: %s\r\n", clocks);
    Append(report, sizeof(report),
           "Widescreen: %s\r\nFrame Limiter: %s\r\nVSync: %s\r\nUpscaler: %s\r\nStreaming budget: %.0f MB\r\n",
           GetWideScreenText(), limiter, GetVSyncText(), BENCH_UPSCALER, GetRamBudgetMB());
    Append(report, sizeof(report), "%-14s %8s %8s %8s %8s %8s %8s %8s %8s\r\n", "Pass", "Avg FPS", "1% Low", "Min",
           "Max", "Avg ms", "RAM MB", "Load ms", "Frames");
    for (int i = 0; i <= kPassCount; i++)
    {
        const Stats &row = s_results[i];
        Append(report, sizeof(report), "%-14s %8.1f %8.1f %8.1f %8.1f %8.2f %8.1f %8.0f %8d\r\n", GetResultName(i),
               row.avgFps, row.lowFps, row.minFps, row.maxFps, row.avgMs, row.peakRamMB, row.loadMs, row.frames);
    }
#ifdef __SWITCH__
    // the frame's milliseconds by where they went. Two threads and the GPU work at the same time: they don't add up
    Append(report, sizeof(report), "%-14s %8s %8s %8s %8s %8s %8s  %s\r\n", "Avg ms", "Game", "Draw", "Render", "Swap",
           "GPU", "Limiter", "Limited by");
    for (int i = 0; i <= kPassCount; i++)
    {
        const Spent &spent = s_spent[i];
        Append(report, sizeof(report), "%-14s %8.2f %8.2f %8.2f %8.2f %8.2f %8.2f  %s\r\n", GetResultName(i),
               PerFrame(spent.game, spent.frames), PerFrame(spent.draw, spent.frames),
               PerFrame(spent.render, spent.frames), PerFrame(spent.swap, spent.frames),
               PerFrame(spent.gpu, spent.gpuFrames), PerFrame(spent.limit, spent.frames),
               GetLimitedBy(spent, s_results[i].avgMs));
    }
    Append(report, sizeof(report), "Hitches (%d ms or longer): %d\r\n", (int)(kHitchUs / 1000), s_hitchFound);
    for (int i = 0; i < s_hitchCount; i++)
    {
        const Hitch &hitch = s_hitches[i];
        Append(report, sizeof(report),
               "%-14s %5.1f s: %u ms (game %u, draw %u, SD %u/%u, shaders %u/%u, textures %u/%u %u KB, %u made new, "
               "buffers %u, swap %u)\r\n",
               GetResultName(hitch.pass), hitch.at, hitch.ms, hitch.game, hitch.draw, hitch.card, hitch.cardReads,
               hitch.shader, hitch.shaders, hitch.texture, hitch.textures, hitch.textureKB, hitch.texturesNew,
               hitch.buffer, hitch.swap);
    }
#endif
    Append(report, sizeof(report), "\r\n");

    BENCH_LOG("[Benchmark] device=\"%s\" clocks=\"%s\" widescreen=%s frame_limiter=%s vsync=%s upscaler=\"%s\" "
              "budget=%.0fMB",
              s_deviceLine, clocks, GetWideScreenText(), limiter, GetVSyncText(), BENCH_UPSCALER, GetRamBudgetMB());
    for (int i = 0; i <= kPassCount; i++)
    {
        const Stats &row = s_results[i];
        BENCH_LOG("[Benchmark] %s: avg=%.1f low1=%.1f min=%.1f max=%.1f ms=%.2f ram=%.1fMB load=%.0fms frames=%d",
                  GetResultName(i), row.avgFps, row.lowFps, row.minFps, row.maxFps, row.avgMs, row.peakRamMB,
                  row.loadMs, row.frames);
    }
#ifdef __SWITCH__
    for (int i = 0; i <= kPassCount; i++)
    {
        const Spent &spent = s_spent[i];
        BENCH_LOG("[Benchmark] %s: game=%.2f draw=%.2f render=%.2f swap=%.2f gpu=%.2f (%d frames) limiter=%.2f "
                  "limited_by=\"%s\"",
                  GetResultName(i), PerFrame(spent.game, spent.frames), PerFrame(spent.draw, spent.frames),
                  PerFrame(spent.render, spent.frames), PerFrame(spent.swap, spent.frames),
                  PerFrame(spent.gpu, spent.gpuFrames), spent.gpuFrames, PerFrame(spent.limit, spent.frames),
                  GetLimitedBy(spent, s_results[i].avgMs));
    }
    PortSwitchKeepShaderList();
#endif

#ifdef __SWITCH__
    s_reportState = PortSwitchAppendReport(BENCH_REPORT_NAME, report) ? 1 : -1;
#else
    FILE *file = fopen(BENCH_REPORT_NAME, "ab");
    const size_t size = strlen(report);
    s_reportState = file && fwrite(report, 1, size, file) == size ? 1 : -1;
    if (file && fclose(file) != 0)
        s_reportState = -1;
#endif
}

// ---------------------------------------------------------------------------------------------------------------------
// The run
// ---------------------------------------------------------------------------------------------------------------------

void BeginPass(int index)
{
    s_pass = index;
    const Pass &pass = kPasses[index];
    memset(&s_results[index], 0, sizeof(s_results[index]));
    s_pathCount  = 0;
    s_pathTravel = 0.0f;
    s_lift       = 0.0f;
    s_elapsed    = 0.0f;
    GetCameraAt(pass, 0.0f, &s_cameraPos, &s_cameraLook);
    CWeather::Rain      = pass.rain;  // it takes seconds to get there by itself
    CWeather::Sandstorm = 0.0f;
    SetState(ST_PLACE);
}

void LoadPass()
{
    const Pass &pass = kPasses[s_pass];
    const unsigned long long before = PortNanoseconds();
    LoadAround(CVector(pass.x, pass.y, pass.z));
    s_results[s_pass].loadMs = SecondsBetween(before, PortNanoseconds()) * 1000.0f;
    PlanCamera(pass);
    GetCameraAt(pass, 0.0f, &s_cameraPos, &s_cameraLook);
    // as after a respawn: the street is filled at once, behind the black screen
    CCarCtrl::CountDownToCarsAtStart      = kSpawnFrames;
    CPopulation::m_CountDownToPedsAtStart = kSpawnFrames;
    s_liveMs = 0.0f;
    ResetLive();
    SetState(ST_WARMUP);
}

void FinishPass()
{
    WorkOutStats(s_passFirst, s_sampleCount - s_passFirst, &s_results[s_pass]);
#ifdef __SWITCH__
    FinishSpent(s_sampleCount - s_passFirst, s_results[s_pass].avgMs);
    FinishHitches(s_results[s_pass].avgMs);
#endif
    if (s_pass + 1 < kPassCount)
    {
        BeginPass(s_pass + 1);
        return;
    }
    Stats &all = s_results[kPassCount];
    WorkOutStats(0, s_sampleCount, &all);
    all.peakRamMB = all.loadMs = all.maxFps = 0.0f;
    for (int i = 0; i < kPassCount; i++)
    {
        if (s_results[i].peakRamMB > all.peakRamMB)
            all.peakRamMB = s_results[i].peakRamMB;
        all.loadMs += s_results[i].loadMs;
        if (s_results[i].maxFps > all.maxFps)
            all.maxFps = s_results[i].maxFps;
    }
    s_reportState = 0;
    s_keysArmed   = false;
    SetState(ST_RESULTS);
}

// CJ is let go only on ground that is there; he hangs where he was until then
void TickThaw(bool anyHeld)
{
    s_stateTicks++;
    CPlayerPed *pPed = FindPlayerPed();
    if (s_frozen && (!pPed || pPed != s_ped))
        s_frozen = false;
    if (s_frozen)
    {
        if (s_stateTicks >= 3 && CColStore::HasCollisionLoaded(s_home, AREA_MAIN_MAP))
            ReleasePlayer();
        else
        {
            HoldPlayer(pPed);
            if (s_stateTicks % 60 == 0)
                CColStore::RequestCollision(s_home, AREA_MAIN_MAP);
        }
    }
    if (s_stateTicks >= 3)  // CPlayerInfo::Process has seen the hour go back
        CarlNXBenchmarkSettle();
    if (!s_frozen && !anyHeld && s_stateTicks >= 4)
    {
        s_state = ST_IDLE;
        s_ped   = NULL;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Drawing: places in the 640 by 448 screen's units, text in pixels
// ---------------------------------------------------------------------------------------------------------------------

enum Align
{
    ALIGN_LEFT,
    ALIGN_CENTRE,
    ALIGN_RIGHT
};

void Rect(float x0, float y0, float x1, float y1, const CRGBA &col)
{
    CSprite2d::DrawRect(CRect(STRETCH_HUD_X(x0), SCALE_HUD_Y(y0), STRETCH_HUD_X(x1), SCALE_HUD_Y(y1)), col);
}

float MeasureText(const char *text, float sx, float sy, uint8 style)
{
    CFont::SetFontStyle(style);
    CFont::SetScale(sx * HUD_SIZE_MULT_X, sy * HUD_MULT_Y);
    return CFont::GetStringWidth((char *)text, true, false);
}

// maxWidth, in the screen's units: narrower letters rather than text over the edge. 0 for none
void Print(float x, float y, const char *text, const CRGBA &col, float sx, float sy, Align align, float maxWidth,
           uint8 style = FO_FONT_STYLE_STANDARD)
{
    float width = MeasureText(text, sx, sy, style);
    if (maxWidth > 0.0f && width > STRETCH_HUD_X(maxWidth))
    {
        sx *= STRETCH_HUD_X(maxWidth) / width;
        width = MeasureText(text, sx, sy, style);
    }
    float left = STRETCH_HUD_X(x);
    if (align == ALIGN_CENTRE)
        left -= width * 0.5f;
    else if (align == ALIGN_RIGHT)
        left -= width;
    CFont::SetOrientation(FO_LEFT);
    CFont::SetColor(col);
    CFont::PrintString(left, SCALE_HUD_Y(y), (char *)text);
}

// parts side by side with a thin line between them, centred on x. The font has no sure `|`
void PrintParts(float x, float y, const char *const *parts, int count, const CRGBA &col, float sx, float sy)
{
    const float gap = SCALE_HUD_X(7.0f);
    float widths[4];
    float total = 0.0f;
    int   shown = 0;
    for (int i = 0; i < count && i < 4; i++)
    {
        widths[i] = parts[i][0] ? MeasureText(parts[i], sx, sy, FO_FONT_STYLE_STANDARD) : 0.0f;
        if (widths[i] > 0.0f)
        {
            total += widths[i];
            shown++;
        }
    }
    if (shown == 0)
        return;
    total += gap * 2.0f * (shown - 1);
    float at = STRETCH_HUD_X(x) - total * 0.5f;
    for (int i = 0; i < count && i < 4; i++)
    {
        if (widths[i] <= 0.0f)
            continue;
        CFont::SetFontStyle(FO_FONT_STYLE_STANDARD);
        CFont::SetScale(sx * HUD_SIZE_MULT_X, sy * HUD_MULT_Y);
        CFont::SetOrientation(FO_LEFT);
        CFont::SetColor(col);
        CFont::PrintString(at, SCALE_HUD_Y(y), (char *)parts[i]);
        at += widths[i];
        if (--shown > 0)
        {
            const float line = at + gap;
            CSprite2d::DrawRect(CRect(line - 0.5f, SCALE_HUD_Y(y + 2.0f), line + 1.0f, SCALE_HUD_Y(y + sy * 17.0f)),
                                CRGBA(col.red, col.green, col.blue, (UInt8)(col.alpha / 2)));
            at += gap * 2.0f;
        }
    }
}

CRGBA GetFpsColour(float fps, float target)
{
    // of 60: green from 50, yellow from 35. Of a limit of 30: from 28 and 20
    const float good = target > 30.0f ? 50.0f : 28.0f;
    const float fair = target > 30.0f ? 35.0f : 20.0f;
    if (fps >= good)
        return CRGBA(0x22, 0xC5, 0x5E, 255);
    if (fps >= fair)
        return CRGBA(0xEA, 0xB3, 0x08, 255);
    return CRGBA(0xEF, 0x44, 0x44, 255);
}

void DrawLoading()
{
    Rect(0.0f, 0.0f, 640.0f, 448.0f, CRGBA(0, 0, 0, 255));
    char text[64];
    snprintf(text, sizeof(text), "BENCHMARK %d/%d", s_pass + 1, kPassCount);
    Print(320.0f, 196.0f, text, CRGBA(150, 165, 180, 255), 0.36f, 0.66f, ALIGN_CENTRE, 600.0f);
    Print(320.0f, 212.0f, kPasses[s_pass].name, CRGBA(255, 255, 255, 255), 0.62f, 1.15f, ALIGN_CENTRE, 600.0f);
}

void DrawOverlay()
{
    const Pass &pass = kPasses[s_pass];
    const bool  running = s_state == ST_RUN;
    const float target  = s_frameLimit == 30 ? 30.0f : 60.0f;
    const CRGBA white(255, 255, 255, 255), soft(195, 206, 220, 255);
    char text[96];

    // top left
    CFont::SetEdge(0);
    const char *kExit = "Press ~o~ to exit benchmark.";
    const float exitWidth = MeasureText(kExit, 0.32f, 0.60f, FO_FONT_STYLE_STANDARD) / HUD_MULT_X;
    Rect(16.0f, 11.0f, 16.0f + exitWidth + 14.0f, 29.0f, CRGBA(0, 0, 0, 175));
    Print(23.0f, 14.0f, kExit, white, 0.32f, 0.60f, ALIGN_LEFT, 0.0f);

    // top right: 25% of the width
    const float x0 = 464.0f, x1 = 624.0f, y0 = 11.0f, y1 = 71.0f;
    const float in0 = x0 + 8.0f, in1 = x1 - 8.0f;
    const float line = 0.7f;
    const CRGBA border(255, 255, 255, 45);
    Rect(x0, y0, x1, y1, CRGBA(10, 14, 20, 185));
    Rect(x0, y0, x1, y0 + line, border);
    Rect(x0, y1 - line, x1, y1, border);
    Rect(x0, y0 + line, x0 + line, y1 - line, border);
    Rect(x1 - line, y0 + line, x1, y1 - line, border);

    snprintf(text, sizeof(text), "PASS %d/%d: %s", s_pass + 1, kPassCount, pass.name);
    Print(in0, y0 + 4.0f, text, white, 0.27f, 0.52f, ALIGN_LEFT, 108.0f);
    if (running)
    {
        const float left = pass.seconds - s_elapsed;
        snprintf(text, sizeof(text), "%.1fs", left > 0.0f ? left : 0.0f);
    }
    else
        snprintf(text, sizeof(text), "WARM UP");
    Print(in1, y0 + 4.0f, text, soft, 0.27f, 0.52f, ALIGN_RIGHT, 34.0f);

    const float barEnd = in1 - 30.0f;
    float part = s_shownFps / target;
    part = part > 1.0f ? 1.0f : (part < 0.0f ? 0.0f : part);
    const CRGBA fpsColour = GetFpsColour(s_shownFps, target);
    Rect(in0, y0 + 20.0f, barEnd, y0 + 25.0f, CRGBA(255, 255, 255, 35));
    Rect(in0, y0 + 20.0f, in0 + (barEnd - in0) * part, y0 + 25.0f, fpsColour);
    snprintf(text, sizeof(text), "%.1f", s_shownFps);
    Print(in1, y0 + 17.5f, text, fpsColour, 0.27f, 0.52f, ALIGN_RIGHT, 28.0f);

    char average[24], low[24], ms[24];
    const int count = s_sampleCount - s_passFirst;
    if (running && count > 0 && s_passSumUs > 0)
        snprintf(average, sizeof(average), "AVG %.1f", (float)(count * 1000000.0 / s_passSumUs));
    else
        snprintf(average, sizeof(average), "AVG --");
    if (running && s_liveLow > 0.0f)
        snprintf(low, sizeof(low), "1%%L %.1f", s_liveLow);
    else
        snprintf(low, sizeof(low), "1%%L --");
    snprintf(ms, sizeof(ms), "%.1fms", s_shownMs);
    const char *const parts[3] = { average, low, ms };
    PrintParts((in0 + in1) * 0.5f, y0 + 30.5f, parts, 3, soft, 0.25f, 0.50f);

    const float ram = GetRamMB(), budget = GetRamBudgetMB();
    part = budget > 0.0f ? ram / budget : 0.0f;
    part = part > 1.0f ? 1.0f : (part < 0.0f ? 0.0f : part);
    Print(in0, y0 + 43.5f, "RAM", soft, 0.25f, 0.50f, ALIGN_LEFT, 20.0f);
    Rect(in0 + 22.0f, y0 + 46.0f, in1 - 44.0f, y0 + 51.0f, CRGBA(255, 255, 255, 35));
    Rect(in0 + 22.0f, y0 + 46.0f, in0 + 22.0f + (in1 - 44.0f - in0 - 22.0f) * part, y0 + 51.0f,
         CRGBA(0x3B, 0x82, 0xF6, 255));
    snprintf(text, sizeof(text), "%.0f/%.0fMB", ram, budget);
    Print(in1, y0 + 43.5f, text, soft, 0.25f, 0.50f, ALIGN_RIGHT, 42.0f);
    CFont::RenderFontBuffer();

    // bottom centre
    CFont::SetDropColor(CRGBA(0, 0, 0, 220));
    CFont::SetDropShadowPosition(2);
    snprintf(text, sizeof(text), "FPS: %.1f", s_shownFps);
    Print(320.0f, 372.0f, text, white, 0.85f, 1.60f, ALIGN_CENTRE, 600.0f);
    CFont::RenderFontBuffer();
    CFont::SetDropShadowPosition(1);
#ifdef __SWITCH__
    snprintf(text, sizeof(text), "%s - CarlNX v%s", s_deviceLine, BENCH_VERSION);
#else
    snprintf(text, sizeof(text), "%s - v%s", s_deviceLine, BENCH_VERSION);
#endif
    Print(320.0f, 404.0f, text, CRGBA(225, 232, 240, 240), 0.36f, 0.68f, ALIGN_CENTRE, 600.0f);

    char clocks[3][24];
    static const char *const kNames[3] = { "CPU", "GPU", "RAM" };
    const char *clockParts[3];
    for (int i = 0; i < 3; i++)
    {
        clocks[i][0] = '\0';
        if (s_clock[i] > 0)
            snprintf(clocks[i], sizeof(clocks[i]), "%s %d MHz", kNames[i], s_clock[i]);
        clockParts[i] = clocks[i];
    }
    PrintParts(320.0f, 421.0f, clockParts, 3, CRGBA(195, 206, 220, 230), 0.32f, 0.60f);
    CFont::RenderFontBuffer();
    CFont::SetDropShadowPosition(0);
}

void DrawResults()
{
    const CRGBA white(255, 255, 255, 255), soft(195, 206, 220, 255), gold(245, 200, 90, 255);
    char text[160], other[128];

    CFont::SetEdge(0);
    Rect(0.0f, 0.0f, 640.0f, 448.0f, CRGBA(6, 10, 16, 235));
    Print(320.0f, 34.0f, "BENCHMARK RESULTS", white, 0.62f, 1.15f, ALIGN_CENTRE, 600.0f);

    snprintf(text, sizeof(text), "Device: %s - CarlNX v%s", s_deviceLine, BENCH_VERSION);
    Print(320.0f, 64.0f, text, soft, 0.34f, 0.64f, ALIGN_CENTRE, 590.0f);
    GetClocksLine(other, sizeof(other));
    snprintf(text, sizeof(text), "Clocks: %s", other);
    Print(320.0f, 80.0f, text, soft, 0.34f, 0.64f, ALIGN_CENTRE, 590.0f);
    GetLimiterText(other, sizeof(other));
    snprintf(text, sizeof(text), "Widescreen: %s  -  Frame Limiter: %s  -  VSync: %s  -  Upscaler: %s",
             GetWideScreenText(), other, GetVSyncText(), BENCH_UPSCALER);
    Print(320.0f, 96.0f, text, soft, 0.34f, 0.64f, ALIGN_CENTRE, 590.0f);

    static const char *const kColumns[7] = { "AVG FPS", "1% LOW", "MIN", "MAX", "AVG MS", "RAM MB", "LOAD MS" };
    const float x0 = 40.0f, x1 = 600.0f, top = 124.0f, rowHeight = 30.0f;
    const float firstColumn = 222.0f, columnWidth = 62.0f;
    Rect(x0, top, x1, top + 20.0f, CRGBA(255, 255, 255, 28));
    Print(x0 + 8.0f, top + 4.0f, "PASS", gold, 0.30f, 0.56f, ALIGN_LEFT, 120.0f);
    for (int c = 0; c < 7; c++)
        Print(firstColumn + columnWidth * c, top + 4.0f, kColumns[c], gold, 0.30f, 0.56f, ALIGN_RIGHT, 54.0f);

    const float target = s_frameLimit == 30 ? 30.0f : 60.0f;
    for (int i = 0; i <= kPassCount; i++)
    {
        const Stats &row = s_results[i];
        const float y = top + 20.0f + rowHeight * i;
        if (i == kPassCount)
            Rect(x0, y, x1, y + rowHeight, CRGBA(0x3B, 0x82, 0xF6, 60));
        else if (i & 1)
            Rect(x0, y, x1, y + rowHeight, CRGBA(255, 255, 255, 12));
        const float textY = y + 8.0f;
        if (i < kPassCount)
            snprintf(text, sizeof(text), "%d. %s", i + 1, GetResultName(i));
        else
            snprintf(text, sizeof(text), "%s", GetResultName(i));
        Print(x0 + 8.0f, textY, text, white, 0.34f, 0.64f, ALIGN_LEFT, 120.0f);

        const float values[7] = { row.avgFps, row.lowFps, row.minFps, row.maxFps, row.avgMs, row.peakRamMB,
                                  row.loadMs };
        for (int c = 0; c < 7; c++)
        {
            snprintf(text, sizeof(text), c == 6 ? "%.0f" : "%.1f", values[c]);
            Print(firstColumn + columnWidth * c, textY, text, c < 2 ? GetFpsColour(values[c], target) : white, 0.34f,
                  0.64f, ALIGN_RIGHT, 54.0f);
        }
    }

#ifdef __SWITCH__
    const Spent &spent = s_spent[kPassCount];
    snprintf(text, sizeof(text), "Per frame: game %.1f ms - render %.1f ms - GPU %.1f ms   -   Limited by: %s",
             PerFrame(spent.game + spent.draw, spent.frames), PerFrame(spent.render, spent.frames),
             PerFrame(spent.gpu, spent.gpuFrames), GetLimitedBy(spent, s_results[kPassCount].avgMs));
    Print(320.0f, 332.0f, text, soft, 0.32f, 0.60f, ALIGN_CENTRE, 590.0f);
#endif

    const char *saved = "Saving...";
    if (s_reportState > 0)
        saved = "Saved to the benchmark report in switch/CarlNX";
    else if (s_reportState < 0)
        saved = "The report was not saved";
    Print(320.0f, 350.0f, saved, s_reportState < 0 ? CRGBA(0xEF, 0x44, 0x44, 255) : soft, 0.32f, 0.60f, ALIGN_CENTRE,
          590.0f);
    Print(320.0f, 384.0f, "~x~ / ~o~ CLOSE", white, 0.38f, 0.72f, ALIGN_CENTRE, 590.0f);
    CFont::RenderFontBuffer();
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------

const char *CarlNXBenchmarkGetError()
{
    if (s_state != ST_IDLE)
        return "Benchmark: wait a moment";
    return GetStartError(FindPlayerPed());
}

void CarlNXBenchmarkStart()
{
    if (s_state != ST_IDLE)
        return;
    s_pass       = 0;
    s_keysArmed  = false;
    s_notice[0]  = '\0';
    s_tookCamera = s_hasCamera = false;
    s_docked     = QueryDocked() != 0;
    s_awayCount  = QueryAwayCount();
    s_frameLimit = GetFrameLimit();
    s_wideScreen = FrontEndMenuManager.m_PrefsUseWideScreen != 0;
#ifdef __SWITCH__
    s_vsync      = GetVSyncSetting() != 0;
#endif
    s_clocksNs   = 0;
    for (int i = 0; i < 3; i++)
        s_clock[i] = s_clockMin[i] = s_clockMax[i] = -1;
    s_sampleCount = s_passFirst = 0;
    memset(s_results, 0, sizeof(s_results));
#ifdef __SWITCH__
    memset(s_spent, 0, sizeof(s_spent));
    s_hitchCount = s_hitchKept = s_hitchFound = 0;
#endif
    MakeDeviceLine();
    BENCH_LOG("[Benchmark] start: %s", s_deviceLine);
    SetState(ST_STARTING);
}

bool CarlNXBenchmarkIsActive()
{
    return s_state != ST_IDLE && s_state != ST_THAW;
}

bool CarlNXBenchmarkNeedsTick()
{
    return s_state != ST_IDLE;
}

const char *CarlNXBenchmarkTakeNotice()
{
    static char taken[sizeof(s_notice)];
    if (!s_notice[0])
        return NULL;
    memcpy(taken, s_notice, sizeof(taken));
    s_notice[0] = '\0';
    return taken;
}

void CarlNXBenchmarkSettle()
{
    if (s_state != ST_THAW || !s_eatenPending)
        return;
    s_eatenPending = false;
    CWorld::Players[0].TimeLastEaten = s_timeLastEaten;
}

void CarlNXBenchmarkEnd(const char *reason, bool restoreScene)
{
    if (s_state == ST_IDLE)
        return;
    if (s_state == ST_THAW)
    {
        if (!restoreScene)
        {
            CarlNXBenchmarkSettle();
            ReleasePlayer();
            s_state = ST_IDLE;
            s_ped   = NULL;
        }
        return;
    }

    const bool finished = s_state == ST_RESULTS;
    BENCH_LOG("[Benchmark] end: %s%s", reason, finished ? "" : " (nothing recorded)");
    if (finished)
        snprintf(s_notice, sizeof(s_notice), "%s", "Benchmark finished");
    else
        snprintf(s_notice, sizeof(s_notice), "Benchmark stopped: %s", reason);

    if (s_held)
    {
        s_held = false;
        // first: whoever has the camera now keeps it
        const bool ownsCamera = s_tookCamera && CheckCamera();
        CIplStore::ClearIplsNeededAtPosn();
        RestoreWorld();  // ahead of the load: what stands there goes by the hour
        if (restoreScene)
        {
            LoadAround(s_home);
            CCarCtrl::CountDownToCarsAtStart      = 10;
            CPopulation::m_CountDownToPedsAtStart = 10;
            if (ownsCamera)
            {
                const CVector noOffset(0.0f, 0.0f, 0.0f);
                TheCamera.m_vecFixedModeUpOffSet = noOffset;
                TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeUpOffSet = noOffset;
                TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
                TheCamera.RestoreWithJumpCut();
            }
        }
    }
    s_tookCamera = s_hasCamera = false;
    SetState(ST_THAW);
    if (!restoreScene)
    {
        CarlNXBenchmarkSettle();
        ReleasePlayer();
        s_state = ST_IDLE;
        s_ped   = NULL;
    }
}

void CarlNXBenchmarkTick(bool btnA, bool btnB, bool anyHeld)
{
    if (s_state == ST_IDLE)
        return;
    if (s_state == ST_THAW)
    {
        TickThaw(anyHeld);
        return;
    }

    const unsigned long long now = PortNanoseconds();
    CPlayerPed *pPed = FindPlayerPed();
    s_stateTicks++;

    if (!btnA && !btnB)
        s_keysArmed = true;
    else if (s_keysArmed && (btnB || (btnA && s_state == ST_RESULTS)))
    {
        CarlNXBenchmarkEnd(s_state == ST_RESULTS ? "closed" : "cancelled", true);
        return;
    }

    const char *why = GetWorldError(pPed);
    if (!why && s_held && pPed != s_ped)
        why = "the player changed";
    if (!why && QueryAwayCount() != s_awayCount)
        why = "the console was away";
    if (!why && s_state != ST_RESULTS && (QueryDocked() != 0) != s_docked)
        why = s_docked ? "undocked during the test" : "docked during the test";
    if (!why && !CheckCamera())
        why = "the game took the camera";

    if (s_state == ST_STARTING)
    {
        if (!why && s_stateTicks < 4)
            return;
        if (!why)
            why = GetPlayerError(pPed);
        if (!why && TheCamera.WhoIsInControlOfTheCamera == SCRIPT_CAM_CONTROL)
            why = "The game uses the camera right now";
        if (why)
        {
            CarlNXBenchmarkEnd(why, true);
            return;
        }
        SaveWorld(pPed);
        BeginPass(0);
    }
    else if (why)
    {
        CarlNXBenchmarkEnd(why, true);
        return;
    }

    const Pass &pass = kPasses[s_pass];
    HoldPlayer(pPed);
    HoldWorld(pass);

    const float frame = SecondsBetween(s_lastTickNs, now);
    s_lastTickNs = now;
    switch (s_state)
    {
    case ST_PLACE:
        PlaceCamera();
        if (s_stateTicks >= 3)  // the camera is there and the screen is black
        {
            LoadPass();
            PlaceCamera();
            s_lastTickNs = PortNanoseconds();
        }
        return;
    case ST_WARMUP:
        PollClocks(now, false);
        if (s_stateTicks > 1)
            UpdateShown(frame);
        PlaceCamera();
        if (SecondsBetween(s_stateNs, now) >= kWarmupSeconds)
        {
            ResetLive();
            s_passFirst = s_sampleCount;
            s_elapsed   = 0.0f;
            SetState(ST_RUN);
        }
        return;
    case ST_RUN:
        if (s_stateTicks <= kSkipFrames)
        {
#ifdef __SWITCH__
            StartSpent();
#endif
            UpdateShown(frame);
            PlaceCamera();
            return;
        }
        // from one tick to the next: the whole frame, its picture and the limiter's wait included
        s_elapsed += frame;
        AddSample((uint32)(frame * 1000000.0f + 0.5f));
#ifdef __SWITCH__
        NoteHitch((uint32)(frame * 1000000.0f + 0.5f));
#endif
        UpdateShown(frame);
        PollClocks(now, true);
        if (s_elapsed >= pass.seconds)
        {
            FinishPass();
            PlaceCamera();
            return;
        }
        GetCameraAt(pass, s_elapsed / pass.seconds, &s_cameraPos, &s_cameraLook);
        PlaceCamera();
        return;
    case ST_RESULTS:
        PlaceCamera();
        if (s_reportState == 0 && s_stateTicks >= 3)  // the screen says so first
            WriteReport();
        return;
    default:
        return;
    }
}

void CarlNXBenchmarkDraw()
{
    if (!CarlNXBenchmarkIsActive())
        return;

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)NULL);

    CFont::SetBackground(false, false);
    CFont::SetProportional(true);
    CFont::SetJustify(false);
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));
    CFont::SetDropShadowPosition(0);
    CFont::SetEdge(0);
    CFont::SetWrapx(SCREEN_WIDTH * 2.0f);  // Print keeps the text in its place
    CFont::SetRightJustifyWrap(0.0f);

    const bool black = s_state == ST_STARTING || s_state == ST_PLACE ||
                       (s_state == ST_WARMUP && SecondsBetween(s_stateNs, PortNanoseconds()) < kBlackSeconds);
    if (black)
        DrawLoading();
    else if (s_state == ST_RESULTS)
        DrawResults();
    else
        DrawOverlay();

    CFont::RenderFontBuffer();
    CFont::SetEdge(0);
    CFont::SetDropShadowPosition(0);
    CFont::SetWrapx(SCREEN_WIDTH);
}

#endif
