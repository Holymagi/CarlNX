// win/osw.cpp for Linux: the game's platform layer (skeleton/platform.h's ps* functions, osw.h's and win.h's), its
// entry point and its main loop, on the port's window layer (platform.h: SDL2, or headless).
//
// It follows osw.cpp's logic where that is the game's: WinMain's state machine (start-up splashes, the two movies,
// the front end, the game), psSelectDevice's choice of a video mode, MainWndProc's handling of focus, keys and the
// mouse, gtaTranslateShiftKey, InitUserDirectories' folders and CGamma. What is Windows' only has no counterpart: the
// single-instance event, sticky keys, the multi-monitor dialog, the CPU, OS, DirectX and memory checks, the code
// checksum and the DVD drive search. The movies are osw.cpp's own code (CreateVideoPlayer and the rest, the movie
// states, their pause on focus) on movie/dshow_ffmpeg.cpp's DirectShow (FFmpeg; the Switch's is
// movie/dshow_plmpeg.cpp's, on pl_mpeg). DirectInput's mouse and pads are
// osw.cpp's own code, on platform/dinput_port.cpp's DirectInput (the window layer's mouse and pads).
#include "platform.h"

#include <windows.h>
#include <d3d9.h>
#include <prerelease/dinput.h>
#include <prerelease/dshow.h>

#include <rwcore.h>
#include <rwplcore.h>

#ifndef __SWITCH__
#include <execinfo.h>
#endif
#include <math.h>
#include <signal.h>
#ifndef SA_ONSTACK
#define SA_ONSTACK 0
#endif
#ifndef SA_RESETHAND
#define SA_RESETHAND 0
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "Core/Camera.h"
#include "win/GameState.h"
#include "win/osw.h"
#include "win/win.h"
#include "skeleton/skeleton.h"
#include "skeleton/platform.h"
#include "Core/controllerconfig.h"
#include "Core/Pad.h"
#include "Core/Main.h"
#include "FrontEnd/Frontend.h"
#include "FrontEnd/CarlNXBenchmark.h"
#include "FrontEnd/CarlNXFrameOverlay.h"
#include "FrontEnd/loadingscreen.h"
#include "RwStuff/MemoryMgr.h"
#include "RwStuff/setup.h"
#include "SaveLoad/pcsave.h"
#include "Text/text.h"
#include "Core/FileMgr.h"
#include "Core/Game.h"
#include "Core/Timer.h"
#include "Control/cheat.h"
#include "Control/replay.h"
#include "Audio/AudioEngine.h"
#include "Renderer/PostEffects.h"

// ---- osw.cpp's globals that other units read (osw.h, win.h) ----

extern "C" {
char **arrayOfVideomode;
D3DGAMMARAMP gammaTable;
D3DGAMMARAMP savedGamma;
}
RwBool dontCreateVideoPlayer;
IUnknown *videoFilter;
IVideoWindow *videoWindow;
IMediaEventEx *mediaEvent;
IMediaControl *mediaControl;
IUnknown *graphBuilder;
bool8 bGammaSaved;
int32 PC_Scratch[4096];
uint32 gGameState;
psGlobalType PsGlobal;
RwUInt32 dwTotalVideoMemory = 256u << 20;  // what GetVideoModeStringArray_ weighs a mode against
RwBool bWindowActive;
RwBool bRWInitialised;
RwBool videoModeNotSelected = TRUE;
RwBool ForegroundApp = TRUE;
static RwBool windowMinimised;
static RwInt32 GcurSelVM = -1;
static RwInt32 nVideoModeListSubSystem = -1;
RwMemoryFunctions memFuncs = {CMemoryMgr::Malloc, CMemoryMgr::Free, CMemoryMgr::Realloc, CMemoryMgr::Calloc};
CGamma gamma;
CJoySticks AllValidWinJoys;
float padY1;
float padX1;
float padY2;
float padX2;

#define PSDINPUT ((LPDIRECTINPUT8A)PSGLOBAL(m_field18))
#define PSMOUSE ((LPDIRECTINPUTDEVICE8A)PSGLOBAL(m_field1c))

CGamma::CGamma() {}
CGamma::~CGamma() {}

// osw.cpp's, on the renderer's D3D9 device (stubs/render_null.cpp): the GL ES 2 renderer's takes a gamma ramp, which
// its swap applies (docs/linux-port.md#gamma); the null renderer has no device, as an adapter with no gamma caps
void CGamma::init()
{
    m_field0 = 1;
    m_field4 = 0.5f;
    m_field8 = -1000.0f;
    m_fieldc = 1000.0f;

    // PC D3D9: GetDeviceCaps' D3DCAPS2_FULLSCREENGAMMA and D3DCAPS2_CANCALIBRATEGAMMA, and RwD3D9GetCaps' DeclTypes
    // without D3DDTCAPS_DEC3N: RWMBR has no packed normals to drop
    int count = RwD3D9GetCurrentD3DDevice() != NULL ? 1 : 0;

    if (!count)
    {
        m_field0 = count;
    }
}

void CGamma::setGamma(float fGamma, bool bApply)
{
    fGamma *= 0.7f;

    if (m_field0)
    {
        m_fieldc = fGamma;

        if (fGamma != m_field8)
        {
            m_field8 = fGamma;
        }
        else if (!bApply)
        {
            return;
        }

        IDirect3DDevice9 *device = (IDirect3DDevice9 *)RwD3D9GetCurrentD3DDevice();

        if (device)
        {
            float exponent = 1.0f - fGamma + 0.2f;

            if (!bGammaSaved)
            {
                bGammaSaved = true;
                ((IDirect3DDevice9 *)RwD3D9GetCurrentD3DDevice())->GetGammaRamp(0, &savedGamma);
            }

            for (int i = 0; i < 256; i++)
            {
                WORD value = (WORD)(pow((i + 1) * (1.0f / 256.0f), exponent) * 65535.0);

                gammaTable.blue[i] = value;
                gammaTable.green[i] = value;
                gammaTable.red[i] = value;
            }

            device->SetGammaRamp(0, D3DSGR_CALIBRATE, &gammaTable);
        }
    }
}

void CJoySticks::ClearJoyInfo(int JoyNumber)
{
    JoyStickNum[JoyNumber].wDeviceID = 0;
    JoyStickNum[JoyNumber].bJoyAttachedToPort = false;
    JoyStickNum[JoyNumber].bZAxisPresent = false;
    JoyStickNum[JoyNumber].bZRotPresent = false;
}

CJoySticks::CJoySticks()
{
    for (int JoyNumber = 0; JoyNumber < 2; JoyNumber++)
        ClearJoyInfo(JoyNumber);
}

// ---- the user's folders: "GTA San Andreas User Files" is the port's user folder (paths.cpp) ----

char *InitUserDirectories()
{
    static char gUserFilesDir[256];
    static char gGalleryDir[256];
    static char gUserTracksDir[256];
    snprintf(gUserFilesDir, sizeof(gUserFilesDir), "%s", PortGameUserDirectory());
    snprintf(gGalleryDir, sizeof(gGalleryDir), "%s/Gallery", gUserFilesDir);
    snprintf(gUserTracksDir, sizeof(gUserTracksDir), "%s/User Tracks", gUserFilesDir);
    mkdir(gGalleryDir, 0755);
    mkdir(gUserTracksDir, 0755);
    return gUserFilesDir;
}

// osw.cpp's registry helpers, on settings.ini's [GTA:San Andreas] (the frame limit's FrameLimit under GTA_FIXES, #4932)
LONG ReadRegistryValue(const char *name, void *data, DWORD *type, DWORD size)
{
    if (!PortSettingsGetString("GTA:San Andreas", name, (char *)data, size))
        return -1;
    if (type)
        *type = 1;  // REG_SZ
    return 0;
}

LONG WriteRegistryString(const char *name, const char *value)
{
    PortSettingsSetString("GTA:San Andreas", name, value);
    return 0;
}

LONG WriteRegistryDword(const char *name, DWORD value)
{
    PortSettingsSetInt("GTA:San Andreas", name, (int)value);
    return 0;
}

// ---- skeleton/platform.h ----

void psWindowSetText(const RwChar *text) { PortWindowSetTitle(text); }
void psErrorMessage(const RwChar *message)
{
#ifdef __SWITCH__
    PortSwitchLogError("[RsError] %s", message ? message : "(null)");
#endif
    PortWindowMessageBox(true, RsGlobal.appName, message);
}
void psWarningMessage(const RwChar *message)
{
#ifdef __SWITCH__
    PortSwitchLogWarn("[RsWarning] %s", message ? message : "(null)");
#endif
    PortWindowMessageBox(false, RsGlobal.appName, message);
}

RwBool psCameraBeginUpdate(RwCamera *pCamera)
{
    if (!RwCameraBeginUpdate(Scene.camera)) {
        RsEventHandler(rsACTIVATE, (void *)FALSE);
        return FALSE;
    }
    return TRUE;
}

int32 GetFrameLimit();  // Frontend_PC.cpp's: the menu's frame limit, 0 uncapped (#4932)

// osw.cpp's FrameLimitInUse: the menu's frame limit, or PC's 30 at most for a replay's playback or a beat; 0 uncapped
static int32 FrameLimitInUse()
{
    int32 limit = GetFrameLimit();

    if ((limit == 0 || limit > RsGlobal.maxFPS) &&
        (CReplay::Mode == REPLAY_MODE_PLAYBACK || AudioEngine.IsBeatInfoPresent()))
        limit = RsGlobal.maxFPS;
    return limit;
}

// osw.cpp's WaitForFrameLimit (#4932, GTA_FIXES), on CLOCK_MONOTONIC: each frame starts 1000 / limit ms after the one
// before, sleeping to the last millisecond or two and spinning through those; a frame late by more than a frame
// starts the count again; uncapped, no wait
static void WaitForFrameLimit()
{
    static unsigned long long next;
    int32 limit = FrameLimitInUse();

    if (limit <= 0) {
        next = 0;
        return;
    }
    unsigned long long period = 1000000000ull / limit;
    unsigned long long now = PortNanoseconds();
#ifdef __SWITCH__
    // CarlNX v0.9.1: a late frame shortens the next one by 2 ms at most. Made up for in full, a frame 11 ms late at 30
    // fps left the next one 22 ms (45 fps, a jump the eye sees). Not made up for at all, a millisecond now and then
    // would add up and keep a game that can run at 60 fps under it
    const unsigned long long grace = 2000000ull;
    if (next == 0)
        next = now;
    else if ((long long)(now - next) > (long long)grace)
        next = now - grace;
#else
    if (next == 0 || (long long)(now - next) > (long long)period)
        next = now;
#endif
    for (;;) {
        now = PortNanoseconds();
        long long left = (long long)(next - now);
        if (left <= 0)
            break;
        if (left >= 2000000)
            usleep((useconds_t)((left - 1000000) / 1000));
    }
    next += period;
}

#ifdef __SWITCH__
bool8 GetVSyncSetting();  // Frontend_PC.cpp's: the Advanced page's VSYNC
#endif

// osw.cpp's PlayFlipFlags: the flip outside the loading screens, which never tears. PC's frame limiter had its vsync
// from the flip (rwRASTERFLIPWAITVSYNC); #4932's limit is WaitForFrameLimit's and left the flip without it, which
// tore (Vulkan's IMMEDIATE, GL's swap interval 0: the user's report, 2026-12-05). A limit at or below the display's
// refresh rate presents at the refresh (Vulkan's FIFO, GL's swap interval 1 or adaptive, Metal's displaySyncEnabled);
// one above it, or none, adds PORT_RASTERFLIPMAILBOX: Vulkan's MAILBOX where the driver has it, so the game keeps its
// limit; every other present waits for the refresh, capping it there. The refresh is the window's display's (60 when
// it isn't known). $GTASA_PORT_VSYNC: 0 is PC's flip without vsync (it tears; for a test), 1 always waits for the
// refresh, anything else (auto) chooses as above
static RwUInt32 PlayFlipFlags()
{
    static int chosen = -1;  // 0, 1, 2 (auto)
    static RwUInt32 traced = 0xffffffff;
    if (chosen < 0) {
        const char *vsync = getenv("GTASA_PORT_VSYNC");
        chosen = vsync && strcmp(vsync, "0") == 0 ? 0 : vsync && strcmp(vsync, "1") == 0 ? 1 : 2;
    }
    int32 limit = FrameLimitInUse();
    int refresh = PortWindowRefreshRate();
    if (refresh <= 0)
        refresh = 60;
    RwUInt32 flags = rwRASTERFLIPWAITVSYNC;
    if (chosen == 0)
        flags = 0;
    else if (chosen == 2 && (limit <= 0 || limit > refresh))
        flags |= PORT_RASTERFLIPMAILBOX;
#ifdef __SWITCH__
    // VSYNC off, in play only: the menus and movies have no frame limiter, and would draw hundreds of frames a second
    // for nothing but heat. The system shows whole frames either way, so nothing tears
    if (chosen != 1 && gGameState == GS_PLAYING_GAME && !FrontEndMenuManager.m_field5c && !CTimer::m_UserPause &&
        !GetVSyncSetting())
        flags = 0;
#endif
    if (flags != traced && getenv("GTASA_PORT_TRACE")) {
        const char *what = flags == 0 ? "no vsync ($GTASA_PORT_VSYNC=0)" : "vsync";
        if (flags & PORT_RASTERFLIPMAILBOX)
            what = "vsync, mailbox";
        fprintf(stderr, "port: the flip in play, frame limit %d, refresh %d Hz: %s\n", (int)limit, refresh, what);
    }
    traced = flags;
    return flags;
}

void psCameraShowRaster(RwCamera *camera)
{
    // the port's: the window system's events read at a frame's present if none were for 100 ms. PC's title fades and
    // loading screens (CLoadingScreen's, GS_START_UP's ten seconds and more at vsync) draw with no message loop, and
    // a Wayland compositor calls a window that doesn't answer its pings for a few seconds not responding (#4742);
    // what was read waits in SDL's queue for MessageLoop, as Windows' messages wait for PeekMessage
    PortWindowKeepAlive("a frame's present");
    PortHangBeat();
    // the limit is kept by WaitForFrameLimit (#4932); the loading screens wait for the refresh as on PC, and play
    // presents as PlayFlipFlags says, never tearing
    if (CLoadingScreen::IsActive())
        RwCameraShowRaster(camera, PSGLOBAL(m_field0), rwRASTERFLIPWAITVSYNC);
    else
        RwCameraShowRaster(camera, PSGLOBAL(m_field0), PlayFlipFlags());
}

RwUInt32 psTimer() { return GetTickCount(); }

// PC's (osw.cpp) reads the D3D9 front buffer into a 32-bit image. Here it's the camera raster's, through RenderWare
// (the driver's camera lock reads the back buffer, as D3D9's X8R8G8B8, #4579); the null renderer has none (NULL, as
// before: the gallery's JPegCompressScreen and RwGrabScreen need an image)
RwImage *psGrabScreen(RwCamera *camera)
{
    RwRaster *raster = camera ? RwCameraGetRaster(camera) : NULL;
    RwImage *image;

    if (raster == NULL || RwRasterGetWidth(raster) <= 0 || RwRasterGetHeight(raster) <= 0)
        return NULL;
    image = RwImageCreate(RwRasterGetWidth(raster), RwRasterGetHeight(raster), 32);
    if (image == NULL)
        return NULL;
    RwImageAllocatePixels(image);
    if (!RwImageSetFromRaster(image, raster)) {
        RwImageDestroy(image);
        return NULL;
    }
    return image;
}

void psMouseSetVisibility(RwBool visible) { PortWindowShowCursor(visible != FALSE); }

void psMouseSetPos(RwV2d *pos)
{
    PortWindowWarpMouse((int)pos->x, (int)pos->y);
    PSGLOBAL(lastMousePos).x = (RwReal)(LONG)pos->x;
    PSGLOBAL(lastMousePos).y = (RwReal)(LONG)pos->y;
}

RwChar *psPathnameCreate(const RwChar *srcBuffer)
{
    // the game's paths keep Windows' separator: the file calls resolve it (win32.cpp)
    RwChar *dstBuffer = (RwChar *)CMemoryMgr::Malloc(rwstrlen(srcBuffer) + 1, 0);
    if (dstBuffer) {
        RwChar *charToConvert;
        rwstrcpy(dstBuffer, srcBuffer);
        while ((charToConvert = rwstrchr(dstBuffer, '/')))
            *charToConvert = '\\';
    }
    return dstBuffer;
}

void psPathnameDestroy(RwChar *buffer)
{
    if (buffer)
        RwFree(buffer);
}

RwChar psPathGetSeparator() { return '\\'; }
RwMemoryFunctions *psGetMemoryFunctions() { return &memFuncs; }
RwBool psInstallFileSystem() { return TRUE; }
RwBool psNativeTextureSupport() { return RwD3D9DeviceSupportsDXTTexture(); }
void psTerminate() {}
RwBool psAlwaysOnTop(RwBool) { return TRUE; }

