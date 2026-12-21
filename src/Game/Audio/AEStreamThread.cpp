#include "AEStreamThread.h"
#include "AEAudioUtility.h"
#include "AEStreamingChannel.h"
#include "AETrackLoader.h"
#include "AEStreamingDecoder.h"
#include "AEVorbisDecoder.h"

#include "AEUserRadioTrackManager.h"

// IsForeground (Android's has IsForegroundApp in its place)
#include "../win/osw.h"

// The numbers left bare in this file (#4452): the thread's 5 ms service period and its 100 ms sleep a loop

#ifdef __SWITCH__
extern "C" void PortSwitchLogInfo(const char *format, ...) __attribute__((format(printf, 1, 2)));
extern "C" void PortSwitchLogWarn(const char *format, ...) __attribute__((format(printf, 1, 2)));
extern "C" bool PortSwitchLogDue(unsigned count);

#define SLOW_REQUEST_MS 20  // PlayTrack's wait for the request lock, on the game's thread: a warning
#define SLOW_TRACK_MS 500  // a track's opening and first buffer, on the stream thread: noted

// CarlNX v0.7.0: the game's thread stood still for up to 4.4 s on a retune. PlayTrack took m_mutex, which Service held
// while it decoded a new track's whole first buffer (768 KB). Now m_mutex guards the request's fields alone and is never
// held across a decode, a file or an OpenAL call; the stream thread alone works on the channel for a request, the stop
// of a track that was ready and never played included; and GetTrackPlayTime hides that track's READY until the
// request is done, as its caller would start the old track for the new one
static UInt32 NowMs()
{
    return (UInt32)CAEAudioUtility::GetCurrentTimeInMilliseconds();
}
#endif

CAEStreamThread::CAEStreamThread()
{
}

CAEStreamThread::~CAEStreamThread()
{
    DeleteCriticalSection(&m_mutex);
}

// unlike Android's, it doesn't test for the streaming channel, and it starts the thread suspended
bool CAEStreamThread::Initialise(CAEStreamingChannel *pStreamingChannel)
{
    m_bInitialised = true;
    m_bActive = false;
    m_bNeedService = false;
    m_bInvalidTrack = false;
    m_bShouldStop = false;
#ifdef __SWITCH__
    m_nLoading = 0;
    m_bUserTrack = false;
    m_bUserNextTrack = false;
    m_trackID = (unsigned int)-1;
    m_nextTrackID = -1;
#endif

    m_playingTrackID = pStreamingChannel->GetPlayingTrackID();
    m_playTime = pStreamingChannel->GetPlayTime();
    m_activeTrackID = pStreamingChannel->GetActiveTrackID();
    m_trackLengthMs = pStreamingChannel->GetLength();

    m_thread = CreateThread(NULL, 0, MainLoop, this, CREATE_SUSPENDED, &field_4);
    SetThreadPriority(m_thread, THREAD_PRIORITY_NORMAL);
    InitializeCriticalSection(&m_mutex);

    m_pStreamingChannel = pStreamingChannel;

    m_pTrackLoader = new CAETrackLoader;
    m_pTrackLoader->Initialise();

    return m_bInitialised;
}

void CAEStreamThread::Start()
{
    m_bActive = true;
    ResumeThread(m_thread);
}

// unlike Android's, it doesn't close the thread
void CAEStreamThread::Stop()
{
    m_bActive = false;
#ifdef __SWITCH__
    ResumeThread(m_thread);
#endif

    // delete tests the pointer itself: an explicit test, as Android has, saves edi after the branch
    if (m_bInitialised)
        delete m_pTrackLoader;
    m_bInitialised = false;
}

void CAEStreamThread::Pause()
{
    SuspendThread(m_thread);
}

void CAEStreamThread::Resume()
{
    ResumeThread(m_thread);
}

void CAEStreamThread::WaitForExit()
{
    WaitForSingleObject(m_thread, INFINITE);
}

