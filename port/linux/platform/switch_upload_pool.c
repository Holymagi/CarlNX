// CarlNX v0.8.0: a pool of the temporary buffers Mesa uploads textures through.
//
// Mesa 20.1's nouveau driver makes a new buffer object for every glTexImage2D and glCompressedTexImage2D, one a mip
// level (nvc0_miptree_transfer_map): on this console that is an nvmap handle created and allocated, its pages set
// uncached and mapped for the GPU, and all of it undone once the GPU has copied the level. A texture command took
// 1.2-1.5 ms at the stock 1020 MHz, much the same for a few hundred bytes as for many KB. Here the buffers are kept and
// used again.
//
// The linker's --wrap sends two calls here: nvc0_miptree_transfer_map's, to know that a buffer is an upload's, and
// nouveau_bo_new's, which makes it. All other buffers go straight through.
//
// When a buffer may be used again: the pool holds one reference to each of its own. Mesa's are the transfer's, given up
// only when the GPU has passed the fence after the copy (nouveau_fence_work), and the command buffer's until it's
// submitted. So a count of one is a buffer the GPU is done with. On top of that `map` is cleared as it's handed out:
// Mesa then maps it again, and nouveau_bo_map waits for the buffer's last fence, as for any buffer.
//
// One thread at a time is here: the one with the GL context current (the render queue's; the main thread at the start
// and at the end).
#ifdef __SWITCH__
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include <nouveau.h>

extern void PortSwitchLogInfo(const char *format, ...);
extern void PortSwitchLogError(const char *format, ...);

// rq/es2/RQES2Texture.cpp's, set at its start: the renderer's own symbols are renamed (tools/prefix-backend.py)
void (*portRqTextureRecyclerLog)(void);
unsigned (*portRqTexturesAlive)(void);  // RQES2Texture.cpp sets it too: its own names are changed by the build

unsigned PortSwitchTexturesAlive(void) { return portRqTexturesAlive ? portRqTexturesAlive() : 0; }

struct pipe_context;
struct pipe_resource;
struct pipe_box;
struct pipe_transfer;

int __real_nouveau_bo_new(struct nouveau_device *device, uint32_t flags, uint32_t align, uint64_t size,
                          union nouveau_bo_config *config, struct nouveau_bo **out);
void *__real_nvc0_miptree_transfer_map(struct pipe_context *context, struct pipe_resource *resource, unsigned level,
                                       unsigned usage, const struct pipe_box *box, struct pipe_transfer **transfer);

// The size cap: 768 x 4 KB, 256 x 8 KB, 96 x 16 KB, 96 x 32 KB, 48 x 64 KB, 24 x 128 KB, 16 x 256 KB, 4 x 512 KB and
// 2 x 1 MB, 23.5 MB if all were ever in use at once. Buffers are made as they're needed. v0.8.0 had 32 x 32 KB and
// 16 x 64 KB and nothing larger: a 256 x 256 DXT1 texture's top level is 32 KB and a DXT3 or DXT5 one's 64 KB, and on
// hardware both sizes were at their limit within minutes. With 16 x 128 KB and 8 x 256 KB the most, sessions still had
// 59-91 uploads at a limit and 30-424 too large. A level over 1 MB isn't pooled: there the copy counts, not the buffer
enum { NUM_CLASSES = 9, MAX_BUFFERS = 768 + 256 + 96 + 96 + 48 + 24 + 16 + 4 + 2, PROBES = 8 };
static const unsigned kClassLimit[NUM_CLASSES] = {768, 256, 96, 96, 48, 24, 16, 4, 2};

typedef struct PoolNode
{
    struct nouveau_bo *bo;
    struct PoolNode *next;
} PoolNode;

typedef struct
{
    PoolNode *head;  // the longest since its last use
    PoolNode *tail;
    unsigned count;
} PoolClass;

static PoolNode s_nodes[MAX_BUFFERS];
static unsigned s_nodesUsed;
static PoolClass s_classes[NUM_CLASSES];
static struct nouveau_device *s_device;
static bool s_inTransfer;
static bool s_closed;    // at the end, or when libdrm_nouveau isn't laid out as expected
static bool s_verified;

