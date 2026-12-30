#include <stdio.h>
#include <stdlib.h>
#include "RQES2.h"
#include "../RQTexture.h"
#include "../RQRenderTarget.h"
#include "../RQVector.h"
#include "../../../../OSWrapper/OS_BASE/LIB/LIBArray.h"
#include "../../../../OSWrapper/OS_BASE/OS/OSSystem.h"
#include "../../../../glue/renderer_glue.h"  // PC: rqTextureFromBackBuffer

// defined in src/texdb/batexdb_runtime.cpp
bool IsLowSpecDevice();
// defined in RQES2ATCConversion.cpp (PC: as it defines them, DXT1's, DXT3's and DXT5's converting in place, with no
// result: MSVC's names have the return type, which the Windows exe's link checks, #4688)
void ATCConvertFromDXT1(int w, int h, void *data);
void *ATCConvertFromDXT1A(int w, int h, void *data);
void ATCConvertFromDXT3(int w, int h, void *data);
void ATCConvertFromDXT5(int w, int h, void *data);
// defined in gl2toes2
void wrapped_glCompressedTexImage2D(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height,
                                    GLsizei imageSize, const void *data);

struct ES2Resource
{
    unsigned int resourceSize;
    GLuint id;
};

class ES2ResourceContainer
{
public:
    OSArray<ES2Resource> availableResources;
    int maxUnusedSize;
    int curSize;

public:
    ES2ResourceContainer(unsigned int maxSize);
    GLuint GetResource(unsigned int size);
    void PutResource(GLuint id, unsigned int size);
    void Cleanup();

protected:
    virtual void DeleteResource(GLuint) = 0;
};

class ES2TextureContainer : public ES2ResourceContainer
{
public:
    ES2TextureContainer()
        : ES2ResourceContainer(0)
    {
    }

protected:
    virtual void DeleteResource(GLuint id) { glDeleteTextures(1, &id); }
};

// A pool of freed GL objects for reuse: an exact size match first, else one at most half as big again
GLuint ES2ResourceContainer::GetResource(unsigned int size)
{
    for (unsigned int i = 0; i < availableResources.n(); i++)
    {
        if (availableResources[i].resourceSize == size)
        {
            GLuint ret = availableResources[i].id;
            curSize -= size;
            availableResources.RemoveUnordered(i);
            return ret;
        }
    }
    for (unsigned int i = 0; i < availableResources.n(); i++)
    {
        if (availableResources[i].resourceSize > size && availableResources[i].resourceSize <= size * 3 / 2)
        {
            GLuint ret = availableResources[i].id;
            curSize -= availableResources[i].resourceSize;
            availableResources.RemoveUnordered(i);
            return ret;
        }
    }
    return 0;
}

// Resources of a quarter of the pool or more aren't kept; to make room, random ones are evicted
void ES2ResourceContainer::PutResource(GLuint id, unsigned int size)
{
    if (size >= maxUnusedSize / 4)
    {
        DeleteResource(id);
        return;
    }
    while (availableResources.n() && curSize + size > maxUnusedSize)
    {
        int toDelete = abs(rand()) % availableResources.n();
        curSize -= availableResources[toDelete].resourceSize;
        DeleteResource(availableResources[toDelete].id);
        availableResources.RemoveUnordered(toDelete);
    }
    curSize += size;
    ES2Resource newResource;
    newResource.resourceSize = size;
    newResource.id = id;
    availableResources.Add(newResource);
}

void ES2ResourceContainer::Cleanup()
{
    curSize = 0;
    for (int i = 0; i < availableResources.n(); i++)
        DeleteResource(availableResources[i].id);
    availableResources.Clear();
}

ES2ResourceContainer::ES2ResourceContainer(unsigned int maxSize)
    : maxUnusedSize(maxSize),
      curSize(0)
{
}

#ifdef __SWITCH__
// CarlNX v0.8.1: the deleted textures kept for reuse, in place of the pool above.
//
// A new texture's memory is a buffer object of its own: allocated, mapped for the GPU and cleared by libdrm_nouveau,
// about 0.9 ms at the stock 1020 MHz, and deleting it waits for the GPU's last use of it. Mesa 20.1 uses a texture
// object's memory again when a glTexImage2D fits it (st_AllocTextureImageBuffer): the same format, and the level's size
// that of the same level there. The pool above goes by the size in bytes alone, so most of what it gave out was of
// another shape, and its memory was made anew all the same.
//
// The key is thus all that decides that memory: the format, the width, the height and whether there are mipmaps. The
// number of levels follows from those: a texture with mipmaps always has them down to 1 x 1, one without has one. A
// render target's texture isn't in the key as it never comes here (~ES2Texture deletes it).
//
// The one longest out of use goes first, both to be used again and to be deleted: the GPU is done with it by then. Past
// a soft limit, of bytes or of textures, a few are deleted a frame, so an area change's don't all go in one: on hardware
// a teleport gave back over 1000 at once, and with room for 1536 and no soft limit on their number (29 MB) each
// one deleted another there and then, 283 ms in a frame. The hard limits, which hold at once, leave room for two such
// teleports. The queue's thread alone is here, but for the totals.
extern "C" int PortSwitchMemoryIsAmple(void);
// not renamed with the rest here, as they are elsewhere: osw_linux.cpp and switch_upload_pool.c
extern unsigned portRqTexturesReused, portRqTexturesNew;
extern "C" void (*portRqTextureRecyclerLog)(void);
extern "C" unsigned (*portRqTexturesAlive)(void);
extern "C" void PortSwitchLogInfo(const char *format, ...);
unsigned long long RQ_Nanoseconds();  // RenderQueue.cpp

