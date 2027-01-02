// CarlNX v1.0.1: the FPS bar (CarlNXFrameOverlay.h). Its look, its lines and how its numbers are made are LibertyNX's
// (FrameOverlay.cpp, FrameStats.cpp), so the two ports' bars can be compared. Three things differ:
// - CarlNX draws on a thread of its own. RENDER and SWAP are that thread's, beside the main thread's GAME, STREAM, CARD,
//   AUDIO and WAIT, so the parts don't add up to a frame's MS.
// - LibertyNX writes in GTA III's FONT_BANK. San Andreas's style of that number is its Gothic face, unreadable at this
//   size: this is FO_FONT_STYLE_STANDARD, the Debug Menu's.
// - DETAILS ends with a line of its own (v1.0.2): the GPU's time and the back buffer's samples.

#include "CarlNXFrameOverlay.h"

#ifdef __SWITCH__

#include "../Core/Camera.h"
#include "../Renderer/font.h"
#include "../Renderer/sprite2d.h"
#include "../skeleton/skeleton.h"
#include <stdio.h>
#include <string.h>

unsigned long long PortNanoseconds();  // osw_linux.cpp
extern unsigned long long portRateCdWait;
extern unsigned portBackSamples;

namespace
{

// in the pixels of a 1280 x 720 screen
const float kLayoutWidth  = 1280.0f;
const float kLayoutHeight = 720.0f;
const float kMargin       = 8.0f;
const float kPadding      = 6.0f;
const float kLineHeight   = 18.0f;
const float kTextHeight   = 16.0f;
const float kCellHeight   = 20.0f;  // a glyph's at a scale of 1
const float kWidthRatio   = 0.5f;

const unsigned long long kReadoutNs = 500000000ull;
const unsigned long long kHitchNs   = 50000000ull;
const unsigned long long kGpuMaxNs  = 1000000000ull;  // a longer frame of the GPU's is one the console slept in
enum
{
    kRecentFrames = 1000,
    kMaxSlowest   = kRecentFrames / 100,
    kMaxLines     = 5,
    kLineLength   = 96
};

unsigned int s_recentUs[kRecentFrames];  // the last frames' times, in microseconds
unsigned     s_recentCount;              // of all frames: the next one's place is this modulo kRecentFrames
unsigned     s_hitches;

CarlNXOverlayFrame s_sum;  // of the readout that is being gathered
unsigned long long s_sumStreamNs;
unsigned           s_sumFrames;

struct GpuTime
{
    unsigned long long ns, peakNs;
    unsigned           frames;
};
GpuTime s_gpu;     // of the readout that is being gathered
GpuTime s_gpuLog;  // since the last [Telemetry] line

struct Shown
{
    bool  known;
    float fps, ms, lowFps;
    float game, stream, card, audio, render, swap, wait;
    bool  gpuKnown;
    float gpu, gpuPeak;
};
Shown s_shown;

unsigned long long s_streamStart, s_streamCardStart, s_streamNs;

// a - b, or 0: the parts are timed apart, and by two threads
unsigned long long Less(unsigned long long a, unsigned long long b)
{
    return a > b ? a - b : 0;
}

float AverageMs(unsigned long long ns)
{
    return (float)((double)ns / 1000000.0 / (double)s_sumFrames);
}

void AddGpu(GpuTime &time, unsigned long long ns, unsigned frames)
{
    const unsigned long long each = ns / frames;
    time.ns += ns;
    time.frames += frames;
    if (each > time.peakNs)
        time.peakNs = each;
}

// 0 without a frame
void GetGpuMs(const GpuTime &time, float *averageMs, float *peakMs)
{
    *averageMs = time.frames ? (float)((double)time.ns / 1000000.0 / (double)time.frames) : 0.0f;
    *peakMs    = (float)((double)time.peakNs / 1000000.0);
}

// the frames a second of the slowest 1% of the last frames
float LowFps()
{
    const unsigned count  = s_recentCount < (unsigned)kRecentFrames ? s_recentCount : (unsigned)kRecentFrames;
    const unsigned wanted = count >= 100 ? count / 100 : 1;
    unsigned int slowest[kMaxSlowest];  // the longest first
    unsigned found = 0;
    for (unsigned i = 0; i < count; i++)
    {
        const unsigned int us = s_recentUs[i];
        if (found == wanted && us <= slowest[found - 1])
            continue;
        unsigned place = found < wanted ? found++ : found - 1;
        for (; place > 0 && slowest[place - 1] < us; place--)
            slowest[place] = slowest[place - 1];
        slowest[place] = us;
    }
    double totalUs = 0.0;
    for (unsigned i = 0; i < found; i++)
        totalUs += slowest[i];
    return totalUs > 0.0 ? (float)(found * 1000000.0 / totalUs) : 0.0f;
}

void ClearSum()
{
    memset(&s_sum, 0, sizeof(s_sum));
    memset(&s_gpu, 0, sizeof(s_gpu));
    s_sumStreamNs = 0;
    s_sumFrames   = 0;
}

void MakeReadout()
{
    s_shown.known  = true;
    s_shown.ms     = AverageMs(s_sum.frameNs);
    s_shown.fps    = 1000.0f / s_shown.ms;
    s_shown.lowFps = LowFps();
    s_shown.game   = AverageMs(Less(s_sum.processNs, s_sumStreamNs + s_sum.cardNs));
    s_shown.stream = AverageMs(s_sumStreamNs);
    s_shown.card   = AverageMs(s_sum.cardNs);
    s_shown.audio  = AverageMs(s_sum.audioNs);
    s_shown.render = AverageMs(Less(s_sum.frameNs, s_sum.idleNs + s_sum.swapNs));
    s_shown.swap   = AverageMs(s_sum.swapNs);
    s_shown.wait   = AverageMs(s_sum.waitNs);
    s_shown.gpuKnown = s_gpu.frames != 0;
    GetGpuMs(s_gpu, &s_shown.gpu, &s_shown.gpuPeak);
    ClearSum();
}

const char *OrDashes(char *text, size_t size, int value, const char *unit)
{
    if (value > 0)
        snprintf(text, size, "%d%s", value, unit);
    else
        snprintf(text, size, "--");
    return text;
}

int MakeLines(char lines[kMaxLines][kLineLength], const CarlNXOverlayHardware &hardware)
{
    if (s_shown.known)
        snprintf(lines[0], kLineLength, "FPS %.0f  %.1f MS  1%% LOW %.0f", s_shown.fps, s_shown.ms, s_shown.lowFps);
    else
        snprintf(lines[0], kLineLength, "FPS --  -- MS  1%% LOW --");
    if (CarlNXOverlayMode() != CARLNX_OVERLAY_DETAILS)
        return 1;

    char cpu[16], gpu[16], temp[16], ram[16];
    snprintf(lines[1], kLineLength, "GAME %.1f  STREAM %.1f  CARD %.1f  AUDIO %.1f", s_shown.game, s_shown.stream,
             s_shown.card, s_shown.audio);
    snprintf(lines[2], kLineLength, "RENDER %.1f  SWAP %.1f  WAIT %.1f  HITCHES %u", s_shown.render, s_shown.swap,
             s_shown.wait, s_hitches);
    snprintf(lines[3], kLineLength, "CPU %s  GPU %s  TEMP %s  RAM %s", OrDashes(cpu, sizeof(cpu), hardware.cpuMHz, ""),
             OrDashes(gpu, sizeof(gpu), hardware.gpuMHz, ""), OrDashes(temp, sizeof(temp), hardware.tempC, " C"),
             OrDashes(ram, sizeof(ram), (int)hardware.usedMB, " MB"));
    const unsigned samples = __atomic_load_n(&portBackSamples, __ATOMIC_RELAXED);
    if (s_shown.known && s_shown.gpuKnown)
        snprintf(lines[4], kLineLength, "GPU TIME %.1f  PEAK %.1f  MSAA %uX", s_shown.gpu, s_shown.gpuPeak, samples);
    else
        snprintf(lines[4], kLineLength, "GPU TIME --  PEAK --  MSAA %uX", samples);
    return kMaxLines;
}

CRGBA FpsColour()
{
    if (!s_shown.known)
        return CRGBA(225, 235, 235, 255);
    if (s_shown.fps >= 55.0f)
        return CRGBA(120, 230, 150, 255);
    if (s_shown.fps >= 28.0f)
        return CRGBA(250, 200, 80, 255);
    return CRGBA(250, 100, 90, 255);
}

}  // namespace

