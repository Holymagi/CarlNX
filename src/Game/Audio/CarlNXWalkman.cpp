// CarlNX (Switch port): Walkman Mode (v0.6.0), the radio on foot. See CarlNXWalkman.h.
//
// The radio plays only while CAERadioTrackManager::IsVehicleRadioActive finds the settings of the player's vehicle, so
// while Walkman has the radio StaticGetPlayerVehicleAudioSettingsForRadio gives s_Settings instead of NULL. Their
// RadioType is AE_RADIO_OFF, not AE_RADIO, on purpose: IsVehicleRadioActive takes both, but with AE_RADIO_OFF
// CheckForStationRetune leaves the D-Pad alone (on foot it's the gang's) and a script's retune waiting for the next
// vehicle, as with no radio at all, and StartRadio(tVehicleAudioSettings *) does nothing, so there's no auto-retune.
// Only this file starts the radio on foot, by its station, and it never goes through the retunes that play the static.
#ifdef __SWITCH__

#include "CarlNXWalkman.h"
#include "AEAudioHardware.h"
#include "AEAudioUtility.h"
#include "AERadioTrackManager.h"
#include "AEUserRadioTrackManager.h"
#include "AEVehicleAudioEntity.h"
#include "AudioEngine.h"
#include "AECutsceneTrackManager.h"
#include "PC/GameAudioEvents.h"
#include "RadioStations.h"
#include "../Animation/CutsceneMgr.h"
#include "../Control/replay.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Peds/PlayerPed.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

LONG ReadRegistryValue(const char *name, void *data, DWORD *type, DWORD size);
LONG WriteRegistryString(const char *name, const char *value);
extern "C" void PortSwitchLog(const char *format, ...) __attribute__((format(printf, 1, 2)));

namespace {

enum eWalkmanBlock
{
    WM_READY = 0,
    WM_DISABLED,
    WM_NO_PLAYER,
    WM_VEHICLE,
    WM_DEAD,
    WM_CUTSCENE,
    WM_REPLAY,
    WM_AMBIENCE
};

static const char *const kBlockNames[] = {
    "READY", "OFF", "NO PLAYER", "IN VEHICLE", "WASTED / BUSTED", "CUTSCENE", "REPLAY", "INTERIOR AMBIENCE",
};

// how long nothing may be in the way before the radio starts: the vehicle's own stop, which can come a frame after the
// player is out, and an ambience zone on the other side of a door go first
static const UInt32 kSettleMs = 500;
// how long after the last press in the menu the station changes
static const UInt32 kRetuneDelayMs = 600;
// how long a start has before a radio that's off, or on another station (the pause menu's), is started again
static const UInt32 kStartGraceMs = 5000;
static const UInt32 kSkipCooldownMs = 1500;

static bool s_bPrefsLoaded = false;
static bool s_bEnabled = false;
static Int8 s_nStation = RS_CLASSIC_HIP_HOP;  // always a station Walkman can play, but for RS_MP3 without tracks

static bool s_bActive = false;         // Walkman has the radio
static bool s_bZoneAmbience = false;
static bool s_bRetunePending = false;  // the menu chose another station
static bool s_bWaiting = false;        // nothing's in the way, since s_nReadySinceMs
static int s_nBlock = WM_DISABLED;
static UInt32 s_nReadySinceMs = 0;
static UInt32 s_nRetuneMs = 0;
static UInt32 s_nStartMs = 0;
static UInt32 s_nSkipMs = 0;
static bool s_bExitLogged = false;     // this exit's "not carried" line is in the log

static tVehicleAudioSettings s_Settings;

static bool IsPlayableStation(int Station)
{
    return Station > RS_POLICE_BAND && Station < RS_OFF && (Station != RS_MP3 || userTracksStuff.HasTracks());
}

static bool ReadPref(const char *name, int *pValue)
{
    char value[16];
    DWORD type = 0;
    memset(value, 0, sizeof(value));
    if (ReadRegistryValue(name, value, &type, sizeof(value) - 1) != 0)
        return false;
    *pValue = type == 4 ? (int)*(DWORD *)value : atoi(value);
    return true;
}

static void EnsurePrefs()
{
    if (s_bPrefsLoaded)
        return;
    s_bPrefsLoaded = true;

    int value;
    if (ReadPref("WalkmanEnabled", &value))
        s_bEnabled = value != 0;
    if (ReadPref("WalkmanStation", &value) && value > RS_POLICE_BAND && value < RS_OFF)
        s_nStation = (Int8)value;

    memset(&s_Settings, 0, sizeof(s_Settings));
    s_Settings.RadioType = AE_RADIO_OFF;
    s_Settings.RadioStation = RS_OFF;
    s_Settings.BassSetting = BASS_NORMAL;
    s_Settings.BassFactor = 0.0f;
}

static int FindBlock()
{
    if (!s_bEnabled)
        return WM_DISABLED;

    CPlayerPed *pPlayer = FindPlayerPed();
    if (!pPlayer)
        return WM_NO_PLAYER;
    if (CReplay::Mode == REPLAY_MODE_PLAYBACK)
        return WM_REPLAY;
    if (!pPlayer->IsAlive() || pPlayer->GetPedState() == PED_ARRESTED)
        return WM_DEAD;
    // the beat tracks (the mission passed tune, the dances) are the cutscene track manager's as well
    if (CCutsceneMgr::IsCutsceneRunning() || AudioEngine.GetCutsceneTrackStatus() != CUTSCENE_TRACK_STOPPED)
        return WM_CUTSCENE;

    tVehicleAudioSettings *pSettings = CAEVehicleAudioEntity::StaticGetPlayerVehicleAudioSettingsForRadio();
    if ((pSettings && pSettings != &s_Settings) || CAEAudioUtility::FindVehicleOfPlayer())
        return WM_VEHICLE;
    // With any radio on, UpdateAmbienceTrackAndVolume plays no zone's ambience: on foot that's the ambience's place
    if (s_bZoneAmbience || AudioEngine.IsAmbienceRadioActive() || AudioEngine.DoesAmbienceTrackOverrideRadio())
        return WM_AMBIENCE;
    return WM_READY;
}

// StopRadio(NULL, ...) remembers where the station was, and leaves the last vehicle's station, which a vehicle goes
// back to within a minute, as it was
static void StopWalkmanRadio()
{
    AudioEngine.StopRadio(NULL, true);
    AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_RADIO_RETUNE_STOP, 0.0f, 1.0f);
}

