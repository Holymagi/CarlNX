// CarlNX (Switch port): the L3 + R3 Debug / Cheat Menu (v0.6.0). A 2-column master-detail overlay: a category sidebar
// and an item pane, a compact telemetry header, an optional Action Log feed, a safe player skin changer and ped
// spawner, and native CCheat hooks. Port-only code: nothing here is part of the original game.
//
// Pad.cpp owns the L3 + R3 toggle, the input-bleed suppression and the release latches; it calls
// CarlNXDebugMenuOnToggle / CarlNXDebugMenuOnInput / CarlNXDebugMenuOnTouch / CarlNXDebugMenuTickCheats. hud.cpp draws
// the menu and the
// FPS / watermark overlay through the CarlNXHud* / CarlNXTelemetry* functions below.
#ifdef __SWITCH__

#include "hud.h"
#include "../Control/cheat.h"
#include "../Animation/CutsceneMgr.h"
#include "../Audio/PC/GameAudioEvents.h"
#include "../Audio/AudioEngine.h"
#include "../Audio/AEUserRadioTrackManager.h"
#include "../Audio/CarlNXWalkman.h"
#include "../Audio/RadioStations.h"
#include "../Buildings/IplStore.h"
#include "../Clothes/clothes.h"
#include "../Collision/ColStore.h"
#include "../Collision/TempColModels.h"
#include "../Control/commands.h"
#include "../Control/entryexits.h"
#include "../Control/replay.h"
#include "../Control/script.h"
#include "../Control/shopping.h"
#include "../Core/Camera.h"
#include "../Core/CarlNXTouch.h"
#include "../Core/Clock.h"
#include "../Core/FileMgr.h"
#include "../Core/Game.h"
#include "../Core/General.h"
#include "../Core/Pad.h"
#include "../Core/Pools.h"
#include "../Core/Timer.h"
#include "../Core/TimeCycle.h"
#include "../Core/World.h"
#include "../Core/controllerconfig.h"
#include "../Core/player.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/PedModelInfo.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PedType.h"
#include "../Peds/copped.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/population.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/font.h"
#include "../Renderer/sprite2d.h"
#include "../Renderer/weather.h"
#include "../Task/Task.h"
#include "../Text/text.h"
#include "../Vehicles/Vehicle.h"
#include "../Vehicles/WaterLevel.h"
#include "../Weapons/WeaponInfo.h"
#include "../Core/ModelIds.h"
#include "../Core/Stats.h"
#include "CarlNXBenchmark.h"
#include "CarlNXFrameOverlay.h"
#include "CarlNXPose.h"
#include "Frontend.h"
#include "menusystem.h"
#include "Radar.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

LONG ReadRegistryValue(const char *name, void *data, DWORD *type, DWORD size);
LONG WriteRegistryString(const char *name, const char *value);

extern bool portRateTrace;  // osw_linux.cpp: on while ShowFPS or this menu is (SwitchTraceFrame)

extern "C" {
void PortSwitchLog(const char *format, ...) __attribute__((format(printf, 1, 2)));
void PortSwitchQuerySysInfo(int *outAppletType, int *outDocked,
                            double *outFreeMB, double *outUsedMB, double *outTotalMB);
void PortSwitchQueryHwInfo(int *outCpuMHz, int *outGpuMHz, int *outTempC, int *outBatteryPct);
void PortSwitchRumbleTrigger(int profile, float intensity, int durationMs);
int  PortSwitchShowCheatKeyboard(char *out, int outSize);  // switch_boot.c: 1 confirmed, 0 cancelled, -1 failed
int  PortSwitchIsDocked(void);
unsigned PortSwitchAwayCount(void);  // how often the game was left for the HOME menu or sleep
// port/linux/renderer/glue/rwmbr_os.cpp: 0 is OFF
int         PortUpscalerMode();
void        PortUpscalerSetMode(int mode);
int         PortUpscalerNext(int mode, int direction);
const char *PortUpscalerName(int mode);
int         PortUpscalerPreset();
void        PortUpscalerSetPreset(int preset);
int         PortUpscalerNextPreset(int direction);
const char *PortUpscalerPresetName();  // NULL in a mode without presets, OFF and AMD CAS

int g_carlNXDebugMenuOpen   = 0;
int g_carlNXActiveCheatMask = 0;
}

namespace {

// ---------------------------------------------------------------------------------------------------------------------
// Categories and items
// ---------------------------------------------------------------------------------------------------------------------

enum CarlNXDebugCategory
{
    CAT_PLAYER = 0,
    CAT_CHARACTER,
    CAT_WANTED,
    CAT_WEAPONS,
    CAT_VEHICLES,
    CAT_WORLD,
    CAT_PEDS,
    CAT_TELEPORT,
    CAT_SETTINGS,
    CAT_AUDIO,
    CAT_SPAWNER,  // v0.7.0: appended after AUDIO, as DbgLastCategory in settings.ini is an index into these
    CAT_MISSIONS,  // v0.8.1: appended, for the same reason
    CAT_INTERIORS,
    CAT_FREECAM,
    CAT_CREDITS,
    CAT_COUNT
};

static const char *const kCategoryNames[CAT_COUNT] = {
    "PLAYER", "CHARACTER", "WANTED", "WEAPONS", "VEHICLES", "WORLD", "PED / TRAFFIC", "TELEPORT", "SETTINGS",
    "AUDIO", "SPAWNER", "MISSIONS", "INTERIORS", "FREECAM", "CREDITS",
};

enum CarlNXDebugCheatMask
{
    DBG_CHEAT_MASK_NEVER_WANTED = 1 << 0,
    DBG_CHEAT_MASK_INF_AMMO     = 1 << 1,
    DBG_CHEAT_MASK_GOD_MODE     = 1 << 2,
    DBG_CHEAT_MASK_SKIN         = 1 << 3,
    DBG_CHEAT_MASK_KB_RESULT    = 1 << 4,  // a cheat keyboard result waits for CarlNXDebugMenuTickCheats
    DBG_CHEAT_MASK_MISSION      = 1 << 5,  // so does a mission to start
    DBG_CHEAT_MASK_REAL_CLOCK   = 1 << 6,
    DBG_CHEAT_MASK_FREECAM      = 1 << 7,
    DBG_CHEAT_MASK_MISSION_FADE = 1 << 8,  // a mission of the menu's may leave the screen black when it ends
    DBG_CHEAT_MASK_BENCHMARK   = 1 << 9
};

enum CarlNXDebugItemKind
{
    IK_HEADER = 0,
    IK_ITEM
};

enum CarlNXDebugItemId
{
    IT_NONE = 0,

    // PLAYER
    IT_CHEAT_KEYBOARD,
    IT_HEAL_MONEY,
    IT_HEAL,
    IT_SUICIDE,
    IT_GOD_MODE,
    IT_INF_OXYGEN,
    IT_NEVER_HUNGRY,
    IT_MEGA_JUMP,
    IT_MEGA_PUNCH,
    IT_MAX_RESPECT,
    IT_MAX_SEXAPPEAL,
    IT_MAX_STAMINA,
    IT_MAX_MUSCLE,
    IT_FAT,
    IT_SKINNY,

    // CHARACTER
    IT_RESTORE_CJ,
    IT_TF_MODE,
    IT_PED_ID,
    IT_PED_APPLY,
    IT_PED_SPAWN,
    IT_PED_CLEAR,

    // WANTED
    IT_CLEAR_WANTED,
    IT_WANTED_UP,
    IT_WANTED_MAX,
    IT_NEVER_WANTED,

    // WEAPONS
    IT_WEAP1,
    IT_WEAP2,
    IT_WEAP3,
    IT_INF_AMMO,
    IT_HITMAN,
    IT_DRIVEBY,
    IT_PARACHUTE,
    IT_JETPACK,

    // VEHICLES
    IT_REPAIR,
    IT_FLIP,
    IT_DOORS,
    IT_BLOWUP,
    IT_NITRO,
    IT_FLYING_CARS,
    IT_DRIVE_WATER,
    IT_INVISIBLE_CARS,
    IT_SMASH_BOOM,
    IT_INSANE_HANDLING,
    IT_VEH_SKILLS,

    // WORLD
    IT_TIME,
    IT_LOCK_MIDNIGHT,
    IT_LOCK_DUSK,
    IT_REAL_CLOCK,
    IT_SPEED,
    IT_WEATHER,

    // PED / TRAFFIC
    IT_RIOT,
    IT_PEDS_ATTACK,
    IT_PEDS_WEAPONS,
    IT_MAYHEM,
    IT_RECRUIT,
    IT_RECRUIT_AK,
    IT_RECRUIT_RPG,
    IT_MAD_DRIVERS,
    IT_GREEN_LIGHTS,
    IT_PINK_TRAFFIC,
    IT_BLACK_TRAFFIC,
    IT_REDUCED_TRAFFIC,

    // TELEPORT
    IT_WAYPOINT,
    IT_SKIP_CUTSCENE,
    IT_CANCEL_MISSION,

    // SETTINGS
    IT_ACTION_LOG,
    IT_FPS,
    IT_WATERMARK,
    IT_RATE_TRACE,
    IT_SAVE,
    IT_DEFAULTS,
    IT_CLEAR_CHEATS,
    IT_BENCHMARK,
    IT_UPSCALER,
    IT_UPSCALER_MODE,

    // AUDIO
    IT_WALKMAN,
    IT_WALKMAN_STATION,
    IT_WALKMAN_STATUS,
    IT_NEXT_USER_TRACK,
    IT_USER_TRACKS,

    // INTERIORS
    IT_RETURN_OUTSIDE,

    // FREECAM
    IT_FC_TOGGLE,
    IT_FC_HIDE_HUD,
    IT_FC_MODE,
    IT_FC_TRACK,
    IT_FC_TIME,
    IT_FC_CLEAN,
    IT_FC_LENS,
    IT_FC_POSE,
    IT_FC_POSE_HOLD,
    IT_FC_SPEED,
    IT_FC_MOVE_PLAYER,

    // CREDITS: a line of text
    IT_CREDIT,

