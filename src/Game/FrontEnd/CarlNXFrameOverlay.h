// CarlNX v1.0.1: the FPS bar at the top left, in LibertyNX's two modes
#pragma once

#ifdef __SWITCH__

// ShowFPS in settings.ini. 0 and 1 are what v1.0.0 wrote there, so its OFF and ON are read as OFF and FPS, and v1.0.0
// reads a 2 as ON
enum CarlNXOverlayMode
{
    CARLNX_OVERLAY_OFF,
    CARLNX_OVERLAY_FPS,      // one line: frames a second, a frame's time, the slowest 1% of the last frames
    CARLNX_OVERLAY_DETAILS,  // and where the time goes, the clocks, the temperature and the memory
    CARLNX_OVERLAY_MODES
};

// one frame in play, in nanoseconds (osw_linux.cpp's SwitchTraceFrame)
struct CarlNXOverlayFrame
{
    unsigned long long frameNs;
    // the main thread's
    unsigned long long processNs;  // CGame::Process, with the streaming and the waits for the card in it
    unsigned long long cardNs;
    unsigned long long audioNs;
    unsigned long long waitNs;  // for the frame limiter and the render thread
    // the render thread's, at the same time as the main thread's
    unsigned long long swapNs;
    unsigned long long idleNs;
};

struct CarlNXOverlayHardware
{
    int    cpuMHz, gpuMHz, tempC;  // 0 or less: not known
    double usedMB;                 // 0: not known
};

int  CarlNXOverlayMode();  // CarlNXDebugMenu.cpp has the setting

void CarlNXOverlayRestart();  // forgets the frames so far: the bar was off
void CarlNXOverlayAddFrame(const CarlNXOverlayFrame &frame);
// round CStreaming::Update, on the main thread. Nothing but a test unless the mode is DETAILS
void CarlNXOverlayStreamBegin();
void CarlNXOverlayStreamEnd();
// returns where the bar ends, in the screen's pixels from the top
float CarlNXOverlayDraw(const CarlNXOverlayHardware &hardware);

#endif
