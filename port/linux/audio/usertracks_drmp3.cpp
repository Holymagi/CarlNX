// Nintendo Switch User Track MP3 decoder (dr_mp3), alongside PC's AEVorbisDecoder (.ogg) and AEWaveDecoder (.wav)
// driven by src/Game/Audio/AEUserRadioTrackManager.cpp scanning sdmc:/switch/CarlNX/user/User Tracks/.
#include "../platform/platform.h"

#include <windows.h>

#include "Audio/AEDataStream.h"
#include "Audio/AEStreamingDecoder.h"
#include "Audio/AudioFileQT.h"
#include "Audio/AEWMADecoder.h"

#undef fopen
#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#include "dr_mp3.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

namespace {

const long MIN_TRACK_LENGTH_MS = 7000;
const size_t FILE_IO_BUFFER_BYTES = 65536;
// CarlNX v0.5.0: the seek table (tPortAudioFile::Seek). dr_mp3 without one seeks by decoding every frame from the
// start to the target, seconds of the stream thread's time for a start deep in a long track; with one it jumps to the
// nearest point and decodes at most the stretch between two points. One point a second of track, at most 512 (12 KB;
// tracks over 8.5 minutes get them further apart), built once, on the first seek past SEEK_TABLE_MIN_MS, by a
// header-only pass over the file
const drmp3_uint32 SEEK_TABLE_MAX_POINTS = 512;
const unsigned long SEEK_TABLE_MIN_MS = 5000;

size_t FileRead(void *user, void *out, size_t bytes)
{
    return fread(out, 1, bytes, (FILE *)user);
}

drmp3_bool32 FileSeek(void *user, int offset, drmp3_seek_origin origin)
{
    int whence = (origin == DRMP3_SEEK_CUR) ? SEEK_CUR : (origin == DRMP3_SEEK_END) ? SEEK_END : SEEK_SET;
    return fseek((FILE *)user, (long)offset, whence) == 0 ? DRMP3_TRUE : DRMP3_FALSE;
}

drmp3_bool32 FileTell(void *user, drmp3_int64 *cursor)
{
    long pos = ftell((FILE *)user);
    if (pos < 0)
        return DRMP3_FALSE;
    *cursor = (drmp3_int64)pos;
    return DRMP3_TRUE;
}

size_t StreamRead(void *user, void *out, size_t bytes)
{
    return ((CAEDataStream *)user)->FillBuffer(out, (unsigned long)bytes);
}

drmp3_bool32 StreamSeek(void *user, int offset, drmp3_seek_origin origin)
{
    CAEDataStream *s = (CAEDataStream *)user;
    long pos = -1;
    if (origin == DRMP3_SEEK_SET)
        pos = s->Seek((long)offset, FILE_BEGIN);
    else if (origin == DRMP3_SEEK_CUR)
        pos = s->Seek(s->GetCurrentPosition() + (long)offset, FILE_BEGIN);
    else if (origin == DRMP3_SEEK_END) {
        long size = s->Seek(0, FILE_END);
        pos = s->Seek(size + (long)offset, FILE_BEGIN);
    }
    return pos >= 0 ? DRMP3_TRUE : DRMP3_FALSE;
}

drmp3_bool32 StreamTell(void *user, drmp3_int64 *cursor)
{
    long pos = ((CAEDataStream *)user)->GetCurrentPosition();
    if (pos < 0)
        return DRMP3_FALSE;
    *cursor = (drmp3_int64)pos;
    return DRMP3_TRUE;
}

}  // namespace

struct tPortAudioFile
{
    drmp3 mp3;
    bool mp3Open;
    FILE *fp;
    char *ioBuf;
    int sampleRate;
    int channels;
    long lengthMs;
    bool ended;
    // this track's own seek table: bound to mp3 (dr_mp3 keeps only the pointer), freed after drmp3_uninit
    drmp3_seek_point *seekPoints;
    drmp3_uint32 seekPointCount;
    bool seekTableTried;

    tPortAudioFile()
        : mp3Open(false), fp(NULL), ioBuf(NULL), sampleRate(0), channels(0), lengthMs(-1), ended(false),
          seekPoints(NULL), seekPointCount(0), seekTableTried(false)
    {
        memset(&mp3, 0, sizeof(mp3));
    }

    ~tPortAudioFile()
    {
        if (mp3Open)
            drmp3_uninit(&mp3);
        free(seekPoints);
        seekPoints = NULL;
        seekPointCount = 0;
        if (fp)
            fclose(fp);
        free(ioBuf);
    }

