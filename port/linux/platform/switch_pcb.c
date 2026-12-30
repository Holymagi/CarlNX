#ifdef __SWITCH__
// CarlNX v0.9.1: the text screens of the start and the end, in the manner of an arcade board's.
//
// Everything is drawn into one picture in memory with one font and filled rectangles, so nothing here needs a file of
// the game's or of its own. PcbRunBoot's and PcbRunShutdown's caller shows the picture with GL (switch_boot.c). The error screen is up before
// there's a window, and shows it itself through libnx's framebuffer; libnx's console is never opened.
#include <malloc.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <switch.h>

#include "dialog_font.h"
#include "switch_pcb.h"

extern void PortSwitchLogInfo(const char *format, ...);
extern void PortSwitchLogWarn(const char *format, ...);

// platform.h's
void PortSwitchPlayBootErrorBeep(void);
void PortSwitchStopBootErrorBeep(void);
void PortSwitchShowBootError(int folderMissing);

// ---- the picture ----

#define PCB_RGB(r, g, b) (0xFF000000u | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r))

static const uint32_t kBlack  = PCB_RGB(0, 0, 0);
static const uint32_t kWhite  = PCB_RGB(255, 255, 255);
static const uint32_t kRed    = PCB_RGB(255, 24, 24);
static const uint32_t kGreen  = PCB_RGB(64, 224, 96);
static const uint32_t kYellow = PCB_RGB(255, 226, 0);
static const uint32_t kGrey   = PCB_RGB(150, 150, 150);

enum
{
    GLYPH_H   = 16,
    ADVANCE   = 9,   // the glyphs are 8 wide
    ROW       = 23,
    MARGIN_X  = 48,
    MARGIN_Y  = 56,
    COLUMN_2  = 424,
    FRAME_MS  = 16,
};

static uint32_t *s_pixels;

static bool OpenPicture(void)
{
    if (!s_pixels)
        s_pixels = (uint32_t *)malloc(PCB_W * PCB_H * sizeof(uint32_t));
    return s_pixels != NULL;
}

static void ClosePicture(void)
{
    free(s_pixels);
    s_pixels = NULL;
}

static void FillRect(int x, int y, int w, int h, uint32_t colour)
{
    const int right = x + w < PCB_W ? x + w : PCB_W, bottom = y + h < PCB_H ? y + h : PCB_H;
    for (int py = y > 0 ? y : 0; py < bottom; py++) {
        for (int px = x > 0 ? x : 0; px < right; px++)
            s_pixels[py * PCB_W + px] = colour;
    }
}

static void ClearPicture(void)
{
    FillRect(0, 0, PCB_W, PCB_H, kBlack);
}

// a hollow rectangle, its lines `line` thick and inside of it
static void DrawBox(int x, int y, int w, int h, int line, uint32_t colour)
{
    FillRect(x, y, w, line, colour);
    FillRect(x, y + h - line, w, line, colour);
    FillRect(x, y, line, h, colour);
    FillRect(x + w - line, y, line, h, colour);
}

// black stripes at 45 degrees over what's there
static void DrawHazard(int x, int y, int w, int h)
{
    enum { STRIPE = 12 };
    for (int row = 0; row < h; row++) {
        for (int column = 0; column < w; column++) {
            if (((column + row) / STRIPE) & 1)
                FillRect(x + column, y + row, 1, 1, kBlack);
        }
    }
}

static int TextWidth(const char *text)
{
    return (int)strlen(text) * ADVANCE;
}

static void DrawText(int x, int y, const char *text, uint32_t colour)
{
    for (; *text; text++, x += ADVANCE) {
        const unsigned char ch = (unsigned char)*text;
        const unsigned char *glyph = dialogFont[ch >= 32 && ch < 127 ? ch - 32 : '?' - 32];
        for (int row = 0; row < GLYPH_H; row++) {
            for (int column = 0; column < 8; column++) {
                if (glyph[row] & (0x80 >> column))
                    FillRect(x + column, y + row, 1, 1, colour);
            }
        }
    }
}

static void DrawCentred(int y, const char *text, uint32_t colour)
{
    DrawText((PCB_W - TextWidth(text)) / 2, y, text, colour);
}

// ---- time and buttons ----

static uint64_t NowMs(void)
{
    return armTicksToNs(armGetSystemTick()) / 1000000ull;
}

