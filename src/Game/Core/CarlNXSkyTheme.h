#pragma once
// CarlNX v1.0.1: the CARLNX sky theme, Display Setup's SKY THEME (SkyTheme in settings.ini). It gives the time cycle its
// own sky, sun, cloud and colour filter values for the cities, the countryside and the desert, by weather type and hour.
// data/timecyc.dat is only read, CTimeCycle's tables stay as they were loaded, and nothing more is drawn.
// Off, CColourSet's constructor does what it did before.

#ifdef __SWITCH__

class CColourSet;

// On and usable: it's chosen, and timecyc.dat is PC's own
extern bool carlNXSkyThemeOn;

// CTimeCycle::Initialise: before the first line, for each line of values, after the last
void CarlNXSkyThemeReadBegin();
void CarlNXSkyThemeReadLine(const char *line);
void CarlNXSkyThemeReadEnd();

// CColourSet's constructor, with the theme on: the theme's colours over the table's
void CarlNXSkyThemeApply(CColourSet *set, int hour, int weather);

// the menu
bool CarlNXSkyThemeChosen();
void CarlNXSkyThemeChoose(bool on);
bool CarlNXSkyThemeHasTimecycMod();  // a timecyc.dat that isn't PC's: its colours are kept, whatever is chosen

#endif