    // the seek table, once: on failure the track seeks as before (decoding from the start)
    void BuildSeekTable()
    {
        if (seekTableTried || !mp3Open || lengthMs <= 0)
            return;
        seekTableTried = true;
        drmp3_uint32 wanted = (drmp3_uint32)(lengthMs / 1000);
        if (wanted < 1)
            wanted = 1;
        if (wanted > SEEK_TABLE_MAX_POINTS)
            wanted = SEEK_TABLE_MAX_POINTS;
        drmp3_seek_point *points = (drmp3_seek_point *)malloc(sizeof(drmp3_seek_point) * wanted);
        if (!points)
            return;
        unsigned long long start = PortNanoseconds();
        drmp3_uint32 count = wanted;
        if (!drmp3_calculate_seek_points(&mp3, &count, points) || count == 0 ||
            !drmp3_bind_seek_table(&mp3, count, points)) {
            free(points);
#ifdef __SWITCH__
            PortSwitchLogWarn("[dr_mp3] seek table failed (%u points asked): seeking by decoding",
                              (unsigned)wanted);
#endif
            return;
        }
        seekPoints = points;
        seekPointCount = count;
#ifdef __SWITCH__
        PortSwitchLog("[dr_mp3] seek table: %u points in %llu ms", (unsigned)count,
                      (PortNanoseconds() - start) / 1000000ull);
#else
        (void)start;
#endif
    }

    bool Open(const char *path, CAEDataStream *stream)
    {
        if (path) {
            std::string resolved = ResolvePath(path);
#ifdef __SWITCH__
            PortSwitchLog("[dr_mp3] Parsing file start: %s", resolved.c_str());
#endif
            fp = fopen(resolved.c_str(), "rb");
            if (!fp) {
#ifdef __SWITCH__
                int err = errno;
                PortSwitchLog("[dr_mp3] fopen failed (errno=%d: %s): %s", err, strerror(err), resolved.c_str());
#endif
                return false;
            }
            ioBuf = (char *)malloc(FILE_IO_BUFFER_BYTES);
            if (ioBuf)
                setvbuf(fp, ioBuf, _IOFBF, FILE_IO_BUFFER_BYTES);
            if (!drmp3_init(&mp3, FileRead, FileSeek, FileTell, NULL, fp, NULL)) {
#ifdef __SWITCH__
                PortSwitchLog("[dr_mp3] drmp3_init failed: %s", resolved.c_str());
#endif
                return false;
            }
        } else if (stream) {
#ifdef __SWITCH__
            PortSwitchLog("[dr_mp3] Parsing stream start (track stream=%p)", (void *)stream);
#endif
            stream->Seek(0, FILE_BEGIN);
            if (!drmp3_init(&mp3, StreamRead, StreamSeek, StreamTell, NULL, stream, NULL)) {
#ifdef __SWITCH__
                PortSwitchLog("[dr_mp3] drmp3_init failed on stream=%p", (void *)stream);
#endif
                return false;
            }
        } else {
            return false;
        }

        mp3Open = true;
        if (mp3.sampleRate == 0 || mp3.channels < 1 || mp3.channels > 2) {
#ifdef __SWITCH__
            PortSwitchLog("[dr_mp3] Invalid format (rate=%u, ch=%u) for %s",
                          (unsigned)mp3.sampleRate, (unsigned)mp3.channels, path ? path : "(stream)");
#endif
            return false;
        }

        unsigned long long scanStart = PortNanoseconds();
        drmp3_uint64 totalFrames = drmp3_get_pcm_frame_count(&mp3);
        if (totalFrames == 0) {
#ifdef __SWITCH__
            PortSwitchLog("[dr_mp3] Zero PCM frames decoded for %s", path ? path : "(stream)");
#endif
            return false;
        }
        drmp3_seek_to_pcm_frame(&mp3, 0);

        sampleRate = (int)mp3.sampleRate;
        channels = (int)mp3.channels;
        lengthMs = (long)((totalFrames * 1000ULL) / (unsigned long long)sampleRate);
        ended = false;
#ifdef __SWITCH__
        // the device mixes at 48000 Hz (dsound_openal.cpp): a 44100 Hz track is resampled by the source's pitch,
        // and a change of rate between two tracks goes through AEStreamingChannel's silenced switch (#4696)
        PortSwitchLog("[dr_mp3] Parsed OK: %s (rate=%dHz%s, ch=%d, duration=%ldms, scan=%llums)",
                      path ? path : "(stream)", sampleRate, sampleRate == 48000 ? "" : " -> 48000Hz resampled",
                      channels, lengthMs, (PortNanoseconds() - scanStart) / 1000000ull);
#else
        (void)scanStart;
#endif
        return true;
    }

