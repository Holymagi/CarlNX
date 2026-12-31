// Settings in an ini file where the Windows game uses the registry (platform.h), in the port's user folder (paths.cpp).
//
// osw.cpp keeps its values under HKCU\SOFTWARE\Rockstar North Ltd\GTA:San Andreas (OpenSettingsRegistryKey, and
// ReadRegistryValue / WriteRegistryString / WriteRegistryDword on top of it), and reads the user's documents folder
// from Explorer's "Shell Folders" key (InitUserDirectories). Here the first is settings.ini's [GTA:San Andreas]
// section and the second is the user folder itself (paths.cpp). The file is plain "name=value" lines under
// "[section]" headers, rewritten whole on each change: the game sets a handful of values, rarely.
#include "platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>
#include <string>

#ifdef __SWITCH__
#include <errno.h>
#include <pthread.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <time.h>
extern "C" void PortSwitchQuerySysInfo(int *outAppletType, int *outDocked,
                                       double *outFreeMB, double *outUsedMB, double *outTotalMB);
// switch_saltynx.c: NX-FPS overlay reporting for Status Monitor / Ultrahand (settings.ini SaltyNXOverlay, default 0)
extern "C" void PortSwitchSaltyNXInit(int enabled);
#endif

// the compat header's renames: this file works on real paths
#undef fopen