void CarlNXOverlayRestart()
{
    s_recentCount = 0;
    s_hitches     = 0;
    s_streamNs    = 0;
    s_shown.known = false;
    memset(&s_gpuLog, 0, sizeof(s_gpuLog));
    ClearSum();
}

unsigned CarlNXOverlayTakeGpu(float *averageMs, float *peakMs)
{
    const unsigned frames = s_gpuLog.frames;
    GetGpuMs(s_gpuLog, averageMs, peakMs);
    memset(&s_gpuLog, 0, sizeof(s_gpuLog));
    return frames;
}

void CarlNXOverlayAddFrame(const CarlNXOverlayFrame &frame)
{
    s_recentUs[s_recentCount % kRecentFrames] = (unsigned int)(frame.frameNs / 1000ull);
    // the modulo goes on being right when the count starts again at kRecentFrames, and it can't wrap
    if (++s_recentCount == 2u * kRecentFrames)
        s_recentCount = kRecentFrames;
    // a fade hides an interior's load: not a hitch in play
    if (frame.frameNs > kHitchNs && TheCamera.GetScreenFadeStatus() == CLEAR_SCREEN)
        s_hitches++;

    s_sum.frameNs += frame.frameNs;
    s_sum.processNs += frame.processNs;
    s_sum.cardNs += frame.cardNs;
    s_sum.audioNs += frame.audioNs;
    s_sum.waitNs += frame.waitNs;
    s_sum.swapNs += frame.swapNs;
    s_sum.idleNs += frame.idleNs;
    if (frame.gpuFrames && frame.gpuNs / frame.gpuFrames < kGpuMaxNs)
    {
        AddGpu(s_gpu, frame.gpuNs, frame.gpuFrames);
        AddGpu(s_gpuLog, frame.gpuNs, frame.gpuFrames);
    }
    s_sumStreamNs += s_streamNs;
    s_streamNs = 0;
    s_sumFrames++;
    if (s_sum.frameNs >= kReadoutNs)
        MakeReadout();
}

