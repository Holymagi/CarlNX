// The Linux port's platform layer: what its parts (the Win32 subset, the window, input, settings, CD stream and the
// osw.cpp replacement) share. None of it is the game's: the game sees only osw.h's and platform.h's functions, which
// osw_linux.cpp defines on top of this (docs/linux-port.md, phase 1).
#pragma once

#include <string>

// A game path (backslashes, any case) as the file on disk, resolved against the working directory (win32.cpp)
std::string ResolvePath(const char *path);

// ---- the folders (paths.cpp) ----

// The data folder: `--data <folder>` (taken out of argv), else $GTASA_DATA, else the working directory, else the one
// remembered from the last start, else (macOS) the folder the .app is in. Changes to it and checks it's the game's
// (models\gta3.img, data\gta.dat); false, with a message, if not. Called first in main.
bool PortSelectDataDirectory(int *argc, char **argv);
#ifdef __SWITCH__
// The files the game can't start without that are missing or empty in the working directory, as "a, b"; empty if none
std::string PortSwitchMissingFiles();
#endif
// The folder the port keeps its files in: $GTASA_USER_DIR, or $XDG_DATA_HOME/gtasa-pc, or ~/.local/share/gtasa-pc;
// on macOS $GTASA_USER_DIR or ~/Library/Application Support/gtasa-pc.
// It is made if missing. The game's "GTA San Andreas User Files" (saves, gta_sa.set, Gallery, User Tracks) go in it.
const char *PortUserDirectory();
// The folder the port keeps what it can make again in (the Vulkan renderer's SPIR-V and pipeline caches, #4717):
// $XDG_CACHE_HOME/gtasa-pc, or ~/.cache/gtasa-pc (macOS: ~/Library/Caches/gtasa-pc); with $GTASA_USER_DIR set, its
// cache subfolder, so a test's user folder keeps its run apart. Made if missing.
const char *PortCacheDirectory();
// The same folder as the game keeps it (InitUserDirectories): /proc/self/fd/<n> (macOS: a /tmp symlink) if its path is
// too long for the game's buffers
const char *PortGameUserDirectory();

// ---- $GTASA_PORT_RATE's counters: what the main thread waited on, in nanoseconds since the start, for the rate
// trace's long frames (osw_linux.cpp, #4681). Counted only while portRateTrace is set ----

extern bool portRateTrace;
// the render queue's thread (rq/RenderQueue.cpp's Flush and Finish)
extern unsigned long long portRateQueueWait;
extern unsigned portRateQueueFlushes, portRateQueueFinishes;
// the CD stream's reads (cdstream_linux.cpp's CdStreamSync), and the reads asked for
extern unsigned long long portRateCdWait, portRateCdBytes;
extern unsigned portRateCdReads;
unsigned long long PortNanoseconds();

// ---- the hang watchdog (hang_watchdog.cpp, #4843; docs/linux-port.md, "If the game hangs") ----

// Started by main once the folders are known: a report of every thread when the main thread has made no progress for
// $GTASA_PORT_HANG_SECONDS (10 by default, 0 only on demand), and on SIGQUIT or SIGUSR1. `describe` writes the game's
// state for it (game state, frame)
void PortHangWatchdogStart(void (*describe)(char *text, unsigned size));
// The main thread's progress: a turn of its loop (MessageLoop) or a frame shown (psCameraShowRaster)
void PortHangBeat();
// A modal wait for the user on the main thread (the selection window, a message box): true before it, false after.
// The watchdog doesn't count the time between (a window left open isn't a hang); the end counts as progress. Nests
void PortHangWaitForUser(bool waiting);
// What the calling thread is about to wait on, for the report (a constant string; `object` the semaphore, mutex or
// channel), and NULL once the wait is over
void PortWaitNote(const char *what, const void *object = 0);
// A code address as "<address> <function>+<offset>", named from the exe's symbols file or the library's (for a trace's
// caller)
void PortDescribeAddress(const void *address, char *text, unsigned size);

// A test pad file's "screenshot <file>" (window_sdl2.cpp): the next swapped frame's back buffer as a PPM. The
// renderer takes the request on its thread: true with the file's name if there is one (#4681)
bool PortTakeScreenshotRequest(char *path, unsigned size);
// A test pad file's "mode <n>" (window_sdl2.cpp): the video mode to change to, as the menu's resolution does, on the
// main thread's next turn; -1 for none (#4719)
int PortTakeTestModeRequest();