namespace {

typedef std::map<std::string, std::string> Section;
typedef std::map<std::string, Section> Ini;

bool loaded;
Ini settings;

std::string SettingsPath() { return std::string(PortUserDirectory()) + "/settings.ini"; }

std::string Trim(const std::string &text)
{
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return "";
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

void Load()
{
    if (loaded)
        return;
    loaded = true;
    FILE *file = fopen(SettingsPath().c_str(), "r");
    if (!file)
        return;
    char line[1024];
    std::string section;
    while (fgets(line, sizeof(line), file)) {
        std::string text = Trim(line);
        if (text.empty() || text[0] == ';' || text[0] == '#')
            continue;
        if (text[0] == '[') {
            size_t end = text.find(']');
            section = Trim(text.substr(1, end == std::string::npos ? std::string::npos : end - 1));
            continue;
        }
        size_t equals = text.find('=');
        if (equals != std::string::npos)
            settings[section][Trim(text.substr(0, equals))] = Trim(text.substr(equals + 1));
    }
    fclose(file);
}

#ifdef __SWITCH__
int gSettingsSaved;  // the shutdown screen's: how the last Save ended, 1 written, -1 not; 0 there was none
#endif

void Save()
{
    std::string path = SettingsPath();
    std::string temporary = path + ".new";
#ifdef __SWITCH__
    gSettingsSaved = -1;
#endif
    FILE *file = fopen(temporary.c_str(), "w");
    if (!file)
        return;
    fputs("; GTA: San Andreas (Linux port): what the Windows game keeps in the registry\n", file);
    for (Ini::const_iterator section = settings.begin(); section != settings.end(); ++section) {
        fprintf(file, "\n[%s]\n", section->first.c_str());
        for (Section::const_iterator value = section->second.begin(); value != section->second.end(); ++value)
            fprintf(file, "%s=%s\n", value->first.c_str(), value->second.c_str());
    }
#ifdef __SWITCH__
    const bool failed = ferror(file) != 0;
    if (fclose(file) != 0 || failed) {
        remove(temporary.c_str());  // a full card: the file that's there stays whole
        return;
    }
    // libnx fsdev RenameFile fails if destination already exists ("File at new_path already exists")
    remove(path.c_str());
#else
    fclose(file);
#endif
    if (rename(temporary.c_str(), path.c_str()) != 0) {
        remove(temporary.c_str());
        return;
    }
#ifdef __SWITCH__
    gSettingsSaved = 1;
#endif
}

}  // namespace

bool PortSettingsGetString(const char *section, const char *name, char *value, unsigned size)
{
    Load();
    Ini::const_iterator found = settings.find(section);
    if (found == settings.end())
        return false;
    Section::const_iterator entry = found->second.find(name);
    if (entry == found->second.end() || size == 0)
        return false;
    strncpy(value, entry->second.c_str(), size - 1);
    value[size - 1] = '\0';
    return true;
}

bool PortSettingsGetInt(const char *section, const char *name, int *value)
{
    char text[32];
    if (!PortSettingsGetString(section, name, text, sizeof(text)))
        return false;
    *value = (int)strtol(text, NULL, 0);
    return true;
}

void PortSettingsSetString(const char *section, const char *name, const char *value)
{
    Load();
    settings[section][name] = value;
    Save();
}

void PortSettingsSetInt(const char *section, const char *name, int value)
{
    char text[32];
    snprintf(text, sizeof(text), "%d", value);
    PortSettingsSetString(section, name, text);
}

#ifdef __SWITCH__
// ---- carlnx.log's front end: each call formats its line and gives it to switch_diag.c's ring, which a thread of its
// own writes to the SD card. No call here waits for the card but a fatal line's and the shutdown's ----
namespace {
pthread_mutex_t gSwitchLogOpenLock = PTHREAD_MUTEX_INITIALIZER;
bool gSwitchLogOpened = false;
bool gSwitchLogClosed = false;
bool gSwitchLogAtexitRegistered = false;
unsigned long long gSwitchLogBoot = 0;

enum { kMissingDedupSlots = 64, kPoolDedupSlots = 32 };
pthread_mutex_t gMissingPathLock = PTHREAD_MUTEX_INITIALIZER;
unsigned int gMissingPathHashes[kMissingDedupSlots];
int gMissingPathNextSlot = 0;
unsigned int gMissingSuppressedTotal = 0;
unsigned int gMissingOptionalTotal = 0;

unsigned int HashPathCaseInsensitive(const char *s)
{
    unsigned int h = 2166136261u;
    if (!s)
        return h;
    for (; *s; ++s) {
        unsigned char c = (unsigned char)*s;
        if (c >= 'A' && c <= 'Z')
            c = (unsigned char)(c + ('a' - 'A'));
        if (c == '\\')
            c = '/';
        h ^= (unsigned int)c;
        h *= 16777619u;
    }
    return h ? h : 1u;
}

// whether `path` is `name`, or ends in "/name"; '\\' is '/' and case doesn't count
bool PathEndsWith(const char *path, const char *name)
{
    size_t pathLength = strlen(path);
    size_t nameLength = strlen(name);
    if (nameLength > pathLength)
        return false;
    const char *tail = path + (pathLength - nameLength);
    if (tail != path && tail[-1] != '/' && tail[-1] != '\\')
        return false;
    return HashPathCaseInsensitive(tail) == HashPathCaseInsensitive(name);
}

// files the game looks for and does without: the languages not installed, the save slots not used, the shader cache
bool IsOptionalFile(const char *path)
{
    static const char *const names[] = {"FRENCH.GXT", "GERMAN.GXT", "ITALIAN.GXT", "SPANISH.GXT", "scache.txt",
                                        "gta3.ini", "models/generic/player.bmp"};
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); i++)
        if (PathEndsWith(path, names[i]))
            return true;
    char slot[16];
    for (int i = 1; i <= 8; i++) {
        snprintf(slot, sizeof(slot), "GTASAsf%d.b", i);
        if (PathEndsWith(path, slot))
            return true;
    }
    return false;
}

const char *LevelTag(int level)
{
    switch (level) {
    case SWITCH_LOG_WARN:
        return "WARN";
    case SWITCH_LOG_ERROR:
        return "ERROR";
    case SWITCH_LOG_FATAL:
        return "FATAL";
    default:
        return "INFO";
    }
}

// since the first line
unsigned long long UptimeMs()
{
    struct timespec now = {0, 0};
    clock_gettime(CLOCK_MONOTONIC, &now);
    unsigned long long ms = (unsigned long long)now.tv_sec * 1000ull + (unsigned long long)now.tv_nsec / 1000000ull;
    unsigned long long unset = 0;
    __atomic_compare_exchange_n(&gSwitchLogBoot, &unset, ms, false, __ATOMIC_RELAXED, __ATOMIC_RELAXED);
    unsigned long long boot = __atomic_load_n(&gSwitchLogBoot, __ATOMIC_RELAXED);
    return ms > boot ? ms - boot : 0;
}

