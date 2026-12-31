// CarlNX v1.0.1: what changes the whole screen's brightness, for carlnx.log
#pragma once

#ifdef __SWITCH__

// CPostEffects::Render's, once a drawn frame, after the speed blur
struct CarlNXLightingFrame
{
    int   speedFXLayers;    // the speed blur's quads, 0 to 5 (FX_SPEED_VARS)
    bool  speedFXManual;    // its speed was given: nitro, or test mode
    bool  speedFXCopied;    // the blur took the filtered picture (CPostEffects::SpeedFX)
    float filter[3];        // what the colour filter multiplies red, green and blue by
    float extraMultiplier;  // the filter's own, from the light the player stands in, 1 to 2
};

// writes a [Lighting] line when the blur's layers, CCoronas::LightsMult or the filter have changed enough since the last
// one, at most twice a second. Only while ShowFPS or the Debug Menu is on, as [LongFrame]
void CarlNXLightingLogFrame(const CarlNXLightingFrame &frame);

#endif