static void StartWalkmanRadio(UInt32 nNowMs)
{
    if (!IsPlayableStation(s_nStation))
        s_nStation = RS_CLASSIC_HIP_HOP;

    s_bActive = true;
    s_bRetunePending = false;
    s_nStartMs = nNowMs;
    AudioEngine.StopRadio(NULL, true);
    AudioEngine.StartRadio(s_nStation, BASS_NORMAL);
}

}  // namespace

void CarlNXWalkmanTick()
{
    EnsurePrefs();

    // a pause keeps the radio as it is (CheckForPause silences it), the pause menu's own station included
    if (TIMER_PAUSED)
        return;

    const UInt32 nNowMs = CTimer::GetTimeInMilliseconds();
    const int nBlock = FindBlock();
    const bool bBlockChanged = nBlock != s_nBlock;
    s_nBlock = nBlock;

    if (nBlock != WM_READY)
    {
        s_bWaiting = false;
        if (s_bActive)
        {
            s_bActive = false;
            StopWalkmanRadio();
            PortSwitchLog("[Walkman] stop station=%d reason=%s", (int)s_nStation, kBlockNames[nBlock]);
        }
        return;
    }

    if (bBlockChanged || !s_bWaiting)
    {
        s_bWaiting = true;
        s_nReadySinceMs = nNowMs;
    }

    if (!s_bActive)
    {
        if (nNowMs - s_nReadySinceMs < kSettleMs)
            return;
        StartWalkmanRadio(nNowMs);
        PortSwitchLog("[Walkman] start station=%d", (int)s_nStation);
        return;
    }

    if (s_bRetunePending)
    {
        if (nNowMs - s_nRetuneMs < kRetuneDelayMs)
            return;
        const int nOldStation = AudioEngine.GetCurrentRadioStationID();
        StartWalkmanRadio(nNowMs);
        CarlNXWalkmanSavePrefs();
        PortSwitchLog("[Walkman] retune %d -> %d", nOldStation, (int)s_nStation);
        return;
    }

    // stopped, or left on another station, by something else (the pause menu's audio page plays its own)
    if (nNowMs - s_nStartMs >= kStartGraceMs &&
        (!AudioEngine.IsRadioOn() || AudioEngine.GetCurrentRadioStationID() != s_nStation))
    {
        PortSwitchLog("[Walkman] resync station=%d (radio on=%d, station=%d)", (int)s_nStation,
                      AudioEngine.IsRadioOn() ? 1 : 0, (int)AudioEngine.GetCurrentRadioStationID());
        StartWalkmanRadio(nNowMs);
    }
}

void CarlNXWalkmanSuspend()
{
    if (s_bActive)
        PortSwitchLog("[Walkman] suspend station=%d", (int)s_nStation);
    s_bActive = false;
    s_bWaiting = false;
    s_bZoneAmbience = false;
    s_bExitLogged = false;
}

void CarlNXWalkmanReportZoneAmbience(bool bHasAmbience)
{
    s_bZoneAmbience = bHasAmbience;
}

void CarlNXWalkmanOnVehicleEnter()
{
    s_bExitLogged = false;
    if (!s_bActive)
        return;
    s_bActive = false;
    s_bWaiting = false;
    StopWalkmanRadio();
    PortSwitchLog("[Walkman] vehicle enter: station=%d handed over", (int)s_nStation);
}

