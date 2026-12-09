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
struct timespec gSwitchLogBoot = {0, 0};

void EnsureSwitchLogLocked()
{
    if (gSwitchLogReady)
        return;
    gSwitchLogReady = true;
    clock_gettime(CLOCK_MONOTONIC, &gSwitchLogBoot);

    const char *userDir = PortUserDirectory();
    if (!userDir || !userDir[0])
        return;

    std::string logPath = std::string(userDir) + "/carlnx.log";
    std::string prevPath = std::string(userDir) + "/carlnx.prev.log";
    struct stat st;
    if (stat(logPath.c_str(), &st) == 0) {
        remove(prevPath.c_str());
        rename(logPath.c_str(), prevPath.c_str());
    }
    gSwitchLogFile = fopen(logPath.c_str(), "w");
    if (gSwitchLogFile) {
        setvbuf(gSwitchLogFile, NULL, _IOLBF, 0);
        fprintf(gSwitchLogFile, "[00:00.000] === CarlNX v0.2.0 BETA Diagnostic Log ===\n");
        fflush(gSwitchLogFile);
    }
}
}  // namespace

extern "C" void PortSwitchGetMemMB(double *outFreeMB, double *outUsedMB, double *outTotalMB)
{
    PortSwitchQuerySysInfo(NULL, NULL, outFreeMB, outUsedMB, outTotalMB);
}

extern "C" void PortSwitchLogInit()
{
    pthread_mutex_lock(&gSwitchLogLock);
    EnsureSwitchLogLocked();
    pthread_mutex_unlock(&gSwitchLogLock);

    int appletType = 0, docked = 0;
    double freeMB = 0.0, usedMB = 0.0, totalMB = 0.0;
    PortSwitchQuerySysInfo(&appletType, &docked, &freeMB, &usedMB, &totalMB);
    PortSwitchLog("[Boot] user_dir=%s applet_type=%d mode=%s mem_free=%.1fMB mem_total=%.1fMB",
                  PortUserDirectory(), appletType,
                  docked ? "Docked" : "Handheld",
                  freeMB, totalMB);
}

extern "C" void PortSwitchLog(const char *format, ...)
{
    if (!format)
        return;
    pthread_mutex_lock(&gSwitchLogLock);
    if (!gSwitchLogReady)
        EnsureSwitchLogLocked();
    if (!gSwitchLogFile) {
        pthread_mutex_unlock(&gSwitchLogLock);
        return;
    }

    struct timespec now = {0, 0};
    clock_gettime(CLOCK_MONOTONIC, &now);
    long long secDiff = (long long)now.tv_sec - (long long)gSwitchLogBoot.tv_sec;
    long long nsecDiff = (long long)now.tv_nsec - (long long)gSwitchLogBoot.tv_nsec;
    long long totalMs = secDiff * 1000LL + nsecDiff / 1000000LL;
    if (totalMs < 0)
        totalMs = 0;
    unsigned int mins = (unsigned int)(totalMs / 60000LL);
    unsigned int secs = (unsigned int)((totalMs / 1000LL) % 60LL);
    unsigned int ms = (unsigned int)(totalMs % 1000LL);

    char msg[1024];
    va_list args;
    va_start(args, format);
    int n = vsnprintf(msg, sizeof(msg), format, args);
    va_end(args);
    if (n > 0) {
        size_t len = (size_t)n < sizeof(msg) ? (size_t)n : sizeof(msg) - 1;
        while (len > 0 && (msg[len - 1] == '\n' || msg[len - 1] == '\r'))
            msg[--len] = '\0';
    }

    fprintf(gSwitchLogFile, "[%02u:%02u.%03u] %s\n", mins, secs, ms, msg);
    fflush(gSwitchLogFile);
    pthread_mutex_unlock(&gSwitchLogLock);
}
#endif