int gSwitchLogRotated;  // the shutdown screen's: 1 carlnx.prev.log is the last session's, -1 it couldn't be, 0 none

// The last session's log becomes carlnx.prev.log (the name GantonLauncher falls back to), and the older ones move up to
// carlnx.prev4.log, the oldest kept. fsdev's rename() fails when the target exists: it's removed first
void RotateSwitchLogs(const char *userDir, const char *slash)
{
    static const char *const names[] = {"carlnx.log", "carlnx.prev.log", "carlnx.prev2.log", "carlnx.prev3.log",
                                        "carlnx.prev4.log"};
    char from[1024];
    char to[1024];
    struct stat info;

    snprintf(from, sizeof(from), "%s%s%s", userDir, slash, names[0]);
    if (stat(from, &info) != 0)
        return;  // nothing new to keep: the older ones stay where they are
    for (int i = (int)(sizeof(names) / sizeof(names[0])) - 1; i > 0; i--) {
        snprintf(from, sizeof(from), "%s%s%s", userDir, slash, names[i - 1]);
        snprintf(to, sizeof(to), "%s%s%s", userDir, slash, names[i]);
        if (stat(from, &info) != 0)
            continue;
        remove(to);
        const bool moved = rename(from, to) == 0;
        if (i == 1)
            gSwitchLogRotated = moved ? 1 : -1;
    }
}

void OpenSwitchLog()
{
    pthread_mutex_lock(&gSwitchLogOpenLock);
    if (!gSwitchLogOpened && !gSwitchLogClosed) {
        gSwitchLogOpened = true;
        const char *userDir = PortUserDirectory();
        if (userDir && userDir[0]) {
            char logPath[1024];
            size_t dirLen = strlen(userDir);
            bool hasSlash = userDir[dirLen - 1] == '/' || userDir[dirLen - 1] == '\\';
            snprintf(logPath, sizeof(logPath), "%s%scarlnx.log", userDir, hasSlash ? "" : "/");
            RotateSwitchLogs(userDir, hasSlash ? "" : "/");
            PortSwitchDiagOpen(logPath,
#ifdef CARLNX_BETA_BUILD
                               "[00:00.000] [INFO] === CarlNX v" GTASA_NRO_VERSION_STR " BETA Diagnostic Log ===\n");
#else
                               "[00:00.000] [INFO] === CarlNX v" GTASA_NRO_VERSION_STR " Diagnostic Log ===\n");
#endif
        }
    }
    pthread_mutex_unlock(&gSwitchLogOpenLock);
}

void LogLineV(int level, const char *format, va_list args)
{
    if (!format || gSwitchLogClosed)
        return;
    char msg[1024];
    msg[0] = '\0';
    int n = vsnprintf(msg, sizeof(msg), format, args);
    if (n > 0) {
        size_t len = (size_t)n < sizeof(msg) ? (size_t)n : sizeof(msg) - 1;
        while (len > 0 && (msg[len - 1] == '\n' || msg[len - 1] == '\r'))
            msg[--len] = '\0';
    }

    // Avoid duplicate severity tags if caller already prefixed "[INFO] " etc.
    const char *body = msg;
    if (strncmp(body, "[INFO] ", 7) == 0)
        body += 7;
    else if (strncmp(body, "[WARN] ", 7) == 0)
        body += 7;
    else if (strncmp(body, "[ERROR] ", 8) == 0)
        body += 8;
    else if (strncmp(body, "[FATAL] ", 8) == 0)
        body += 8;

    unsigned long long ms = UptimeMs();
    char line[1088];
    int length = snprintf(line, sizeof(line), "[%02u:%02u.%03u] [%s] %s\n", (unsigned)(ms / 60000ull),
                          (unsigned)(ms / 1000ull % 60ull), (unsigned)(ms % 1000ull), LevelTag(level), body);
    if (length <= 0)
        return;
    if (length >= (int)sizeof(line)) {
        length = (int)sizeof(line) - 1;
        line[length - 1] = '\n';
    }
    PortSwitchDiagPush(level, line, (unsigned)length);
    if (level >= SWITCH_LOG_FATAL) {
        OpenSwitchLog();  // a start that failed before PortSwitchLogInit
        PortSwitchDiagFlush();
    }
}