// ---- settings (settings.cpp): an ini file where osw.cpp keeps the registry's, in the user's folder ----

// HKCU\SOFTWARE\Rockstar North Ltd\GTA:San Andreas's values, as [GTA:San Andreas] in settings.ini there
bool PortSettingsGetString(const char *section, const char *name, char *value, unsigned size);
bool PortSettingsGetInt(const char *section, const char *name, int *value);
void PortSettingsSetString(const char *section, const char *name, const char *value);
void PortSettingsSetInt(const char *section, const char *name, int value);

// ---- the window (window_sdl2.cpp, or window_null.cpp for the headless build) ----

struct PortVideoMode
{
    int width, height, depth;
    bool fullScreen;
    int refreshRate;
};

enum PortEventType
{
    PORT_EVENT_NONE,
    PORT_EVENT_QUIT,          // the window was closed (WM_CLOSE)
    PORT_EVENT_FOCUS,         // down: gained (WM_ACTIVATE/WM_SETFOCUS), else lost
    PORT_EVENT_MINIMISED,     // down: minimised, else restored
    PORT_EVENT_RESIZE,        // x, y: the client area's new size (WM_SIZE)
    PORT_EVENT_KEY,           // key: an RsKeyCodes or a character, as gtaTranslateKey gives them
    PORT_EVENT_MOUSE_MOVE,    // x, y: the cursor in the client area (WM_MOUSEMOVE)
    PORT_EVENT_PADS_CHANGED,  // a pad was plugged in or unplugged (no Windows message: PC has no hot-plug, #4641)
};

struct PortEvent
{
    PortEventType type;
    bool down;
    int key;
    int x, y;
};

// The mouse as DirectInput's DIMOUSESTATE2 gives it: movement and wheel since the last call, buttons held
struct PortMouseState
{
    int dx, dy, wheel;
    unsigned char buttons[8];
};

bool PortWindowInitialise();
void PortWindowShutdown();
// The game's video modes, by width then height as a D3D9 adapter lists them: 640x480 to the desktop's size
int PortWindowGetVideoModes(PortVideoMode *modes, int maxModes);
// Shows the window in one of them, as the D3D9 device's mode change does (RwEngineSetVideoMode, RwD3D9ChangeVideoMode)
void PortWindowSetVideoMode(const PortVideoMode &mode);
// Opens the game's window (hidden until PortWindowShow); returns an opaque handle, PsGlobal's HWND
void *PortWindowCreate(const char *title, int width, int height, bool fullScreen);
void PortWindowShow();
void PortWindowDestroy();
void PortWindowSetTitle(const char *title);
bool PortWindowPollEvent(PortEvent *event);
// Reads the window system's events into SDL's queue, for PortWindowPollEvent to hand over at the next MessageLoop, if
// none were read for 100 ms: from the main thread's long stretches that PC runs without a message loop
// (the title fades, the loading screens, RenderWare's start), so the window keeps answering the compositor's pings
// (Wayland's xdg_wm_base ping, X11's _NET_WM_PING) and the desktop doesn't call it not responding (#4742). WHERE names
// the caller for $GTASA_PORT_TRACE's long gaps. Does nothing on another thread
void PortWindowKeepAlive(const char *where);
void PortWindowWarpMouse(int x, int y);
void PortWindowShowCursor(bool show);
void PortWindowGetMouseState(PortMouseState *state);
// DirectInput's exclusive mouse (DISCL_EXCLUSIVE, which PC asks for in play in a full-screen mode): relative mode, the
// cursor hidden and kept in the window; else the free cursor of the menus
void PortWindowSetRelativeMouse(bool relative);
// The game's play (osw_linux.cpp's main loop: in play, the menu not open, the window in front): relative mode too, as
// for the exclusive mouse, since PC's per-frame re-centring of the cursor can't keep it in a window on Wayland (#5357)
void PortWindowHoldMouse(bool hold);
bool PortWindowIsShiftDown(bool right);
// The keyboard layout's language, as far as its keys tell it (SDL has no layout name): what PC's psInitialize takes from
// the layout's language (GetKeyboardLayout) for the default bindings and the key names. UNKNOWN without a keyboard
enum PortKeyboardLayout
{
    PORT_LAYOUT_UNKNOWN,
    PORT_LAYOUT_OTHER,
    PORT_LAYOUT_FRENCH,
    PORT_LAYOUT_GERMAN,
    PORT_LAYOUT_ITALIAN,
    PORT_LAYOUT_SPANISH,
};
PortKeyboardLayout PortWindowKeyboardLayout();