enum
{
    RECYCLER_TEXTURES = 4096,  // the hard limit on their number
    RECYCLER_SOFT_TEXTURES = 2048,
    RECYCLER_BUCKETS = 1024,
    RECYCLER_TRIM_PER_SWAP = 8,
    RECYCLER_TRIM_NS = 1000000,  // no more are begun in a frame after this long
    RECYCLER_STOCK = 96,  // of each of kStockSides' textures
    RECYCLER_STOCK_MAX = RECYCLER_SOFT_TEXTURES - 256,  // with as many kept, none are made for the stock
    RECYCLER_SHAPES = 128,
    RECYCLER_SHAPES_LOGGED = 10,
};

struct RecycledTexture
{
    unsigned long long key;
    GLuint id;
    unsigned int size;
    // indices into recycled, -1 for none: every kept texture by age, and those of its bucket by age. A free entry's
    // `newer` is the next free one
    short older, newer;
    short bucketOlder, bucketNewer;
};

struct RecyclerShape
{
    unsigned long long key;
    unsigned int made;
};

static RecycledTexture recycled[RECYCLER_TEXTURES];
static short recyclerFree, recyclerOldest, recyclerNewest;
static short recyclerBucketOldest[RECYCLER_BUCKETS], recyclerBucketNewest[RECYCLER_BUCKETS];
static unsigned int recyclerCount, recyclerBytes;
static unsigned int recyclerSoftBytes, recyclerHardBytes, recyclerTextureBytes;
// for carlnx.log: totals, and the shapes made new, to tell what would be worth making ahead of time
static unsigned int recyclerTrimmed, recyclerForced, recyclerTooLarge;  // deleted: a few a frame, at a hard limit
static unsigned int recyclerCountPeak;
static unsigned int texturesAlive, texturesAlivePeak;  // the kept ones too
static RecyclerShape recyclerShapes[RECYCLER_SHAPES];

// CarlNX v0.9.1: the stock, textures made ahead of their need. About 99 small textures were needed in one frame, with
// none of their shape kept, and making them took 98 of a frame's 114 ms (Vinewood, at the stock 1020 MHz). So of the two
// shapes made new the most by far, square DXT1 without mipmaps, some are always kept: one is made a frame, 1 ms, while
// there are fewer, and none in a frame that made one for the game
static const unsigned int kStockSides[] = {64, 32};
enum { STOCK_SHAPES = sizeof(kStockSides) / sizeof(kStockSides[0]) };
static bool recyclerStocks;                          // not where memory is short
static unsigned int recyclerStock[STOCK_SHAPES];     // the kept ones of those shapes, whatever they came from
static unsigned int recyclerStocked;                 // for carlnx.log: those made for it

static unsigned long long RecyclerKey(unsigned int width, unsigned int height, RQTextureFormat format, bool mips)
{
    return (unsigned long long)(width & 0xffff) | (unsigned long long)(height & 0xffff) << 16 |
           (unsigned long long)format << 32 | (unsigned long long)(mips ? 1 : 0) << 40;
}

static unsigned int RecyclerHash(unsigned long long key)
{
    return (unsigned int)((key * 0x9e3779b97f4a7c15ull) >> 32);
}

// all the levels, in whole pages. The GPU's tiles can take some more
static unsigned int RecyclerSize(unsigned int width, unsigned int height, RQTextureFormat format, bool mips)
{
    unsigned int size = RQTexture::GetTextureSize(width, height, format);
    while (mips && (width > 1 || height > 1))
    {
        width = RQMax(width >> 1, 1u);
        height = RQMax(height >> 1, 1u);
        size += RQTexture::GetTextureSize(width, height, format);
    }
    return (size + 0xfff) & ~0xfffu;
}

// a texture's shape was added to the kept ones or taken from them
static void RecyclerNoteStock(unsigned long long key, int change)
{
    for (int i = 0; i < STOCK_SHAPES; i++)
    {
        if (key == RecyclerKey(kStockSides[i], kStockSides[i], TF_DXT1, false))
            recyclerStock[i] += change;
    }
}

static void RecyclerDeleteTexture(GLuint id)
{
    glDeleteTextures(1, &id);
    texturesAlive--;
}

// out of both lists; returns its name
static GLuint RecyclerRemove(short index)
{
    RecycledTexture &entry = recycled[index];
    const unsigned int bucket = RecyclerHash(entry.key) % RECYCLER_BUCKETS;
    if (entry.older >= 0)
        recycled[entry.older].newer = entry.newer;
    else
        recyclerOldest = entry.newer;
    if (entry.newer >= 0)
        recycled[entry.newer].older = entry.older;
    else
        recyclerNewest = entry.older;
    if (entry.bucketOlder >= 0)
        recycled[entry.bucketOlder].bucketNewer = entry.bucketNewer;
    else
        recyclerBucketOldest[bucket] = entry.bucketNewer;
    if (entry.bucketNewer >= 0)
        recycled[entry.bucketNewer].bucketOlder = entry.bucketOlder;
    else
        recyclerBucketNewest[bucket] = entry.bucketOlder;
    entry.newer = recyclerFree;
    recyclerFree = index;
    recyclerCount--;
    recyclerBytes -= entry.size;
    RecyclerNoteStock(entry.key, -1);
    return entry.id;
}

static void RecyclerDeleteOldest()
{
    RecyclerDeleteTexture(RecyclerRemove(recyclerOldest));
}

static void RecyclerNoteShape(unsigned long long key)
{
    unsigned int slot = RecyclerHash(key) % RECYCLER_SHAPES;
    for (int i = 0; i < RECYCLER_SHAPES; i++, slot = (slot + 1) % RECYCLER_SHAPES)
    {
        if (recyclerShapes[slot].made == 0)
            recyclerShapes[slot].key = key;
        if (recyclerShapes[slot].key == key)
        {
            recyclerShapes[slot].made++;
            return;
        }
    }
}

