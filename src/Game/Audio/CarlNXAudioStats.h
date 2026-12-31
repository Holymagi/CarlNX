// CarlNX (Switch port): what the sound effects did since the last [Audio] line of carlnx.log. Port-only code: nothing
// here is part of the original game. Everything here is the game's thread's.
#pragma once

#ifdef __SWITCH__

struct CarlNXAudioStats
{
    // the most in one frame
    int m_nSounds;  // of the sound manager's 300
    int m_nChannels;  // of its physical channels
    int m_nWanted;  // channels playing a sound whose volume, once worked out, can be heard
    int m_nAudible;  // of those, the ones whose buffer has a volume that can be heard (a fade may still hold it down)
    // the loudest sound, which every sound that isn't "unduckable" (the radio is) is turned down by
    float m_fLoudest;
    int m_nLoudestBank, m_nLoudestSlot, m_nLoudestSound;
    // the least the volumes were all scaled by, so that together they don't clip: 0 or less is silence
    float m_fScale;
    // the counts
    unsigned int m_nRefused;  // new sounds that found all 300 in use
    unsigned int m_nBadVolumes;  // volumes that weren't numbers, or were far beyond any sound's
    unsigned int m_nRainDrops;  // raindrops on vehicles, played
    unsigned int m_nRainSkipped;  // and left out: too far to be heard, or too many already
    unsigned int m_nRainRestarts;  // rain loops started again after they lost a sound
};

extern CarlNXAudioStats g_carlNXAudioStats;

// NaN, +infinity, or more than any sound has (the loudest are some 20 dB): the test is false for a NaN. One of these
// silences every sound effect, as the others are turned down by the loudest and scaled by the sum. -infinity is only
// silence (the rain's volume is 20 * log10(0) as a shower starts)
inline bool CarlNXIsBadVolume(float fVolume)
{
    return !(fVolume < 200.0f);
}

// logs the sound a bad volume came from; only the session's first ones, as it may come back every frame
void CarlNXLogBadVolume(const char *pWhere, float fVolume, int BankSlotID, int SoundID);
// writes the [Audio] line and starts over: hud.cpp's, after its [Telemetry] line
void CarlNXLogAudioStats();

#endif