    // ranges
    IT_TF_BASE     = 100,  // + TwinFauza preset index
    IT_SPAWN_BASE  = 200,  // + kVehicleSpawns index
    IT_TP_BASE     = 300,  // + kTeleportPresets index
    IT_WX_BASE     = 400,  // + kWeatherPresets index
    IT_STORY_BASE  = 500,  // + kStoryCharacters index
    IT_MI_BASE     = 600,  // + the mission's index in main.scm (0 to NUM_MULTI_SCRIPTS - 1)
    IT_IN_BASE     = 800   // + s_interiors index
};

struct CarlNXDebugItem
{
    int         kind;
    int         id;
    const char *label;
};

#define DBG_H(label)      { IK_HEADER, IT_NONE, label }
#define DBG_I(id, label)  { IK_ITEM, id, label }

// ---- data tables ----------------------------------------------------------------------------------------------------

struct CarlNXNamedModel
{
    const char *name;
    int32       modelId;
};

// TwinFauza's replaced models/gta3.img ped skins (community tester pack)
static const CarlNXNamedModel kTwinFauzaSkins[] = {
    { "male01",   7 },  { "bfori",    9 },  { "bfyri",   12 }, { "bfyst",   13 },
    { "bmori",   14 },  { "ballas1", 102 }, { "ballas2", 103 }, { "ballas3", 104 },
    { "fam1",   105 },  { "fam2",    106 }, { "fam3",    107 },
};
static const int kTwinFauzaCount = (int)(sizeof(kTwinFauzaSkins) / sizeof(kTwinFauzaSkins[0]));

// v0.8.1: the story's people. peds.ide gives them no model ID: the missions load them by name (LOAD_SPECIAL_CHARACTER)
struct CarlNXStoryCharacter
{
    const char *label;
    const char *model;  // the .dff's name in gta3.img, lower case
};

static const CarlNXStoryCharacter kStoryCharacters[] = {
    { "Sweet",            "sweet" },    { "Big Smoke",        "smoke" },   { "Big Smoke (Vest)", "smokev" },
    { "Ryder",            "ryder" },    { "Ryder (Masked)",   "ryder3" },  { "Kendl",            "kendl" },
    { "Cesar Vialpando",  "cesar" },    { "OG Loc",           "ogloc" },   { "Madd Dogg",        "maddogg" },
    { "Big Bear",         "bb" },       { "Big Bear (Thin)",  "bbthin" },  { "Emmet",            "emmet" },
    { "Tenpenny",         "tenpen" },   { "Pulaski",          "pulaski" }, { "Hernandez",        "hern" },
    { "Catalina",         "cat" },      { "Claude",           "claude" },  { "The Truth",        "truth" },
    { "Zero",             "zero" },     { "Dwayne",           "dwayne" },  { "Jethro",           "jethro" },
    { "Wu Zi Mu",         "wuzimu" },   { "Su Xi Mu",         "suzie" },   { "Jizzy B.",         "jizzy" },
    { "T-Bone Mendez",    "tbone" },    { "Mike Toreno",      "torino" },  { "Ken Rosenberg",    "rose" },
    { "Kent Paul",        "paul" },     { "Maccer",           "maccer" },  { "Johnny Sindacco",  "sindaco" },
    { "Forelli",          "forelli" },
};
static const int kStoryCharacterCount = (int)(sizeof(kStoryCharacters) / sizeof(kStoryCharacters[0]));
// kItemsCharacter lists them one by one
typedef char CarlNXStoryCharactersAreAllListed
    [sizeof(kStoryCharacters) / sizeof(kStoryCharacters[0]) == 31 ? 1 : -1];

// Every model ID is from Core/ModelIds.h (vehicles.ide's order). The official PC cheats' models are the ones cheat.cpp's
// own cheat functions pass to CCheat::VehicleCheat; `fn` is set only where the cheat does more than spawn one model
struct CarlNXVehicleSpawn
{
    const char   *name;
    int32         modelId;
    CheatFunction fn;  // NULL: CCheat::VehicleCheat(modelId), as the official single-model cheats do
};

static const CarlNXVehicleSpawn kVehicleSpawns[] = {
    // official PC vehicle cheats (0..16): VEHICLES
    { "Rhino (Tank)",          MODEL_RHINO,    NULL },  // TankCheat
    { "Hydra",                 MODEL_HYDRA,    NULL },  // FlyboyCheat
    { "Hunter",                MODEL_HUNTER,   NULL },  // ApacheCheat
    { "Vortex Hovercraft",     MODEL_VORTEX,   NULL },  // VortexCheat
    { "Monster Truck",         MODEL_MONSTERA, NULL },  // MonsterTruckCheat
    { "Stunt Plane",           MODEL_STUNT,    NULL },  // StuntPlaneCheat
    { "Quadbike",              MODEL_QUAD,     NULL },  // QuadCheat
    { "Hotring Racer A",       MODEL_HOTRINA,  NULL },  // StockCar3Cheat
    { "Hotring Racer B",       MODEL_HOTRINB,  NULL },  // StockCar4Cheat
    { "Bloodring Banger",      MODEL_BLOODRA,  NULL },  // StockCarCheat
    { "Rancher",               MODEL_RNCHLURE, NULL },  // StockCar2Cheat
    { "Romero (Hearse)",       MODEL_ROMERO,   NULL },  // HearseCheat
    { "Stretch",               MODEL_STRETCH,  NULL },  // LovefistCheat
    { "Trashmaster",           MODEL_TRASH,    NULL },  // TrashmasterCheat
    { "Caddy",                 MODEL_CADDY,    NULL },  // GolfcartCheat
    { "Dozer",                 MODEL_DOZER,    NULL },  // DozerCheat
    { "Tanker + Trailer",      MODEL_PETRO,    CCheat::TankerCheat },
    // motorcycles (17..26): SPAWNER
    { "NRG-500",    MODEL_NRG500,   NULL }, { "PCJ-600",  MODEL_PCJ600,   NULL }, { "FCR-900", MODEL_FCR900,  NULL },
    { "Sanchez",    MODEL_SANCHEZ,  NULL }, { "BF-400",   MODEL_BF400,    NULL }, { "Freeway", MODEL_FREEWAY, NULL },
    { "Wayfarer",   MODEL_WAYFARER, NULL }, { "HPV1000",  MODEL_COPBIKE,  NULL }, { "Faggio",  MODEL_FAGGIO,  NULL },
    { "BMX",        MODEL_BMX,      NULL },
    // popular cars (27..39): SPAWNER
    { "Infernus",   MODEL_INFERNUS, NULL }, { "Turismo",  MODEL_TURISMO,  NULL }, { "Bullet",  MODEL_BULLET,  NULL },
    { "Cheetah",    MODEL_CHEETAH,  NULL }, { "Banshee",  MODEL_BANSHEE,  NULL }, { "Sultan",  MODEL_SULTAN,  NULL },
    { "Elegy",      MODEL_ELEGY,    NULL }, { "Jester",   MODEL_JESTER,   NULL }, { "Savanna", MODEL_SAVANNA, NULL },
    { "Blade",      MODEL_BLADE,    NULL }, { "Sandking", MODEL_SANDKING, NULL }, { "FBI Rancher", MODEL_FBIRANCH, NULL },
    { "Patriot",    MODEL_PATRIOT,  NULL },
    // aircraft / boats (40..45): SPAWNER
    { "Maverick",   MODEL_MAVERICK, NULL }, { "Sparrow",  MODEL_SPARROW,  NULL }, { "Seasparrow", MODEL_SEASPAR, NULL },
    { "Dodo",       MODEL_DODO,     NULL }, { "Shamal",   MODEL_SHAMAL,   NULL }, { "Jetmax",  MODEL_JETMAX,  NULL },
};
static const int kVehicleSpawnCount = (int)(sizeof(kVehicleSpawns) / sizeof(kVehicleSpawns[0]));
// the spawn items' IDs are IT_SPAWN_BASE + index: the table must end before IT_TP_BASE (C++98: no static_assert)
typedef char CarlNXVehicleSpawnsFitTheirIdRange
    [(sizeof(kVehicleSpawns) / sizeof(kVehicleSpawns[0]) == 46 &&
      sizeof(kVehicleSpawns) / sizeof(kVehicleSpawns[0]) <= 100) ? 1 : -1];

struct CarlNXPresetLocation
{
    const char *label;
    float x;
    float y;
    float z;
    float headingDeg;
};

// z is a hint for the ground probe, which starts kPresetProbeUp above it and keeps a hit within 25 m of it. Each spot is
// open ground, or a floor with room over it, in PC v1.0's own collision. Headings: 0 north, 90 west, 180 south, 270 east
static const CarlNXPresetLocation kTeleportPresets[] = {
    // Los Santos (0..9)
    { "Grove Street",         2495.0f, -1687.0f,  13.5f,   0.0f },
    { "Idlewood",             2074.0f, -1793.0f,  13.5f, 270.0f },
    { "LS Downtown",          1484.0f, -1691.0f,  14.0f, 270.0f },
    { "Jefferson",            2221.0f, -1142.3f,  25.7f, 180.0f },
    { "Glen Park",            1964.0f, -1204.0f,  25.7f, 180.0f },
    { "East Beach",           2796.0f, -1481.0f,  21.0f,  90.0f },
    { "Vinewood",              872.5f, -1157.5f,  23.8f,   0.0f },
    { "Mulholland",           1254.5f,  -785.3f,  92.0f, 270.0f },
    { "LS Airport",           1685.8f, -2241.5f,  13.5f, 180.0f },
    { "Santa Maria Beach",     343.5f, -1798.5f,   4.7f, 180.0f },
    // countryside (10..15)
    { "Mount Chiliad",       -2317.5f, -1637.5f, 483.7f,  30.0f },
    { "Angel Pine",          -2148.0f, -2399.0f,  30.5f,   0.0f },
    { "Blueberry",             210.0f,  -150.0f,   1.6f,   0.0f },
    { "Montgomery",           1304.0f,   300.0f,  19.5f,   0.0f },
    { "Palomino Creek",       2302.0f,    51.0f,  26.4f,  90.0f },
    { "Dillimore",             690.3f,  -537.5f,  16.3f,  90.0f },
    // San Fierro (16..22)
    { "Doherty Garage",      -2014.3f,   151.0f,  27.7f,  90.0f },
    { "SF Downtown",         -1943.0f,   596.0f,  35.0f,   0.0f },
    { "SF Airport",          -1422.1f,  -287.4f,  14.1f, 135.0f },
    { "Pier 69",             -1649.0f,  1402.0f,   7.1f, 315.0f },
    { "Gant Bridge",         -2689.0f,  1700.0f,  67.5f,   0.0f },
    { "Chinatown",           -2200.0f,   643.0f,  49.4f,  90.0f },
    { "Bayside",             -2458.0f,  2300.0f,   4.9f,  90.0f },
    // desert (23..28)
    { "Area 69 (Surface)",     214.0f,  1900.0f,  17.4f,   0.0f },
    { "Area 69 (Bunker)",      266.0f,  1886.5f, -30.1f, 180.0f },
    { "Verdant Meadows",       400.0f,  2530.0f,  16.5f,  90.0f },
    { "Sherman Dam",          -812.0f,  2037.0f,  60.3f, 270.0f },
    { "Fort Carson",          -151.0f,  1091.0f,  19.6f,   0.0f },
    { "El Quebrados",        -1477.0f,  2594.0f,  55.8f,   0.0f },
    // Las Venturas (29..34)
    { "The Four Dragons",     2024.5f,  1007.0f,  10.8f, 270.0f },
    { "Caligula's Palace",    2191.0f,  1676.4f,  12.4f, 270.0f },
    { "The Strip",            2037.2f,  1343.2f,  10.8f, 180.0f },
    { "LV Airport",           1705.2f,  1607.8f,  10.0f,  90.0f },
    { "Old Venturas Strip",   2335.0f,  2161.0f,  10.8f,  90.0f },
    { "Prickle Pine",         1451.3f,  2611.3f,  10.8f, 180.0f },
};
static const int kTeleportPresetCount = (int)(sizeof(kTeleportPresets) / sizeof(kTeleportPresets[0]));
// kItemsTeleport lists them one by one
typedef char CarlNXTeleportPresetsAreAllListed
    [sizeof(kTeleportPresets) / sizeof(kTeleportPresets[0]) == 35 ? 1 : -1];

struct CarlNXWeatherPreset
{
    const char  *label;
    CheatFunction fn;
};

static const CarlNXWeatherPreset kWeatherPresets[] = {
    { "Sunny",        CCheat::SunnyWeatherCheat },
    { "Extra Sunny",  CCheat::ExtraSunnyWeatherCheat },
    { "Cloudy",       CCheat::CloudyWeatherCheat },
    { "Rainy",        CCheat::RainyWeatherCheat },
    { "Foggy",        CCheat::FoggyWeatherCheat },
    { "Thunderstorm", CCheat::StormCheat },
    { "Sandstorm",    CCheat::SandstormCheat },
};
static const int kWeatherPresetCount = (int)(sizeof(kWeatherPresets) / sizeof(kWeatherPresets[0]));

// the selector's names for weather types 0..WEATHER_SANDSTORM_DESERT (underwater / extra colours are left out)
static const char *const kWeatherNames[] = {
    "EXTRASUNNY LA", "SUNNY LA", "EXTRASUNNY SMOG LA", "SUNNY SMOG LA", "CLOUDY LA",
    "SUNNY SF", "EXTRASUNNY SF", "CLOUDY SF", "RAINY SF", "FOGGY SF",
    "SUNNY LV", "EXTRASUNNY LV", "CLOUDY LV",
    "EXTRASUNNY COUNTRY", "SUNNY COUNTRY", "CLOUDY COUNTRY", "RAINY COUNTRY",
    "EXTRASUNNY DESERT", "SUNNY DESERT", "SANDSTORM DESERT",
};
static const int kWeatherNameCount = (int)(sizeof(kWeatherNames) / sizeof(kWeatherNames[0]));

// plain CCheat toggles: CCheat::ActivateCheat calls the cheat's function (which flips its own flag) or flips the flag
struct CarlNXCheatToggle
{
    int         item;
    int         cheat;
    const char *logName;
};

static const CarlNXCheatToggle kCheatToggles[] = {
    { IT_INF_OXYGEN,      CCheat::SCUBA_CHEAT,                  "INFINITE OXYGEN" },
    { IT_NEVER_HUNGRY,    CCheat::NOFOOD_CHEAT,                 "NEVER HUNGRY" },
    { IT_MEGA_JUMP,       CCheat::HIGHJUMP_CHEAT,               "MEGA JUMP" },
    { IT_MEGA_PUNCH,      CCheat::SUPERPUNCH_CHEAT,             "MEGA PUNCH" },
    { IT_MAX_RESPECT,     CCheat::RESPECT_CHEAT,                "MAX RESPECT" },
    { IT_MAX_SEXAPPEAL,   CCheat::SEXAPPEAL_CHEAT,              "MAX SEX APPEAL" },
    { IT_DRIVEBY,         CCheat::DRIVEBY_CHEAT,                "AIM WHILE DRIVING" },
    { IT_NITRO,           CCheat::NITRO_CHEAT,                  "ALL CARS NITRO" },
    { IT_FLYING_CARS,     CCheat::FLYINGCARS_CHEAT,             "FLYING CARS" },
    { IT_DRIVE_WATER,     CCheat::BACKTOTHEFUTURE_CHEAT,        "DRIVE ON WATER" },
    { IT_INVISIBLE_CARS,  CCheat::ONLYRENDERWHEELS_CHEAT,       "INVISIBLE CARS" },
    { IT_SMASH_BOOM,      CCheat::VEHICLEOFDEATH_CHEAT,         "SMASH N BOOM" },
    { IT_INSANE_HANDLING, CCheat::STRONGGRIP_CHEAT,             "INSANE HANDLING" },
    { IT_LOCK_MIDNIGHT,   CCheat::MIDNIGHT_CHEAT,               "LOCK MIDNIGHT" },
    { IT_LOCK_DUSK,       CCheat::DUSK_CHEAT,                   "LOCK ORANGE SKY" },
    { IT_RIOT,            CCheat::RIOT_CHEAT,                   "RIOT MODE" },
    { IT_PEDS_ATTACK,     CCheat::EVERYBODYATTACKSPLAYER_CHEAT, "PEDS ATTACK YOU" },
    { IT_PEDS_WEAPONS,    CCheat::WEAPONSFORALL_CHEAT,          "PEDS HAVE WEAPONS" },
    { IT_MAYHEM,          CCheat::MAYHEM_CHEAT,                 "PEDS ATTACK EACH OTHER" },
    { IT_RECRUIT,         CCheat::RECRUITME_CHEAT,              "RECRUIT ANYONE 9MM" },
    { IT_RECRUIT_AK,      CCheat::RECRUITME_AK47_CHEAT,         "RECRUIT ANYONE AK47" },
    { IT_RECRUIT_RPG,     CCheat::RECRUITME_ROCKET_CHEAT,       "RECRUIT ANYONE ROCKETS" },
    { IT_MAD_DRIVERS,     CCheat::MADDRIVERS_CHEAT,             "AGGRESSIVE DRIVERS" },
    { IT_GREEN_LIGHTS,    CCheat::TRAFFICLIGHTS_CHEAT,          "ALL GREEN LIGHTS" },
    { IT_PINK_TRAFFIC,    CCheat::PINKCARS_CHEAT,               "PINK TRAFFIC" },
    { IT_BLACK_TRAFFIC,   CCheat::BLACKCARS_CHEAT,              "BLACK TRAFFIC" },
    { IT_REDUCED_TRAFFIC, CCheat::WASTELAND_CHEAT,              "REDUCED TRAFFIC" },
};
static const int kCheatToggleCount = (int)(sizeof(kCheatToggles) / sizeof(kCheatToggles[0]));

// ---- per-category item lists ----------------------------------------------------------------------------------------

static const CarlNXDebugItem kItemsPlayer[] = {
    DBG_H("PC CHEAT CODE"),
    DBG_I(IT_CHEAT_KEYBOARD, "Enter PC Cheat Code (Keyboard)"),
    DBG_H("ACTIONS"),
    DBG_I(IT_HEAL_MONEY,    "Health + Armor + $250k"),
    DBG_I(IT_HEAL,          "Heal Full"),
    DBG_I(IT_SUICIDE,       "Suicide"),
    DBG_H("TOGGLES"),
    DBG_I(IT_GOD_MODE,      "God Mode (Invincible)"),
    DBG_I(IT_INF_OXYGEN,    "Infinite Oxygen"),
    DBG_I(IT_NEVER_HUNGRY,  "Never Hungry"),
    DBG_I(IT_MEGA_JUMP,     "Mega Jump"),
    DBG_I(IT_MEGA_PUNCH,    "Mega Punch"),
    DBG_I(IT_MAX_RESPECT,   "Max Respect"),
    DBG_I(IT_MAX_SEXAPPEAL, "Max Sex Appeal"),
    DBG_H("STATS"),
    DBG_I(IT_MAX_STAMINA,   "Max Stamina"),
    DBG_I(IT_MAX_MUSCLE,    "Max Muscle"),
    DBG_I(IT_FAT,           "Max Fat"),
    DBG_I(IT_SKINNY,        "Skinny"),
};

#define DBG_STORY(n) DBG_I(IT_STORY_BASE + (n), NULL)
static const CarlNXDebugItem kItemsCharacter[] = {
    DBG_H("PLAYER SKIN"),
    DBG_I(IT_RESTORE_CJ,    "RESTORE CJ"),
    DBG_H("STORY CHARACTERS"),
    DBG_STORY(0),  DBG_STORY(1),  DBG_STORY(2),  DBG_STORY(3),  DBG_STORY(4),  DBG_STORY(5),  DBG_STORY(6),
    DBG_STORY(7),  DBG_STORY(8),  DBG_STORY(9),  DBG_STORY(10), DBG_STORY(11), DBG_STORY(12), DBG_STORY(13),
    DBG_STORY(14), DBG_STORY(15), DBG_STORY(16), DBG_STORY(17), DBG_STORY(18), DBG_STORY(19), DBG_STORY(20),
    DBG_STORY(21), DBG_STORY(22), DBG_STORY(23), DBG_STORY(24), DBG_STORY(25), DBG_STORY(26), DBG_STORY(27),
    DBG_STORY(28), DBG_STORY(29), DBG_STORY(30),
    DBG_H("TWINFAUZA 11-SKIN PRESETS"),
    DBG_I(IT_TF_MODE,       "Preset Action"),
    DBG_I(IT_TF_BASE + 0,   NULL),
    DBG_I(IT_TF_BASE + 1,   NULL),
    DBG_I(IT_TF_BASE + 2,   NULL),
    DBG_I(IT_TF_BASE + 3,   NULL),
    DBG_I(IT_TF_BASE + 4,   NULL),
    DBG_I(IT_TF_BASE + 5,   NULL),
    DBG_I(IT_TF_BASE + 6,   NULL),
    DBG_I(IT_TF_BASE + 7,   NULL),
    DBG_I(IT_TF_BASE + 8,   NULL),
    DBG_I(IT_TF_BASE + 9,   NULL),
    DBG_I(IT_TF_BASE + 10,  NULL),
    DBG_H("PED MODEL BROWSER"),
    DBG_I(IT_PED_ID,        "Ped Model ID"),
    DBG_I(IT_PED_APPLY,     "Apply Player Skin"),
    DBG_I(IT_PED_SPAWN,     "Spawn Ped In Front"),
    DBG_I(IT_PED_CLEAR,     "Remove Spawned Peds"),
};
#undef DBG_STORY

static const CarlNXDebugItem kItemsWanted[] = {
    DBG_H("WANTED LEVEL"),
    DBG_I(IT_CLEAR_WANTED,  "Clear Wanted Level"),
    DBG_I(IT_WANTED_UP,     "+2 Wanted Stars"),
    DBG_I(IT_WANTED_MAX,    "6-Star Max Wanted"),
    DBG_I(IT_NEVER_WANTED,  "Lock: Never Wanted"),
};

static const CarlNXDebugItem kItemsWeapons[] = {
    DBG_H("WEAPON SETS"),
    DBG_I(IT_WEAP1,         "Weapon Set 1"),
    DBG_I(IT_WEAP2,         "Weapon Set 2"),
    DBG_I(IT_WEAP3,         "Weapon Set 3"),
    DBG_H("EXTRAS"),
    DBG_I(IT_INF_AMMO,      "Infinite Ammo (No Reload)"),
    DBG_I(IT_HITMAN,        "Hitman Level All Weapons"),
    DBG_I(IT_DRIVEBY,       "Aim While Driving"),
    DBG_I(IT_PARACHUTE,     "Give Parachute"),
    DBG_I(IT_JETPACK,       "Spawn Jetpack"),
};

#define DBG_SPAWN(n) DBG_I(IT_SPAWN_BASE + (n), NULL)
static const CarlNXDebugItem kItemsVehicles[] = {
    DBG_H("ACTIONS"),
    DBG_I(IT_REPAIR,          "Repair Current Vehicle"),
    DBG_I(IT_FLIP,            "Flip Upright"),
    DBG_I(IT_DOORS,           "Door Locks"),
    DBG_I(IT_BLOWUP,          "Blow Up All Cars"),
    DBG_H("VEHICLE CHEATS"),
    DBG_I(IT_NITRO,           "All Cars Have Nitro"),
    DBG_I(IT_FLYING_CARS,     "Flying Cars"),
    DBG_I(IT_DRIVE_WATER,     "Drive On Water"),
    DBG_I(IT_INVISIBLE_CARS,  "Invisible Cars"),
    DBG_I(IT_SMASH_BOOM,      "Smash N Boom"),
    DBG_I(IT_INSANE_HANDLING, "Insane Handling"),
    DBG_I(IT_VEH_SKILLS,      "Max Driving Skills"),
    DBG_H("OFFICIAL PC VEHICLE CHEATS"),
    DBG_SPAWN(0),  DBG_SPAWN(1),  DBG_SPAWN(2),  DBG_SPAWN(3),  DBG_SPAWN(4),  DBG_SPAWN(5),
    DBG_SPAWN(6),  DBG_SPAWN(7),  DBG_SPAWN(8),  DBG_SPAWN(9),  DBG_SPAWN(10), DBG_SPAWN(11),
    DBG_SPAWN(12), DBG_SPAWN(13), DBG_SPAWN(14), DBG_SPAWN(15), DBG_SPAWN(16),
    DBG_I(IT_JETPACK,         "Jetpack"),
};

// v0.7.0: the Quick Vehicle & Motorcycle Spawner (vanilla PC's only bike cheat is the Quadbike)
static const CarlNXDebugItem kItemsSpawner[] = {
    DBG_H("MOTORCYCLES"),
    DBG_SPAWN(17), DBG_SPAWN(18), DBG_SPAWN(19), DBG_SPAWN(20), DBG_SPAWN(21), DBG_SPAWN(22),
    DBG_SPAWN(23), DBG_SPAWN(24), DBG_SPAWN(25), DBG_SPAWN(26),
    DBG_H("POPULAR CARS"),
    DBG_SPAWN(27), DBG_SPAWN(28), DBG_SPAWN(29), DBG_SPAWN(30), DBG_SPAWN(31), DBG_SPAWN(32),
    DBG_SPAWN(33), DBG_SPAWN(34), DBG_SPAWN(35), DBG_SPAWN(36), DBG_SPAWN(37), DBG_SPAWN(38),
    DBG_SPAWN(39),
    DBG_H("AIRCRAFT / BOATS"),
    DBG_SPAWN(40), DBG_SPAWN(41), DBG_SPAWN(42), DBG_SPAWN(43), DBG_SPAWN(44), DBG_SPAWN(45),
};
#undef DBG_SPAWN

static const CarlNXDebugItem kItemsWorld[] = {
    DBG_H("TIME"),
    DBG_I(IT_TIME,          "Time Of Day"),
    DBG_I(IT_LOCK_MIDNIGHT, "Lock: Always Midnight"),
    DBG_I(IT_LOCK_DUSK,     "Lock: Orange Sky"),
    DBG_I(IT_REAL_CLOCK,    "Real-Time Clock"),
    DBG_H("GAME SPEED"),
    DBG_I(IT_SPEED,         "Game Speed"),
    DBG_H("WEATHER"),
    DBG_I(IT_WEATHER,       "Weather"),
    DBG_I(IT_WX_BASE + 0,   NULL),
    DBG_I(IT_WX_BASE + 1,   NULL),
    DBG_I(IT_WX_BASE + 2,   NULL),
    DBG_I(IT_WX_BASE + 3,   NULL),
    DBG_I(IT_WX_BASE + 4,   NULL),
    DBG_I(IT_WX_BASE + 5,   NULL),
    DBG_I(IT_WX_BASE + 6,   NULL),
};

static const CarlNXDebugItem kItemsPeds[] = {
    DBG_H("PEDS"),
    DBG_I(IT_RIOT,            "Riot Mode"),
    DBG_I(IT_PEDS_ATTACK,     "Peds Attack You"),
    DBG_I(IT_PEDS_WEAPONS,    "Peds Have Weapons"),
    DBG_I(IT_MAYHEM,          "Peds Attack Each Other"),
    DBG_I(IT_RECRUIT,         "Recruit Anyone (9mm)"),
    DBG_I(IT_RECRUIT_AK,      "Recruit Anyone (AK-47)"),
    DBG_I(IT_RECRUIT_RPG,     "Recruit Anyone (Rockets)"),
    DBG_H("TRAFFIC"),
    DBG_I(IT_MAD_DRIVERS,     "Aggressive Drivers"),
    DBG_I(IT_GREEN_LIGHTS,    "All Green Lights"),
    DBG_I(IT_PINK_TRAFFIC,    "Pink Traffic"),
    DBG_I(IT_BLACK_TRAFFIC,   "Black Traffic"),
    DBG_I(IT_REDUCED_TRAFFIC, "Reduced Traffic"),
};

#define DBG_TP(index) DBG_I(IT_TP_BASE + (index), NULL)
static const CarlNXDebugItem kItemsTeleport[] = {
    DBG_H("MAP"),
    DBG_I(IT_WAYPOINT,      "Map Waypoint"),
    DBG_H("LOS SANTOS"),
    DBG_TP(0),  DBG_TP(1),  DBG_TP(2),  DBG_TP(3),  DBG_TP(4),  DBG_TP(5),  DBG_TP(6),  DBG_TP(7),  DBG_TP(8),
    DBG_TP(9),
    DBG_H("COUNTRYSIDE"),
    DBG_TP(10), DBG_TP(11), DBG_TP(12), DBG_TP(13), DBG_TP(14), DBG_TP(15),
    DBG_H("SAN FIERRO"),
    DBG_TP(16), DBG_TP(17), DBG_TP(18), DBG_TP(19), DBG_TP(20), DBG_TP(21), DBG_TP(22),
    DBG_H("DESERT"),
    DBG_TP(23), DBG_TP(24), DBG_TP(25), DBG_TP(26), DBG_TP(27), DBG_TP(28),
    DBG_H("LAS VENTURAS"),
    DBG_TP(29), DBG_TP(30), DBG_TP(31), DBG_TP(32), DBG_TP(33), DBG_TP(34),
    DBG_H("MISSION / CUTSCENE"),
    DBG_I(IT_SKIP_CUTSCENE,  "Skip Cutscene"),
    DBG_I(IT_CANCEL_MISSION, "Cancel Mission"),  // the mission's own clean-up, as failed: it isn't passed
};
#undef DBG_TP

static const CarlNXDebugItem kItemsFreecam[] = {
    DBG_H("PHOTO AND VIDEO MODE"),
    DBG_I(IT_FC_TOGGLE,      "Freecam"),
    DBG_I(IT_FC_MODE,        "Mode"),
    DBG_I(IT_FC_TRACK,       "Track CJ (Control CJ Mode)"),
    DBG_I(IT_FC_TIME,        "World Speed"),
    DBG_I(IT_FC_SPEED,       "Camera Speed"),
    DBG_I(IT_FC_HIDE_HUD,    "Hide HUD / Radar"),
    DBG_I(IT_FC_CLEAN,       "Clean HUD (No Text At All)"),
    DBG_I(IT_FC_LENS,        "Reset Zoom / Roll"),
    DBG_I(IT_FC_MOVE_PLAYER, "Teleport CJ To Camera"),
    DBG_H("CJ'S POSE"),
    DBG_I(IT_FC_POSE,        "Pose"),
    DBG_I(IT_FC_POSE_HOLD,   "Hold / Loop"),
    DBG_H("CAMERA MODE, WITH THE MENU CLOSED"),
    DBG_H("L STICK MOVE   R STICK LOOK"),
    DBG_H("ZR UP   ZL DOWN   R FAST   L SLOW"),
    DBG_H("MINUS CONTROL CJ   A TELEPORT   B EXIT"),
    DBG_H("X WORLD SPEED   Y CLEAN HUD"),
    DBG_H("LEFT/RIGHT POSE   UP/DOWN ZOOM"),
    DBG_H("L + LEFT/RIGHT TURN CJ   UP/DOWN FRAME"),
    DBG_H("R + LEFT/RIGHT ROLL   UP HOLD POSE"),
    DBG_H("R + DOWN RESET ZOOM AND ROLL"),
    DBG_H("CONTROL CJ MODE"),
    DBG_H("MINUS CAMERA MODE   R3 TRACK CJ"),
};

static const CarlNXDebugItem kItemsCredits[] = {
    DBG_H("CARLNX (PROJECT GANTON)"),
    DBG_I(IT_CREDIT, "Native Nintendo Switch port"),
    DBG_I(IT_CREDIT, "Free software, GPL-3.0-or-later"),
    DBG_I(IT_CREDIT, "Bring your own game files (BYOA)"),
    DBG_H("DEVELOPERS"),
    DBG_I(IT_CREDIT, "Holymagi & FuraHan"),
    DBG_H("BASE DECOMPILATION"),
    DBG_I(IT_CREDIT, "Almamu/sa_modern"),
    DBG_H("SPECIAL THANKS"),
    DBG_I(IT_CREDIT, "Poro"),
    DBG_I(IT_CREDIT, "Makiii"),
    DBG_I(IT_CREDIT, "wwwwwe4331"),
    DBG_H("DISCORD"),
    DBG_I(IT_CREDIT, "discord.gg/zmZqHVWUhZ"),
    DBG_H("DONATE (TAKO)"),
    DBG_I(IT_CREDIT, "tako.id/hananookleafproject/gift"),
};

static const CarlNXDebugItem kItemsSettings[] = {
    DBG_H("OVERLAY"),
    DBG_I(IT_ACTION_LOG,    "Action Log Overlay"),
    DBG_I(IT_FPS,           "FPS Bar"),
#ifdef CARLNX_BETA_BUILD
    DBG_I(IT_WATERMARK,     "Beta Watermark"),
#endif
    DBG_I(IT_RATE_TRACE,    "Port Rate Trace"),
    DBG_H("PREFERENCES"),
    DBG_I(IT_SAVE,          "Save Settings"),
    DBG_I(IT_DEFAULTS,      "Restore Defaults"),
    DBG_H("CHEATS"),
    DBG_I(IT_CLEAR_CHEATS,  "Disable All Cheats"),
    DBG_H("PERFORMANCE"),
    DBG_I(IT_BENCHMARK,     "Run Benchmark (5 Passes)"),
    DBG_H("EXPERIMENTAL"),
    DBG_I(IT_UPSCALER,      "Upscaler / Sharpening"),
    DBG_I(IT_UPSCALER_MODE, "Upscaler Mode"),
    DBG_H("QUALITY 67% / BALANCED 59% / PERF 50% / ULTRA 33%"),
};

static const CarlNXDebugItem kItemsAudio[] = {
    DBG_H("WALKMAN MODE"),
    DBG_I(IT_WALKMAN,         "Walkman (Radio On Foot)"),
    DBG_I(IT_WALKMAN_STATION, "Station"),
    DBG_I(IT_WALKMAN_STATUS,  "Status"),
    DBG_H("USER TRACKS"),
    DBG_I(IT_NEXT_USER_TRACK, "Next User Track"),
    DBG_I(IT_USER_TRACKS,     "Tracks Found"),
};

// v0.8.1: the story missions by their index in PC v1.0's main.scm (LOAD_AND_LAUNCH_MISSION_INTERNAL's). The others are
// left out: the start-up's (0 to 2), the arcade games, races and side jobs. ScanMissionScripts checks the numbers
#define DBG_M(index, label) DBG_I(IT_MI_BASE + (index), label)
static const CarlNXDebugItem kItemsMissions[] = {
    DBG_H("SAVE FIRST! STORY ORDER CAN BREAK"),
    DBG_H("LOS SANTOS"),
    DBG_M(11, "Big Smoke"),
    DBG_M(12, "Ryder"),
    DBG_M(13, "Tagging Up Turf"),
    DBG_M(14, "Cleaning The Hood"),
    DBG_M(15, "Drive-Thru"),
    DBG_M(16, "Nines And AKs"),
    DBG_M(17, "Drive-By"),
    DBG_M(18, "Sweet's Girl"),
    DBG_M(19, "Cesar Vialpando"),
    DBG_M(20, "Los Sepulcros"),
    DBG_M(21, "Doberman"),
    DBG_M(22, "Burning Desire"),
    DBG_M(23, "Gray Imports"),
    DBG_M(24, "Home Invasion"),
    DBG_M(25, "Catalyst"),
    DBG_M(26, "Robbing Uncle Sam"),
    DBG_M(27, "OG Loc"),
    DBG_M(28, "Running Dog"),
    DBG_M(29, "Wrong Side Of The Tracks"),
    DBG_M(30, "Just Business"),
    DBG_M(31, "Life's A Beach"),
    DBG_M(32, "Madd Dogg's Rhymes"),
    DBG_M(33, "Management Issues"),
    DBG_M(34, "House Party"),
    DBG_M(36, "High Stakes, Low-Rider"),
    DBG_M(37, "Reuniting The Families"),
    DBG_M(38, "The Green Sabre"),
    DBG_H("BADLANDS"),
    DBG_M(39, "Badlands"),
    DBG_M(40, "First Date"),
    DBG_M(41, "Local Liquor Store"),
    DBG_M(42, "Small Town Bank"),
    DBG_M(43, "Tanker Commander"),
    DBG_M(44, "Against All Odds"),
    DBG_M(45, "King In Exile"),
    DBG_M(46, "Body Harvest"),
    DBG_M(47, "Are You Going To San Fierro?"),
    DBG_M(48, "Wu Zi Mu / Farewell"),
    DBG_H("SAN FIERRO"),
    DBG_M(49, "Wear Flowers In Your Hair"),
    DBG_M(50, "Deconstruction"),
    DBG_M(51, "555 We Tip"),
    DBG_M(52, "Snail Trail"),
    DBG_M(53, "Mountain Cloud Boys"),
    DBG_M(54, "Ran Fa Li"),
    DBG_M(55, "Lure"),
    DBG_M(56, "Amphibious Assault"),
    DBG_M(57, "The Da Nang Thang"),
    DBG_M(58, "Photo Opportunity"),
    DBG_M(59, "Jizzy"),
    DBG_M(60, "Outrider"),
    DBG_M(61, "Ice Cold Killa"),
    DBG_M(62, "Toreno's Last Flight"),
    DBG_M(63, "Yay Ka-Boom-Boom"),
    DBG_M(64, "Pier 69"),
    DBG_M(65, "T-Bone Mendez"),
    DBG_M(66, "Mike Toreno"),
    DBG_M(67, "Zeroing In"),
    DBG_M(68, "Test Drive"),
    DBG_M(69, "Customs Fast Track"),
    DBG_M(70, "Puncture Wounds"),
    DBG_M(71, "Back To School"),
    DBG_M(72, "Air Raid"),
    DBG_M(73, "Supply Lines"),
    DBG_M(74, "New Model Army"),
    DBG_H("DESERT"),
    DBG_M(75, "Monster"),
    DBG_M(76, "Highjack"),
    DBG_M(77, "Interdiction"),
    DBG_M(78, "Verdant Meadows"),
    DBG_M(79, "N.O.E."),
    DBG_M(80, "Stowaway"),
    DBG_M(81, "Black Project"),
    DBG_M(82, "Green Goo"),
    DBG_M(83, "Learning To Fly"),
    DBG_H("LAS VENTURAS"),
    DBG_M(84, "Fender Ketchup"),
    DBG_M(85, "Explosive Situation"),
    DBG_M(86, "You've Had Your Chips"),
    DBG_M(87, "Fish In A Barrel"),
    DBG_M(88, "Don Peyote"),
    DBG_M(89, "Intensive Care"),
    DBG_M(90, "The Meat Business"),
    DBG_M(91, "Freefall"),
    DBG_M(92, "Saint Mark's Bistro"),
    DBG_M(93, "Misappropriation"),
    DBG_M(94, "High Noon"),
    DBG_M(95, "Madd Dogg"),
    DBG_M(96, "Architectural Espionage"),
    DBG_M(97, "Key To Her Heart"),
    DBG_M(98, "Dam And Blast"),
    DBG_M(99, "Cop Wheels"),
    DBG_M(100, "Up, Up And Away!"),
    DBG_M(101, "Breaking The Bank"),
    DBG_H("RETURN TO LOS SANTOS"),
    DBG_M(102, "A Home In The Hills"),
    DBG_M(103, "Vertical Bird"),
    DBG_M(104, "Home Coming"),
    DBG_M(105, "Cut Throat Business"),
    DBG_M(106, "Beat Down On B Dup"),
    DBG_M(107, "Grove 4 Life"),
    DBG_M(108, "Riot"),
    DBG_M(109, "Los Desperados"),
    DBG_M(110, "End Of The Line (1)"),
    DBG_M(111, "End Of The Line (2)"),
    DBG_M(112, "End Of The Line (3)"),
};
#undef DBG_M

// the SCRIPT_NAME of every mission in kItemsMissions, from PC v1.0's main.scm (ScanMissionScripts' dump of it). A
// mission whose script has another name in this main.scm isn't started. `anchor`: one of those wrong, no number holds
struct CarlNXMissionName
{
    int         index;
    const char *name;
    bool        anchor;
};

static const CarlNXMissionName kMissionNames[] = {
    { 11, "INTRO1", false },    { 12, "INTRO2", false },    { 13, "SWEET1", true },     { 14, "SWEET1B", true },
    { 15, "SWEET3", false },    { 16, "SWEET2", false },    { 17, "SWEET4", false },    { 18, "HOODS5", false },
    { 19, "SWEET6", false },    { 20, "SWEET7", false },    { 21, "CRASH4", false },    { 22, "CRASH1", true },
    { 23, "DRUGS3", false },    { 24, "GUNS1", true },      { 25, "RYDER3", false },    { 26, "RYDER2", true },
    { 27, "TWAR7", false },     { 28, "SMOKE2", true },     { 29, "SMOKE3", false },    { 30, "DRUGS1", false },
    { 31, "MUSIC1", false },    { 32, "MUSIC2", false },    { 33, "MUSIC3", false },    { 34, "MUSIC5", false },
    { 36, "CESAR1", true },     { 37, "DRUGS4", false },    { 38, "LA1FIN2", false },   { 39, "BCRASH1", false },
    { 40, "CATALIN", false },   { 41, "CAT1", false },      { 42, "CAT2", false },      { 43, "CAT3", false },
    { 44, "CAT4", false },      { 45, "CATCUT", false },    { 46, "TRUTH1", false },    { 47, "TRUTH2", false },
    { 48, "BCESAR4", false },   { 49, "GARAG1", false },    { 50, "DECON", false },     { 51, "SCRASH3", false },
    { 52, "SCRASH2", false },   { 53, "WUZI1", false },     { 54, "FARLIE4", false },   { 55, "DRIV6", false },
    { 56, "WUZI2", false },     { 57, "WUZI5", false },     { 58, "SYN1", false },      { 59, "SYN2", false },
    { 60, "SYN3", false },      { 61, "SYND4", false },     { 62, "SYN6", false },      { 63, "SYN7", false },
    { 64, "SYN5", false },      { 65, "DRIV2", false },     { 66, "DRIV3", false },     { 67, "STEAL1", false },
    { 68, "STEAL2", false },    { 69, "STEAL4", false },    { 70, "STEAL5", false },    { 71, "DSKOOL", false },
    { 72, "ZERO1", false },     { 73, "ZERO2", false },     { 74, "ZERO4", false },     { 75, "TORENO1", false },
    { 76, "TORENO2", false },   { 77, "DES3", false },      { 78, "DESERT4", false },   { 79, "DESERT6", false },
    { 80, "DESERT9", false },   { 81, "MAF4", false },      { 82, "DES10", false },     { 83, "DESERT5", false },
    { 84, "CASINO1", false },   { 85, "CASINO2", false },   { 86, "CASINO3", false },   { 87, "CASINO7", false },
    { 88, "CASINO4", false },   { 89, "CASINO5", false },   { 90, "CASINO6", false },   { 91, "CASINO9", false },
    { 92, "CASIN10", false },   { 93, "VCRASH1", false },   { 94, "VCR2", false },      { 95, "DOC2", false },
    { 96, "HEIST1", false },    { 97, "HEIST3", false },    { 98, "HEIST2", false },    { 99, "HEIST4", false },
    { 100, "HEIST5", false },   { 101, "HEIST9", false },   { 102, "MANSIO1", false },  { 103, "MANSIO2", false },
    { 104, "MANSIO3", false },  { 105, "MANSON5", false },  { 106, "GROVE1", false },   { 107, "GROVE2", false },
    { 108, "RIOT1", false },    { 109, "RIOT2", false },    { 110, "FINALEA", false },  { 111, "FINALEB", false },
    { 112, "FINALEC", false },
};
static const int kMissionNameCount = (int)(sizeof(kMissionNames) / sizeof(kMissionNames[0]));
enum { kLastStoryMission = 112 };

// v0.8.1: INTERIORS, from the entry exits the game has loaded (BuildInteriorList, each time the menu opens)
enum { kMaxInteriors = 160 };
struct CarlNXInterior
{
    int32 index;  // in CEntryExitManager's pool
    bool  hasWayOut;  // its door is linked to one outside
    char  title[ENTRYEXIT_TITLE_LENGTH + 1];
    char  label[44];
};
static CarlNXInterior  s_interiors[kMaxInteriors];
static int             s_interiorCount = 0;
static CarlNXDebugItem s_interiorItems[kMaxInteriors + 4] = {
    DBG_H("EXIT"),
    DBG_I(IT_RETURN_OUTSIDE, "RETURN TO EXTERIOR"),
};
static int             s_interiorItemCount = 2;

#undef DBG_H
#undef DBG_I

static const CarlNXDebugItem *GetCategoryItems(int cat, int *outCount)
{
#define DBG_RET(arr)                                                         \
    do                                                                       \
    {                                                                        \
        *outCount = (int)(sizeof(arr) / sizeof(arr[0]));                     \
        return arr;                                                          \
    } while (0)
    switch (cat)
    {
    case CAT_PLAYER:    DBG_RET(kItemsPlayer);
    case CAT_CHARACTER: DBG_RET(kItemsCharacter);
    case CAT_WANTED:    DBG_RET(kItemsWanted);
    case CAT_WEAPONS:   DBG_RET(kItemsWeapons);
    case CAT_VEHICLES:  DBG_RET(kItemsVehicles);
    case CAT_WORLD:     DBG_RET(kItemsWorld);
    case CAT_PEDS:      DBG_RET(kItemsPeds);
    case CAT_TELEPORT:  DBG_RET(kItemsTeleport);
    case CAT_AUDIO:     DBG_RET(kItemsAudio);
    case CAT_SPAWNER:   DBG_RET(kItemsSpawner);
    case CAT_MISSIONS:  DBG_RET(kItemsMissions);
    case CAT_FREECAM:   DBG_RET(kItemsFreecam);
    case CAT_CREDITS:   DBG_RET(kItemsCredits);
    case CAT_INTERIORS:
        *outCount = s_interiorItemCount;
        return s_interiorItems;
    default:            DBG_RET(kItemsSettings);
    }
#undef DBG_RET
}

// ---------------------------------------------------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------------------------------------------------

static bool s_hudPrefsLoaded = false;
static int  s_overlayMode    = CARLNX_OVERLAY_FPS;  // the FPS bar (CarlNXFrameOverlay.h)
static bool s_showWatermark  = true;
static bool s_showActionLog  = true;
static bool s_neverWanted    = false;
static bool s_infAmmo        = false;
static bool s_godMode        = false;

static CPlayerPed *s_godSavedPed        = NULL;
static bool        s_godSavedBullets    = false;
static bool        s_godSavedFlames     = false;
static bool        s_godSavedCollisions = false;
static bool        s_godSavedMelee      = false;
static bool        s_godSavedExplosions = false;

static int   s_category              = CAT_PLAYER;
static int   s_focusItems            = 0;   // 0 = sidebar, 1 = item pane
static int   s_selected[CAT_COUNT];         // selected item index per category (always an IK_ITEM)
static float s_scrollPos[CAT_COUNT];        // eased first visible row
static int   s_scrollTarget[CAT_COUNT];
static bool  s_selectionInit         = false;
static int   s_horizRepeatCount      = 0;
static bool  s_touchDragging         = false;  // a finger holds the list: no easing, and the selection can leave it

// CHARACTER
static int   s_skinHeldModel = -1;  // the non-CJ ped model the player wears (mission-required ref held), or -1
static int   s_pedBrowseId   = 7;
static int   s_tfSpawnMode   = 0;   // TwinFauza presets: 0 = apply as player skin, 1 = spawn as ped
static DWORD s_skinAutoRestoreNextMs = 0;
enum { kMaxSpawnedPeds = 8, kMinFreePedSlots = 8, kMaxPedModelId = 320 };
static int32 s_spawnedPedRefs[kMaxSpawnedPeds];
static int   s_spawnedPedNext = 0;

// STORY CHARACTERS: two ped models of the menu's own, on IDs peds.ide leaves empty. Not the special characters' slots
// (290 to 299): a mission loads its people over whatever is in those, the model the player wears too. Two, so the next
// one can load while the player still wears the last
enum { kStorySlots = 2 };
static const int32   kStorySlotIds[kStorySlots] = { 273, 289 };
static CPedModelInfo *s_storyModelInfo[kStorySlots];  // never freed: a destructor at exit would run after the pools
static int           s_storySlotCharacter[kStorySlots] = { -1, -1 };  // kStoryCharacters index of what a slot has
static bool          s_storyAvailable[kStoryCharacterCount];
static bool          s_storyAvailableKnown = false;

// MISSIONS
enum CarlNXMissionScan
{
    MISSION_SCAN_NONE = 0,
    MISSION_SCAN_OK,
    MISSION_SCAN_BAD
};
static const DWORD kMissionConfirmMs = 5000;
static int   s_missionScan      = MISSION_SCAN_NONE;
static char  s_missionScripts[NUM_MULTI_SCRIPTS][SCRIPT_TEXT_LABEL_LENGTH + 1];  // each mission's SCRIPT_NAME
static int   s_missionArmed     = -1;  // the mission a second A starts, until s_missionArmedMs + kMissionConfirmMs
static DWORD s_missionArmedMs   = 0;
static int   s_missionPending   = -1;  // the mission CarlNXDebugMenuTickCheats starts, once the menu is closed

// a mission of the menu's, from its start until the screen is known to be clear after it (TickMissionFade)
static bool  s_missionFadeWatch = false;
static DWORD s_missionEndedMs   = 0;  // 0: it still runs
static DWORD s_missionDarkMs    = 0;  // since when the screen is black after it, or 0

// WORLD
static int   s_weatherSel = -1;  // -1 = CYCLE [RELEASE]
static bool  s_realClock       = false;  // the game's clock follows the console's (TickRealClock)
static bool  s_realClockPaused = false;  // a mission or a cutscene has it

// INTERIORS: where the player stood before the menu took him inside, for RETURN TO EXTERIOR. Good while the door the
// menu used is still the way out (s_outsideDoor)
static CEntryExit *s_outsideDoor = NULL;
static float       s_outsideX = 0.0f, s_outsideY = 0.0f, s_outsideZ = 0.0f, s_outsideHeading = 0.0f;  // degrees

// FREECAM (photo and video mode)
static const float kFreecamSpeeds[3] = { 4.0f, 14.0f, 45.0f };  // metres a second
static const int   kFreecamTimeCount = 4;
static const float kFreecamTimes[kFreecamTimeCount] = { 1.0f, 0.5f, 0.25f, 0.0f };
static const char *const kFreecamTimeNames[kFreecamTimeCount] = { "NORMAL", "0.5X", "0.25X", "FREEZE" };
static const float kFreecamFov      = 70.0f;  // DEFAULT_FOV, Process_Fixed's
static const float kFreecamMinFov   = 15.0f;
static const float kFreecamMaxFov   = 110.0f;
static const float kFreecamMaxPitch = 1.48f;
static const float kFreecamMaxRoll  = 1.5708f;
static bool   s_fcActive      = false;
static bool   s_fcHasCamera   = false;  // the fixed camera it asked for is on
static bool   s_fcTripod      = false;  // CONTROL CJ: the camera stays, the pad is the game's
static bool   s_fcTrack       = false;  // the tripod turns after CJ
static bool   s_fcClean       = false;  // nothing at all over the picture, Freecam's own texts neither
static int    s_fcTime        = kFreecamTimeCount - 1;  // kFreecamTimes: the options, for the next start too
static bool   s_fcHideHud     = true;
static int    s_fcSpeed       = 1;
static float  s_fcX = 0.0f, s_fcY = 0.0f, s_fcZ = 0.0f;
static float  s_fcYaw = 0.0f, s_fcPitch = 0.0f;  // radians, the yaw as a ped's heading: 0 north, counter-clockwise
static float  s_fcRoll = 0.0f;                   // radians, clockwise
static float  s_fcFov  = kFreecamFov;            // degrees
static UInt32 s_fcStartFrame  = 0;
static DWORD  s_fcLastMs      = 0;
static int      s_fcDocked    = 0;  // these two at the start: Freecam ends when either changes
static unsigned s_fcAwayCount = 0;
static DWORD  s_fcHintUntilMs = 0;
static bool   s_fcWaitRelease = false;  // its buttons do nothing until they are all up
static bool   s_fcDrain       = false;  // it ended on a button: the game doesn't see that one until it's up
static bool   s_fcR3Armed     = false;  // R3 went down alone in the tripod mode
static int    s_fcPadMod      = -1;     // what was held when the D-pad went down: 1 L, 2 R. -1: the D-pad is up
static bool   s_fcPrevA = false, s_fcPrevB = false, s_fcPrevX = false, s_fcPrevY = false;
static bool   s_fcPrevR3 = false, s_fcPrevMinus = false;
static bool   s_fcPrevDpadU = false, s_fcPrevDpadD = false, s_fcPrevDpadL = false, s_fcPrevDpadR = false;

// Throttled telemetry cache, for the menu and the FPS bar's DETAILS: the console is asked for nothing without either
static const DWORD  kTelemetryIntervalMs = 500;
static DWORD        s_telemLastPollMs    = 0;
static unsigned int s_telemFrameAccum    = 0;
static unsigned int s_telemCachedFps     = 0;
static int          s_telemCachedDocked  = 0;
static double       s_telemFreeMB        = 0.0;
static double       s_telemUsedMB        = 0.0;
static double       s_telemTotalMB       = 0.0;
static bool         s_telemHasMemSample  = false;
static int          s_telemCpuMHz        = -1;
static int          s_telemGpuMHz        = -1;
static int          s_telemTempC         = -1;
static int          s_telemBatteryPct    = -1;
static char         s_telemLine1[128]    = "FPS --";

// v0.7.0: the PC cheat keyboard. The menu asks for it (KB_REQUESTED); osw_linux.cpp's loop shows it between frames
// (CarlNXCheatKeyboardRun, KB_RESULT); CarlNXDebugMenuTickCheats feeds the code to CCheat in Pad.cpp's tick, where PC's
// typed keys reach it (CCheat::DoCheats). The menu then ignores its input briefly, so the keyboard's last press (A, B
// or + still held on return) can't run or close anything
enum CarlNXKeyboardState
{
    KB_IDLE = 0,
    KB_REQUESTED,
    KB_RESULT
};
static const DWORD kKeyboardInputSettleMs = 250;
static int   s_kbState            = KB_IDLE;
static int   s_kbResult           = 0;
static char  s_kbText[160];  // 32 characters of UTF-8 at most 4 bytes each, + NUL
static bool  s_kbSettling         = false;
static DWORD s_kbSettleUntilMs    = 0;

static char  s_statusMsg[64] = "";
static bool  s_statusIsError = false;
static DWORD s_statusUntilMs = 0;

// Action Log feed (newest last)
enum { kActionLogLines = 6, kActionLogLen = 48 };
static const DWORD kActionLogLifeMs = 8000;
static char  s_actionLog[kActionLogLines][kActionLogLen];
static DWORD s_actionLogMs[kActionLogLines];
static int   s_actionLogCount = 0;

// PR3 (2168-0002): rapid teleports stack LoadScene's mass RwObject delete + recreate faster than the render thread
// and Mesa/nouveau can retire the freed GPU buffers (deferred until their fences signal), exhausting
// nouveau_heap_alloc. Require wall time AND rendered frames between teleports so the queue drains in between.
static const DWORD  kTeleportCooldownMs     = 1500;
static const UInt32 kTeleportMinFrames      = 30;
static const int    kTeleportMaxModelEvicts = 256;
static DWORD  s_lastTeleportMs    = 0;
static UInt32 s_lastTeleportFrame = 0;
static bool   s_hasTeleported     = false;

// ---------------------------------------------------------------------------------------------------------------------
// Preferences, status and Action Log
// ---------------------------------------------------------------------------------------------------------------------

static bool ReadIniBool(const char *key, bool defaultVal)
{
    char value[16];
    DWORD type = 0;
    memset(value, 0, sizeof(value));
    if (ReadRegistryValue(key, value, &type, sizeof(value) - 1) != 0)
        return defaultVal;
    return type == 4 ? (*(DWORD *)value != 0) : (atoi(value) != 0);
}

static int ReadIniInt(const char *key, int defaultVal)
{
    char value[16];
    DWORD type = 0;
    memset(value, 0, sizeof(value));
    if (ReadRegistryValue(key, value, &type, sizeof(value) - 1) != 0)
        return defaultVal;
    return type == 4 ? (int)*(DWORD *)value : atoi(value);
}

static void SyncActiveCheatMask();

static void EnsureDebugPrefsLoaded()
{
    if (s_hudPrefsLoaded)
        return;
    s_hudPrefsLoaded = true;
    s_overlayMode    = ReadIniInt("ShowFPS", CARLNX_OVERLAY_FPS);
    if (s_overlayMode < 0 || s_overlayMode >= CARLNX_OVERLAY_MODES)
        s_overlayMode = CARLNX_OVERLAY_FPS;
    s_showWatermark  = ReadIniBool("ShowWatermark", true);
    s_showActionLog  = ReadIniBool("DbgActionLog", true);
    int cat          = ReadIniInt("DbgLastCategory", CAT_PLAYER);
    s_category       = (cat >= 0 && cat < CAT_COUNT) ? cat : CAT_PLAYER;
    s_realClock      = ReadIniBool("DbgRealClock", false);
    PortUpscalerSetMode(ReadIniInt("DbgUpscaler", 0));
    PortUpscalerSetPreset(ReadIniInt("DbgUpscalerMode", 0));
    SyncActiveCheatMask();
}

static const char *OverlayModeName()
{
    static const char *const names[CARLNX_OVERLAY_MODES] = { "OFF", "FPS", "DETAILS" };
    return names[s_overlayMode];
}

static void SetOverlayMode(int mode)
{
    if (s_overlayMode == CARLNX_OVERLAY_OFF)
        CarlNXOverlayRestart();  // the frames from before it was off are old
    s_overlayMode = mode;
}

static void SaveDebugHudPrefs()
{
    char mode[12];
    snprintf(mode, sizeof(mode), "%d", s_overlayMode);
    WriteRegistryString("ShowFPS",       mode);
    WriteRegistryString("ShowWatermark", s_showWatermark ? "1" : "0");
}

static void SaveAllDebugPrefs()
{
    char cat[8];
    snprintf(cat, sizeof(cat), "%d", s_category);
    SaveDebugHudPrefs();
    WriteRegistryString("DbgActionLog",    s_showActionLog ? "1" : "0");
    WriteRegistryString("DbgLastCategory", cat);
    WriteRegistryString("DbgRealClock",    s_realClock ? "1" : "0");
    CarlNXWalkmanSavePrefs();
}

static void SetDebugStatus(const char *msg, bool isError)
{
    strncpy(s_statusMsg, msg, sizeof(s_statusMsg) - 1);
    s_statusMsg[sizeof(s_statusMsg) - 1] = '\0';
    s_statusIsError = isError;
    s_statusUntilMs = GetTickCount() + 2600;
}

static void DebugMenuOk(const char *msg)
{
    SetDebugStatus(msg, false);
    AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_SELECT, 0.0f, 1.0f);
}