// a kept texture of this very shape, 0 when there's none
static GLuint RecyclerGet(unsigned long long key)
{
    for (short i = recyclerBucketOldest[RecyclerHash(key) % RECYCLER_BUCKETS]; i >= 0; i = recycled[i].bucketNewer)
    {
        if (recycled[i].key == key)
        {
            __atomic_fetch_add(&portRqTexturesReused, 1u, __ATOMIC_RELAXED);
            return RecyclerRemove(i);
        }
    }
    __atomic_fetch_add(&portRqTexturesNew, 1u, __ATOMIC_RELAXED);
    RecyclerNoteShape(key);
    return 0;
}

static void RecyclerPut(GLuint id, unsigned long long key, unsigned int size)
{
    if (!id)
        return;
    if (size > recyclerTextureBytes)
    {
        RecyclerDeleteTexture(id);
        recyclerTooLarge++;
        return;
    }
    while (recyclerCount && (recyclerFree < 0 || recyclerBytes + size > recyclerHardBytes))
    {
        RecyclerDeleteOldest();
        recyclerForced++;
    }

    const short index = recyclerFree;
    const unsigned int bucket = RecyclerHash(key) % RECYCLER_BUCKETS;
    RecycledTexture &entry = recycled[index];
    recyclerFree = entry.newer;
    entry.key = key;
    entry.id = id;
    entry.size = size;
    entry.older = recyclerNewest;
    entry.newer = -1;
    entry.bucketOlder = recyclerBucketNewest[bucket];
    entry.bucketNewer = -1;
    if (recyclerNewest >= 0)
        recycled[recyclerNewest].newer = index;
    else
        recyclerOldest = index;
    recyclerNewest = index;
    if (recyclerBucketNewest[bucket] >= 0)
        recycled[recyclerBucketNewest[bucket]].bucketNewer = index;
    else
        recyclerBucketOldest[bucket] = index;
    recyclerBucketNewest[bucket] = index;
    recyclerBytes += size;
    RecyclerNoteStock(key, 1);
    if (++recyclerCount > recyclerCountPeak)
        recyclerCountPeak = recyclerCount;
}

static void RecyclerMakeStock();

// each frame's (RQ_Command_rqSwapBuffers)
void ES2TrimTextures()
{
    if (recyclerBytes <= recyclerSoftBytes && recyclerCount <= RECYCLER_SOFT_TEXTURES)
    {
        RecyclerMakeStock();
        return;
    }
    const unsigned long long start = RQ_Nanoseconds();
    for (int i = 0; i < RECYCLER_TRIM_PER_SWAP; i++)
    {
        RecyclerDeleteOldest();
        recyclerTrimmed++;
        if ((recyclerBytes <= recyclerSoftBytes && recyclerCount <= RECYCLER_SOFT_TEXTURES) ||
            RQ_Nanoseconds() - start >= RECYCLER_TRIM_NS)
            break;
    }
}

static void RecyclerLog();
static unsigned CountTexturesAlive();

void ES2InitTextures()
{
    for (int i = 0; i < RECYCLER_TEXTURES; i++)
        recycled[i].newer = (short)(i + 1 < RECYCLER_TEXTURES ? i + 1 : -1);
    for (int i = 0; i < RECYCLER_BUCKETS; i++)
        recyclerBucketOldest[i] = recyclerBucketNewest[i] = -1;
    recyclerFree = 0;
    recyclerOldest = recyclerNewest = -1;
    recyclerCount = recyclerBytes = 0;
    // One texture may take 4 MB: 1024 x 1024 of 32 bits, or any DXT one up to that size with its mipmaps. The pool above
    // deleted all of 1 MB and more. In the applet mode the limits are about that pool's
    const bool ample = PortSwitchMemoryIsAmple() != 0;
    recyclerSoftBytes = ample ? 48u << 20 : 4u << 20;
    recyclerHardBytes = ample ? 96u << 20 : 6u << 20;
    recyclerTextureBytes = ample ? 4u << 20 : 1u << 20;
    recyclerStocks = ample;
    portRqTextureRecyclerLog = RecyclerLog;
    portRqTexturesAlive = CountTexturesAlive;
}

void RQ_Command_rqCleanup(char *&qData)
{
    while (recyclerCount)
        RecyclerDeleteOldest();
}

// the shutdown screen's (switch_pcb.c): the textures there are, the kept ones too. With the queue's thread stopped
static unsigned CountTexturesAlive() { return texturesAlive; }

// at the end, with the queue's thread out of GL
static void RecyclerLog()
{
    static const char *const names[] = {"RGBA8888", "RGB888", "RGB565", "RGBA5551", "RGBA4444", "L8",
                                        "LA88",     "DXT1",   "DXT1A",  "DXT3",     "DXT5"};
    PortSwitchLogInfo("[GLES] texture recycler: %u hits, %u misses, %u KB kept in %u, at most %u (soft limit %u KB, %u) | "
                      "deleted: %u over the soft limit, %u at the hard limit, %u too large | textures alive: %u, at most "
                      "%u | made for the stock: %u, %u and %u in it now",
                      portRqTexturesReused, portRqTexturesNew, recyclerBytes / 1024u, recyclerCount, recyclerCountPeak,
                      recyclerSoftBytes / 1024u, (unsigned int)RECYCLER_SOFT_TEXTURES, recyclerTrimmed, recyclerForced,
                      recyclerTooLarge, texturesAlive, texturesAlivePeak, recyclerStocked, recyclerStock[0],
                      recyclerStock[1]);

    char text[512];
    int used = 0;
    text[0] = '\0';
    for (int n = 0; n < RECYCLER_SHAPES_LOGGED; n++)
    {
        int most = 0;
        for (int i = 1; i < RECYCLER_SHAPES; i++)
        {
            if (recyclerShapes[i].made > recyclerShapes[most].made)
                most = i;
        }
        if (recyclerShapes[most].made == 0)
            break;
        const unsigned long long key = recyclerShapes[most].key;
        const unsigned int format = (unsigned int)(key >> 32) & 0xff;
        const int wrote = snprintf(text + used, sizeof(text) - used, " %s/%ux%u%s=%u",
                                   format < sizeof(names) / sizeof(names[0]) ? names[format] : "other",
                                   (unsigned int)(key & 0xffff), (unsigned int)(key >> 16) & 0xffff,
                                   (key >> 40) & 1 ? "+mips" : "", recyclerShapes[most].made);
        if (wrote < 0 || used + wrote >= (int)sizeof(text))
            break;
        used += wrote;
        recyclerShapes[most].made = 0;
    }
    if (used)
        PortSwitchLogInfo("[GLES] textures made new, the most by shape:%s", text);
}
#else
ES2TextureContainer es2TexPool;