// the long-frame tracer's (osw_linux.cpp), totals since the start
extern bool portRateTrace;
static unsigned s_hits, s_misses, s_others;
static unsigned long long s_newNs;
static unsigned s_storages;  // of s_others, textures' own storage, and its part of s_newNs
static unsigned long long s_storageNs;
static unsigned s_full, s_large;  // of s_misses, with their size's buffers at the limit, and of no size here
static unsigned s_failed;         // of all, those that couldn't be made

static unsigned long long Nanoseconds(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000000000ull + now.tv_nsec;
}

// libdrm_nouveau's own part of a buffer starts after the public struct, with its reference count (nouveau_bo_priv);
// CheckLayout tests that before the pool trusts it
static int RefCount(struct nouveau_bo *bo)
{
    return __atomic_load_n((const int *)(bo + 1), __ATOMIC_ACQUIRE);
}

static bool CheckLayout(struct nouveau_bo *bo)
{
    struct nouveau_bo *extra = NULL;
    const int before = RefCount(bo);
    nouveau_bo_ref(bo, &extra);
    const int with = RefCount(bo);
    nouveau_bo_ref(NULL, &extra);
    return before == 1 && with == 2 && RefCount(bo) == 1;
}

// a buffer that couldn't be made: no memory, or no more of the system's handles or GPU addresses. Mesa may try again
// after a flush, so it needn't show
static int NoteFailure(int result, uint64_t size)
{
    if (result != 0 && s_failed++ < 8)
        PortSwitchLogError("[GLES] a buffer of %llu KB couldn't be made: %d (%u made so far)",
                           (unsigned long long)size / 1024ull, result, s_misses + s_others);
    return result;
}

static int NewBuffer(struct nouveau_device *device, uint32_t flags, uint32_t align, uint64_t size,
                     union nouveau_bo_config *config, struct nouveau_bo **out, bool storage)
{
    if (!portRateTrace)
        return NoteFailure(__real_nouveau_bo_new(device, flags, align, size, config, out), size);
    const unsigned long long start = Nanoseconds();
    const int result = NoteFailure(__real_nouveau_bo_new(device, flags, align, size, config, out), size);
    const unsigned long long took = Nanoseconds() - start;
    __atomic_fetch_add(&s_newNs, took, __ATOMIC_RELAXED);
    if (storage)
        __atomic_fetch_add(&s_storageNs, took, __ATOMIC_RELAXED);
    return result;
}

static void Append(PoolClass *pool, PoolNode *node)
{
    node->next = NULL;
    if (pool->tail)
        pool->tail->next = node;
    else
        pool->head = node;
    pool->tail = node;
}

// a buffer nobody else holds, from the few used longest ago: the GPU finishes with them in order
static struct nouveau_bo *TakeFree(PoolClass *pool)
{
    PoolNode *previous = NULL;
    PoolNode *node = pool->head;
    for (int i = 0; node && i < PROBES; i++, previous = node, node = node->next) {
        if (RefCount(node->bo) != 1)
            continue;
        if (previous)
            previous->next = node->next;
        else
            pool->head = node->next;
        if (pool->tail == node)
            pool->tail = previous;
        Append(pool, node);
        return node->bo;
    }
    return NULL;
}

int __wrap_nouveau_bo_new(struct nouveau_device *device, uint32_t flags, uint32_t align, uint64_t size,
                          union nouveau_bo_config *config, struct nouveau_bo **out)
{
    if (!s_inTransfer) {
        // only a texture's (or a render target's) storage has a memory type: it's tiled, where vertices, indices,
        // command buffers and the like are linear
        const bool storage = config && config->nvc0.memtype != 0;
        __atomic_fetch_add(&s_others, 1u, __ATOMIC_RELAXED);
        if (storage)
            __atomic_fetch_add(&s_storages, 1u, __ATOMIC_RELAXED);
        return NewBuffer(device, flags, align, size, config, out, storage);
    }

    s_inTransfer = false;  // one buffer a transfer
    unsigned index = 0;
    while (index < NUM_CLASSES && size > (4096ull << index))
        index++;
    const bool pooled = !s_closed && index < NUM_CLASSES && size != 0 && !config && align <= 4096 &&
                        flags == (NOUVEAU_BO_GART | NOUVEAU_BO_MAP) && (!s_device || s_device == device);
    if (!pooled) {
        __atomic_fetch_add(&s_misses, 1u, __ATOMIC_RELAXED);
        if (index == NUM_CLASSES)
            s_large++;
        return NewBuffer(device, flags, align, size, config, out, false);
    }

