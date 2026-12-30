// The CD stream (IOP/cdstream/CdStream.h) on a pthread reader, in place of eecdstream_osw.cpp's Win32 one.
//
// The same model as PC's: up to MAX_CDIMAGES image files (an image's index in a position's top 8 bits, sectors of 2048
// bytes below), one request per channel queued for one reader thread, CdStreamGetStatus polling a channel and
// CdStreamSync waiting for it. PC reads with overlapped I/O (or seeks and reads on its thread); this reads with
// pread on the thread. One difference on purpose: PC's CdStreamSync tests the request's size and then waits on the
// channel's semaphore, and a read that ends between the two leaves it waiting for good (the loading-screen stalls under
// wine). Here the channel's state is under a mutex and the wait is on a condition, so it can't miss the end.
#include "platform.h"

#include "IOP/cdstream/CdStream.h"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef __SWITCH__
static pthread_mutex_t g_switch_pread_lock = PTHREAD_MUTEX_INITIALIZER;
extern "C" ssize_t pread(int fd, void *buf, size_t count, off_t offset) {
    pthread_mutex_lock(&g_switch_pread_lock);
    off_t cur = lseek(fd, 0, SEEK_CUR);
    ssize_t res = -1;
    if (lseek(fd, offset, SEEK_SET) != (off_t)-1) {
        res = read(fd, buf, count);
    }
    if (cur != (off_t)-1) {
        lseek(fd, cur, SEEK_SET);
    }
    pthread_mutex_unlock(&g_switch_pread_lock);
    return res;
}
#endif


#define CDSTREAM_SECTOR_SIZE 2048
#define CDSTREAM_IMAGE_SHIFT 24
#define CDSTREAM_SECTOR_MASK 0xffffff
#ifdef __SWITCH__
// Cap one pread so a multi-MB model/IPL request can't hold the SD card for 100+ ms at a time: other threads' FS
// requests (the radio's Ogg and the user tracks' MP3 reads, through ReadFile and stdio, not pread) interleave
// between slices. g_switch_pread_lock itself has one caller, this file's reader thread, so it is never contended
#define CDSTREAM_MAX_READ_BYTES (256 * 1024)
#endif

char gCdImageNames[MAX_CDIMAGES][64];