void ES2InitTextures()
{
    es2TexPool.maxUnusedSize = IsLowSpecDevice() ? 0x100000 : 0x400000;
}

void RQ_Command_rqCleanup(char *&qData)
{
    es2TexPool.Cleanup();
}
#endif

RQTextureFormat GetES2TargetFormat(RQRenderTarget *forTarget)
{
    return forTarget->GetColorType() == TCT_RGB_565 ? TF_RGB_565 : TF_RGBA_8888;
}

class ES2Texture : public RQTexture
{
public:
    static GLuint curActiveTexture;
    static GLuint boundTextures[8];
    static GLuint activeTextures[3];
    GLuint texID;

    ES2Texture(RQTextureFormat f, unsigned int w, unsigned int h, bool mips)
        : RQTexture(f, w, h, mips),
          texID(0)
    {
    }
    ES2Texture(RQRenderTarget *forTarget, unsigned int w, unsigned int h)
        : RQTexture(GetES2TargetFormat(forTarget), w, h, false),
          texID(0)
    {
        target = forTarget;
    }
    virtual ~ES2Texture()
    {
        for (unsigned int i = 0; i < 8; i++)
        {
            if (boundTextures[i] == texID && boundTextures[i])
                BindTexture(0, i, true);
        }
        for (unsigned int i = 0; i < 3; i++)
        {
            if (activeTextures[i] == texID)
                activeTextures[i] = 0;
        }
        if (target)
            glDeleteTextures(1, &texID);
        else
#ifdef __SWITCH__
            RecyclerPut(texID, RecyclerKey(width, height, format, hasMips),
                        RecyclerSize(width, height, format, hasMips));
#else
            es2TexPool.PutResource(texID, GetTextureSize(width, height, format));
#endif
    }
    virtual void UploadMip(unsigned int mipLevel, const void *data)
    {
        unsigned int mipsize = GetMipSize(mipLevel);
        // The pixels go into the queue when they fit; else the queue gets the caller's pointer and is flushed, so
        // the render thread has read them before this returns. The data size word (0 for a pointer) tells
        // rqTextureMip which
        if (renderQueue->HasFree(mipsize + 64))
        {
            renderQueue->QueueCommand(rqTextureMip);
            {
                // the original's type (the DWARF's), though this is a texture
                const ES2Shader *send = (const ES2Shader *)this;
                renderQueue->QueueData(&send, sizeof(send));
            }
            {
                const unsigned int send = mipLevel;
                renderQueue->QueueData(&send, sizeof(send));
            }
            {
                const unsigned int send = mipsize;
                renderQueue->QueueData(&send, sizeof(send));
            }
            unsigned int oldSize = mipsize;
            if (mipsize & 3)
                mipsize = (mipsize + 3) & ~3;
            renderQueue->QueueData(&mipsize, sizeof(mipsize));
            renderQueue->QueueDataAligned(data, oldSize);
            renderQueue->ApplyQueued();
        }
        else
        {
            renderQueue->QueueCommand(rqTextureMip);
            {
                const ES2Texture *send = this;
                renderQueue->QueueData(&send, sizeof(send));
            }
            {
                const unsigned int send = mipLevel;
                renderQueue->QueueData(&send, sizeof(send));
            }
            {
                const unsigned int send = mipsize;
                renderQueue->QueueData(&send, sizeof(send));
            }
            {
                const unsigned int send = 0;
                renderQueue->QueueData(&send, sizeof(send));
            }
            renderQueue->QueueDataAligned(&data, sizeof(data));
            renderQueue->ApplyQueued();
            renderQueue->Flush();
        }
    }
    virtual void Select(unsigned int slot)
    {
        selected[slot] = this;
        renderQueue->QueueCommand(rqSelectTexture);
        {
            const ES2Texture *send = this;
            renderQueue->QueueData(&send, sizeof(send));
        }
        {
            const unsigned int send = slot;
            renderQueue->QueueData(&send, sizeof(send));
        }
        renderQueue->ApplyQueued();
    }
    static void SetActiveTextureSlot(GLuint slotID)
    {
        if (curActiveTexture != slotID)
        {
            glActiveTexture(GL_TEXTURE0 + slotID);
            curActiveTexture = slotID;
        }
    }
    static void BindTexture(GLuint id, GLuint slotID, bool force)
    {
        if (force || boundTextures[slotID] != id)
        {
            SetActiveTextureSlot(slotID);
            glBindTexture(GL_TEXTURE_2D, id);
            boundTextures[slotID] = id;
        }
    }
    static void SetActiveTexture(GLuint id, GLuint slotID) { activeTextures[slotID] = id; }
    static void BindActiveTextures()
    {
        for (int i = 0; i < 3; i++)
        {
            if (activeTextures[i])
                BindTexture(activeTextures[i], i, false);
        }
    }
};

GLuint ES2Texture::curActiveTexture = 0xff;
GLuint ES2Texture::boundTextures[8] = {(GLuint)-1, (GLuint)-1, (GLuint)-1, (GLuint)-1,
                                       (GLuint)-1, (GLuint)-1, (GLuint)-1, (GLuint)-1};
GLuint ES2Texture::activeTextures[3];

void ES2BindActiveTextures()
{
    ES2Texture::BindActiveTextures();
}

