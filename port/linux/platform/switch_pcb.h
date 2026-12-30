// CarlNX v0.9.1: the start's text screens, in the manner of an arcade board's (switch_pcb.c): the boot check with its
// countdown, the test menu, the boot error and its beep; and the end's, the shutdown check. C only; what C++ calls of it
// is in platform.h
#pragma once

#include <stdbool.h>
#include <stdint.h>

// every screen is drawn at this size, in memory, and shown by the caller's `present`
enum { PCB_W = 1280, PCB_H = 720 };

typedef struct
{
    void (*present)(void *user, const uint32_t *pixels);  // PCB_W x PCB_H, R in the low byte
    bool (*pump)(void *user);  // the system's messages, about every 16 ms; false: the program is to close
    void *user;
} PcbHost;

typedef struct
{
    const char *version;
    const char *model;
    const char *firmware;      // "": not known
    bool        titleMode;     // title override or a forwarder, not the applet mode
    bool        rumble;        // the motors' handles were had
    int         overlay;       // PortSwitchSaltyNXState's
    int         shaders;       // built in
    const char *upscaler;      // PortUpscalerSavedName's
} PcbUnitInfo;

typedef enum
{
    PCB_BOOT_TIMEOUT,   // the countdown ran out
    PCB_BOOT_SKIPPED,   // A or +
    PCB_BOOT_TESTED,    // out of the test menu
    PCB_BOOT_CLOSED,    // the program is to close
} PcbBootResult;

// The boot check, until its countdown ends or a button ends it. L3 + R3 opens the test menu
PcbBootResult PcbRunBoot(const PcbHost *host, const PcbUnitInfo *unit);

// How each part of the game ended. Where nothing else is said, 1: well, 0: it wasn't in use, -1: it failed
typedef struct
{
    const char        *version;
    bool               toHome;         // to the HOME menu, the process with it; else to the homebrew menu
    int                rumble;
    bool               flushed;        // the log's fsync and the card's commit went well
    int                config;         // settings.ini's last write; 0: nothing was changed
    int                log;            // carlnx.log
    unsigned long long logBytes;
    int                previousLog;    // carlnx.prev.log, at the start
    int                report;         // carlnx_benchmark.txt; 0: no benchmark was run
    unsigned long long reportBytes;
    int                archives;       // closed
    int                archivesOpen;   // that couldn't be
    int                audio;
    int                audioRate;      // in Hz, as SDL opened it
    bool               renderStopped;  // the render queue's thread
    unsigned           textures;       // that still exist
    int                overlay;        // PortSwitchSaltyNXStop's
} PcbShutdownInfo;

// The shutdown check, for 2 seconds or until A or +
void PcbRunShutdown(const PcbHost *host, const PcbShutdownInfo *info);

// what a PcbShutdownInfo is filled from: settings.cpp, switch_diag.c, cdstream_linux.cpp, rwmbr_os.cpp,
// switch_upload_pool.c and switch_saltynx.c
int PortSwitchSettingsSaved(void);
int PortSwitchLogRotated(void);
int PortSwitchReportSaved(unsigned long long *outBytes);
int PortSwitchDiagSaved(unsigned long long *outBytes);
int PortSwitchArchivesClosed(int *outOpen);
int PortSwitchRenderThreadStopped(void);
unsigned PortSwitchTexturesAlive(void);
int PortSwitchSaltyNXStop(void);

// paths.cpp: the files the game can't start without, by index. 1: there, 0: missing or empty, -1: no more of them
int PortSwitchNeededFile(int index, const char **outName);
int PortSwitchFileIsThere(const char *name);
// osw_linux.cpp
int PortSwitchBuiltInShaderCount(void);
const char *PortUpscalerSavedName(void);  // the Debug Menu's upscaler as settings.ini has it, "OFF" by default
// switch_saltynx.c: 1 its block is in use, 0 not running or turned off, -1 still trying
int PortSwitchSaltyNXState(void);