static void DebugMenuError(const char *msg)
{
    SetDebugStatus(msg, true);
    AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_ERROR, 0.0f, 1.0f);
}

static void ActionLog(const char *format, ...) __attribute__((format(printf, 1, 2)));
static void ActionLog(const char *format, ...)
{
    if (s_actionLogCount == kActionLogLines)
    {
        for (int i = 1; i < kActionLogLines; i++)
        {
            memcpy(s_actionLog[i - 1], s_actionLog[i], kActionLogLen);
            s_actionLogMs[i - 1] = s_actionLogMs[i];
        }
        s_actionLogCount--;
    }
    va_list args;
    va_start(args, format);
    vsnprintf(s_actionLog[s_actionLogCount], kActionLogLen, format, args);
    va_end(args);
    s_actionLogMs[s_actionLogCount] = GetTickCount();
    s_actionLogCount++;
}

// ---------------------------------------------------------------------------------------------------------------------
// Cheat state helpers
// ---------------------------------------------------------------------------------------------------------------------

static void SyncActiveCheatMask()
{
    int mask = 0;
    if (s_neverWanted)        mask |= DBG_CHEAT_MASK_NEVER_WANTED;
    if (s_infAmmo)            mask |= DBG_CHEAT_MASK_INF_AMMO;
    if (s_godMode)            mask |= DBG_CHEAT_MASK_GOD_MODE;
    if (s_skinHeldModel > 0)  mask |= DBG_CHEAT_MASK_SKIN;
    if (s_kbState == KB_RESULT) mask |= DBG_CHEAT_MASK_KB_RESULT;
    if (s_missionPending >= 0) mask |= DBG_CHEAT_MASK_MISSION;
    if (s_realClock)          mask |= DBG_CHEAT_MASK_REAL_CLOCK;
    if (s_fcActive || s_fcDrain) mask |= DBG_CHEAT_MASK_FREECAM;
    if (s_missionFadeWatch)   mask |= DBG_CHEAT_MASK_MISSION_FADE;
    if (CarlNXBenchmarkNeedsTick()) mask |= DBG_CHEAT_MASK_BENCHMARK;
    g_carlNXActiveCheatMask = mask;
}

static void ApplyGodModeFlags(CPlayerPed *pPed)
{
    pPed->m_nPhysicalFlags.bNotDamagedByBullets    = 1;
    pPed->m_nPhysicalFlags.bNotDamagedByFlames     = 1;
    pPed->m_nPhysicalFlags.bNotDamagedByCollisions = 1;
    pPed->m_nPhysicalFlags.bNotDamagedByMelee      = 1;
    pPed->m_nPhysicalFlags.bIgnoresExplosions      = 1;
    const float maxHealth = (float)CWorld::Players[0].MaxHealth;
    if (pPed->m_nHealth < maxHealth)
        pPed->m_nHealth = maxHealth;
}

static void SetGodMode(bool enable)
{
    CPlayerPed *pPed = FindPlayerPed();
    if (enable)
    {
        if (pPed)
        {
            s_godSavedPed        = pPed;
            s_godSavedBullets    = pPed->m_nPhysicalFlags.bNotDamagedByBullets != 0;
            s_godSavedFlames     = pPed->m_nPhysicalFlags.bNotDamagedByFlames != 0;
            s_godSavedCollisions = pPed->m_nPhysicalFlags.bNotDamagedByCollisions != 0;
            s_godSavedMelee      = pPed->m_nPhysicalFlags.bNotDamagedByMelee != 0;
            s_godSavedExplosions = pPed->m_nPhysicalFlags.bIgnoresExplosions != 0;
            ApplyGodModeFlags(pPed);
        }
    }
    else if (pPed)
    {
        const bool samePed = (pPed == s_godSavedPed);
        pPed->m_nPhysicalFlags.bNotDamagedByBullets    = (samePed && s_godSavedBullets) ? 1 : 0;
        pPed->m_nPhysicalFlags.bNotDamagedByFlames     = (samePed && s_godSavedFlames) ? 1 : 0;
        pPed->m_nPhysicalFlags.bNotDamagedByCollisions = (samePed && s_godSavedCollisions) ? 1 : 0;
        pPed->m_nPhysicalFlags.bNotDamagedByMelee      = (samePed && s_godSavedMelee) ? 1 : 0;
        pPed->m_nPhysicalFlags.bIgnoresExplosions      = (samePed && s_godSavedExplosions) ? 1 : 0;
    }
    if (!enable)
        s_godSavedPed = NULL;
    s_godMode = enable;
    CCheat::SetCheatActive(CCheat::BULLETPROOF_CHEAT, enable);
    SyncActiveCheatMask();
}

static const CarlNXCheatToggle *FindCheatToggle(int item)
{
    for (int i = 0; i < kCheatToggleCount; i++)
    {
        if (kCheatToggles[i].item == item)
            return &kCheatToggles[i];
    }
    return NULL;
}

// ---- v0.8.1: Real-Time Clock ----

static void SetRealClock(bool enable)
{
    if (enable == s_realClock)
        return;
    if (enable)
    {
        // the clock locks hold the hour against it
        if (CCheat::IsCheatActive(CCheat::MIDNIGHT_CHEAT))
            CCheat::ActivateCheat(CCheat::MIDNIGHT_CHEAT);
        if (CCheat::IsCheatActive(CCheat::DUSK_CHEAT))
            CCheat::ActivateCheat(CCheat::DUSK_CHEAT);
        SYSTEMTIME local;
        GetLocalTime(&local);
        PortSwitchLog("[DebugMenu] Real-Time Clock on: the console's time is %02d:%02d:%02d, weekday %d",
                      (int)local.wHour, (int)local.wMinute, (int)local.wSecond, (int)local.wDayOfWeek);
    }
    else
        PortSwitchLog("[DebugMenu] Real-Time Clock off");
    s_realClock       = enable;
    s_realClockPaused = false;
    WriteRegistryString("DbgRealClock", enable ? "1" : "0");
    SyncActiveCheatMask();
}

// from Pad.cpp's tick, ahead of CClock::Update in the frame. The missions and cutscenes set hours of their own, so the
// game has its clock back in those
static void TickRealClock()
{
    if (!s_realClock)
        return;
    s_realClockPaused = CarlNXBenchmarkIsActive() || CTheScripts::IsPlayerOnAMission() || CTheScripts::bAlreadyRunningAMissionScript ||
                        CCutsceneMgr::IsCutsceneRunning() || CCutsceneMgr::IsCutsceneProcessing() ||
                        CCheat::IsCheatActive(CCheat::MIDNIGHT_CHEAT) || CCheat::IsCheatActive(CCheat::DUSK_CHEAT) ||
                        CCheat::IsCheatActive(CCheat::FASTWEATHER_CHEAT);
    if (s_realClockPaused)
        return;

    static SYSTEMTIME s_local;
    static DWORD s_readMs = 0;
    static bool  s_haveTime = false;
    const DWORD nowMs = GetTickCount();
    if (!s_haveTime || (DWORD)(nowMs - s_readMs) >= 500)
    {
        GetLocalTime(&s_local);
        s_readMs   = nowMs;
        s_haveTime = true;
    }

    // a new weekday is a game day more, as CClock::Update counts them. CurrentDay is 1 (Sunday) to 7
    const uint8 today = (uint8)(s_local.wDayOfWeek + 1);
    if (CClock::CurrentDay != today)
    {
        CClock::OffsetClockByADay(true);
        CStats::IncrementStat(STAT_DAYS_PASSED_IN_GAME, 1.0f);
        CClock::CurrentDay = today;
    }
    CClock::ms_nGameClockHours   = (uint8)s_local.wHour;
    CClock::ms_nGameClockMinutes = (uint8)s_local.wMinute;

    // CClock::Update has the seconds from the time since its last minute, and adds a minute of its own once that is over
    // a game minute: kept short of one, so 23:59 never makes it a day more
    const uint32 minuteMs = CClock::ms_nMillisecondsPerGameMinute;
    const uint32 kMarginMs = 150;
    uint32 sinceMinute = (uint32)s_local.wSecond * minuteMs / 60;
    if (minuteMs <= kMarginMs)
        sinceMinute = 0;
    else if (sinceMinute > minuteMs - kMarginMs)
        sinceMinute = minuteMs - kMarginMs;
    CClock::ms_nLastClockTick = CTimer::GetTimeInMilliseconds() - sinceMinute;
}

static void ToggleNativeCheat(const CarlNXCheatToggle &t)
{
    // the two clock locks fight each other: switch the other one off first
    if (t.cheat == CCheat::MIDNIGHT_CHEAT && !CCheat::IsCheatActive(CCheat::MIDNIGHT_CHEAT) &&
        CCheat::IsCheatActive(CCheat::DUSK_CHEAT))
        CCheat::ActivateCheat(CCheat::DUSK_CHEAT);
    if (t.cheat == CCheat::DUSK_CHEAT && !CCheat::IsCheatActive(CCheat::DUSK_CHEAT) &&
        CCheat::IsCheatActive(CCheat::MIDNIGHT_CHEAT))
        CCheat::ActivateCheat(CCheat::MIDNIGHT_CHEAT);

    CCheat::ActivateCheat(t.cheat);
    const bool on = CCheat::IsCheatActive(t.cheat) != 0;
    if (on && (t.cheat == CCheat::MIDNIGHT_CHEAT || t.cheat == CCheat::DUSK_CHEAT))
        SetRealClock(false);
    char msg[64];
    snprintf(msg, sizeof(msg), "%s: %s", t.logName, on ? "ON" : "OFF");
    DebugMenuOk(msg);
    ActionLog("%s -> %s", t.logName, on ? "ON" : "OFF");
}

static void StopFreecam(const char *reason, bool restoreCamera);

static void DisableAllMenuCheats()
{
    if (s_fcActive)
        StopFreecam("cheats off", true);
    for (int i = 0; i < kCheatToggleCount; i++)
    {
        if (CCheat::IsCheatActive(kCheatToggles[i].cheat))
            CCheat::ActivateCheat(kCheatToggles[i].cheat);
    }
    if (s_godMode)
        SetGodMode(false);
    s_neverWanted = false;
    s_infAmmo     = false;
    CCheat::SetCheatActive(CCheat::NOTWANTED_CHEAT, false);
    CCheat::SetCheatActive(CCheat::AMMO_CHEAT, false);
    CWeather::ReleaseWeather();
    s_weatherSel = -1;
    CTimer::SetTimeScale(1.0f);
    SyncActiveCheatMask();
}

// ---------------------------------------------------------------------------------------------------------------------
// Teleport, vehicle spawn, mission / cutscene skip
// ---------------------------------------------------------------------------------------------------------------------

static bool GetActiveMapWaypoint(float *outX, float *outY)
{
    if (FrontEndMenuManager.m_field2c != 0)
    {
        int32 idx = CRadar::GetActualBlipArrayIndex(FrontEndMenuManager.m_field2c);
        if (idx >= 0 && idx < NUM_RADAR_TRACES &&
            CRadar::ms_RadarTrace[idx].BlipType != BLIPTYPE_UNUSED)
        {
            if (outX) *outX = CRadar::ms_RadarTrace[idx].position.x;
            if (outY) *outY = CRadar::ms_RadarTrace[idx].position.y;
            return true;
        }
    }
    for (int32 i = 0; i < NUM_RADAR_TRACES; i++)
    {
        if (CRadar::ms_RadarTrace[i].BlipType != BLIPTYPE_UNUSED &&
            CRadar::ms_RadarTrace[i].nBlipSprite == RADAR_SPRITE_WAYPOINT)
        {
            if (outX) *outX = CRadar::ms_RadarTrace[i].position.x;
            if (outY) *outY = CRadar::ms_RadarTrace[i].position.y;
            return true;
        }
    }
    return false;
}

// why the player can't be teleported now, or NULL. Only asked on a button press, so normal gameplay never pays for it
static const char *GetTeleportError()
{
    if (s_hasTeleported &&
        ((DWORD)(GetTickCount() - s_lastTeleportMs) < kTeleportCooldownMs ||
         (UInt32)(CTimer::m_FrameCounter - s_lastTeleportFrame) < kTeleportMinFrames))
        return "Teleport cooling down...";
    if (CEntryExitManager::CarlNXTransitionActive())
        return "Going through a door: wait";
    return NULL;
}

// The probe for the ground under a z hint starts this far above it: a roof over the spot is higher than that
static const float kPresetProbeUp = 2.0f;

// exactZ: hintZ is the ground itself (Freecam has looked for it)
static void ExecuteSafeTeleport(const char *label, float targetX, float targetY, float hintZ, bool hasHintZ,
                                float headingDeg, bool exactZ = false)
{
    CPlayerPed *pPed = FindPlayerPed();
    if (!pPed)
        return;

    const char *err = GetTeleportError();
    if (err)
    {
        DebugMenuError(err);
        return;
    }

    if (targetX < -2990.0f) targetX = -2990.0f;
    if (targetX >  2990.0f) targetX =  2990.0f;
    if (targetY < -2990.0f) targetY = -2990.0f;
    if (targetY >  2990.0f) targetY =  2990.0f;

    CVehicle *pVehicle = (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle) ? pPed->m_pMyVehicle : FindPlayerVehicle();

    CTimer::Stop();

    // If teleporting from inside an interior (e.g., CJ's house), switch back to the main exterior world first
    if (CGame::currArea != AREA_MAIN_MAP || pPed->GetAreaCode() != AREA_MAIN_MAP)
    {
        CGame::currArea = AREA_MAIN_MAP;
        pPed->SetAreaCode(AREA_MAIN_MAP);
        if (pVehicle)
            pVehicle->SetAreaCode(AREA_MAIN_MAP);
        CTimeCycle::StopExtraColour(false);
        CStreaming::RemoveBuildingsNotInArea(AREA_MAIN_MAP);

        // what a door out clears too, as the game does after a death indoors (CGameLogic::RestorePlayerStuffDuringResurrection)
        pPed->m_pLastEntryExit = NULL;
        CEntryExitManager::ClearEntryExitStack();
        CEntryExitManager::ms_exitEnterState = EE_DOING_NOTHING;
        CPopulation::bInPoliceStation = false;
        CShopping::RemoveLoadedShop();
        s_outsideDoor = NULL;
    }

    // Flush pending async streaming requests from the old area, release distant world RwObjects so their model/TXD
    // refcounts drop to 0, and evict unreferenced models/TXDs before LoadScene allocates the destination scene.
    // Their rqVertexBufferDelete/rqIndexBufferDelete/rqDeleteTexture queue ahead of new creates to bound peak BOs.
    const uint32 kKeepFlags = STRFLAG_DONTDELETE | STRFLAG_MISSION_REQUIRED | STRFLAG_FORCE_LOAD |
                              STRFLAG_PRIORITY_LOAD | STRFLAG_LOADSCENE;
    CStreaming::FlushRequestList();
    CStreaming::DeleteAllRwObjects();
    for (int i = 0; i < kTeleportMaxModelEvicts; i++)
    {
        if (!CStreaming::RemoveLeastUsedModel(kKeepFlags))
            break;
    }

    // Stream collision, IPLs, and scene models around the destination before querying ground Z
    CVector probePos(targetX, targetY, hasHintZ ? hintZ : 50.0f);
    CColStore::RequestCollision(probePos, AREA_MAIN_MAP);
    CStreaming::LoadSceneCollision(probePos);
    CStreaming::LoadScene(probePos);

    float groundZ = hasHintZ ? hintZ : 20.0f;
    bool foundGround = false;
    CEntity *hitEntity = NULL;

    if (exactZ)
    {
        groundZ = hintZ;
    }
    else if (hasHintZ)
    {
        float hitZ = CWorld::FindGroundZFor3DCoord(targetX, targetY, hintZ + kPresetProbeUp, &foundGround, &hitEntity);
        if (foundGround && CMaths::Abs(hitZ - hintZ) < 25.0f)
            groundZ = hitZ;
        else
            groundZ = hintZ;
    }
    else
    {
        float hitZ = CWorld::FindGroundZFor3DCoord(targetX, targetY, WORLD_LINE_TEST_TOP_Z, &foundGround, &hitEntity);
        if (!foundGround)
        {
            // Retry streaming at elevated Z in case destination is high terrain (e.g., Mount Chiliad / Tierra Robada)
            CVector highProbe(targetX, targetY, 500.0f);
            CColStore::RequestCollision(highProbe, AREA_MAIN_MAP);
            CStreaming::LoadSceneCollision(highProbe);
            hitZ = CWorld::FindGroundZFor3DCoord(targetX, targetY, WORLD_LINE_TEST_TOP_Z, &foundGround, &hitEntity);
        }
        if (foundGround)
            groundZ = hitZ;
        else
            groundZ = CWorld::FindGroundZForCoord(targetX, targetY);
        // Keep player above water surface if waypoint was placed over open ocean/rivers
        if (groundZ < 0.5f)
            groundZ = 0.5f;
    }

    if (pVehicle)
    {
        float finalZ = groundZ + pVehicle->GetDistanceFromCentreOfMassToBaseOfModel() + 0.40f;
        pVehicle->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        pVehicle->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
        pVehicle->Teleport(CVector(targetX, targetY, finalZ), false);
        if (headingDeg >= 0.0f)
        {
            pVehicle->SetHeading(DEGTORAD(headingDeg));
            pVehicle->UpdateRwMatrix();
        }
        CTheScripts::ClearSpaceForMissionEntity(CVector(targetX, targetY, finalZ), pVehicle);
    }
    else
    {
        float finalZ = groundZ + pPed->GetDistanceFromCentreOfMassToBaseOfModel() + 0.25f;
        pPed->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        pPed->Teleport(CVector(targetX, targetY, finalZ), false);
        if (headingDeg >= 0.0f)
        {
            float rad = DEGTORAD(headingDeg);
            pPed->m_fCurrentHeading = rad;
            pPed->m_fDesiredHeading = rad;
            pPed->SetHeading(rad);
            pPed->UpdateRwMatrix();
        }
        CTheScripts::ClearSpaceForMissionEntity(CVector(targetX, targetY, finalZ), pPed);
    }

    TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
    TheCamera.RestoreWithJumpCut();
    CTimer::Update();

    // Stamp after the (synchronous) load so the cooldown measures settle time, not load time
    s_hasTeleported     = true;
    s_lastTeleportMs    = GetTickCount();
    s_lastTeleportFrame = CTimer::m_FrameCounter;

    AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_SELECT, 0.0f, 1.0f);
    if (FrontEndMenuManager.m_PrefsUseVibration && !g_carlNXDebugMenuOpen)
        PortSwitchRumbleTrigger(0, 0.45f, 95);

    char msg[64];
    snprintf(msg, sizeof(msg), "Teleported: %s", label);
    SetDebugStatus(msg, false);
    ActionLog("TP -> %s", label);
    PortSwitchLog("[DebugMenu] Teleported to '%s' (%.1f, %.1f, %.1f) in_vehicle=%d",
                  label, targetX, targetY, groundZ, pVehicle ? 1 : 0);
}

// ---- v0.8.1: Freecam (photo mode) ----
//
// The scripts' own fixed camera (SET_FIXED_CAMERA_POSITION, POINT_CAMERA_AT_POINT), moved each frame from Pad.cpp's tick.
// That tick runs before CPad::Update, so what the sticks and buttons did is taken here and the player never sees it.
// Freeze World is a time scale of 0

// v0.9.0: two modes. In the camera mode the pad flies the camera; in the tripod mode (CONTROL CJ) the camera stays where
// it was left, turning after CJ if asked, and the pad is the game's again but for MINUS and R3. All that Freecam changes
// goes back in StopFreecam, the one way out

// a message, unless the picture has to stay clean
static void FreecamSay(const char *msg, bool isError)
{
    if (s_fcClean && !g_carlNXDebugMenuOpen)
        return;
    if (isError)
        DebugMenuError(msg);
    else
        DebugMenuOk(msg);
}

static void SetFreecamTime(int idx)
{
    s_fcTime = (idx + kFreecamTimeCount) % kFreecamTimeCount;
    if (s_fcActive)
        CTimer::SetTimeScale(kFreecamTimes[s_fcTime]);
    char msg[48];
    snprintf(msg, sizeof(msg), "World Speed: %s", kFreecamTimeNames[s_fcTime]);
    FreecamSay(msg, false);
}

static void StopFreecam(const char *reason, bool restoreCamera)
{
    if (!s_fcActive)
        return;
    CPlayerPed *pPed = FindPlayerPed();
    CarlNXPoseStop(pPed);
    CTimer::SetTimeScale(1.0f);
    CIplStore::ClearIplsNeededAtPosn();
    if (restoreCamera && pPed)
    {
        // no roll for whoever uses the fixed camera next. Its FOV is asked for only while s_fcActive
        const CVector noOffset(0.0f, 0.0f, 0.0f);
        TheCamera.m_vecFixedModeUpOffSet = noOffset;
        TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeUpOffSet = noOffset;
        TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
        TheCamera.RestoreWithJumpCut();
    }
    s_fcActive = false;
    s_fcTripod = false;
    s_fcClean  = false;
    s_fcDrain  = true;
    SyncActiveCheatMask();
    ActionLog("FREECAM -> OFF");
    PortSwitchLog("[DebugMenu] Freecam off: %s", reason);
}