// Android's Check is inlined here without its mutex, and the foreground flags it declares are used: the stream pauses
// while the game is in the background, and plays again when it comes back
DWORD WINAPI CAEStreamThread::MainLoop(void *pData)
{
    CAEStreamThread *_this = (CAEStreamThread *)pData;
    UInt32 lastTime, now;

    bool wasForeground = true, Foreground, wasPlaying = false;

    while (_this->m_bActive)
    {
        Foreground = IsForeground();

        if (Foreground)
        {
            if (!wasForeground && wasPlaying)
                _this->m_pStreamingChannel->Play(0, 0, 1.0f);

            lastTime = (UInt32)CAEAudioUtility::GetCurrentTimeInMilliseconds();
            _this->Service();
            _this->m_pStreamingChannel->Service();
            now = (UInt32)CAEAudioUtility::GetCurrentTimeInMilliseconds();

            if (now - lastTime < 5)
                Sleep(5 - (now - lastTime));
        }
        else if (wasForeground)
        {
            if (_this->m_pStreamingChannel->IsBufferPlaying())
            {
                _this->m_pStreamingChannel->Pause();
                wasPlaying = true;
            }
            else
                wasPlaying = false;
        }

        wasForeground = Foreground;
#ifdef __SWITCH__
        if (!Foreground)
            Sleep(100);
#else
        Sleep(100);
#endif
    }

    return 0;
}

// unlike Android's, it doesn't test IsRemovedTrack first
void CAEStreamThread::PlayTrack(unsigned int TrackID, int NextTrackID, unsigned int StartOffsetMs, char TrackFlags,
                                bool bUserTrack, bool bUserNextTrack)
{
#ifdef __SWITCH__
    const UInt32 StartMs = NowMs();
#endif
    EnterCriticalSection(&m_mutex);

#ifndef __SWITCH__
    if (m_pStreamingChannel->GetPlayTime() == STREAM_STATUS_READY)
        m_pStreamingChannel->Stop();
#endif

    m_trackID = TrackID;
    m_nextTrackID = NextTrackID;
    m_startOffsetMs = StartOffsetMs;
    m_trackFlags = TrackFlags;
    m_bUserTrack = bUserTrack;
    m_bUserNextTrack = bUserNextTrack;

#ifdef __SWITCH__
    __atomic_store_n(&m_bNeedService, true, __ATOMIC_SEQ_CST);
#else
    m_bNeedService = true;
#endif

    LeaveCriticalSection(&m_mutex);

#ifdef __SWITCH__
    const UInt32 WaitedMs = NowMs() - StartMs;
    static unsigned SlowRequests;
    if (WaitedMs >= SLOW_REQUEST_MS && PortSwitchLogDue(++SlowRequests))
        PortSwitchLogWarn("[Audio] the request for track %d waited %u ms for the stream thread, %u time(s) so far",
                          (int)TrackID, (unsigned)WaitedMs, SlowRequests);
#endif
}