// the settings a report needs, by name: nothing else in settings.ini is logged
void LogSettingsAudit()
{
    static const char *const names[] = {"Renderer", "FrameLimit", "VSync", "FXAA", "ControllerLayout", "StickDeadzone",
                                        "GyroAim", "GyroSensitivity", "GyroInvertY",
                                        "ControllerType", "CameraSensitivity", "AimSensitivity",
                                        "Vibration", "VibrationStrength", "ShowFPS", "ShowWatermark", "DbgActionLog",
                                        "DbgUpscaler", "DbgUpscalerMode", "SaltyNXOverlay",
                                        "WalkmanEnabled", "WalkmanStation", "ButtonMapModernFoot",
                                        "ButtonMapModernCar", "ButtonMapPS2Foot", "ButtonMapPS2Car",
                                        "StreamingBudgetMB"};
    char text[768];
    int used = 0;
    text[0] = '\0';
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        char value[64];
        if (!PortSettingsGetString("GTA:San Andreas", names[i], value, sizeof(value)))
            continue;
        int wrote = snprintf(text + used, sizeof(text) - used, " %s=%s", names[i], value);
        if (wrote < 0 || used + wrote >= (int)sizeof(text))
            break;
        used += wrote;
    }
    PortSwitchLogInfo("[Config] settings.ini:%s", text[0] ? text : " (all defaults)");
}
}  // namespace

extern "C" void PortSwitchGetMemMB(double *outFreeMB, double *outUsedMB, double *outTotalMB)
{
    PortSwitchQuerySysInfo(NULL, NULL, outFreeMB, outUsedMB, outTotalMB);
}

// CarlNX v0.8.1: whether the game has a title's memory (title override or a forwarder: applet type 0, about 3.2 GB) and
// at least SWITCH_MEMORY_RESERVE_MB of it is free. The applet mode has some 400 MB in all
#define SWITCH_FULL_MEMORY_MB    2048.0
#define SWITCH_MEMORY_RESERVE_MB 1024.0
extern "C" int PortSwitchMemoryIsAmple(void)
{
    int appletType = -1;
    double freeMB = 0.0, usedMB = 0.0, totalMB = 0.0;
    PortSwitchQuerySysInfo(&appletType, NULL, &freeMB, &usedMB, &totalMB);
    return appletType == 0 && totalMB >= SWITCH_FULL_MEMORY_MB && freeMB >= SWITCH_MEMORY_RESERVE_MB;
}

// CarlNX v0.8.1: the memory CStreaming may use, in bytes (CStreaming::Init2, once a start). PC's fixed 50 MB is the
// least; with a title's memory it gets an eighth of what's free past the reserve on top, up to 128 MB. It counts the
// files' sizes: on hardware a loaded MB took about 2 MB of the heap. settings.ini's StreamingBudgetMB sets it by hand,
// 50 to 256 (0 or missing: automatic); without a title's memory the 50 MB stay whatever it says
#define SWITCH_STREAMING_MIN_MB      50
#define SWITCH_STREAMING_AUTO_MAX_MB 128
#define SWITCH_STREAMING_SET_MAX_MB  256
extern "C" unsigned PortSwitchStreamingBudget(void)
{
    int appletType = -1;
    double freeMB = 0.0, usedMB = 0.0, totalMB = 0.0;
    PortSwitchQuerySysInfo(&appletType, NULL, &freeMB, &usedMB, &totalMB);

    int budget = SWITCH_STREAMING_MIN_MB;
    int wanted = 0;
    const char *how = "limited memory";
    if (PortSwitchMemoryIsAmple()) {
        if (PortSettingsGetInt("GTA:San Andreas", "StreamingBudgetMB", &wanted) && wanted > 0) {
            how = "settings.ini";
            budget = wanted < SWITCH_STREAMING_SET_MAX_MB ? wanted : SWITCH_STREAMING_SET_MAX_MB;
        } else {
            how = "auto";
            double automatic = SWITCH_STREAMING_MIN_MB + (freeMB - SWITCH_MEMORY_RESERVE_MB) / 8.0;
            budget = automatic < SWITCH_STREAMING_AUTO_MAX_MB ? (int)automatic : SWITCH_STREAMING_AUTO_MAX_MB;
        }
        if (budget < SWITCH_STREAMING_MIN_MB)
            budget = SWITCH_STREAMING_MIN_MB;
    }
    PortSwitchLogInfo("[Streaming] budget=%dMB (%s) applet_type=%d mem_free=%.1fMB mem_total=%.1fMB", budget, how,
                      appletType, freeMB, totalMB);
    return (unsigned)budget * 1024u * 1024u;
}