// ---- pads (the window layer's: SDL2's game controllers and joysticks, or none headless) ----
//
// Each is shaped as a DirectInput 8 game controller (platform/dinput_port.cpp gives them to osw.cpp's pad code): the
// axes in DIJOYSTATE2's order, the buttons numbered as DirectInput numbers them, one POV hat.
enum { PORT_PAD_AXIS_X, PORT_PAD_AXIS_Y, PORT_PAD_AXIS_Z, PORT_PAD_AXIS_RX, PORT_PAD_AXIS_RY, PORT_PAD_AXIS_RZ,
       PORT_PAD_AXIS_SLIDER0, PORT_PAD_AXIS_SLIDER1, PORT_PAD_AXES };
enum { PORT_PAD_BUTTONS = 32 };

struct PortPadInfo
{
    char name[128];
    unsigned short vendor, product;
    unsigned axes;  // a bit for each PORT_PAD_AXIS_ it has
    int buttons, povs;
};

struct PortPadState
{
    int axes[PORT_PAD_AXES];                  // -32768 to 32767
    unsigned char buttons[PORT_PAD_BUTTONS];  // 0x80 held
    unsigned pov;                             // hundredths of a degree clockwise from up, or 0xffffffff centred
};

// the pads attached now, which the next calls number from 0 (DirectInput's EnumDevices): game controllers only, as
// DI8DEVCLASS_GAMECTRL gives them (not a keyboard's or mouse's HID control interface SDL lists as a joystick, #4644)
int PortPadEnumerate();
bool PortPadGetInfo(int pad, PortPadInfo *info);
// false once it has been unplugged
bool PortPadGetState(int pad, PortPadState *state);
// what the camera's raster shows when the frame ends (RwCameraShowRaster): the GL context's swap
void PortWindowSwap(bool vsync);
// The flip's own flag in play under GTA_FIXES with a frame limit above the display's refresh rate, or none
// (osw_linux.cpp's PlayFlipFlags; docs/linux-port.md, "The flip never tears"): always with rwRASTERFLIPWAITVSYNC, so
// the picture never tears. Vulkan presents MAILBOX for it where the driver has that mode, which doesn't wait for the
// refresh; every other present (Vulkan without MAILBOX, GL's swap interval, Metal's displaySyncEnabled, D3D9's
// D3DPRESENT_INTERVAL_ONE) waits for the refresh as rwRASTERFLIPWAITVSYNC asks. osw.cpp has its own copy
#define PORT_RASTERFLIPMAILBOX 0x100
// the refresh rate (Hz) of the display the window is on, as it is now (a mode change or a move to another display
// shows at the next call): 0 when it isn't known (the headless layer, a display that doesn't say)
int PortWindowRefreshRate();
// The renderer's GL ES 2.0 context on the window (24-bit depth, 8-bit stencil): false for the headless layer
bool PortWindowCreateGLContext();
// makes it current on the calling thread (RWMBR's render queue draws on its own), or no context there
void PortWindowGLMakeCurrent(bool current);
// the window's size in pixels, which the renderer scales the game's back buffer to
void PortWindowGetDrawableSize(int *width, int *height);
void *PortWindowGLGetProcAddress(const char *name);
// the Vulkan renderer's (#4687, a window made for Vulkan when the port is built with it): the instance extensions the
// window's surface needs (names NULL: their count), and the surface (a VkSurfaceKHR) on a VkInstance
bool PortWindowVulkanInstanceExtensions(unsigned *count, const char **names);
bool PortWindowCreateVulkanSurface(void *instance, void *surface);
// a device extension the window's swapchain wants when the device has it (NULL: none), and, when it was enabled, what
// the swapchain's create info chains (pNext; NULL: nothing). The clang Windows exe's: VK_EXT_full_screen_exclusive,
// its exclusive mode disallowed, so a full-screen window stays composed by DWM and screen capture sees it (#4766)
const char *PortWindowVulkanDeviceExtension();
const void *PortWindowVulkanSwapchainNext();
// $GTASA_PORT_RENDER_CHECK: makes the window and its GL context, clears and shows one frame, and returns the exit
// status (0: the context works); the headless layer fails it
int PortWindowRenderCheck();
// the same for the Vulkan backend, with $GTASA_RENDERER=vulkan in a build that has it (render_check_vulkan.cpp, #4718):
// the window's instance, the device the backend would take, a swapchain and one cleared, presented frame
int PortWindowVulkanRenderCheck();
// the same for macOS's Metal backend (render_check_metal.mm, #4680): the window's Metal layer, the system's device, one
// cleared, presented frame and a cleared texture read back
int PortWindowMetalRenderCheck();
void PortWindowMessageBox(bool error, const char *title, const char *text);
// true for the headless build: no window, no display
bool PortWindowIsHeadless();
// the display the game's window opens on and its modes are listed for (the selection window's adapter, #4686): 0 to
// PortWindowGetNumDisplays() - 1, the first by default; a display's name for the list
void PortWindowSetDisplay(int display);
int PortWindowGetNumDisplays();
void PortWindowGetDisplayName(int display, char *name, unsigned size);
// before PortWindowCreate: a window made for Vulkan rather than GL (the selected render queue backend's, #4685)
void PortWindowUseVulkan(bool vulkan);
// before PortWindowCreate: a window with a Metal layer (macOS's Metal backend, rq/metal, #4680), and the layer (a
// CAMetalLayer *, made with the window: SDL_Metal_CreateView), NULL in other windows
void PortWindowUseMetal(bool metal);
void *PortWindowMetalLayer();
// why the last PortWindowCreate failed: each of SDL's GL paths tried and its error, or SDL's
// error for a Vulkan window; "" if it didn't
const char *PortWindowLastError();