// unlike Android's, it decodes Ogg Vorbis or a user track, only holds the mutex while it services, and doesn't test
// IsSmallStream
void CAEStreamThread::Service()
{
    unsigned int TrackID, StartOffsetMs;
    int NextTrackID;
    char TrackFlags;
    bool bUserTrack, bUserNextTrack;
    CAEStreamingDecoder *nextTrack = NULL, *track;

    m_pStreamingChannel->UpdatePlayTime();

    if (m_bShouldStop)
    {
        m_bShouldStop = false;
#ifdef __SWITCH__
        m_bInvalidTrack = false;
#endif
        m_pStreamingChannel->Stop();
    }

    if (!m_bNeedService)
    {
        if (!m_bInvalidTrack)
        {
            m_playingTrackID = m_pStreamingChannel->GetPlayingTrackID();
            m_playTime = m_pStreamingChannel->GetPlayTime();
            m_activeTrackID = m_pStreamingChannel->GetActiveTrackID();
            m_trackLengthMs = m_pStreamingChannel->GetLength();
        }
        return;
    }

    EnterCriticalSection(&m_mutex);

    TrackID = m_trackID;
    NextTrackID = m_nextTrackID;
    bUserTrack = m_bUserTrack;
    bUserNextTrack = m_bUserNextTrack;
    TrackFlags = m_trackFlags;
    StartOffsetMs = m_startOffsetMs;

#ifdef __SWITCH__
    // before the request is taken, so that IsRequestPending sees one or the other
    __atomic_store_n(&m_nLoading, 1, __ATOMIC_SEQ_CST);
    __atomic_store_n(&m_bNeedService, false, __ATOMIC_SEQ_CST);

    LeaveCriticalSection(&m_mutex);

    const UInt32 StartMs = NowMs();

    // the last request's track, ready and never played: PlayTrack's stop
    if (m_pStreamingChannel->GetPlayTime() == STREAM_STATUS_READY)
        m_pStreamingChannel->Stop();

    const bool bSamePlayingTrack = (NextTrackID != -1 && m_pStreamingChannel->GetPlayingTrackID() == (int)TrackID);
#else
    bool bSamePlayingTrack = (NextTrackID != -1 && m_pStreamingChannel->GetPlayingTrackID() == TrackID);

    m_bNeedService = false;

    LeaveCriticalSection(&m_mutex);
#endif

    // Buka file SD Card & inisialisasi/seek Ogg Vorbis di luar m_mutex agar main thread tidak freeze
    if (NextTrackID != -1)
    {
        if (bUserNextTrack)
            nextTrack = userTracksStuff.CreateDecoder(NextTrackID);
        else
            nextTrack = new CAEVorbisDecoder(m_pTrackLoader->GetDataStream(NextTrackID), false);

        if (nextTrack && !nextTrack->Initialise())
        {
            delete nextTrack;
            nextTrack = NULL;
        }
    }

    track = NULL;
    if (!bSamePlayingTrack)
    {
        if (bUserTrack)
            track = userTracksStuff.CreateDecoder(TrackID);
        else
            track = new CAEVorbisDecoder(m_pTrackLoader->GetDataStream(TrackID), false);

        if (track && track->Initialise())
        {
#ifdef __SWITCH__
            // CarlNX: a track of no length has no place to start from (a division by zero)
            const long LengthMs = track->GetStreamLengthMs();
            track->SetCursor(LengthMs > 0 ? StartOffsetMs % LengthMs : 0);
#else
            track->SetCursor(StartOffsetMs % track->GetStreamLengthMs());
#endif
        }
        else
        {
            delete track;
            track = NULL;
        }
    }

    EnterCriticalSection(&m_mutex);

    if (m_bNeedService)
    {
        delete track;
        delete nextTrack;
#ifdef __SWITCH__
        __atomic_store_n(&m_nLoading, 0, __ATOMIC_SEQ_CST);  // the newer request still counts (m_bNeedService)
#endif
        LeaveCriticalSection(&m_mutex);
        return;
    }

#ifdef __SWITCH__
    // a request made from here on waits for the next pass, and its PlayTrack doesn't wait for this one's decode
    LeaveCriticalSection(&m_mutex);
    const UInt32 OpenedMs = NowMs();
#endif

    if (NextTrackID == -1)
        m_pStreamingChannel->SetNextStream(NULL);

    if (NextTrackID != -1 && m_pStreamingChannel->GetPlayingTrackID() == TrackID)
    {
        delete track;
        if (nextTrack)
            m_pStreamingChannel->SetNextStream(nextTrack);

        m_pStreamingChannel->SetReady();
    }
    else
    {
        if (track)
        {
            if (nextTrack)
                m_pStreamingChannel->SetNextStream(nextTrack);
            else
                m_pStreamingChannel->SetNextStream(NULL);

            m_pStreamingChannel->PrepareStream(track, TrackFlags, true);
            m_bInvalidTrack = false;
        }
        else
        {
            m_pStreamingChannel->SetNextStream(NULL);

            if (nextTrack)
            {
                m_pStreamingChannel->PrepareStream(nextTrack, TrackFlags, true);
                m_bInvalidTrack = false;
            }
            else
                m_bInvalidTrack = true;
        }
    }

    if (!m_bInvalidTrack)
    {
        m_playingTrackID = m_pStreamingChannel->GetPlayingTrackID();
        m_playTime = m_pStreamingChannel->GetPlayTime();
        m_activeTrackID = m_pStreamingChannel->GetActiveTrackID();
        m_trackLengthMs = m_pStreamingChannel->GetLength();
    }
    else
    {
        if (NextTrackID == -1)
        {
            m_playingTrackID = TrackID;
            m_activeTrackID = TrackID;
        }
        else
        {
            m_playingTrackID = NextTrackID;
            m_activeTrackID = NextTrackID;
        }
    }

#ifdef __SWITCH__
    __atomic_store_n(&m_nLoading, 0, __ATOMIC_SEQ_CST);

    const UInt32 DoneMs = NowMs();
    if (DoneMs - StartMs >= SLOW_TRACK_MS)
        PortSwitchLogInfo("[Audio] track %d %s after %u ms on the stream thread (open %u, first buffer %u)",
                          (int)TrackID, m_bInvalidTrack ? "NOT opened" : "loaded", (unsigned)(DoneMs - StartMs),
                          (unsigned)(OpenedMs - StartMs), (unsigned)(DoneMs - OpenedMs));
#else
    LeaveCriticalSection(&m_mutex);
#endif
}