RQTexture *RQTexture::Create(RQTextureFormat f, unsigned int w, unsigned int h, bool mips)
{
    ES2Texture *ret = new ES2Texture(f, w, h, mips);
    renderQueue->QueueCommand(rqInitTexture);
    {
        const ES2Texture *send = ret;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
    return ret;
}

void RQTexture::Delete(RQTexture *toDelete)
{
    for (unsigned int i = 0; i < 4; i++)
    {
        if (selected[i] == toDelete)
            selected[i] = NULL;
    }
    renderQueue->QueueCommand(rqDeleteTexture);
    {
        const ES2Texture *send = (ES2Texture *)toDelete;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
}

// a new texture's parameters. The filter also has Mesa make one level alone, not all of them, for one without mipmaps
static void BindNewTexture(GLuint id)
{
    // Unit 5 is a scratch unit for uploads and parameter changes, away from the 3 units draws use
    ES2Texture::BindTexture(id, 5, true);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (RQHasCap(RQC_Aniso))
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 2.0f);
}

void RQ_Command_rqInitTexture(char *&qData)
{
    ES2Texture *tex = RQ_PopFromQueue<ES2Texture *>(qData);
#ifdef __SWITCH__
    tex->texID = RecyclerGet(RecyclerKey(tex->GetWidth(), tex->GetHeight(), tex->GetFormat(), tex->HasMips()));
    if (!tex->texID)
    {
        glGenTextures(1, &tex->texID);
        if (++texturesAlive > texturesAlivePeak)
            texturesAlivePeak = texturesAlive;
    }
#else
    tex->texID = es2TexPool.GetResource(RQTexture::GetTextureSize(tex->GetWidth(), tex->GetHeight(), tex->GetFormat()));
    if (!tex->texID)
        glGenTextures(1, &tex->texID);
#endif
    BindNewTexture(tex->texID);
}

void RQ_Command_rqDeleteTexture(char *&qData)
{
    ES2Texture *toDelete = RQ_PopFromQueue<ES2Texture *>(qData);
    delete toDelete;
}

void RQ_Command_rqSelectTexture(char *&qData)
{
    ES2Texture *tex = RQ_PopFromQueue<ES2Texture *>(qData);
    unsigned int slot = RQ_PopFromQueue<unsigned int>(qData);
    ES2Texture::SetActiveTexture(tex->texID, slot);
}

void RQ_Command_rqTextureMipMode(char *&qData)
{
    ES2Texture *tex = RQ_PopFromQueue<ES2Texture *>(qData);
    RQMipMode mode = (RQMipMode)RQ_PopFromQueue<unsigned int>(qData);
    ES2Texture::BindTexture(tex->texID, 5, true);
    switch (mode)
    {
    case MM_None:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        break;
    case MM_NearestLinear:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        break;
    case MM_LinearLinear:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        break;
    }
}

void RQ_Command_rqTextureAniso(char *&qData)
{
    ES2Texture *tex = RQ_PopFromQueue<ES2Texture *>(qData);
    RQAnisoMode anisoMode = (RQAnisoMode)RQ_PopFromQueue<unsigned int>(qData);
    ES2Texture::BindTexture(tex->texID, 5, true);
    switch (anisoMode)
    {
    case AM_Normal:
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 2.0f);
        break;
    case AM_High:
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 4.0f);
        break;
    }
}

void RQ_Command_rqTextureWrap(char *&qData)
{
    ES2Texture *tex = RQ_PopFromQueue<ES2Texture *>(qData);
    RQWrapMode wrapX = (RQWrapMode)RQ_PopFromQueue<unsigned int>(qData);
    RQWrapMode wrapY = (RQWrapMode)RQ_PopFromQueue<unsigned int>(qData);
    ES2Texture::BindTexture(tex->texID, 5, true);
    switch (wrapX)
    {
    case WM_Clamp:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        break;
    case WM_Repeat:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        break;
    }
    switch (wrapY)
    {
    case WM_Clamp:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        break;
    case WM_Repeat:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        break;
    }
}

struct ES2TexFormatInfo
{
    RQTextureFormat sanityCheck;
    bool isCompressed;
    GLenum format;
    GLenum type;
};

ES2TexFormatInfo formatTable[19] = {
    {TF_RGBA_8888, false, GL_RGBA, GL_UNSIGNED_BYTE},
    {TF_RGB_888, false, GL_RGB, GL_UNSIGNED_BYTE},
    {TF_RGB_565, false, GL_RGB, GL_UNSIGNED_SHORT_5_6_5},
    {TF_RGBA_5551, false, GL_RGBA, GL_UNSIGNED_SHORT_5_5_5_1},
    {TF_RGBA_4444, false, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4},
    {TF_L_8, false, GL_LUMINANCE, GL_UNSIGNED_BYTE},
    {TF_LA_88, false, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE},
    {TF_DXT1, true, GL_RGB, GL_COMPRESSED_RGB_S3TC_DXT1_EXT},
    {TF_DXT1A, true, GL_RGBA, GL_COMPRESSED_RGBA_S3TC_DXT1_EXT},
    {TF_DXT3, true, GL_RGBA, GL_COMPRESSED_RGBA_S3TC_DXT3_EXT},
    {TF_DXT5, true, GL_RGBA, GL_COMPRESSED_RGBA_S3TC_DXT5_EXT},
    {TF_ATC_NoAlpha, true, GL_RGB, GL_ATC_RGB_AMD},
    {TF_ATC_InterpAlpha, true, GL_RGBA, GL_ATC_RGBA_INTERPOLATED_ALPHA_AMD},
    {TF_ATC_ExplicitAlpha, true, GL_RGBA, GL_ATC_RGBA_EXPLICIT_ALPHA_AMD},
    {TF_PVR_2BPP_RGB, true, GL_RGB, GL_COMPRESSED_RGB_PVRTC_2BPPV1_IMG},
    {TF_PVR_2BPP_RGBA, true, GL_RGBA, GL_COMPRESSED_RGBA_PVRTC_2BPPV1_IMG},
    {TF_PVR_4BPP_RGB, true, GL_RGB, GL_COMPRESSED_RGB_PVRTC_4BPPV1_IMG},
    {TF_PVR_4BPP_RGBA, true, GL_RGBA, GL_COMPRESSED_RGBA_PVRTC_4BPPV1_IMG},
    {TF_ETC1, true, GL_RGB, GL_ETC1_RGB8_OES},
};