// InitialiseLanguage: the locale's language where Windows' gives the user's, and the keyboard layout's from its keys
static void InitialiseLanguage()
{
    const char *names[] = {getenv("LC_ALL"), getenv("LC_MESSAGES"), getenv("LANG")};
    const char *locale = "";
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (names[i] && *names[i]) {
            locale = names[i];
            break;
        }
    }
    LANGUAGE keyboard = LANGUAGE_ENGLISH;
    if (!strncmp(locale, "fr", 2))
        keyboard = LANGUAGE_FRENCH;
    else if (!strncmp(locale, "de", 2))
        keyboard = LANGUAGE_GERMAN;
    else if (!strncmp(locale, "it", 2))
        keyboard = LANGUAGE_ITALIAN;
    else if (!strncmp(locale, "es", 2))
        keyboard = LANGUAGE_SPANISH;
    // Windows' LANG_ codes, which the movies' choice reads (LANG_FRENCH 0x0c, LANG_GERMAN 0x07, else LANG_ENGLISH 9)
    FrontEndMenuManager.OS_Language = keyboard == LANGUAGE_FRENCH ? 0x0c : keyboard == LANGUAGE_GERMAN ? 0x07 : 0x09;
    // the keyboard's language, PC's from the layout (GetKeyboardLayout), not the user's language: it picks the default
    // bindings (InitDefaultControlConfiguration: Z, Q, S, D to walk on a French layout, Z and Y swapped on a German one)
    // and two key names. The locale's only when the window layer can't tell (headless); the port took the locale's
    // before, so an English desktop on an AZERTY keyboard walked with W and A, and a French one on QWERTY with Z and Q
    // (#4427)
    switch (PortWindowKeyboardLayout()) {
    case PORT_LAYOUT_FRENCH:
        FrontEndMenuManager.m_PrefsKeyboardLanguage = LANGUAGE_FRENCH;
        break;
    case PORT_LAYOUT_GERMAN:
        FrontEndMenuManager.m_PrefsKeyboardLanguage = LANGUAGE_GERMAN;
        break;
    case PORT_LAYOUT_ITALIAN:
        FrontEndMenuManager.m_PrefsKeyboardLanguage = LANGUAGE_ITALIAN;
        break;
    case PORT_LAYOUT_SPANISH:
        FrontEndMenuManager.m_PrefsKeyboardLanguage = LANGUAGE_SPANISH;
        break;
    case PORT_LAYOUT_OTHER:
        FrontEndMenuManager.m_PrefsKeyboardLanguage = LANGUAGE_ENGLISH;
        break;
    default:
        FrontEndMenuManager.m_PrefsKeyboardLanguage = keyboard;
        break;
    }
    // the locale's language when its GXT is in text\, else English (Frontend_PC.cpp's InitialiseLanguages, which also
    // lists the languages there in the language screen); PC's US exe takes Spanish or English
    InitialiseLanguages(keyboard);
    TheText.Unload(false);
    TheText.Load(false);
}

RwBool psInitialize()
{
    PsGlobal.lastMousePos.y = 0.0f;
    PsGlobal.lastMousePos.x = 0.0f;
    PsGlobal.fullScreen = FALSE;
    PsGlobal.m_field18 = NULL;
    PsGlobal.m_field1c = NULL;
    PsGlobal.m_field20 = NULL;
    PsGlobal.m_field24 = NULL;
    RsGlobal.ps = &PsGlobal;

    CFileMgr::Initialise();
    C_PcSave::SetSaveDirectory(InitUserDirectories());
    InitialiseLanguage();

    gGameState = GS_START_UP;

    FrontEndMenuManager.LoadSettings();
    TheText.Unload(false);
    return TRUE;
}

// ---- video modes ----

RwInt32 j__RwEngineGetNumVideoModes() { return RwEngineGetNumVideoModes(); }

static RwBool FreeVideoModeList()
{
    RwInt32 numModes = RwEngineGetNumVideoModes();
    if (arrayOfVideomode) {
        for (RwInt32 i = 0; i < numModes; i++)
            RwFree(arrayOfVideomode[i]);
        RwFree(arrayOfVideomode);
        arrayOfVideomode = NULL;
    }
    return TRUE;
}

extern "C" char **GetVideoModeStringArray_()
{
    RwVideoMode vm;
    if (arrayOfVideomode) {
        if (nVideoModeListSubSystem == RwEngineGetCurrentSubSystem())
            return arrayOfVideomode;
        FreeVideoModeList();
    }
    nVideoModeListSubSystem = RwEngineGetCurrentSubSystem();
    RwInt32 numModes = RwEngineGetNumVideoModes();
    arrayOfVideomode = (char **)CMemoryMgr::Calloc(numModes, sizeof(char *), 0);
    for (RwInt32 i = 0; i < numModes; i++) {
        RwEngineGetVideoModeInfo(&vm, i);
        // PC lists 4:3, 5:4 and 16:10 modes only; the port lists every full-screen mode of 640x480 and up
        if ((vm.flags & rwVIDEOMODEEXCLUSIVE) && vm.width >= 640 && vm.height >= 480) {
            char *text = (char *)CMemoryMgr::Calloc(100, 1, 0);
            arrayOfVideomode[i] = text;
            rwsprintf(text, "%lu X %lu X %lu", (unsigned long)vm.width, (unsigned long)vm.height,
                      (unsigned long)vm.depth);
        } else
            arrayOfVideomode[i] = NULL;
    }
    return arrayOfVideomode;
}

// PC's RwD3D9ChangeVideoMode resizes the window with SetWindowPos, whose WM_SIZE (sent at once) resizes the camera
// (rsCAMERASIZE) to the mode's size before SetupBackBufferVertex sizes the post effects' front buffer from it. SDL's
// resize comes at the next message loop, and never while full screen, so the camera's resize is done here, as the
// WM_SIZE would; a windowed resize event of the same size then changes nothing. Without it the front buffer kept the
// old mode's size under a larger camera (#4637)
static void SaveVideoModeSize(RwInt32 mode);  // below, with the start-up's selection

extern "C" void CSettings__SetCurrentVideoMode(RwInt32 Mode)
{
    RwD3D9ChangeVideoMode(Mode);
    SaveVideoModeSize(Mode);
    RwVideoMode vm;
    if (bRWInitialised && RwEngineGetVideoModeInfo(&vm, RwEngineGetCurrentVideoMode())) {
        RwRect rect = {0, 0, vm.width, vm.height};
        RsEventHandler(rsCAMERASIZE, &rect);
    }
    // Fix from SilentPatch (MIT, by Silent): the heat haze is set up again for the new resolution. PC sets up the post
    // effects before the screen's new size is in RsGlobal, and HeatHazeFXInit, which sizes the haze's scan and render
    // squares by the HUD scale, does nothing while the haze's type is the one it last set up, so after a change of
    // resolution the haze kept the old one's sizes. Here the size comes first and the type is forgotten
    RsGlobal.screenWidth = RwRasterGetWidth(RwCameraGetRaster(Scene.camera));
    RsGlobal.screenHeight = RwRasterGetHeight(RwCameraGetRaster(Scene.camera));
    CPostEffects::m_HeatHazeFXTypeLast = -1;
    CPostEffects::SetupBackBufferVertex();
}

RwUInt8 isCurrentModeFullscreen()
{
    RwVideoMode vm;
    RwEngineGetVideoModeInfo(&vm, GcurSelVM);
    return (vm.flags & rwVIDEOMODEEXCLUSIVE) != 0;
}

// osw.cpp's single-monitor path: the front end's resolution if it's a mode, else the first 800x600x32 one
// ---- the start-up selection window (#4686) ----
//
// PC's psSelectDevice shows its device selection dialog (resource 104) only when there's more than one adapter; the
// non-matching builds show it on every start, with the renderer as a third choice. Here it comes before the game's
// window opens, as the window is made for the renderer (GL or Vulkan): PortSelectDevice, from main. The choices are
// saved where osw.cpp keeps its registry values (settings.ini's [GTA:San Andreas]: Renderer, Display), and the mode
// is the menu's resolution (gta_sa.set's, FrontEndMenuManager.m_PrefsResolution), so the next start offers them again.

// stubs/render_null.cpp: the render queue's backends linked in (rq/RQBackend.h, #4685)
bool PortRenderBackendLinked(const char *name);
bool PortRenderBackendSelect(const char *name);

namespace {

// the renderers the Linux port offers (no D3D9: user, 2026-12-01), by the render queue backend's name
const struct
{
    const char *backend;
    const char *label;
} rendererOptions[] = {
#if defined(__APPLE__)
    // macOS: Metal's (#4680); it has no GL ES, and Vulkan only through MoltenVK
    {"metal", "Metal"},
#else
    {"gles2", "OpenGL"},
    {"vulkan", "Vulkan"},
#endif
};

const char SETTINGS_SECTION[] = "GTA:San Andreas";

// the dialog's mode, or -1 when it didn't run: psSelectDevice takes it
RwInt32 dialogMode = -1;
// psSelectDevice changed the menu's resolution to the dialog's: gta_sa.set is saved once WinMain has read the controls
// back from it, since SaveSettings writes the controls too and before that they're still the defaults
bool dialogModeToSave;

// gta_sa.set keeps the menu's resolution as PC does, as a number in the mode list (m_PrefsResolution), and that list is
// the display's: another display, another SDL or a PC's gta_sa.set (D3D9's list, with 16-bit modes) gives the number
// another size or none. PC's psSelectDevice takes the number as it is. The ports keep the mode's size beside it in
// settings.ini ([GTA:San Andreas] VideoMode, "<width>x<height>x<depth>"), written whenever a mode is set, and find the
// number again by that size: the menu's own number while it's still that size, else the size's number in this list,
// else none (800x600, as a first start). Without a saved size (no start of this build since) the number is taken as it is
const char VIDEO_MODE_SETTING[] = "VideoMode";

int SavedVideoMode(const PortVideoMode *modes, int numModes)
{
    const RwInt32 mode = FrontEndMenuManager.m_PrefsResolutionDisp;
    char saved[32] = "";
    int width, height, depth;
    if (PortSettingsGetString(SETTINGS_SECTION, VIDEO_MODE_SETTING, saved, sizeof(saved)) &&
        sscanf(saved, "%dx%dx%d", &width, &height, &depth) == 3) {
        if (mode > 0 && mode < numModes && modes[mode].width == width && modes[mode].height == height &&
            modes[mode].depth == depth)
            return mode;
        for (int i = 0; i < numModes; i++)
            if (modes[i].width == width && modes[i].height == height && modes[i].depth == depth)
                return i;
        return -1;
    }
    return mode > 0 && mode < numModes ? mode : -1;
}

// a display's modes, labelled as Resolutions (osw.cpp) labels PC's, with the menu's resolution selected (else 800x600)
void ListDialogModes(PortSelectionDialog *dialog)
{
    PortVideoMode modes[PortSelectionDialog::MAX_ITEMS];
    dialog->numModes = PortWindowGetVideoModes(modes, PortSelectionDialog::MAX_ITEMS);
    dialog->mode = 0;
    for (int i = 0; i < dialog->numModes; i++) {
        float aspect = (float)modes[i].height / modes[i].width;
        const char *kind = aspect == 0.75f || aspect == 0.8f                                 ? " (FULLSCREEN)"
                           : aspect == 0.6f || aspect == 0.625f || aspect == 0.5625f ? " (WIDESCREEN)"
                                                                                       : "";
        snprintf(dialog->modes[i].label, sizeof(dialog->modes[i].label), "%d x %d x %d%s", modes[i].width,
                 modes[i].height, modes[i].depth, kind);
        dialog->modes[i].enabled = true;
        if (modes[i].width == 800 && modes[i].height == 600 && dialog->mode == 0)
            dialog->mode = i;
    }
    const int saved = SavedVideoMode(modes, dialog->numModes);
    if (saved >= 0)
        dialog->mode = saved;
}

}  // namespace

// From main, before the game's window: the display, the mode and the renderer, from the window or (headless, one
// renderer as on macOS, or $GTASA_PORT_SELECT=skip) the saved ones. $GTASA_RENDERER names a renderer to select first
// ("gles2", "vulkan"). False for EXIT
bool PortSelectDevice()
{
    static PortSelectionDialog dialog;
    memset(&dialog, 0, sizeof(dialog));
    dialog.listModes = ListDialogModes;

    int display = 0;
    PortSettingsGetInt(SETTINGS_SECTION, "Display", &display);
    dialog.numDisplays = PortWindowGetNumDisplays();
    if (dialog.numDisplays > PortSelectionDialog::MAX_ITEMS)
        dialog.numDisplays = PortSelectionDialog::MAX_ITEMS;
    for (int i = 0; i < dialog.numDisplays; i++) {
        PortWindowGetDisplayName(i, dialog.displays[i].label, sizeof(dialog.displays[i].label));
        dialog.displays[i].enabled = true;
    }
    dialog.display = display >= 0 && display < dialog.numDisplays ? display : 0;
    PortWindowSetDisplay(dialog.display);
    ListDialogModes(&dialog);

    char saved[32] = "";
    PortSettingsGetString(SETTINGS_SECTION, "Renderer", saved, sizeof(saved));
    if (getenv("GTASA_RENDERER"))
        snprintf(saved, sizeof(saved), "%s", getenv("GTASA_RENDERER"));
    dialog.renderer = -1;
    dialog.numRenderers = sizeof(rendererOptions) / sizeof(rendererOptions[0]);
    for (int i = 0; i < dialog.numRenderers; i++) {
        PortSelectionItem &item = dialog.renderers[i];
        item.enabled = PortRenderBackendLinked(rendererOptions[i].backend);
        snprintf(item.label, sizeof(item.label), "%s%s", rendererOptions[i].label,
                 item.enabled ? "" : " (not in this build)");
        if (item.enabled && (dialog.renderer < 0 || strcmp(saved, rendererOptions[i].backend) == 0))
            dialog.renderer = i;
    }

    // what the last start's renderer said (#4745), or that it never finished starting: RendererStarting still names
    // it, so it stopped the game (a crash in its driver, say)
    PortSettingsGetString(SETTINGS_SECTION, "RendererNote", dialog.note, sizeof(dialog.note));
    char starting[32] = "";
    PortSettingsGetString(SETTINGS_SECTION, "RendererStarting", starting, sizeof(starting));
    for (int i = 0; i < dialog.numRenderers; i++)
        if (strcmp(starting, rendererOptions[i].backend) == 0)
            snprintf(dialog.note, sizeof(dialog.note), "%s stopped the game while starting (a crash in its driver?)",
                     rendererOptions[i].label);

    // a build with one renderer has nothing to choose: macOS, whose only one is Metal, starts directly (user,
    // 2026-12-04, #4682), with the choices the window would have preselected: the saved display, the menu's resolution
    // (gta_sa.set's) else 800x600, full screen on the desktop as every mode is. The menu's Display Setup still changes
    // them. Linux and Windows, with several renderers, keep the window
    const char *select = getenv("GTASA_PORT_SELECT");
    bool skip = (select && strcmp(select, "skip") == 0) || dialog.numRenderers <= 1;
#ifdef __SWITCH__
    // the Switch: no selection window (its OK takes neither touch nor pad): display 0, GL ES 2, 1280x720 (else the
    // console's native 1920x1080, else the mode already chosen)
    skip = true;
    dialog.display = 0;
    dialog.renderer = 0;  // rendererOptions[0]: "gles2", OpenGL
    {
        PortVideoMode modes[PortSelectionDialog::MAX_ITEMS];
        int numModes = PortWindowGetVideoModes(modes, PortSelectionDialog::MAX_ITEMS);
        int native = -1;
        for (int i = 0; i < numModes && i < dialog.numModes; i++) {
            if (modes[i].width == 1280 && modes[i].height == 720) {
                dialog.mode = i;
                native = -2;
                break;
            }
            if (modes[i].width == 1920 && modes[i].height == 1080 && native == -1)
                native = i;
        }
        if (native >= 0)
            dialog.mode = native;
    }
#endif
    if (!skip) {
        // the window waits for the user, which the hang watchdog doesn't count
        PortHangWaitForUser(true);
        bool chosen = PortWindowSelectionDialog(&dialog);
        PortHangWaitForUser(false);
        if (!chosen)
            return false;
    } else if (dialog.numRenderers <= 1 && getenv("GTASA_PORT_TRACE")) {
        fprintf(stderr, "selection: one renderer, no window\n");
    }

    PortSettingsSetInt(SETTINGS_SECTION, "Display", dialog.display);
    PortWindowSetDisplay(dialog.display);
    dialogMode = dialog.numModes > 0 ? dialog.mode : -1;
    if (dialog.renderer >= 0) {
        PortSettingsSetString(SETTINGS_SECTION, "Renderer", rendererOptions[dialog.renderer].backend);
        PortRenderBackendSelect(rendererOptions[dialog.renderer].backend);
    }
    // until the renderer started or said why not (PortRendererStarted, PortRendererStartFailed)
    PortSettingsSetString(SETTINGS_SECTION, "RendererStarting", PortRenderSelected());
    if (getenv("GTASA_PORT_TRACE"))
        fprintf(stderr, "selection: display %d, mode %d, renderer %s\n", dialog.display, dialogMode,
                dialog.renderer >= 0 ? rendererOptions[dialog.renderer].backend : "none");
    return true;
}

// ---- the renderer's start, said (#4745) ----

// The renderer didn't start: what failed, on stderr and in a message box (no black window), with the diagnostics line;
// the game then ends. No other renderer is taken in its place (user, 2026-12-01): the reason is kept for the next
// start's selection window (settings.ini's RendererNote), where the saved renderer stays chosen and the player picks
static void PortRendererStartFailed(const char *why)
{
    PortDiagnosticsPrintLine();
    const char *renderer = strcmp(PortRenderSelected(), "vulkan") == 0  ? "Vulkan"
                           : strcmp(PortRenderSelected(), "metal") == 0 ? "Metal"
                                                                        : "OpenGL";
    char note[256];
    snprintf(note, sizeof(note), "%s didn't start: %s", renderer, why && *why ? why : "(no reason given)");
#ifdef __SWITCH__
    PortSwitchLogFatal("[Renderer] %s", note);
#endif
    PortSettingsSetString(SETTINGS_SECTION, "RendererNote", note);
    PortSettingsSetString(SETTINGS_SECTION, "RendererStarting", "");
    char text[2048];
    snprintf(text, sizeof(text),
             "The %s renderer could not start.\n\n%s\n\nThe graphics drivers for this %d-bit build may be missing "
             "(docs/linux-port.md, Troubleshooting). `gta_sa --diagnose` prints a full report of the system's OpenGL "
             "and Vulkan.",
             renderer, why && *why ? why : "(no reason given)", (int)sizeof(void *) * 8);
    PortWindowMessageBox(true, "GTA: San Andreas", text);
}