// why Freecam can't run now, or NULL
static const char *GetFreecamError(CPlayerPed *pPed)
{
    if (!pPed)
        return "No player!";
    if (CCutsceneMgr::IsCutsceneRunning() || CCutsceneMgr::IsCutsceneProcessing())
        return "Unavailable during cutscene!";
    if (CTheScripts::IsPlayerOnAMission() || CTheScripts::bAlreadyRunningAMissionScript)
        return "Freecam: free roam only, no missions";
    if (CWorld::Players[0].PlayerState != CPlayerInfo::PLAYERSTATE_PLAYING || !pPed->IsAlive())
        return "Player is wasted / busted!";
    if (CEntryExitManager::CarlNXTransitionActive())
        return "Going through a door: wait";
    if (CReplay::Mode == REPLAY_MODE_PLAYBACK)
        return "Unavailable during a replay";
    if (CMenuSystem::NumMenusInUse() > 0)
        return "Close the shop's menu first";
    return NULL;
}

static CVector GetFreecamDirection()
{
    return CVector(-sinf(s_fcYaw) * cosf(s_fcPitch), cosf(s_fcYaw) * cosf(s_fcPitch), sinf(s_fcPitch));
}

static void PlaceFreecam()
{
    const CVector source(s_fcX, s_fcY, s_fcZ);
    const CVector forward = GetFreecamDirection();
    const CVector lookAt = source + forward * 10.0f;

    // Process_Fixed's up is (0, 0, 1) and this offset: the roll, clockwise, about the way the camera looks
    CVector upOffset(0.0f, 0.0f, 0.0f);
    if (s_fcRoll != 0.0f)
    {
        const CVector right(cosf(s_fcYaw), sinf(s_fcYaw), 0.0f);
        const CVector up = CrossProduct(right, forward);
        upOffset = up * cosf(s_fcRoll) + right * sinf(s_fcRoll) - CVector(0.0f, 0.0f, 1.0f);
    }

    TheCamera.m_vecFixedModeSource   = source;
    TheCamera.m_vecFixedModeVector   = lookAt;
    TheCamera.m_vecFixedModeUpOffSet = upOffset;
    if (s_fcHasCamera)
    {
        CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
        cam.m_cvecCamFixedModeSource   = source;
        cam.m_cvecCamFixedModeVector   = lookAt;
        cam.m_cvecCamFixedModeUpOffSet = upOffset;
    }
    // the buildings and the ground under the camera, besides the player's
    CColStore::AddCollisionNeededAtPosn(source);
    CIplStore::AddIplsNeededAtPosn(source);
}

static void StartFreecam(CPlayerPed *pPed)
{
    const char *err = GetFreecamError(pPed);
    if (!err && (TheCamera.GetFading() || TheCamera.GetScreenFadeStatus() != CLEAR_SCREEN))
        err = "Wait until the screen is clear";
    if (!err && (TheCamera.WhoIsInControlOfTheCamera == SCRIPT_CAM_CONTROL || TheCamera.m_WideScreenOn))
        err = "The game uses the camera right now";
    if (err)
    {
        DebugMenuError(err);
        return;
    }

    const CVector pos = TheCamera.GetPosition();
    const CVector forward = TheCamera.GetMatrix().GetForward();
    s_fcX     = pos.x;
    s_fcY     = pos.y;
    s_fcZ     = pos.z;
    s_fcYaw   = atan2f(-forward.x, forward.y);
    s_fcPitch = asinf(forward.z > 1.0f ? 1.0f : (forward.z < -1.0f ? -1.0f : forward.z));
    s_fcFov   = kFreecamFov;
    s_fcRoll  = 0.0f;

    TheCamera.SetCamPositionForFixedMode(pos, CVector(0.0f, 0.0f, 0.0f));
    TheCamera.TakeControlNoEntity(pos + GetFreecamDirection() * 10.0f, CCamera::TRANS_JUMP_CUT, SCRIPT_CAM_CONTROL);

    s_fcActive      = true;
    s_fcTripod      = false;
    s_fcTrack       = false;
    s_fcClean       = false;
    s_fcDrain       = false;
    s_fcHasCamera   = false;
    s_fcStartFrame  = CTimer::m_FrameCounter;
    s_fcLastMs      = GetTickCount();
    s_fcDocked      = PortSwitchIsDocked();
    s_fcAwayCount   = PortSwitchAwayCount();
    s_fcHintUntilMs = s_fcLastMs + 6000;
    s_fcWaitRelease = true;
    s_fcR3Armed     = false;
    s_fcPadMod      = -1;
    CTimer::SetTimeScale(kFreecamTimes[s_fcTime]);
    SyncActiveCheatMask();

    DebugMenuOk("Freecam: ON");
    ActionLog("FREECAM -> ON");
    PortSwitchLog("[DebugMenu] Freecam on at (%.1f, %.1f, %.1f) speed=%.2f hide_hud=%d", s_fcX, s_fcY, s_fcZ,
                  kFreecamTimes[s_fcTime], s_fcHideHud ? 1 : 0);
    g_carlNXDebugMenuOpen = 0;  // Pad.cpp keeps the held A from the game until it's let go
}

// the player to the ground (or the water) under the camera; ends Freecam
static void MovePlayerToFreecam(CPlayerPed *pPed)
{
    if (!s_fcActive)
    {
        DebugMenuError("Turn Freecam on first");
        return;
    }
    const char *err = GetTeleportError();
    const bool indoors = CGame::currArea != AREA_MAIN_MAP;
    if (!err && indoors && (pPed->m_nPedFlags.bInVehicle || FindPlayerVehicle()))
        err = "Exit vehicle first";

    bool found = false;
    float z = 0.0f;
    if (!err)
    {
        CEntity *pHit = NULL;
        z = CWorld::FindGroundZFor3DCoord(s_fcX, s_fcY, s_fcZ, &found, &pHit);
        float waterZ = 0.0f;
        if (!indoors && CWaterLevel::GetWaterLevel(s_fcX, s_fcY, s_fcZ, &waterZ, true, NULL) && waterZ < s_fcZ &&
            (!found || waterZ > z))
        {
            z     = waterZ;
            found = true;
        }
        if (!found)
            err = "No ground under the camera";
    }
    if (err)
    {
        FreecamSay(err, true);
        return;
    }

    float headingDeg = s_fcYaw * (180.0f / 3.14159265f);
    while (headingDeg < 0.0f)
        headingDeg += 360.0f;
    while (headingDeg >= 360.0f)
        headingDeg -= 360.0f;
    const float x = s_fcX, y = s_fcY;

    StopFreecam("CJ goes to the camera", true);
    if (!indoors)
    {
        ExecuteSafeTeleport("Freecam", x, y, z, true, headingDeg, true);
        return;
    }

    // the same interior, all of it loaded: no more than the move
    const float heading = DEGTORAD(headingDeg);
    pPed->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    pPed->Teleport(CVector(x, y, z + pPed->GetDistanceFromCentreOfMassToBaseOfModel() + 0.25f), false);
    pPed->m_fCurrentHeading = heading;
    pPed->m_fDesiredHeading = heading;
    pPed->SetHeading(heading);
    pPed->UpdateRwMatrix();
    DebugMenuOk("Teleported: Freecam");
    ActionLog("TP -> Freecam");
    PortSwitchLog("[DebugMenu] Teleported indoors to the freecam (%.1f, %.1f, %.1f) area=%d", x, y, z,
                  (int)CGame::currArea);
}

static void SetFreecamOption(bool *pOption, const char *name)
{
    *pOption = !*pOption;
    char msg[48];
    snprintf(msg, sizeof(msg), "%s: %s", name, *pOption ? "ON" : "OFF");
    FreecamSay(msg, false);
}

// the camera mode or CONTROL CJ
static void SetFreecamTripod(CPlayerPed *pPed, bool on)
{
    s_fcTripod = on;
    if (on)
    {
        CarlNXPoseStop(pPed);
        if (kFreecamTimes[s_fcTime] == 0.0f)
        {
            s_fcTime = 0;  // CJ can't move in a frozen world. Slow motion stays
            CTimer::SetTimeScale(kFreecamTimes[s_fcTime]);
        }
    }
    s_fcR3Armed     = false;
    s_fcWaitRelease = true;
    s_fcHintUntilMs = GetTickCount() + 4000;  // DrawFreecamHintImpl draws nothing with Clean HUD on
    FreecamSay(on ? "Control CJ: the camera stays here" : "Camera Mode", false);
    PortSwitchLog("[DebugMenu] Freecam mode: %s", on ? "control CJ" : "camera");
}

static void SetFreecamClean()
{
    s_fcClean = !s_fcClean;
    if (s_fcClean)
        s_statusUntilMs = GetTickCount();  // nothing more on the screen, this message neither
    else
    {
        s_fcHintUntilMs = GetTickCount() + 3000;
        DebugMenuOk("Clean HUD: OFF");
    }
}

static void ResetFreecamLens()
{
    s_fcFov  = kFreecamFov;
    s_fcRoll = 0.0f;
    FreecamSay("Zoom and roll reset", false);
}

static void SayFreecamPose(const char *err)
{
    if (err)
    {
        FreecamSay(err, true);
        return;
    }
    char msg[64];
    snprintf(msg, sizeof(msg), "Pose: %s", CarlNXPoseGetName(CarlNXPoseGetSelected()));
    FreecamSay(msg, false);
}

static void StepFreecamPose(CPlayerPed *pPed, int dir)
{
    if (!s_fcActive || s_fcTripod)
        SayFreecamPose(s_fcActive ? "Poses: go back to Camera Mode first" : "Turn Freecam on first");
    else
        SayFreecamPose(CarlNXPoseStep(pPed, dir));
}

static void ToggleFreecamPoseHold(CPlayerPed *pPed)
{
    const char *err = CarlNXPoseToggleHold(pPed);
    FreecamSay(err ? err : (CarlNXPoseIsHeld() ? "Pose: HOLD" : "Pose: LOOP"), err != NULL);
}

static void TickFreecamPose(CPlayerPed *pPed, DWORD nowMs)
{
    int pose = CARLNX_POSE_NONE;
    const int event = CarlNXPoseTick(pPed, kFreecamTimes[s_fcTime] == 0.0f, nowMs, &pose);
    if (event == CARLNX_POSE_EVENT_NONE)
        return;
    const char *anim  = CarlNXPoseGetAnimName(pose);
    const char *block = CarlNXPoseGetBlockName(pose);
    if (event == CARLNX_POSE_EVENT_STARTED)
        PortSwitchLog("[DebugMenu] Pose '%s' (%s in %s)", CarlNXPoseGetName(pose), anim, block);
    else if (event == CARLNX_POSE_EVENT_ENDED)
        PortSwitchLog("[DebugMenu] Pose '%s' ended by the game", CarlNXPoseGetName(pose));
    else if (event == CARLNX_POSE_EVENT_MISSING)
    {
        PortSwitchLog("[DebugMenu] Pose '%s' skipped: no %s in %s", CarlNXPoseGetName(pose), anim, block);
        SayFreecamPose(NULL);  // the one it went on to
    }
    else
    {
        PortSwitchLog("[DebugMenu] Pose '%s': %s didn't load in time", CarlNXPoseGetName(pose), block);
        FreecamSay("The pose's animation didn't load", true);
    }
}

// a stick's axis (-128 to 127, its dead zone already off) as -1 to 1, finer near the middle
static float FreecamAxis(int16 value)
{
    float v = (float)value / 127.0f;
    if (v > 1.0f)
        v = 1.0f;
    if (v < -1.0f)
        v = -1.0f;
    return v * CMaths::Abs(v);
}

static float ClampFreecam(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static float WrapFreecamAngle(float v)
{
    while (v > 3.14159265f)
        v -= 2.0f * 3.14159265f;
    while (v < -3.14159265f)
        v += 2.0f * 3.14159265f;
    return v;
}

static void TakePadFromGame()
{
    CPad *pPad = CPad::GetPad(0);
    const int16 start = pPad->PCTempJoyState.Start;  // + still pauses
    pPad->PCTempJoyState.Clear();
    pPad->PCTempJoyState.Start = start;
    pPad->PCTempKeyState.Clear();
    pPad->PCTempMouseState.Clear();
    CPad::NewMouseControllerState.Clear();
    CPad::NewMouseControllerState.m_AmountMoved.x = 0.0f;
    CPad::NewMouseControllerState.m_AmountMoved.y = 0.0f;
    CPad::NewMouseControllerState.m_fWheelMoved   = 0.0f;
}

// TRACK CJ: the tripod's head turns after him, or after what he drives
static void TrackFreecamPlayer(CPlayerPed *pPed, float dt)
{
    CVehicle *pVehicle = FindPlayerVehicle();
    CVector target = pVehicle ? pVehicle->GetPosition() : pPed->GetPosition();
    target.z += pVehicle ? 0.3f : 0.4f;

    const CVector to = target - CVector(s_fcX, s_fcY, s_fcZ);
    const float flat = sqrtf(to.x * to.x + to.y * to.y);
    if (flat < 0.3f)
        return;  // right above or below: no way to turn to
    const float ease = 1.0f - expf(-6.0f * dt);
    s_fcYaw   = WrapFreecamAngle(s_fcYaw + WrapFreecamAngle(atan2f(-to.x, to.y) - s_fcYaw) * ease);
    s_fcPitch = ClampFreecam(s_fcPitch + (atan2f(to.z, flat) - s_fcPitch) * ease, -kFreecamMaxPitch, kFreecamMaxPitch);
}

// v0.9.0: the benchmark (CarlNXBenchmark.cpp). It has the pad to itself, + aside, until the buttons are up after it, so
// the A or B that closes its results never reaches CJ
static void TickBenchmark()
{
    if (!CarlNXBenchmarkNeedsTick())
        return;
    const BYTE *rgb = ControlsManager.m_NewJoyState.rgbButtons;
    bool anyHeld = false;
    for (int i = 0; i <= 15; i++)
    {
        if (i != 11 && (rgb[i] & PAD_DI_BUTTON_DOWN))  // 11: +, the pause
            anyHeld = true;
    }
    g_carlNXDebugMenuOpen = 0;
    TakePadFromGame();
    CarlNXBenchmarkTick((rgb[0] & PAD_DI_BUTTON_DOWN) != 0, (rgb[1] & PAD_DI_BUTTON_DOWN) != 0, anyHeld);

    const char *notice = CarlNXBenchmarkTakeNotice();
    if (notice)
    {
        SetDebugStatus(notice, false);
        ActionLog("%s", notice);
    }
    if (!CarlNXBenchmarkNeedsTick())
        SyncActiveCheatMask();
}

static void StartBenchmark(CPlayerPed *pPed)
{
    const char *err = s_missionPending >= 0 ? "A mission is starting" : CarlNXBenchmarkGetError();
    if (err)
    {
        DebugMenuError(err);
        return;
    }
    CarlNXPoseStop(pPed);
    StopFreecam("the benchmark", true);
    CarlNXBenchmarkStart();
    SyncActiveCheatMask();
    DebugMenuOk("Benchmark: B to exit");
    ActionLog("BENCHMARK -> START");
    g_carlNXDebugMenuOpen = 0;  // Pad.cpp keeps the held A from the game until it's let go
}

static void TickFreecam(CPlayerPed *pPed)
{
    if (!s_fcActive && !s_fcDrain)
        return;

    // dinput_port.cpp's order (window_sdl2.cpp's controllerButtons), as Pad.cpp reads the menu's
    const BYTE *rgb = ControlsManager.m_NewJoyState.rgbButtons;
    const bool btnA     = (rgb[0] & PAD_DI_BUTTON_DOWN) != 0;
    const bool btnB     = (rgb[1] & PAD_DI_BUTTON_DOWN) != 0;
    const bool btnY     = (rgb[2] & PAD_DI_BUTTON_DOWN) != 0;
    const bool btnX     = (rgb[3] & PAD_DI_BUTTON_DOWN) != 0;
    const bool btnZL    = (rgb[4] & PAD_DI_BUTTON_DOWN) != 0;
    const bool btnZR    = (rgb[5] & PAD_DI_BUTTON_DOWN) != 0;
    const bool btnL     = (rgb[6] & PAD_DI_BUTTON_DOWN) != 0;
    const bool btnR     = (rgb[7] & PAD_DI_BUTTON_DOWN) != 0;
    const bool btnMinus = (rgb[8] & PAD_DI_BUTTON_DOWN) != 0;
    const bool btnL3    = (rgb[9] & PAD_DI_BUTTON_DOWN) != 0;
    const bool btnR3    = (rgb[10] & PAD_DI_BUTTON_DOWN) != 0;
    const bool dpadU    = (rgb[12] & PAD_DI_BUTTON_DOWN) != 0;
    const bool dpadR    = (rgb[13] & PAD_DI_BUTTON_DOWN) != 0;
    const bool dpadD    = (rgb[14] & PAD_DI_BUTTON_DOWN) != 0;
    const bool dpadL    = (rgb[15] & PAD_DI_BUTTON_DOWN) != 0;
    const bool anyDpad  = dpadU || dpadR || dpadD || dpadL;
    const bool anyHeld  = btnA || btnB || btnX || btnY || btnZL || btnZR || btnL || btnR || btnMinus || btnL3 ||
                          btnR3 || anyDpad;

    if (!s_fcActive)
    {
        if (anyHeld)
            TakePadFromGame();
        else
        {
            s_fcDrain = false;
            SyncActiveCheatMask();
        }
        return;
    }

    // the camera is this one's from a frame or two after the start. If the game takes it later, it keeps it
    const bool hasCamera = TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FIXED &&
                           TheCamera.WhoIsInControlOfTheCamera == SCRIPT_CAM_CONTROL;
    if (hasCamera)
        s_fcHasCamera = true;
    else if (s_fcHasCamera || (UInt32)(CTimer::m_FrameCounter - s_fcStartFrame) > 10)
    {
        StopFreecam("the game took the camera", false);
        return;
    }
    // a shop's or a mission's script has put the fixed camera somewhere else (CJ can walk into one in the tripod mode)
    const CVector &placed = TheCamera.m_vecFixedModeSource;
    if (placed.x != s_fcX || placed.y != s_fcY || placed.z != s_fcZ)
    {
        StopFreecam("a script took the camera", false);
        return;
    }
    if (PortSwitchAwayCount() != s_fcAwayCount || PortSwitchIsDocked() != s_fcDocked)
    {
        StopFreecam("the console was away, docked or undocked", true);
        SetDebugStatus("Freecam: OFF", false);
        return;
    }
    const char *err = GetFreecamError(pPed);
    if (err)
    {
        StopFreecam(err, hasCamera);
        SetDebugStatus(err, true);
        return;
    }

    const DWORD nowMs = GetTickCount();
    float dt = (float)(DWORD)(nowMs - s_fcLastMs) / 1000.0f;
    s_fcLastMs = nowMs;
    if (dt > 0.1f)
        dt = 0.1f;

    CTimer::SetTimeScale(kFreecamTimes[s_fcTime]);  // the game sets it back to 1 here and there
    TickFreecamPose(pPed, nowMs);

    // each button's press, and what they were for the next frame
    const bool hitA = btnA && !s_fcPrevA, hitB = btnB && !s_fcPrevB, hitX = btnX && !s_fcPrevX;
    const bool hitY = btnY && !s_fcPrevY, hitR3 = btnR3 && !s_fcPrevR3;
    const bool hitMinus = btnMinus && !s_fcPrevMinus && !(btnL && btnR);  // L + R + MINUS is kept free
    const bool hitDpadU = dpadU && !s_fcPrevDpadU, hitDpadD = dpadD && !s_fcPrevDpadD;
    const bool hitDpadL = dpadL && !s_fcPrevDpadL, hitDpadR = dpadR && !s_fcPrevDpadR;
    s_fcPrevA     = btnA;
    s_fcPrevB     = btnB;
    s_fcPrevX     = btnX;
    s_fcPrevY     = btnY;
    s_fcPrevR3    = btnR3;
    s_fcPrevMinus = btnMinus;
    s_fcPrevDpadU = dpadU;
    s_fcPrevDpadD = dpadD;
    s_fcPrevDpadL = dpadL;
    s_fcPrevDpadR = dpadR;

    if (s_fcTripod && s_fcTrack)
        TrackFreecamPlayer(pPed, dt);

    if (g_carlNXDebugMenuOpen)
    {
        if (!s_fcTripod)
            TakePadFromGame();  // in the tripod mode the menu itself keeps the pad from the game
        s_fcWaitRelease = true;
        s_fcR3Armed     = false;
        s_fcHintUntilMs = nowMs + 3000;
        PlaceFreecam();
        return;
    }

    const CControllerState joy = CPad::GetPad(0)->PCTempJoyState;
    if (!s_fcTripod || s_fcWaitRelease)
        TakePadFromGame();
    const bool ready = !s_fcWaitRelease;
    if (!anyHeld)
        s_fcWaitRelease = false;

    // ---- the tripod: MINUS and R3 are Freecam's (CarlNXFreecamOwnsJoyButton), the rest is CJ's ----
    if (s_fcTripod)
    {
        PlaceFreecam();
        if (!ready)
            return;
        // R3 counts when it's let go, so that L3 + R3 is only the menu's
        if (hitR3)
            s_fcR3Armed = true;
        if (btnL3)
            s_fcR3Armed = false;
        if (hitMinus)
            SetFreecamTripod(pPed, false);
        else if (!btnR3 && s_fcR3Armed)
        {
            s_fcR3Armed = false;
            SetFreecamOption(&s_fcTrack, "Track CJ");
        }
        return;
    }

    // ---- look and move: finer with the zoom ----
    const float lookRate = s_fcFov / kFreecamFov;
    s_fcYaw   = WrapFreecamAngle(s_fcYaw - FreecamAxis(joy.RightStickX) * 2.0f * lookRate * dt);
    s_fcPitch = ClampFreecam(s_fcPitch - FreecamAxis(joy.RightStickY) * 1.5f * lookRate * dt, -kFreecamMaxPitch,
                             kFreecamMaxPitch);

    float step = kFreecamSpeeds[s_fcSpeed] * dt;
    float upDown = 0.0f;
    if (ready)
    {
        if (btnR)
            step *= 4.0f;
        if (btnL)
            step *= 0.25f;
        upDown = (btnZR ? 1.0f : 0.0f) - (btnZL ? 1.0f : 0.0f);
    }
    const CVector forward = GetFreecamDirection();
    const float ahead = -FreecamAxis(joy.LeftStickY) * step;
    const float side  = FreecamAxis(joy.LeftStickX) * step;
    s_fcX += forward.x * ahead + cosf(s_fcYaw) * side;
    s_fcY += forward.y * ahead + sinf(s_fcYaw) * side;
    s_fcZ += forward.z * ahead + upDown * step;

    // on the map, or near the player indoors (there is nothing else to see)
    if (CGame::currArea != AREA_MAIN_MAP)
    {
        const CVector &player = pPed->GetPosition();
        const float kRange = 120.0f;
        s_fcX = ClampFreecam(s_fcX, player.x - kRange, player.x + kRange);
        s_fcY = ClampFreecam(s_fcY, player.y - kRange, player.y + kRange);
        s_fcZ = ClampFreecam(s_fcZ, player.z - kRange, player.z + kRange);
    }
    else
    {
        s_fcX = ClampFreecam(s_fcX, -2990.0f, 2990.0f);
        s_fcY = ClampFreecam(s_fcY, -2990.0f, 2990.0f);
        s_fcZ = ClampFreecam(s_fcZ, -90.0f, 900.0f);
    }

    // ---- D-pad: alone, with L or with R. What was held when it went down has to stay as it was until it's up, so letting
    // go of L first doesn't turn a pose's frame into the zoom ----
    const int padMod = (btnL ? 1 : 0) | (btnR ? 2 : 0);
    if (!anyDpad)
        s_fcPadMod = -1;
    else if (s_fcPadMod < 0)
        s_fcPadMod = padMod;
    if (ready && anyDpad && s_fcPadMod == padMod)
    {
        const float across = (dpadR ? 1.0f : 0.0f) - (dpadL ? 1.0f : 0.0f);
        const float updown = (dpadU ? 1.0f : 0.0f) - (dpadD ? 1.0f : 0.0f);
        if (padMod == 0)
        {
            if (hitDpadL != hitDpadR)
                StepFreecamPose(pPed, hitDpadR ? 1 : -1);
            s_fcFov = ClampFreecam(s_fcFov - updown * 40.0f * dt, kFreecamMinFov, kFreecamMaxFov);
        }
        else if (padMod == 1)
        {
            if (across != 0.0f)
            {
                const char *turnErr = CarlNXPoseTurn(pPed, -across * 1.8f * dt);
                if (turnErr && (hitDpadL || hitDpadR))
                    FreecamSay(turnErr, true);
            }
            if (updown != 0.0f)
            {
                const char *scrubErr = CarlNXPoseScrub(pPed, updown * 0.3f * dt);
                if (hitDpadU || hitDpadD)
                    FreecamSay(scrubErr ? scrubErr : "Pose: HOLD", scrubErr != NULL);
            }
        }
        else if (padMod == 2)
        {
            s_fcRoll = ClampFreecam(s_fcRoll + across * 0.8f * dt, -kFreecamMaxRoll, kFreecamMaxRoll);
            if (hitDpadU)
                ToggleFreecamPoseHold(pPed);
            else if (hitDpadD)
                ResetFreecamLens();
        }
    }
    PlaceFreecam();

    // ---- buttons ----
    if (!ready)
        return;
    if (hitB)
    {
        const bool quiet = s_fcClean;
        StopFreecam("B", true);
        if (!quiet)
            AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_BACK, 0.0f, 1.0f);
    }
    else if (hitA)
        MovePlayerToFreecam(pPed);
    else if (hitMinus)
        SetFreecamTripod(pPed, true);
    else if (hitX)
        SetFreecamTime(s_fcTime + 1);
    else if (hitY)
        SetFreecamClean();
}

// ---- v0.8.1: Interiors ----

static int CompareInteriors(const void *pA, const void *pB)
{
    const CarlNXInterior *a = (const CarlNXInterior *)pA;
    const CarlNXInterior *b = (const CarlNXInterior *)pB;
    if (a->hasWayOut != b->hasWayOut)
        return a->hasWayOut ? -1 : 1;
    return strcmp(a->title, b->title);
}

// Each time the menu opens: every interior's name once, from the IPLs' entry exits (the ones the burglary houses' doors
// add come after PC's 400 and go again). First the ones a door leads out of, then the ones only the menu gets one out of
static void BuildInteriorList()
{
    s_interiorCount     = 0;
    s_interiorItemCount = 2;  // the header and RETURN TO EXTERIOR
    if (CEntryExitManager::mp_poolEntryExits == NULL)
        return;

    CEntryExitPool &pool = CEntryExitManager::GetEntryExitPool();
    for (int32 i = 0; i < NUM_SAVED_ENTRY_EXITS && i < pool.GetSize(); i++)
    {
        CEntryExit *pEE = pool.GetSlot(i);
        if (!pEE || pEE->areacode == AREA_MAIN_MAP || pEE->cTitle[0] == '\0' ||
            (pEE->flags & (EEFLAG_DELETE_AFTER_USE | EEFLAG_NO_TELEPORT)))
            continue;

        char title[ENTRYEXIT_TITLE_LENGTH + 1];  // cTitle has no 0 after 8 characters
        memcpy(title, pEE->cTitle, ENTRYEXIT_TITLE_LENGTH);
        title[ENTRYEXIT_TITLE_LENGTH] = '\0';
        char text[ENTRYEXIT_TITLE_LENGTH + 1];
        int n = 0;
        for (; title[n] != '\0'; n++)
        {
            char c = title[n];
            if (c >= 'a' && c <= 'z')
                c = (char)(c - 'a' + 'A');
            text[n] = c;
        }
        text[n] = '\0';
        if (strcmp(text, "CHANGER") == 0)  // the wardrobes' changing room: its script puts the player there itself
            continue;

        const bool hasWayOut = pEE->pLink != NULL && pEE->pLink->areacode == AREA_MAIN_MAP;
        int slot = -1;
        for (int k = 0; k < s_interiorCount && slot < 0; k++)
        {
            if (strcmp(s_interiors[k].title, text) == 0)
                slot = k;
        }
        if (slot >= 0)
        {
            if (hasWayOut && !s_interiors[slot].hasWayOut)
            {
                s_interiors[slot].index     = i;
                s_interiors[slot].hasWayOut = true;
            }
            continue;
        }
        if (s_interiorCount >= kMaxInteriors)
            break;

        CarlNXInterior &entry = s_interiors[s_interiorCount++];
        entry.index     = i;
        entry.hasWayOut = hasWayOut;
        strcpy(entry.title, text);
        const char *name = TheText.Get(title);  // the name the HUD shows inside, if it has one
        if (name && name[0] != '\0')
            snprintf(entry.label, sizeof(entry.label), "%s  %s", text, name);
        else
            strcpy(entry.label, text);
        for (char *p = entry.label; *p != '\0'; p++)
        {
            if (*p == '_' || *p == '~')  // CFont has no '_', and a '~' of a name cut short would start a token
                *p = ' ';
        }
    }
    qsort(s_interiors, s_interiorCount, sizeof(s_interiors[0]), CompareInteriors);

    for (int k = 0; k < s_interiorCount; k++)
    {
        if (k == 0 || s_interiors[k].hasWayOut != s_interiors[k - 1].hasWayOut)
        {
            CarlNXDebugItem &header = s_interiorItems[s_interiorItemCount++];
            header.kind  = IK_HEADER;
            header.id    = IT_NONE;
            header.label = s_interiors[k].hasWayOut ? "INTERIORS (THE DOOR LEADS OUT)" : "NO WAY OUT: USE RETURN TO EXTERIOR";
        }
        CarlNXDebugItem &item = s_interiorItems[s_interiorItemCount++];
        item.kind  = IK_ITEM;
        item.id    = IT_IN_BASE + k;
        item.label = s_interiors[k].label;
    }
}