#ifdef __SWITCH__
// CarlNX v0.8.0: the long-frame tracer's (osw_linux.cpp), the texture data uploaded while it can write
extern bool portRateTrace;
extern unsigned long long portRqTextureBytes;
#endif

void RQ_Command_rqTextureMip(char *&qData)
{
    ES2Texture *tex = RQ_PopFromQueue<ES2Texture *>(qData);
    unsigned int level = RQ_PopFromQueue<unsigned int>(qData);
    unsigned int size = RQ_PopFromQueue<unsigned int>(qData);
#ifdef __SWITCH__
    if (portRateTrace)
        __atomic_fetch_add(&portRqTextureBytes, (unsigned long long)size, __ATOMIC_RELAXED);
#endif
    unsigned int dataSize = RQ_PopFromQueue<unsigned int>(qData);
    const void *imgData;
    if (dataSize)
        imgData = RQ_GetDataQueue(qData, size);
    else
        imgData = RQ_PopFromQueueAligned<const void *>(qData);
    const void *queueData = imgData;
    ES2Texture::BindTexture(tex->texID, 5, true);
    unsigned int physX = RQMax(tex->GetWidth() >> level, 1u);
    unsigned int physY = RQMax(tex->GetHeight() >> level, 1u);
    ES2TexFormatInfo info = formatTable[tex->GetFormat()];
    if (info.isCompressed)
    {
        // DXT data is converted in place to ATC on GPUs with ATC (DXT1A to a new block with explicit alpha, twice
        // the size); with neither, wrapped_glCompressedTexImage2D converts it to a format the GPU has
        if (RQHasCap(RQC_ATC))
        {
            switch (tex->GetFormat())
            {
            case TF_DXT1:
                ATCConvertFromDXT1(physX, physY, (void *)imgData);
                info.type = GL_ATC_RGB_AMD;
                break;
            case TF_DXT1A:
                imgData = ATCConvertFromDXT1A(physX, physY, (void *)imgData);
                size *= 2;
                info.type = GL_ATC_RGBA_EXPLICIT_ALPHA_AMD;
                break;
            case TF_DXT3:
                ATCConvertFromDXT3(physX, physY, (void *)imgData);
                info.type = GL_ATC_RGBA_EXPLICIT_ALPHA_AMD;
                break;
            case TF_DXT5:
                ATCConvertFromDXT5(physX, physY, (void *)imgData);
                info.type = GL_ATC_RGBA_INTERPOLATED_ALPHA_AMD;
                break;
            default:
                break;
            }
        }
        if (!RQHasCap(RQC_DXT) && !RQHasCap(RQC_ATC) && tex->GetFormat() >= TF_DXT1 && tex->GetFormat() <= TF_DXT5)
            wrapped_glCompressedTexImage2D(GL_TEXTURE_2D, level, info.type, physX, physY, size, imgData);
        else
        {
            // the size of PVRTC 4bpp RGBA's mips is recomputed (8x8 at least) rather than taken from the queue
            if (info.type == GL_COMPRESSED_RGBA_PVRTC_4BPPV1_IMG)
            {
                int newSize = (RQMax((int)physX, 8) * RQMax((int)physY, 8) * 4 + 7) / 8;
                size = newSize;
            }
            glCompressedTexImage2D(GL_TEXTURE_2D, level, info.type, physX, physY, 0, size, imgData);
        }
    }
    else
        glTexImage2D(GL_TEXTURE_2D, level, info.format, physX, physY, 0, info.format, info.type, imgData);
    if (queueData != imgData)
        free((void *)imgData);
}

#ifdef __SWITCH__
// one texture for the stock, if it's short of some (kStockSides). RQ_Command_rqTextureMip uploads into its memory later,
// so it's made as that makes one, with black pixels
static void RecyclerMakeStock()
{
    static unsigned int newBefore;
    static const unsigned char black[64 * 64 / 2] = {0};
    const unsigned int made = __atomic_load_n(&portRqTexturesNew, __ATOMIC_RELAXED);
    const bool busy = made != newBefore;
    newBefore = made;
    if (busy || !recyclerStocks || recyclerCount >= RECYCLER_STOCK_MAX || recyclerBytes >= recyclerSoftBytes / 4 * 3 ||
        !RQHasCap(RQC_DXT) || RQHasCap(RQC_ATC))
        return;
    int shape = 0;
    for (int i = 1; i < STOCK_SHAPES; i++)
    {
        if (recyclerStock[i] < recyclerStock[shape])
            shape = i;
    }
    if (recyclerStock[shape] >= RECYCLER_STOCK)
        return;

    const unsigned int side = kStockSides[shape];
    GLuint id = 0;
    glGenTextures(1, &id);
    if (!id)
        return;
    BindNewTexture(id);
    glCompressedTexImage2D(GL_TEXTURE_2D, 0, formatTable[TF_DXT1].type, side, side, 0,
                           RQTexture::GetTextureSize(side, side, TF_DXT1), black);
    ES2Texture::BindTexture(0, 5, true);
    if (++texturesAlive > texturesAlivePeak)
        texturesAlivePeak = texturesAlive;
    recyclerStocked++;
    RecyclerPut(id, RecyclerKey(side, side, TF_DXT1, false), RecyclerSize(side, side, TF_DXT1, false));
}
#endif

class ES2RenderTarget : public RQRenderTarget
{
public:
    GLuint colorBuffer;
    GLuint depthBuffer;
    GLuint frameBuffer;
    static GLuint backBuffer;

