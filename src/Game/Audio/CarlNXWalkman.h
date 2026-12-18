// CarlNX (Switch port): Walkman Mode (v0.6.0), the radio on foot. Port-only code: nothing here is part of the original
// game. It owns no stream, buffer or lock: it only asks AERadioTrackManager, which has the one radio stream, to start
// and stop.
#pragma once

#ifdef __SWITCH__

struct tVehicleAudioSettings;

// ---- the audio code's hooks ----

// CAudioEngine::Service, after the ambience's service and before the radio's
void CarlNXWalkmanTick();
// CAudioEngine::Reset and the cutscene / beat track preloads: Walkman lets go of the radio, which the caller stops
void CarlNXWalkmanSuspend();
// UpdateAmbienceTrackAndVolume: whether this frame's audio zone has an ambience (a track or a radio) of its own
void CarlNXWalkmanReportZoneAmbience(bool bHasAmbience);
// CAEVehicleAudioEntity::TurnOnRadioForVehicle, before the vehicle's radio starts
void CarlNXWalkmanOnVehicleEnter();
// CAEVehicleAudioEntity::TurnOffRadioForVehicle, after it stopped (pSettings has the station it was on)
void CarlNXWalkmanOnVehicleExit(const tVehicleAudioSettings *pSettings);
// the settings StaticGetPlayerVehicleAudioSettingsForRadio gives with no vehicle's: NULL unless Walkman has the radio
tVehicleAudioSettings *CarlNXWalkmanGetRadioSettings();

// ---- the Debug Menu's ----

bool CarlNXWalkmanIsEnabled();
bool CarlNXWalkmanIsActive();
void CarlNXWalkmanSetEnabled(bool bEnabled);
Int8 CarlNXWalkmanGetStation();
void CarlNXWalkmanStepStation(int dir);
const char *CarlNXWalkmanStateText();
void CarlNXWalkmanSavePrefs();
// the next user track, on foot or in a vehicle. NULL when it was asked for, else why not
const char *CarlNXWalkmanSkipUserTrack();

#endif  // __SWITCH__
