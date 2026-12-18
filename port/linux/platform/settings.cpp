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
#include <pthread.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <time.h>
extern "C" void PortSwitchQuerySysInfo(int *outAppletType, int *outDocked,
                                       double *outFreeMB, double *outUsedMB, double *outTotalMB);
// switch_saltynx.c: NX-FPS overlay reporting for Status Monitor / Ultrahand (settings.ini SaltyNXOverlay, default 1)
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

void Save()
{
    std::string path = SettingsPath();
    std::string temporary = path + ".new";
    FILE *file = fopen(temporary.c_str(), "w");
    if (!file)
        return;
    fputs("; GTA: San Andreas (Linux port): what the Windows game keeps in the registry\n", file);
    for (Ini::const_iterator section = settings.begin(); section != settings.end(); ++section) {
        fprintf(file, "\n[%s]\n", section->first.c_str());
        for (Section::const_iterator value = section->second.begin(); value != section->second.end(); ++value)
            fprintf(file, "%s=%s\n", value->first.c_str(), value->second.c_str());
    }
    fclose(file);
#ifdef __SWITCH__
    // libnx fsdev RenameFile fails if destination already exists ("File at new_path already exists")
    remove(path.c_str());
#endif
    if (rename(temporary.c_str(), path.c_str()) != 0)
        remove(temporary.c_str());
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
namespace {
pthread_mutex_t gSwitchLogLock = PTHREAD_MUTEX_INITIALIZER;
FILE *gSwitchLogFile = NULL;
bool gSwitchLogReady = false;
bool gSwitchLogClosed = false;
bool gSwitchLogAtexitRegistered = false;
__thread int gSwitchLogInCall = 0;
struct timespec gSwitchLogBoot = {0, 0};

enum { kMissingDedupSlots = 64 };
unsigned int gMissingPathHashes[kMissingDedupSlots];
unsigned int gMissingPathCounts[kMissingDedupSlots];
int gMissingPathNextSlot = 0;
unsigned int gMissingSuppressedTotal = 0;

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

void FormatUptimeLocked(unsigned int *outMins, unsigned int *outSecs, unsigned int *outMs)
{
    struct timespec now = {0, 0};
    clock_gettime(CLOCK_MONOTONIC, &now);
    long long secDiff = (long long)now.tv_sec - (long long)gSwitchLogBoot.tv_sec;
    long long nsecDiff = (long long)now.tv_nsec - (long long)gSwitchLogBoot.tv_nsec;
    long long totalMs = secDiff * 1000LL + nsecDiff / 1000000LL;
    if (totalMs < 0)
        totalMs = 0;
    *outMins = (unsigned int)(totalMs / 60000LL);
    *outSecs = (unsigned int)((totalMs / 1000LL) % 60LL);
    *outMs = (unsigned int)(totalMs % 1000LL);
}

void SwitchLogAtExitFlush()
{
    PortSwitchLogShutdown();
}

void EnsureSwitchLogLocked()
{
    if (gSwitchLogReady || gSwitchLogClosed)
        return;
    gSwitchLogReady = true;
    clock_gettime(CLOCK_MONOTONIC, &gSwitchLogBoot);

    const char *userDir = PortUserDirectory();
    if (!userDir || !userDir[0])
        return;

    char logPath[1024];
    char prevPath[1024];
    size_t dirLen = strlen(userDir);
    bool hasSlash = (dirLen > 0 && (userDir[dirLen - 1] == '/' || userDir[dirLen - 1] == '\\'));
    snprintf(logPath, sizeof(logPath), "%s%scarlnx.log", userDir, hasSlash ? "" : "/");
    snprintf(prevPath, sizeof(prevPath), "%s%scarlnx.prev.log", userDir, hasSlash ? "" : "/");

    // Crash-safe rotation on Switch fsdev: remove destination first to avoid EEXIST on rename()
    remove(prevPath);
    rename(logPath, prevPath);

    gSwitchLogFile = fopen(logPath, "w");
    if (gSwitchLogFile) {
        setvbuf(gSwitchLogFile, NULL, _IOLBF, 0);
        fprintf(gSwitchLogFile, "[00:00.000] [INFO] === CarlNX v%s BETA Diagnostic Log ===\n",
                GTASA_NRO_VERSION_STR);
        fflush(gSwitchLogFile);
    }
}

void WriteSwitchLogLocked(int level, const char *format, va_list args)
{
    if (!gSwitchLogReady && !gSwitchLogClosed)
        EnsureSwitchLogLocked();
    if (!gSwitchLogFile)
        return;

    unsigned int mins = 0, secs = 0, ms = 0;
    FormatUptimeLocked(&mins, &secs, &ms);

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

    fprintf(gSwitchLogFile, "[%02u:%02u.%03u] [%s] %s\n", mins, secs, ms, LevelTag(level), body);
    if (level >= SWITCH_LOG_WARN)
        fflush(gSwitchLogFile);
}
}  // namespace

extern "C" void PortSwitchGetMemMB(double *outFreeMB, double *outUsedMB, double *outTotalMB)
{
    PortSwitchQuerySysInfo(NULL, NULL, outFreeMB, outUsedMB, outTotalMB);
}

extern "C" void PortSwitchLogInit()
{
    bool registerExit = false;
    pthread_mutex_lock(&gSwitchLogLock);
    EnsureSwitchLogLocked();
    if (!gSwitchLogAtexitRegistered) {
        gSwitchLogAtexitRegistered = true;
        registerExit = true;
    }
    pthread_mutex_unlock(&gSwitchLogLock);

    if (registerExit)
        atexit(SwitchLogAtExitFlush);

    int appletType = 0, docked = 0;
    double freeMB = 0.0, usedMB = 0.0, totalMB = 0.0;
    PortSwitchQuerySysInfo(&appletType, &docked, &freeMB, &usedMB, &totalMB);
#ifdef CARLNX_EAX_WATERMARK
    const char *eaxSplash = "ON";
#else
    const char *eaxSplash = "OFF";
#endif
    PortSwitchLogInfo("[Boot] version=%s user_dir=%s applet_type=%d mode=%s mem_free=%.1fMB mem_total=%.1fMB eax_watermark=%s",
                      GTASA_NRO_VERSION_STR, PortUserDirectory(), appletType,
                      docked ? "Docked" : "Handheld",
                      freeMB, totalMB, eaxSplash);

    // SaltyNX overlay reporting: on unless settings.ini says SaltyNXOverlay=0 (the key is written, on, when missing)
    int saltyNXOverlay = 1;
    if (!PortSettingsGetInt("GTA:San Andreas", "SaltyNXOverlay", &saltyNXOverlay))
        PortSettingsSetInt("GTA:San Andreas", "SaltyNXOverlay", 1);
    PortSwitchSaltyNXInit(saltyNXOverlay != 0);
}

extern "C" void PortSwitchLogShutdown()
{
    if (gSwitchLogInCall)
        return;
    gSwitchLogInCall = 1;
    pthread_mutex_lock(&gSwitchLogLock);
    if (gSwitchLogFile) {
        unsigned int mins = 0, secs = 0, ms = 0;
        FormatUptimeLocked(&mins, &secs, &ms);
        if (gMissingSuppressedTotal > 0) {
            fprintf(gSwitchLogFile, "[%02u:%02u.%03u] [INFO] [FS] Suppressed %u repeated missing-file open attempt(s).\n",
                    mins, secs, ms, gMissingSuppressedTotal);
        }
        fprintf(gSwitchLogFile, "[%02u:%02u.%03u] [INFO] [Lifecycle] Log flushed and closed cleanly.\n",
                mins, secs, ms);
        fflush(gSwitchLogFile);
        fclose(gSwitchLogFile);
        gSwitchLogFile = NULL;
    }
    gSwitchLogClosed = true;
    pthread_mutex_unlock(&gSwitchLogLock);
    gSwitchLogInCall = 0;
}

extern "C" void PortSwitchLogLevelV(int level, const char *format, ...)
{
    if (!format || gSwitchLogClosed || gSwitchLogInCall)
        return;
    gSwitchLogInCall = 1;
    pthread_mutex_lock(&gSwitchLogLock);
    va_list args;
    va_start(args, format);
    WriteSwitchLogLocked(level, format, args);
    va_end(args);
    pthread_mutex_unlock(&gSwitchLogLock);
    gSwitchLogInCall = 0;
}

extern "C" void PortSwitchLog(const char *format, ...)
{
    if (!format || gSwitchLogClosed || gSwitchLogInCall)
        return;
    int inferredLevel = SWITCH_LOG_INFO;
    if (strstr(format, "FATAL") != NULL)
        inferredLevel = SWITCH_LOG_FATAL;
    else if (strstr(format, "ERROR") != NULL || strstr(format, "FAILED") != NULL || strstr(format, "failed") != NULL)
        inferredLevel = SWITCH_LOG_ERROR;
    else if (strstr(format, "WARN") != NULL)
        inferredLevel = SWITCH_LOG_WARN;

    gSwitchLogInCall = 1;
    pthread_mutex_lock(&gSwitchLogLock);
    va_list args;
    va_start(args, format);
    WriteSwitchLogLocked(inferredLevel, format, args);
    va_end(args);
    pthread_mutex_unlock(&gSwitchLogLock);
    gSwitchLogInCall = 0;
}

extern "C" void PortSwitchLogInfo(const char *format, ...)
{
    if (!format || gSwitchLogClosed || gSwitchLogInCall)
        return;
    gSwitchLogInCall = 1;
    pthread_mutex_lock(&gSwitchLogLock);
    va_list args;
    va_start(args, format);
    WriteSwitchLogLocked(SWITCH_LOG_INFO, format, args);
    va_end(args);
    pthread_mutex_unlock(&gSwitchLogLock);
    gSwitchLogInCall = 0;
}

extern "C" void PortSwitchLogWarn(const char *format, ...)
{
    if (!format || gSwitchLogClosed || gSwitchLogInCall)
        return;
    gSwitchLogInCall = 1;
    pthread_mutex_lock(&gSwitchLogLock);
    va_list args;
    va_start(args, format);
    WriteSwitchLogLocked(SWITCH_LOG_WARN, format, args);
    va_end(args);
    pthread_mutex_unlock(&gSwitchLogLock);
    gSwitchLogInCall = 0;
}

extern "C" void PortSwitchLogError(const char *format, ...)
{
    if (!format || gSwitchLogClosed || gSwitchLogInCall)
        return;
    gSwitchLogInCall = 1;
    pthread_mutex_lock(&gSwitchLogLock);
    va_list args;
    va_start(args, format);
    WriteSwitchLogLocked(SWITCH_LOG_ERROR, format, args);
    va_end(args);
    pthread_mutex_unlock(&gSwitchLogLock);
    gSwitchLogInCall = 0;
}

extern "C" void PortSwitchLogFatal(const char *format, ...)
{
    if (!format || gSwitchLogClosed || gSwitchLogInCall)
        return;
    gSwitchLogInCall = 1;
    pthread_mutex_lock(&gSwitchLogLock);
    va_list args;
    va_start(args, format);
    WriteSwitchLogLocked(SWITCH_LOG_FATAL, format, args);
    va_end(args);
    pthread_mutex_unlock(&gSwitchLogLock);
    gSwitchLogInCall = 0;
}

extern "C" void PortSwitchLogMissingFile(const char *path, int err)
{
    if (!path || !path[0] || gSwitchLogClosed || gSwitchLogInCall)
        return;

    unsigned int h = HashPathCaseInsensitive(path);
    gSwitchLogInCall = 1;
    pthread_mutex_lock(&gSwitchLogLock);
    bool alreadyLogged = false;
    for (int i = 0; i < kMissingDedupSlots; ++i) {
        if (gMissingPathHashes[i] == h) {
            gMissingPathCounts[i]++;
            gMissingSuppressedTotal++;
            alreadyLogged = true;
            break;
        }
    }
    if (!alreadyLogged) {
        gMissingPathHashes[gMissingPathNextSlot] = h;
        gMissingPathCounts[gMissingPathNextSlot] = 1;
        gMissingPathNextSlot = (gMissingPathNextSlot + 1) % kMissingDedupSlots;

        if (!gSwitchLogReady && !gSwitchLogClosed)
            EnsureSwitchLogLocked();
        if (gSwitchLogFile) {
            unsigned int mins = 0, secs = 0, ms = 0;
            FormatUptimeLocked(&mins, &secs, &ms);
            fprintf(gSwitchLogFile, "[%02u:%02u.%03u] [WARN] [FS] Missing file open: %s (errno=%d: %s)\n",
                    mins, secs, ms, path, err, strerror(err));
            fflush(gSwitchLogFile);
        }
    }
    pthread_mutex_unlock(&gSwitchLogLock);
    gSwitchLogInCall = 0;
}
#endif
