// The DirectShow subset osw.cpp's movie player calls (include/prerelease/dshow.h) on pl_mpeg, a small MPEG-1 and MP2
// decoder (pl_mpeg.h): the Switch's, where FFmpeg would be most of the .nro. It stands where dshow_ffmpeg.cpp does and
// works as it does: one object is the whole filter graph, and PortDirectShowPump, called by the message loop, does what
// DirectShow's threads do. The sound plays through the port's DirectSound and its play cursor is the clock.
//
// Its own:
// - a file that isn't a movie (missing, empty, a stub, MPEG-2, cut off before its first frame) fails RenderFile, with
//   one line in the log, so the movie's state is skipped. The search for a first frame reads about PROBE_BYTES at most;
// - with no sound, or if the play cursor stops moving, the movie goes on by the time between pumps, which a suspended
//   console doesn't add to;
// - the picture keeps its shape, with black bars (DirectShow's is stretched over the window).
#include "../platform/platform.h"

#include <windows.h>
#include <prerelease/dsound.h>
#include <prerelease/dshow.h>

#include <rwcore.h>

#define PLM_NO_STDIO
#include "pl_mpeg.h"

#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <time.h>
#include <unistd.h>
#include <vector>

extern "C" {
extern const CLSID CLSID_FilterGraph = {0xe436ebb3, 0x524f, 0x11ce, {0x9f, 0x53, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70}};
extern const IID IID_IGraphBuilder = {0x56a868a9, 0x0ad4, 0x11ce, {0xb0, 0x3a, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70}};
extern const IID IID_IMediaSeeking = {0x36b73880, 0xc2c8, 0x11cf, {0x8b, 0x46, 0x00, 0x80, 0x5f, 0x6c, 0xef, 0x60}};
extern const IID IID_IMediaControl = {0x56a868b1, 0x0ad4, 0x11ce, {0xb0, 0x3a, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70}};
extern const IID IID_IMediaEventEx = {0x56a868c0, 0x0ad4, 0x11ce, {0xb0, 0x3a, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70}};
extern const IID IID_IVideoWindow = {0x56a868b4, 0x0ad4, 0x11ce, {0xb0, 0x3a, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70}};
}

#ifdef __SWITCH__
#define MOVIE_LOG PortSwitchLogInfo
#define MOVIE_WARN PortSwitchLogWarn
#else
#define MOVIE_LOG(...) (getenv("GTASA_PORT_TRACE") ? (void)(fprintf(stderr, __VA_ARGS__), fputc('\n', stderr)) : (void)0)
#define MOVIE_WARN(...) (fprintf(stderr, __VA_ARGS__), fputc('\n', stderr))
#endif

namespace {

const HRESULT ABORTED = (HRESULT)0x80004004L;  // E_ABORT: no event waiting

const size_t READ_BYTES = 64 * 1024;               // one read of the file
const size_t PROBE_BYTES = 4 * 1024 * 1024;        // read for a first frame
const size_t VIDEO_AHEAD_BYTES = 4 * 1024 * 1024;  // pictures kept while the splitter looks for sound
const int    MAX_WIDTH = 1920, MAX_HEIGHT = 1088;
const int    MAX_LATE_FRAMES = 5;                  // dropped in one pump before one is shown all the same
const int    MAX_BAD_PACKETS = 32;                 // in a row, before the file counts as ended
const double LONGEST_STEP = 0.25;                  // a longer time between two pumps is a suspend or a stall, not play
const double SOUND_STALL = 1.5;                    // the play cursor still for this long: the sound is given up
const double CURSOR_STEP = 0.05;                   // the cursor moves a mix at a time: the clock runs on this far
const int    MIXER_DRAIN_US = 60 * 1000;           // a paused source's last mix (two of OpenAL's 1024-frame periods)

double MonotonicSeconds()
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec + now.tv_nsec / 1e9;
}

// the time spent on one kind of work, for the line the log gets when the movie closes
struct Cost
{
    double total, worst;
    int count;

    Cost() : total(0.0), worst(0.0), count(0) {}
    void Add(double seconds)
    {
        total += seconds;
        count++;
        if (seconds > worst)
            worst = seconds;
    }
    double AverageMs() const { return count ? total * 1000.0 / count : 0.0; }
    double WorstMs() const { return worst * 1000.0; }
};

