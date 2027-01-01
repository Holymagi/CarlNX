// CarlNX v1.0.1: the CARLNX sky theme (CarlNXSkyTheme.h).
//
// The colour filter is drawn over the finished frame and multiplies it, by up to 2.1 with PC's values, so most of PC's
// daytime skies pass 255 and come out pale. Here each row has the colour the screen should show, and the value the
// engine gets is that divided by the row's filter. Two rules keep the rest of the picture as it was:
// - the filter's strength (its two colours' sums) stays timecyc.dat's: only its tint is the theme's. The peds' lighting
//   (CPhysical::GetLightingFromCol) reads those sums, and the brightness of the world follows them
// - the far clip, the fog's start, the ambient light, the shadows and the water stay timecyc.dat's
// The rows go by the weather type, which already belongs to a city and blends over an hour of the game. They must not
// go by CWeather::WeatherRegion: it changes at once at a border.

#include "CarlNXSkyTheme.h"

#ifdef __SWITCH__

#include "TimeCycle.h"
#include "../Renderer/weather.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

LONG ReadRegistryValue(const char *name, void *data, DWORD *type, DWORD size);  // osw_linux.cpp: settings.ini
LONG WriteRegistryString(const char *name, const char *value);
extern "C" void PortSwitchLogInfo(const char *format, ...) __attribute__((format(printf, 1, 2)));

bool carlNXSkyThemeOn;