    ES2RenderTarget(unsigned int width, unsigned int height, RQTargetColorType colorType, RQTargetDepthType depthType)
        : RQRenderTarget(colorType, depthType),
          colorBuffer(0),
          depthBuffer(0),
          frameBuffer(0)
    {
        targetTexture = new ES2Texture(this, width, height);
    }
    ES2RenderTarget(unsigned int width, unsigned int height, RQTargetColorType colorType, ES2RenderTarget *shared)
        : RQRenderTarget(colorType, shared->GetDepthType()),
          colorBuffer(0),
          depthBuffer(0),
          frameBuffer(0)
    {
        sharedDepth = shared;
        targetTexture = new ES2Texture(this, width, height);
    }
    static void ResolveBackBuffer()
    {
        if (backBuffer == (GLuint)-1)
        {
            GLuint currentBuffer;
            glGetIntegerv(GL_FRAMEBUFFER_BINDING, (GLint *)&currentBuffer);
            backBuffer = currentBuffer;
        }
    }
};

GLuint ES2RenderTarget::backBuffer = (GLuint)-1;
static float curClearDepth = -1.0f;
static int curClearStencil = -1;
static ES2RenderTarget *currentTarget;

RQRenderTarget *RQRenderTarget::Create(unsigned int width, unsigned int height, RQTargetColorType colorType,
                                       RQTargetDepthType depthType)
{
    ES2RenderTarget *ret = new ES2RenderTarget(width, height, colorType, depthType);
    renderQueue->QueueCommand(rqTargetCreate);
    {
        const ES2RenderTarget *send = ret;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
    return ret;
}

RQRenderTarget *RQRenderTarget::Create(unsigned int width, unsigned int height, RQTargetColorType colorType,
                                       RQRenderTarget *sharedDepth)
{
    ES2RenderTarget *ret = new ES2RenderTarget(width, height, colorType, (ES2RenderTarget *)sharedDepth);
    renderQueue->QueueCommand(rqTargetCreate);
    {
        const ES2RenderTarget *send = ret;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
    return ret;
}

void RQRenderTarget::Select(RQRenderTarget *toSelect, bool force)
{
    if (selected != toSelect || force)
    {
        selected = toSelect;
        renderQueue->QueueCommand(rqTargetSelect);
        {
            const ES2RenderTarget *send = (ES2RenderTarget *)toSelect;
            renderQueue->QueueData(&send, sizeof(send));
        }
        renderQueue->ApplyQueued();
        // culling is turned off while a square target is selected, back on otherwise
        if (toSelect && toSelect->GetWidth() == toSelect->GetHeight())
        {
            renderQueue->QueueCommand(rqDisableCull);
            {
                const unsigned int send = 1;
                renderQueue->QueueData(&send, sizeof(send));
            }
            renderQueue->ApplyQueued();
        }
        else
        {
            renderQueue->QueueCommand(rqDisableCull);
            {
                const unsigned int send = 0;
                renderQueue->QueueData(&send, sizeof(send));
            }
            renderQueue->ApplyQueued();
        }
    }
}

void RQRenderTarget::Delete(RQRenderTarget *toDelete)
{
    if (selected == toDelete)
    {
        renderQueue->QueueCommand(rqTargetSelect);
        {
            const ES2RenderTarget *send = NULL;
            renderQueue->QueueData(&send, sizeof(send));
        }
        renderQueue->ApplyQueued();
        selected = NULL;
    }
    renderQueue->QueueCommand(rqTargetDelete);
    {
        const ES2RenderTarget *send = (ES2RenderTarget *)toDelete;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
}

void RQ_Command_rqTargetCreate(char *&qData)
{
    ES2RenderTarget *target = RQ_PopFromQueue<ES2RenderTarget *>(qData);
    ES2Texture *texture = (ES2Texture *)target->GetTexture();
    const unsigned int width = texture->GetWidth();
    const unsigned int height = texture->GetHeight();
    ES2RenderTarget::ResolveBackBuffer();
    GLuint currentBuffer;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, (GLint *)&currentBuffer);
    if (!target->GetSharedDepth())
    {
        if (target->GetDepthType() != TDT_None)
        {
            glGenRenderbuffers(1, &target->depthBuffer);
            glBindRenderbuffer(GL_RENDERBUFFER, target->depthBuffer);
            switch (target->GetDepthType())
            {
            case TDT_LowAcc:
                glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, width, height);
                break;
            case TDT_HighAcc:
                if (RQHasCap(RQC_NonLinearZ))
                    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16_NONLINEAR_NV, width, height);
                else if (RQHasCap(RQC_Depth24))
                    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24_OES, width, height);
                else
                    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, width, height);
                break;
            default:
                break;
            }
        }
    }
    glGenRenderbuffers(1, &target->colorBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, target->colorBuffer);
    if (target->GetColorType() == TCT_RGB_565 || !RQHasCap(RQC_RenderRGBA8))
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGB565, width, height);
    else
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8_OES, width, height);
    glGenFramebuffers(1, &target->frameBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, target->frameBuffer);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, target->colorBuffer);
    if (target->GetSharedDepth())
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER,
                                  ((ES2RenderTarget *)target->GetSharedDepth())->depthBuffer);
    else if (target->GetDepthType() != TDT_None)
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, target->depthBuffer);
    glGenTextures(1, &texture->texID);
    ES2Texture::BindTexture(texture->texID, 5, true);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (target->GetColorType() == TCT_RGB_565)
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    else
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture->texID, 0);
    GLenum result = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, currentBuffer);
}

// CarlNX: a viewport of the back buffer, where the upscaler may have the scene drawn smaller (glue/rwmbr_gl.cpp)
static void BackBufferViewport(int x, int y, int width, int height)
{
#ifdef __SWITCH__
    PortRendererSceneRect(&x, &y, &width, &height);
#endif
    glViewport(x, y, width, height);
}