class Graph;
Graph *running;  // the graph PortDirectShowPump advances: the last one made (the game has one at a time)

class Graph : public IGraphBuilder, public IMediaControl, public IMediaEventEx, public IVideoWindow, public IMediaSeeking
{
    LONG refs;
    OAFilterState state;

    // the notify window (SetNotifyWindow) and the one event there is
    OAHWND notifyWindow;
    long notifyMessage;
    bool notifyPending, completeEvent;
    bool completed;

    // the file and the splitter
    std::string name;
    int file;
    bool fileEnded, demuxEnded;
    size_t bytesRead, readLimit;  // readLimit: 0 for none
    std::vector<uint8_t> chunk;
    plm_demux_t *demux;

    // the decoders, each on a buffer of its stream's bytes. A frame pl_mpeg gives is good until it decodes the next
    plm_buffer_t *videoBytes, *audioFrame;
    plm_video_t *videoDecoder;
    plm_audio_t *audioDecoder;
    plm_frame_t *frame;  // decoded, its time not yet come
    bool videoEnded;
    std::vector<uint8_t> audioBytes;  // the sound's packets, not yet a whole frame (DecodeSound)
    uint8_t audioHeader[4];           // the first frame's header, which the others' are like
    double videoPts, audioPts;  // the streams' first time stamps
    double videoOffset;         // of the pictures' time from the sound's
    double frameLength, lastFrameEnd;

    // the video renderer
    OAHWND owner;
    RwRaster *raster;

    // the sound renderer: decoded sound waiting for the buffer, 16-bit stereo at the movie's rate
    std::vector<short> pcm;
    size_t pcmRead;
    int sampleRate;
    LPDIRECTSOUND8 sound;
    LPDIRECTSOUNDBUFFER buffer;
    DWORD bufferSize;
    unsigned long long written, played, soundEnd;  // bytes given to the buffer, played from it, of the movie's sound
    DWORD lastCursor;
    double cursorMoved;  // when the cursor last did

    // the clock
    bool soundClock;
    double clock, lastPump;

    // the log's
    Cost decodeCost, drawCost;
    int shown, dropped;

public:
    Graph()
        : refs(1), state(State_Stopped), notifyWindow(0), notifyMessage(0), notifyPending(false), completeEvent(false),
          completed(false), file(-1), fileEnded(false), demuxEnded(false), bytesRead(0), readLimit(0), demux(NULL),
          videoBytes(NULL), audioFrame(NULL), videoDecoder(NULL), audioDecoder(NULL), frame(NULL), videoEnded(false),
          videoPts(-1.0), audioPts(-1.0), videoOffset(0.0), frameLength(0.0), lastFrameEnd(0.0), owner(0),
          raster(NULL), pcmRead(0), sampleRate(0), sound(NULL), buffer(NULL), bufferSize(0), written(0), played(0),
          soundEnd(0), lastCursor(0), cursorMoved(0.0), soundClock(false), clock(0.0), lastPump(0.0), shown(0),
          dropped(0)
    {
        memset(audioHeader, 0, sizeof(audioHeader));
        running = this;
    }

    // the sound first (its mixer thread reads the buffer), then the picture, the decoders and the file: nothing of a
    // movie is left when the game opens its own sound device and loads (GS_INIT_ONCE)
    ~Graph()
    {
        if (running == this)
            running = NULL;
        const double start = MonotonicSeconds();
        const bool opened = frameLength > 0.0;
        if (buffer) {
            // OpenAL Soft fades a stopped source out over one more mix, which may still call back for samples: the
            // buffer is paused and that mix let by before it's freed
            buffer->Stop();
            usleep(MIXER_DRAIN_US);
            buffer->Release();
        }
        if (sound)
            sound->Release();
        if (raster)
            RwRasterDestroy(raster);
        CloseFile();
        if (opened)
            MOVIE_LOG("[Movie] %s: %s at %.1f s, %d frames shown, %d dropped | decode avg=%.1f max=%.1f ms, "
                      "draw avg=%.1f max=%.1f ms | closed in %.0f ms",
                      name.c_str(), completed ? "complete" : "stopped", clock, shown, dropped, decodeCost.AverageMs(),
                      decodeCost.WorstMs(), drawCost.AverageMs(), drawCost.WorstMs(),
                      (MonotonicSeconds() - start) * 1000.0);
    }