namespace
{

// PC v1.0's timecyc.dat as ReadLine sums it: 184 lines of numbers, whatever the spaces and comments between them
const unsigned int kPcTimecycHash = 0x08dfdc74u;
enum
{
    kTimecycLines  = NUM_TIMECYCLE_HOURS * NUM_TIMECYCLE_WEATHERS,
    kTimecycValues = 52,
    kThemeWeathers = WEATHER_UNDERWATER  // under water and the interiors' extra colours have no sky of ours
};

enum Look
{
    LOOK_LS_CLEAR,
    LOOK_LS_SMOG,
    LOOK_LS_CLOUDY,
    LOOK_SF_CLEAR,
    LOOK_SF_CLOUDY,
    LOOK_SF_RAINY,
    LOOK_SF_FOGGY,
    LOOK_LV_CLEAR,
    LOOK_LV_CLOUDY,
    LOOK_COUNTRY_CLEAR,
    LOOK_COUNTRY_CLOUDY,
    LOOK_COUNTRY_RAINY,
    LOOK_DESERT_CLEAR,
    LOOK_DESERT_SANDSTORM,
    NUM_LOOKS
};

const unsigned char kWeatherLook[kThemeWeathers] = {
    LOOK_LS_CLEAR,         // WEATHER_EXTRASUNNY_LA
    LOOK_LS_CLEAR,         // WEATHER_SUNNY_LA
    LOOK_LS_SMOG,          // WEATHER_EXTRASUNNY_SMOG_LA
    LOOK_LS_SMOG,          // WEATHER_SUNNY_SMOG_LA
    LOOK_LS_CLOUDY,        // WEATHER_CLOUDY_LA
    LOOK_SF_CLEAR,         // WEATHER_SUNNY_SF
    LOOK_SF_CLEAR,         // WEATHER_EXTRASUNNY_SF
    LOOK_SF_CLOUDY,        // WEATHER_CLOUDY_SF
    LOOK_SF_RAINY,         // WEATHER_RAINY_SF
    LOOK_SF_FOGGY,         // WEATHER_FOGGY_SF
    LOOK_LV_CLEAR,         // WEATHER_SUNNY_VEGAS
    LOOK_LV_CLEAR,         // WEATHER_EXTRASUNNY_VEGAS
    LOOK_LV_CLOUDY,        // WEATHER_CLOUDY_VEGAS
    LOOK_COUNTRY_CLEAR,    // WEATHER_EXTRASUNNY_COUNTRYSIDE
    LOOK_COUNTRY_CLEAR,    // WEATHER_SUNNY_COUNTRYSIDE
    LOOK_COUNTRY_CLOUDY,   // WEATHER_CLOUDY_COUNTRYSIDE
    LOOK_COUNTRY_RAINY,    // WEATHER_RAINY_COUNTRYSIDE
    LOOK_DESERT_CLEAR,     // WEATHER_EXTRASUNNY_DESERT
    LOOK_DESERT_CLEAR,     // WEATHER_SUNNY_DESERT
    LOOK_DESERT_SANDSTORM  // WEATHER_SANDSTORM_DESERT
};

// Colours as the screen shows them, after the filter. No channel is over 217: the sky is up to a sixth brighter with
// the sun in view (CCoronas::LightsMult) and still stays under 255.
// tint: the filter's red, green and blue shares, in any unit
struct ThemeRow
{
    unsigned char top[3];     // the sky overhead
    unsigned char bottom[3];  // the horizon, and the fog
    unsigned char tint[3];
};

// midnight, 5, 6, 7, midday, 19, 20 and 22, as timecyc.dat's
const ThemeRow kTheme[NUM_LOOKS][NUM_TIMECYCLE_HOURS] = {
    // LOOK_LS_CLEAR: cerulean over golden peach, a tangerine evening, sapphire nights
    {{{10, 14, 52}, {30, 32, 84}, {31, 33, 36}},
     {{22, 30, 82}, {92, 70, 104}, {33, 33, 34}},
     {{104, 152, 200}, {217, 168, 116}, {38, 34, 28}},
     {{124, 194, 217}, {217, 194, 148}, {38, 35, 27}},
     {{82, 158, 217}, {192, 210, 212}, {37, 35, 28}},
     {{104, 96, 160}, {217, 156, 90}, {39, 34, 27}},
     {{52, 48, 112}, {176, 96, 92}, {36, 33, 31}},
     {{16, 22, 74}, {44, 42, 102}, {32, 33, 35}}},
    // LOOK_LS_SMOG: the same under an amber haze
    {{{12, 15, 46}, {36, 34, 74}, {32, 33, 35}},
     {{28, 32, 74}, {96, 76, 96}, {33, 33, 34}},
     {{104, 138, 168}, {214, 164, 120}, {38, 34, 28}},
     {{124, 174, 190}, {214, 186, 146}, {38, 35, 27}},
     {{98, 154, 196}, {204, 198, 172}, {38, 35, 27}},
     {{116, 100, 142}, {216, 142, 76}, {39, 34, 27}},
     {{62, 52, 100}, {170, 98, 82}, {36, 33, 31}},
     {{20, 24, 66}, {50, 44, 92}, {33, 33, 34}}},
    // LOOK_LS_CLOUDY
    {{{12, 16, 34}, {28, 32, 54}, {32, 33, 35}},
     {{22, 28, 48}, {52, 52, 66}, {33, 33, 34}},
     {{70, 80, 98}, {122, 116, 114}, {34, 34, 32}},
     {{122, 138, 152}, {170, 166, 158}, {34, 34, 32}},
     {{142, 158, 172}, {186, 188, 184}, {34, 34, 32}},
     {{118, 122, 140}, {178, 156, 138}, {35, 33, 32}},
     {{62, 66, 88}, {100, 88, 94}, {34, 33, 33}},
     {{18, 22, 44}, {36, 38, 62}, {32, 33, 35}}},
    // LOOK_SF_CLEAR: cerulean over silver, a teal dusk with a pale rose horizon
    {{{6, 20, 52}, {20, 44, 84}, {31, 34, 35}},
     {{20, 34, 78}, {78, 84, 118}, {32, 33, 35}},
     {{84, 130, 182}, {198, 176, 174}, {33, 34, 33}},
     {{114, 190, 217}, {200, 214, 217}, {32, 34, 34}},
     {{88, 170, 217}, {188, 212, 217}, {33, 34, 33}},
     {{66, 106, 138}, {214, 164, 152}, {35, 33, 32}},
     {{38, 62, 102}, {132, 102, 120}, {33, 33, 34}},
     {{10, 28, 68}, {34, 56, 96}, {31, 34, 35}}},
    // LOOK_SF_CLOUDY
    {{{10, 18, 32}, {24, 34, 50}, {32, 34, 34}},
     {{18, 26, 42}, {40, 48, 64}, {32, 34, 34}},
     {{64, 80, 100}, {100, 108, 120}, {32, 34, 34}},
     {{116, 140, 160}, {156, 172, 180}, {33, 34, 33}},
     {{138, 164, 184}, {168, 186, 194}, {33, 34, 33}},
     {{98, 114, 136}, {156, 150, 156}, {33, 34, 33}},
     {{54, 66, 88}, {90, 92, 106}, {33, 33, 34}},
     {{16, 26, 46}, {34, 46, 66}, {32, 34, 34}}},
    // LOOK_SF_RAINY
    {{{10, 14, 22}, {22, 28, 38}, {32, 34, 34}},
     {{12, 17, 27}, {28, 34, 44}, {32, 34, 34}},
     {{34, 42, 54}, {56, 64, 74}, {32, 34, 34}},
     {{62, 74, 86}, {88, 98, 106}, {32, 34, 34}},
     {{96, 112, 124}, {118, 130, 138}, {33, 34, 33}},
     {{78, 90, 104}, {106, 112, 120}, {33, 34, 33}},
     {{42, 50, 64}, {72, 78, 90}, {32, 34, 34}},
     {{14, 20, 32}, {32, 40, 54}, {32, 34, 34}}},
    // LOOK_SF_FOGGY: silver and slate
    {{{14, 30, 44}, {24, 42, 56}, {32, 34, 34}},
     {{22, 34, 48}, {34, 48, 62}, {32, 34, 34}},
     {{62, 78, 94}, {78, 92, 106}, {32, 34, 34}},
     {{108, 128, 142}, {124, 140, 150}, {32, 34, 34}},
     {{164, 186, 198}, {178, 194, 200}, {33, 34, 33}},
     {{118, 132, 146}, {140, 148, 156}, {33, 34, 33}},
     {{58, 74, 90}, {72, 86, 100}, {32, 34, 34}},
     {{18, 34, 50}, {30, 48, 64}, {32, 34, 34}}},
    // LOOK_LV_CLEAR: clear gold by day, the neon's violet at night
    {{{14, 8, 40}, {62, 26, 92}, {35, 31, 34}},
     {{26, 18, 62}, {110, 62, 104}, {35, 32, 33}},
     {{94, 126, 184}, {217, 158, 108}, {37, 34, 29}},
     {{106, 180, 217}, {217, 198, 154}, {37, 35, 28}},
     {{74, 154, 217}, {198, 210, 208}, {37, 35, 28}},
     {{96, 104, 172}, {217, 162, 82}, {39, 34, 27}},
     {{58, 42, 118}, {196, 96, 84}, {37, 32, 31}},
     {{22, 12, 62}, {82, 34, 112}, {35, 31, 34}}},
    // LOOK_LV_CLOUDY
    {{{18, 18, 36}, {44, 32, 58}, {34, 32, 34}},
     {{30, 30, 48}, {68, 56, 70}, {34, 33, 33}},
     {{82, 88, 104}, {128, 118, 114}, {35, 34, 31}},
     {{128, 138, 150}, {172, 164, 152}, {35, 34, 31}},
     {{146, 156, 166}, {186, 182, 172}, {35, 34, 31}},
     {{124, 124, 138}, {184, 158, 130}, {36, 33, 31}},
     {{72, 66, 88}, {114, 90, 94}, {35, 33, 32}},
     {{24, 22, 44}, {56, 38, 70}, {34, 32, 34}}},
    // LOOK_COUNTRY_CLEAR
    {{{8, 16, 42}, {22, 36, 66}, {32, 34, 34}},
     {{20, 32, 68}, {78, 72, 92}, {33, 34, 33}},
     {{90, 134, 184}, {214, 164, 122}, {37, 34, 29}},
     {{104, 176, 212}, {206, 192, 162}, {36, 35, 29}},
     {{82, 162, 217}, {190, 211, 212}, {35, 35, 30}},
     {{98, 108, 166}, {216, 154, 92}, {38, 34, 28}},
     {{50, 56, 108}, {160, 104, 96}, {35, 33, 32}},
     {{12, 22, 58}, {36, 46, 82}, {32, 34, 34}}},
    // LOOK_COUNTRY_CLOUDY
    {{{10, 16, 28}, {22, 32, 44}, {32, 34, 34}},
     {{18, 26, 40}, {42, 48, 56}, {33, 34, 33}},
     {{62, 74, 88}, {104, 106, 106}, {33, 34, 33}},
     {{108, 126, 138}, {152, 156, 152}, {34, 34, 32}},
     {{136, 156, 168}, {178, 186, 184}, {34, 34, 32}},
     {{104, 114, 128}, {156, 146, 136}, {34, 34, 32}},
     {{52, 60, 76}, {84, 82, 88}, {33, 34, 33}},
     {{14, 22, 38}, {30, 38, 52}, {32, 34, 34}}},
    // LOOK_COUNTRY_RAINY
    {{{10, 14, 22}, {24, 28, 36}, {32, 34, 34}},
     {{14, 18, 28}, {30, 34, 42}, {33, 34, 33}},
     {{36, 44, 54}, {58, 64, 70}, {33, 34, 33}},
     {{64, 74, 84}, {90, 98, 102}, {33, 34, 33}},
     {{98, 110, 120}, {120, 130, 134}, {33, 34, 33}},
     {{80, 90, 100}, {108, 112, 116}, {33, 34, 33}},
     {{44, 50, 62}, {74, 78, 86}, {33, 34, 33}},
     {{14, 20, 30}, {34, 40, 50}, {32, 34, 34}}},
    // LOOK_DESERT_CLEAR: blue over pale sand, a red dusk
    {{{8, 8, 44}, {44, 22, 78}, {33, 32, 35}},
     {{26, 22, 66}, {120, 76, 92}, {34, 33, 33}},
     {{98, 130, 178}, {217, 162, 110}, {38, 34, 28}},
     {{118, 174, 200}, {217, 188, 138}, {38, 35, 27}},
     {{88, 156, 206}, {212, 196, 160}, {38, 35, 27}},
     {{112, 100, 152}, {217, 140, 66}, {39, 34, 27}},
     {{66, 44, 98}, {190, 86, 58}, {38, 33, 29}},
     {{14, 14, 58}, {62, 32, 90}, {34, 32, 34}}},
    // LOOK_DESERT_SANDSTORM
    {{{44, 38, 34}, {60, 50, 42}, {36, 34, 30}},
     {{70, 58, 48}, {92, 76, 60}, {36, 34, 30}},
     {{104, 86, 66}, {134, 110, 82}, {37, 34, 29}},
     {{134, 114, 86}, {166, 142, 106}, {37, 34, 29}},
     {{176, 154, 118}, {206, 182, 140}, {37, 34, 29}},
     {{140, 108, 74}, {170, 132, 88}, {38, 34, 28}},
     {{86, 64, 48}, {108, 80, 58}, {37, 34, 29}},
     {{48, 40, 36}, {64, 52, 44}, {36, 34, 30}}},
};

// The sun of the clear looks, from 6 to 20 (the other hours have none). The engine's own values: they're drawn over the
// sky as light
struct SunRow
{
    unsigned char core[3];
    unsigned char corona[3];
};
const int kFirstSunHour = 2;
const int kLastSunHour  = 6;
const SunRow kWarmSun[kLastSunHour - kFirstSunHour + 1] = {{{255, 150, 70}, {255, 120, 50}},
                                                          {{255, 200, 130}, {255, 160, 90}},
                                                          {{255, 240, 210}, {255, 225, 180}},
                                                          {{255, 150, 50}, {255, 110, 30}},
                                                          {{255, 120, 50}, {200, 70, 30}}};
const SunRow kCoolSun[kLastSunHour - kFirstSunHour + 1] = {{{255, 180, 130}, {230, 140, 100}},
                                                          {{255, 225, 190}, {240, 200, 160}},
                                                          {{255, 245, 230}, {245, 235, 215}},
                                                          {{255, 150, 120}, {230, 110, 90}},
                                                          {{230, 120, 110}, {150, 60, 60}}};

// what the engine gets, worked out from kTheme when timecyc.dat is read
struct EngineRow
{
    unsigned char top[3];
    unsigned char bottom[3];
    unsigned char lowClouds[3];
    unsigned char fluffyClouds[3];
    float         filter1[3];
    float         filter2[3];
};
EngineRow s_rows[NUM_TIMECYCLE_HOURS][kThemeWeathers];

unsigned int s_hash;
int          s_lines;
bool         s_tablesRead;
bool         s_timecycMod;
int          s_chosen = -1;  // settings.ini's, read once

void HashNumber(int value)
{
    // FNV-1a, a byte at a time
    for (int byte = 0; byte < 4; byte++)
        s_hash = (s_hash ^ (((unsigned int)value >> (byte * 8)) & 255u)) * 16777619u;
}

void WorkOutRow(EngineRow &out, const ThemeRow &row, int hour, int weather)
{
    const float sum1 = (float)CTimeCycle::m_fPostFx1Red[hour][weather] + CTimeCycle::m_fPostFx1Green[hour][weather] +
                       CTimeCycle::m_fPostFx1Blue[hour][weather];
    const float sum2 = (float)CTimeCycle::m_fPostFx2Red[hour][weather] + CTimeCycle::m_fPostFx2Green[hour][weather] +
                       CTimeCycle::m_fPostFx2Blue[hour][weather];
    const float alpha1 = CTimeCycle::m_fPostFx1Alpha[hour][weather] / (255.0f * 255.0f);
    const float alpha2 = CTimeCycle::m_fPostFx2Alpha[hour][weather] / (255.0f * 255.0f);
    const float tintSum = (float)(row.tint[0] + row.tint[1] + row.tint[2]);
    float full[3];  // the engine's value that the filter makes 255
    float cloudScale = 0.4f, fluffyScale = 0.5f;
    int c;

    for (c = 0; c < 3; c++)
    {
        const float share = row.tint[c] / tintSum;
        out.filter1[c] = sum1 * share;
        out.filter2[c] = sum2 * share;
        full[c] = 255.0f / (1.0f + out.filter1[c] * alpha1 + out.filter2[c] * alpha2);
        out.top[c]    = (unsigned char)(row.top[c] * full[c] / 255.0f + 0.5f);
        out.bottom[c] = (unsigned char)(row.bottom[c] * full[c] / 255.0f + 0.5f);
    }

    // The clouds have the horizon's colour. The low ones are light added to the sky; CClouds::RenderBottomFromHeight
    // lights the tops of the others by 2 and 20 for red and 1.5 for green and blue. One scale for the three channels
    // keeps the hue, small enough for the brightest one
    for (c = 0; c < 3; c++)
    {
        const float bottom = out.bottom[c] > 1 ? (float)out.bottom[c] : 1.0f;
        const float fluffyRoom = c == 0 ? (full[c] - 20.0f) / 2.0f : full[c] / 1.5f;
        if (cloudScale > (full[c] - bottom) / bottom)
            cloudScale = (full[c] - bottom) / bottom;
        if (fluffyScale > fluffyRoom / bottom)
            fluffyScale = fluffyRoom / bottom;
    }
    for (c = 0; c < 3; c++)
    {
        out.lowClouds[c]    = (unsigned char)(out.bottom[c] * cloudScale);
        out.fluffyClouds[c] = (unsigned char)(out.bottom[c] * fluffyScale);
    }
}

void Update()
{
    carlNXSkyThemeOn = s_tablesRead && !s_timecycMod && CarlNXSkyThemeChosen();
}

}  // namespace