// The renderer started: the diagnostics line, and what the selection window says next time (settings.ini's
// RendererNote): that GL ran in software; nothing once the chosen one runs on a GPU
static void PortRendererStarted()
{
    PortDiagnosticsPrintLine();
    char note[256] = "";
    if (strcmp(PortRenderSelected(), "gles2") == 0 && PortDiagnosticsSoftwareGL())
        snprintf(note, sizeof(note), "OpenGL ran in software (%s): no GPU driver?", PortDiagnosticsSoftwareGL());
    PortSettingsSetString(SETTINGS_SECTION, "RendererNote", note);
    PortSettingsSetString(SETTINGS_SECTION, "RendererStarting", "");
}

// the mode's size beside gta_sa.set's number for it (SavedVideoMode)
static void SaveVideoModeSize(RwInt32 mode)
{
    RwVideoMode vm;
    if (mode < 0 || mode >= RwEngineGetNumVideoModes() || !RwEngineGetVideoModeInfo(&vm, mode))
        return;
    char size[32];
    snprintf(size, sizeof(size), "%dx%dx%d", vm.width, vm.height, vm.depth);
    PortSettingsSetString(SETTINGS_SECTION, VIDEO_MODE_SETTING, size);
}

RwBool psSelectDevice()
{
    RwVideoMode vm;
    if (!RwEngineGetNumSubSystems() || !RwEngineSetSubSystem(RwEngineGetCurrentSubSystem()))
        return FALSE;

    char **modes = GetVideoModeStringArray_();
    RwInt32 numModes = RwEngineGetNumVideoModes();
    if (dialogMode >= 0 && dialogMode < numModes) {
        // the selection window's (#4686), which the menu's resolution then keeps (gta_sa.set)
        GcurSelVM = dialogMode;
        if (FrontEndMenuManager.m_PrefsResolution != dialogMode || FrontEndMenuManager.m_PrefsResolutionDisp != dialogMode) {
            FrontEndMenuManager.m_PrefsResolution = FrontEndMenuManager.m_PrefsResolutionDisp = dialogMode;
            dialogModeToSave = true;
        }
    } else if (FrontEndMenuManager.m_PrefsResolutionDisp > 0 && FrontEndMenuManager.m_PrefsResolutionDisp < numModes &&
        modes[FrontEndMenuManager.m_PrefsResolutionDisp]) {
        FrontEndMenuManager.m_PrefsResolution = FrontEndMenuManager.m_PrefsResolutionDisp;
        GcurSelVM = FrontEndMenuManager.m_PrefsResolutionDisp;
    } else {
        GcurSelVM = -1;
        for (RwInt32 i = 0; i < numModes && GcurSelVM < 0; i++) {
            RwEngineGetVideoModeInfo(&vm, i);
            if (vm.width == 800 && vm.height == 600 && vm.depth == 32 && (vm.flags & rwVIDEOMODEEXCLUSIVE))
                GcurSelVM = i;
        }
        if (GcurSelVM < 0) {
            PortWindowMessageBox(true, "GTA: San Andreas", "Cannot find 800x600x32 video mode");
            return FALSE;
        }
    }
    RwEngineGetVideoModeInfo(&vm, GcurSelVM);
    FrontEndMenuManager.CurrentOption = 0;
    if (!RwEngineSetVideoMode(GcurSelVM))
        return FALSE;
    SaveVideoModeSize(GcurSelVM);
    if (vm.flags & rwVIDEOMODEEXCLUSIVE) {
        RsGlobal.screenWidth = vm.width;
        RsGlobal.screenHeight = vm.height;
        PSGLOBAL(fullScreen) = TRUE;
    }
    RwD3D9EngineSetMultiSamplingLevels(FrontEndMenuManager.m_PrefsAntiAliasing);
    return TRUE;
}

// ---- the movies: osw.cpp's player as it is, on movie/dshow_ffmpeg.cpp's DirectShow ----

RwCamera *PortMainCamera() { return Scene.camera; }

void videoPlayerWaitState(OAFilterState state)
{
    OAFilterState current;

    do
    {
        mediaControl->GetState(10, &current);
    } while (state != current);
}

HRESULT videoPlayerEvent()
{
    long code;
    LONG_PTR param1;
    LONG_PTR param2;
    HRESULT hr = S_OK;

    while (SUCCEEDED(mediaEvent->GetEvent(&code, &param1, &param2, 0)))
    {
        hr = mediaEvent->FreeEventParams(code, param1, param2);

        if (code == EC_COMPLETE)
        {
            switch (gGameState)
            {
            case GS_LOGO_MPEG:
                gGameState = GS_INIT_INTRO_MPEG;
                break;

            case GS_INTRO_MPEG:
                gGameState = GS_INIT_ONCE;
                break;
            }

            mediaEvent->SetNotifyWindow(NULL, 0, 0);
        }
    }

    return hr;
}

HRESULT videoPlayerShow()
{
    RECT rect;
    HRESULT hr;

    GetClientRect((HWND)PSGLOBAL(m_field0), &rect);

    hr = videoWindow->SetWindowPosition(rect.left, rect.top, rect.right, rect.bottom);

    if (SUCCEEDED(hr))
    {
        hr = videoWindow->put_MessageDrain((OAHWND)PSGLOBAL(m_field0));
        SetFocus((HWND)PSGLOBAL(m_field0));
    }

    return hr;
}

void ReleaseVideoPlayer()
{
    if (mediaEvent)
    {
        mediaEvent->Release();
    }

    mediaEvent = NULL;

    if (videoFilter)
    {
        videoFilter->Release();
    }

    videoFilter = NULL;

    if (mediaControl)
    {
        mediaControl->Release();
    }

    mediaControl = NULL;

    if (videoWindow)
    {
        videoWindow->Release();
    }

    videoWindow = NULL;

    if (graphBuilder)
    {
        graphBuilder->Release();
    }

    graphBuilder = NULL;
}

void StopVideoPlayer()
{
    if (mediaControl)
    {
        mediaControl->Stop();
    }

    ReleaseVideoPlayer();
}

// whether a movie the title sequence asks for is there (GTA_FIXES: the localised titles, below)
static bool IntroMovieExists(const char *file)
{
    FILE *f = fopen(file, "rb");
    if (!f)
        return false;
    fclose(f);
    return true;
}

void CreateVideoPlayer(int cmdShow, const char *file)
{
    WCHAR wideFile[256];
    HRESULT hr;

    UpdateWindow((HWND)PSGLOBAL(m_field0));

    MultiByteToWideChar(CP_ACP, 0, file, -1, wideFile, 255);

    hr = CoInitialize(NULL);

    if (FAILED(hr))
    {
        return;
    }

    hr = CoCreateInstance(CLSID_FilterGraph, NULL, CLSCTX_INPROC, IID_IGraphBuilder, (void **)&graphBuilder);

    if (FAILED(hr))
    {
        return;
    }

    // osw.cpp calls RenderFile through a slot table of its own (IGraphBuilderSlots), for the original's vtable offset
    hr = ((IGraphBuilder *)graphBuilder)->RenderFile(wideFile, NULL);

    if (FAILED(hr))
    {
        return;
    }

    hr = graphBuilder->QueryInterface(IID_IMediaControl, (void **)&mediaControl);

    if (FAILED(hr))
    {
        return;
    }

    hr = graphBuilder->QueryInterface(IID_IMediaEventEx, (void **)&mediaEvent);

    if (FAILED(hr))
    {
        return;
    }

    hr = graphBuilder->QueryInterface(IID_IMediaSeeking, (void **)&videoFilter);

    if (FAILED(hr))
    {
        return;
    }

    hr = graphBuilder->QueryInterface(IID_IVideoWindow, (void **)&videoWindow);

    if (FAILED(hr))
    {
        return;
    }

    hr = videoWindow->put_Owner((OAHWND)PSGLOBAL(m_field0));

    if (FAILED(hr))
    {
        return;
    }

    hr = videoWindow->put_WindowStyle(WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN);

    if (FAILED(hr))
    {
        return;
    }

    hr = mediaEvent->SetNotifyWindow((OAHWND)PSGLOBAL(m_field0), WM_USER + 13, 0);

    if (FAILED(hr))
    {
        return;
    }

    videoPlayerShow();

    hr = mediaControl->Run();

    if (FAILED(hr))
    {
        return;
    }

    SetFocus((HWND)PSGLOBAL(m_field0));
}

// user32's window calls the player makes: the window layer's window is the screen, and has the focus while it plays
extern "C" BOOL WINAPI UpdateWindow(HWND) { return TRUE; }

extern "C" BOOL WINAPI GetClientRect(HWND, LPRECT rect)
{
    rect->left = 0;
    rect->top = 0;
    PortWindowGetDrawableSize((int *)&rect->right, (int *)&rect->bottom);
    return TRUE;
}

extern "C" HWND WINAPI SetFocus(HWND window) { return window; }

#ifdef __SWITCH__
// The movies' skip (CarlNX v0.7.0). PC's test is of buttons that are down, so one press skipped both movies. Here a
// press counts only after every button and finger has been up for a moment, and that starts afresh with each movie and
// when the HOME menu or sleep is left: what was held or tapped there skips nothing. The sticks don't skip (they
// drift). The touchscreen is read as it is, not through CarlNXTouch.cpp's click, whose own latch knows no focus
extern "C" int PortSwitchTouchPoll(int *outIds, int *outX, int *outY, int maxPoints);  // switch_boot.c

static bool movieSkipArmed;
static unsigned long long movieSkipUpSince;  // everything up since then; 0: not yet
static unsigned long long movieSkipLastLook;

static void SwitchMovieSkipReset()
{
    movieSkipArmed = false;
    movieSkipUpSince = 0;
}

static bool SwitchMovieSkipPressed()
{
    const unsigned long long UP_NS = 150000000ull, AWAY_NS = 500000000ull;
    const unsigned long long now = PortNanoseconds();
    // a gap with no focus event (sleep) is as a return to the game
    if (now - movieSkipLastLook > AWAY_NS)
        SwitchMovieSkipReset();
    movieSkipLastLook = now;

    const CControllerState &pad = CPad::GetPad(0)->NewState;
    int id, x, y;
    const char *what = NULL;
    if (PortSwitchTouchPoll(&id, &x, &y, 1) > 0)
        what = "touch";
    else if (pad.DPadUp || pad.DPadDown || pad.DPadLeft || pad.DPadRight || pad.ButtonTriangle || pad.ButtonCross ||
             pad.ButtonCircle || pad.ButtonSquare || pad.Start || pad.Select || pad.LeftShoulder1 ||
             pad.LeftShoulder2 || pad.RightShoulder1 || pad.RightShoulder2 || pad.ShockButtonL || pad.ShockButtonR)
        what = "button";
    for (int i = 0; !what && i < JOYBUTTON_SIXTEEN; i++)
        if (ControlsManager.m_NewJoyState.rgbButtons[i] & 0x80)
            what = "button";

    if (!movieSkipArmed) {
        if (what)
            movieSkipUpSince = 0;
        else if (!movieSkipUpSince)
            movieSkipUpSince = now;
        else if (now - movieSkipUpSince >= UP_NS)
            movieSkipArmed = true;
        return false;
    }
    if (!what)
        return false;
    SwitchMovieSkipReset();
    PortSwitchLogInfo("[Movie] skipped (%s)", what);
    return true;
}
#endif

// MainWndProc's WM_ACTIVATEAPP, its movie part: a movie pauses while the window is away and plays on when it's back;
// going away while full screen at start-up means no movies
static void ActivateMovie(bool active)
{
#ifdef __SWITCH__
    SwitchMovieSkipReset();
#endif
    switch (gGameState)
    {
    case GS_START_UP:
        if (!active && PSGLOBAL(fullScreen))
        {
            dontCreateVideoPlayer = TRUE;
        }

        break;

    case GS_LOGO_MPEG:
    case GS_INTRO_MPEG:
    {
        OAFilterState state;

        // the port's: osw.cpp asks a graph that couldn't be made (mediaControl NULL) too
        if (!mediaControl)
        {
            break;
        }

        mediaControl->GetState(10, &state);

        if (!active)
        {
            if (state == 2 && mediaControl)
            {
                if (mediaControl->Pause())
                {
                    OutputDebugStringA("Failed to pause the MPEG");
                }
                else
                {
                    videoPlayerWaitState(1);
                }
            }
        }
        else
        {
            videoPlayerShow();

            if (state != 2 && mediaControl)
            {
                if (mediaControl->Run())
                {
                    OutputDebugStringA("Failed to run the MPEG");
                }
                else
                {
                    videoPlayerWaitState(2);
                    SetFocus((HWND)PSGLOBAL(m_field0));
                }
            }
        }

        break;
    }
    }
}

// ---- focus, input ----

bool IsForeground() { return ForegroundApp != FALSE; }
bool isForegroundWindow() { return ForegroundApp != FALSE; }

// ---- DirectInput: osw.cpp's, as it is, on platform/dinput_port.cpp ----

HRESULT unused_DiCreate8()
{
    HRESULT hr;

    if (!PSGLOBAL(m_field18))
    {
        hr = DirectInput8Create(NULL, DIRECTINPUT_VERSION, IID_IDirectInput8A, &PSGLOBAL(m_field18), NULL);

        if (FAILED(hr))
        {
            return hr;
        }
    }

    return S_OK;
}

long DInput_InitMouseDevice(bool exclusive)
{
    HRESULT hr;
    DWORD flags;

    if (exclusive)
    {
        flags = DISCL_FOREGROUND | DISCL_EXCLUSIVE;
    }
    else
    {
        flags = DISCL_FOREGROUND | DISCL_NONEXCLUSIVE;
    }

    hr = PSDINPUT->CreateDevice(GUID_SysMouse, (LPDIRECTINPUTDEVICE8A *)&PSGLOBAL(m_field1c), NULL);

    if (FAILED(hr))
    {
        return hr;
    }

    hr = PSMOUSE->SetDataFormat(&c_dfDIMouse2);

    if (FAILED(hr))
    {
        return hr;
    }

    hr = PSMOUSE->SetCooperativeLevel((HWND)PSGLOBAL(m_field0), flags);

    if (FAILED(hr))
    {
        return hr;
    }

    PSMOUSE->Acquire();

    return S_OK;
}

#ifdef __SWITCH__
extern "C" void PortSwitchGetAnalogTriggers(int index, int *outZL, int *outZR);
extern "C" int CarlNXShouldApplySwitchVehicleTriggers(int padID);
extern "C" int CarlNXGetSwitchControlLayout(void);
extern "C" void CarlNXSetSwitchControlLayout(int layout);
extern "C" int CarlNXGetButtonForAction(int action);  // ControllerConfig.cpp: the player's remapping
extern "C" int CarlNXButtonMapParse(int layout, int context, const char *text);
extern "C" int CarlNXCheatKeyboardPending(void);  // CarlNXDebugMenu.cpp
extern "C" int CarlNXCheatKeyboardRun(void);

static int s_switchStickDeadzonePct = 14;

extern "C" int CarlNXGetSwitchStickDeadzonePercent(void)
{
    return s_switchStickDeadzonePct;
}

extern "C" void CarlNXSetSwitchStickDeadzonePercent(int pct)
{
    if (pct < 6)
        pct = 6;
    if (pct > 30)
        pct = 30;
    s_switchStickDeadzonePct = pct;
}

// ---- gyro aiming (settings.ini's GyroAim, GyroSensitivity and GyroInvertY; switch_boot.c reads the sensor) ----
static int s_switchGyroAim = 0;
static int s_switchGyroSensitivityPct = 100;
static int s_switchGyroInvertY = 0;

extern "C" int CarlNXGetSwitchGyroAim(void) { return s_switchGyroAim; }
extern "C" void CarlNXSetSwitchGyroAim(int on) { s_switchGyroAim = on != 0 ? 1 : 0; }
extern "C" int CarlNXGetSwitchGyroSensitivityPercent(void) { return s_switchGyroSensitivityPct; }
extern "C" int CarlNXGetSwitchGyroInvertY(void) { return s_switchGyroInvertY; }
extern "C" void CarlNXSetSwitchGyroInvertY(int on) { s_switchGyroInvertY = on != 0 ? 1 : 0; }

extern "C" void CarlNXSetSwitchGyroSensitivityPercent(int pct)
{
    if (pct < 50)
        pct = 50;
    if (pct > 300)
        pct = 300;
    s_switchGyroSensitivityPct = pct;
}

// An aim camera's turn this frame (Camera.cpp), for its field of view: at 100% and the usual one, the controller's own
// turn. False, and no turn, when there's none
extern "C" int CarlNXGyroAimTurn(float fov, float *outBeta, float *outAlpha)
{
    float yaw = 0.0f, pitch = 0.0f;
    if (s_switchGyroAim)
        PortSwitchGyroGetDelta(&yaw, &pitch);
    const float scale = (float)s_switchGyroSensitivityPct * 0.01f * (fov / DEFAULT_FOV);
    *outBeta = yaw * scale;
    *outAlpha = (s_switchGyroInvertY ? -pitch : pitch) * scale;
    return yaw != 0.0f || pitch != 0.0f;
}

// ---- the Controller Setup screen (v0.9.0; settings.ini's ControllerType, CameraSensitivity,
// AimSensitivity and VibrationStrength) ----
static int s_switchControllerType = 0;  // 0 AUTO, 1 JOY-CON, 2 PRO CONTROLLER: what the menus show, not what's read
static int s_switchCameraSensitivityPct = 100;
static int s_switchAimSensitivityPct = 100;
static int s_switchVibrationStrengthPct = 75;