// unlike Android's, it doesn't test for the streaming channel
long int CAEStreamThread::GetTrackPlayTime()
{
#ifdef __SWITCH__
    // the request first, then the status: done, and the status read after it is the new track's
    const bool bPending = IsRequestPending();

    if (m_bInvalidTrack)
        return STREAM_STATUS_NO_TRACK;

    const long int PlayTime = m_pStreamingChannel->GetPlayTime();
    return bPending && PlayTime == STREAM_STATUS_READY ? STREAM_STATUS_STOPPED : PlayTime;
#else
    if (!m_bInvalidTrack)
        return m_pStreamingChannel->GetPlayTime();
    return STREAM_STATUS_NO_TRACK;
#endif
}

int CAEStreamThread::GetTrackLengthMs()
{
    return m_trackLengthMs;
}

int CAEStreamThread::GetActiveTrackID()
{
    return m_activeTrackID;
}

int CAEStreamThread::GetPlayingTrackID()
{
    return m_playingTrackID;
}

void CAEStreamThread::StopTrack()
{
    m_bShouldStop = true;
}

#ifdef __SWITCH__
// CarlNX: all for the game's thread, which is the one that makes the requests (PlayTrack, StopTrack). None takes m_mutex

// whether the active track is one of the user's, whose IDs are the user tracks' own and mean nothing to CAETrackLoader
bool CAEStreamThread::IsUserTrack()
{
    const int ActiveTrackID = m_activeTrackID;

    if (ActiveTrackID == (int)m_trackID)
        return m_bUserTrack;
    if (ActiveTrackID == m_nextTrackID)
        return m_bUserNextTrack;
    // the track before the last request, until that one's is in
    return m_bUserTrack || m_bUserNextTrack;
}

// whether a track asked for isn't in yet
bool CAEStreamThread::IsRequestPending()
{
    return __atomic_load_n(&m_bNeedService, __ATOMIC_SEQ_CST) || __atomic_load_n(&m_nLoading, __ATOMIC_SEQ_CST) != 0;
}

// whether a request is waiting, being opened, or waiting to stop
bool CAEStreamThread::IsTrackLoading()
{
    return IsRequestPending() || __atomic_load_n(&m_bShouldStop, __ATOMIC_SEQ_CST);
}
#endif