namespace {

struct Channel
{
    unsigned int posn;
    unsigned int size;  // sectors still to read: nonzero while queued or reading
    void *buffer;
    int file;
#ifdef __SWITCH__
    int image;
#endif
    bool loading;
    int error;
};

int imageFiles[MAX_CDIMAGES];
#ifdef __SWITCH__
int imagesClosed, imagesNotClosed;  // since one was last opened, for the shutdown screen

void CloseImages()
{
    for (int i = 0; i < MAX_CDIMAGES; i++) {
        if (imageFiles[i] >= 0) {
            if (close(imageFiles[i]) == 0)
                imagesClosed++;
            else
                imagesNotClosed++;
        }
        imageFiles[i] = -1;
        gCdImageNames[i][0] = '\0';
    }
}
#endif
int numChannels;
Channel *channels;
int lastPosnRead;

pthread_t reader;
bool readerRunning;
bool readerStopping;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t queued = PTHREAD_COND_INITIALIZER;  // a request was added (or the reader should stop)
pthread_cond_t done = PTHREAD_COND_INITIALIZER;    // a request ended
int *queue;  // channels in request order, a ring of numChannels + 1
int queueFirst, queueLast;

void *ReaderMain(void *)
{
    pthread_mutex_lock(&lock);
    for (;;) {
        PortWaitNote("a CD stream request");
        while (queueFirst == queueLast && !readerStopping)
            pthread_cond_wait(&queued, &lock);
        PortWaitNote(NULL);
        if (readerStopping)
            break;
        Channel &channel = channels[queue[queueFirst]];
        channel.loading = true;
        int file = channel.file;
#ifdef __SWITCH__
        int image = channel.image;
#endif
        void *buffer = channel.buffer;
        size_t bytes = (size_t)channel.size * CDSTREAM_SECTOR_SIZE;
        off_t offset = (off_t)channel.posn * CDSTREAM_SECTOR_SIZE;
        pthread_mutex_unlock(&lock);

        int error = 0;
        size_t total = 0;
        while (total < bytes) {
            size_t want = bytes - total;
#ifdef __SWITCH__
            if (want > CDSTREAM_MAX_READ_BYTES)
                want = CDSTREAM_MAX_READ_BYTES;
#endif
#ifdef __SWITCH__
            // the long-frame tracer's (osw_linux.cpp): timed only while it's on (ShowFPS / Debug Menu)
            unsigned long long sliceStart = portRateTrace ? PortNanoseconds() : 0;
#endif
            ssize_t got = pread(file, (char *)buffer + total, want, offset + total);
#ifdef __SWITCH__
            if (sliceStart)
                PortSwitchNotePread(PortNanoseconds() - sliceStart);
#endif
            if (got < 0 && errno == EINTR)
                continue;
            if (got <= 0) {
                // PC's ReadFile succeeds at the end of the file with fewer bytes: only a failure is an error
                if (got < 0) {
#ifdef __SWITCH__
                    int err = errno;
                    const char *imgName = (image >= 0 && image < MAX_CDIMAGES && gCdImageNames[image][0])
                                              ? gCdImageNames[image]
                                              : "(unknown.img)";
                    static int sLastReadErr = 0;
                    static int sLastReadImg = -1;
                    static unsigned int sSuppressedReadErrs = 0;
                    if (err != sLastReadErr || image != sLastReadImg) {
                        PortSwitchLogError("[CdStream] pread failed on %s (offset=%lld, want=%lu, errno=%d: %s, suppressed=%u)",
                                           imgName, (long long)(offset + total), (unsigned long)want, err, strerror(err),
                                           sSuppressedReadErrs);
                        sLastReadErr = err;
                        sLastReadImg = image;
                        sSuppressedReadErrs = 0;
                    } else {
                        sSuppressedReadErrs++;
                    }
#endif
                    error = CDSTREAM_STATUS_READ_ERROR;
                }
                break;
            }
            total += (size_t)got;
        }

        pthread_mutex_lock(&lock);
        channel.error = error;
        channel.size = 0;
        channel.loading = false;
        queueFirst = (queueFirst + 1) % (numChannels + 1);
        pthread_cond_broadcast(&done);
    }
    pthread_mutex_unlock(&lock);
    return NULL;
}

}  // namespace

int32 GetGTA3ImgSize()
{
    struct stat info;
    if (imageFiles[0] < 0 || fstat(imageFiles[0], &info) != 0)
        return 0;
    return (int32)info.st_size;
}

void CdStreamInit(int count)
{
    for (int i = 0; i < MAX_CDIMAGES; i++) {
        imageFiles[i] = -1;
        gCdImageNames[i][0] = '\0';
    }
    numChannels = count;
    channels = new Channel[count];
    memset(channels, 0, sizeof(Channel) * count);
    queue = new int[count + 1];
    queueFirst = queueLast = 0;
    readerStopping = false;
    readerRunning = pthread_create(&reader, NULL, ReaderMain, NULL) == 0;
    if (!readerRunning) {
        printf("%s: failed to create streaming thread\n", "cdvd_stream");
#ifdef __SWITCH__
        PortSwitchLogFatal("[CdStream] Failed to create cdvd_stream pthread reader");
#endif
    }
}

void CdStreamShutdown()
{
    if (readerRunning) {
        pthread_mutex_lock(&lock);
        readerStopping = true;
        pthread_cond_broadcast(&queued);
        pthread_mutex_unlock(&lock);
        pthread_join(reader, NULL);
        readerRunning = false;
    }
#ifdef __SWITCH__
    // the way to the HOME menu and a quit from the main menu don't come by CdStreamRemoveImages. With no channels
    // CdStreamInit hasn't run yet, or this has already: imageFiles has nothing of its own
    if (channels)
        CloseImages();
#endif
    delete[] queue;
    delete[] channels;
    queue = NULL;
    channels = NULL;
}