// ---- the renderer's start (stubs/render_null.cpp, #4745) ----
//
// the render queue backend that runs ("gles2", "vulkan"; "null" without the renderer), what it runs on (Vulkan's
// device and driver; GL's is the window layer's, PortDiagnosticsSetGL), and why it didn't start ("" if it did). A
// renderer that can't start is reported and the game ends: there is no fallback to another (user, 2026-12-01)
const char *PortRenderSelected();
const char *PortRenderDescription();
const char *PortRenderFailure();

// ---- start-up diagnostics (diagnostics.cpp, #4745) ----
//
// the GL context the window layer made (version, vendor, renderer, what it lacks) or why it couldn't, and whether it is
// a software renderer (llvmpipe, softpipe, swrast: no GPU driver for this build's architecture, most likely)
void PortDiagnosticsSetGL(bool software, const char *format, ...) __attribute__((format(printf, 2, 3)));
// the GL renderer's name if it renders in software, else NULL
const char *PortDiagnosticsSoftwareGL();
// the line printed at every start once the renderer started or failed (no setting needed): the build's architecture,
// SDL's version and video driver, the renderer and what it runs on or why it failed, the Vulkan loader's version
void PortDiagnosticsPrintLine();
// `gta_sa --diagnose`: the full report (the build, the environment, the libraries, libglvnd's EGL vendors, EGL's
// displays and GL ES contexts, SDL's video drivers and GL paths, the Vulkan loader, its driver files and devices) on
// stdout; the exit status
int PortDiagnose();

// ---- the start-up selection window (#4686): PC's device selection dialog (osw.cpp's DialogFunc, its resource 104),
// which the non-matching builds show on every start, with the renderer as a third choice. select_dialog_sdl2.cpp
// draws it with SDL2 before the game's window opens; the headless layer has none ----

struct PortSelectionItem
{
    char label[96];
    bool enabled;  // a renderer this build doesn't have is listed, greyed, and can't be chosen
};

struct PortSelectionDialog
{
    enum { MAX_ITEMS = 64 };
    PortSelectionItem displays[MAX_ITEMS], modes[MAX_ITEMS], renderers[8];
    // what the last start's renderer said (#4745): why it couldn't start, or a software GL; shown under the lists
    char note[256];
    int numDisplays, numModes, numRenderers;
    int display, mode, renderer;  // the selected item of each list
    // when the display changes: its modes into modes and numModes, and mode to select
    void (*listModes)(PortSelectionDialog *dialog);
};

// shows the window until OK (true) or EXIT, its close button or Escape (false); the headless layer returns true at
// once. $GTASA_PORT_SELECT: "ok" or "exit" draws it once and takes that button (tests); $GTASA_PORT_SELECT_SHOT: the
// window's pixels as a binary PPM written there before that
bool PortWindowSelectionDialog(PortSelectionDialog *dialog);