static int ClampSwitchSensitivity(int pct)
{
    return pct < 50 ? 50 : pct > 200 ? 200 : pct;
}

extern "C" int CarlNXGetSwitchControllerType(void) { return s_switchControllerType; }
extern "C" void CarlNXSetSwitchControllerType(int type) { s_switchControllerType = type >= 0 && type <= 2 ? type : 0; }

// the controller the menus show: with AUTO, the one in use now
extern "C" int CarlNXSwitchShowsProController(void)
{
    if (s_switchControllerType == 0)
        return PortSwitchIsProController();
    return s_switchControllerType == 2 ? 1 : 0;
}

// The right stick's turn of the camera on foot and in vehicles, and of the aiming and scope cameras (Camera.cpp). At
// 100% they are the game's own
extern "C" int CarlNXGetSwitchCameraSensitivityPercent(void) { return s_switchCameraSensitivityPct; }
extern "C" void CarlNXSetSwitchCameraSensitivityPercent(int pct) { s_switchCameraSensitivityPct = ClampSwitchSensitivity(pct); }
extern "C" int CarlNXGetSwitchAimSensitivityPercent(void) { return s_switchAimSensitivityPct; }
extern "C" void CarlNXSetSwitchAimSensitivityPercent(int pct) { s_switchAimSensitivityPct = ClampSwitchSensitivity(pct); }

// 50, 75 or 100: LOW, NORMAL, STRONG
extern "C" int CarlNXGetSwitchVibrationStrengthPercent(void) { return s_switchVibrationStrengthPct; }
extern "C" void CarlNXSetSwitchVibrationStrengthPercent(int pct)
{
    s_switchVibrationStrengthPct = pct < 63 ? 50 : pct < 88 ? 75 : 100;
    PortSwitchRumbleSetStrength(s_switchVibrationStrengthPct);
}

static void RescaleSwitchStickRadial2D(float rawX, float rawY, float dzInner, float dzOuter,
                                       float curveWeight, float *outX, float *outY)
{
    *outX = 0.0f;
    *outY = 0.0f;
    float r = sqrtf(rawX * rawX + rawY * rawY);
    if (r <= dzInner || r < 0.0001f)
        return;
    float span = dzOuter - dzInner;
    if (span < 0.05f)
        span = 0.05f;
    float t = (r - dzInner) / span;
    if (t > 1.0f)
        t = 1.0f;
    // Blended linear-quadratic response: smooth precision near center without deadzone jump
    float mag = (1.0f - curveWeight) * t + curveWeight * (t * t);
    float scale = mag / r;
    *outX = rawX * scale;
    *outY = rawY * scale;
    if (*outX > 1.0f)
        *outX = 1.0f;
    else if (*outX < -1.0f)
        *outX = -1.0f;
    if (*outY > 1.0f)
        *outY = 1.0f;
    else if (*outY < -1.0f)
        *outY = -1.0f;
}

static Int16 FloatToSwitchStickAxis(float v)
{
    if (v == 0.0f)
        return 0;
    float scaled = v * PAD_STICK_RANGE;
    int rounded = (int)(scaled >= 0.0f ? (scaled + 0.5f) : (scaled - 0.5f));
    if (rounded > PAD_STICK_MAX)
        rounded = PAD_STICK_MAX;
    else if (rounded < -PAD_STICK_MAX)
        rounded = -PAD_STICK_MAX;
    if (rounded == 0)
        rounded = v > 0.0f ? 1 : -1;
    return (Int16)rounded;
}
#endif

int CapturePad(unsigned int padID)
{
    DIJOYSTATE2 state;
    LPDIRECTINPUTDEVICE8A *pad = NULL;
    HRESULT hr;

    if (padID == 0)
    {
        pad = (LPDIRECTINPUTDEVICE8A *)&PSGLOBAL(m_field20);
    }
    else if (padID == 1)
    {
        pad = (LPDIRECTINPUTDEVICE8A *)&PSGLOBAL(m_field24);
    }

    if (!*pad)
    {
        return 0;
    }

    hr = (*pad)->Poll();

    if (FAILED(hr))
    {
        hr = (*pad)->Acquire();

        while (hr == DIERR_INPUTLOST)
        {
            hr = (*pad)->Acquire();
        }

        if (FAILED(hr))
        {
            return hr;
        }

        hr = (*pad)->Poll();

        if (FAILED(hr))
        {
            return hr;
        }
    }

    hr = (*pad)->GetDeviceState(sizeof(DIJOYSTATE2), &state);

    if (FAILED(hr))
    {
        return hr;
    }

    if (ControlsManager.m_bJoyJustInitialised == true)
    {
        ControlsManager.m_OldJoyState = state;
        ControlsManager.m_NewJoyState = state;
        ControlsManager.m_bJoyJustInitialised = false;
    }
    else
    {
        ControlsManager.m_OldJoyState = ControlsManager.m_NewJoyState;
        ControlsManager.m_NewJoyState = state;
    }

    RsPadEventHandler(rsPADBUTTONUP, &padID);

    if (*pad)
    {
        padX1 = state.lX * 0.0005f;
        padY1 = state.lY * 0.0005f;

        DWORD pov = state.rgdwPOV[0];

        if (LOWORD(pov) != 0xffff)
        {
            float degrees = pov * 0.01f;
            float angle = degrees * 0.017453292f;

            padX1 = sinf(angle);
            padY1 = cosf(angle) * -1.0f;
        }

        if (AllValidWinJoys.JoyStickNum[padID].bZRotPresent && AllValidWinJoys.JoyStickNum[padID].bZAxisPresent)
        {
            padX2 = state.lZ * 0.0005f;
            padY2 = state.lRz * 0.0005f;
        }
    }

    padID = CPad::GetMapPadOneToPadTwo() != 0;

    RsPadEventHandler(rsPADBUTTONUP, &padID);
    RsPadEventHandler(rsPADBUTTONDOWN, &padID);

    padID = CPad::GetMapPadOneToPadTwo() != 0;

    CPad *pPad = CPad::GetPad(padID);

#ifdef __SWITCH__
    {
        const float dzInner = (float)s_switchStickDeadzonePct * 0.01f;
        const float dzOuter = 0.96f;
        float lx = 0.0f, ly = 0.0f;
        float rx = 0.0f, ry = 0.0f;
        // Left stick: 0.25 quadratic blend widens short-throw Joy-Con slow-walk & fine steering range.
        // Right stick: 0.15 light blend avoids compounding Camera.cpp's internal |s|*s aiming curve.
        RescaleSwitchStickRadial2D(padX1, padY1, dzInner, dzOuter, 0.25f, &lx, &ly);
        RescaleSwitchStickRadial2D(padX2, padY2, dzInner, dzOuter, 0.15f, &rx, &ry);

        if (lx != 0.0f) {
            if (FrontEndMenuManager.m_PrefsJoyLeftXInvert)
                lx = -lx;
            if (!FrontEndMenuManager.m_PrefsJoyLeftAxisInvert)
                pPad->PCTempJoyState.LeftStickX = FloatToSwitchStickAxis(lx);
            else
                pPad->PCTempJoyState.LeftStickY = FloatToSwitchStickAxis(lx);
        }
        if (ly != 0.0f) {
            if (FrontEndMenuManager.m_PrefsJoyLeftYInvert)
                ly = -ly;
            if (!FrontEndMenuManager.m_PrefsJoyLeftAxisInvert)
                pPad->PCTempJoyState.LeftStickY = FloatToSwitchStickAxis(ly);
            else
                pPad->PCTempJoyState.LeftStickX = FloatToSwitchStickAxis(ly);
        }
        if (rx != 0.0f) {
            if (FrontEndMenuManager.m_PrefsJoyRightXInvert)
                rx = -rx;
            if (!FrontEndMenuManager.m_PrefsJoyRightAxisInvert)
                pPad->PCTempJoyState.RightStickX = FloatToSwitchStickAxis(rx);
            else
                pPad->PCTempJoyState.RightStickY = FloatToSwitchStickAxis(rx);
        }
        if (ry != 0.0f) {
            if (FrontEndMenuManager.m_PrefsJoyRightYInvert)
                ry = -ry;
            if (!FrontEndMenuManager.m_PrefsJoyRightAxisInvert)
                pPad->PCTempJoyState.RightStickY = FloatToSwitchStickAxis(ry);
            else
                pPad->PCTempJoyState.RightStickX = FloatToSwitchStickAxis(ry);
        }

        // Smooth 0..255 analog trigger gas/brake for vehicles when bound to ZL (JOYBUTTON_FIVE) / ZR (JOYBUTTON_SIX).
        // On any other button they keep the full 255 the button-down handler above gave them
        if (CarlNXShouldApplySwitchVehicleTriggers((int)padID)) {
            int trigZL = 0, trigZR = 0;
            PortSwitchGetAnalogTriggers((int)padID, &trigZL, &trigZR);
            Int32 accelBtn = CarlNXGetButtonForAction(VEHICLE_ACCELERATE);
            Int32 brakeBtn = CarlNXGetButtonForAction(VEHICLE_BRAKE);
            if (accelBtn == JOYBUTTON_SIX)
                pPad->PCTempJoyState.ButtonCross = (Int16)trigZR;
            else if (accelBtn == JOYBUTTON_FIVE)
                pPad->PCTempJoyState.ButtonCross = (Int16)trigZL;
            if (brakeBtn == JOYBUTTON_FIVE)
                pPad->PCTempJoyState.ButtonSquare = (Int16)trigZL;
            else if (brakeBtn == JOYBUTTON_SIX)
                pPad->PCTempJoyState.ButtonSquare = (Int16)trigZR;
        }
    }
#else
    if (fabs(padX1) > 0.3f)
    {
        if (FrontEndMenuManager.m_PrefsJoyLeftXInvert)
        {
            padX1 = -padX1;
        }

        if (!FrontEndMenuManager.m_PrefsJoyLeftAxisInvert)
        {
            pPad->PCTempJoyState.LeftStickX = padX1 * PAD_STICK_RANGE;
        }
        else
        {
            pPad->PCTempJoyState.LeftStickY = padX1 * PAD_STICK_RANGE;
        }
    }

    if (fabs(padY1) > 0.3f)
    {
        if (FrontEndMenuManager.m_PrefsJoyLeftYInvert)
        {
            padY1 = -padY1;
        }

        if (!FrontEndMenuManager.m_PrefsJoyLeftAxisInvert)
        {
            pPad->PCTempJoyState.LeftStickY = padY1 * PAD_STICK_RANGE;
        }
        else
        {
            pPad->PCTempJoyState.LeftStickX = padY1 * PAD_STICK_RANGE;
        }
    }

    if (fabs(padX2) > 0.3f)
    {
        if (FrontEndMenuManager.m_PrefsJoyRightXInvert)
        {
            padX2 = -padX2;
        }

        if (!FrontEndMenuManager.m_PrefsJoyRightAxisInvert)
        {
            pPad->PCTempJoyState.RightStickX = padX2 * PAD_STICK_RANGE;
        }
        else
        {
            pPad->PCTempJoyState.RightStickY = padX2 * PAD_STICK_RANGE;
        }
    }

    if (fabs(padY2) > 0.3f)
    {
        if (FrontEndMenuManager.m_PrefsJoyRightYInvert)
        {
            padY2 = -padY2;
        }

        if (!FrontEndMenuManager.m_PrefsJoyRightAxisInvert)
        {
            pPad->PCTempJoyState.RightStickY = padY2 * PAD_STICK_RANGE;
        }
        else
        {
            pPad->PCTempJoyState.RightStickX = padY2 * PAD_STICK_RANGE;
        }
    }
#endif

    return 0;
}

HRESULT diPadSetRanges(LPDIRECTINPUTDEVICE8A pad, DWORD padNum)
{
    DIPROPRANGE range;
    DIDEVICEOBJECTINSTANCEA instance;

    instance.dwSize = sizeof(instance);
    range.diph.dwSize = sizeof(DIPROPRANGE);
    range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
    range.diph.dwHow = DIPH_BYOFFSET;
    range.diph.dwObj = DIJOFS_X;
    range.lMin = -2000;
    range.lMax = 2000;

    if (pad && SUCCEEDED(pad->GetObjectInfo(&instance, DIJOFS_X, DIPH_BYOFFSET)))
    {
        if (FAILED(pad->SetProperty(DIPROP_RANGE, &range.diph)))
        {
            return 1;
        }
    }

    range.diph.dwObj = DIJOFS_Y;

    if (pad && SUCCEEDED(pad->GetObjectInfo(&instance, DIJOFS_Y, DIPH_BYOFFSET)))
    {
        if (FAILED(pad->SetProperty(DIPROP_RANGE, &range.diph)))
        {
            return 1;
        }
    }

    range.diph.dwObj = DIJOFS_Z;

    if (pad && SUCCEEDED(pad->GetObjectInfo(&instance, DIJOFS_Z, DIPH_BYOFFSET)))
    {
        if (FAILED(pad->SetProperty(DIPROP_RANGE, &range.diph)))
        {
            return 1;
        }

        AllValidWinJoys.JoyStickNum[padNum].bZAxisPresent = true;
    }

    range.diph.dwObj = DIJOFS_RZ;

    if (pad && SUCCEEDED(pad->GetObjectInfo(&instance, DIJOFS_RZ, DIPH_BYOFFSET)))
    {
        if (FAILED(pad->SetProperty(DIPROP_RANGE, &range.diph)))
        {
            return 1;
        }

        AllValidWinJoys.JoyStickNum[padNum].bZRotPresent = true;
    }

    return 0;
}

long DInput8_GetMouseState(DIMOUSESTATE2 *state)
{
    HRESULT hr;

    if (!PSMOUSE)
    {
        return 1;
    }

    ZeroMemory(state, 20);

    hr = PSMOUSE->GetDeviceState(20, state);

    if (FAILED(hr))
    {
        hr = PSMOUSE->Acquire();

        while (hr == DIERR_INPUTLOST)
        {
            hr = PSMOUSE->Acquire();
        }

        ZeroMemory(state, 20);

        return PSMOUSE->GetDeviceState(20, state);
    }

    return S_OK;
}

void DIReleaseMouse()
{
    if (PSMOUSE)
    {
        PSMOUSE->Unacquire();
        PSMOUSE->Release();
        PSGLOBAL(m_field1c) = NULL;
    }
}

// osw.cpp has it as diPadEnum's static; the port keeps it at file scope so that a hot-plug's enumeration
// (ReenumeratePads) starts again from pad 0
static RwInt32 nPadsEnumerated; // real name unknown: named from its use in diPadEnum (was unk_c92468)

BOOL CALLBACK diPadEnum(LPCDIDEVICEINSTANCEA instance, LPVOID context)
{
    LPDIRECTINPUTDEVICE8A *pad = NULL;

    if (nPadsEnumerated == 0)
    {
        pad = (LPDIRECTINPUTDEVICE8A *)&PSGLOBAL(m_field20);
    }
    else if (nPadsEnumerated == 1)
    {
        pad = (LPDIRECTINPUTDEVICE8A *)&PSGLOBAL(m_field24);
    }

    if (!PSDINPUT->CreateDevice(instance->guidInstance, pad, NULL))
    {
        if ((*pad)->SetDataFormat(&c_dfDIJoystick2))
        {
            (*pad)->Release();
            return DIENUM_CONTINUE;
        }

        nPadsEnumerated++;

        if ((*pad)->SetCooperativeLevel((HWND)PSGLOBAL(m_field0), DISCL_FOREGROUND | DISCL_NONEXCLUSIVE))
        {
            (*pad)->Release();
            return DIENUM_CONTINUE;
        }

        return nPadsEnumerated != 2;
    }

    return DIENUM_CONTINUE;
}

HRESULT initPads()
{
    HRESULT hr;

    hr = PSDINPUT->EnumDevices(DI8DEVCLASS_GAMECTRL, diPadEnum, NULL, DIEDFL_ATTACHEDONLY);

    if (hr)
    {
        return hr;
    }

    if (PSGLOBAL(m_field20))
    {
        hr = diPadSetRanges((LPDIRECTINPUTDEVICE8A)PSGLOBAL(m_field20), 0);

        if (PSGLOBAL(m_field24))
        {
            hr = diPadSetRanges((LPDIRECTINPUTDEVICE8A)PSGLOBAL(m_field24), 1);
        }

        return 0;
    }

    return 1;
}

void diPadInit()
{
    DIPROPDWORD property;
    DIDEVCAPS caps;

    int i = 0;
    while (i < 2)
    {
        AllValidWinJoys.ClearJoyInfo(i);
        i++;
    }

    initPads();

    if (PSGLOBAL(m_field20))
    {
        AllValidWinJoys.JoyStickNum[0].bJoyAttachedToPort = true;

        caps.dwSize = sizeof(caps);
        ((LPDIRECTINPUTDEVICE8A)PSGLOBAL(m_field20))->GetCapabilities(&caps);

        property.diph.dwSize = sizeof(DIPROPDWORD);
        property.diph.dwHeaderSize = sizeof(DIPROPHEADER);
        property.diph.dwObj = 0;
        property.diph.dwHow = 0;

        ((LPDIRECTINPUTDEVICE8A)PSGLOBAL(m_field20))->GetProperty(DIPROP_VIDPID, &property.diph);

        AllValidWinJoys.JoyStickNum[0].wVendorID = LOWORD(property.dwData);
        AllValidWinJoys.JoyStickNum[0].wProductID = HIWORD(property.dwData);

        ControlsManager.InitDefaultControlConfigJoyPad(32);
    }

    if (PSGLOBAL(m_field24))
    {
        ((LPDIRECTINPUTDEVICE8A)PSGLOBAL(m_field24))->GetProperty(DIPROP_VIDPID, &property.diph);

        AllValidWinJoys.JoyStickNum[1].wVendorID = LOWORD(property.dwData);
        AllValidWinJoys.JoyStickNum[1].wProductID = HIWORD(property.dwData);
        AllValidWinJoys.JoyStickNum[1].bJoyAttachedToPort = true;
    }
}