// why the player can't be taken into or out of an interior now, or NULL
static const char *GetInteriorError(CPlayerPed *pPed)
{
    if (CTheScripts::IsPlayerOnAMission() || CTheScripts::bAlreadyRunningAMissionScript)
        return "Unavailable on a mission";
    if (CWorld::Players[0].PlayerState != CPlayerInfo::PLAYERSTATE_PLAYING || !pPed->IsAlive())
        return "Player is wasted / busted!";
    if (CMenuSystem::NumMenusInUse() > 0)
        return "Close the shop's menu first";
    if (TheCamera.GetFading() || TheCamera.GetScreenFadeStatus() != CLEAR_SCREEN)
        return "Wait until the screen is clear";
    return GetTeleportError();
}

static void EnterInterior(CPlayerPed *pPed, int index)
{
    const CarlNXInterior &interior = s_interiors[index];
    CEntryExit *pInside = CEntryExitManager::GetEntryExit(interior.index);

    const char *err = GetInteriorError(pPed);
    if (!err && (pPed->m_nPedFlags.bInVehicle || pPed->GetPedState() == PED_DRIVING || FindPlayerVehicle()))
        err = "Exit vehicle first";
    if (!err && pPed->GetPedIntelligence()->GetTaskJetPack())
        err = "Drop Jetpack first";
    if (!err && !pPed->CanPlayerStartMission())
        err = "Stand still, then try again";
    if (!err && (!pInside || strnicmp(pInside->cTitle, interior.title, ENTRYEXIT_TITLE_LENGTH) != 0))
        err = "Interior not loaded: reopen the menu";
    if (err)
    {
        DebugMenuError(err);
        return;
    }

    const bool wasOutside = CGame::currArea == AREA_MAIN_MAP;
    const CVector pos = pPed->GetPosition();
    CShopping::RemoveLoadedShop();  // from one shop straight into the next
    CEntryExit *pDoor = CEntryExitManager::CarlNXWarpInside(pInside);
    if (!pDoor)
    {
        DebugMenuError("Going through a door: wait");
        return;
    }
    if (wasOutside)
    {
        s_outsideX       = pos.x;
        s_outsideY       = pos.y;
        s_outsideZ       = pos.z;
        s_outsideHeading = pPed->m_fCurrentHeading * (180.0f / 3.14159265f);
        while (s_outsideHeading < 0.0f)
            s_outsideHeading += 360.0f;
        s_outsideDoor = pDoor;
    }
    else if (s_outsideDoor)
        s_outsideDoor = pDoor;  // from one interior to the next: still back to where it started

    char msg[64];
    snprintf(msg, sizeof(msg), "Entering: %s", interior.title);
    DebugMenuOk(msg);
    ActionLog("INTERIOR -> %s", interior.title);
    PortSwitchLog("[DebugMenu] Interior '%s' (entry exit %d, area %d, way out %d)", interior.title,
                  (int)interior.index, (int)pInside->areacode, interior.hasWayOut ? 1 : 0);
    g_carlNXDebugMenuOpen = 0;  // Pad.cpp keeps the held A from the game until it's let go
}

static void ReturnToExterior(CPlayerPed *pPed)
{
    if (CGame::currArea == AREA_MAIN_MAP && pPed->GetAreaCode() == AREA_MAIN_MAP)
    {
        DebugMenuError("Already outside");
        return;
    }
    const char *err = GetInteriorError(pPed);
    if (err)
    {
        DebugMenuError(err);
        return;
    }

    // the door the player came in by, unless an interior without one or a script put him here
    CEntryExit *pDoor = CEntryExitManager::ms_entryExitStackPosn > 0 ? CEntryExitManager::ms_entryExitStack[0] : NULL;
    if (s_outsideDoor && pDoor == s_outsideDoor)
        ExecuteSafeTeleport("Exterior", s_outsideX, s_outsideY, s_outsideZ, true, s_outsideHeading);
    else if (pDoor && pDoor->areacode == AREA_MAIN_MAP)
        ExecuteSafeTeleport("Exterior", pDoor->spawnx, pDoor->spawny, pDoor->spawnz, true,
                            pDoor->spawnrot < 0.0f ? pDoor->spawnrot + 360.0f : pDoor->spawnrot);
    else
    {
        const CarlNXPresetLocation &home = kTeleportPresets[0];
        ExecuteSafeTeleport(home.label, home.x, home.y, home.z, true, home.headingDeg);
    }
}

// the spawns' guards (CCheat::VehicleCheat itself returns NULL indoors and with more than 50 cars in the pool); a
// cutscene is refused before this, by ExecuteItem
static bool CanSpawnVehicle(CPlayerPed *pPed, int32 modelId)
{
    if (!pPed)
        return false;
    if (CGame::currArea != AREA_MAIN_MAP || pPed->GetAreaCode() != AREA_MAIN_MAP)
    {
        DebugMenuError("Can't spawn vehicles indoors!");
        return false;
    }
    if (!CModelInfo::GetModelInfo(modelId))
    {
        DebugMenuError("Vehicle model unavailable!");
        return false;
    }
    return true;
}

static void SpawnPresetVehicle(int32 modelId, const char *name)
{
    if (!CanSpawnVehicle(FindPlayerPed(), modelId))
        return;
    if (CCheat::VehicleCheat(modelId))
    {
        char msg[64];
        snprintf(msg, sizeof(msg), "Spawned: %s", name);
        DebugMenuOk(msg);
        ActionLog("CAR -> %s (%d)", name, (int)modelId);
        PortSwitchLog("[DebugMenu] Spawned vehicle model=%d (%s)", (int)modelId, name);
    }
    else
    {
        DebugMenuError("Spawn failed (pool full)!");
    }
}

// a cheat that spawns more than one model (the Tanker's trailer) through its own CCheat function, which returns nothing:
// a vehicle more in the pool is its success
static void SpawnVehicleEntry(const CarlNXVehicleSpawn &veh)
{
    if (!veh.fn)
    {
        SpawnPresetVehicle(veh.modelId, veh.name);
        return;
    }
    if (!CanSpawnVehicle(FindPlayerPed(), veh.modelId))
        return;
    const int before = CPools::GetVehiclePool().GetNoOfUsedSpaces();
    veh.fn();
    if (CPools::GetVehiclePool().GetNoOfUsedSpaces() > before)
    {
        char msg[64];
        snprintf(msg, sizeof(msg), "Spawned: %s", veh.name);
        DebugMenuOk(msg);
        ActionLog("CAR -> %s (%d)", veh.name, (int)veh.modelId);
        PortSwitchLog("[DebugMenu] Spawned vehicle model=%d (%s) via its cheat", (int)veh.modelId, veh.name);
    }
    else
    {
        DebugMenuError("Spawn failed (pool full)!");
    }
}

// ---- v0.7.0: the PC cheat keyboard ----

static void RequestCheatKeyboard()
{
    if (s_kbState != KB_IDLE)
        return;
    s_kbState = KB_REQUESTED;
    SetDebugStatus("Opening keyboard...", false);
    AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_SELECT, 0.0f, 1.0f);
}

// the keyboard's code as PC's keyboard would type it: A-Z (lower case raised) and 0-9, in order; spaces and anything
// else (none is in a cheat) are left out. Returns the length
static int SanitizeCheatCode(const char *in, char *out, int outSize)
{
    int n = 0;
    for (const char *p = in; *p != '\0' && n < outSize - 1; p++)
    {
        char c = *p;
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
            out[n++] = c;
    }
    out[n] = '\0';
    return n;
}

// from CarlNXDebugMenuTickCheats, in Pad.cpp's tick: each character to CCheat::AddToCheatString, as CCheat::DoCheats
// does with PC's typed keys, so every PC v1.0 cheat (its CRC32 hash keys) works as on PC, the game's own "cheat
// activated" message included. The times-cheated stat counts the cheats it matched
static void ApplyCheatKeyboardResult()
{
    const int result = s_kbResult;
    char code[40];
    const int len = SanitizeCheatCode(s_kbText, code, (int)sizeof(code));
    memset(s_kbText, 0, sizeof(s_kbText));
    s_kbState = KB_IDLE;
    SyncActiveCheatMask();

    if (result < 0)
    {
        DebugMenuError("Keyboard unavailable!");
        return;
    }
    if (result == 0)
    {
        SetDebugStatus("Cheat entry cancelled", false);
        return;
    }
    if (len == 0)
    {
        DebugMenuError("No cheat code entered");
        return;
    }
    if (CCutsceneMgr::IsCutsceneRunning())  // AddToCheatString would drop every character
    {
        DebugMenuError("Unavailable during cutscene!");
        return;
    }

    const float before = CStats::GetStatValue(TIMES_CHEATED);
    for (int i = 0; i < len; i++)
        CCheat::AddToCheatString(code[i]);
    const int matched = (int)(CStats::GetStatValue(TIMES_CHEATED) - before + 0.5f);

    if (matched > 0)
    {
        char msg[64];
        snprintf(msg, sizeof(msg), "Cheat accepted: %s", code);
        DebugMenuOk(msg);
        ActionLog("PC CHEAT -> %s", code);
        PortSwitchLog("[Cheats] Keyboard code matched %d cheat(s) (%d characters)", matched, len);
    }
    else
    {
        DebugMenuError("No matching cheat code");
        ActionLog("PC CHEAT -> NO MATCH");
        PortSwitchLog("[Cheats] Keyboard code matched no cheat (%d characters)", len);
    }
}

// true while the menu ignores its input after the keyboard (see CarlNXKeyboardState)
static bool IsCheatKeyboardInputBlocked()
{
    if (s_kbState != KB_IDLE)
        return true;
    if (!s_kbSettling)
        return false;
    if ((int)(GetTickCount() - s_kbSettleUntilMs) < 0)
        return true;
    s_kbSettling = false;
    return false;
}

static CRunningScript *FindSkippableMissionScript()
{
    for (CRunningScript *pScript = CTheScripts::pActiveScripts; pScript; pScript = pScript->pNext)
    {
        if (pScript->IsThisAMissionScript && pScript->ThisMustBeTheOnlyMissionRunning && pScript->StackDepth >= 1)
            return pScript;
    }
    return NULL;
}

static int TrySkipActiveCutscene()
{
    if (!CCutsceneMgr::IsCutsceneRunning())
    {
        DebugMenuError("No active cutscene!");
        return 0;
    }
    if (!CCutsceneMgr::IsCutsceneLoaded() ||
        TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_FLYBY)
    {
        DebugMenuError("Cutscene still loading...");
        return 0;
    }
    if (CCutsceneMgr::WasCutsceneSkipped())
    {
        DebugMenuError("Cutscene already ending...");
        return 0;
    }
    // Request a single native skip press so CCutsceneMgr::Update_overlay()'s own IsCutsceneSkipButtonBeingPressed()
    // path calls SkipCutscene() with all camera/finale guards intact and never soft-locks waiting scripts.
    DebugMenuOk("Skipping active cutscene...");
    ActionLog("SKIP -> CUTSCENE");
    PortSwitchLog("[DebugMenu] Active cutscene skip triggered");
    return 1;
}

static void TryCancelCurrentMission()
{
    if (!CTheScripts::IsPlayerOnAMission())
    {
        DebugMenuError("Not on a mission (free roam)");
        return;
    }
    if (CCutsceneMgr::IsCutsceneRunning())
    {
        DebugMenuError("Skip active cutscene first!");
        return;
    }
    if (CTheScripts::FailCurrentMission != 0)
    {
        DebugMenuError("Mission is already being cancelled...");
        return;
    }
    CRunningScript *pMission = FindSkippableMissionScript();
    if (!pMission)
    {
        DebugMenuError("Mission can't be cancelled right now");
        return;
    }
    pMission->EndOfScriptedCutscenePC = 0;
    pMission->ActivateTime            = 0;
    CTheScripts::FailCurrentMission   = 2;
    DebugMenuOk("Mission cancelled (not passed)");
    ActionLog("CANCEL -> MISSION %.8s", pMission->ScriptName);
    PortSwitchLog("[DebugMenu] Mission cancel triggered for script=%.8s", pMission->ScriptName);
}

// ---------------------------------------------------------------------------------------------------------------------
// CHARACTER: safe player skin changer and ped spawner
//
// APPLY follows the engine's own COMMAND_SET_PLAYER_MODEL (script13.cpp); RESTORE CJ follows SET_PLAYER_MODEL 0 +
// COMMAND_BUILD_PLAYER_MODEL (script10.cpp), which the original missions use. clothes.cpp refuses to rebuild CJ's
// clothes onto a non-CJ model, which covers the engine paths that rebuild the player behind our back.
// ---------------------------------------------------------------------------------------------------------------------

// whether a model ID is one of the menu's own two (EnsureStorySlots), and which. -1: it isn't
static int FindStorySlot(int32 id)
{
    for (int i = 0; i < kStorySlots; i++)
    {
        if (kStorySlotIds[i] == id && s_storyModelInfo[i] != NULL && CModelInfo::GetModelInfo(id) == s_storyModelInfo[i])
            return i;
    }
    return -1;
}

static bool IsSkinnablePedModel(int32 id)
{
    if (id <= MODEL_CSPLAY || id >= kMaxPedModelId)
        return false;
    if (id >= 290 && id <= 299)  // special-actor slots: empty unless a script loads them
        return false;
    if (FindStorySlot(id) >= 0)  // STORY CHARACTERS has these
        return false;
    CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(id);
    if (!pModelInfo || pModelInfo->GetModelType() != MI_TYPE_PED)
        return false;
    // a slot with no img entry can never stream
    if (CStreaming::ms_aInfoForModel[id].GetCdSize() == 0)
        return false;
    return true;
}

static int StepPedBrowseId(int from, int dir)
{
    int id = from;
    for (int i = 0; i < kMaxPedModelId; i++)
    {
        id += dir;
        if (id >= kMaxPedModelId)
            id = MODEL_CSPLAY + 1;
        if (id <= MODEL_CSPLAY)
            id = kMaxPedModelId - 1;
        if (IsSkinnablePedModel(id))
            return id;
    }
    return from;
}

static bool StreamPedModel(int32 id)
{
    CStreaming::RequestModel(id, STRFLAG_MISSION_REQUIRED);
    CStreaming::LoadAllRequestedModels(false);
    CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(id);
    if (!CStreaming::HasModelLoaded(id) || !pModelInfo || pModelInfo->GetRwObject() == NULL)
    {
        CStreaming::SetMissionDoesntRequireModel(id);
        return false;
    }
    return true;
}

static void ReleasePedModel(int32 id)
{
    if (id > MODEL_CSPLAY && id < kMaxPedModelId)
        CStreaming::SetMissionDoesntRequireModel(id);
}

static const char *GetSkinGuardError(CPlayerPed *pPed, bool forApply)
{
    if (!pPed)
        return "No player!";
    if (CCutsceneMgr::IsCutsceneRunning())
        return "Unavailable during cutscene!";
    if (CWorld::Players[0].PlayerState != CPlayerInfo::PLAYERSTATE_PLAYING || !pPed->IsAlive())
        return "Player is wasted / busted!";
    if (pPed->m_nPedFlags.bInVehicle || pPed->GetPedState() == PED_DRIVING || FindPlayerVehicle())
        return "Exit vehicle first";
    if (pPed->GetPedIntelligence()->GetTaskJetPack())
        return "Drop Jetpack first";
    if (forApply && CTheScripts::IsPlayerOnAMission())
        return "Unavailable on a mission";
    return NULL;
}

static int32 GetHeldWeaponModelId(CPlayerPed *pPed)
{
    eWeaponType type = pPed->GetWeapon()->m_eWeaponType;
    if (type == WEAPONTYPE_UNARMED)
        return -1;
    CWeaponInfo *pInfo = CWeaponInfo::GetWeaponInfo(type, WEAPONSKILL_STD);
    return pInfo ? pInfo->GetModelId() : -1;
}

// the shared core of both swaps: no task, weapon object or IK chain may keep pointing into the old clump
static void SwapPlayerClump(CPlayerPed *pPed, int32 newModelId)
{
    CarlNXPoseStop(pPed);  // its task keeps a pointer into the clump too

    CTask *pIK = pPed->GetPedIntelligence()->GetTaskSecondaryIK();
    if (pIK)
        pIK->MakeAbortable(pPed, CTask::ABORT_PRIORITY_IMMEDIATE, NULL);

    // Crouching: the duck task keeps pointers to the clump's animations, whose delete callbacks don't run when the clump
    // goes. It would then never finish, and PlayerControlDucked ignores the stick while it ends. IMMEDIATE lets go of the
    // animations (a crouched roll's too, which URGENT refuses), URGENT then marks the task finished
    CTask *pDuck = pPed->GetPedIntelligence()->GetTaskSecondaryDuck();
    if (pDuck)
    {
        pDuck->MakeAbortable(pPed, CTask::ABORT_PRIORITY_IMMEDIATE, NULL);
        pDuck->MakeAbortable(pPed, CTask::ABORT_PRIORITY_URGENT, NULL);
    }

    const AssocGroupId animGroup = pPed->m_motionAnimGroup;

    pPed->RemoveWeaponModel(-1);
    CWorld::Remove(pPed);
    pPed->DeleteRwObject();
    pPed->m_nModelIndex = -1;
    pPed->SetModelIndex(newModelId);
    pPed->m_motionAnimGroup = animGroup;
    CWorld::Add(pPed);
}

static void ReattachHeldWeapon(CPlayerPed *pPed, int32 weaponModelId)
{
    if (weaponModelId > 0 && CStreaming::HasModelLoaded(weaponModelId))
        pPed->AddWeaponModel(weaponModelId);
}

static void ApplyPlayerSkin(int32 id, const char *name)
{
    CPlayerPed *pPed = FindPlayerPed();
    const char *err = GetSkinGuardError(pPed, true);
    if (err)
    {
        DebugMenuError(err);
        return;
    }
    if (!IsSkinnablePedModel(id) && FindStorySlot(id) < 0)
    {
        DebugMenuError("Not a valid ped model!");
        return;
    }
    if ((int)pPed->GetModelIndex() == id)
    {
        DebugMenuError("Already wearing this skin");
        return;
    }
    if (!StreamPedModel(id))
    {
        DebugMenuError("Ped model failed to stream!");
        PortSwitchLog("[DebugMenu] Skin model=%d failed to stream", (int)id);
        return;
    }

    const float health = pPed->m_nHealth;
    const float armour = pPed->m_nArmour;
    const int32 weaponModel = GetHeldWeaponModelId(pPed);
    const int   oldHeld = s_skinHeldModel;

    SwapPlayerClump(pPed, id);
    pPed->m_nHealth = health;
    pPed->m_nArmour = armour;
    ReattachHeldWeapon(pPed, weaponModel);
    pPed->ReApplyMoveAnims();

    if (oldHeld > 0 && oldHeld != id)
        ReleasePedModel(oldHeld);
    s_skinHeldModel = id;
    SyncActiveCheatMask();

    char msg[64];
    snprintf(msg, sizeof(msg), "Skin: %s (%d)", name, (int)id);
    DebugMenuOk(msg);
    ActionLog("SKIN -> %s (%d)", name, (int)id);
    PortSwitchLog("[DebugMenu] Player skin -> model=%d (%s)", (int)id, name);
}

static bool RestorePlayerCJ(const char *reason)
{
    CPlayerPed *pPed = FindPlayerPed();
    const char *err = GetSkinGuardError(pPed, false);
    if (err)
    {
        if (!reason)
            DebugMenuError(err);
        return false;
    }
    if ((int)pPed->GetModelIndex() == MODEL_NULL)
    {
        if (s_skinHeldModel > 0)
            ReleasePedModel(s_skinHeldModel);
        s_skinHeldModel = -1;
        SyncActiveCheatMask();
        if (!reason)
            DebugMenuOk("Already CJ");
        return true;
    }

    const float health = pPed->m_nHealth;
    const float armour = pPed->m_nArmour;
    const int32 weaponModel = GetHeldWeaponModelId(pPed);

    // SET_PLAYER_MODEL 0: a valid model-0 clump first, so RebuildPlayer never reads a NULL RwObject
    SwapPlayerClump(pPed, MODEL_NULL);
    // BUILD_PLAYER_MODEL: CJ's clothes, re-dress and animation transfer (Remove / Add balanced inside)
    CClothes::RebuildPlayer(pPed, false);
    CReplay::Init();
    pPed->m_motionAnimGroup = CClothes::GetDefaultPlayerMotionGroup();
    pPed->ReApplyMoveAnims();
    pPed->m_nHealth = health;
    pPed->m_nArmour = armour;
    ReattachHeldWeapon(pPed, weaponModel);

    if (s_skinHeldModel > 0)
        ReleasePedModel(s_skinHeldModel);
    s_skinHeldModel = -1;
    SyncActiveCheatMask();

    if (reason)
        SetDebugStatus("Skin: CJ restored", false);
    else
        DebugMenuOk("Skin: CJ restored");
    if (reason)
        ActionLog("SKIN -> CJ (%s)", reason);
    else
        ActionLog("SKIN -> CJ (0)");
    PortSwitchLog("[DebugMenu] Player skin -> CJ%s%s", reason ? " reason=" : "", reason ? reason : "");
    return true;
}

// The two models, made from the first special character's (what a mission's Sweet or Ryder is made with). False when
// something else, a mod's peds.ide, has one of the IDs
static bool EnsureStorySlots()
{
    for (int i = 0; i < kStorySlots; i++)
    {
        const int32 id = kStorySlotIds[i];
        CBaseModelInfo *pCurrent = CModelInfo::GetModelInfo(id);
        if (pCurrent != NULL && pCurrent == s_storyModelInfo[i])
            continue;
        CBaseModelInfo *pSpecial = CModelInfo::GetModelInfo(MODEL_SPECIAL01);
        if (pCurrent != NULL || !pSpecial || pSpecial->GetModelType() != MI_TYPE_PED)
            return false;

        CPedModelInfo *pFrom = (CPedModelInfo *)pSpecial;
        if (s_storyModelInfo[i] == NULL)
            s_storyModelInfo[i] = new CPedModelInfo;
        CPedModelInfo *pInfo = s_storyModelInfo[i];
        pInfo->Init();
        pInfo->SetColModel(&CTempColModels::ms_colModelPed1, false);
        pInfo->SetDefaultPedType(pFrom->GetDefaultPedType());
        pInfo->SetDefaultPedStats(pFrom->GetDefaultPedStats());
        pInfo->SetMotionAnimGroup(pFrom->GetMotionAnimGroup());
        pInfo->SetCanDriveCars(0);
        pInfo->SetFlags(0);
        pInfo->SetRadioStations(pFrom->GetFirstRadioStation(), pFrom->GetSecondRadioStation());
        pInfo->SetRace(pFrom->GetRace());
        pInfo->SetAudioPedType(pFrom->GetAudioPedType());
        pInfo->SetFirstVoice(pFrom->GetFirstVoice());
        pInfo->SetLastVoice(pFrom->GetLastVoice());
        pInfo->SetNextVoice(pFrom->GetFirstVoice());
        CModelInfo::SetModelInfo(id, pInfo);
        s_storySlotCharacter[i] = -1;
    }
    return true;
}

// a mod's peds.ide may give a story character an ID of its own: that one is used then. -1: it has none
static int32 FindStoryPedId(const char *model)
{
    int32 id = -1;
    if (CModelInfo::GetModelInfo(model, &id) == NULL || !IsSkinnablePedModel(id))
        return -1;
    return id;
}

// looked up once: the images' contents don't change while the game runs
static bool IsStoryCharacterAvailable(int index)
{
    if (!s_storyAvailableKnown)
    {
        s_storyAvailableKnown = true;
        int found = 0;
        for (int i = 0; i < kStoryCharacterCount; i++)
        {
            s_storyAvailable[i] = CStreaming::CarlNXHasExtraModel(kStoryCharacters[i].model) ||
                                  FindStoryPedId(kStoryCharacters[i].model) >= 0;
            if (s_storyAvailable[i])
                found++;
            else
                PortSwitchLog("[DebugMenu] Story character model '%s' isn't in the game's images",
                              kStoryCharacters[i].model);
        }
        PortSwitchLog("[DebugMenu] Story characters found: %d of %d", found, kStoryCharacterCount);
    }
    return s_storyAvailable[index];
}

static bool AreStorySlotsTaken()
{
    for (int i = 0; i < kStorySlots; i++)
    {
        CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(kStorySlotIds[i]);
        if (pModelInfo != NULL && pModelInfo != s_storyModelInfo[i])
            return true;
    }
    return false;
}

static bool IsWearingStoryCharacter(int playerModel, int index)
{
    const int slot = FindStorySlot(playerModel);
    return slot >= 0 && s_storySlotCharacter[slot] == index;
}

static void ApplyStoryCharacter(int index)
{
    const CarlNXStoryCharacter &character = kStoryCharacters[index];
    CPlayerPed *pPed = FindPlayerPed();
    const char *err = GetSkinGuardError(pPed, true);
    if (err)
    {
        DebugMenuError(err);
        return;
    }
    if (IsWearingStoryCharacter((int)pPed->GetModelIndex(), index))
    {
        DebugMenuError("Already wearing this skin");
        return;
    }
    if (!IsStoryCharacterAvailable(index))
    {
        DebugMenuError("Model not found in gta3.img!");
        return;
    }
    const int32 ownId = FindStoryPedId(character.model);
    if (ownId >= 0)
    {
        ApplyPlayerSkin(ownId, character.label);
        return;
    }
    if (!EnsureStorySlots())
    {
        DebugMenuError("Off: a mod uses ped ID 273 or 289");
        PortSwitchLog("[DebugMenu] Story characters are off: ped ID %d or %d is taken (modded peds.ide?)",
                      (int)kStorySlotIds[0], (int)kStorySlotIds[1]);
        return;
    }

    // the slot the player isn't wearing: nothing else uses either, so its old model has no one left
    const int slot = FindStorySlot((int32)pPed->GetModelIndex()) == 0 ? 1 : 0;
    const int32 id = kStorySlotIds[slot];
    if (s_storyModelInfo[slot]->GetNumRefs() > 0)
    {
        DebugMenuError("Skin slot busy, try again");
        return;
    }
    s_storySlotCharacter[slot] = index;
    CStreaming::RequestSpecialModel(id, character.model, STRFLAG_MISSION_REQUIRED);
    ApplyPlayerSkin(id, character.label);
}

static ePedType GetSafeAddPedType(int32 id)
{
    CPedModelInfo *pModelInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(id);
    ePedType type = pModelInfo->GetDefaultPedType();
    switch (type)
    {
    // the CPopulation::AddPed cases that take the model id as their occupation
    case PEDTYPE_CIVMALE:
    case PEDTYPE_CIVFEMALE:
    case PEDTYPE_MEDIC:
    case PEDTYPE_FIRE:
    case PEDTYPE_GANG1:
    case PEDTYPE_GANG2:
    case PEDTYPE_GANG3:
    case PEDTYPE_GANG4:
    case PEDTYPE_GANG5:
    case PEDTYPE_GANG6:
    case PEDTYPE_GANG7:
    case PEDTYPE_GANG8:
    case PEDTYPE_GANG9:
    case PEDTYPE_GANG10:
    case PEDTYPE_DEALER:
    case PEDTYPE_CRIMINAL:
    case PEDTYPE_PROSTITUTE:
    case PEDTYPE_SPECIAL:
        return type;
    // COP reads the occupation as an eCopType, and AddPed has no case for BUM / the player types (it would use an
    // unset pointer): spawn those as plain civilians
    default:
        return CPedType::IsFemaleType(type) ? PEDTYPE_CIVFEMALE : PEDTYPE_CIVMALE;
    }
}

static bool IsRemovableSpawnedPed(CPed *pPed)
{
    return pPed && !pPed->IsPlayer() && !pPed->m_nPedFlags.bInVehicle &&
           pPed->GetCharCreatedBy() == RANDOM_CHAR && !CPedGroups::IsInPlayersGroup(pPed);
}

static void TrackSpawnedPed(CPed *pPed)
{
    int32 &slot = s_spawnedPedRefs[s_spawnedPedNext];
    if (slot != 0)
    {
        CPed *pOld = CPools::GetPed(slot);
        if (pOld && pOld != pPed && IsRemovableSpawnedPed(pOld))
            CPopulation::RemovePed(pOld);
    }
    slot = CPools::GetPedRef(pPed);
    s_spawnedPedNext = (s_spawnedPedNext + 1) % kMaxSpawnedPeds;
}

static int RemoveSpawnedPeds()
{
    int removed = 0;
    for (int i = 0; i < kMaxSpawnedPeds; i++)
    {
        if (s_spawnedPedRefs[i] == 0)
            continue;
        CPed *pPed = CPools::GetPed(s_spawnedPedRefs[i]);
        if (IsRemovableSpawnedPed(pPed))
        {
            CPopulation::RemovePed(pPed);
            removed++;
        }
        s_spawnedPedRefs[i] = 0;
    }
    s_spawnedPedNext = 0;
    return removed;
}