// ---- movies: osw.cpp's player (osw_linux.cpp) on DirectShow's subset (include/prerelease/dshow.h), which
// movie/dshow_ffmpeg.cpp implements on FFmpeg, or stubs/movie_null.cpp's makes no graph ----

struct RwCamera;
// the camera the movies' video window draws with: the game's (Scene.camera)
RwCamera *PortMainCamera();

#ifdef __SWITCH__
#ifndef GTASA_NRO_VERSION_STR
#ifdef GTASA_NRO_VERSION
#define GTASA_NRO_VERSION_STR GTASA_NRO_VERSION
#else
#define GTASA_NRO_VERSION_STR "1.0.0-rc2"
#endif
#endif

enum PortSwitchLogLevel
{
    SWITCH_LOG_INFO  = 0,
    SWITCH_LOG_WARN  = 1,
    SWITCH_LOG_ERROR = 2,
    SWITCH_LOG_FATAL = 3,
};

enum PortSwitchRumbleProfile
{
    SWITCH_RUMBLE_GENERIC      = 0,
    SWITCH_RUMBLE_WEAPON_LIGHT = 1,
    SWITCH_RUMBLE_WEAPON_HEAVY = 2,
    SWITCH_RUMBLE_EXPLOSION    = 3,
    SWITCH_RUMBLE_COLLISION    = 4,
    SWITCH_RUMBLE_OFFROAD      = 5,  // a kerb, a landing
    SWITCH_RUMBLE_SURFACE      = 6,  // the road under the wheels
    SWITCH_RUMBLE_MELEE        = 7,  // a blow given or taken
    SWITCH_RUMBLE_PREVIEW      = 8,  // the menu's test
};