// ---- hot-plug (#4641; the port's: PC finds its pads once, in WinMain) ----

// What WinMain does after diPadInit, for the joypad's bindings: gta_sa.set's, as ControlsManager.LoadSettings reads
// them. Only the JOY_STICK column is taken from the file (the keys and the mouse stay as they are now); a file with
// no joypad binding at all (saved while no pad was plugged in) leaves InitDefaultControlConfigJoyPad's defaults.
#ifndef __SWITCH__
static void ReloadSavedPadBindings()
{
    static CControllerConfig now[NUM_OF_CONTROLLER_ACTIONS][MAX_WAYS_OF_CONTROL];
    memcpy(now, ControlsManager.ConfigurationForAction, sizeof(now));

    bool loaded = false;
    CFileMgr::SetDirMyDocuments();
    s_native file = CFileMgr::OpenFile("gta_sa.set", "rb");
    if (file) {
        loaded = ControlsManager.LoadSettings(file);
        CFileMgr::CloseFile(file);
    }
    CFileMgr::SetDir("");

    int saved = 0;
    for (int action = 0; action < NUM_OF_CONTROLLER_ACTIONS; action++) {
        if (ControlsManager.ConfigurationForAction[action][JOY_STICK].m_uiActionInitiator != NO_JOYBUTTONS)
            saved++;
    }
    if (!loaded || !saved) {
        memcpy(ControlsManager.ConfigurationForAction, now, sizeof(now));
    } else {
        for (int action = 0; action < NUM_OF_CONTROLLER_ACTIONS; action++) {
            for (int type = KEYBOARD; type < MAX_WAYS_OF_CONTROL; type++) {
                if (type != JOY_STICK)
                    ControlsManager.ConfigurationForAction[action][type] = now[action][type];
            }
        }
    }
    fprintf(stderr, "pads: %s\n",
            saved && loaded ? "the joypad bindings saved in gta_sa.set" : "the default joypad bindings");
}
#endif

// SDL saw a pad plugged in or unplugged: PC's pads are found again as WinMain finds them (diPadInit, which gives a
// new pad 0 InitDefaultControlConfigJoyPad's defaults), then the saved bindings are put back over the defaults
static void ReenumeratePads()
{
    if (!PSDINPUT)
        return;
    LPDIRECTINPUTDEVICE8A *slots[] = {(LPDIRECTINPUTDEVICE8A *)&PSGLOBAL(m_field20),
                                      (LPDIRECTINPUTDEVICE8A *)&PSGLOBAL(m_field24)};
    for (int i = 0; i < 2; i++) {
        if (*slots[i]) {
            (*slots[i])->Unacquire();
            (*slots[i])->Release();
            *slots[i] = NULL;
        }
    }
    nPadsEnumerated = 0;
    diPadInit();
#ifndef __SWITCH__
    ReloadSavedPadBindings();
#endif  // on Switch the bindings are always the preset's, and the player's remapping is settings.ini's button maps

    // nothing held over from a pad that's gone: its buttons as released, its POV centred
    memset(&ControlsManager.m_OldJoyState, 0, sizeof(ControlsManager.m_OldJoyState));
    memset(&ControlsManager.m_NewJoyState, 0, sizeof(ControlsManager.m_NewJoyState));
    for (int i = 0; i < 4; i++)
        ControlsManager.m_OldJoyState.rgdwPOV[i] = ControlsManager.m_NewJoyState.rgdwPOV[i] = 0xffffffff;
    CPad::GetPad(0)->Clear(false, true);
    CPad::GetPad(1)->Clear(false, true);
    fprintf(stderr, "pads: %d attached\n", (PSGLOBAL(m_field20) != NULL) + (PSGLOBAL(m_field24) != NULL));
}

char *getDvdGamePath() { return NULL; }

extern "C" void gtaTranslateShiftKey(RsKeyCodes *ck, int down)
{
    (void)down;
    *ck = PortWindowIsShiftDown(false) ? rsLSHIFT : rsNULL;
    if (*ck != rsNULL)
        RsKeyboardEventHandler(rsKEYDOWN, ck);
    *ck = PortWindowIsShiftDown(true) ? rsRSHIFT : rsNULL;
    if (*ck != rsNULL)
        RsKeyboardEventHandler(rsKEYDOWN, ck);
    *ck = !PortWindowIsShiftDown(false) ? rsLSHIFT : rsNULL;
    if (*ck != rsNULL)
        RsKeyboardEventHandler(rsKEYUP, ck);
    *ck = !PortWindowIsShiftDown(true) ? rsRSHIFT : rsNULL;
    if (*ck != rsNULL)
        RsKeyboardEventHandler(rsKEYUP, ck);
}

// MainWndProc's cases, for the window layer's events
static void HandleEvent(const PortEvent &event)
{
    switch (event.type) {
    case PORT_EVENT_QUIT:
        RsGlobal.quit = TRUE;
        break;
    case PORT_EVENT_FOCUS:
        if (getenv("GTASA_PORT_TRACE"))
            fprintf(stderr, "SDL2: focus %s\n", event.down ? "gained" : "lost");  // #4681
        if (!event.down) {
#ifdef __SWITCH__
            PortSwitchRumbleStop();
            PortSwitchGyroStop();
#endif
            AudioEngine.PauseAllSounds();
            ForegroundApp = FALSE;
            // the mouse let go while the window is away; the main loop holds it again when play goes on (#5357)
            PortWindowHoldMouse(false);
            RsEventHandler(rsACTIVATE, (void *)FALSE);
        } else {
            AudioEngine.ResumeAllSounds();
            PortWindowShowCursor(false);
            RsEventHandler(rsACTIVATE, (void *)TRUE);
            CGame::InitAfterLostFocus();
            ForegroundApp = TRUE;
        }
        CPad::GetPad(0)->Clear(false, true);
        CPad::GetPad(1)->Clear(false, true);
        ActivateMovie(event.down);
        break;
    case PORT_EVENT_MINIMISED:
        windowMinimised = event.down;
        break;
    case PORT_EVENT_RESIZE:
        if (bRWInitialised && event.x > 0 && event.y > 0) {
            RwRect rect = {0, 0, event.x, event.y};
            RsEventHandler(rsCAMERASIZE, &rect);
        }
        break;
    case PORT_EVENT_KEY: {
        RsKeyCodes ck = (RsKeyCodes)event.key;
        if (ck != rsNULL)
            RsKeyboardEventHandler(event.down ? rsKEYDOWN : rsKEYUP, &ck);
        else
            gtaTranslateShiftKey(&ck, event.down);
        break;
    }
    case PORT_EVENT_MOUSE_MOVE:
        FrontEndMenuManager.WinMousePosX = event.x;
        FrontEndMenuManager.WinMousePosY = event.y;
        break;
    case PORT_EVENT_PADS_CHANGED:
        ReenumeratePads();
        break;
    default:
        break;
    }
}

void MessageLoop()
{
    PortEvent event;
    PortHangBeat();
    while (PortWindowPollEvent(&event))
        HandleEvent(event);

    // what DirectShow's threads do while a movie plays, and their message to the notify window: MainWndProc's
    // WM_USER + 13
    if (PortDirectShowPump() == WM_USER + 13)
    {
        if (gGameState == GS_INTRO_MPEG || gGameState == GS_LOGO_MPEG)
        {
            videoPlayerEvent();
        }
    }
}

// user32's cursor calls (windows.h's subset): the window's client area is the screen
extern "C" BOOL WINAPI ClientToScreen(HWND, LPPOINT) { return TRUE; }

extern "C" BOOL WINAPI SetCursorPos(int x, int y)
{
    PortWindowWarpMouse(x, y);
    return TRUE;
}

extern "C" int WINAPI ShowCursor(BOOL show)
{
    PortWindowShowCursor(show != FALSE);
    return show ? 0 : -1;
}

// ---- the entry point: osw.cpp's WinMain ----

// $GTASA_PORT_RATE: once a real second in play, the frames drawn and how far the game's clock went in that second
// (CTimer::m_snTimeInMilliseconds, clipped as the world sees it, and the unclipped one), to tell a low frame rate from
// a clock that runs slow (#4645)
bool portRateTrace;
unsigned long long portRateQueueWait, portRateCdWait, portRateCdBytes;
unsigned portRateQueueFlushes, portRateQueueFinishes, portRateCdReads;

unsigned long long PortNanoseconds()
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000000000ull + now.tv_nsec;
}

// a frame of 100 ms or longer, real time (the time step can't tell: it's 0 in the menu, clipped in play): what the
// main thread waited on in it, the render queue's thread and the CD stream, and how much it read (#4681)
static void TraceLongFrame(bool afterAway)
{
    static unsigned long long frameStart, queueWait, cdWait, cdBytes;
    static unsigned queueFlushes, queueFinishes, cdReads;
    unsigned long long now = PortNanoseconds();
    if (frameStart && !afterAway && now - frameStart >= 100000000ull)
        fprintf(stderr,
                "rate: long frame %.0f ms%s: waited %.0f ms on the render queue (%u flushes, %u finishes), %.0f ms on "
                "the CD stream (%u reads, %.0f KB)\n",
                (now - frameStart) / 1e6, FrontEndMenuManager.m_field5c ? " in the menu" : "",
                (portRateQueueWait - queueWait) / 1e6, portRateQueueFlushes - queueFlushes,
                portRateQueueFinishes - queueFinishes, (portRateCdWait - cdWait) / 1e6, portRateCdReads - cdReads,
                (portRateCdBytes - cdBytes) / 1024.0);
    frameStart = now;
    queueWait = portRateQueueWait;
    queueFlushes = portRateQueueFlushes;
    queueFinishes = portRateQueueFinishes;
    cdWait = portRateCdWait;
    cdReads = portRateCdReads;
    cdBytes = portRateCdBytes;
}

#ifdef __SWITCH__
// ---- CarlNX v0.5.0: the Switch long-frame tracer (the ~2.8 s interior stall) ----
// A frame in play of SWITCH_LONG_FRAME_NS or longer is written to carlnx.log with where its time went: the turn of
// the message loop before it, the frame limiter, Idle's CGame::Process (and the CD stream's waits inside it),
// AudioEngine.Service, the rest of Idle (render, with the render queue's waits), the time the main thread spent inside
// OpenAL calls (dsound_openal.cpp, whose SendVoiceChanges spins on the mixer without yielding) and the CD reader's
// longest pread slice. Written only while ShowFPS or the Debug Menu is on (CarlNXTelemetryEnabled, hud.cpp)
#include <pthread.h>

#define SWITCH_LONG_FRAME_NS 250000000ull
// a frame this long isn't a stall: the game was suspended in the middle of it, by sleep above all, which the clock
// counts and no focus event tells of. The stalls measured are under 5 s, the sleeps over 2 minutes (hud.cpp's telemetry
// has the same limit)
#define SWITCH_SUSPENDED_NS 10000000000ull

// rq/RenderQueue.cpp's: what the render queue's thread did, as its RQ_TIMED_* kinds: shaders built, textures uploaded,
// draws, swaps, idle, textures deleted, and vertex and index buffers made, filled and deleted
#define SWITCH_RQ_KINDS 7
unsigned long long portRqTimedNs[SWITCH_RQ_KINDS];
unsigned portRqTimedCount[SWITCH_RQ_KINDS];
unsigned long long portRqTextureBytes;  // rq/es2/RQES2Texture.cpp's
// its recycler's: the textures made again from a deleted one of the same shape, and those made new. Here as the
// backend's own symbols are renamed (tools/prefix-backend.py)
unsigned portRqTexturesReused, portRqTexturesNew;

// rwmbr_gl.cpp's: the GPU's time for whole frames, and how many of them, while portGpuTimerWanted is on. Here for the
// same reason
unsigned long long portGpuNs;
unsigned portGpuFrames;
bool portGpuTimerWanted;
// and the samples a pixel its back buffer has, as the driver says (1: no multisampling)
unsigned portBackSamples = 1;

// CarlNX v0.9.1: the finished frames' time on this thread since the start, for the benchmark
static unsigned long long switchLimitNs, switchGameNs, switchDrawNs;

extern "C" void PortSwitchTextureRecyclerStats(unsigned *hits, unsigned *misses)
{
    *hits = __atomic_load_n(&portRqTexturesReused, __ATOMIC_RELAXED);
    *misses = __atomic_load_n(&portRqTexturesNew, __ATOMIC_RELAXED);
}

extern "C" int CarlNXTelemetryEnabled();

static pthread_t switchMainThread;
static bool switchMainThreadKnown;
static unsigned long long switchIdleMarks[2];  // after CGame::Process, after AudioEngine.Service (Main.cpp's Idle)
static unsigned long long switchAlMainNs, switchAlMaxNs;
static unsigned switchAlMainCalls;
static const char *switchAlMaxWhat;
static unsigned long long switchPreadMaxNs;
static bool switchSkipNextFrame = true;
// $GTASA_PORT_RATE's own rate trace: keeps portRateTrace on whatever the telemetry is
static bool switchEnvRateTrace;

extern "C" void PortSwitchFrameMark(int phase)
{
    if (phase >= 0 && phase < 2)
        switchIdleMarks[phase] = PortNanoseconds();
    // once every 64 frames: where the game was, without pushing the other breadcrumbs out
    if (phase == 0 && (CTimer::m_FrameCounter & 63) == 0)
        PortSwitchBreadcrumb("in play (frame, area)", (int)CTimer::m_FrameCounter, (int)CGame::currArea);
}

// an OpenAL call of `ns` on any thread: the main thread's are summed, every thread's longest is kept
extern "C" void PortSwitchNoteAlCall(const char *what, unsigned long long ns)
{
    if (switchMainThreadKnown && pthread_equal(pthread_self(), switchMainThread)) {
        switchAlMainNs += ns;
        switchAlMainCalls++;
    }
    // a racy max across threads: a diagnostic, and a torn name costs nothing worse than the wrong label
    if (ns > __atomic_load_n(&switchAlMaxNs, __ATOMIC_RELAXED)) {
        __atomic_store_n(&switchAlMaxNs, ns, __ATOMIC_RELAXED);
        switchAlMaxWhat = what;
    }
}

// the CD reader's longest pread slice (cdstream_linux.cpp's, lock wait included)
extern "C" void PortSwitchNotePread(unsigned long long ns)
{
    if (ns > __atomic_load_n(&switchPreadMaxNs, __ATOMIC_RELAXED))
        __atomic_store_n(&switchPreadMaxNs, ns, __ATOMIC_RELAXED);
}

void CarlNXGetFrameTotals(CarlNXFrameTotals *out)
{
    unsigned long long ns[SWITCH_RQ_KINDS];
    for (int i = 0; i < SWITCH_RQ_KINDS; i++)
        ns[i] = __atomic_load_n(&portRqTimedNs[i], __ATOMIC_RELAXED);
    out->limitNs = switchLimitNs;
    out->gameNs = switchGameNs;
    out->drawNs = switchDrawNs;
    out->queueWaitNs = portRateQueueWait;
    out->cdWaitNs = portRateCdWait;
    out->shaderNs = ns[0];
    out->textureNs = ns[1] + ns[5];
    out->swapNs = ns[3];
    out->idleNs = ns[4];
    out->bufferNs = ns[6];
    out->textureBytes = __atomic_load_n(&portRqTextureBytes, __ATOMIC_RELAXED);
    out->shaders = __atomic_load_n(&portRqTimedCount[0], __ATOMIC_RELAXED);
    out->textures = __atomic_load_n(&portRqTimedCount[1], __ATOMIC_RELAXED);
    out->cdReads = portRateCdReads;
    out->texturesNew = __atomic_load_n(&portRqTexturesNew, __ATOMIC_RELAXED);
    out->gpuNs = __atomic_load_n(&portGpuNs, __ATOMIC_RELAXED);
    out->gpuFrames = __atomic_load_n(&portGpuFrames, __ATOMIC_RELAXED);
}

// ---- CarlNX v0.9.1: the shaders made behind the loading screen ----
// The driver takes 20 to 90 ms to make a shader, and the game made each at its first draw: several in one frame was the
// most common long frame in the logs. The ones built in below and those earlier sessions needed (settings.cpp's list)
// are made here instead, once a session. Any other is still made at its first draw, and is on the list for the next start

#define SWITCH_MAX_SHADERS 1200  // ImplShaderCache.cpp's
// both lists begin with what a start needs first; what this leaves out is made in play, as before
#define SWITCH_PREWARM_NS 10000000000ull

// renderer/RWMBR/SDK/gl2toes2/ImplShader.cpp's and ImplShaderCache.cpp's
bool emu_ShaderPrewarm(unsigned int flags);
void InternalRegisterShader(unsigned int flags);
unsigned int *GetRegisteredShaders();
int GetRegisteredShaderCount();