static void SpawnPedInFront(int32 id, const char *name)
{
    CPlayerPed *pPed = FindPlayerPed();
    if (!pPed)
        return;
    if (CCutsceneMgr::IsCutsceneRunning())
    {
        DebugMenuError("Unavailable during cutscene!");
        return;
    }
    if (CWorld::Players[0].PlayerState != CPlayerInfo::PLAYERSTATE_PLAYING || !pPed->IsAlive())
    {
        DebugMenuError("Player is wasted / busted!");
        return;
    }
    if (!IsSkinnablePedModel(id))
    {
        DebugMenuError("Not a valid ped model!");
        return;
    }
    if (CPools::GetPedPool().GetNoOfFreeSpaces() < kMinFreePedSlots)
    {
        DebugMenuError("Ped pool full!");
        return;
    }
    if (!StreamPedModel(id))
    {
        DebugMenuError("Ped model failed to stream!");
        PortSwitchLog("[DebugMenu] Spawn model=%d failed to stream", (int)id);
        return;
    }

    CVehicle *pVehicle = FindPlayerVehicle();
    CEntity  *pAnchor  = pVehicle ? (CEntity *)pVehicle : (CEntity *)pPed;
    const CVector anchorPos = pAnchor->GetPosition();
    const CVector forward   = pAnchor->GetForward();
    const float   dist      = pVehicle ? 5.0f : 3.0f;

    CVector pos(anchorPos.x + forward.x * dist, anchorPos.y + forward.y * dist, anchorPos.z);
    bool foundGround = false;
    CEntity *hitEntity = NULL;
    float groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &foundGround, &hitEntity);
    pos.z = foundGround ? groundZ + 1.0f : pos.z + 0.5f;

    CPed *pNew = CPopulation::AddPed(GetSafeAddPedType(id), (UInt32)id, pos, true);
    if (!pNew)
    {
        if (id != s_skinHeldModel)
            ReleasePedModel(id);
        DebugMenuError("Spawn failed!");
        return;
    }

    // face the player
    const float heading = CGeneral::GetATanOfXY(anchorPos.x - pos.x, anchorPos.y - pos.y) - 1.5707964f;
    pNew->m_fCurrentHeading = heading;
    pNew->m_fDesiredHeading = heading;
    pNew->SetHeading(heading);
    pNew->UpdateRwMatrix();

    TrackSpawnedPed(pNew);

    // the live ped holds its own model ref: let the model go once it's gone, unless the player wears it
    if (id != s_skinHeldModel)
        ReleasePedModel(id);

    char msg[64];
    snprintf(msg, sizeof(msg), "Spawned ped: %s (%d)", name, (int)id);
    DebugMenuOk(msg);
    ActionLog("SPAWN -> %s (%d)", name, (int)id);
    PortSwitchLog("[DebugMenu] Spawned ped model=%d (%s) type=%d", (int)id, name, (int)pNew->GetPedType());
}

static const char *GetPedDisplayName(int32 id, char *buf, int bufSize)
{
    for (int i = 0; i < kTwinFauzaCount; i++)
    {
        if (kTwinFauzaSkins[i].modelId == id)
            return kTwinFauzaSkins[i].name;
    }
    snprintf(buf, bufSize, "PED %d", (int)id);
    return buf;
}