extern "C" void PortSwitchLogInit()
{
    OpenSwitchLog();
    if (!gSwitchLogAtexitRegistered) {
        gSwitchLogAtexitRegistered = true;
        atexit(PortSwitchLogShutdown);
    }

    int appletType = 0, docked = 0;
    double freeMB = 0.0, usedMB = 0.0, totalMB = 0.0;
    PortSwitchQuerySysInfo(&appletType, &docked, &freeMB, &usedMB, &totalMB);
#ifdef CARLNX_EAX_WATERMARK
    const char *eaxSplash = "ON";
#else
    const char *eaxSplash = "OFF";
#endif
    PortSwitchLogInfo("[Boot] version=%s applet_type=%d mode=%s mem_free=%.1fMB mem_total=%.1fMB eax_watermark=%s",
                      GTASA_NRO_VERSION_STR, appletType, docked ? "Docked" : "Handheld", freeMB, totalMB, eaxSplash);
    PortSwitchLogFingerprint();

    // the streaming budget (PortSwitchStreamingBudget): written, automatic, when missing, so that it's there to edit
    int streamingBudget = 0;
    if (!PortSettingsGetInt("GTA:San Andreas", "StreamingBudgetMB", &streamingBudget))
        PortSettingsSetInt("GTA:San Andreas", "StreamingBudgetMB", 0);

    // SaltyNX overlay reporting: off unless settings.ini says SaltyNXOverlay=1 (the key is written, off, when missing;
    // up to v0.8.0 it was written on, and those files keep it)
    int saltyNXOverlay = 0;
    if (!PortSettingsGetInt("GTA:San Andreas", "SaltyNXOverlay", &saltyNXOverlay))
        PortSettingsSetInt("GTA:San Andreas", "SaltyNXOverlay", 0);
    LogSettingsAudit();
    PortSwitchSaltyNXInit(saltyNXOverlay != 0);
}

extern "C" void PortSwitchLogShutdown()
{
    if (gSwitchLogClosed)
        return;
    if (gMissingSuppressedTotal > 0)
        PortSwitchLogInfo("[FS] Suppressed %u repeated missing-file open attempt(s).", gMissingSuppressedTotal);
    if (gMissingOptionalTotal > 0)
        PortSwitchLogInfo("[FS] Optional files not present: %u open attempt(s) (languages, empty save slots, caches).",
                          gMissingOptionalTotal);
    PortSwitchLogInfo("[Lifecycle] Log flushed and closed cleanly.");
    gSwitchLogClosed = true;
    PortSwitchDiagClose();
}

#define SWITCH_LOG_FORWARD(level)                                                                                      \
    va_list args;                                                                                                      \
    va_start(args, format);                                                                                            \
    LogLineV(level, format, args);                                                                                     \
    va_end(args)

extern "C" void PortSwitchLogLevelV(int level, const char *format, ...) { SWITCH_LOG_FORWARD(level); }