// The buttons of any controller. What was already down at the start (the A that began the game from the homebrew menu)
// is no press until it has been up: a controller's state comes in over the first moments
enum { SETTLE_MS = 300 };

typedef struct
{
    PadState pad;
    uint64_t openedAt;
    u64      held, pressed;
} Buttons;

static void OpenButtons(Buttons *buttons)
{
    memset(buttons, 0, sizeof(*buttons));
    padInitializeAny(&buttons->pad);
    padUpdate(&buttons->pad);
    buttons->openedAt = NowMs();
}

static void ReadButtons(Buttons *buttons)
{
    padUpdate(&buttons->pad);
    const bool settled = NowMs() - buttons->openedAt >= SETTLE_MS;
    buttons->held    = settled ? padGetButtons(&buttons->pad) : 0;
    buttons->pressed = settled ? padGetButtonsDown(&buttons->pad) : 0;
}

// ---- the boot error's beep ----
//
// 430 ms of 1710 Hz and 130 ms of silence, over and over: on, off, on, off. audout takes 48000 Hz in two channels, so
// both get the same. 1710 Hz is 57 whole waves in 1600 samples, and the phase is counted in those: the pitch is exact.
// Nothing else may have the console's sound while it's open; OpenAL opens it only after these screens
enum
{
    BEEP_RATE    = 48000,
    BEEP_WAVES   = 57,
    BEEP_PERIOD  = 1600,
    BEEP_ON      = BEEP_RATE * 430 / 1000,
    BEEP_OFF     = BEEP_RATE * 130 / 1000,
    BEEP_RAMP    = BEEP_RATE * 3 / 1000,  // so the ends don't click
    BEEP_LEVEL   = 9000,                  // of 32767
    BEEP_BUFFERS = 2,
    BEEP_BYTES   = (BEEP_ON + BEEP_OFF) * 2 * (int)sizeof(s16),
    BEEP_SPACE   = (BEEP_BYTES + 0xFFF) & ~0xFFF,
};
_Static_assert(BEEP_RATE * BEEP_WAVES == 1710 * BEEP_PERIOD, "the beep is 1710 Hz");

static bool           s_beepOpen, s_beepFailed;
static AudioOutBuffer s_beepBuffers[BEEP_BUFFERS];

static void MakeBeep(s16 *out)
{
    memset(out, 0, BEEP_SPACE);
    for (int i = 0; i < BEEP_ON; i++) {
        const int phase = i * BEEP_WAVES % BEEP_PERIOD;
        const int edge  = i < BEEP_ON - 1 - i ? i : BEEP_ON - 1 - i;
        const float ramp = edge < BEEP_RAMP ? (float)edge / BEEP_RAMP : 1.0f;
        const s16 value = (s16)(BEEP_LEVEL * ramp * sinf(2.0f * (float)M_PI * phase / BEEP_PERIOD));
        out[i * 2] = out[i * 2 + 1] = value;
    }
}

void PortSwitchStopBootErrorBeep(void)
{
    if (s_beepOpen) {
        audoutStopAudioOut();
        audoutExit();
        s_beepOpen = false;
    }
    // only now: until the service is closed, it may still read them
    for (int i = 0; i < BEEP_BUFFERS; i++) {
        free(s_beepBuffers[i].buffer);
        memset(&s_beepBuffers[i], 0, sizeof(s_beepBuffers[i]));
    }
    s_beepFailed = false;
}

static bool StartBeep(void)
{
    Result rc = audoutInitialize();
    if (R_FAILED(rc)) {
        PortSwitchLogWarn("[Boot] beep: audout didn't open (0x%x)", (unsigned)rc);
        return false;
    }
    s_beepOpen = true;
    if (audoutGetSampleRate() != BEEP_RATE || audoutGetChannelCount() != 2) {
        PortSwitchLogWarn("[Boot] beep: audout is at %u Hz with %u channels", (unsigned)audoutGetSampleRate(),
                          (unsigned)audoutGetChannelCount());
        return false;
    }
    rc = audoutStartAudioOut();
    for (int i = 0; i < BEEP_BUFFERS && R_SUCCEEDED(rc); i++) {
        s16 *samples = (s16 *)memalign(0x1000, BEEP_SPACE);
        if (!samples)
            return false;
        MakeBeep(samples);
        s_beepBuffers[i].buffer      = samples;
        s_beepBuffers[i].buffer_size = BEEP_SPACE;
        s_beepBuffers[i].data_size   = BEEP_BYTES;
        rc = audoutAppendAudioOutBuffer(&s_beepBuffers[i]);
    }
    if (R_FAILED(rc))
        PortSwitchLogWarn("[Boot] beep: audout didn't start (0x%x)", (unsigned)rc);
    return R_SUCCEEDED(rc);
}