// the shaders every start makes, for one with no list yet: what a new game's first minutes and the benchmark's five
// passes needed on a Switch V2, in that order. Flags of rq/RQShader.h
static const unsigned kBuiltInShaders[] = {
    0x00000031, 0x00000010, 0x00000011, 0x00000030, 0x0000042a, 0x00208432, 0x0020c432, 0x0020a432,
    0x8000042b, 0x0020a412, 0x0020a433, 0x00206432, 0x0020c412, 0x0020c433, 0x0000042b, 0x0020c532,
    0x0020c4b2, 0x0020c4b3, 0x00206433, 0x00204432, 0x00000430, 0x00000431, 0x00208433, 0x0000202b,
    0x8000202b, 0x0020a532, 0x0020a4b2, 0x0020a4b3, 0x00208532, 0x002084b2, 0x002084b3, 0x00206532,
    0x002064b2, 0x002064b3, 0x00204532, 0x002044b2, 0x002044b3, 0x40000431, 0x00202532, 0x002024b2,
    0x002024b3, 0x00202432, 0x8000040b, 0x20202432, 0x00202433, 0x28202432, 0x8000242b, 0x00000411,
    0x8000040a, 0x0000040a, 0x00202412, 0x00202413, 0x8000042a, 0x28202433, 0x30202432, 0x08202432,
    0x30202433, 0x00202533, 0x30204432, 0x00204412, 0x20204432, 0x00204433, 0x30204433, 0x28204432,
    0x30206432, 0x00206412, 0x20206432, 0x30206433, 0x28206432, 0x00204413, 0x10202432, 0x8800042b,
    0x0800042a, 0x10204432, 0x00204533, 0x28204433, 0x08204432, 0x00206413, 0x30208432, 0x20208432,
    0x30208433, 0x20204433, 0x20202433, 0x08206432, 0x10202433,
};

extern "C" int PortSwitchBuiltInShaderCount(void)
{
    return (int)(sizeof(kBuiltInShaders) / sizeof(kBuiltInShaders[0]));
}

// the boot check's (switch_pcb.c), long before the Debug Menu reads the setting
extern "C" const char *PortUpscalerName(int mode);  // renderer/glue/rwmbr_os.cpp
extern "C" const char *PortUpscalerSavedName(void)
{
    char saved[16];
    return PortUpscalerName(
        PortSettingsGetString(SETTINGS_SECTION, "DbgUpscaler", saved, sizeof(saved)) ? atoi(saved) : 0);
}

static bool switchShadersRead;  // the list was looked for: before that, writing one would lose it
static int switchShadersSaved;   // how many the file has

static void SwitchPrewarmShaders()
{
    static unsigned list[SWITCH_MAX_SHADERS];
    if (switchShadersRead)
        return;
    switchShadersRead = true;
    const int listed = switchShadersSaved = PortSwitchReadShaderList(list, SWITCH_MAX_SHADERS);
    const int builtIn = PortSwitchBuiltInShaderCount();
    CTimer::Suspend();
    const unsigned long long start = PortNanoseconds();
    unsigned long long longest = 0;
    int made = 0, left = 0;
    // most of the list is built in too, and made by then
    for (int i = 0; i < builtIn + listed; i++) {
        const unsigned flags = i < builtIn ? kBuiltInShaders[i] : list[i - builtIn];
        const unsigned long long before = PortNanoseconds();
        if (before - start >= SWITCH_PREWARM_NS) {
            InternalRegisterShader(flags);  // it stays on the list
            left++;
            continue;
        }
        if (!emu_ShaderPrewarm(flags))
            continue;
        const unsigned long long took = PortNanoseconds() - before;
        if (took > longest)
            longest = took;
        made++;
        PortHangBeat();
    }
    CTimer::Resume();
    PortSwitchLogInfo("[Shaders] made %d in %llu ms (longest %llu ms), of %d built in and %d on the list of earlier "
                      "sessions; %d looked at too late",
                      made, (PortNanoseconds() - start) / 1000000ull, longest / 1000000ull, builtIn, listed, left);
}

// writes the list if it has grown. Only where a short write to the SD card isn't seen: a menu, the benchmark's results,
// the game's end
extern "C" void PortSwitchKeepShaderList()
{
    const int count = GetRegisteredShaderCount();
    if (!switchShadersRead || count <= switchShadersSaved)
        return;
    const int added = count - switchShadersSaved;
    switchShadersSaved = count;  // also if it can't be written: once is enough to say so
    if (PortSwitchWriteShaderList(GetRegisteredShaders(), count))
        PortSwitchLogInfo("[Shaders] list saved: %d, %d of them new", count, added);
}

static void SwitchTraceFrame(unsigned long long loopStart, unsigned long long limitStart,
                             unsigned long long idleStart)
{
    static unsigned long long lastEnd, queueWait, cdWait;
    static unsigned cdReads;
    static unsigned long long rqNs[SWITCH_RQ_KINDS];
    static unsigned rqCount[SWITCH_RQ_KINDS];
    unsigned long long now = PortNanoseconds();
    unsigned long long rqMs[SWITCH_RQ_KINDS];
    unsigned rqDone[SWITCH_RQ_KINDS];
    unsigned long long rqFrameNs[SWITCH_RQ_KINDS];
    for (int i = 0; i < SWITCH_RQ_KINDS; i++) {
        unsigned long long ns = __atomic_load_n(&portRqTimedNs[i], __ATOMIC_RELAXED);
        unsigned count = __atomic_load_n(&portRqTimedCount[i], __ATOMIC_RELAXED);
        rqFrameNs[i] = ns - rqNs[i];
        rqMs[i] = rqFrameNs[i] / 1000000ull;
        rqDone[i] = count - rqCount[i];
        rqNs[i] = ns;
        rqCount[i] = count;
    }
    if (switchIdleMarks[0] >= idleStart && switchIdleMarks[1] >= switchIdleMarks[0]) {
        switchLimitNs += idleStart - limitStart;
        switchGameNs += switchIdleMarks[1] - idleStart;
        switchDrawNs += now - switchIdleMarks[1];
    }
    // the GPU's frames whose time has come since the last one here: those of some frames ago, one as a rule
    static unsigned long long gpuNs;
    static unsigned gpuFrames;
    const unsigned long long gpuNsNow = __atomic_load_n(&portGpuNs, __ATOMIC_RELAXED);
    const unsigned gpuFramesNow = __atomic_load_n(&portGpuFrames, __ATOMIC_RELAXED);
    const unsigned long long frameGpuNs = gpuNsNow - gpuNs;
    const unsigned frameGpuFrames = gpuFramesNow - gpuFrames;
    gpuNs = gpuNsNow;
    gpuFrames = gpuFramesNow;
    bool telemetry = CarlNXTelemetryEnabled() != 0;
    bool skip = switchSkipNextFrame || !lastEnd || FrontEndMenuManager.m_field5c || CTimer::m_UserPause;
    switchSkipNextFrame = false;

    // the texture data uploaded (RQES2Texture.cpp), beside the time it took
    static unsigned long long textureBytes;
    const unsigned long long textureTotal = __atomic_load_n(&portRqTextureBytes, __ATOMIC_RELAXED);
    const unsigned long long textureKB = (textureTotal - textureBytes) / 1024ull;
    textureBytes = textureTotal;

    // how many of the uploads got a buffer again, and what making the others cost (switch_upload_pool.c)
    static unsigned poolHits, poolMisses, poolOthers, poolStorages;
    static unsigned long long poolNewNs, poolStorageNs;
    unsigned hits, misses, others, storages;
    unsigned long long newNs, storageNs;
    PortSwitchUploadPoolStats(&hits, &misses, &others, &newNs, &storages, &storageNs);
    const unsigned frameStorages = storages - poolStorages;
    const unsigned long long frameStorageMs = (storageNs - poolStorageNs) / 1000000ull;
    poolStorages = storages;
    poolStorageNs = storageNs;
    const unsigned frameHits = hits - poolHits, frameMisses = misses - poolMisses, frameOthers = others - poolOthers;
    const unsigned long long frameNewMs = (newNs - poolNewNs) / 1000000ull;
    poolHits = hits;
    poolMisses = misses;
    poolOthers = others;
    poolNewNs = newNs;

    // how many of the textures made took a deleted one's memory (RQES2Texture.cpp)
    static unsigned recyclerHits, recyclerMisses;
    unsigned recycled, madeNew;
    PortSwitchTextureRecyclerStats(&recycled, &madeNew);
    const unsigned frameRecycled = recycled - recyclerHits, frameMadeNew = madeNew - recyclerMisses;
    recyclerHits = recycled;
    recyclerMisses = madeNew;

    // a stay in the HOME menu shorter than SWITCH_SUSPENDED_NS is known by libnx's message, which a long frame looks for
    static unsigned awaySeen;
    if (!skip && now - loopStart >= SWITCH_LONG_FRAME_NS && telemetry)
        PortSwitchDrainAppletMessages();
    const unsigned awayCount = PortSwitchAwayCount();
    const bool wasAway = awayCount != awaySeen;
    awaySeen = awayCount;

    if (!skip && now - loopStart >= SWITCH_LONG_FRAME_NS && telemetry) {
        unsigned long long process = switchIdleMarks[0] >= idleStart ? switchIdleMarks[0] - idleStart : 0;
        unsigned long long audio =
            switchIdleMarks[1] >= switchIdleMarks[0] && switchIdleMarks[0] >= idleStart
                ? switchIdleMarks[1] - switchIdleMarks[0]
                : 0;
        unsigned long long render = switchIdleMarks[1] >= idleStart ? now - switchIdleMarks[1] : now - idleStart;
        // under 1 ms no call is named: the longest of a few microseconds' calls says nothing about the frame
        unsigned long long alMax = __atomic_load_n(&switchAlMaxNs, __ATOMIC_RELAXED);
        const char *what = switchAlMaxWhat;
        char alMaxText[96];
        if (alMax < 1000000ull)
            snprintf(alMaxText, sizeof(alMaxText), "<1 ms");
        else
            snprintf(alMaxText, sizeof(alMaxText), "%llu ms %s", alMax / 1000000ull, what ? what : "-");
        // a suspend is logged too, with where it fell, but not as a stall
        bool suspended = wasAway || now - loopStart >= SWITCH_SUSPENDED_NS;
        // new fields go at the end: GantonLauncher reads this line (device_report.cpp)
        PortSwitchLogLevelV(suspended ? SWITCH_LOG_INFO : SWITCH_LOG_WARN,
                          "%s %llu ms (area=%d): loop=%llu limit=%llu process=%llu (cd_wait=%llu, %u reads) "
                          "audio=%llu render=%llu (rq_wait=%llu) | openal main=%llu ms/%u calls, max=%s | "
                          "pread_max=%llu ms | rq thread: shaders=%llu ms/%u textures=%llu ms/%u (%llu KB) draws=%llu ms/%u "
                          "swap=%llu ms idle=%llu ms | upload pool: %u hits, %u misses, %u other buffers, "
                          "%llu ms making them (texture storage: %u of the others, %llu ms) | "
                          "texture deletes=%llu ms/%u buffers=%llu ms/%u recycler: %u hits, %u misses",
                          suspended ? "[Lifecycle] Suspended (sleep or HOME), not a stall:" : "[LongFrame]",
                          (now - loopStart) / 1000000ull, (int)CGame::currArea, (limitStart - loopStart) / 1000000ull,
                          (idleStart - limitStart) / 1000000ull, process / 1000000ull,
                          (portRateCdWait - cdWait) / 1000000ull, portRateCdReads - cdReads, audio / 1000000ull,
                          render / 1000000ull, (portRateQueueWait - queueWait) / 1000000ull,
                          switchAlMainNs / 1000000ull, switchAlMainCalls,
                          alMaxText,
                          __atomic_load_n(&switchPreadMaxNs, __ATOMIC_RELAXED) / 1000000ull, rqMs[0], rqDone[0],
                          rqMs[1], rqDone[1], textureKB, rqMs[2], rqDone[2], rqMs[3], rqMs[4],
                          frameHits, frameMisses, frameOthers, frameNewMs, frameStorages, frameStorageMs, rqMs[5],
                          rqDone[5], rqMs[6], rqDone[6], frameRecycled, frameMadeNew);
    }

    // the FPS bar's (CarlNXFrameOverlay.cpp): frames in play alone, as above
    if (CarlNXOverlayMode() != CARLNX_OVERLAY_OFF && !skip && !wasAway && now - loopStart < SWITCH_SUSPENDED_NS &&
        !CarlNXBenchmarkIsActive()) {
        const bool marked = switchIdleMarks[0] >= idleStart && switchIdleMarks[1] >= switchIdleMarks[0];
        CarlNXOverlayFrame frame;
        frame.frameNs = now - loopStart;
        frame.processNs = marked ? switchIdleMarks[0] - idleStart : 0;
        frame.cardNs = portRateCdWait - cdWait;
        frame.audioNs = marked ? switchIdleMarks[1] - switchIdleMarks[0] : 0;
        frame.waitNs = idleStart - loopStart + (portRateQueueWait - queueWait);
        frame.swapNs = rqFrameNs[3];
        frame.idleNs = rqFrameNs[4];
        frame.gpuNs = frameGpuNs;
        frame.gpuFrames = frameGpuFrames;
        CarlNXOverlayAddFrame(frame);
    }

    lastEnd = now;
    queueWait = portRateQueueWait;
    cdWait = portRateCdWait;
    cdReads = portRateCdReads;
    switchIdleMarks[0] = switchIdleMarks[1] = 0;
    switchAlMainNs = 0;
    switchAlMainCalls = 0;
    __atomic_store_n(&switchAlMaxNs, 0ull, __ATOMIC_RELAXED);
    switchAlMaxWhat = NULL;
    __atomic_store_n(&switchPreadMaxNs, 0ull, __ATOMIC_RELAXED);
    // the render queue's and the CD stream's wait timing (RenderQueue.cpp, cdstream_linux.cpp) runs only while the
    // tracer can write or the benchmark measures: with ShowFPS and the Debug Menu off, play does no extra timing
    const bool benchmark = CarlNXBenchmarkIsActive();
    portRateTrace = switchEnvRateTrace || telemetry || benchmark;
    // the GPU's timer only for what shows its time: the benchmark and the FPS bar's DETAILS
    const bool gpuTimer = benchmark || CarlNXOverlayMode() == CARLNX_OVERLAY_DETAILS;
    __atomic_store_n(&portGpuTimerWanted, gpuTimer, __ATOMIC_RELAXED);
}
#endif

// the rate trace's time with the window away (unfocused): since when (0 while it's there), and how long it was away
// in all since the last rate line
static unsigned long long windowAwaySince, windowAway;

#ifdef __SWITCH__
// ---- CarlNX v0.8.0: a controller that disconnects (Joy-Cons taken off the console, out of battery, docking) ----
// Once a turn of the loop, between frames. What was held on it is let go at once, in the start-up movies too, where a
// button left down kept the skip from ever arming. With none connected for PADS_GONE_NS, play is paused and the
// system's controller screen is shown, once until a controller is back
static void SwitchCheckControllers(bool rateTrace)
{
    const unsigned long long PADS_GONE_NS = 500000000ull, GAP_NS = 1000000000ull;
    static unsigned lastMask;
    static unsigned long long goneSince, lastLook;  // goneSince 0: a controller is connected
    static bool shown;

    const unsigned mask = PortSwitchPadMask();
    if (lastMask & ~mask) {
        PortSwitchReopenPads();
        memset(&ControlsManager.m_OldJoyState, 0, sizeof(ControlsManager.m_OldJoyState));
        memset(&ControlsManager.m_NewJoyState, 0, sizeof(ControlsManager.m_NewJoyState));
        for (int i = 0; i < 4; i++)
            ControlsManager.m_OldJoyState.rgdwPOV[i] = ControlsManager.m_NewJoyState.rgdwPOV[i] = 0xffffffff;
        RsKeyCodes ck = rsESC;  // + is also the Esc key (window_sdl2.cpp)
        RsKeyboardEventHandler(rsKEYUP, &ck);
        CPad::GetPad(0)->Clear(false, true);
        CPad::GetPad(1)->Clear(false, true);
        PortSwitchRumbleStop();
        SwitchMovieSkipReset();
        PortSwitchLogInfo("[Controls] controller disconnected (0x%03x -> 0x%03x), its input released", lastMask, mask);
    }
    lastMask = mask;

    // sleep, a load: the time since the last look isn't time without a controller
    const unsigned long long now = PortNanoseconds();
    const bool gap = now - lastLook > GAP_NS;
    lastLook = now;
    if (mask) {
        goneSince = 0;
        shown = false;
        return;
    }
    if (!goneSince || gap)
        goneSince = now;
    if (shown || now - goneSince < PADS_GONE_NS || (gGameState != GS_PLAYING_GAME && gGameState != GS_FRONTEND))
        return;
    shown = true;

    // as for the cheat keyboard, below in main
    if (gGameState == GS_PLAYING_GAME)
        CGame::InitAfterLostFocus();  // the pause menu, opened by the next frame
    PortSwitchRumbleStop();
    AudioEngine.PauseAllSounds();
    CTimer::Suspend();
    const int connected = PortSwitchShowControllerApplet();
    CTimer::Resume();
    AudioEngine.ResumeAllSounds();
    PortSwitchReopenPads();
    PortSwitchHoldPads();
    CPad::GetPad(0)->Clear(false, true);
    CPad::GetPad(1)->Clear(false, true);
    switchSkipNextFrame = true;
    PortSwitchNoteAway();
    lastMask = PortSwitchPadMask();
    lastLook = PortNanoseconds();
    if (rateTrace)
        windowAway += lastLook - now;
    PortSwitchLogInfo("[Controls] controller screen closed after %llu ms (%s, connected 0x%03x), game timer paused",
                      (lastLook - now) / 1000000ull, connected ? "confirmed" : "cancelled", lastMask);
}

void PortRendererClose();     // renderer/glue/rwmbr_os.cpp
void CdStreamShutdown();      // cdstream_linux.cpp