extern "C" void PortSwitchLog(const char *format, ...)
{
    if (!format)
        return;
    int inferredLevel = SWITCH_LOG_INFO;
    if (strstr(format, "FATAL") != NULL)
        inferredLevel = SWITCH_LOG_FATAL;
    else if (strstr(format, "ERROR") != NULL || strstr(format, "FAILED") != NULL || strstr(format, "failed") != NULL)
        inferredLevel = SWITCH_LOG_ERROR;
    else if (strstr(format, "WARN") != NULL)
        inferredLevel = SWITCH_LOG_WARN;
    SWITCH_LOG_FORWARD(inferredLevel);
}

extern "C" void PortSwitchLogInfo(const char *format, ...) { SWITCH_LOG_FORWARD(SWITCH_LOG_INFO); }
extern "C" void PortSwitchLogWarn(const char *format, ...) { SWITCH_LOG_FORWARD(SWITCH_LOG_WARN); }
extern "C" void PortSwitchLogError(const char *format, ...) { SWITCH_LOG_FORWARD(SWITCH_LOG_ERROR); }
extern "C" void PortSwitchLogFatal(const char *format, ...) { SWITCH_LOG_FORWARD(SWITCH_LOG_FATAL); }

extern "C" void PortSwitchLogMissingFile(const char *path, int err)
{
    if (!path || !path[0] || gSwitchLogClosed)
        return;

    // only when it isn't there: one that is and can't be opened is still a warning
    if (err == ENOENT && IsOptionalFile(path)) {
        __atomic_add_fetch(&gMissingOptionalTotal, 1, __ATOMIC_RELAXED);
        return;
    }

    unsigned int h = HashPathCaseInsensitive(path);
    bool alreadyLogged = false;
    pthread_mutex_lock(&gMissingPathLock);
    for (int i = 0; i < kMissingDedupSlots && !alreadyLogged; ++i)
        alreadyLogged = gMissingPathHashes[i] == h;
    if (alreadyLogged) {
        gMissingSuppressedTotal++;
    } else {
        gMissingPathHashes[gMissingPathNextSlot] = h;
        gMissingPathNextSlot = (gMissingPathNextSlot + 1) % kMissingDedupSlots;
    }
    pthread_mutex_unlock(&gMissingPathLock);
    if (!alreadyLogged)
        PortSwitchLogWarn("[FS] Missing file open: %s (errno=%d: %s)", path, err, strerror(err));
}

// an error that can come every frame: logged the 1st, 10th, 100th, ... time
extern "C" bool PortSwitchLogDue(unsigned count)
{
    while (count >= 10 && count % 10 == 0)
        count /= 10;
    return count == 1;
}

static int gReportSaved;  // the shutdown screen's: how the session's last report ended, 1 written, -1 not; 0 none
static unsigned long long gReportBytes;

// a report the player asked for (the benchmark's), added to the end of a file in the port's own folder, the one above
// PortUserDirectory's. One short write on the main thread, never while something is measured. 1 when it is written
extern "C" int PortSwitchAppendReport(const char *name, const char *text)
{
    gReportSaved = -1;
    std::string path = PortUserDirectory();
    const size_t slash = path.rfind('/');
    if (slash != std::string::npos)
        path.erase(slash);
    path += "/";
    path += name;
    FILE *file = fopen(path.c_str(), "ab");
    if (!file) {
        PortSwitchLogWarn("[FS] %s: can't be opened (errno=%d)", name, errno);
        return 0;
    }
    const size_t size = strlen(text);
    const bool written = fwrite(text, 1, size, file) == size;
    if (fclose(file) != 0 || !written)
        return 0;
    struct stat info;
    gReportBytes = stat(path.c_str(), &info) == 0 ? (unsigned long long)info.st_size : 0;
    gReportSaved = 1;
    return 1;
}

// What became of the session's files, for the shutdown screen (switch_pcb.c)
extern "C" int PortSwitchSettingsSaved(void) { return gSettingsSaved; }
extern "C" int PortSwitchLogRotated(void) { return gSwitchLogRotated; }
extern "C" int PortSwitchReportSaved(unsigned long long *outBytes)
{
    *outBytes = gReportBytes;
    return gReportSaved;
}