// Every frame (from Pad.cpp's tick) while a skin is worn: keep s_skinHeldModel in step with the player's real model
// and put CJ back before a mission can rebuild his clothes
static void TickSkinState(CPlayerPed *pPed)
{
    if (s_skinHeldModel <= 0)
        return;

    const int current = (int)pPed->GetModelIndex();
    if (current != s_skinHeldModel)
    {
        // a savegame load (model 0 again) or a script's SET_PLAYER_MODEL: our skin is gone, release its ref
        ReleasePedModel(s_skinHeldModel);
        s_skinHeldModel = -1;
        SyncActiveCheatMask();
        PortSwitchLog("[DebugMenu] Skin state reset (player model is now %d)", current);
        return;
    }

    if (CTheScripts::IsPlayerOnAMission())
    {
        DWORD nowMs = GetTickCount();
        if ((Int32)(nowMs - s_skinAutoRestoreNextMs) < 0)
            return;
        s_skinAutoRestoreNextMs = nowMs + 500;
        RestorePlayerCJ("mission start");  // retried every 500 ms until the guards pass (vehicle, jetpack...)
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// MISSIONS: starts a story mission as its trigger in main.scm does (docs/linux-port.md, "A mission from a save"): the
// trigger's own tests, $ONMISSION set to 1, then LOAD_AND_LAUNCH_MISSION_INTERNAL through the command's own handler.
// There is one mission script space, so a mission is never started over another: its code would be read over
// ---------------------------------------------------------------------------------------------------------------------

static bool IsMissionItem(int item)
{
    return item >= IT_MI_BASE && item <= IT_MI_BASE + kLastStoryMission;
}

// Their triggers want CJ in a car (High Stakes' in a low rider), and the script reads that car at once: on foot it is
// NULL, which crashes PC's code too (CESAR1, docs/journal's hookA)
static bool DoesMissionNeedCar(int mission)
{
    return mission == 36 || mission == 48;
}

static const char *GetMissionTitle(int mission)
{
    const int count = (int)(sizeof(kItemsMissions) / sizeof(kItemsMissions[0]));
    for (int i = 0; i < count; i++)
    {
        if (kItemsMissions[i].id == IT_MI_BASE + mission)
            return kItemsMissions[i].label;
    }
    return "?";
}

// Every mission's SCRIPT_NAME, from the first 1 KB of its script, read once (on the first A on a mission), and whether
// kMissionNames' numbers hold in this main.scm. All of them go to carlnx.log
static void ScanMissionScripts()
{
    if (s_missionScan != MISSION_SCAN_NONE)
        return;

    memset(s_missionScripts, 0, sizeof(s_missionScripts));
    int count = CTheScripts::NumberOfMissionScripts;
    if (count > NUM_MULTI_SCRIPTS)
        count = NUM_MULTI_SCRIPTS;

    CFileMgr::ChangeDir("\\");
    CFileMgr::SetDir("");
    s_native file = CFileMgr::OpenFile("data\\script\\main.scm", "rb");
    if (file <= 0)
    {
        PortSwitchLog("[DebugMenu] Missions: main.scm didn't open");
        return;  // tried again on the next A
    }
    for (int i = 0; i < count; i++)
    {
        static UInt8 head[1024];
        CFileMgr::Seek(file, CTheScripts::MultiScriptArray[i].StartOfScriptIndex, 0);
        const int got = CFileMgr::Read(file, (char *)head, sizeof(head));
        for (int k = 0; k + 3 + SCRIPT_TEXT_LABEL_LENGTH <= got; k++)
        {
            if (head[k] != (COMMAND_SCRIPT_NAME & 0xff) || head[k + 1] != (COMMAND_SCRIPT_NAME >> 8) ||
                head[k + 2] != ARGLIST_TEXT_LABEL)
                continue;
            for (int c = 0; c < SCRIPT_TEXT_LABEL_LENGTH; c++)
            {
                const char ch = (char)head[k + 3 + c];
                if (ch == '\0')
                    break;
                s_missionScripts[i][c] = (ch > ' ' && ch < 127) ? ch : '?';
            }
            break;
        }
    }
    CFileMgr::CloseFile(file);

    s_missionScan = count > kLastStoryMission ? MISSION_SCAN_OK : MISSION_SCAN_BAD;
    for (int i = 0; i < kMissionNameCount; i++)
    {
        const CarlNXMissionName &known = kMissionNames[i];
        if (known.index < count && _stricmp(s_missionScripts[known.index], known.name) == 0)
            continue;
        PortSwitchLog("[DebugMenu] Missions: %d is '%s', not %s", known.index,
                      known.index < count ? s_missionScripts[known.index] : "", known.name);
        if (known.anchor)
            s_missionScan = MISSION_SCAN_BAD;
    }

    PortSwitchLog("[DebugMenu] Missions: %d in main.scm, numbers %s", count,
                  s_missionScan == MISSION_SCAN_OK ? "OK" : "DON'T MATCH PC v1.0 (selector off)");
    for (int i = 0; i < count; i += 8)
    {
        char line[160];
        int len = 0;
        line[0] = '\0';
        for (int k = i; k < i + 8 && k < count; k++)
            len += snprintf(line + len, sizeof(line) - len, " %d=%s", k, s_missionScripts[k]);
        PortSwitchLog("[DebugMenu] Missions:%s", line);
    }
}

// why no mission can start now, or NULL
static const char *GetMissionGuardError(CPlayerPed *pPed)
{
    if (!pPed)
        return "No player!";
    if (CCutsceneMgr::IsCutsceneRunning() || CCutsceneMgr::IsCutsceneProcessing())
        return "Unavailable during cutscene!";
    if (CTheScripts::IsPlayerOnAMission())
        return "Finish or cancel this mission first";
    if (CTheScripts::FailCurrentMission != 0)
        return "Last mission is still ending...";
    if (CTheScripts::bAlreadyRunningAMissionScript)
        return "Another activity's script is running";
    if (CWorld::Players[0].PlayerState != CPlayerInfo::PLAYERSTATE_PLAYING || !pPed->IsAlive())
        return "Player is wasted / busted!";
    if (pPed->m_nPedFlags.bInVehicle || pPed->GetPedState() == PED_DRIVING || FindPlayerVehicle())
        return "Exit vehicle first";
    if (pPed->GetPedIntelligence()->GetTaskJetPack())
        return "Drop Jetpack first";
    if (CGame::currArea != AREA_MAIN_MAP || pPed->GetAreaCode() != AREA_MAIN_MAP)
        return "Go outside first";
    if (CGame::bMissionPackGame || CTheScripts::NumberOfExclusiveMissionScripts > 0)
        return "Unavailable with a mission pack";
    if (!CTheScripts::OnAMissionFlag || CTheScripts::pIdleScripts == NULL)
        return "Game scripts aren't ready";
    if (!pPed->CanPlayerStartMission())
        return "Stand still, then try again";
    return NULL;
}

// why this mission's script isn't the one in the list, or NULL
static const char *GetMissionScriptError(int mission)
{
    if (s_missionScan == MISSION_SCAN_NONE)
        return "main.scm couldn't be read!";
    if (s_missionScan == MISSION_SCAN_BAD)
        return "Off: main.scm isn't PC v1.0's";
    if (s_missionScripts[mission][0] == '\0')
        return "Mission script has no name!";
    for (int i = 0; i < kMissionNameCount; i++)
    {
        if (kMissionNames[i].index == mission && _stricmp(s_missionScripts[mission], kMissionNames[i].name) != 0)
            return "Mission script doesn't match!";
    }
    return NULL;
}

static bool IsMissionArmed(int mission)
{
    return s_missionArmed == mission && (DWORD)(GetTickCount() - s_missionArmedMs) < kMissionConfirmMs;
}

// A on a mission: the first one asks, the second one closes the menu and leaves the start to CarlNXDebugMenuTickCheats
static void SelectMission(int mission)
{
    if (DoesMissionNeedCar(mission))
    {
        s_missionArmed = -1;
        DebugMenuError("Needs a car: start it at its map marker");
        return;
    }
    const bool confirmed = IsMissionArmed(mission);
    s_missionArmed = -1;
    const char *err = GetMissionGuardError(FindPlayerPed());
    if (!err)
    {
        ScanMissionScripts();
        err = GetMissionScriptError(mission);
    }
    if (err)
    {
        DebugMenuError(err);
        return;
    }
    if (!confirmed)
    {
        s_missionArmed   = mission;
        s_missionArmedMs = GetTickCount();
        DebugMenuOk("Save in a spare slot first! A again: START");
        s_statusUntilMs = s_missionArmedMs + kMissionConfirmMs;
        return;
    }

    // the missions dress CJ and play his cutscenes: his own model first
    if ((int)FindPlayerPed()->GetModelIndex() != MODEL_NULL && !RestorePlayerCJ("mission start"))
    {
        DebugMenuError("RESTORE CJ first");
        return;
    }
    s_missionPending = mission;
    SyncActiveCheatMask();
    char msg[64];
    snprintf(msg, sizeof(msg), "Starting: %s", GetMissionTitle(mission));
    DebugMenuOk(msg);
    ActionLog("MISSION -> %s", GetMissionTitle(mission));
    g_carlNXDebugMenuOpen = 0;  // Pad.cpp keeps the held A from the game until it's let go
}

// from Pad.cpp's tick: before CTheScripts::Process in the frame, so no script is in the middle of a command
static void StartPendingMission(CPlayerPed *pPed)
{
    if (s_missionPending < 0)
        return;
    const int mission = s_missionPending;
    s_missionPending = -1;
    SyncActiveCheatMask();

    const char *err = GetMissionGuardError(pPed);
    if (!err)
        err = GetMissionScriptError(mission);
    if (!err && (int)pPed->GetModelIndex() != MODEL_NULL)
        err = "RESTORE CJ first";
    if (err)
    {
        SetDebugStatus(err, true);
        PortSwitchLog("[DebugMenu] Mission %d (%s) not started: %s", mission, GetMissionTitle(mission), err);
        return;
    }

    // $ONMISSION first, as the triggers: from here none of them starts its own
    Int32 *pOnMission = (Int32 *)&CTheScripts::ScriptSpace[CTheScripts::OnAMissionFlag];
    *pOnMission = 1;

    static CRunningScript s_trigger;  // never in the lists: it only runs this one command
    static UInt8 s_code[8];
    const UInt16 command = COMMAND_LOAD_AND_LAUNCH_MISSION_INTERNAL;
    const Int32  index   = mission;
    memcpy(&s_code[0], &command, sizeof(command));
    s_code[2] = ARGLIST_VALUE;
    memcpy(&s_code[3], &index, sizeof(index));
    s_trigger.Init();
    strcpy(s_trigger.ScriptName, "carlnx");
    s_trigger.BaseAddressOfThisScript = s_code;
    s_trigger.PCPointer = s_code;
    s_trigger.ProcessOneCommand();

    if (!CTheScripts::bAlreadyRunningAMissionScript)
    {
        *pOnMission = 0;
        SetDebugStatus("Mission didn't start!", true);
        PortSwitchLog("[DebugMenu] Mission %d (%s) didn't start", mission, GetMissionTitle(mission));
        return;
    }
    PortSwitchLog("[DebugMenu] Mission %d (%s) started, script=%s", mission, GetMissionTitle(mission),
                  s_missionScripts[mission]);
    s_missionFadeWatch = true;
    s_missionEndedMs   = 0;
    s_missionDarkMs    = 0;
    SyncActiveCheatMask();
}

// The parts of a mission that comes in several end in a fade out with the controls off, for the next part to open with
// (FINALEA and FINALEB: "End Of The Line"). Started from the menu, there is no next part: the screen would stay black
static void TickMissionFade()
{
    if (!s_missionFadeWatch)
        return;
    static const DWORD kDarkMs  = 2500;   // black for this long after the mission: nothing is coming
    static const DWORD kWatchMs = 15000;  // clear all this time: it ended well

    if (CTheScripts::IsPlayerOnAMission() || CTheScripts::bAlreadyRunningAMissionScript ||
        CCutsceneMgr::IsCutsceneRunning() || CCutsceneMgr::IsCutsceneProcessing())
    {
        s_missionEndedMs = 0;
        s_missionDarkMs  = 0;
        return;
    }
    const DWORD nowMs = GetTickCount();
    if (s_missionEndedMs == 0)
        s_missionEndedMs = nowMs | 1;

    // a death, an arrest and a door fade out and in themselves
    if (TheCamera.GetFading() || TheCamera.GetScreenFadeStatus() != DARK_SCREEN ||
        CWorld::Players[0].PlayerState != CPlayerInfo::PLAYERSTATE_PLAYING || CEntryExitManager::CarlNXTransitionActive())
    {
        s_missionDarkMs = 0;
        if ((DWORD)(nowMs - s_missionEndedMs) >= kWatchMs)
        {
            s_missionFadeWatch = false;
            SyncActiveCheatMask();
        }
        return;
    }
    if (s_missionDarkMs == 0)
        s_missionDarkMs = nowMs | 1;
    if ((DWORD)(nowMs - s_missionDarkMs) < kDarkMs)
        return;

    s_missionFadeWatch = false;
    SyncActiveCheatMask();
    CPad *pPad = CPad::GetPad(0);
    PortSwitchLog("[DebugMenu] The mission left the screen black: faded in (controls off 0x%x, wide screen %d, area %d)",
                  (unsigned)pPad->DisablePlayerControls, TheCamera.m_WideScreenOn ? 1 : 0, (int)CGame::currArea);
    if (pPad->DisablePlayerControls & DISABLE_CONTROLS_SCRIPT)
        CWorld::Players[0].MakePlayerSafe(false, 10.0f);  // SET_PLAYER_CONTROL 1
    TheCamera.SetWideScreenOff();
    TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
    TheCamera.RestoreWithJumpCut();
    CTheScripts::bScriptHasFadedOut = false;
    TheCamera.SetFadeColour(0, 0, 0);
    TheCamera.Fade(1.0f, CCamera::FADE_IN);
}

// ---------------------------------------------------------------------------------------------------------------------
// Item actions
// ---------------------------------------------------------------------------------------------------------------------

static bool IsCJOnly(int item)
{
    return item == IT_MAX_MUSCLE || item == IT_FAT || item == IT_SKINNY;
}

static bool IsAdjustableItem(int item)
{
    if (item >= IT_TF_BASE && item < IT_TF_BASE + kTwinFauzaCount)
        return true;
    switch (item)
    {
    case IT_TF_MODE:
    case IT_PED_ID:
    case IT_TIME:
    case IT_SPEED:
    case IT_WEATHER:
    case IT_FPS:
    case IT_UPSCALER:
    case IT_UPSCALER_MODE:
    case IT_WALKMAN_STATION:
    case IT_FC_SPEED:
    case IT_FC_MODE:
    case IT_FC_TIME:
    case IT_FC_POSE:
        return true;
    default:
        return false;
    }
}

static bool IsInteriorItem(int item)
{
    return item >= IT_IN_BASE && item < IT_IN_BASE + s_interiorCount;
}

// what moves the player, takes the camera or fades the screen: Freecam ends first
static bool DoesItemEndFreecam(int item)
{
    return IsInteriorItem(item) || IsMissionItem(item) || item == IT_RETURN_OUTSIDE || item == IT_WAYPOINT ||
           item == IT_SUICIDE || (item >= IT_TP_BASE && item < IT_TP_BASE + kTeleportPresetCount);
}

static bool IsCutsceneAllowedItem(int item)
{
    switch (item)
    {
    case IT_REAL_CLOCK:
    case IT_FC_HIDE_HUD:
    case IT_FC_TIME:
    case IT_FC_SPEED:
    case IT_CREDIT:
    case IT_FPS:
    case IT_WATERMARK:
    case IT_ACTION_LOG:
    case IT_RATE_TRACE:
    case IT_UPSCALER:
    case IT_UPSCALER_MODE:
    case IT_SAVE:
    case IT_DEFAULTS:
    case IT_CLEAR_WANTED:
    case IT_NEVER_WANTED:
    case IT_GOD_MODE:
    case IT_INF_AMMO:
    case IT_SKIP_CUTSCENE:
    case IT_TF_MODE:
    case IT_PED_ID:
    case IT_WALKMAN:
    case IT_WALKMAN_STATION:
    case IT_WALKMAN_STATUS:
    case IT_USER_TRACKS:
        return true;
    default:
        return false;
    }
}

static int GetSpeedIndex()
{
    const float scale = CTimer::GetTimeScale();
    if (scale < 0.75f)
        return 0;
    if (scale > 1.5f)
        return 2;
    return 1;
}

static void SetSpeedIndex(int idx)
{
    static const float kScales[3] = { 0.5f, 1.0f, 2.0f };
    static const char *const kNames[3] = { "SLOW-MO", "NORMAL", "FAST-MO" };
    if (s_fcActive)
    {
        DebugMenuError("Freecam has its own World Speed");
        return;
    }
    if (idx < 0) idx = 2;
    if (idx > 2) idx = 0;
    CTimer::SetTimeScale(kScales[idx]);
    char msg[48];
    snprintf(msg, sizeof(msg), "Game Speed: %s", kNames[idx]);
    SetDebugStatus(msg, false);
    ActionLog("SPEED -> %s", kNames[idx]);
}

static void AdjustClockHours(int delta)
{
    if (s_realClock && !s_realClockPaused)
    {
        DebugMenuError("Turn Real-Time Clock off first");
        return;
    }
    int h = ((int)CClock::ms_nGameClockHours + delta) % 24;
    if (h < 0)
        h += 24;
    CClock::ms_nGameClockHours   = (uint8)h;
    CClock::ms_nGameClockSeconds = 0;
    char msg[32];
    snprintf(msg, sizeof(msg), "Time: %02d:%02d", h, (int)CClock::ms_nGameClockMinutes);
    SetDebugStatus(msg, false);
    ActionLog("TIME -> %02d:%02d", h, (int)CClock::ms_nGameClockMinutes);
}

static void SetUpscaler(int mode)
{
    PortUpscalerSetMode(mode);
    char value[8], msg[48];
    snprintf(value, sizeof(value), "%d", PortUpscalerMode());
    WriteRegistryString("DbgUpscaler", value);
    snprintf(msg, sizeof(msg), "Upscaler: %s", PortUpscalerName(PortUpscalerMode()));
    SetDebugStatus(msg, false);
    ActionLog("UPSCALER -> %s", PortUpscalerName(PortUpscalerMode()));
}

static void SetUpscalerPreset(int preset)
{
    PortUpscalerSetPreset(preset);
    char value[8];
    snprintf(value, sizeof(value), "%d", PortUpscalerPreset());
    WriteRegistryString("DbgUpscalerMode", value);
}

static void StepUpscalerPreset(int dir)
{
    if (!PortUpscalerPresetName())
        return;  // N/A
    SetUpscalerPreset(PortUpscalerNextPreset(dir));
    char msg[48];
    snprintf(msg, sizeof(msg), "Upscaler Mode: %s", PortUpscalerPresetName());
    SetDebugStatus(msg, false);
    ActionLog("UPSCALER MODE -> %s", PortUpscalerPresetName());
}

static void AdjustItemValue(int item, int dir)
{
    if (item == IT_TF_MODE || (item >= IT_TF_BASE && item < IT_TF_BASE + kTwinFauzaCount))
    {
        s_tfSpawnMode = s_tfSpawnMode ? 0 : 1;
        SetDebugStatus(s_tfSpawnMode ? "Presets: SPAWN AS PED" : "Presets: APPLY AS PLAYER SKIN", false);
    }
    else if (item == IT_PED_ID)
    {
        const int step = (s_horizRepeatCount > 12) ? 5 : 1;
        for (int i = 0; i < step; i++)
            s_pedBrowseId = StepPedBrowseId(s_pedBrowseId, dir);
    }
    else if (item == IT_TIME)
    {
        AdjustClockHours(dir);
    }
    else if (item == IT_SPEED)
    {
        SetSpeedIndex(GetSpeedIndex() + dir);
    }
    else if (item == IT_WEATHER)
    {
        s_weatherSel += dir;
        if (s_weatherSel < -1)
            s_weatherSel = kWeatherNameCount - 1;
        if (s_weatherSel >= kWeatherNameCount)
            s_weatherSel = -1;
    }
    else if (item == IT_FPS)
    {
        SetOverlayMode((s_overlayMode + dir + CARLNX_OVERLAY_MODES) % CARLNX_OVERLAY_MODES);
        SaveDebugHudPrefs();
    }
    else if (item == IT_UPSCALER)
    {
        SetUpscaler(PortUpscalerNext(PortUpscalerMode(), dir));
    }
    else if (item == IT_UPSCALER_MODE)
    {
        StepUpscalerPreset(dir);
    }
    else if (item == IT_WALKMAN_STATION)
    {
        CarlNXWalkmanStepStation(dir);
    }
    else if (item == IT_FC_SPEED)
    {
        s_fcSpeed = (s_fcSpeed + (dir > 0 ? 1 : 2)) % 3;
    }
    else if (item == IT_FC_TIME)
    {
        if (s_fcActive && s_fcTripod && kFreecamTimes[(s_fcTime + dir + kFreecamTimeCount) % kFreecamTimeCount] == 0.0f)
            dir *= 2;  // CJ is walking about: no freeze
        SetFreecamTime(s_fcTime + dir);
        return;
    }
    else if (item == IT_FC_MODE)
    {
        if (!s_fcActive)
            DebugMenuError("Turn Freecam on first");
        else
            SetFreecamTripod(FindPlayerPed(), !s_fcTripod);
        return;
    }
    else if (item == IT_FC_POSE)
    {
        StepFreecamPose(FindPlayerPed(), dir);
        return;
    }
    AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_HIGHLIGHT, 0.0f, 1.0f);
}

static void RunOneShotCheat(CheatFunction fn, const char *okMsg, const char *logText)
{
    fn();
    DebugMenuOk(okMsg);
    ActionLog("%s", logText);
}

static int ExecuteItem(int item)
{
    CPlayerPed *pPed = FindPlayerPed();
    if (!pPed)
        return 0;

    if (CCutsceneMgr::IsCutsceneRunning() && !IsCutsceneAllowedItem(item))
    {
        DebugMenuError("Unavailable during cutscene!");
        return 0;
    }
    if (IsCJOnly(item) && (int)pPed->GetModelIndex() != MODEL_NULL)
    {
        DebugMenuError("CJ only: RESTORE CJ first");
        return 0;
    }

    const CarlNXCheatToggle *toggle = FindCheatToggle(item);
    if (toggle)
    {
        ToggleNativeCheat(*toggle);
        return 0;
    }
    if (s_fcActive && DoesItemEndFreecam(item))
        StopFreecam("another menu item", true);
    if (IsInteriorItem(item))
    {
        EnterInterior(pPed, item - IT_IN_BASE);
        return 0;
    }

    if (item >= IT_TF_BASE && item < IT_TF_BASE + kTwinFauzaCount)
    {
        const CarlNXNamedModel &skin = kTwinFauzaSkins[item - IT_TF_BASE];
        s_pedBrowseId = skin.modelId;
        if (s_tfSpawnMode)
            SpawnPedInFront(skin.modelId, skin.name);
        else
            ApplyPlayerSkin(skin.modelId, skin.name);
        return 0;
    }
    if (item >= IT_STORY_BASE && item < IT_STORY_BASE + kStoryCharacterCount)
    {
        ApplyStoryCharacter(item - IT_STORY_BASE);
        return 0;
    }
    if (IsMissionItem(item))
    {
        SelectMission(item - IT_MI_BASE);
        return 0;
    }
    if (item >= IT_SPAWN_BASE && item < IT_SPAWN_BASE + kVehicleSpawnCount)
    {
        SpawnVehicleEntry(kVehicleSpawns[item - IT_SPAWN_BASE]);
        return 0;
    }
    if (item >= IT_TP_BASE && item < IT_TP_BASE + kTeleportPresetCount)
    {
        const CarlNXPresetLocation &preset = kTeleportPresets[item - IT_TP_BASE];
        ExecuteSafeTeleport(preset.label, preset.x, preset.y, preset.z, true, preset.headingDeg);
        return 0;
    }
    if (item >= IT_WX_BASE && item < IT_WX_BASE + kWeatherPresetCount)
    {
        const CarlNXWeatherPreset &wx = kWeatherPresets[item - IT_WX_BASE];
        wx.fn();
        s_weatherSel = (CWeather::ForcedWeatherType >= 0 && CWeather::ForcedWeatherType < kWeatherNameCount) ? CWeather::ForcedWeatherType : -1;
        char msg[48];
        snprintf(msg, sizeof(msg), "Weather: %s", wx.label);
        DebugMenuOk(msg);
        ActionLog("WEATHER -> %s", wx.label);
        return 0;
    }

    char nameBuf[16];
    switch (item)
    {
    // PLAYER
    case IT_HEAL_MONEY:
        RunOneShotCheat(CCheat::MoneyArmourHealthCheat, "Health + Armor + $250k!", "HEALTH+ARMOR+$250K");
        break;
    case IT_HEAL:
        pPed->m_nHealth = (float)CWorld::Players[0].MaxHealth;
        DebugMenuOk("Health restored!");
        ActionLog("HEAL -> FULL");
        break;
    case IT_SUICIDE:
        if (s_godMode)
            SetGodMode(false);
        RunOneShotCheat(CCheat::SuicideCheat, "Goodbye cruel world...", "SUICIDE");
        break;
    case IT_GOD_MODE:
        SetGodMode(!s_godMode);
        DebugMenuOk(s_godMode ? "God Mode: ON" : "God Mode: OFF");
        ActionLog("GOD MODE -> %s", s_godMode ? "ON" : "OFF");
        break;
    case IT_MAX_STAMINA:
        RunOneShotCheat(CCheat::StaminaCheat, "Max Stamina!", "MAX STAMINA");
        break;
    case IT_MAX_MUSCLE:
        RunOneShotCheat(CCheat::MuscleCheat, "Max Muscle!", "MAX MUSCLE");
        break;
    case IT_FAT:
        RunOneShotCheat(CCheat::FatCheat, "Max Fat!", "MAX FAT");
        break;
    case IT_SKINNY:
        RunOneShotCheat(CCheat::SkinnyCheat, "Skinny!", "SKINNY");
        break;

    // CHARACTER
    case IT_RESTORE_CJ:
        RestorePlayerCJ(NULL);
        break;
    case IT_TF_MODE:
        AdjustItemValue(IT_TF_MODE, 1);
        break;
    case IT_PED_ID:
        AdjustItemValue(IT_PED_ID, 1);
        break;
    case IT_PED_APPLY:
        ApplyPlayerSkin(s_pedBrowseId, GetPedDisplayName(s_pedBrowseId, nameBuf, (int)sizeof(nameBuf)));
        break;
    case IT_PED_SPAWN:
        SpawnPedInFront(s_pedBrowseId, GetPedDisplayName(s_pedBrowseId, nameBuf, (int)sizeof(nameBuf)));
        break;
    case IT_PED_CLEAR:
    {
        const int removed = RemoveSpawnedPeds();
        char msg[48];
        snprintf(msg, sizeof(msg), "Removed %d spawned ped(s)", removed);
        DebugMenuOk(msg);
        ActionLog("SPAWN -> CLEARED %d", removed);
        break;
    }

    // WANTED
    case IT_CLEAR_WANTED:
        pPed->CheatWantedLevel(WANTED_CLEAN);
        DebugMenuOk("Wanted level cleared!");
        ActionLog("WANTED -> CLEAR");
        break;
    case IT_WANTED_UP:
        RunOneShotCheat(CCheat::WantedLevelUpCheat, "+2 Wanted Stars!", "WANTED -> +2");
        break;
    case IT_WANTED_MAX:
        if (s_neverWanted)
        {
            DebugMenuError("Turn off Never Wanted first");
            break;
        }
        RunOneShotCheat(CCheat::WantedCheat, "6-Star Wanted!", "WANTED -> 6 STARS");
        break;
    case IT_NEVER_WANTED:
        s_neverWanted = !s_neverWanted;
        CCheat::SetCheatActive(CCheat::NOTWANTED_CHEAT, s_neverWanted);
        if (s_neverWanted)
            pPed->CheatWantedLevel(WANTED_CLEAN);
        SyncActiveCheatMask();
        DebugMenuOk(s_neverWanted ? "Never Wanted: ON" : "Never Wanted: OFF");
        ActionLog("NEVER WANTED -> %s", s_neverWanted ? "ON" : "OFF");
        break;

    // WEAPONS
    case IT_WEAP1:
        RunOneShotCheat(CCheat::WeaponCheat1, "Weapon Set 1 equipped!", "WEAPONS -> SET 1");
        break;
    case IT_WEAP2:
        RunOneShotCheat(CCheat::WeaponCheat2, "Weapon Set 2 equipped!", "WEAPONS -> SET 2");
        break;
    case IT_WEAP3:
        RunOneShotCheat(CCheat::WeaponCheat3, "Weapon Set 3 equipped!", "WEAPONS -> SET 3");
        break;
    case IT_INF_AMMO:
        s_infAmmo = !s_infAmmo;
        CCheat::SetCheatActive(CCheat::AMMO_CHEAT, s_infAmmo);
        SyncActiveCheatMask();
        DebugMenuOk(s_infAmmo ? "Infinite Ammo: ON" : "Infinite Ammo: OFF");
        ActionLog("INFINITE AMMO -> %s", s_infAmmo ? "ON" : "OFF");
        break;
    case IT_HITMAN:
        RunOneShotCheat(CCheat::WeaponSkillsCheat, "Hitman level: all weapons!", "HITMAN -> ALL WEAPONS");
        break;
    case IT_CHEAT_KEYBOARD:
        RequestCheatKeyboard();
        break;
    case IT_PARACHUTE:
        RunOneShotCheat(CCheat::ParachuteCheat, "Parachute given!", "WEAPON -> PARACHUTE");
        break;
    case IT_JETPACK:
        if (FindPlayerVehicle())
        {
            DebugMenuError("Exit vehicle first");
            break;
        }
        RunOneShotCheat(CCheat::JetpackCheat, "Jetpack!", "JETPACK");
        break;

    // VEHICLES
    case IT_REPAIR:
        if (!FindPlayerVehicle())
        {
            DebugMenuError("Not in a vehicle!");
        }
        else
        {
            float savedHealth = pPed->m_nHealth;
            CCheat::HealthCheat();
            if (!s_godMode)
                pPed->m_nHealth = savedHealth;
            DebugMenuOk("Current vehicle repaired!");
            ActionLog("VEHICLE -> REPAIRED");
        }
        break;
    case IT_FLIP:
    {
        CVehicle *pVehicle = FindPlayerVehicle();
        if (!pVehicle)
        {
            DebugMenuError("Not in a vehicle!");
            break;
        }
        const float heading = pVehicle->GetHeading();
        CVector pos = pVehicle->GetPosition();
        pVehicle->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        pVehicle->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
        pVehicle->SetHeading(heading);
        pVehicle->SetPosition(pos.x, pos.y, pos.z + 1.0f);
        pVehicle->UpdateRwMatrix();
        DebugMenuOk("Vehicle flipped upright!");
        ActionLog("VEHICLE -> FLIPPED");
        break;
    }
    case IT_DOORS:
    {
        CVehicle *pVehicle = FindPlayerVehicle();
        if (!pVehicle)
        {
            DebugMenuError("Not in a vehicle!");
            break;
        }
        const bool lock = pVehicle->m_eDoorLockState != CARLOCK_LOCKED;
        pVehicle->SetCarDoorLocks(lock ? CARLOCK_LOCKED : CARLOCK_UNLOCKED);
        DebugMenuOk(lock ? "Doors: LOCKED" : "Doors: UNLOCKED");
        ActionLog("DOORS -> %s", lock ? "LOCKED" : "UNLOCKED");
        break;
    }
    case IT_BLOWUP:
        RunOneShotCheat(CCheat::BlowUpCarsCheat, "Boom!", "BLOW UP ALL CARS");
        break;
    case IT_VEH_SKILLS:
        RunOneShotCheat(CCheat::VehicleSkillsCheat, "Max driving skills!", "MAX DRIVING SKILLS");
        break;

    // WORLD
    case IT_TIME:
        AdjustClockHours(1);
        break;
    case IT_SPEED:
        SetSpeedIndex(GetSpeedIndex() + 1);
        break;
    case IT_WEATHER:
        if (s_weatherSel < 0)
        {
            CWeather::ReleaseWeather();
            DebugMenuOk("Weather: CYCLE (released)");
            ActionLog("WEATHER -> CYCLE");
        }
        else
        {
            CWeather::ForceWeatherNow((Int16)s_weatherSel);
            char msg[48];
            snprintf(msg, sizeof(msg), "Weather: %s", kWeatherNames[s_weatherSel]);
            DebugMenuOk(msg);
            ActionLog("WEATHER -> %s", kWeatherNames[s_weatherSel]);
        }
        break;

    // TELEPORT
    case IT_WAYPOINT:
    {
        float wx = 0.0f, wy = 0.0f;
        if (GetActiveMapWaypoint(&wx, &wy))
            ExecuteSafeTeleport("Map Waypoint", wx, wy, 0.0f, false, -1.0f);
        else
            DebugMenuError("No Map Waypoint set!");
        break;
    }
    case IT_SKIP_CUTSCENE:
        return TrySkipActiveCutscene();
    case IT_CANCEL_MISSION:
        TryCancelCurrentMission();
        break;

    // SETTINGS
    case IT_BENCHMARK:
        StartBenchmark(pPed);
        break;
    case IT_UPSCALER:
        SetUpscaler(PortUpscalerNext(PortUpscalerMode(), 1));
        break;
    case IT_UPSCALER_MODE:
        StepUpscalerPreset(1);
        break;
    case IT_ACTION_LOG:
        s_showActionLog = !s_showActionLog;
        DebugMenuOk(s_showActionLog ? "Action Log: ON" : "Action Log: OFF");
        break;
    case IT_FPS:
        SetOverlayMode((s_overlayMode + 1) % CARLNX_OVERLAY_MODES);
        SaveDebugHudPrefs();
        DebugMenuOk(s_overlayMode == CARLNX_OVERLAY_OFF ? "FPS Bar: OFF" :
                    s_overlayMode == CARLNX_OVERLAY_FPS ? "FPS Bar: FPS" : "FPS Bar: DETAILS");
        break;
    case IT_WATERMARK:
        s_showWatermark = !s_showWatermark;
        SaveDebugHudPrefs();
        DebugMenuOk(s_showWatermark ? "Beta Watermark: ON" : "Beta Watermark: OFF");
        break;
    case IT_RATE_TRACE:
        DebugMenuOk("Rate trace is automatic (menu / FPS on)");
        break;
    case IT_SAVE:
        SaveAllDebugPrefs();
        DebugMenuOk("Settings saved to settings.ini");
        ActionLog("SETTINGS -> SAVED");
        break;
    case IT_DEFAULTS:
        SetOverlayMode(CARLNX_OVERLAY_FPS);
        s_showWatermark = true;
        s_showActionLog = true;
        s_category      = CAT_PLAYER;
        s_fcTime        = kFreecamTimeCount - 1;
        s_fcHideHud     = true;
        s_fcSpeed       = 1;
        if (s_fcActive && s_fcTripod)
            s_fcTime = 0;  // CJ is walking about: no freeze. The tick sets the speed
        SetRealClock(false);
        CarlNXWalkmanSetEnabled(false);
        SetUpscaler(0);
        SetUpscalerPreset(0);
        SaveAllDebugPrefs();
        DebugMenuOk("Settings restored to defaults");
        ActionLog("SETTINGS -> DEFAULTS");
        break;
    case IT_CLEAR_CHEATS:
        DisableAllMenuCheats();
        DebugMenuOk("All cheats disabled");
        ActionLog("CHEATS -> ALL OFF");
        break;

    // AUDIO
    case IT_WALKMAN:
        CarlNXWalkmanSetEnabled(!CarlNXWalkmanIsEnabled());
        DebugMenuOk(CarlNXWalkmanIsEnabled() ? "Walkman Mode: ON" : "Walkman Mode: OFF");
        ActionLog("WALKMAN -> %s", CarlNXWalkmanIsEnabled() ? "ON" : "OFF");
        break;
    case IT_WALKMAN_STATION:
        CarlNXWalkmanStepStation(1);
        break;
    case IT_NEXT_USER_TRACK:
    {
        const char *error = CarlNXWalkmanSkipUserTrack();
        if (error)
            DebugMenuError(error);
        else
        {
            DebugMenuOk("Next User Track");
            ActionLog("USER TRACK -> NEXT");
        }
        break;
    }
    case IT_USER_TRACKS:
        if (userTracksStuff.HasTracks())
            DebugMenuOk("Rescan: Options > Audio Setup");
        else
            DebugMenuError("Add files to user/User Tracks, then rescan in Audio Setup");
        break;

    // WORLD: Real-Time Clock
    case IT_REAL_CLOCK:
        SetRealClock(!s_realClock);
        DebugMenuOk(s_realClock ? "Real-Time Clock: ON" : "Real-Time Clock: OFF");
        ActionLog("REAL-TIME CLOCK -> %s", s_realClock ? "ON" : "OFF");
        break;

    // INTERIORS
    case IT_RETURN_OUTSIDE:
        ReturnToExterior(pPed);
        break;

    // FREECAM
    case IT_FC_TOGGLE:
        if (s_fcActive)
        {
            StopFreecam("menu", true);
            DebugMenuOk("Freecam: OFF");
        }
        else
            StartFreecam(pPed);
        break;
    case IT_FC_HIDE_HUD:
        SetFreecamOption(&s_fcHideHud, "Hide HUD");
        break;
    case IT_FC_TIME:
    case IT_FC_MODE:
    case IT_FC_POSE:
    case IT_FC_SPEED:
        AdjustItemValue(item, 1);
        break;
    case IT_FC_TRACK:
        if (!s_fcActive || !s_fcTripod)
            DebugMenuError("Track CJ: switch to Control CJ first");
        else
            SetFreecamOption(&s_fcTrack, "Track CJ");
        break;
    case IT_FC_CLEAN:
        if (!s_fcActive)
            DebugMenuError("Turn Freecam on first");
        else
            SetFreecamOption(&s_fcClean, "Clean HUD");
        break;
    case IT_FC_LENS:
        if (!s_fcActive)
            DebugMenuError("Turn Freecam on first");
        else
            ResetFreecamLens();
        break;
    case IT_FC_POSE_HOLD:
        ToggleFreecamPoseHold(pPed);
        break;
    case IT_FC_MOVE_PLAYER:
        MovePlayerToFreecam(pPed);
        break;

    // CREDITS
    case IT_CREDIT:
        DebugMenuOk("Thank you for playing CarlNX!");
        break;
    default:
        break;
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------------------------------
// Telemetry
// ---------------------------------------------------------------------------------------------------------------------

static void FormatTelemetryLine1()
{
    char cpu[16], gpu[16], temp[16], bat[16], fps[32];
    if (s_telemCpuMHz > 0) snprintf(cpu, sizeof(cpu), "%d", s_telemCpuMHz); else strcpy(cpu, "--");
    if (s_telemGpuMHz > 0) snprintf(gpu, sizeof(gpu), "%d", s_telemGpuMHz); else strcpy(gpu, "--");
    if (s_telemTempC >= 0) snprintf(temp, sizeof(temp), "%dC", s_telemTempC); else strcpy(temp, "--");
    if (s_telemBatteryPct >= 0) snprintf(bat, sizeof(bat), "%d%%", s_telemBatteryPct); else strcpy(bat, "--");
    if (s_telemCachedFps > 0)
        snprintf(fps, sizeof(fps), "FPS %u (%.1f MS)", s_telemCachedFps, 1000.0 / (double)s_telemCachedFps);
    else
        strcpy(fps, "FPS --");
    snprintf(s_telemLine1, sizeof(s_telemLine1), "%s   CPU %s   GPU %s   TEMP %s   BAT %s   %s",
             fps, cpu, gpu, temp, bat, s_telemCachedDocked ? "DOCKED" : "HANDHELD");
}

static void QueryTelemetry()
{
    PortSwitchQuerySysInfo(NULL, &s_telemCachedDocked, &s_telemFreeMB, &s_telemUsedMB, &s_telemTotalMB);
    s_telemHasMemSample = true;
    // the battery is only of use in the menu's header
    PortSwitchQueryHwInfo(&s_telemCpuMHz, &s_telemGpuMHz, &s_telemTempC,
                          g_carlNXDebugMenuOpen ? &s_telemBatteryPct : NULL);
}

// Shared throttled telemetry poller. NEVER runs when both the Debug Menu and the FPS bar are off, and asks the console
// for its memory, clocks and temperature only for those that show them: the menu and the bar's DETAILS
static void PollCarlNXTelemetryImpl(bool countFrame)
{
    if (!g_carlNXDebugMenuOpen && s_overlayMode == CARLNX_OVERLAY_OFF)
        return;
    const bool showsHardware = g_carlNXDebugMenuOpen || s_overlayMode == CARLNX_OVERLAY_DETAILS;
    if (!showsHardware)
        s_telemHasMemSample = false;  // it's getting old: the [Telemetry] line takes its own

    if (countFrame)
        s_telemFrameAccum++;

    DWORD nowMs = GetTickCount();
    if (s_telemLastPollMs == 0)
    {
        s_telemLastPollMs = nowMs;
        if (showsHardware)
        {
            QueryTelemetry();
            FormatTelemetryLine1();
        }
        return;
    }

    DWORD elapsedMs = nowMs - s_telemLastPollMs;
    if (elapsedMs < kTelemetryIntervalMs)
        return;

    s_telemCachedFps  = (s_telemFrameAccum * 1000u + elapsedMs / 2u) / elapsedMs;
    s_telemFrameAccum = 0;
    s_telemLastPollMs = nowMs;

    if (showsHardware)
    {
        QueryTelemetry();
        FormatTelemetryLine1();
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Selection
// ---------------------------------------------------------------------------------------------------------------------

static int FirstSelectable(const CarlNXDebugItem *items, int count)
{
    for (int i = 0; i < count; i++)
    {
        if (items[i].kind == IK_ITEM)
            return i;
    }
    return 0;
}

static void EnsureSelectionInit()
{
    if (s_selectionInit)
        return;
    s_selectionInit = true;
    for (int c = 0; c < CAT_COUNT; c++)
    {
        int count = 0;
        const CarlNXDebugItem *items = GetCategoryItems(c, &count);
        s_selected[c]     = FirstSelectable(items, count);
        s_scrollPos[c]    = 0.0f;
        s_scrollTarget[c] = 0;
    }
    for (int i = 0; i < kMaxSpawnedPeds; i++)
        s_spawnedPedRefs[i] = 0;
}

static void MoveSelection(int dir)
{
    int count = 0;
    const CarlNXDebugItem *items = GetCategoryItems(s_category, &count);
    int sel = s_selected[s_category];
    for (int n = 0; n < count; n++)
    {
        sel = (sel + dir + count) % count;
        if (items[sel].kind == IK_ITEM)
            break;
    }
    s_selected[s_category] = sel;
}

static void SelectableIndex(const CarlNXDebugItem *items, int count, int sel, int *outIndex, int *outTotal)
{
    int idx = 0, total = 0;
    for (int i = 0; i < count; i++)
    {
        if (items[i].kind != IK_ITEM)
            continue;
        total++;
        if (i <= sel)
            idx = total;
    }
    *outIndex = idx;
    *outTotal = total;
}

static void ChangeCategory(int delta)
{
    s_category = (s_category + delta + CAT_COUNT) % CAT_COUNT;
    AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_HIGHLIGHT, 0.0f, 1.0f);
}

// ---------------------------------------------------------------------------------------------------------------------
// Rendering
// ---------------------------------------------------------------------------------------------------------------------

// HUD space (640 x 448): the panel takes ~70% of the width, the right ~30% stays clear (Action Log at its bottom)
static const float kPanelX       = 8.0f;
static const float kPanelY       = 8.0f;
static const float kPanelW       = 440.0f;
static const float kPanelH       = 432.0f;
static const float kSidebarX     = kPanelX + 4.0f;
static const float kSidebarW     = 118.0f;
static const float kItemsX       = kSidebarX + kSidebarW + 4.0f;
static const float kItemsW       = kPanelX + kPanelW - 4.0f - kItemsX;
static const float kListTop      = kPanelY + 58.0f;
static const float kRowH         = 13.0f;
static const int   kVisibleRows  = 25;
static const float kListBottom   = kListTop + kRowH * kVisibleRows;
static const float kLogX         = 456.0f;
static const float kLogW         = 176.0f;

static const CRGBA kColTeal(0, 168, 150, 235);
static const CRGBA kColTealDim(0, 110, 100, 170);
static const CRGBA kColGold(255, 200, 60, 255);
static const CRGBA kColOn(95, 235, 115, 255);
static const CRGBA kColOff(235, 235, 235, 235);
static const CRGBA kColDim(130, 135, 145, 200);
static const CRGBA kColGo(200, 225, 255, 255);
static const CRGBA kColWarn(255, 150, 90, 255);

static void DbgRect(float x0, float y0, float x1, float y1, const CRGBA &col)
{
    CSprite2d::DrawRect(CRect(STRETCH_HUD_X(x0), SCALE_HUD_Y(y0), STRETCH_HUD_X(x1), SCALE_HUD_Y(y1)), col);
}

static void DbgText(float x, float y, const char *text, const CRGBA &col, float sx, float sy, bool right, bool spaceAge)
{
    CFont::SetFontStyle(spaceAge ? FO_FONT_STYLE_SPACEAGE : FO_FONT_STYLE_STANDARD);
    CFont::SetScale(sx * HUD_SIZE_MULT_X, sy * HUD_MULT_Y);
    CFont::SetOrientation(right ? FO_RIGHT : FO_LEFT);
    CFont::SetColor(col);
    CFont::PrintString(STRETCH_HUD_X(x), SCALE_HUD_Y(y), (char *)text);
}

struct CarlNXDebugContext
{
    bool inCutscene;
    bool onMission;
    bool hasWaypoint;
    bool inVehicle;
    bool isCJ;
    bool indoors;
    int  playerModel;
};

static const char *OnOff(bool on, CRGBA *outCol)
{
    *outCol = on ? kColOn : kColOff;
    return on ? "ON" : "OFF";
}

static void GetItemDisplay(int item, const char *tableLabel, bool sel, const CarlNXDebugContext &ctx,
                           const char **outLabel, const char **outRight, CRGBA *outCol, bool *outDim)
{
    static char labelBuf[48];
    static char rightBuf[48];
    const char *label = tableLabel ? tableLabel : "";
    const char *right = sel ? "GO" : NULL;
    CRGBA col = kColGo;
    bool dim = false;

    const CarlNXCheatToggle *toggle = FindCheatToggle(item);
    if (toggle)
    {
        right = OnOff(CCheat::IsCheatActive(toggle->cheat) != 0, &col);
    }
    else if (item >= IT_TF_BASE && item < IT_TF_BASE + kTwinFauzaCount)
    {
        const CarlNXNamedModel &skin = kTwinFauzaSkins[item - IT_TF_BASE];
        snprintf(labelBuf, sizeof(labelBuf), "%s (%d)", skin.name, (int)skin.modelId);
        label = labelBuf;
        if (sel)
        {
            right = s_tfSpawnMode ? "~<~ SPAWN ~>~" : "~<~ SKIN ~>~";
            col   = s_tfSpawnMode ? kColGold : kColOn;
        }
        else if (ctx.playerModel == skin.modelId)
        {
            right = "WORN";
            col   = kColOn;
        }
        else
        {
            right = NULL;
        }
    }
    else if (item >= IT_STORY_BASE && item < IT_STORY_BASE + kStoryCharacterCount)
    {
        const int index = item - IT_STORY_BASE;
        label = kStoryCharacters[index].label;
        if (IsWearingStoryCharacter(ctx.playerModel, index))
        {
            right = "WORN";
            col   = kColOn;
        }
        else if (!IsStoryCharacterAvailable(index))
        {
            right = "NOT FOUND";
            col   = kColDim;
            dim   = true;
        }
        else if (AreStorySlotsTaken() && FindStoryPedId(kStoryCharacters[index].model) < 0)
        {
            right = "OFF (MOD)";
            col   = kColDim;
            dim   = true;
        }
        else
        {
            right = sel ? "WEAR" : NULL;
        }
    }
    else if (IsMissionItem(item))
    {
        const int mission = item - IT_MI_BASE;
        if (DoesMissionNeedCar(mission))
        {
            right = "NEEDS CAR";
            col   = kColDim;
            dim   = true;
        }
        else if (ctx.onMission)
        {
            right = sel ? "ON MISSION" : NULL;
            col   = kColDim;
            dim   = true;
        }
        else if (IsMissionArmed(mission))
        {
            right = "A: START";
            col   = kColWarn;
        }
        else
        {
            right = sel ? "START" : NULL;
        }
    }
    else if (IsInteriorItem(item))
    {
        if (ctx.onMission)
        {
            right = sel ? "ON MISSION" : NULL;
            col   = kColDim;
            dim   = true;
        }
        else if (ctx.inVehicle)
        {
            right = sel ? "IN VEHICLE" : NULL;
            col   = kColDim;
            dim   = true;
        }
        else
            right = sel ? "ENTER" : NULL;
    }
    else if (item >= IT_SPAWN_BASE && item < IT_SPAWN_BASE + kVehicleSpawnCount)
    {
        label = kVehicleSpawns[item - IT_SPAWN_BASE].name;
        right = sel ? "SPAWN" : NULL;
    }
    else if (item >= IT_TP_BASE && item < IT_TP_BASE + kTeleportPresetCount)
    {
        label = kTeleportPresets[item - IT_TP_BASE].label;
        right = sel ? "GO" : NULL;
    }
    else if (item >= IT_WX_BASE && item < IT_WX_BASE + kWeatherPresetCount)
    {
        label = kWeatherPresets[item - IT_WX_BASE].label;
        right = sel ? "SET" : NULL;
    }
    else
    {
        switch (item)
        {
        case IT_GOD_MODE:     right = OnOff(s_godMode, &col); break;
        case IT_NEVER_WANTED: right = OnOff(s_neverWanted, &col); break;
        case IT_INF_AMMO:     right = OnOff(s_infAmmo, &col); break;
        case IT_ACTION_LOG:   right = OnOff(s_showActionLog, &col); break;
        case IT_FPS:
            snprintf(rightBuf, sizeof(rightBuf), "~<~ %s ~>~", OverlayModeName());
            right = rightBuf;
            col   = s_overlayMode != CARLNX_OVERLAY_OFF ? kColOn : kColOff;
            break;
        case IT_WATERMARK:    right = OnOff(s_showWatermark, &col); break;
        case IT_RATE_TRACE:
            right = portRateTrace ? "AUTO ON" : "AUTO OFF";
            col   = kColDim;
            break;
        case IT_RESTORE_CJ:
            if (ctx.isCJ)
            {
                right = "CJ";
                col   = kColOn;
            }
            else
            {
                right = sel ? "RESTORE" : "SKINNED";
                col   = kColGold;
            }
            break;
        case IT_TF_MODE:
            right = s_tfSpawnMode ? "~<~ SPAWN AS PED ~>~" : "~<~ APPLY AS SKIN ~>~";
            col   = s_tfSpawnMode ? kColGold : kColOn;
            break;
        case IT_PED_ID:
        {
            char nameBuf[16];
            const char *name = GetPedDisplayName(s_pedBrowseId, nameBuf, (int)sizeof(nameBuf));
            if (name == nameBuf)
                snprintf(rightBuf, sizeof(rightBuf), "~<~ %d ~>~", s_pedBrowseId);
            else
                snprintf(rightBuf, sizeof(rightBuf), "~<~ %d %s ~>~", s_pedBrowseId, name);
            right = rightBuf;
            col   = kColGold;
            break;
        }
        case IT_PED_APPLY:
        case IT_PED_SPAWN:
            snprintf(rightBuf, sizeof(rightBuf), "%d", s_pedBrowseId);
            right = sel ? "GO" : rightBuf;
            break;
        case IT_DOORS:
            if (ctx.inVehicle)
            {
                CVehicle *pVehicle = FindPlayerVehicle();
                const bool locked = pVehicle && pVehicle->m_eDoorLockState == CARLOCK_LOCKED;
                right = locked ? "LOCKED" : "UNLOCKED";
                col   = locked ? kColGold : kColOff;
            }
            else
            {
                right = "ON FOOT";
                col   = kColDim;
                dim   = true;
            }
            break;
        case IT_REPAIR:
        case IT_FLIP:
            if (!ctx.inVehicle)
            {
                right = "ON FOOT";
                col   = kColDim;
                dim   = true;
            }
            break;
        case IT_TIME:
            snprintf(rightBuf, sizeof(rightBuf), "~<~ %02d:%02d ~>~", (int)CClock::ms_nGameClockHours,
                     (int)CClock::ms_nGameClockMinutes);
            right = rightBuf;
            col   = kColGold;
            break;
        case IT_SPEED:
        {
            static const char *const kNames[3] = { "~<~ SLOW-MO ~>~", "~<~ NORMAL ~>~", "~<~ FAST-MO ~>~" };
            right = kNames[GetSpeedIndex()];
            col   = kColGold;
            break;
        }
        case IT_WEATHER:
            if (s_weatherSel < 0)
                snprintf(rightBuf, sizeof(rightBuf), "~<~ CYCLE [RELEASE] ~>~");
            else
                snprintf(rightBuf, sizeof(rightBuf), "~<~ %s ~>~", kWeatherNames[s_weatherSel]);
            right = rightBuf;
            col   = kColGold;
            break;
        case IT_UPSCALER:
            snprintf(rightBuf, sizeof(rightBuf), "~<~ %s ~>~", PortUpscalerName(PortUpscalerMode()));
            right = rightBuf;
            col   = PortUpscalerMode() ? kColOn : kColGold;
            break;
        case IT_UPSCALER_MODE:
            if (PortUpscalerPresetName())
            {
                snprintf(rightBuf, sizeof(rightBuf), "~<~ %s ~>~", PortUpscalerPresetName());
                right = rightBuf;
                col   = kColGold;
            }
            else
            {
                right = "N/A";
                col   = kColDim;
                dim   = true;
            }
            break;
        case IT_WAYPOINT:
            right = ctx.hasWaypoint ? (sel ? "GO" : "READY") : "NONE";
            col   = ctx.hasWaypoint ? kColGold : kColDim;
            break;
        case IT_SKIP_CUTSCENE:
            right = ctx.inCutscene ? (sel ? "SKIP" : "ACTIVE") : "NONE";
            col   = ctx.inCutscene ? kColGold : kColDim;
            dim   = !ctx.inCutscene;
            break;
        case IT_CANCEL_MISSION:
            right = ctx.onMission ? (sel ? "CANCEL" : "ACTIVE") : "FREE ROAM";
            col   = ctx.onMission ? kColWarn : kColDim;
            dim   = !ctx.onMission;
            break;
        case IT_WALKMAN:
            right = OnOff(CarlNXWalkmanIsEnabled(), &col);
            break;
        case IT_WALKMAN_STATION:
        {
            const GxtChar *name = AudioEngine.GetRadioStationName(CarlNXWalkmanGetStation());
            snprintf(rightBuf, sizeof(rightBuf), "~<~ %s ~>~", name ? (const char *)name : "?");
            right = rightBuf;
            col   = kColGold;
            break;
        }
        case IT_WALKMAN_STATUS:
            right = CarlNXWalkmanStateText();
            col   = CarlNXWalkmanIsActive() ? kColOn : kColDim;
            break;
        case IT_NEXT_USER_TRACK:
            if (!AudioEngine.IsRadioOn() || AudioEngine.GetCurrentRadioStationID() != RS_MP3)
            {
                right = "NOT ON USER TRACKS";
                col   = kColDim;
                dim   = true;
            }
            else
                right = sel ? "SKIP" : "READY";
            break;
        case IT_USER_TRACKS:
            snprintf(rightBuf, sizeof(rightBuf), "%d", (int)userTracksStuff.GetNumTracks());
            right = rightBuf;
            col   = userTracksStuff.HasTracks() ? kColOn : kColDim;
            break;
        case IT_REAL_CLOCK:
            right = OnOff(s_realClock, &col);
            if (s_realClock && s_realClockPaused)
            {
                right = "ON (PAUSED)";
                col   = kColGold;
            }
            break;
        case IT_RETURN_OUTSIDE:
            if (!ctx.indoors)
            {
                right = "OUTSIDE";
                col   = kColDim;
                dim   = true;
            }
            else
                right = sel ? "GO" : "READY";
            break;
        case IT_FC_TOGGLE:    right = OnOff(s_fcActive, &col); break;
        case IT_FC_HIDE_HUD:  right = OnOff(s_fcHideHud, &col); break;
        case IT_FC_CLEAN:     right = OnOff(s_fcClean, &col); break;
        case IT_FC_TRACK:     right = OnOff(s_fcTrack, &col); break;
        case IT_FC_MODE:
            right = !s_fcActive ? "FREECAM OFF" : (s_fcTripod ? "~<~ CONTROL CJ ~>~" : "~<~ CAMERA ~>~");
            col   = s_fcActive ? kColGold : kColDim;
            dim   = !s_fcActive;
            break;
        case IT_FC_TIME:
        {
            static const char *const kNames[kFreecamTimeCount] = { "~<~ NORMAL ~>~", "~<~ 0.5X ~>~", "~<~ 0.25X ~>~",
                                                                   "~<~ FREEZE ~>~" };
            right = kNames[s_fcTime];
            col   = kColGold;
            break;
        }
        case IT_FC_POSE:
        {
            static char s_poseValue[40];
            snprintf(s_poseValue, sizeof(s_poseValue), "~<~ %s ~>~", CarlNXPoseGetName(CarlNXPoseGetSelected()));
            right = s_poseValue;
            col   = kColGold;
            break;
        }
        case IT_FC_POSE_HOLD:
            if (CarlNXPoseGetSelected() == CARLNX_POSE_NONE)
            {
                right = "NO POSE";
                col   = kColDim;
                dim   = true;
            }
            else
                right = CarlNXPoseIsHeld() ? "HOLD" : "LOOP";
            break;
        case IT_FC_SPEED:
        {
            static const char *const kNames[3] = { "~<~ SLOW ~>~", "~<~ NORMAL ~>~", "~<~ FAST ~>~" };
            right = kNames[s_fcSpeed];
            col   = kColGold;
            break;
        }
        case IT_FC_MOVE_PLAYER:
            if (!s_fcActive)
            {
                right = "FREECAM OFF";
                col   = kColDim;
                dim   = true;
            }
            break;
        case IT_CREDIT:
            right = NULL;
            break;
        default:
            break;
        }
    }

    if (IsCJOnly(item) && !ctx.isCJ)
    {
        right = "CJ ONLY";
        col   = kColDim;
        dim   = true;
    }
    if (ctx.inCutscene && !IsCutsceneAllowedItem(item))
    {
        right = "N/A";
        col   = kColDim;
        dim   = true;
    }

    *outLabel = label;
    *outRight = right;
    *outCol   = col;
    *outDim   = dim;
}

static void DrawActionLog(DWORD nowMs)
{
    if (!s_showActionLog || s_actionLogCount == 0)
        return;

    int visible = 0;
    for (int i = 0; i < s_actionLogCount; i++)
    {
        if ((DWORD)(nowMs - s_actionLogMs[i]) < kActionLogLifeMs)
            visible++;
    }
    if (visible == 0)
        return;

    const float lineH  = 11.0f;
    const float bottom = kPanelY + kPanelH;
    const float top    = bottom - 16.0f - lineH * visible;
    DbgRect(kLogX, top, kLogX + kLogW, bottom, CRGBA(10, 14, 20, 170));
    DbgRect(kLogX, top, kLogX + 2.0f, bottom, kColTeal);
    DbgText(kLogX + 6.0f, top + 2.0f, "ACTION LOG", kColGold, 0.22f, 0.44f, false, true);

    float y = top + 14.0f;
    for (int i = 0; i < s_actionLogCount; i++)
    {
        const DWORD age = nowMs - s_actionLogMs[i];
        if (age >= kActionLogLifeMs)
            continue;
        // fade over the last 1.5 s
        int alpha = 245;
        if (age > kActionLogLifeMs - 1500)
            alpha = (int)(245 * (kActionLogLifeMs - age) / 1500);
        DbgText(kLogX + 6.0f, y, s_actionLog[i], CRGBA(215, 235, 230, (UInt8)alpha), 0.24f, 0.46f, false, false);
        y += lineH;
    }
}

static void DrawCarlNXDebugMenuImpl()
{
    if (!g_carlNXDebugMenuOpen)
        return;

    EnsureSelectionInit();
    PollCarlNXTelemetryImpl(false);

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

    static DWORD s_lastDrawMs = 0;
    const DWORD nowMs = GetTickCount();
    float dt = s_lastDrawMs ? (float)(nowMs - s_lastDrawMs) / 1000.0f : 0.0f;
    if (dt > 0.1f)
        dt = 0.1f;
    s_lastDrawMs = nowMs;

    const bool hasStatus = (s_statusMsg[0] != '\0' && (Int32)(s_statusUntilMs - nowMs) > 0);

    CPlayerPed *pPed = FindPlayerPed();
    CarlNXDebugContext ctx;
    ctx.inCutscene  = CCutsceneMgr::IsCutsceneRunning();
    ctx.onMission   = CTheScripts::IsPlayerOnAMission() != 0;
    ctx.hasWaypoint = GetActiveMapWaypoint(NULL, NULL);
    ctx.inVehicle   = FindPlayerVehicle() != NULL;
    ctx.indoors     = CGame::currArea != AREA_MAIN_MAP;
    ctx.playerModel = pPed ? (int)pPed->GetModelIndex() : -1;
    ctx.isCJ        = ctx.playerModel == MODEL_NULL;

    int count = 0;
    const CarlNXDebugItem *items = GetCategoryItems(s_category, &count);
    int &sel = s_selected[s_category];
    if (sel < 0 || sel >= count || items[sel].kind != IK_ITEM)
        sel = FirstSelectable(items, count);

    float &scroll = s_scrollPos[s_category];
    if (!s_touchDragging)
    {
        // keep the selection inside the window (one row of context above it shows its subheader)
        int &target = s_scrollTarget[s_category];
        if (sel - 1 < target)
            target = sel - 1;
        if (sel + 1 >= target + kVisibleRows)
            target = sel + 2 - kVisibleRows;
        if (target > count - kVisibleRows)
            target = count - kVisibleRows;
        if (target < 0)
            target = 0;
        float ease = dt * 14.0f;
        if (ease > 1.0f)
            ease = 1.0f;
        scroll += ((float)target - scroll) * ease;
        if (CMaths::Abs(scroll - (float)target) < 0.01f)
            scroll = (float)target;
    }

    // ---- panel background ----
    DbgRect(kPanelX - 1.0f, kPanelY - 1.0f, kPanelX + kPanelW + 1.0f, kPanelY + kPanelH + 1.0f, CRGBA(40, 70, 70, 170));
    DbgRect(kPanelX, kPanelY, kPanelX + kPanelW, kPanelY + kPanelH, CRGBA(8, 12, 16, 205));
    DbgRect(kPanelX, kPanelY, kPanelX + kPanelW, kPanelY + 20.0f, CRGBA(16, 26, 30, 235));
    DbgRect(kPanelX, kPanelY, kPanelX + kPanelW, kPanelY + 2.0f, kColTeal);
    DbgRect(kPanelX + 4.0f, kPanelY + 22.0f, kPanelX + kPanelW - 4.0f, kPanelY + 47.0f, CRGBA(14, 20, 26, 230));

    // sidebar / item pane backgrounds
    DbgRect(kSidebarX, kListTop - 4.0f, kSidebarX + kSidebarW, kListBottom + 16.0f, CRGBA(16, 22, 28, 215));
    DbgRect(kItemsX, kListTop - 4.0f, kItemsX + kItemsW, kListBottom + 16.0f, CRGBA(12, 17, 22, 215));

    // sidebar highlight
    const float catY = kListTop + kRowH * s_category;
    DbgRect(kSidebarX + 2.0f, catY - 1.5f, kSidebarX + kSidebarW - 2.0f, catY + kRowH - 1.0f,
            s_focusItems ? kColTealDim : kColTeal);

    // item highlight
    {
        const float hy = kListTop + kRowH * ((float)sel - scroll);
        if (hy >= kListTop - 2.0f && hy < kListBottom)
            DbgRect(kItemsX + 2.0f, hy - 1.5f, kItemsX + kItemsW - 2.0f, hy + kRowH - 1.0f,
                    s_focusItems ? kColTeal : kColTealDim);
    }

    // scrollbar
    if (count > kVisibleRows)
    {
        const float trackH = kListBottom - kListTop;
        const float thumbH = trackH * (float)kVisibleRows / (float)count;
        const float thumbY = kListTop + (trackH - thumbH) * (scroll / (float)(count - kVisibleRows));
        DbgRect(kItemsX + kItemsW - 3.0f, kListTop, kItemsX + kItemsW - 1.0f, kListBottom, CRGBA(40, 50, 60, 160));
        DbgRect(kItemsX + kItemsW - 3.0f, thumbY, kItemsX + kItemsW - 1.0f, thumbY + thumbH, kColTeal);
    }

    // footer separator
    const float footerY = kPanelY + kPanelH - 15.0f;
    DbgRect(kPanelX + 6.0f, footerY, kPanelX + kPanelW - 6.0f, footerY + 1.0f, CRGBA(60, 90, 90, 150));

    CFont::SetBackground(false, false);
    CFont::SetProportional(true);
    CFont::SetEdge(1);
    CFont::SetDropColor(CRGBA(0, 0, 0, 235));
    CFont::SetWrapx(STRETCH_HUD_X(640.0f));
    CFont::SetRightJustifyWrap(0.0f);

    // ---- header ----
    DbgText(kPanelX + 8.0f, kPanelY + 3.5f, "DEBUG MENU", CRGBA(255, 255, 255, 255), 0.36f, 0.64f, false, true);
#ifdef GTASA_NRO_VERSION_STR
    DbgText(kPanelX + 102.0f, kPanelY + 6.0f, "CARLNX v" GTASA_NRO_VERSION_STR, CRGBA(150, 200, 195, 220), 0.22f, 0.44f,
            false, true);
#endif
    DbgText(kPanelX + kPanelW - 8.0f, kPanelY + 5.5f, "~a~+~c~ / ~o~ CLOSE   ~x~ SELECT   L/R PANE",
            CRGBA(195, 210, 215, 235), 0.22f, 0.44f, true, true);

    DbgText(kPanelX + 8.0f, kPanelY + 23.5f, s_telemLine1, CRGBA(175, 225, 215, 245), 0.24f, 0.46f, false, false);
    {
        char line2[128];
        if (pPed)
        {
            const CVector &p = pPed->GetPosition();
            snprintf(line2, sizeof(line2), "POS %.1f %.1f %.1f   TIME %02d:%02d   RAM %.0f / %.0f MB   FREE %.0f MB",
                     p.x, p.y, p.z, (int)CClock::ms_nGameClockHours, (int)CClock::ms_nGameClockMinutes,
                     s_telemUsedMB, s_telemTotalMB, s_telemFreeMB);
        }
        else
        {
            snprintf(line2, sizeof(line2), "TIME %02d:%02d", (int)CClock::ms_nGameClockHours,
                     (int)CClock::ms_nGameClockMinutes);
        }
        DbgText(kPanelX + 8.0f, kPanelY + 35.0f, line2, CRGBA(175, 225, 215, 245), 0.24f, 0.46f, false, false);
    }

    // ---- sidebar ----
    for (int c = 0; c < CAT_COUNT; c++)
    {
        const bool active = (c == s_category);
        DbgText(kSidebarX + 6.0f, kListTop + kRowH * c, kCategoryNames[c],
                active ? CRGBA(255, 255, 255, 255) : CRGBA(170, 185, 190, 225), 0.25f, 0.50f, false, true);
    }
    {
        char counter[16];
        snprintf(counter, sizeof(counter), "%d/%d", s_category + 1, (int)CAT_COUNT);
        DbgText(kSidebarX + kSidebarW - 5.0f, kListBottom + 2.5f, counter, kColDim, 0.22f, 0.44f, true, true);
    }

    // ---- item pane ----
    for (int i = 0; i < count; i++)
    {
        const float y = kListTop + kRowH * ((float)i - scroll);
        if (y < kListTop - 2.0f || y > kListBottom - kRowH + 2.0f)
            continue;

        if (items[i].kind == IK_HEADER)
        {
            DbgText(kItemsX + 5.0f, y + 1.0f, items[i].label, kColGold, 0.24f, 0.46f, false, true);
            continue;
        }

        const bool isSel = (i == sel);
        const char *label = "";
        const char *right = NULL;
        CRGBA rightCol = kColGo;
        bool dim = false;
        GetItemDisplay(items[i].id, items[i].label, isSel && s_focusItems, ctx, &label, &right, &rightCol, &dim);

        CRGBA labelCol = dim ? (isSel ? CRGBA(165, 170, 178, 225) : CRGBA(120, 125, 135, 195))
                             : (isSel ? CRGBA(255, 255, 255, 255) : CRGBA(208, 215, 222, 240));
        if (isSel && s_focusItems)
        {
            DbgText(kItemsX + 5.0f, y, ">", kColGold, 0.30f, 0.55f, false, false);
            DbgText(kItemsX + 14.0f, y, label, labelCol, 0.30f, 0.55f, false, false);
        }
        else
        {
            DbgText(kItemsX + 10.0f, y, label, labelCol, 0.30f, 0.55f, false, false);
        }
        if (right)
            DbgText(kItemsX + kItemsW - 7.0f, y + 1.0f, right, rightCol, 0.23f, 0.46f, true, true);
    }
    {
        int idx = 0, total = 0;
        SelectableIndex(items, count, sel, &idx, &total);
        char counter[16];
        snprintf(counter, sizeof(counter), "%d/%d", idx, total);
        DbgText(kItemsX + kItemsW - 7.0f, kListBottom + 2.5f, counter, kColDim, 0.22f, 0.44f, true, true);
        DbgText(kItemsX + 6.0f, kListBottom + 2.5f, kCategoryNames[s_category], kColTeal, 0.22f, 0.44f, false, true);
    }

    // ---- footer ----
    if (hasStatus)
        DbgText(kPanelX + 8.0f, footerY + 3.0f, s_statusMsg,
                s_statusIsError ? CRGBA(255, 110, 100, 255) : CRGBA(110, 240, 130, 255), 0.27f, 0.50f, false, false);
    else
        DbgText(kPanelX + 8.0f, footerY + 3.0f,
                "~^~ MOVE   ~<~/~>~ PANE / VALUE   ~k~/~j~ CATEGORY   ~x~ SELECT   ~o~ CLOSE",
                CRGBA(195, 205, 215, 235), 0.22f, 0.44f, false, true);

    DrawActionLog(nowMs);

    CFont::SetEdge(0);
    CFont::RenderFontBuffer();
}

// Freecam with the menu closed: its buttons, for a few seconds, and the last message. Then nothing: a clean picture
static void DrawFreecamHintImpl()
{
    if (!s_fcActive || s_fcClean)
        return;
    const DWORD nowMs = GetTickCount();
    const bool hasStatus = s_statusMsg[0] != '\0' && (Int32)(s_statusUntilMs - nowMs) > 0;
    const bool hasHint   = (Int32)(s_fcHintUntilMs - nowMs) > 0;
    if (!hasStatus && !hasHint)
        return;

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

    static const char *const kCameraLines[] = {
        "CAMERA   L STICK MOVE   R STICK LOOK   ZR UP   ZL DOWN   R FAST   L SLOW",
        "D-PAD LEFT/RIGHT CJ POSE   D-PAD UP/DOWN ZOOM   X WORLD SPEED",
        "L + LEFT/RIGHT TURN CJ   L + UP/DOWN POSE FRAME   R + LEFT/RIGHT ROLL",
        "R + UP HOLD/LOOP POSE   R + DOWN RESET ZOOM   A TELEPORT CJ HERE",
        "MINUS CONTROL CJ   Y CLEAN HUD   B EXIT   L3 + R3 MENU",
    };
    const char *tripodLine = s_fcTrack ? "CONTROL CJ   MINUS BACK TO CAMERA   R3 TRACK CJ: ON   L3 + R3 MENU"
                                       : "CONTROL CJ   MINUS BACK TO CAMERA   R3 TRACK CJ: OFF   L3 + R3 MENU";
    const int   lineCount = s_fcTripod ? 1 : (int)(sizeof(kCameraLines) / sizeof(kCameraLines[0]));
    const float kLineH    = 13.0f;
    const float x = 14.0f;
    const float w = 440.0f;
    const float bottom = 436.0f;
    const float top = hasHint ? bottom - 4.0f - kLineH * lineCount : bottom - 4.0f;
    if (hasHint)
        DbgRect(x - 6.0f, top, x + w, bottom, CRGBA(8, 12, 16, 170));

    CFont::SetBackground(false, false);
    CFont::SetProportional(true);
    CFont::SetEdge(1);
    CFont::SetDropColor(CRGBA(0, 0, 0, 235));
    CFont::SetWrapx(STRETCH_HUD_X(640.0f));
    CFont::SetRightJustifyWrap(0.0f);
    if (hasHint)
    {
        for (int i = 0; i < lineCount; i++)
            DbgText(x, top + 3.0f + kLineH * i, s_fcTripod ? tripodLine : kCameraLines[i], CRGBA(210, 225, 230, 240),
                    0.24f, 0.46f, false, false);
    }
    if (hasStatus)
        DbgText(x, top - 14.0f, s_statusMsg,
                s_statusIsError ? CRGBA(255, 110, 100, 255) : CRGBA(110, 240, 130, 255), 0.27f, 0.50f, false, false);
    CFont::SetEdge(0);
    CFont::RenderFontBuffer();
}

} // namespace

// ---------------------------------------------------------------------------------------------------------------------
// hud.cpp API
// ---------------------------------------------------------------------------------------------------------------------

void CarlNXHudEnsurePrefs()
{
    EnsureDebugPrefsLoaded();
}

int CarlNXOverlayMode()
{
    return s_overlayMode;
}

// the FPS bar, with the last telemetry sample. Returns where it ends, in the screen's pixels
float CarlNXHudDrawOverlay()
{
    CarlNXOverlayHardware hardware;
    hardware.cpuMHz = s_telemCpuMHz;
    hardware.gpuMHz = s_telemGpuMHz;
    hardware.tempC  = s_telemTempC;
    hardware.usedMB = s_telemUsedMB;
    return CarlNXOverlayDraw(hardware);
}

bool CarlNXHudShowWatermark()
{
    return s_showWatermark;
}

void CarlNXTelemetryPoll(bool countFrame)
{
    PollCarlNXTelemetryImpl(countFrame);
}

bool CarlNXTelemetryGetMem(double *outFreeMB, double *outUsedMB, double *outTotalMB)
{
    if (!s_telemHasMemSample)
        return false;
    *outFreeMB  = s_telemFreeMB;
    *outUsedMB  = s_telemUsedMB;
    *outTotalMB = s_telemTotalMB;
    return true;
}

void CarlNXDebugMenuDraw()
{
    DrawCarlNXDebugMenuImpl();
}

bool CarlNXFreecamHidesHud()
{
    return s_fcActive && (s_fcHideHud || s_fcClean);
}

void CarlNXFreecamDrawHint()
{
    DrawFreecamHintImpl();
}

// the camera's, the save's, the restart's and the player's questions: Camera.cpp, PCSave.cpp, Game.cpp, PlayerPed.cpp,
// stuntjump.cpp and ControllerConfig.cpp
bool CarlNXFreecamIsActive()
{
    return s_fcActive;
}

bool CarlNXFreecamGetFov(float *pFov)
{
    if (!s_fcActive)
        return false;
    *pFov = s_fcFov;
    return true;
}

// a pad button (1: the first) that is Freecam's own while the rest of the pad is CJ's
bool CarlNXFreecamOwnsJoyButton(int button)
{
    return s_fcActive && s_fcTripod && (button == JOYBUTTON_NINE || button == JOYBUTTON_ELEVEN);  // MINUS, R3
}

// Before a save is written and before the world goes: time, camera, pose and pad as if Freecam had never been on, and
// the benchmark over
void CarlNXFreecamEnd(const char *reason, bool restoreCamera)
{
    CarlNXBenchmarkEnd(reason, restoreCamera);
    CarlNXBenchmarkSettle();
    CarlNXPoseStop(FindPlayerPed());
    StopFreecam(reason, restoreCamera);
    SyncActiveCheatMask();
}

// ---------------------------------------------------------------------------------------------------------------------
// Pad.cpp API
// ---------------------------------------------------------------------------------------------------------------------

extern "C" void CarlNXDebugMenuOnToggle(int open)
{
    s_touchDragging = false;
    s_missionArmed  = -1;
    EnsureDebugPrefsLoaded();
    EnsureSelectionInit();
    if (open)
    {
        BuildInteriorList();
        if (CGame::currArea == AREA_MAIN_MAP && !CEntryExitManager::CarlNXTransitionActive())
            s_outsideDoor = NULL;  // the player is out again

        // Trigger an immediate fresh telemetry sample on the next rendered frame unless DETAILS was already polling
        if (s_overlayMode != CARLNX_OVERLAY_DETAILS)
        {
            s_telemLastPollMs = 0;
            s_telemFrameAccum = 0;
        }
        s_focusItems = 0;
        AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_SELECT, 0.0f, 1.0f);
    }
    else
    {
        AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_BACK, 0.0f, 1.0f);
    }
}

// catDelta: L / R shoulders (category from either pane). rowDelta: D-Pad Up / Down (with repeat). horizDelta: D-Pad
// Left / Right (with repeat; horizRepeat marks a repeat, which only adjusts values). confirm: A.
// Returns 1 when the caller should inject the native cutscene skip press.
extern "C" int CarlNXDebugMenuOnInput(int catDelta, int rowDelta, int horizDelta, int horizRepeat, int confirm)
{
    if (!g_carlNXDebugMenuOpen || IsCheatKeyboardInputBlocked())
        return 0;

    EnsureDebugPrefsLoaded();
    EnsureSelectionInit();

    if (catDelta != 0)
        ChangeCategory(catDelta > 0 ? 1 : -1);

    int count = 0;
    const CarlNXDebugItem *items = GetCategoryItems(s_category, &count);
    const int item = items[s_selected[s_category]].kind == IK_ITEM ? items[s_selected[s_category]].id : IT_NONE;

    if (horizDelta != 0)
    {
        s_horizRepeatCount = horizRepeat ? s_horizRepeatCount + 1 : 0;
        if (!s_focusItems)
        {
            if (horizDelta > 0 && !horizRepeat)
            {
                s_focusItems = 1;
                AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_HIGHLIGHT, 0.0f, 1.0f);
            }
        }
        else if (IsAdjustableItem(item))
        {
            // the preset action toggle has two values: no repeat
            const bool binary = item == IT_TF_MODE || (item >= IT_TF_BASE && item < IT_TF_BASE + kTwinFauzaCount);
            if (!(binary && horizRepeat))
                AdjustItemValue(item, horizDelta > 0 ? 1 : -1);
        }
        else if (horizDelta < 0 && !horizRepeat)
        {
            s_focusItems = 0;
            AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_HIGHLIGHT, 0.0f, 1.0f);
        }
    }

    if (rowDelta != 0)
    {
        if (s_focusItems)
            MoveSelection(rowDelta > 0 ? 1 : -1);
        else
            s_category = (s_category + (rowDelta > 0 ? 1 : CAT_COUNT - 1)) % CAT_COUNT;
        AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_HIGHLIGHT, 0.0f, 1.0f);
    }

    if (confirm)
    {
        if (!s_focusItems)
        {
            s_focusItems = 1;
            AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_HIGHLIGHT, 0.0f, 1.0f);
            return 0;
        }
        const CarlNXDebugItem &cur = items[s_selected[s_category]];
        if (cur.kind == IK_ITEM)
            return ExecuteItem(cur.id);
    }
    return 0;
}