// CarlNX v0.8.1: Quit in a title (title override or an NSP forwarder), to the HOME menu. The process ends with it, so
// the world, the textures and the GL context aren't taken down first: on hardware each texture alive took 0.6 to 0.8 ms
// to delete, 2.6 s for the 4162 of a longer session, and the last screen stood still for it. What has to end properly
// does: the sound, the threads that read the card or draw, and the log. The settings and saves are on the card already:
// each is written and closed when it's made
static void QuitToHome()
{
    const unsigned long long start = PortNanoseconds();
    PortSwitchRumbleStop();
    PortSwitchGyroStop();
    StopVideoPlayer();
    if (gGameState > GS_INIT_ONCE)  // see main's end
        AudioEngine.Shutdown();
    const unsigned long long audioDone = PortNanoseconds();
    CdStreamShutdown();
    const unsigned long long streamDone = PortNanoseconds();
    PortRendererClose();  // the render queue's thread ends, and this one has the GL context
    PortSwitchSaltyNXStop();
    const unsigned long long renderDone = PortNanoseconds();
    PortSwitchUploadPoolLogSummary();  // before the screen, which has the log on the card
    PortSwitchShutdownSplashGL(PSGLOBAL(m_field0));
    const unsigned long long screenDone = PortNanoseconds();

    PortSwitchLogInfo("[Lifecycle] Quit to HOME: %llu ms (audio=%llu cd_stream=%llu render=%llu screen=%llu)",
                      (screenDone - start) / 1000000ull, (audioDone - start) / 1000000ull,
                      (streamDone - audioDone) / 1000000ull, (renderDone - streamDone) / 1000000ull,
                      (screenDone - renderDone) / 1000000ull);
    fflush(NULL);  // _exit doesn't, and stderr's last lines belong in the log
    PortSwitchDiagLogSummary();
    PortSwitchLogInfo("[Lifecycle] Clean shutdown completed.");
    PortSwitchLogShutdown();
    PortSwitchQuitToHome();
}
#endif

static void TraceGameRate()
{
    static uint64 start;
    static uint32 frames, gameStart, nonClippedStart;
    // while the window is away osw.cpp's loop draws nothing (WinMain sleeps 100 ms a turn), and the game opens its
    // menu when it's back (CGame::InitAfterLostFocus): said as such, and the second it fell in started again, rather
    // than counted as a second of a few frames (the user's single-digit "fps" in the menu, #4681)
    bool afterAway = windowAway != 0;
    if (afterAway) {
        if (start)
            fprintf(stderr, "rate: the window was away %.1f s (no frames drawn while it is, as on PC)\n",
                    windowAway / 1e9);
        windowAway = 0;
        start = 0;
    }
    // each frame's length (its unclipped time step) by Idle's MIN_FRAME_TIME of 14 ms: under 2 ms, 2-14 ms, 14 ms or
    // longer (#4654)
    static uint32 lastFrame, shortFrames, midFrames, longFrames;
    if (CTimer::m_FrameCounter != lastFrame) {
        lastFrame = CTimer::m_FrameCounter;
        TraceLongFrame(afterAway);
        float frameMs = CTimer::ms_fTimeStepNonClipped * 20.0f;
        if (frameMs < 2.0f)
            shortFrames++;
        else if (frameMs < 14.0f)
            midFrames++;
        else
            longFrames++;
    }
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!start) {
        start = now.QuadPart;
        gameStart = CTimer::m_snTimeInMilliseconds;
        nonClippedStart = CTimer::m_snTimeInMillisecondsNonClipped;
        frames = CTimer::m_FrameCounter;
        return;
    }
    double real = (now.QuadPart - start) / 1e9;
    if (real < 1.0)
        return;
    fprintf(stderr, "rate: %.1f fps, game clock %.0f ms (unclipped %.0f) a real second, timestep %.3f\n",
            (CTimer::m_FrameCounter - frames) / real, (CTimer::m_snTimeInMilliseconds - gameStart) / real,
            (CTimer::m_snTimeInMillisecondsNonClipped - nonClippedStart) / real, CTimer::ms_fTimeStep);
    fprintf(stderr, "rate: frames under 2 ms %u, 2-14 ms %u, 14 ms or longer %u\n", shortFrames, midFrames,
            longFrames);
    shortFrames = midFrames = longFrames = 0;
    start = now.QuadPart;
    gameStart = CTimer::m_snTimeInMilliseconds;
    nonClippedStart = CTimer::m_snTimeInMillisecondsNonClipped;
    frames = CTimer::m_FrameCounter;
}

// the hang watchdog's line on the game (hang_watchdog.cpp, #4843)
static void DescribeGameForHang(char *text, unsigned size)
{
    snprintf(text, size, "game state %u, frame %u, game time %u ms%s%s", (unsigned)gGameState,
             (unsigned)CTimer::m_FrameCounter, (unsigned)CTimer::m_snTimeInMilliseconds,
             FrontEndMenuManager.m_field5c ? ", in the menu" : "", CLoadingScreen::IsActive() ? ", loading" : "");
}

// A crash prints the game state and a backtrace to stderr (no Windows crash dialog to fall back on)
static void CrashHandler(int signal)
{
    void *frames[64];
    char text[64];
    int length = snprintf(text, sizeof(text), "signal %d in game state %u\n", signal, (unsigned)gGameState);
    if (write(2, text, length) < 0) {
    }
#ifndef __SWITCH__
    backtrace_symbols_fd(frames, backtrace(frames, 64), 2);
#endif
    _exit(128 + signal);
}

#if !defined(__APPLE__) && !defined(__SWITCH__)  // Mach-O has no __executable_start: macOS keeps libSystem's handler
// a hardened toolchain's stack protector names the function whose frame was overrun, which glibc's doesn't
extern "C" char __executable_start;
extern "C" void __stack_chk_fail(void)
{
    char text[128];
    int length = snprintf(text, sizeof(text), "stack overrun in the function at %p (base %p, game state %u)\n",
                          __builtin_return_address(0), (void *)&__executable_start, (unsigned)gGameState);
    if (write(2, text, length) < 0) {
    }
    _exit(134);
}
#endif