// The shaders the game has needed so far, by their flags (rq/RQShader.h), one to a line, in the user folder: the next
// start makes them behind its loading screen (osw_linux.cpp's SwitchPrewarmShaders). A line at the end has their count
// and hash, so a file cut short or edited is left alone rather than turned into shaders. A new number in the header
// drops the old files, for when the flags' meaning changes
static const char kShaderListHeader[] = "CarlNX shaders 1";

static std::string ShaderListPath() { return std::string(PortUserDirectory()) + "/carlnx_shaders.txt"; }

static unsigned HashShaderFlags(unsigned hash, unsigned flags)
{
    for (int i = 0; i < 4; i++)
        hash = (hash ^ (flags >> (8 * i) & 0xff)) * 16777619u;
    return hash;
}

static int ReadShaderListFile(const std::string &path, unsigned *out, int max)
{
    FILE *file = fopen(path.c_str(), "rb");
    if (!file)
        return 0;
    char line[64];
    int count = 0;
    unsigned hash = 2166136261u;
    bool whole = false;
    if (fgets(line, sizeof(line), file) && Trim(line) == kShaderListHeader) {
        while (fgets(line, sizeof(line), file)) {
            unsigned flags, fileHash;
            int fileCount;
            if (sscanf(line, "end %d %x", &fileCount, &fileHash) == 2) {
                whole = fileCount == count && fileHash == hash;
                break;
            }
            if (count >= max || sscanf(line, "%x", &flags) != 1)
                break;
            out[count++] = flags;
            hash = HashShaderFlags(hash, flags);
        }
    }
    fclose(file);
    if (!whole)
        PortSwitchLogWarn("[Shaders] %s isn't whole: not used", path.c_str());
    return whole ? count : 0;
}

extern "C" int PortSwitchReadShaderList(unsigned *out, int max)
{
    const std::string path = ShaderListPath();
    const int count = ReadShaderListFile(path, out, max);
    // the new file, if the last write ended between the old one's removal and its renaming
    return count > 0 ? count : ReadShaderListFile(path + ".new", out, max);
}

extern "C" int PortSwitchWriteShaderList(const unsigned *flags, int count)
{
    const std::string path = ShaderListPath(), fresh = path + ".new";
    FILE *file = fopen(fresh.c_str(), "wb");
    if (!file) {
        PortSwitchLogWarn("[Shaders] %s can't be written (errno=%d)", fresh.c_str(), errno);
        return 0;
    }
    unsigned hash = 2166136261u;
    fprintf(file, "%s\n", kShaderListHeader);
    for (int i = 0; i < count; i++) {
        fprintf(file, "%08x\n", flags[i]);
        hash = HashShaderFlags(hash, flags[i]);
    }
    fprintf(file, "end %d %08x\n", count, hash);
    const bool written = !ferror(file);
    if (fclose(file) != 0 || !written) {
        PortSwitchLogWarn("[Shaders] %s wasn't written whole", fresh.c_str());
        remove(fresh.c_str());
        return 0;
    }
    remove(path.c_str());  // the SD card's rename doesn't replace a file (EEXIST)
    if (rename(fresh.c_str(), path.c_str()) != 0) {
        PortSwitchLogWarn("[Shaders] %s can't be renamed (errno=%d)", fresh.c_str(), errno);
        return 0;
    }
    return 1;
}

// CPool::New with no slot left (Templates/Pool.h). `type` is New's signature, which names the pool's class
extern "C" void PortSwitchNotePoolFull(const void *pool, int size, const char *type)
{
    static const void *pools[kPoolDedupSlots];
    static unsigned counts[kPoolDedupSlots];
    for (int i = 0; i < kPoolDedupSlots; i++) {
        const void *seen = NULL;
        if (!__atomic_compare_exchange_n(&pools[i], &seen, pool, false, __ATOMIC_RELAXED, __ATOMIC_RELAXED) &&
            seen != pool)
            continue;
        unsigned count = __atomic_add_fetch(&counts[i], 1, __ATOMIC_RELAXED);
        if (PortSwitchLogDue(count))
            PortSwitchLogWarn("[Pool] full: all %d slots used, %u time(s): %s", size, count, type);
        return;
    }
}
#endif