    PoolClass *pool = &s_classes[index];
    struct nouveau_bo *bo = TakeFree(pool);
    if (bo) {
        __atomic_fetch_add(&s_hits, 1u, __ATOMIC_RELAXED);
        bo->map = NULL;  // so that Mesa maps it, which waits for its last use
        *out = NULL;
        nouveau_bo_ref(bo, out);
        return 0;
    }

    __atomic_fetch_add(&s_misses, 1u, __ATOMIC_RELAXED);
    const int result = NewBuffer(device, flags, align, 4096ull << index, config, out, false);
    if (result != 0)
        return result;
    if (pool->count >= kClassLimit[index]) {
        s_full++;
        return 0;
    }
    if (!s_verified) {
        if (!CheckLayout(*out)) {
            s_closed = true;
            PortSwitchLogInfo("[GLES] upload buffer pool off: libdrm_nouveau's buffers aren't as expected");
            return 0;
        }
        s_verified = true;
        s_device = device;
    }
    PoolNode *node = &s_nodes[s_nodesUsed++];
    node->bo = NULL;
    nouveau_bo_ref(*out, &node->bo);
    Append(pool, node);
    pool->count++;
    return 0;
}

void *__wrap_nvc0_miptree_transfer_map(struct pipe_context *context, struct pipe_resource *resource, unsigned level,
                                       unsigned usage, const struct pipe_box *box, struct pipe_transfer **transfer)
{
    // a write's only (PIPE_TRANSFER_READ is 1): a read copies in here, which can need a new command buffer too
    s_inTransfer = (usage & 1) == 0;
    void *map = __real_nvc0_miptree_transfer_map(context, resource, level, usage, box, transfer);
    s_inTransfer = false;
    return map;
}

// The pool's and the texture recycler's totals into carlnx.log, for a clean shutdown. Frees nothing: before
// PortSwitchUploadPoolClose, or in its place when the process ends (osw_linux.cpp's QuitToHome). With the queue's
// thread stopped
void PortSwitchUploadPoolLogSummary(void)
{
    unsigned counts[NUM_CLASSES];
    unsigned long long bytes = 0;
    for (int i = 0; i < NUM_CLASSES; i++) {
        counts[i] = s_classes[i].count;
        bytes += (unsigned long long)counts[i] * (4096ull << i);
    }
    PortSwitchLogInfo("[GLES] upload buffer pool: %u hits, %u misses, %llu KB kept (4K:%u 8K:%u 16K:%u 32K:%u 64K:%u "
                      "128K:%u 256K:%u 512K:%u 1M:%u) | misses: %u at the limit, %u too large | other buffers: %u, %u of "
                      "them texture storage | failed: %u",
                      s_hits, s_misses, bytes / 1024ull, counts[0], counts[1], counts[2], counts[3], counts[4],
                      counts[5], counts[6], counts[7], counts[8], s_full, s_large, s_others, s_storages, s_failed);
    if (portRqTextureRecyclerLog)
        portRqTextureRecyclerLog();
}

// Before the GL context goes: the pool's references are given up while the GPU's address space is still there, so the
// pages are unmapped and cached again before the heap goes back to the homebrew menu
void PortSwitchUploadPoolClose(void)
{
    PortSwitchUploadPoolLogSummary();
    s_closed = true;
    for (int i = 0; i < NUM_CLASSES; i++) {
        s_classes[i].head = s_classes[i].tail = NULL;
        s_classes[i].count = 0;
    }
    for (unsigned i = 0; i < s_nodesUsed; i++)
        nouveau_bo_ref(NULL, &s_nodes[i].bo);
    s_nodesUsed = 0;
}

void PortSwitchUploadPoolStats(unsigned *hits, unsigned *misses, unsigned *others, unsigned long long *newNs,
                               unsigned *storages, unsigned long long *storageNs)
{
    *storages = __atomic_load_n(&s_storages, __ATOMIC_RELAXED);
    *storageNs = __atomic_load_n(&s_storageNs, __ATOMIC_RELAXED);
    *hits = __atomic_load_n(&s_hits, __ATOMIC_RELAXED);
    *misses = __atomic_load_n(&s_misses, __ATOMIC_RELAXED);
    *others = __atomic_load_n(&s_others, __ATOMIC_RELAXED);
    *newNs = __atomic_load_n(&s_newNs, __ATOMIC_RELAXED);
}
#endif