    // ---- IUnknown: one object for all the interfaces ----

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **object)
    {
        if (iid == IID_IUnknown || iid == IID_IGraphBuilder)
            *object = static_cast<IGraphBuilder *>(this);
        else if (iid == IID_IMediaControl)
            *object = static_cast<IMediaControl *>(this);
        else if (iid == IID_IMediaEventEx)
            *object = static_cast<IMediaEventEx *>(this);
        else if (iid == IID_IVideoWindow)
            *object = static_cast<IVideoWindow *>(this);
        else if (iid == IID_IMediaSeeking)
            *object = static_cast<IMediaSeeking *>(this);
        else {
            *object = NULL;
            return E_NOINTERFACE;
        }
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() { return ++refs; }
    ULONG STDMETHODCALLTYPE Release()
    {
        ULONG left = --refs;
        if (!left)
            delete this;
        return left;
    }

    // ---- IGraphBuilder ----

    HRESULT STDMETHODCALLTYPE RenderFile(LPCWSTR wideFile, LPCWSTR)
    {
        if (demux)
            return E_FAIL;
        name.clear();
        for (const WCHAR *c = wideFile; *c; c++)
            name += (char)*c;
        std::string path = ResolvePath(name.c_str());
        size_t folder = name.find_last_of("\\/");
        if (folder != std::string::npos)
            name.erase(0, folder + 1);

        const char *problem = OpenMovie(path.c_str());
        if (problem) {
            MOVIE_WARN("[Movie] %s: %s, skipped", name.c_str(), problem);
            frameLength = 0.0;  // nothing played: no closing line
            CloseFile();
            return VFW_E_NOT_FOUND;
        }
        return S_OK;
    }

    // ---- IMediaControl ----

    HRESULT STDMETHODCALLTYPE Run()
    {
        if (!videoDecoder)
            return E_FAIL;
        if (state == State_Running)
            return S_OK;
        if (state == State_Stopped && !sound) {
            OpenSoundRenderer();
            MOVIE_LOG("[Movie] %s: %dx%d %.2f fps, sound %d Hz, clock=%s", name.c_str(),
                      plm_video_get_width(videoDecoder), plm_video_get_height(videoDecoder), 1.0 / frameLength,
                      sampleRate, soundClock ? "sound" : "system");
        }
        if (soundClock) {
            FillSoundBuffer();
            buffer->Play(0, 0, DSBPLAY_LOOPING);
        }
        cursorMoved = lastPump = MonotonicSeconds();
        state = State_Running;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Pause()
    {
        if (state == State_Running && buffer)
            buffer->Stop();
        state = State_Paused;
        return S_OK;
    }
    // stops where it is (the game releases the graph next)
    HRESULT STDMETHODCALLTYPE Stop()
    {
        Pause();
        state = State_Stopped;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetState(LONG, OAFilterState *out)
    {
        *out = state;
        return S_OK;
    }

    // ---- IMediaEventEx ----

    HRESULT STDMETHODCALLTYPE GetEvent(long *code, LONG_PTR *param1, LONG_PTR *param2, long)
    {
        if (!completeEvent)
            return ABORTED;
        completeEvent = false;
        *code = EC_COMPLETE;
        *param1 = 0;
        *param2 = 0;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE FreeEventParams(long, LONG_PTR, LONG_PTR) { return S_OK; }
    HRESULT STDMETHODCALLTYPE SetNotifyWindow(OAHWND window, long message, LONG_PTR)
    {
        notifyWindow = window;
        notifyMessage = message;
        notifyPending = window && completeEvent;
        return S_OK;
    }

    // ---- IVideoWindow: the frames go to the owner's client area, whatever its size ----

    HRESULT STDMETHODCALLTYPE put_WindowStyle(long) { return S_OK; }
    HRESULT STDMETHODCALLTYPE put_Owner(OAHWND window)
    {
        owner = window;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE put_MessageDrain(OAHWND) { return S_OK; }
    HRESULT STDMETHODCALLTYPE SetWindowPosition(long, long, long, long) { return S_OK; }

    // ---- what DirectShow's threads do ----

    UINT Pump()
    {
        bool idle = true;
        if (state == State_Running && !completed) {
            AdvanceClock();
            idle = !AdvanceVideo();
            if (videoEnded && !frame && clock >= lastFrameEnd && (!soundClock || played >= soundEnd)) {
                completed = true;
                if (buffer)
                    buffer->Stop();
                completeEvent = true;
                notifyPending = notifyWindow != 0;
            }
        }
        if (notifyPending) {
            notifyPending = false;
            return (UINT)notifyMessage;
        }
        // what the graph's threads would wait for: the next frame's time
        if (idle && state == State_Running && !completed)
            usleep(2000);
        return 0;
    }

private:
    // ---- the file ----

    static void LoadFile(plm_buffer_t *to, void *graph) { ((Graph *)graph)->ReadFile(to); }

    bool AtEnd() const { return fileEnded || (readLimit && bytesRead >= readLimit); }

    void ReadFile(plm_buffer_t *to)
    {
        if (AtEnd())
            return;
        int got;
        do {
            got = (int)read(file, &chunk[0], chunk.size());
        } while (got < 0 && errno == EINTR);
        if (got <= 0) {
            fileEnded = true;
            return;
        }
        bytesRead += (size_t)got;
        plm_buffer_write(to, &chunk[0], (size_t)got);
    }

    void CloseFile()
    {
        frame = NULL;
        // each with its buffer
        if (videoDecoder)
            plm_video_destroy(videoDecoder);
        if (audioDecoder)
            plm_audio_destroy(audioDecoder);
        if (demux)
            plm_demux_destroy(demux);
        videoDecoder = NULL;
        audioDecoder = NULL;
        videoBytes = audioFrame = NULL;
        demux = NULL;
        if (file >= 0)
            close(file);
        file = -1;
    }

    // opens the file and decodes its first frame: NULL, or why it isn't a movie this can play
    const char *OpenMovie(const char *path)
    {
        file = open(path, O_RDONLY);
        if (file < 0)
            return "not found";
        chunk.resize(READ_BYTES);
        readLimit = PROBE_BYTES;
        plm_buffer_t *fileBytes = plm_buffer_create_with_capacity(READ_BYTES * 2);
        plm_buffer_set_load_callback(fileBytes, LoadFile, this);
        demux = plm_demux_create(fileBytes, 1);
        if (!bytesRead)
            return "empty file";
        if (!plm_demux_has_headers(demux))
            return "not an MPEG-1 movie";
        audioFrame = plm_buffer_create_with_capacity(4096);
        audioDecoder = plm_audio_create_with_buffer(audioFrame, 1);
        while (!videoDecoder && ReadPacket()) {
        }
        if (!videoDecoder)
            return "no MPEG-1 video found";
        if (!DecodeFrame())
            return "no complete video frame";
        readLimit = 0;
        return NULL;
    }

    // ---- the splitter: the streams' packets to their decoders' buffers ----

    // the decoder, on the first video packet with a sequence header: its size is checked before pl_mpeg allocates
    // three frames of it
    void OpenVideo(const plm_packet_t *packet)
    {
        for (size_t i = 0; i + 8 <= packet->length; i++) {
            const uint8_t *at = packet->data + i;
            if (at[0] != 0 || at[1] != 0 || at[2] != 1 || at[3] != 0xB3)
                continue;
            const int width = (at[4] << 4) | (at[5] >> 4), height = ((at[5] & 15) << 8) | at[6];
            const int rate = at[7] & 15;  // 1 to 8: 23.976 to 60 a second
            if (width < 16 || height < 16 || width > MAX_WIDTH || height > MAX_HEIGHT || rate < 1 || rate > 8)
                return;
            videoBytes = plm_buffer_create_with_capacity(READ_BYTES * 4);
            plm_buffer_write(videoBytes, packet->data + i, packet->length - i);
            videoDecoder = plm_video_create_with_buffer(videoBytes, 1);
            videoPts = packet->pts;
            return;
        }
    }

    // one packet, its sound decoded at once: false at the file's end (or the probe's: the movie is refused then)
    bool ReadPacket()
    {
        if (demuxEnded)
            return false;
        plm_packet_t *packet = NULL;
        for (int bad = 0; !packet && bad < MAX_BAD_PACKETS; bad++) {
            packet = plm_demux_decode(demux);
            if (!packet && AtEnd())
                break;
        }
        if (!packet) {
            demuxEnded = true;
            DecodeSound();
            return false;
        }
        if (packet->type == PLM_DEMUX_PACKET_VIDEO_1) {
            if (videoDecoder)
                plm_buffer_write(videoBytes, packet->data, packet->length);
            else
                OpenVideo(packet);
        } else if (packet->type == PLM_DEMUX_PACKET_AUDIO_1) {
            if (audioPts < 0.0)
                audioPts = packet->pts;
            audioBytes.insert(audioBytes.end(), packet->data, packet->data + packet->length);
            DecodeSound();
        }
        return true;
    }

    // the size of the sound frame a header starts, 0 if it isn't one: MPEG-1 Layer II, with a bit rate and a sample
    // rate, and the movie's once the first frame has said which
    int SoundFrameBytes(const uint8_t *at) const
    {
        static const short KILOBITS[] = {0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, 0};
        const int kilobits = KILOBITS[at[2] >> 4], rate = SampleRate(at);
        if (at[0] != 0xFF || (at[1] & 0xFE) != 0xFC || !kilobits || !rate)
            return 0;
        if (sampleRate && ((at[2] ^ audioHeader[2]) & 0xFC || (at[3] ^ audioHeader[3]) & 0xC0))
            return 0;
        return 144000 * kilobits / rate + ((at[2] >> 1) & 1);
    }

    static int SampleRate(const uint8_t *at)
    {
        static const int RATES[] = {44100, 48000, 32000, 0};
        return RATES[(at[2] >> 2) & 3];
    }

    // the whole frames of the sound's bytes, each given to pl_mpeg alone in an emptied buffer. Left to find the frames
    // itself, it reads past its buffer's end when a packet ends in a frame's zero padding (plm_audio_find_frame_sync),
    // and its next write then moves memory that isn't the buffer's
    void DecodeSound()
    {
        size_t at = 0;
        while (at + 4 <= audioBytes.size()) {
            const size_t bytes = SoundFrameBytes(&audioBytes[at]);
            if (!bytes) {
                at++;
                continue;
            }
            // the first frame is believed when another follows it
            const size_t wanted = sampleRate || demuxEnded ? bytes : bytes + 4;
            if (at + wanted > audioBytes.size())
                break;
            if (!sampleRate) {
                if (!demuxEnded && SoundFrameBytes(&audioBytes[at + bytes]) == 0) {
                    at++;
                    continue;
                }
                memcpy(audioHeader, &audioBytes[at], sizeof(audioHeader));
                sampleRate = SampleRate(audioHeader);
            }
            plm_audio_rewind(audioDecoder);
            plm_buffer_write(audioFrame, &audioBytes[at], bytes);
            at += bytes;
            plm_samples_t *samples = plm_audio_decode(audioDecoder);
            if (!samples)
                continue;
            const size_t end = pcm.size(), count = samples->count * 2;
            pcm.resize(end + count);
            for (size_t i = 0; i < count; i++) {
                const float value = samples->interleaved[i] * 32767.0f;
                pcm[end + i] = value >= 32767.0f ? 32767 : value <= -32768.0f ? -32768 : (short)value;
            }
        }
        audioBytes.erase(audioBytes.begin(), audioBytes.begin() + at);
    }

    // the next frame in presentation order into `frame`: false once there are no more
    bool DecodeFrame()
    {
        const double start = MonotonicSeconds();
        for (;;) {
            // marked again each time: pl_mpeg forgets the end when it drops the bytes it has read, and then never
            // gives the last two pictures
            if (demuxEnded)
                plm_buffer_signal_end(videoBytes);
            frame = plm_video_decode(videoDecoder);
            if (frame || demuxEnded)
                break;
            ReadPacket();  // false at the file's end: then the decoder gives the last frame it held back
        }
        if (!frame) {
            videoEnded = true;
            return false;
        }
        if (frameLength == 0.0)
            frameLength = 1.0 / plm_video_get_framerate(videoDecoder);
        decodeCost.Add(MonotonicSeconds() - start);
        return true;
    }

    // shows the frame whose time has come, dropping those before it that are late: true if it showed one
    bool AdvanceVideo()
    {
        for (int late = 0;; late++) {
            if (!frame && (videoEnded || !DecodeFrame()))
                return false;
            const double due = videoOffset + frame->time;
            if (due > clock)
                return false;
            lastFrameEnd = due + frameLength;
            if (lastFrameEnd > clock || late >= MAX_LATE_FRAMES) {
                DrawFrame();
                frame = NULL;
                return true;
            }
            frame = NULL;
            dropped++;
        }
    }

    // ---- the clock: the sound's play cursor, or the time between the pumps ----

    void AdvanceClock()
    {
        const double now = MonotonicSeconds();
        double step = now - lastPump;
        lastPump = now;
        if (step > LONGEST_STEP) {
            cursorMoved += step;  // the console slept: not the sound's fault
            step = 0.0;
        }
        if (!soundClock) {
            clock += step;
            return;
        }
        FillSoundBuffer();
        const double still = now - cursorMoved;
        if (still > SOUND_STALL) {
            MOVIE_WARN("[Movie] %s: the sound stopped at %.1f s, on without it", name.c_str(), clock);
            soundClock = false;
            buffer->Stop();
            return;
        }
        const double ahead = still < 0.0 ? 0.0 : still < CURSOR_STEP ? still : CURSOR_STEP;
        const double time = (double)played / (sampleRate * 4) + ahead;
        if (time > clock)
            clock = time;
    }

    // ---- the sound renderer ----

    void OpenSoundRenderer()
    {
#ifdef GTASA_PORT_MOVIE_SOUND
        // (the first sound may come after the first picture)
        while (!sampleRate && plm_buffer_get_remaining(videoBytes) < VIDEO_AHEAD_BYTES / 4 && ReadPacket()) {
        }
        if (!sampleRate)
            return;
        if (FAILED(DirectSoundCreate8(NULL, &sound, NULL))) {
            sound = NULL;
            return;
        }
        WAVEFORMATEX wave;
        memset(&wave, 0, sizeof(wave));
        wave.wFormatTag = WAVE_FORMAT_PCM;
        wave.nChannels = 2;
        wave.nSamplesPerSec = sampleRate;
        wave.wBitsPerSample = 16;
        wave.nBlockAlign = 4;
        wave.nAvgBytesPerSec = sampleRate * 4;
        DSBUFFERDESC desc;
        memset(&desc, 0, sizeof(desc));
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_GLOBALFOCUS;
        desc.dwBufferBytes = bufferSize = sampleRate * 4 * 2;
        desc.lpwfxFormat = &wave;
        if (FAILED(sound->CreateSoundBuffer(&desc, &buffer, NULL))) {
            buffer = NULL;
            sound->Release();
            sound = NULL;
            return;
        }
        soundClock = true;
        // sound that starts elsewhere than the pictures, but not by a broken time stamp
        if (videoPts >= 0.0 && audioPts >= 0.0 && fabs(videoPts - audioPts) < 1.0)
            videoOffset = videoPts - audioPts;
#endif
    }

    // what has played since the last look, then the buffer filled up to a little behind its play cursor: the movie's
    // sound while there is some, then silence
    void FillSoundBuffer()
    {
        DWORD cursor;
        buffer->GetCurrentPosition(&cursor, NULL);
        if (cursor != lastCursor) {
            played += (cursor + bufferSize - lastCursor) % bufferSize;
            lastCursor = cursor;
            cursorMoved = MonotonicSeconds();
        }
        if (played > written)  // it caught up with what it was given (the decoder was late): go on from there
            written = played;

        unsigned long long room = bufferSize - 4096 - (written - played);
        while (room >= 4) {
            const size_t have = (pcm.size() - pcmRead) * 2;
            if (!have && plm_buffer_get_remaining(videoBytes) < VIDEO_AHEAD_BYTES && ReadPacket())
                continue;
            const DWORD at = (DWORD)(written % bufferSize);
            const DWORD bytes = (DWORD)(room < bufferSize - at ? room : bufferSize - at);
            LPVOID audio1, audio2;
            DWORD bytes1, bytes2;
            if (FAILED(buffer->Lock(at, bytes, &audio1, &bytes1, &audio2, &bytes2, 0)))
                break;
            if (have) {
                if (bytes1 > have)
                    bytes1 = (DWORD)have;
                memcpy(audio1, &pcm[pcmRead], bytes1);
                pcmRead += bytes1 / 2;
                soundEnd = written + bytes1;
                if (pcmRead == pcm.size()) {
                    pcm.clear();
                    pcmRead = 0;
                }
            } else
                memset(audio1, 0, bytes1);
            buffer->Unlock(audio1, bytes1, NULL, 0);
            written += bytes1;
            room -= bytes1;
        }
    }

    // ---- the video renderer ----

    void DrawFrame()
    {
        RwCamera *camera = PortMainCamera();
        if (!camera)
            return;
        const double start = MonotonicSeconds();
        const int width = frame->width, height = frame->height;
        if (!raster) {
            raster = RwRasterCreate(width, height, 32, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888);
            if (!raster)
                return;
        }
        RwUInt8 *pixels = RwRasterLock(raster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH);
        if (pixels) {
            // a locked 8888 raster is B, G, R, A in memory (dshow_ffmpeg.cpp); pl_mpeg leaves the alpha as it is
            const int stride = RwRasterGetStride(raster);
            memset(pixels, 0xff, (size_t)stride * height);
            plm_frame_to_bgra(frame, pixels, stride);
            RwRasterUnlock(raster);
        }

        // the largest rectangle of the movie's shape, centred on black
        RwRaster *target = RwCameraGetRaster(camera);
        const float screenWidth = (float)RwRasterGetWidth(target), screenHeight = (float)RwRasterGetHeight(target);
        float quadWidth = screenWidth, quadHeight = screenHeight;
        if (screenWidth * height > screenHeight * width)
            quadWidth = screenHeight * width / height;
        else
            quadHeight = screenWidth * height / width;
        const float left = (screenWidth - quadWidth) * 0.5f, top = (screenHeight - quadHeight) * 0.5f;
        const float right = left + quadWidth, bottom = top + quadHeight;

        RwRGBA black = {0, 0, 0, 255};
        RwCameraClear(camera, &black, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
        if (!RwCameraBeginUpdate(camera))
            return;
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)rwTEXTUREADDRESSCLAMP);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);

        const float z = RwIm2DGetNearScreenZ(), recipZ = 1.0f / RwCameraGetNearClipPlane(camera);
        RwIm2DVertex quad[4];
        const float corners[4][4] = {{left, top, 0, 0}, {left, bottom, 0, 1}, {right, bottom, 1, 1}, {right, top, 1, 0}};
        for (int i = 0; i < 4; i++) {
            RwIm2DVertexSetScreenX(&quad[i], corners[i][0]);
            RwIm2DVertexSetScreenY(&quad[i], corners[i][1]);
            RwIm2DVertexSetScreenZ(&quad[i], z);
            RwIm2DVertexSetCameraZ(&quad[i], RwCameraGetNearClipPlane(camera));
            RwIm2DVertexSetRecipCameraZ(&quad[i], recipZ);
            RwIm2DVertexSetU(&quad[i], corners[i][2], recipZ);
            RwIm2DVertexSetV(&quad[i], corners[i][3], recipZ);
            RwIm2DVertexSetIntRGBA(&quad[i], 255, 255, 255, 255);
        }
        RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, quad, 4);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
        RwCameraEndUpdate(camera);
        drawCost.Add(MonotonicSeconds() - start);
        shown++;
        // at the refresh, as the game's own frames (osw_linux.cpp's PlayFlipFlags)
        RwCameraShowRaster(camera, (void *)owner, rwRASTERFLIPWAITVSYNC);
    }
};

}  // namespace

// COM's object creation: the filter graph manager is the one class there is
extern "C" HRESULT WINAPI CoCreateInstance(REFCLSID clsid, IUnknown *, DWORD, REFIID iid, LPVOID *object)
{
    *object = NULL;
    if (clsid != CLSID_FilterGraph)
        return REGDB_E_CLASSNOTREG;
    Graph *graph = new Graph;
    HRESULT result = graph->QueryInterface(iid, object);
    graph->Release();
    return result;
}

UINT PortDirectShowPump() { return running ? running->Pump() : 0; }