int CdStreamOpen(const char *pFilename, bool)
{
    int i;
    for (i = 0; i < MAX_CDIMAGES; i++)
        if (imageFiles[i] < 0)
            break;
    if (i == MAX_CDIMAGES)
        return 0;
    std::string resolved = ResolvePath(pFilename);
    imageFiles[i] = open(resolved.c_str(), O_RDONLY);
    if (imageFiles[i] < 0) {
#ifdef __SWITCH__
        int err = errno;
        PortSwitchLogError("[CdStream] CdStreamOpen failed: %s -> %s (errno=%d: %s)",
                           pFilename ? pFilename : "(null)", resolved.c_str(), err, strerror(err));
#endif
        return 0;
    }
#ifdef __SWITCH__
    imagesClosed = imagesNotClosed = 0;
    PortSwitchLogInfo("[CdStream] Opened archive[%d]: %s", i, pFilename ? pFilename : "");
#endif
    strncpy(gCdImageNames[i], pFilename, sizeof(gCdImageNames[i]) - 1);
    gCdImageNames[i][sizeof(gCdImageNames[i]) - 1] = '\0';
    return i << CDSTREAM_IMAGE_SHIFT;
}

int CdStreamRead(int cid, void *pBuffer, unsigned int posn, unsigned int size)
{
    lastPosnRead = posn + size;
    int image = posn >> CDSTREAM_IMAGE_SHIFT;
    pthread_mutex_lock(&lock);
    Channel &channel = channels[cid];
    if (channel.size || channel.loading) {
        pthread_mutex_unlock(&lock);
        return 0;
    }
    channel.file = imageFiles[image];
#ifdef __SWITCH__
    channel.image = image;
#endif
    channel.error = 0;
    channel.posn = posn & CDSTREAM_SECTOR_MASK;
    channel.size = size;
    channel.buffer = pBuffer;
    if (portRateTrace) {
        portRateCdReads++;
        portRateCdBytes += (unsigned long long)size * CDSTREAM_SECTOR_SIZE;
    }
    queue[queueLast] = cid;
    queueLast = (queueLast + 1) % (numChannels + 1);
    pthread_cond_signal(&queued);
    pthread_mutex_unlock(&lock);
    return 1;
}

int CdStreamGetStatus(int cid)
{
    int status = 0;
    pthread_mutex_lock(&lock);
    Channel &channel = channels[cid];
    if (channel.loading)
        status = CDSTREAM_STATUS_READING;
    else if (channel.size)
        status = CDSTREAM_STATUS_QUEUED;
    else if (channel.error) {
        status = channel.error;
        channel.error = 0;
    }
    pthread_mutex_unlock(&lock);
    return status;
}

int CdStreamGetLastPosn() { return lastPosnRead; }

int CdStreamSync(int cid)
{
    unsigned long long start = portRateTrace ? PortNanoseconds() : 0;
    pthread_mutex_lock(&lock);
    Channel &channel = channels[cid];
    if (channel.size)
        PortWaitNote("the CD stream's read of a channel (CdStreamSync)", &channel);
    while (channel.size)
        pthread_cond_wait(&done, &lock);
    PortWaitNote(NULL);
    channel.loading = false;
    int error = channel.error;
    pthread_mutex_unlock(&lock);
    if (portRateTrace)
        portRateCdWait += PortNanoseconds() - start;
    return error;
}

void CdStreamRemoveImages()
{
    for (int i = 0; i < numChannels; i++)
        CdStreamSync(i);
#ifdef __SWITCH__
    CloseImages();
#else
    for (int i = 0; i < MAX_CDIMAGES; i++) {
        if (imageFiles[i] >= 0)
            close(imageFiles[i]);
        imageFiles[i] = -1;
        gCdImageNames[i][0] = '\0';
    }
#endif
}

#ifdef __SWITCH__
// the shutdown screen's (switch_pcb.c): how many of the last ones opened are closed, and how many aren't
extern "C" int PortSwitchArchivesClosed(int *outOpen)
{
    int left = imagesNotClosed;
    for (int i = 0; channels && i < MAX_CDIMAGES; i++) {
        if (imageFiles[i] >= 0)
            left++;
    }
    *outOpen = left;
    return imagesClosed;
}
#endif