extern "C" {
void PortSwitchLogInit();
void PortSwitchLogShutdown();
void PortSwitchLog(const char *format, ...) __attribute__((format(printf, 1, 2)));
void PortSwitchLogLevelV(int level, const char *format, ...) __attribute__((format(printf, 2, 3)));
void PortSwitchLogInfo(const char *format, ...) __attribute__((format(printf, 1, 2)));
void PortSwitchLogWarn(const char *format, ...) __attribute__((format(printf, 1, 2)));
void PortSwitchLogError(const char *format, ...) __attribute__((format(printf, 1, 2)));
void PortSwitchLogFatal(const char *format, ...) __attribute__((format(printf, 1, 2)));
void PortSwitchLogMissingFile(const char *path, int err);
bool PortSwitchLogDue(unsigned count);  // for a repeated error: true the 1st, 10th, 100th, ... time
// switch_diag.c: the log's writer thread, stderr's capture and the crash report
bool PortSwitchDiagOpen(const char *path, const char *header);
void PortSwitchDiagPush(int level, const char *line, unsigned size);
void PortSwitchDiagFlush(void);
void PortSwitchDiagLogSummary(void);  // the session's slowest SD write, for a clean shutdown
void PortSwitchDiagClose(void);
void PortSwitchDiagCaptureStderr(void);
void PortSwitchBreadcrumb(const char *what, int a, int b);  // `what` is a literal
void PortSwitchLogFingerprint(void);                        // switch_boot.c: the console or emulator it runs on
// CarlNXBenchmark.cpp's, from switch_boot.c: 1 on an emulator; "" for a firmware that isn't known; -1 for a clock that isn't
int PortSwitchGetDevice(const char **outName, const char **outFirmware);
int PortSwitchIsDocked(void);
void PortSwitchQueryClocks(int *outCpuMHz, int *outGpuMHz, int *outMemMHz);
int PortSwitchAppendReport(const char *name, const char *text);  // settings.cpp: to a file next to gta_sa.nro's data
// settings.cpp: the shaders the game has needed, by their flags, kept from one start to the next. Read gives how many;
// 0: there's no whole file. Write: 1 when it is written
int PortSwitchReadShaderList(unsigned *out, int max);
int PortSwitchWriteShaderList(const unsigned *flags, int count);
void PortSwitchKeepShaderList(void);  // osw_linux.cpp: writes that list if it has grown
int PortSwitchBuiltInShaderCount(void);  // osw_linux.cpp: how many of them every start makes, for the boot screen
// paths.cpp: the files the game can't start without, by index, and any file, for the boot screens
int PortSwitchNeededFile(int index, const char **outName);
int PortSwitchFileIsThere(const char *name);
// switch_pcb.c: the start's error screen, with its beep, until + or A. Only while there's no window, and none is made
// after it. folderMissing: the game's folder itself wasn't found
void PortSwitchShowBootError(int folderMissing);
void PortSwitchGetMemMB(double *outFreeMB, double *outUsedMB, double *outTotalMB);
int PortSwitchMemoryIsAmple(void);         // settings.cpp: a title's memory, with plenty of it free
unsigned PortSwitchStreamingBudget(void);  // settings.cpp: CStreaming's memory, in bytes
void PortSwitchRumbleInit(void);
void PortSwitchRumbleHint(int profile);
// profile -1: PortSwitchRumbleHint's. Only the generic one uses durationMs. pan: -1 left to 1 right
void PortSwitchRumbleTrigger(int profile, float intensity, int durationMs);
void PortSwitchRumbleTriggerPan(int profile, float intensity, int durationMs, float pan);
void PortSwitchRumblePreview(void);
void PortSwitchRumbleSetStrength(int percent);
void PortSwitchRumbleFeedTrain(float amount, float pan);
void PortSwitchRumbleSetContinuous(float lowAmp, float lowFreq, float highAmp, float highFreq);
void PortSwitchRumbleUpdate(int allowVibration);
void PortSwitchRumbleStop(void);
void PortSwitchRumbleMute(void);  // before the main thread loads for a while
// gyro aiming (switch_boot.c): the controller's turn since the last frame, in radians, left and up positive
void PortSwitchGyroUpdate(int wanted);
void PortSwitchGyroGetDelta(float *outYaw, float *outPitch);
void PortSwitchGyroStop(void);
int  PortSwitchIsProController(void);  // switch_boot.c: the controller in use, a Pro Controller or Joy-Con
int  PortSwitchShowCustomSplash(int splashId);
// switch_boot.c: libnx's applet messages (SDL's event pump reads them), the controllers and the system's screen for them
void PortSwitchAppletInit(void);
void PortSwitchNoteAway(void);       // the main loop was held up by a system screen, not by a stall
unsigned PortSwitchAwayCount(void);  // how often that was, HOME and sleep included, on the main thread
unsigned PortSwitchPadMask(void);    // the controllers connected: bits 0-7 players 1-8, bit 8 handheld
int PortSwitchShowControllerApplet(void);
// switch_boot.c: the game's end (osw_linux.cpp's QuitToHome). Whether it's to the HOME menu, with the process, or back to
// the homebrew menu; the last text screen, with the GL context current here; and the process's end, the log closed
int PortSwitchQuitsToHome(void);
void PortSwitchShutdownSplashGL(void *sdlWindow);
void PortSwitchQuitToHome(void) __attribute__((noreturn));
int PortSwitchSaltyNXStop(void);   // switch_saltynx.c: the overlay's block given up
// window_sdl2.cpp: pumps SDL now, so an applet message that came in the middle of a frame is known in it
void PortSwitchDrainAppletMessages(void);
void PortSwitchReopenPads(void);  // lets go of the buttons and sticks SDL keeps from a controller that's gone
void PortSwitchHoldPads(void);    // the pads read as released until every button is up
// switch_upload_pool.c: Mesa's texture upload buffers. The totals: used again, made for an upload, made for anything
// else, and the time making them took (while portRateTrace is on); then how many of those others were textures' own
// storage, and their part of the time
void PortSwitchUploadPoolLogSummary(void);  // into carlnx.log, for a clean shutdown; Close does it too
void PortSwitchUploadPoolClose(void);
void PortSwitchUploadPoolStats(unsigned *hits, unsigned *misses, unsigned *others, unsigned long long *newNs,
                               unsigned *storages, unsigned long long *storageNs);
// osw_linux.cpp: the textures made again from a deleted one of the same shape (rq/es2/RQES2Texture.cpp), and those made
// new. Totals
void PortSwitchTextureRecyclerStats(unsigned *hits, unsigned *misses);
// switch_upload_pool.c: the recycler's totals into carlnx.log, for a clean shutdown; RQES2Texture.cpp sets it
extern void (*portRqTextureRecyclerLog)(void);
// the long-frame tracer's (osw_linux.cpp): Main.cpp's Idle phases, an OpenAL call's time (dsound_openal.cpp) and the
// CD reader's pread slices (cdstream_linux.cpp)
void PortSwitchFrameMark(int phase);
void PortSwitchNoteAlCall(const char *what, unsigned long long ns);
void PortSwitchNotePread(unsigned long long ns);
}
#endif