int main(int argc, char **argv)
{
    bool8 firstRun = true;
    RwV2d pos;
    uint32 lastState = ~0u;
    bool trace = getenv("GTASA_PORT_TRACE") != NULL;
    bool rateTrace = portRateTrace = getenv("GTASA_PORT_RATE") != NULL;
    int cmdShow = 1;  // WinMain's (SW_SHOWNORMAL): CreateVideoPlayer takes it and doesn't use it

    // the window and GL context only, then out (CI's check of the renderer's start with no game files)
    if (getenv("GTASA_PORT_RENDER_CHECK"))
        return PortWindowRenderCheck();
    // the system's GL, EGL and Vulkan, reported and out (#4745): no game files needed
    for (int i = 1; i < argc; i++)
        if (strcmp(argv[i], "--diagnose") == 0)
            return PortDiagnose();

#ifdef __SWITCH__
    // before PortSelectDataDirectory changes them. argv[0] only: nxlink adds the PC's address after the others
    char switchStartFolder[512];
    if (!getcwd(switchStartFolder, sizeof(switchStartFolder)))
        strcpy(switchStartFolder, "?");
    const char *switchProgram = argc > 0 && argv && argv[0] ? argv[0] : "(none)";
#endif
    // the game's folder, before anything reads it (CFileMgr::Initialise takes the working directory)
    if (!PortSelectDataDirectory(&argc, argv)) {
#ifdef __SWITCH__
        const std::string missing = PortSwitchMissingFiles();
        PortSwitchLogFatal("[Boot] no game data folder, missing or empty: %s (argv[0]=%s cwd=%s): see the lines above",
                           missing.empty() ? "the folder itself" : missing.c_str(), switchProgram, switchStartFolder);
        PortSwitchShowBootError(missing.empty());
        PortSwitchLogShutdown();
#endif
        return 1;
    }
#ifdef __SWITCH__
    PortSwitchLogInit();
    {
        char dataFolder[512];
        if (!getcwd(dataFolder, sizeof(dataFolder)))
            strcpy(dataFolder, "?");
        PortSwitchLogInfo("[Boot] argv[0]=%s cwd=%s data_dir=%s user_dir=%s save_dir=%s", switchProgram,
                          switchStartFolder, dataFolder, PortUserDirectory(), PortGameUserDirectory());
    }
    {
        // before rsINITIALIZE, which reads the text. One line: GantonLauncher shows a log's first fatal line
        const std::string missing = PortSwitchMissingFiles();
        if (!missing.empty()) {
            PortSwitchLogFatal("[Boot] Incomplete install, missing or empty: %s. Copy the anim, audio, data, models and "
                               "text folders of the PC v1.0 game again", missing.c_str());
            PortSwitchShowBootError(0);
            PortSwitchLogShutdown();
            return 1;
        }
        struct stat audio;
        if (stat(ResolvePath("audio/CONFIG/BankLkup.dat").c_str(), &audio) != 0 || audio.st_size == 0)
            PortSwitchLogWarn("[Boot] Incomplete install: audio/CONFIG/BankLkup.dat is missing or empty, so there may be "
                              "no sound");
    }
    // the long-frame tracer's (SwitchTraceFrame): the main thread. portRateTrace (the render queue's and the CD
    // stream's wait counters) is then set by SwitchTraceFrame each frame in play, on while ShowFPS or the Debug Menu
    // is (the stderr rate trace stays on $GTASA_PORT_RATE: rateTrace)
    switchMainThread = pthread_self();
    switchMainThreadKnown = true;
    switchEnvRateTrace = rateTrace;
#endif

#ifndef __SWITCH__
    {
        // on a stack of its own, as a crash may be the stack's
        static char crashStack[65536];
        stack_t alternate;
        alternate.ss_sp = crashStack;
        alternate.ss_size = sizeof(crashStack);
        alternate.ss_flags = 0;
        sigaltstack(&alternate, NULL);
        struct sigaction action;
        memset(&action, 0, sizeof(action));
        action.sa_handler = CrashHandler;
        action.sa_flags = SA_ONSTACK | SA_RESETHAND;
        sigaction(SIGSEGV, &action, NULL);
        sigaction(SIGBUS, &action, NULL);
        sigaction(SIGFPE, &action, NULL);
        sigaction(SIGABRT, &action, NULL);
    }
#endif
    PortHangWatchdogStart(DescribeGameForHang);

    if (!PortWindowInitialise())
        return 1;

    if (RsEventHandler(rsINITIALIZE, NULL) == rsEVENTERROR)
        return 1;

    for (int i = 1; i < argc; i++)
        RsEventHandler(rsPREINITCOMMANDLINE, argv[i]);

    // the non-matching builds' selection window, on every start (#4686; none on macOS, which has one renderer):
    // EXIT ends the game here, as PC's dialog's does in psSelectDevice
    if (!PortSelectDevice()) {
        RsEventHandler(rsTERMINATE, NULL);
        return 0;
    }

    PSGLOBAL(m_field0) = PortWindowCreate(RsGlobal.appName, RsGlobal.screenWidth, RsGlobal.screenHeight, false);
    // no window for the renderer (no GL path worked, or SDL can't make a Vulkan window): said, and out (#4745)
    if (!PSGLOBAL(m_field0)) {
        PortRendererStartFailed(PortWindowLastError());
        RsEventHandler(rsTERMINATE, NULL);
        return 1;
    }
    // the window class's WM_SETCURSOR: no system cursor over the window (the menus draw their own)
    PortWindowShowCursor(false);

#ifdef __SWITCH__
    {
        int savedLayout = 0;
        if (PortSettingsGetInt(SETTINGS_SECTION, "ControllerLayout", &savedLayout))
            CarlNXSetSwitchControlLayout(savedLayout != 0 ? 1 : 0);
        int savedGyro = 0;
        if (PortSettingsGetInt(SETTINGS_SECTION, "GyroAim", &savedGyro))
            CarlNXSetSwitchGyroAim(savedGyro);
        if (PortSettingsGetInt(SETTINGS_SECTION, "GyroSensitivity", &savedGyro))
            CarlNXSetSwitchGyroSensitivityPercent(savedGyro);
        if (PortSettingsGetInt(SETTINGS_SECTION, "GyroInvertY", &savedGyro))
            CarlNXSetSwitchGyroInvertY(savedGyro);
        int savedDeadzone = 14;
        if (PortSettingsGetInt(SETTINGS_SECTION, "StickDeadzone", &savedDeadzone))
            CarlNXSetSwitchStickDeadzonePercent(savedDeadzone);
        int savedValue = 0;
        if (PortSettingsGetInt(SETTINGS_SECTION, "ControllerType", &savedValue))
            CarlNXSetSwitchControllerType(savedValue);
        if (PortSettingsGetInt(SETTINGS_SECTION, "CameraSensitivity", &savedValue))
            CarlNXSetSwitchCameraSensitivityPercent(savedValue);
        if (PortSettingsGetInt(SETTINGS_SECTION, "AimSensitivity", &savedValue))
            CarlNXSetSwitchAimSensitivityPercent(savedValue);
        if (!PortSettingsGetInt(SETTINGS_SECTION, "VibrationStrength", &savedValue))
            savedValue = CarlNXGetSwitchVibrationStrengthPercent();
        CarlNXSetSwitchVibrationStrengthPercent(savedValue);

        static const char *const mapNames[2][2] = {{"ButtonMapModernFoot", "ButtonMapModernCar"},
                                                   {"ButtonMapPS2Foot", "ButtonMapPS2Car"}};
        for (int layout = 0; layout < 2; layout++) {
            for (int context = 0; context < 2; context++) {
                char text[64];
                if (PortSettingsGetString(SETTINGS_SECTION, mapNames[layout][context], text, sizeof(text)) &&
                    !CarlNXButtonMapParse(layout, context, text))
                    PortSwitchLogWarn("[Controls] %s in settings.ini isn't valid: the preset's buttons are used",
                                      mapNames[layout][context]);
            }
        }
    }
#endif

    ControlsManager.MakeControllerActionsBlank();
    ControlsManager.InitDefaultControlConfiguration();
    if (SUCCEEDED(unused_DiCreate8())) {
        DInput_InitMouseDevice(false);
        diPadInit();
    }
    ControlsManager.InitDefaultControlConfigMouse(MousePointerStateHelper.GetMouseSetUp(),
                                                  FrontEndMenuManager.m_ControlMethod == 0);

    if (!RsEventHandler(rsRWINITIALIZE, PSGLOBAL(m_field0))) {
        PortWindowDestroy();
        PortRendererStartFailed(PortRenderFailure());
        RsEventHandler(rsTERMINATE, NULL);
        return 1;
    }
    PortRendererStarted();

    for (int i = 1; i < argc; i++)
        RsEventHandler(rsCOMMANDLINE, argv[i]);

    {
        RwRect rect = {0, 0, RsGlobal.screenWidth, RsGlobal.screenHeight};
        RsEventHandler(rsCAMERASIZE, &rect);
    }

    PortWindowShow();

    CFileMgr::SetDirMyDocuments();
    s_native file = CFileMgr::OpenFile("gta_sa.set", "rb");
#ifdef __SWITCH__
    const bool switchHasSettings = file != 0;
#endif
    if (file) {
        if (!ControlsManager.LoadSettings(file))
            ControlsManager.ReinitControls();
        CFileMgr::CloseFile(file);
    }
    CFileMgr::SetDir("");
#ifdef __SWITCH__
    FrontEndMenuManager.m_ControlMethod = CONTROL_METHOD_JOYPAD;
    CCamera::m_bUseMouse3rdPerson = false;
    {
        const int desiredLayout = CarlNXGetSwitchControlLayout();
        // The joypad's bindings are always the preset's; the player's changes are the button maps read above. A
        // gta_sa.set with others (v0.7.0's redefine screen, or another layout's) is brought back to the preset
        int before[NUM_OF_CONTROLLER_ACTIONS];
        for (int action = 0; action < NUM_OF_CONTROLLER_ACTIONS; action++)
            before[action] = ControlsManager.GetControllerKeyAssociatedWithAction((e_ControllerAction)action, JOY_STICK);
        ControlsManager.InitDefaultControlConfigJoyPad(16);
        int changed = 0;
        for (int action = 0; action < NUM_OF_CONTROLLER_ACTIONS; action++) {
            if (before[action] !=
                ControlsManager.GetControllerKeyAssociatedWithAction((e_ControllerAction)action, JOY_STICK))
                changed++;
        }
        if (changed) {
            PortSwitchLogInfo("[Controls] %d joypad binding(s) in gta_sa.set reset to the preset's", changed);
            dialogModeToSave = true;
        }
        // for an older version's start on this settings.ini
        int applied = -1;
        if (!PortSettingsGetInt(SETTINGS_SECTION, "SwitchControlsV1", &applied) || applied != 1)
            PortSettingsSetInt(SETTINGS_SECTION, "SwitchControlsV1", 1);
        if (!PortSettingsGetInt(SETTINGS_SECTION, "SwitchAppliedLayout", &applied) || applied != desiredLayout)
            PortSettingsSetInt(SETTINGS_SECTION, "SwitchAppliedLayout", desiredLayout);
        // v0.8.1: WIDESCREEN is on by default, as the screen is 16:9. A gta_sa.set from before has it off, PC's default,
        // so it's turned on once; the player's choice in the menu is kept after that
        int widescreenApplied = 0;
        if (!PortSettingsGetInt(SETTINGS_SECTION, "WidescreenDefaultV1", &widescreenApplied) || widescreenApplied != 1) {
            PortSettingsSetInt(SETTINGS_SECTION, "WidescreenDefaultV1", 1);
            if (!FrontEndMenuManager.m_PrefsUseWideScreen) {
                FrontEndMenuManager.m_PrefsUseWideScreen = true;
                PortSwitchLogInfo("[Config] WIDESCREEN turned on (the default since v0.8.1)");
                dialogModeToSave = true;
            }
        }
        PortSwitchLogInfo("[Controls] layout=%s stick_deadzone=%d%%",
                          desiredLayout == 1 ? "PS2_Classic" : "Modern",
                          CarlNXGetSwitchStickDeadzonePercent());
        PortSwitchLogInfo("[Gyro] aim=%s sensitivity=%d%% invert_y=%s", CarlNXGetSwitchGyroAim() ? "on" : "off",
                          CarlNXGetSwitchGyroSensitivityPercent(), CarlNXGetSwitchGyroInvertY() ? "on" : "off");
        PortSwitchLogInfo("[Config] gta_sa.set%s: frame_limiter=%d widescreen=%d lod=%.2f antialiasing=%d mipmap=%d "
                          "brightness=%d sfx=%d music=%d auto_retune=%d vibration=%d subtitles=%d language=%d",
                          switchHasSettings ? "" : " (missing: defaults)", (int)FrontEndMenuManager.m_PrefsFrameLimiter,
                          (int)FrontEndMenuManager.m_PrefsUseWideScreen, (double)FrontEndMenuManager.m_PrefsLOD,
                          (int)FrontEndMenuManager.m_PrefsAntiAliasing, (int)FrontEndMenuManager.m_PrefsMipMap,
                          (int)FrontEndMenuManager.m_field3c, (int)FrontEndMenuManager.m_PrefsSfxVolume,
                          (int)FrontEndMenuManager.m_PrefsMusicVolume, (int)FrontEndMenuManager.m_PrefsAutoRetune,
                          (int)FrontEndMenuManager.m_PrefsUseVibration, (int)FrontEndMenuManager.m_PrefsShowSubtitles,
                          (int)FrontEndMenuManager.m_PrefsLanguage);
    }
#endif
    // the selection window's resolution, now that the controls in memory are the file's (see dialogModeToSave)
    if (dialogModeToSave) {
        dialogModeToSave = false;
        FrontEndMenuManager.SaveSettings();
    }

    while (true) {
        pos.x = RsGlobal.screenWidth * 0.5f;
        pos.y = RsGlobal.screenHeight * 0.5f;
        bRWInitialised = TRUE;
        RsMouseSetPos(&pos);
        gamma.init();

        while (!RsGlobal.quit && !FrontEndMenuManager.m_WantsToRestartGame) {
#ifdef __SWITCH__
            unsigned long long switchLoopStart = PortNanoseconds();
#endif
            MessageLoop();
            if (RsGlobal.quit)
                break;
            if (!ForegroundApp) {
                if (rateTrace && !windowAwaySince)
                    windowAwaySince = PortNanoseconds();
                bWindowActive = FALSE;
#ifdef __SWITCH__
                switchSkipNextFrame = true;  // the HOME menu's time isn't a stall
#endif
                Sleep(100);
                continue;
            }
            if (windowAwaySince) {
                windowAway += PortNanoseconds() - windowAwaySince;
                windowAwaySince = 0;
            }
#ifdef __SWITCH__
            SwitchCheckControllers(rateTrace);

            // CarlNX v0.7.0: the Debug Menu's PC cheat keyboard (swkbd), shown here between frames rather than from
            // the menu's input handler inside CGame::Process. The applet blocks this thread and sends no focus event,
            // so this does what a focus change does: the sounds and rumble stop, the game timer is suspended (its
            // time isn't a time step), the pads are cleared on return, and the frame isn't counted as a stall
            if (gGameState == GS_PLAYING_GAME && CarlNXCheatKeyboardPending()) {
                unsigned long long kbStart = PortNanoseconds();
                PortSwitchRumbleStop();
                PortSwitchGyroStop();
                AudioEngine.PauseAllSounds();
                CTimer::Suspend();
                int kbResult = CarlNXCheatKeyboardRun();
                CTimer::Resume();
                AudioEngine.ResumeAllSounds();
                CPad::GetPad(0)->Clear(false, true);
                CPad::GetPad(1)->Clear(false, true);
                switchSkipNextFrame = true;
                PortSwitchNoteAway();  // hud.cpp's telemetry: not a spike
                unsigned long long kbNs = PortNanoseconds() - kbStart;
                if (rateTrace)
                    windowAway += kbNs;
                PortSwitchLog("[Cheats] Keyboard closed after %llu ms (%s), game timer paused",
                              kbNs / 1000000ull, kbResult > 0 ? "confirmed" : (kbResult == 0 ? "cancelled" : "failed"));
            }
#endif
            // the port's: play holds the mouse in the window (relative mode), where PC's Idle re-centres the cursor
            // each frame; the menu (the pause menu a focus change opens, CGame::InitAfterLostFocus) frees it (#5357)
            PortWindowHoldMouse(gGameState == GS_PLAYING_GAME && !FrontEndMenuManager.m_field5c);

            if (trace && gGameState != lastState)
                fprintf(stderr, "game state %u\n", (unsigned)(lastState = gGameState));
#ifdef __SWITCH__
            {
                static int sSwitchLastLoggedState = -1;
                if ((int)gGameState != sSwitchLastLoggedState) {
                    sSwitchLastLoggedState = (int)gGameState;
                    const char *stateName = "UNKNOWN";
                    switch (gGameState) {
                    case GS_START_UP:          stateName = "GS_START_UP"; break;
                    case GS_INIT_LOGO_MPEG:    stateName = "GS_INIT_LOGO_MPEG"; break;
                    case GS_LOGO_MPEG:         stateName = "GS_LOGO_MPEG"; break;
                    case GS_INIT_INTRO_MPEG:   stateName = "GS_INIT_INTRO_MPEG"; break;
                    case GS_INTRO_MPEG:        stateName = "GS_INTRO_MPEG"; break;
                    case GS_INIT_ONCE:         stateName = "GS_INIT_ONCE"; break;
                    case GS_INIT_FRONTEND:     stateName = "GS_INIT_FRONTEND"; break;
                    case GS_FRONTEND:          stateName = "GS_FRONTEND"; break;
                    case GS_INIT_PLAYING_GAME: stateName = "GS_INIT_PLAYING_GAME"; break;
                    case GS_PLAYING_GAME:      stateName = "GS_PLAYING_GAME"; break;
                    default: break;
                    }
                    PortSwitchLogInfo("[State] Transition -> %s (%u)", stateName, (unsigned)gGameState);
                    PortSwitchBreadcrumb(stateName, (int)gGameState, (int)CTimer::m_FrameCounter);
                }
            }
#endif
            switch (gGameState) {
            case GS_START_UP:
#ifdef __SWITCH__
#ifdef CARLNX_EAX_WATERMARK
                if (!PortSwitchShowCustomSplash(0)) {
                    CLoadingScreen::LoadSplashes(true, false);
                    CLoadingScreen::Init(true, true);
                    CLoadingScreen::DoPCTitleFadeIn();
                    CLoadingScreen::DoPCTitleFadeOut();
                    CLoadingScreen::Shutdown(false);
                }
#else
                CLoadingScreen::LoadSplashes(true, false);
                CLoadingScreen::Init(true, true);
                CLoadingScreen::DoPCTitleFadeIn();
                CLoadingScreen::DoPCTitleFadeOut();
                CLoadingScreen::Shutdown(false);
#endif
                if (!PortSwitchShowCustomSplash(1)) {
                    CLoadingScreen::LoadSplashes(true, true);
                    CLoadingScreen::Init(true, true);
                    CLoadingScreen::DoPCTitleFadeIn();
                    CLoadingScreen::DoPCTitleFadeOut();
                    CLoadingScreen::Shutdown(false);
                }
#else
                CLoadingScreen::LoadSplashes(true, false);
                CLoadingScreen::Init(true, true);
                CLoadingScreen::DoPCTitleFadeIn();
                CLoadingScreen::DoPCTitleFadeOut();
                CLoadingScreen::Shutdown(false);
                CLoadingScreen::LoadSplashes(true, true);
                CLoadingScreen::Init(true, true);
                CLoadingScreen::DoPCTitleFadeIn();
                CLoadingScreen::DoPCTitleFadeOut();
                CLoadingScreen::Shutdown(false);
#endif
                gGameState = GS_INIT_LOGO_MPEG;
                break;
            case GS_INIT_LOGO_MPEG:
                if (!dontCreateVideoPlayer)
                {
                    CreateVideoPlayer(cmdShow, "movies\\Logo.mpg");
                }

#ifdef __SWITCH__
                SwitchMovieSkipReset();
#endif
                gGameState = GS_LOGO_MPEG;
                break;

            // osw.cpp's skip test, one copy per state as there. The port's addition: a movie whose graph couldn't
            // be made (no file, no decoder, the null build's DirectShow) is skipped; osw.cpp waits for a key there
            case GS_LOGO_MPEG:
                CPad::UpdatePads();

#ifdef __SWITCH__
                if (dontCreateVideoPlayer || !mediaControl || SwitchMovieSkipPressed())
#else
                if (dontCreateVideoPlayer || !mediaControl || ControlsManager.GetJoyButtonJustDown() ||
                    CPad::GetPad(0)->NewState.CheckForInput() || CPad::GetPad(0)->GetLeftMouseButtonJustDown() ||
                    CPad::GetPad(0)->GetReturnJustDown() || CPad::GetPad(0)->GetKeyJustDown(' ') ||
                    CPad::GetPad(0)->GetAltJustDown() || CPad::GetPad(0)->GetTabJustDown())
#endif
                {
                    gGameState++;
                }

                break;

            case GS_INTRO_MPEG:
                CPad::UpdatePads();

#ifdef __SWITCH__
                if (dontCreateVideoPlayer || !mediaControl || SwitchMovieSkipPressed())
#else
                if (dontCreateVideoPlayer || !mediaControl || ControlsManager.GetJoyButtonJustDown() ||
                    CPad::GetPad(0)->NewState.CheckForInput() || CPad::GetPad(0)->GetLeftMouseButtonJustDown() ||
                    CPad::GetPad(0)->GetReturnJustDown() || CPad::GetPad(0)->GetKeyJustDown(' ') ||
                    CPad::GetPad(0)->GetAltJustDown() || CPad::GetPad(0)->GetTabJustDown())
#endif
                {
                    gGameState++;
                }

                break;

            case GS_INIT_INTRO_MPEG:
                if (mediaControl)
                {
                    mediaControl->Stop();
                }

                ReleaseVideoPlayer();

                // PC plays GTAtitlesGER.mpg on a French or German system whether it's there or not (osw.cpp): the
                // US release has GTAtitles.mpg only. The titles the files have then
                if ((FrontEndMenuManager.OS_Language == 0x0c || FrontEndMenuManager.OS_Language == 0x07) &&
                    IntroMovieExists("movies\\GTAtitlesGER.mpg"))
                {
                    CreateVideoPlayer(cmdShow, "movies\\GTAtitlesGER.mpg");
                }
                else
                {
                    CreateVideoPlayer(cmdShow, "movies\\GTAtitles.mpg");
                }

#ifdef __SWITCH__
                SwitchMovieSkipReset();
#endif
                gGameState = GS_INTRO_MPEG;
                break;

            case GS_INIT_ONCE:
                if (mediaControl)
                {
                    mediaControl->Stop();
                }

                ReleaseVideoPlayer();

                CLoadingScreen::Init(true, false);
                CLoadingScreen::DoPCTitleFadeIn();
                if (!CGame::InitialiseEssentialsAfterRW()) {
#ifdef __SWITCH__
                    PortSwitchLogFatal("[Boot] CGame::InitialiseEssentialsAfterRW() failed");
#endif
                    RsGlobal.quit = TRUE;
                }
                CGame::InitialiseCoreDataAfterRW();
                gGameState = GS_INIT_FRONTEND;
                break;
            case GS_INIT_FRONTEND:
                FrontEndMenuManager.m_field33 = true;
                FrontEndMenuManager.m_MainMenu = true;
                if (videoModeNotSelected) {
                    FrontEndMenuManager.m_PrefsResolution = GcurSelVM;
                    FrontEndMenuManager.m_PrefsResolutionDisp = GcurSelVM;
                    videoModeNotSelected = FALSE;
                }
                gGameState = GS_FRONTEND;
                CLoadingScreen::DoPCTitleFadeOut();
                break;
            case GS_FRONTEND:
                if (!windowMinimised)
                    RsEventHandler(rsFRONTENDIDLE, NULL);
                // a test run (no input): $GTASA_PORT_PLAY leaves the menu at once, as "start game" does. The menu
                // also ends the user pause its opening started (CMenuManager's exit, Frontend.cpp), or the game's
                // timer stays paused: no fade in (DoFade returns), and a dark screen over the last loading screen.
                // The exit also sets the brightness's gamma ramp
                if (getenv("GTASA_PORT_PLAY") && FrontEndMenuManager.m_field5c) {
                    FrontEndMenuManager.m_field5c = false;
                    CTimer::EndUserPause();
                    gamma.setGamma(FrontEndMenuManager.m_field3c / BRIGHTNESS_GAMMA_SCALE, true);
                }
                if (FrontEndMenuManager.m_field5c && !FrontEndMenuManager.WantsToLoad)
                    break;
                gGameState = GS_INIT_PLAYING_GAME;
                if (!FrontEndMenuManager.WantsToLoad)
                    break;
                // fall through, as osw.cpp's does
            case GS_INIT_PLAYING_GAME:
                AudioEngine.StartLoadingTune();
                InitialiseGame();
#ifdef __SWITCH__
                SwitchPrewarmShaders();  // while the loading screen is still up
#endif
                gGameState = GS_PLAYING_GAME;
                FrontEndMenuManager.m_MainMenu = false;
                AudioEngine.InitialisePostLoading();
                // a test run's: $GTASA_PORT_FRAMELIMITER=0 or 1 sets the menu's frame limiter whatever the settings
                // say, to measure with it off (#4654)
                if (const char *limiter = getenv("GTASA_PORT_FRAMELIMITER"))
                    FrontEndMenuManager.m_PrefsFrameLimiter = atoi(limiter) != 0;
                break;
            case GS_PLAYING_GAME: {
                if (bRWInitialised) {  // the frame limit (#4932)
#ifdef __SWITCH__
                    unsigned long long switchLimitStart = PortNanoseconds();
#endif
                    WaitForFrameLimit();
#ifdef __SWITCH__
                    unsigned long long switchIdleStart = PortNanoseconds();
#endif
                    RsEventHandler(rsIDLE, (void *)TRUE);
#ifdef __SWITCH__
                    SwitchTraceFrame(switchLoopStart, switchLimitStart, switchIdleStart);
                    if (FrontEndMenuManager.m_field5c)
                        PortSwitchKeepShaderList();
#endif
                }
                if (rateTrace)
                    TraceGameRate();
                // a test pad file's "mode <n>": the menu's resolution change (Frontend_PC.cpp's), for tests of the
                // renderers' mode changes in play (#4719)
                int testMode = PortTakeTestModeRequest();
                if (testMode >= 0 && testMode < RwEngineGetNumVideoModes()) {
                    FrontEndMenuManager.m_PrefsResolution = FrontEndMenuManager.m_PrefsResolutionDisp = testMode;
                    CSettings__SetCurrentVideoMode(testMode);
                    CPostEffects::DoScreenModeDependentInitializations();
                }
                break;
            }
            }
            bWindowActive = TRUE;
        }

        bRWInitialised = FALSE;
        FrontEndMenuManager.UnloadTextures();
        if (!FrontEndMenuManager.m_WantsToRestartGame)
            break;

        CCheat::ResetCheats();
        CPad::StopPadsShaking();
        CTimer::Stop();
        if (FrontEndMenuManager.WantsToLoad) {
            CGame::ShutDownForRestart();
            CGame::InitialiseWhenRestarting();
            FrontEndMenuManager.WantsToLoad = false;
        } else if (firstRun) {
            CTimer::Stop();
            gGameState = FrontEndMenuManager.m_field5e == 1 ? GS_INIT_FRONTEND : GS_INIT_PLAYING_GAME;
        } else {
            CCheat::ResetCheats();
            CGame::ShutDownForRestart();
            CTimer::Stop();
            CGame::InitialiseWhenRestarting();
        }
        firstRun = false;
        FrontEndMenuManager.m_field5e = false;
        FrontEndMenuManager.m_WantsToRestartGame = false;
    }

#ifdef __SWITCH__
    PortSwitchRumbleStop();  // before anything that takes a while: a motor goes on until it's told to stop
    PortSwitchGyroStop();
    PortSwitchKeepShaderList();
    if (PortSwitchQuitsToHome())
        QuitToHome();
    const unsigned long long quitStart = PortNanoseconds();
#endif
    if (gGameState == GS_PLAYING_GAME)
        CGame::Shutdown();
#ifdef __SWITCH__
    StopVideoPlayer();  // closed from the HOME menu during a movie: its sound device and raster, before the renderer's
#endif
    // osw.cpp shuts the audio engine down whatever the state, but it is only initialised in GS_INIT_ONCE
    // (CGame::InitialiseCoreDataAfterRW). Quitting during the start-up movies would reach Shutdown's
    // ReportFrontendAudioEvent, which reads CAEAudioEntity::m_pAudioEventVolumes while it is still NULL: a crash
    // in the original too (AddAudioEvent at 0x4dd5a3). The port skips it until the engine has been set up (#4563).
    if (gGameState > GS_INIT_ONCE)
        AudioEngine.Shutdown();
    FreeVideoModeList();
    RsEventHandler(rsRWTERMINATE, NULL);
#ifdef __SWITCH__
    CdStreamShutdown();  // rsTERMINATE's, before the screen that says the archives are closed. Then it has nothing to do
#endif
    PortWindowDestroy();
    RsEventHandler(rsTERMINATE, NULL);
    PortWindowShutdown();
    CMemoryMgr::Shutdown();
#ifdef __SWITCH__
    PortSwitchLogInfo("[Lifecycle] Quit to the homebrew menu: full teardown in %llu ms",
                      (PortNanoseconds() - quitStart) / 1000000ull);
    PortSwitchDiagLogSummary();
    PortSwitchLogInfo("[Lifecycle] Clean shutdown completed.");
    PortSwitchLogShutdown();
#endif
    return 0;
}