// the row of a pane at a touch's y, as the highlights are drawn: from 1.5 above the row's text. -1: not on the rows
static int TouchedRow(float y)
{
    const float top = kListTop - 1.5f;
    if (y < top || y >= kListBottom)
        return -1;
    return (int)((y - top) / kRowH);
}

// the list stays where a finger left it, so the selection comes along: the nearest item DrawMenu won't scroll back for
static void EndTouchScroll()
{
    int count = 0;
    const CarlNXDebugItem *items = GetCategoryItems(s_category, &count);
    const int maxTarget = count > kVisibleRows ? count - kVisibleRows : 0;
    const int target = (int)(s_scrollPos[s_category] + 0.5f);
    const int sel = s_selected[s_category];
    int best = -1;
    for (int i = 0; i < count; i++)
    {
        if (items[i].kind != IK_ITEM || (i - 1 < target && target > 0) ||
            (i + 1 >= target + kVisibleRows && target < maxTarget))
            continue;
        if (best < 0 || abs(i - sel) < abs(best - sel))
            best = i;
    }
    if (best >= 0)
        s_selected[s_category] = best;
    s_scrollTarget[s_category] = target;
}

// A finger on the handheld's screen, in the HUD units the menu is drawn in (CarlNXTouch.cpp). A tap on a category opens
// it; a tap on an item selects it and a second one runs it, or steps a value down or up at the row's right end; a drag
// scrolls the items. Returns 1 as CarlNXDebugMenuOnInput does.
extern "C" int CarlNXDebugMenuOnTouch(int phase, float x, float y)
{
    static bool  s_down = false;
    static float s_startX = 0.0f, s_startY = 0.0f, s_startScroll = 0.0f;
    const float kDragSlop = 8.0f;

    if (!g_carlNXDebugMenuOpen)
        return 0;
    if (IsCheatKeyboardInputBlocked())
    {
        s_down = false;  // a finger from before the keyboard starts nothing after it
        s_touchDragging = false;
        return 0;
    }

    EnsureDebugPrefsLoaded();
    EnsureSelectionInit();

    int count = 0;
    const CarlNXDebugItem *items = GetCategoryItems(s_category, &count);

    if (phase == CARLNX_TOUCH_BEGIN)
    {
        s_down          = true;
        s_touchDragging = false;
        s_startX        = x;
        s_startY        = y;
        s_startScroll   = s_scrollPos[s_category];
        return 0;
    }
    if (!s_down)
        return 0;

    const bool onItems = s_startX >= kItemsX && s_startX < kItemsX + kItemsW;
    if (phase == CARLNX_TOUCH_MOVE)
    {
        if (CMaths::Abs(x - s_startX) > kDragSlop || CMaths::Abs(y - s_startY) > kDragSlop)
        {
            if (onItems && TouchedRow(s_startY) >= 0 && count > kVisibleRows)
                s_touchDragging = true;
            else
                s_down = false;  // neither a tap nor a scroll
        }
        if (s_touchDragging)
        {
            float scroll = s_startScroll - (y - s_startY) / kRowH;
            if (scroll > (float)(count - kVisibleRows))
                scroll = (float)(count - kVisibleRows);
            if (scroll < 0.0f)
                scroll = 0.0f;
            s_scrollPos[s_category] = scroll;
        }
        return 0;
    }

    s_down = false;
    if (s_touchDragging)
    {
        s_touchDragging = false;
        EndTouchScroll();
        return 0;
    }
    const int row = TouchedRow(s_startY);
    if (phase != CARLNX_TOUCH_END || row < 0)
        return 0;

    if (s_startX >= kSidebarX && s_startX < kSidebarX + kSidebarW)
    {
        if (row < CAT_COUNT && (row != s_category || s_focusItems))
        {
            s_category   = row;
            s_focusItems = 0;
            AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_HIGHLIGHT, 0.0f, 1.0f);
        }
        return 0;
    }
    if (!onItems)
        return 0;

    const int index = (int)((s_startY - (kListTop - 1.5f)) / kRowH + s_startScroll);
    if (index < 0 || index >= count || items[index].kind != IK_ITEM)
        return 0;
    if (!s_focusItems || s_selected[s_category] != index)
    {
        s_focusItems = 1;
        s_selected[s_category] = index;
        AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_HIGHLIGHT, 0.0f, 1.0f);
        return 0;
    }

    const float kValueW = 100.0f;
    const float valueX = kItemsX + kItemsW - kValueW;
    if (s_startX >= valueX && IsAdjustableItem(items[index].id))
    {
        s_horizRepeatCount = 0;
        AdjustItemValue(items[index].id, s_startX < valueX + kValueW * 0.5f ? -1 : 1);
        return 0;
    }
    return ExecuteItem(items[index].id);
}

extern "C" void CarlNXDebugMenuTickCheats(void)
{
    if (!g_carlNXActiveCheatMask)
        return;

    if (CTimer::m_UserPause)
    {
        CarlNXBenchmarkEnd("the pause menu", true);
        StopFreecam("the pause menu", true);
    }
    if (CTimer::m_UserPause || CTimer::m_CodePause)
        return;

    CPlayerPed *pPed = FindPlayerPed();
    if (!pPed)
        return;

    if (s_kbState == KB_RESULT)
        ApplyCheatKeyboardResult();

    if (s_neverWanted)
    {
        CCheat::SetCheatActive(CCheat::NOTWANTED_CHEAT, true);
        if (pPed->GetWantedLevel() != WANTED_CLEAN)
            pPed->CheatWantedLevel(WANTED_CLEAN);
    }
    if (s_infAmmo)
    {
        CCheat::SetCheatActive(CCheat::AMMO_CHEAT, true);
    }
    if (s_godMode)
    {
        ApplyGodModeFlags(pPed);
    }
    TickSkinState(pPed);
    TickRealClock();
    TickMissionFade();
    TickFreecam(pPed);
    TickBenchmark();
    if (!g_carlNXDebugMenuOpen)
        StartPendingMission(pPed);
}

// osw_linux.cpp's loop, between frames: whether the menu asked for the PC cheat keyboard
extern "C" int CarlNXCheatKeyboardPending(void)
{
    // the menu closed (a pause, a death) before the loop came round: the request is dropped, nothing shown
    if (s_kbState == KB_REQUESTED && !g_carlNXDebugMenuOpen)
        s_kbState = KB_IDLE;
    return s_kbState == KB_REQUESTED ? 1 : 0;
}

// osw_linux.cpp's loop, with the sounds paused and the game timer suspended: shows the keyboard (blocking) and keeps its
// text for CarlNXDebugMenuTickCheats. Returns PortSwitchShowCheatKeyboard's result: 1 confirmed, 0 cancelled, -1 failed
extern "C" int CarlNXCheatKeyboardRun(void)
{
    if (s_kbState != KB_REQUESTED)
        return -1;
    memset(s_kbText, 0, sizeof(s_kbText));
    s_kbResult = PortSwitchShowCheatKeyboard(s_kbText, (int)sizeof(s_kbText));
    s_kbState  = KB_RESULT;
    SyncActiveCheatMask();
    s_kbSettling      = true;
    s_kbSettleUntilMs = GetTickCount() + kKeyboardInputSettleMs;
    return s_kbResult;
}

// the long-frame tracer's gate (port/linux/platform/osw_linux.cpp): it writes to carlnx.log only while the telemetry
// line does, with ShowFPS or the Debug Menu on
extern "C" int CarlNXTelemetryEnabled()
{
    EnsureDebugPrefsLoaded();
    return (g_carlNXDebugMenuOpen || s_overlayMode != CARLNX_OVERLAY_OFF) ? 1 : 0;
}

#endif  // __SWITCH__