// Starts the beep, and keeps it going: called in every turn of a screen's loop, until PortSwitchStopBootErrorBeep.
// A buffer lasts 560 ms, so a late turn isn't heard
void PortSwitchPlayBootErrorBeep(void)
{
    if (s_beepFailed)
        return;
    if (!s_beepOpen) {
        if (!StartBeep()) {
            PortSwitchStopBootErrorBeep();
            s_beepFailed = true;  // once is enough to say so
        }
        return;
    }
    for (int i = 0; i < BEEP_BUFFERS; i++) {
        AudioOutBuffer *released = NULL;
        u32 count = 0;
        if (R_FAILED(audoutGetReleasedAudioOutBuffer(&released, &count)) || count == 0 || !released)
            break;
        audoutAppendAudioOutBuffer(released);
    }
}

// ---- what the screens share ----

static const PcbHost *s_host;
static bool           s_closing;

static void Present(void)
{
    s_host->present(s_host->user, s_pixels);
}

// one turn of a screen's loop. false: the program is to close
static bool Turn(Buttons *buttons)
{
    svcSleepThread(FRAME_MS * 1000000ll);
    if (!s_host->pump(s_host->user))
        s_closing = true;
    ReadButtons(buttons);
    return !s_closing;
}

static void DrawSpinner(uint64_t now)
{
    static const char *const kFrames[] = {"/", "-", "\\", "-"};
    const int x = PCB_W - 94, y = PCB_H - 56;
    FillRect(x, y, ADVANCE, GLYPH_H, kBlack);
    DrawText(x, y, kFrames[now / 125 % 4], kWhite);
}

static const char *FirmwareText(const PcbUnitInfo *unit)
{
    return unit->firmware && unit->firmware[0] ? unit->firmware : "UNKNOWN";
}

// ---- the test menu ----

static void DrawPair(int row, const char *name, const char *value)
{
    const int y = MARGIN_Y + row * ROW;
    DrawText(MARGIN_X + 56, y, name, kWhite);
    DrawText(MARGIN_X + 56 + 17 * ADVANCE, y, ":", kWhite);
    DrawText(MARGIN_X + 56 + 21 * ADVANCE, y, value, kWhite);
}

static void RunSoundTest(Buttons *buttons)
{
    ClearPicture();
    DrawText(MARGIN_X + 38, MARGIN_Y, "AUDIO / SOUND TEST", kWhite);
    DrawPair(2, "SOUND", "BOOT ERROR BEEP");
    DrawPair(3, "TONE", "1710 HZ");
    DrawPair(4, "PATTERN", "430 MS ON / 130 MS OFF");
    DrawPair(5, "OUTPUT", "48000 HZ, SAME IN BOTH CHANNELS");
    DrawCentred(PCB_H - 70, "[B] : STOP AND RETURN", kWhite);

    PortSwitchPlayBootErrorBeep();
    const bool playing = !s_beepFailed;
    DrawText(MARGIN_X + 56, MARGIN_Y + 7 * ROW, "STATUS", kWhite);
    DrawText(MARGIN_X + 56 + 17 * ADVANCE, MARGIN_Y + 7 * ROW, ":", kWhite);
    DrawText(MARGIN_X + 56 + 21 * ADVANCE, MARGIN_Y + 7 * ROW, playing ? "PLAYING" : "NO SOUND OUTPUT",
             playing ? kYellow : kRed);
    Present();
    while (Turn(buttons) && !(buttons->pressed & HidNpadButton_B))
        PortSwitchPlayBootErrorBeep();
    PortSwitchStopBootErrorBeep();
}