void CarlNXOverlayStreamBegin()
{
    s_streamNs    = 0;  // also of a frame that didn't count
    s_streamStart = 0;
    if (CarlNXOverlayMode() != CARLNX_OVERLAY_DETAILS)
        return;
    s_streamCardStart = portRateCdWait;
    s_streamStart     = PortNanoseconds();
}

void CarlNXOverlayStreamEnd()
{
    if (s_streamStart)
        s_streamNs = Less(PortNanoseconds() - s_streamStart, portRateCdWait - s_streamCardStart);  // CARD has the waits
}

float CarlNXOverlayDraw(const CarlNXOverlayHardware &hardware)
{
    char lines[kMaxLines][kLineLength];
    const int count = MakeLines(lines, hardware);

    const float scaleX = SCREEN_WIDTH / kLayoutWidth;
    const float scaleY = SCREEN_HEIGHT / kLayoutHeight;
    const float scale  = scaleX < scaleY ? scaleX : scaleY;
    const float text   = kTextHeight * scale / kCellHeight;

    CFont::SetFontStyle(FO_FONT_STYLE_STANDARD);
    CFont::SetScale(text * kWidthRatio, text);
    CFont::SetProportional(true);
    CFont::SetBackground(false, false);
    CFont::SetOrientation(FO_LEFT);
    CFont::SetWrapx(SCREEN_WIDTH);
    CFont::SetDropShadowPosition(1);
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));

    float width = 0.0f;
    for (int i = 0; i < count; i++)
    {
        const float line = CFont::GetStringWidth(lines[i], true, false);
        if (line > width)
            width = line;
    }

    // whole pixels, so the text is as sharp as it gets
    const float left   = (float)(int)(kMargin * scale);
    const float top    = (float)(int)(kMargin * scale);
    const float bottom = (float)(int)((kMargin + count * kLineHeight + kPadding) * scale);
    // the HUD draws unfiltered here, which makes letters this small ragged
    RwUInt32 filter = rwFILTERNEAREST;
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &filter);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    CSprite2d::DrawRect(CRect(left, top, (float)(int)(left + width + 2.0f * kPadding * scale), bottom),
                        CRGBA(8, 20, 26, 170));

    for (int i = 0; i < count; i++)
    {
        CFont::SetColor(i == 0 ? FpsColour() : CRGBA(225, 235, 235, 255));
        CFont::PrintString((float)(int)((kMargin + kPadding) * scale),
                           (float)(int)((kMargin + kPadding * 0.5f + i * kLineHeight) * scale), lines[i]);
    }
    CFont::RenderFontBuffer();
    CFont::SetDropShadowPosition(0);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)(size_t)filter);
    return bottom;
}

#endif