void CarlNXSkyThemeReadBegin()
{
    carlNXSkyThemeOn = false;
    s_tablesRead = false;
    s_hash = 2166136261u;
    s_lines = 0;
}

void CarlNXSkyThemeReadLine(const char *line)
{
    int values = 0;
    while (values < kTimecycValues)
    {
        char *end;
        const double value = strtod(line, &end);
        if (end == line)
            break;
        // in hundredths: the file has two decimals at most
        HashNumber((int)(value * 100.0 + (value < 0.0 ? -0.5 : 0.5)));
        values++;
        line = end;
    }
    HashNumber(values);
    s_lines++;
}

void CarlNXSkyThemeReadEnd()
{
    s_timecycMod = s_lines != kTimecycLines || s_hash != kPcTimecycHash;
    if (!s_timecycMod)
    {
        for (int hour = 0; hour < NUM_TIMECYCLE_HOURS; hour++)
            for (int weather = 0; weather < kThemeWeathers; weather++)
                WorkOutRow(s_rows[hour][weather], kTheme[kWeatherLook[weather]][hour], hour, weather);
    }
    s_tablesRead = true;
    Update();
    PortSwitchLogInfo("[SkyTheme] timecyc.dat %s (%d lines, %08x): %s", s_timecycMod ? "is a mod's" : "is PC's", s_lines,
                      s_hash, carlNXSkyThemeOn ? "CARLNX" : "its own colours");
}

