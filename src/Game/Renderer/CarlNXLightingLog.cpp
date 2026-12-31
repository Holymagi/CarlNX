// CarlNX v1.0.1: the lighting diagnostic (CarlNXLightingLog.h). A Switch Lite's screen jumped between bright and
// yellowish, and dim, on a daytime drive. Three things can do that to the whole picture or much of it: the speed blur's
// layers, the sun's LightsMult and the colour filter. This tells which of them moved, when, and by how much in one frame.
// PortSwitchLogInfo only copies the line into the log's memory: the writer thread does the SD card's part

#include "CarlNXLightingLog.h"

#ifdef __SWITCH__

#include "../Core/Clock.h"
#include "../Core/Game.h"
#include "../Core/player.h"
#include "../Vehicles/Vehicle.h"
#include "Coronas.h"
#include "weather.h"

extern "C" {
void PortSwitchLogInfo(const char *format, ...) __attribute__((format(printf, 1, 2)));
int  CarlNXTelemetryEnabled();  // CarlNXDebugMenu.cpp
}
unsigned long long PortNanoseconds();  // osw_linux.cpp

namespace
{

const unsigned long long kMinIntervalNs = 500000000ull;   // between two lines
const unsigned long long kGapNs         = 1000000000ull;  // a menu, a dark screen or a stall: no frame to compare with
const float kLightsChange = 0.19f;  // LightsMult's whole way is 0.4 (1 to 0.6): two lines for it
const float kFilterChange = 0.1f;
const int   kMaxLines     = 1000;   // a session's
const float kMoveSpeedToKmh = 180.0f;  // metres a time step (1/50 s)

struct Range
{
    float low, high;
    void Start(float value) { low = high = value; }
    void Add(float value)
    {
        if (value < low)
            low = value;
        if (value > high)
            high = value;
    }
};

float Difference(float a, float b)
{
    return a > b ? a - b : b - a;
}

}  // namespace

void CarlNXLightingLogFrame(const CarlNXLightingFrame &frame)
{
    static bool  hasPrevious, hasLogged;
    static int   lines;
    static unsigned long long previousNs, loggedNs;
    // the frame before
    static int   previousLayers;
    static float previousFilter[3];
    // since the last line
    static int   loggedLayers, layerChanges;
    static float loggedFilter[3], filterStep;
    static Range lights;

    if (lines >= kMaxLines || !CarlNXTelemetryEnabled())
    {
        hasPrevious = false;
        return;
    }

    const unsigned long long now = PortNanoseconds();
    if (hasPrevious && now - previousNs < kGapNs)
    {
        if (frame.speedFXLayers != previousLayers)
            layerChanges++;
        for (int i = 0; i < 3; i++)
        {
            const float step = Difference(frame.filter[i], previousFilter[i]);
            if (step > filterStep)
                filterStep = step;
        }
    }
    hasPrevious    = true;
    previousNs     = now;
    previousLayers = frame.speedFXLayers;

    float filterChange = 0.0f;
    for (int i = 0; i < 3; i++)
    {
        previousFilter[i] = frame.filter[i];
        const float change = Difference(frame.filter[i], loggedFilter[i]);
        if (change > filterChange)
            filterChange = change;
    }
    if (!hasLogged)
    {
        loggedLayers = frame.speedFXLayers;
        lights.Start(CCoronas::LightsMult);
    }
    lights.Add(CCoronas::LightsMult);

    if (hasLogged)
    {
        const bool changed = layerChanges != 0 || frame.speedFXLayers != loggedLayers ||
                             lights.high - lights.low >= kLightsChange || filterChange >= kFilterChange;
        if (!changed || now - loggedNs < kMinIntervalNs)
            return;
    }

    const int kmh = FindPlayerVehicle() ? (int)(FindPlayerSpeed().Magnitude() * kMoveSpeedToKmh + 0.5f) : 0;
    PortSwitchLogInfo("[Lighting] speedfx=%d->%d (%d changes%s%s) speed=%dkm/h lights_mult=%.2f (%.2f to %.2f) "
                      "filter=%.2f/%.2f/%.2f (largest step %.3f) extra=%.2f clock=%02d:%02d weather=%d->%d (%.2f) area=%d%s",
                      loggedLayers, frame.speedFXLayers, layerChanges, frame.speedFXManual ? ", nitro" : "",
                      frame.speedFXCopied ? ", filtered copy" : "", kmh, CCoronas::LightsMult, lights.low, lights.high,
                      frame.filter[0], frame.filter[1], frame.filter[2], filterStep, frame.extraMultiplier,
                      (int)CClock::GetGameClockHours(), (int)CClock::GetGameClockMinutes(),
                      (int)CWeather::OldWeatherType, (int)CWeather::NewWeatherType, CWeather::InterpolationValue,
                      (int)CGame::currArea, ++lines == kMaxLines ? " (the last line of this session)" : "");

    hasLogged    = true;
    loggedNs     = now;
    loggedLayers = frame.speedFXLayers;
    layerChanges = 0;
    filterStep   = 0.0f;
    for (int i = 0; i < 3; i++)
        loggedFilter[i] = frame.filter[i];
    lights.Start(CCoronas::LightsMult);
}

#endif