void RQ_Command_rqTargetSelect(char *&qData)
{
    ES2RenderTarget *target = RQ_PopFromQueue<ES2RenderTarget *>(qData);
    currentTarget = target;
    if (!target)
    {
        ES2RenderTarget::ResolveBackBuffer();
        glBindFramebuffer(GL_FRAMEBUFFER, ES2RenderTarget::backBuffer);
        BackBufferViewport(0, 0, OS_ScreenGetWidth(), OS_ScreenGetHeight());
    }
    else
    {
        glBindFramebuffer(GL_FRAMEBUFFER, target->frameBuffer);
        glViewport(0, 0, target->GetWidth(), target->GetHeight());
    }
}

void RQ_Command_rqTargetDelete(char *&qData)
{
    ES2RenderTarget *target = RQ_PopFromQueue<ES2RenderTarget *>(qData);
    if (target->GetTexture())
        delete target->GetTexture();
    glDeleteFramebuffers(1, &target->frameBuffer);
    glDeleteRenderbuffers(1, &target->colorBuffer);
    glDeleteRenderbuffers(1, &target->depthBuffer);
    delete target;
}

// PC: CPostEffects::Render copies the camera into its front buffer each frame (RwRasterRenderFast). Android's driver
// copies on the CPU (basprigl.cpp's OpenGLLockAndCopyRasters): the camera read back a row at a time, each row a
// flush of the queue, then the texture uploaded again, which stalled the game on every frame (#4645). D3D9's copy is
// the device's, on the GPU: this blits the back buffer into the texture through a framebuffer of the port's
void RQTexture::CopyFromBackBuffer(RQTexture *toTexture, const int rect[8])
{
    renderQueue->QueueCommand(rqTextureFromBackBuffer);
    {
        const ES2Texture *send = (ES2Texture *)toTexture;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->QueueData(rect, 8 * sizeof(int));
    renderQueue->ApplyQueued();
}

void RQ_Command_rqTextureFromBackBuffer(char *&qData)
{
    static GLuint copyFramebuffer;
    ES2Texture *texture = RQ_PopFromQueue<ES2Texture *>(qData);
    int rect[8];
    for (int i = 0; i < 8; i++)
        rect[i] = RQ_PopFromQueue<int>(qData);
    if (!copyFramebuffer)
        glGenFramebuffers(1, &copyFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, copyFramebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture->texID, 0);
    PortRendererBlitFromBackBuffer(rect[0], rect[1], rect[2], rect[3], rect[4], rect[5], rect[6], rect[7]);
    // the texture isn't kept attached: it may be deleted, or bound to be read
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 0, 0);
    ES2RenderTarget::ResolveBackBuffer();
    glBindFramebuffer(GL_FRAMEBUFFER, currentTarget ? currentTarget->frameBuffer : ES2RenderTarget::backBuffer);
}

#ifdef __SWITCH__
// CarlNX: the Debug Menu's upscaler (glue/rwmbr_gl.cpp), whose calls leave the back buffer bound
static void SelectTargetAgain()
{
    if (currentTarget)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, currentTarget->frameBuffer);
        glViewport(0, 0, currentTarget->GetWidth(), currentTarget->GetHeight());
    }
}

void RQ_Command_rqSceneBegin(char *&qData)
{
    PortRendererSceneBegin(RQ_PopFromQueue<int>(qData));
    SelectTargetAgain();
}

void RQ_Command_rqSceneEnd(char *&qData)
{
    PortRendererSceneEnd(RQ_PopFromQueue<int>(qData));
    SelectTargetAgain();
}
#endif

void RQ_Command_rqTargetViewport(char *&qData)
{
    int x = RQ_PopFromQueue<int>(qData);
    int y = RQ_PopFromQueue<int>(qData);
    unsigned int width = RQ_PopFromQueue<unsigned int>(qData);
    unsigned int height = RQ_PopFromQueue<unsigned int>(qData);
    if (currentTarget)
        glViewport(x, y, width, height);
    else
        BackBufferViewport(x, y, width, height);
}

void RQ_Command_rqTargetScissor(char *&qData)
{
    int x = RQ_PopFromQueue<int>(qData);
    int y = RQ_PopFromQueue<int>(qData);
    unsigned int width = RQ_PopFromQueue<unsigned int>(qData);
    unsigned int height = RQ_PopFromQueue<unsigned int>(qData);
    // An empty rectangle turns the scissor test off; y counts from the top, GL's from the bottom
    if (x + y + width + height == 0)
        glDisable(GL_SCISSOR_TEST);
    else
    {
        int targetHeight = 0;
        if (currentTarget)
            targetHeight = currentTarget->GetHeight();
        else
            targetHeight = OS_ScreenGetHeight();
        glScissor(x, targetHeight - (y + height), width, height);
        glEnable(GL_SCISSOR_TEST);
    }
}

static RQVector curClearColor(-1.0f, -1.0f, -1.0f, -1.0f);

void RQ_Command_rqTargetClear(char *&qData)
{
    unsigned int flags = RQ_PopFromQueue<unsigned int>(qData);
    const RQVector *clearColor = RQ_GetFromQueue<RQVector>(qData);
    float clearDepth = RQ_PopFromQueue<float>(qData);
    int stencil = RQ_PopFromQueue<int>(qData);
    if (*clearColor != curClearColor)
    {
        curClearColor = *clearColor;
        glClearColor(clearColor->x, clearColor->y, clearColor->z, clearColor->w);
    }
    if (clearDepth != curClearDepth)
    {
        curClearDepth = clearDepth;
        glClearDepthf(clearDepth);
    }
    if (stencil != curClearStencil)
    {
        curClearStencil = stencil;
        glClearStencil(stencil);
    }
    unsigned int glFlags = 0;
    glFlags |= (flags & CC_Color) ? GL_COLOR_BUFFER_BIT : 0;
    glFlags |= (flags & CC_Depth) ? GL_DEPTH_BUFFER_BIT : 0;
    glFlags |= (flags & CC_Stencil) ? GL_STENCIL_BUFFER_BIT : 0;
    glClear(glFlags);
}
