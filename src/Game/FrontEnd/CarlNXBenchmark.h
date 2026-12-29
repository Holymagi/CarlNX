#pragma once

// v0.9.0: the benchmark. Five fixed scenes in the player's own game world, each with its own hour and weather, filmed by
// the scripts' fixed camera. CJ stays where he is, frozen and safe, and everything it changes is put back when it ends,
// however it ends. Nothing of it is saved.
//
// The menu starts it and Pad.cpp's tick drives it (CarlNXDebugMenu.cpp); hud.cpp draws it in place of the HUD. What only
// the Switch has (its model, clocks and log) is under __SWITCH__ in the .cpp, so a desktop build can use the rest: it only
// has to define CARLNX_FEATURE_COMMON.

#if defined(__SWITCH__) || defined(CARLNX_FEATURE_COMMON)

// why it can't start now, or NULL
const char *CarlNXBenchmarkGetError();
void        CarlNXBenchmarkStart();

bool CarlNXBenchmarkIsActive();   // the screen is its own: no HUD, no menu
bool CarlNXBenchmarkNeedsTick();  // still so for a moment after, until CJ and the buttons are let go of

// Once a frame ahead of CPad::Update, never while the game is paused. The caller keeps the pad from the game while
// CarlNXBenchmarkNeedsTick
void CarlNXBenchmarkTick(bool btnA, bool btnB, bool anyHeld);

// The one way out. restoreScene: false when the world itself is going (a restart, a load)
void CarlNXBenchmarkEnd(const char *reason, bool restoreScene);
// Before a save is written: what CarlNXBenchmarkEnd leaves for the frames after it, done now
void CarlNXBenchmarkSettle();

// a message for the player once it has ended, or NULL
const char *CarlNXBenchmarkTakeNotice();

void CarlNXBenchmarkDraw();

#ifdef __SWITCH__
// v0.9.1: what the time went on, as totals since the start (osw_linux.cpp). They grow only while CarlNXBenchmarkIsActive
// or the telemetry is on, but for the first three
struct CarlNXFrameTotals
{
    // the main thread, by finished frame: the frame limiter, the game with its audio, and the drawing, whose waits for
    // the render thread are queueWaitNs
    unsigned long long limitNs, gameNs, drawNs;
    unsigned long long queueWaitNs;
    unsigned long long cdWaitNs;  // of the game's: waits for the SD card
    // the render thread
    unsigned long long shaderNs, textureNs, bufferNs, swapNs, idleNs;
    unsigned long long textureBytes;
    unsigned long long gpuNs;  // the GPU, over gpuFrames; none where the driver has no timer
    unsigned           gpuFrames;
    unsigned           shaders, textures, cdReads;
    unsigned           texturesNew;  // of the textures, those that took no deleted one's memory
};
void CarlNXGetFrameTotals(CarlNXFrameTotals *out);
#endif

#endif