void CarlNXSkyThemeApply(CColourSet *set, int hour, int weather)
{
    if (weather >= kThemeWeathers)
        return;

    const EngineRow &row = s_rows[hour][weather];
    set->m_nSkyTopRed = row.top[0];
    set->m_nSkyTopGreen = row.top[1];
    set->m_nSkyTopBlue = row.top[2];
    set->m_nSkyBottomRed = row.bottom[0];
    set->m_nSkyBottomGreen = row.bottom[1];
    set->m_nSkyBottomBlue = row.bottom[2];
    set->m_nLowCloudsRed = row.lowClouds[0];
    set->m_nLowCloudsGreen = row.lowClouds[1];
    set->m_nLowCloudsBlue = row.lowClouds[2];
    set->m_nFluffyCloudsBottomRed = row.fluffyClouds[0];
    set->m_nFluffyCloudsBottomGreen = row.fluffyClouds[1];
    set->m_nFluffyCloudsBottomBlue = row.fluffyClouds[2];
    set->m_fPostFx1Red = row.filter1[0];
    set->m_fPostFx1Green = row.filter1[1];
    set->m_fPostFx1Blue = row.filter1[2];
    set->m_fPostFx2Red = row.filter2[0];
    set->m_fPostFx2Green = row.filter2[1];
    set->m_fPostFx2Blue = row.filter2[2];

    const int look = kWeatherLook[weather];
    const bool clear = look == LOOK_LS_CLEAR || look == LOOK_LS_SMOG || look == LOOK_SF_CLEAR ||
                       look == LOOK_LV_CLEAR || look == LOOK_COUNTRY_CLEAR || look == LOOK_DESERT_CLEAR;
    if (clear && hour >= kFirstSunHour && hour <= kLastSunHour)
    {
        const SunRow &sun = (look == LOOK_SF_CLEAR ? kCoolSun : kWarmSun)[hour - kFirstSunHour];
        set->m_nSunCoreRed = sun.core[0];
        set->m_nSunCoreGreen = sun.core[1];
        set->m_nSunCoreBlue = sun.core[2];
        set->m_nSunCoronaRed = sun.corona[0];
        set->m_nSunCoronaGreen = sun.corona[1];
        set->m_nSunCoronaBlue = sun.corona[2];
    }
}

bool CarlNXSkyThemeChosen()
{
    if (s_chosen < 0)
    {
        char value[16];
        DWORD type = 0;
        memset(value, 0, sizeof(value));
        s_chosen = 1;
        if (ReadRegistryValue("SkyTheme", value, &type, sizeof(value) - 1) == 0 && value[0])
            s_chosen = atoi(value) != 0;
    }
    return s_chosen != 0;
}

void CarlNXSkyThemeChoose(bool on)
{
    s_chosen = on ? 1 : 0;
    WriteRegistryString("SkyTheme", on ? "1" : "0");
    Update();
    PortSwitchLogInfo("[SkyTheme] %s", carlNXSkyThemeOn ? "CARLNX" : "timecyc.dat's own colours");
}

bool CarlNXSkyThemeHasTimecycMod()
{
    return s_timecycMod;
}

#endif