void CarlNXWalkmanOnVehicleExit(const tVehicleAudioSettings *pSettings)
{
    EnsurePrefs();
    // one exit stops the radio several times (the exit task, the ped leaving, a wreck): the later ones change nothing
    if (!s_bEnabled || s_bActive)
        return;

    // the police band, a radio that's off and a vehicle without one leave Walkman on its own last station
    if (pSettings->RadioType == AE_RADIO && IsPlayableStation(pSettings->RadioStation))
    {
        if (s_nStation != pSettings->RadioStation)
            PortSwitchLog("[Walkman] vehicle exit: station %d -> %d", (int)s_nStation, (int)pSettings->RadioStation);
        s_nStation = pSettings->RadioStation;
    }
    else if (!s_bExitLogged)
    {
        s_bExitLogged = true;
        PortSwitchLog("[Walkman] vehicle exit: radio type=%d station=%d not carried, keeping %d",
                      (int)pSettings->RadioType, (int)pSettings->RadioStation, (int)s_nStation);
    }
}

tVehicleAudioSettings *CarlNXWalkmanGetRadioSettings()
{
    return s_bActive ? &s_Settings : NULL;
}

bool CarlNXWalkmanIsEnabled()
{
    EnsurePrefs();
    return s_bEnabled;
}

bool CarlNXWalkmanIsActive()
{
    return s_bActive;
}

void CarlNXWalkmanSetEnabled(bool bEnabled)
{
    EnsurePrefs();
    if (s_bEnabled == bEnabled)
        return;
    s_bEnabled = bEnabled;  // the next tick starts or stops the radio
    CarlNXWalkmanSavePrefs();
    PortSwitchLog("[Walkman] %s station=%d", bEnabled ? "enabled" : "disabled", (int)s_nStation);
}

Int8 CarlNXWalkmanGetStation()
{
    EnsurePrefs();
    return s_nStation;
}

void CarlNXWalkmanStepStation(int dir)
{
    EnsurePrefs();
    int Station = s_nStation;
    do
    {
        Station += dir > 0 ? 1 : -1;
        if (Station >= RS_OFF)
            Station = RS_CLASSIC_HIP_HOP;
        else if (Station <= RS_POLICE_BAND)
            Station = RS_MP3;
    } while (!IsPlayableStation(Station));
    s_nStation = (Int8)Station;
    s_bRetunePending = true;
    s_nRetuneMs = CTimer::GetTimeInMilliseconds();
}

const char *CarlNXWalkmanStateText()
{
    if (s_nBlock != WM_READY)
        return kBlockNames[s_nBlock];
    if (!s_bActive)
        return "STARTING";
    return AudioEngine.IsRadioOn() && AEAudioHardware.GetTrackPlayTime() >= 0 ? "PLAYING" : "TUNING";
}

void CarlNXWalkmanSavePrefs()
{
    EnsurePrefs();
    char value[8];
    snprintf(value, sizeof(value), "%d", (int)s_nStation);
    WriteRegistryString("WalkmanEnabled", s_bEnabled ? "1" : "0");
    WriteRegistryString("WalkmanStation", value);
}

// The menu's skip, and the skip button's in a vehicle (CAERadioTrackManager::Service). It doesn't wait: a radio asked to
// start while it stops starts when it has
const char *CarlNXWalkmanSkipUserTrack()
{
    if (!userTracksStuff.HasTracks())
        return "No User Tracks found";

    tVehicleAudioSettings *pSettings = CAEVehicleAudioEntity::StaticGetPlayerVehicleAudioSettingsForRadio();
    if (TIMER_PAUSED || !pSettings || (pSettings != &s_Settings && pSettings->RadioType != AE_RADIO) ||
        !AudioEngine.IsRadioOn() || AudioEngine.GetCurrentRadioStationID() != RS_MP3)
        return "Tune to User Tracks first";

    const UInt32 nNowMs = CTimer::GetTimeInMilliseconds();
    // not while one is loading: StopRadio remembers the playing track and its place in it, and each skip opens two files
    if (s_bRetunePending || AudioEngine.IsRadioRetuneInProgress() || !AERadioTrackManager.IsReadyToSkipUserTrack() ||
        nNowMs - s_nSkipMs < kSkipCooldownMs)
        return "Track still loading...";

    s_nSkipMs = nNowMs;
    if (pSettings == &s_Settings)
        s_nStartMs = nNowMs;
    const int nTrackID = AEAudioHardware.GetPlayingTrackID();
    AERadioTrackManager.StopRadio(NULL, true);
    AERadioTrackManager.StartRadio(RS_MP3, pSettings->BassSetting, pSettings->BassFactor, true);
    PortSwitchLog("[Walkman] skip user track (was id=%d, %s)", nTrackID,
                  pSettings == &s_Settings ? "on foot" : "in vehicle");
    return NULL;
}

#endif  // __SWITCH__
