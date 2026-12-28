#pragma once

// v0.9.0: the poses CJ can hold for a Freecam picture. They are the game's own animations, streamed from the player's own
// files: nothing here is shipped with CarlNX, and nothing of it is saved. One pose at a time, on foot only.
//
// Nothing here needs the Switch, so a desktop build can use it too: it only has to define CARLNX_FEATURE_COMMON.

#if defined(__SWITCH__) || defined(CARLNX_FEATURE_COMMON)

class CPlayerPed;

#define CARLNX_POSE_NONE 0

// what CarlNXPoseTick has to tell
enum CarlNXPoseEvent
{
    CARLNX_POSE_EVENT_NONE = 0,
    CARLNX_POSE_EVENT_STARTED,
    CARLNX_POSE_EVENT_ENDED,    // the game took CJ back (a hit, a fall, a car)
    CARLNX_POSE_EVENT_MISSING,  // the player's files don't have it: it's skipped from now on
    CARLNX_POSE_EVENT_TIMEOUT   // its file didn't come in time
};

// the pose that is on, or on its way
int         CarlNXPoseGetSelected();
const char *CarlNXPoseGetName(int pose);
const char *CarlNXPoseGetAnimName(int pose);
const char *CarlNXPoseGetBlockName(int pose);
bool        CarlNXPoseIsHeld();

// These return why it can't be done now, or NULL
const char *CarlNXPoseStep(CPlayerPed *pPed, int dir);
const char *CarlNXPoseToggleHold(CPlayerPed *pPed);
const char *CarlNXPoseScrub(CPlayerPed *pPed, float part);    // part of the whole animation, back if below 0. It holds
const char *CarlNXPoseTurn(CPlayerPed *pPed, float radians);  // counter-clockwise, seen in the same frame

// Once a frame while Freecam is on. frozen: the world stands still, so fades have to be finished by hand.
// *pEventPose: the pose the event is about
int  CarlNXPoseTick(CPlayerPed *pPed, bool frozen, unsigned int nowMs, int *pEventPose);

// the pose off and its animation file let go, at once. Safe at any time, also with no player
void CarlNXPoseStop(CPlayerPed *pPed);

#endif