    long Fill(void *buffer, unsigned long size)
    {
        // CAEStreamingChannel expects 16-bit stereo PCM (4 bytes per frame)
        drmp3_uint64 framesWanted = size / 4;
        if (framesWanted == 0 || ended || !mp3Open)
            return 0;

        int16_t *out = (int16_t *)buffer;
        drmp3_uint64 framesRead = drmp3_read_pcm_frames_s16(&mp3, framesWanted, out);
        if (framesRead < framesWanted)
            ended = true;

        if (channels == 1 && framesRead > 0) {
            for (drmp3_uint64 i = framesRead; i > 0; i--) {
                int16_t s = out[i - 1];
                out[(i - 1) * 2] = s;
                out[(i - 1) * 2 + 1] = s;
            }
        }
        return (long)(framesRead * 4);
    }

    void Seek(unsigned long ms)
    {
        if (!mp3Open || sampleRate <= 0)
            return;
        drmp3_uint64 target = ((drmp3_uint64)ms * (drmp3_uint64)sampleRate) / 1000ULL;
        if (ms >= SEEK_TABLE_MIN_MS)
            BuildSeekTable();
        drmp3_seek_to_pcm_frame(&mp3, target);
        ended = false;
    }

    long PlayTimeMs() const
    {
        if (!mp3Open || sampleRate <= 0)
            return 0;
        return (long)((mp3.currentPCMFrame * 1000ULL) / (unsigned long long)sampleRate);
    }
};

bool loadQuickTime()
{
    return true;
}

void unloadQuickTime() {}

CAudioFileQT::CAudioFileQT(char *pPath, int TrackID) : CAEStreamingDecoder(NULL)
{
    m_pPath = pPath;
    m_bInitialised = false;
    m_pFile = NULL;
    m_nTrackID = TrackID;
}

int CAudioFileQT::GetStreamID()
{
    return m_nTrackID;
}

CAudioFileQT::~CAudioFileQT()
{
    delete[] m_pPath;
    delete m_pFile;
}

bool CAudioFileQT::Initialise()
{
    m_pFile = new tPortAudioFile;
    if (!m_pFile->Open(m_pPath, NULL)) {
        delete m_pFile;
        m_pFile = NULL;
        return false;
    }
    m_nSampleRate = m_pFile->sampleRate;
    m_fSamplesPerMs = m_nSampleRate / 1000.0f;
    m_nLengthMs = m_pFile->lengthMs;
    m_bInitialised = m_nLengthMs >= MIN_TRACK_LENGTH_MS;
    return m_bInitialised;
}

long CAudioFileQT::FillBuffer(void *pBuffer, unsigned long size)
{
    if (!m_bInitialised)
        return -1;
    return m_pFile->Fill(pBuffer, size);
}

long CAudioFileQT::GetSampleRate()
{
    if (!m_bInitialised)
        return -1;
    return m_nSampleRate;
}

void CAudioFileQT::SetCursor(unsigned long ms)
{
    if (m_bInitialised)
        m_pFile->Seek(ms);
}

long CAudioFileQT::GetStreamLengthMs()
{
    if (m_bInitialised)
        return m_nLengthMs;
    return -1;
}

long CAudioFileQT::GetStreamPlayTimeMs()
{
    if (m_bInitialised)
        return m_pFile->PlayTimeMs();
    return -1;
}

bool loadWmvcore()
{
    return false;
}

void unloadWmvcore() {}

CAEWMADecoder::CAEWMADecoder(CAEDataStream *dataStream) : CAEStreamingDecoder(dataStream)
{
    m_bInitialised = false;
    m_pFile = NULL;
}

int CAEWMADecoder::GetStreamID()
{
    return m_pStream->m_ID;
}

CAEWMADecoder::~CAEWMADecoder()
{
    delete m_pFile;
}

bool CAEWMADecoder::Initialise()
{
    m_pFile = new tPortAudioFile;
    if (!m_pFile->Open(NULL, m_pStream)) {
        delete m_pFile;
        m_pFile = NULL;
        return false;
    }
    m_bInitialised = m_pFile->lengthMs >= MIN_TRACK_LENGTH_MS;
    return m_bInitialised;
}

long CAEWMADecoder::FillBuffer(void *pBuffer, unsigned long size)
{
    if (!m_bInitialised)
        return 0;
    return m_pFile->Fill(pBuffer, size);
}

long CAEWMADecoder::GetSampleRate()
{
    if (m_bInitialised)
        return m_pFile->sampleRate;
    return -1;
}

long CAEWMADecoder::GetStreamLengthMs()
{
    if (m_bInitialised)
        return m_pFile->lengthMs;
    return -1;
}

long CAEWMADecoder::GetStreamPlayTimeMs()
{
    if (m_bInitialised)
        return m_pFile->PlayTimeMs();
    return -1;
}

void CAEWMADecoder::SetCursor(unsigned long ms)
{
    if (m_bInitialised)
        m_pFile->Seek(ms);
}