// Only what works is listed: the picture, image and controller tests join it later
static void RunTestMenu(Buttons *buttons, const PcbUnitInfo *unit)
{
    static const char *const kItems[] = {"AUDIO / SOUND TEST", "EXIT & BOOT GAME"};
    enum { NUM_ITEMS = sizeof(kItems) / sizeof(kItems[0]) };
    int selected = 0, shownSelected = -1, shownSecond = -1;

    while (Turn(buttons)) {
        if (buttons->pressed & HidNpadButton_AnyUp)
            selected = (selected + NUM_ITEMS - 1) % NUM_ITEMS;
        else if (buttons->pressed & HidNpadButton_AnyDown)
            selected = (selected + 1) % NUM_ITEMS;
        else if (buttons->pressed & HidNpadButton_B)
            return;
        else if (buttons->pressed & HidNpadButton_A) {
            if (selected == NUM_ITEMS - 1)
                return;
            RunSoundTest(buttons);
            shownSelected = -1;
            continue;
        }

        const time_t clock = time(NULL);
        struct tm local;
        localtime_r(&clock, &local);
        if (selected == shownSelected && local.tm_sec == shownSecond)
            continue;
        shownSelected = selected;
        shownSecond   = local.tm_sec;

        char text[64];
        ClearPicture();
        DrawText(MARGIN_X + 38, MARGIN_Y, "TEST MENU (CARLNX UNIT)", kWhite);
        for (int i = 0; i < NUM_ITEMS; i++) {
            const int y = MARGIN_Y + (2 + i) * ROW;
            if (i == selected)
                DrawText(MARGIN_X - 8, y, ">", kYellow);
            DrawText(MARGIN_X + 18, y, kItems[i], i == selected ? kYellow : kWhite);
        }

        int row = 2 + NUM_ITEMS + 2;
        DrawPair(row++, "CLI TRIGGER", "HOLD L3 + R3 ON BOOT");
        static const char *const kDays[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
        snprintf(text, sizeof(text), "%04d/%02d/%02d (%s) %02d:%02d:%02d", local.tm_year + 1900, local.tm_mon + 1,
                 local.tm_mday, kDays[(unsigned)local.tm_wday % 7u], local.tm_hour, local.tm_min, local.tm_sec);
        DrawPair(row++, "TIME", text);
        DrawPair(row++, "HW MODEL", unit->model);
        DrawPair(row++, "HOS VERSION", FirmwareText(unit));
        snprintf(text, sizeof(text), "CARLNX-%s-NX-AARCH64", unit->version);
        DrawPair(row++, "SOFT VER", text);
        DrawPair(row++, "MODE", "STRICTLY BYOA / GPL-3.0");
        DrawCentred(PCB_H - 70, "D-PAD : SELECT    [A] BUTTON : ENTER    [B] : EXIT", kWhite);
        Present();
    }
}

// ---- the boot check ----

enum { WAIT_SECONDS = 10, REVEAL_MS = 50 };

typedef struct
{
    int         row, indent;
    const char *name;
    char        value[40];
    uint32_t    colour;  // the value's
} CheckLine;

enum { MAX_LINES = 24 };
static CheckLine s_lines[MAX_LINES];
static int      s_lineCount;

static CheckLine *AddLine(int row, int indent, const char *name, const char *value, bool bad)
{
    CheckLine *line = &s_lines[s_lineCount++];
    line->row    = row;
    line->indent = indent;
    line->name   = name;
    line->colour = bad ? kRed : kWhite;
    snprintf(line->value, sizeof(line->value), "%s", value);
    return line;
}

static bool AddFile(int row, const char *shown, const char *path)
{
    const bool there = PortSwitchFileIsThere(path) != 0;
    AddLine(row, 0, shown, there ? "OK" : "MISSING", !there);
    return there;
}

static void DrawCheckLine(const CheckLine *line)
{
    const int y = MARGIN_Y + line->row * ROW;
    FillRect(COLUMN_2, y, (int)sizeof(line->value) * ADVANCE, GLYPH_H, kBlack);
    DrawText(MARGIN_X + line->indent * 2 * ADVANCE, y, line->name, kWhite);
    DrawText(COLUMN_2, y, line->value, line->colour);
}

// Each line says what was found at this start. Returns the countdown's
static CheckLine *CheckUnit(const PcbUnitInfo *unit)
{
    char text[40];
    s_lineCount = 0;

    AddLine(2, 0, "BOOT CHECK", "POWER ON", false);
    AddLine(3, 0, "UNIT MODE CHECK", unit->titleMode ? "TITLE TAKEOVER" : "APPLET MODE", !unit->titleMode);
    AddLine(4, 1, "HARDWARE MODEL", unit->model, false);
    char *letter = s_lines[s_lineCount - 1].value;
    for (; *letter; letter++) {
        if (*letter >= 'a' && *letter <= 'z')
            *letter = (char)(*letter - 'a' + 'A');
    }
    AddLine(5, 1, "HOS VERSION", FirmwareText(unit), false);

    CheckLine *assets = AddLine(7, 0, "BYOA ASSET CHECK", "", false);
    bool all = AddFile(8, "MODELS/GTA3.IMG", "models/gta3.img");
    all = AddFile(9, "AUDIO/SFX/GENRL", "audio/sfx/genrl") && all;
    all = AddFile(10, "DATA/DEFAULT.DAT", "data/default.dat") && all;
    all = AddFile(11, "TEXT/AMERICAN.GXT", "text/american.gxt") && all;
    snprintf(assets->value, sizeof(assets->value), "%s", all ? "OK" : "INCOMPLETE");
    assets->colour = all ? kWhite : kRed;
    snprintf(text, sizeof(text), "%d BUILT-IN", unit->shaders);
    AddLine(12, 0, "SHADER PREWARM", text, false);

    // opened and closed again: OpenAL takes the output later
    const Result rc = audoutInitialize();
    if (R_SUCCEEDED(rc)) {
        snprintf(text, sizeof(text), "%uKHZ OK", (unsigned)audoutGetSampleRate() / 1000u);
        audoutExit();
    } else {
        snprintf(text, sizeof(text), "FAILED (0x%X)", (unsigned)rc);
    }
    AddLine(14, 0, "AUDIO OUTPUT CHECK", text, R_FAILED(rc));
    AddLine(15, 0, "SALTYNX OVERLAY", unit->overlay > 0 ? "OK" : unit->overlay < 0 ? "WAITING" : "OFF",
            unit->overlay == 0);
    AddLine(16, 0, "DEBUG UPSCALER", unit->upscaler, strcmp(unit->upscaler, "OFF") == 0);
    AddLine(17, 1, "HD RUMBLE CHECK", unit->rumble ? "OK" : "NOT FOUND", !unit->rumble);
    AddLine(18, 1, "SAVE COMPAT CHECK", "PC v1.0", false);
    return AddLine(20, 0, "BOOT WAIT TIMER", "", false);
}

enum { PROMPT_Y = PCB_H - 92 };  // the two centred lines at the bottom

static PcbBootResult RunBootCheck(const PcbUnitInfo *unit)
{
    static const u64 kTestButtons = HidNpadButton_StickL | HidNpadButton_StickR;
    char text[96];
    Buttons buttons;
    OpenButtons(&buttons);
    CheckLine *timer = CheckUnit(unit);

    ClearPicture();
    snprintf(text, sizeof(text), "CARLNX PROJECT GANTON PCB BOOT UP v%s", unit->version);
    DrawText(MARGIN_X, MARGIN_Y, text, kWhite);

    // time spent away (HOME, sleep) isn't counted: a turn is at most 100 ms of it
    int waited = 0, shownLines = 0, shownLeft = -1, shownSpin = -1;
    uint64_t last = NowMs();
    while (Turn(&buttons)) {
        const uint64_t now = NowMs();
        waited += now - last < 100 ? (int)(now - last) : 100;
        last = now;

        if ((buttons.held & kTestButtons) == kTestButtons) {
            PortSwitchLogInfo("[Boot] test menu opened");
            RunTestMenu(&buttons, unit);
            return s_closing ? PCB_BOOT_CLOSED : PCB_BOOT_TESTED;
        }
        if (buttons.pressed & (HidNpadButton_A | HidNpadButton_Plus))
            return PCB_BOOT_SKIPPED;
        if (waited >= WAIT_SECONDS * 1000)
            return PCB_BOOT_TIMEOUT;

        const int left = WAIT_SECONDS - waited / 1000;
        const int spin = (int)(now / 125 % 4);
        int lines = waited / REVEAL_MS;
        if (lines > s_lineCount)
            lines = s_lineCount;
        if (lines == shownLines && left == shownLeft && spin == shownSpin)
            continue;
        if (left != shownLeft) {
            snprintf(timer->value, sizeof(timer->value), "%d SEC", left);
            snprintf(text, sizeof(text), "PRESS L3 + R3 TO ENTER TEST MODE  (BOOTING IN %ds)", left);
            FillRect(0, PROMPT_Y, PCB_W, GLYPH_H, kBlack);
            DrawCentred(PROMPT_Y, text, kRed);
            DrawCentred(PROMPT_Y + ROW, "[A] OR [+] : BOOT NOW", kGrey);
        }
        for (int i = shownLines; i < lines; i++)
            DrawCheckLine(&s_lines[i]);
        if (lines == s_lineCount && left != shownLeft)
            DrawCheckLine(timer);
        DrawSpinner(now);
        Present();
        shownLines = lines;
        shownLeft  = left;
        shownSpin  = spin;
    }
    return PCB_BOOT_CLOSED;
}

PcbBootResult PcbRunBoot(const PcbHost *host, const PcbUnitInfo *unit)
{
    if (!OpenPicture())
        return PCB_BOOT_SKIPPED;
    s_host    = host;
    s_closing = false;
    const PcbBootResult result = RunBootCheck(unit);
    ClosePicture();
    s_host = NULL;
    return result;
}

// ---- CarlNX v1.0.0: the shutdown check, the boot check's counterpart ----

enum { SHUTDOWN_SECONDS = 2, SHUTDOWN_REVEAL_MS = 20 };

static void AddSavedFile(int row, const char *name, int saved, unsigned long long bytes)
{
    char text[40];
    if (saved > 0)
        snprintf(text, sizeof(text), "SAVED (%llu KB)", (bytes + 1023ull) / 1024ull);
    else
        snprintf(text, sizeof(text), "%s", saved < 0 ? "WRITE FAILED" : "OFF");
    CheckLine *line = AddLine(row, 0, name, text, saved < 0);
    if (saved > 0)
        line->colour = kGreen;
}

// Each line says how that part really ended. Returns the countdown's; *outFailed: how many of them are red
static CheckLine *CheckShutdown(const PcbShutdownInfo *info, int *outFailed)
{
    char text[40];
    s_lineCount = 0;

    AddLine(2, 0, "SHUTDOWN CHECK", "POWER OFF", false);
    CheckLine *status = AddLine(3, 0, "EXIT STATUS", "", false);
    AddLine(4, 1, "GTA SAN ANDREAS ENGINE", "STOPPED", false);  // its loop is over, or this wouldn't run
    AddLine(5, 1, "HD RUMBLE CHECK", info->rumble > 0 ? "STOPPED" : info->rumble < 0 ? "NOT STOPPED" : "OFF",
            info->rumble < 0);

    AddLine(7, 0, "SDMC STORAGE FLUSH", info->flushed ? "OK" : "FAILED", !info->flushed);
    AddLine(8, 0, "CONFIG (SETTINGS.INI)",
            info->config > 0 ? "FLUSHED" : info->config < 0 ? "WRITE FAILED" : "UNCHANGED", info->config < 0);
    AddSavedFile(9, "USER/CARLNX.LOG", info->log > 0 ? 1 : -1, info->logBytes);  // it is always wanted
    AddLine(10, 0, "USER/CARLNX.PREV.LOG",
            info->previousLog > 0 ? "ROTATED OK" : info->previousLog < 0 ? "NOT ROTATED" : "NONE",
            info->previousLog < 0);
    AddSavedFile(11, "CARLNX_BENCHMARK.TXT", info->report, info->reportBytes);
    if (info->archivesOpen > 0)
        snprintf(text, sizeof(text), "%d ARCHIVES STILL OPEN", info->archivesOpen);
    else if (info->archives > 0)
        snprintf(text, sizeof(text), "CLOSED (%d ARCHIVES)", info->archives);
    else
        snprintf(text, sizeof(text), "NOT OPENED");
    AddLine(12, 0, "GAME DATA DIRECTORY", text, info->archivesOpen > 0);

    if (info->audio != 0)
        snprintf(text, sizeof(text), "%dKHZ %s", info->audioRate / 1000, info->audio > 0 ? "STOPPED" : "STILL OPEN");
    else
        snprintf(text, sizeof(text), "NOT STARTED");
    AddLine(14, 0, "AUDIO SUBSYSTEM (OPENAL)", text, info->audio < 0);
    // this screen is drawn with GL: what has ended is the game's own drawing
    AddLine(15, 0, "OPENGL ES 3.2 (MESA)", info->renderStopped ? "RENDER THREAD STOPPED" : "RENDER THREAD RUNNING",
            !info->renderStopped);
    if (info->textures > 0)
        snprintf(text, sizeof(text), "%u TEXTURES (FREED %s)", info->textures, info->toHome ? "BY HOS" : "WITH GL");
    else
        snprintf(text, sizeof(text), "0 IN USE (OK)");
    AddLine(16, 1, "SHADER & GPU BUFFERS", text, false);
    AddLine(17, 1, "SALTYNX / DEBUG OVERLAY",
            info->overlay > 0 ? "DETACHED" : info->overlay < 0 ? "NOT DETACHED" : "OFF", info->overlay < 0);

    *outFailed = 0;
    for (int i = 0; i < s_lineCount; i++) {
        if (s_lines[i].colour == kRed) {
            PortSwitchLogWarn("[Lifecycle] shutdown check: %s: %s", s_lines[i].name, s_lines[i].value);
            ++*outFailed;
        }
    }
    snprintf(status->value, sizeof(status->value), "%s", *outFailed ? "EXIT WITH ERRORS" : "CLEAN EXIT");
    status->colour = *outFailed ? kRed : kGreen;
    return AddLine(19, 0, "SHUTDOWN WAIT TIMER", "", false);
}

static void RunShutdownCheck(const PcbShutdownInfo *info)
{
    char text[96];
    int failed;
    Buttons buttons;
    OpenButtons(&buttons);
    CheckLine *timer = CheckShutdown(info, &failed);

    ClearPicture();
    snprintf(text, sizeof(text), "CARLNX PROJECT GANTON PCB SHUTDOWN v%s", info->version);
    DrawText(MARGIN_X, MARGIN_Y, text, kWhite);
    const bool stored = info->flushed && info->config >= 0 && info->log > 0 && info->previousLog >= 0 && info->report >= 0;
    DrawCentred(PROMPT_Y,
                !stored ? "SOME FILES WERE NOT WRITTEN TO SDMC"
                : failed ? "SHUTDOWN FINISHED WITH ERRORS : SEE USER/CARLNX.LOG"
                         : "ALL LOGS & SAVE BUFFERS FLUSHED SAFELY TO SDMC",
                failed ? kRed : kGreen);
    DrawCentred(PROMPT_Y + ROW,
                info->toHome ? "RETURNING TO HOME MENU...  (PRESS [A] TO EXIT NOW)"
                             : "RETURNING TO HOMEBREW MENU...  (PRESS [A] TO EXIT NOW)",
                kGrey);

    // as in RunBootCheck
    int waited = 0, shownLines = 0, shownLeft = -1, shownSpin = -1;
    uint64_t last = NowMs();
    while (Turn(&buttons)) {
        const uint64_t now = NowMs();
        waited += now - last < 100 ? (int)(now - last) : 100;
        last = now;
        if ((buttons.pressed & (HidNpadButton_A | HidNpadButton_Plus)) || waited >= SHUTDOWN_SECONDS * 1000)
            return;

        const int left = SHUTDOWN_SECONDS - waited / 1000;
        const int spin = (int)(now / 125 % 4);
        int lines = waited / SHUTDOWN_REVEAL_MS;
        if (lines > s_lineCount)
            lines = s_lineCount;
        if (lines == shownLines && left == shownLeft && spin == shownSpin)
            continue;
        if (left != shownLeft)
            snprintf(timer->value, sizeof(timer->value), "%d SEC", left);
        for (int i = shownLines; i < lines; i++)
            DrawCheckLine(&s_lines[i]);
        if (lines == s_lineCount && left != shownLeft)
            DrawCheckLine(timer);
        DrawSpinner(now);
        Present();
        shownLines = lines;
        shownLeft  = left;
        shownSpin  = spin;
    }
}

void PcbRunShutdown(const PcbHost *host, const PcbShutdownInfo *info)
{
    if (!OpenPicture())
        return;
    s_host    = host;
    s_closing = false;
    RunShutdownCheck(info);
    ClosePicture();
    s_host = NULL;
}

// ---- the boot error ----

static void FramebufferPresent(void *user, const uint32_t *pixels)
{
    u32 stride = 0;
    unsigned char *out = (unsigned char *)framebufferBegin((Framebuffer *)user, &stride);
    if (!out)
        return;
    for (int y = 0; y < PCB_H; y++)
        memcpy(out + (size_t)y * stride, pixels + y * PCB_W, PCB_W * sizeof(uint32_t));
    framebufferEnd((Framebuffer *)user);
}

static bool AppletPump(void *user)
{
    (void)user;
    return appletMainLoop();
}

static void DrawBootError(bool folderMissing)
{
    enum { BOX_W = 700, HEADER = 36, HAZARD = 96, PAD = 28, LINE = 2 };
    int count = 0, missing = 0;
    const char *name;
    for (int state; (state = PortSwitchNeededFile(count, &name)) >= 0; count++)
        missing += state == 0;
    if (count > 0 && missing == count)
        folderMissing = true;

    const int boxH = HEADER + (count + 7) * ROW + PAD;
    const int x = (PCB_W - BOX_W) / 2, y = (PCB_H - boxH) / 2 - ROW;
    char text[96];

    ClearPicture();
    FillRect(x, y, BOX_W, HEADER, kYellow);
    DrawHazard(x, y, HAZARD, HEADER);
    DrawHazard(x + BOX_W - HAZARD, y, HAZARD, HEADER);
    DrawBox(x, y, BOX_W, boxH, LINE, kYellow);
    snprintf(text, sizeof(text), "CAUTION : BOOT ERROR %02d", folderMissing ? 2 : 1);
    DrawCentred(y + (HEADER - GLYPH_H) / 2, text, kBlack);

    int at = y + HEADER + PAD / 2;
    DrawText(x + PAD, at, folderMissing ? "GAME FOLDER NOT FOUND" : "GAME FILES MISSING OR EMPTY", kWhite);
    at += ROW + ROW / 2;
    for (int i = 0; i < count; i++, at += ROW) {
        const bool there = PortSwitchNeededFile(i, &name) == 1;
        size_t length = 0;
        for (; name[length] && length + 1 < sizeof(text); length++)
            text[length] = name[length] >= 'a' && name[length] <= 'z' ? (char)(name[length] - 'a' + 'A') : name[length];
        text[length] = '\0';
        DrawText(x + PAD, at, text, kWhite);
        DrawText(x + BOX_W - PAD - 7 * ADVANCE, at, there ? "OK" : "MISSING", there ? kWhite : kRed);
    }
    at += ROW / 2;
    DrawText(x + PAD, at, "PATH : SDMC:/SWITCH/CARLNX/", kWhite);
    at += ROW;
    DrawText(x + PAD, at, "LOG  : SDMC:/SWITCH/CARLNX/USER/CARLNX.LOG", kWhite);
    at += ROW + ROW / 2;
    DrawText(x + PAD, at, "COPY THE PC v1.0 FILES AGAIN, OR RUN THE CARLNX INSTALLER", kWhite);
    at += ROW;
    DrawText(x + PAD, at, "SALIN ULANG FILE PC v1.0, ATAU JALANKAN CARLNX INSTALLER", kWhite);
    DrawCentred(y + boxH + ROW, "PRESS (+) OR HOME TO EXIT", kRed);
}

// An install with files missing: the box and the beep, until + or A. SDL has no window yet and none is made after this,
// so the default window is free to be drawn on. The system's error applet would do too, but writes an error report to
// the console's log
void PortSwitchShowBootError(int folderMissing)
{
    static Framebuffer framebuffer;
    static const PcbHost host = {FramebufferPresent, AppletPump, &framebuffer};

    if (!OpenPicture())
        return;
    Result rc = framebufferCreate(&framebuffer, nwindowGetDefault(), PCB_W, PCB_H, PIXEL_FORMAT_RGBA_8888, 2);
    if (R_SUCCEEDED(rc)) {
        rc = framebufferMakeLinear(&framebuffer);
        if (R_FAILED(rc))
            framebufferClose(&framebuffer);
    }
    if (R_FAILED(rc)) {
        PortSwitchLogWarn("[Boot] error screen: no framebuffer (0x%x)", (unsigned)rc);
        ClosePicture();
        return;
    }

    Buttons buttons;
    padConfigureInput(8, HidNpadStyleSet_NpadStandard);  // in the boot check SDL has done it
    s_host    = &host;
    s_closing = false;
    OpenButtons(&buttons);
    DrawBootError(folderMissing != 0);
    Present();
    PortSwitchPlayBootErrorBeep();
    while (Turn(&buttons) && !(buttons.pressed & (HidNpadButton_Plus | HidNpadButton_A)))
        PortSwitchPlayBootErrorBeep();
    PortSwitchStopBootErrorBeep();
    framebufferClose(&framebuffer);
    ClosePicture();
    s_host = NULL;
}
#endif
