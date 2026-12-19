// snd-streaming.cpp
//
// TU 1169, 28 functions, 0x00a42990 .. 0x00a43f83.  Reconstructed by a recon-io
// helper.  Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/snd-streaming.cpp
//
// What it is: the bridge between the Scream audio library's streaming file
// interface and the engine file system (g_1743038, file-system-fios2.cpp).
//  * A pool of 48 stream contexts (0x28 bytes, g_173f690) keyed by an int,
//    guarded by a mutex ("Sound Stream Context Mutex"); acquire / find /
//    release, and a sweep that frees contexts whose Scream stream is gone.
//    g_173f640 holds the release function while the pool is initialised.
//  * Eleven file callbacks registered with Scream through sub_0db0420
//    (0xa43130; NULL unregisters, 0xa43220): sync open/seek/read/close and an
//    async layer over 48 "bitstream" records (0x108 bytes, g_173fe20) holding a
//    FIOS file handle, a pending open op and 64 pending read ops.  The async
//    handle given to Scream is the address of the bitstream record that opened
//    the file; other bitstream ids share its file handle.
//  * Before opening, sync and async open ask the prefetcher (g_1525260): when
//    the game-interface object at g_1520720 says so (slot +0x38) and the file is
//    not on the HDD, the file must already be prefetched at priority >= kCritical
//    (sub_0a4ca30 >= 4), else the open fails.  Sync opens queue a prefetch at
//    kNow afterwards.
//
// Every error path formats a message with snprintf into a 0x100-byte stack
// buffer and terminates it; the text is never printed (the print call is
// compiled out).  Kept as compiled.
//
// Error codes returned to Scream (meaning UNRESOLVED, values as compiled):
// 0x81000602 (open / argument errors), 0x81000603 (seek), 0x81000604 (read),
// 0x81000605 (close).
//
// Names: fiosSndStreamFileAsyncReadFunction (__FUNCTION__ in its assert; lead);
// the other callback names appear in their own error messages (see each
// function).  Scream-side argument meanings are INFERRED from use.
//
// UNRESOLVED (Section B interface): the image passes FIOS priority values 2/1
// to sub_0a489b0 / sub_0a48c00 / OpenAsync / PreadAsync, which Section B
// declares as bool; and OpenAsync's call site passes (path, pFh, pOp, flags=0,
// prio) in registers, while Section B declares (path, pFh, flags, pOp, prio).
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"    // sub_0c7cfe0, sub_0c7e290
#include "unk/ndlib-io.h"
#include "../../corelib/corelib-pilot-externs.h"          // sub_0c81070 (delete[])
#include "../../corelib/system/platform/mutex-ps4.h"     // Lock, Unlock, CreateMutex, DestroyMutex

// @func 0x00a42990 sym=_ZL11sub_0a42990PcmPKcz
// @func 0x00a42a50 sym=_ZL11sub_0a42a50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a42990, sub_0a42a50)

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/snd-streaming.cpp";

enum {
    kNumContexts   = 48,
    kNumBitstreams = 48,
    kNumReadOps    = 64,
};

// .bss of this TU (0x173f640 .. 0x1742fa0).
Unk_SndContextReleaseFn g_173f640;            // release function while initialised
static int64_t                 g_173f650;            // UNRESOLVED role; zeroed atomically at start-up
static uint64_t                g_173f660;            // UNRESOLVED role; zeroed at start-up
static Unk_Mutex               g_173f670;            // "Sound Stream Context Mutex"
Unk_SndStreamContext    g_173f690[kNumContexts];
static bool                    g_173fe10;            // context pool initialised
static bool                    g_173fe11;            // file callbacks registered
Unk_SndBitstream        g_173fe20[kNumBitstreams];

// Priority mapping used by every callback: Scream priority 3 or 5 -> 2, else 1.
// INFERRED: an inline helper (the comparison is repeated at each site).
static inline int SndFiosPriority(int64_t priority)
{
    switch (priority) {
    case 3:
    case 5:
        return 2;
    default:
        return 1;
    }
}

// True when `h` is not one of the 48 bitstream records (range, -1, NULL).
static inline bool SndIsBadHandle(const Unk_SndBitstream *h)
{
    return (uintptr_t)h > (uintptr_t)&g_173fe20[kNumBitstreams - 1] ||
           (uintptr_t)h < (uintptr_t)&g_173fe20[0] ||
           h == (const Unk_SndBitstream *)-1 || h == NULL;
}

// @func 0x00a42b70
// Initialises a context for `key` (inlined everywhere; no callers).
void sub_0a42b70(Unk_SndStreamContext *ctx, int key)
{
    ctx->field_00 = key;
    ctx->field_04 = 2;
    ctx->field_20 = 0;
    ctx->field_10 = 0;
    ctx->field_18 = NULL;
    ctx->field_08 = NULL;
}

// @func 0x00a42ba0
// Frees the context's two arrays (memory context 0x27) and clears its data
// fields; the key and +0x04 are kept.
void sub_0a42ba0(Unk_SndStreamContext *ctx)
{
    if (void *p = ctx->field_08) {
        sub_0c7cfe0("", 0, "");   // UNRESOLVED: allocator bookkeeping of memory.cpp
        Unk_AllocContext alloc;
        alloc.field_00 = 0x27;
        sub_0c7e290(&alloc);
        sub_0c81070(p);
    }
    if (void *p = ctx->field_18) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext alloc;
        alloc.field_00 = 0x27;
        sub_0c7e290(&alloc);
        sub_0c81070(p);
    }
    ctx->field_20 = 0;
    ctx->field_10 = 0;
    ctx->field_18 = NULL;
    ctx->field_08 = NULL;
}

static void sub_0a42cb0(int key);

// @func 0x00a42c40
// Initialises the context pool (once: mutex and release hook).
void sub_0a42c40(void)
{
    memset(g_173f690, 0, sizeof(g_173f690));
    if (!g_173fe10) {
        Unk_MutexDesc desc;
        desc.field_00 = 1;
        sub_0c81730(&desc, "Sound Stream Context Mutex");
        CreateMutex(&desc, &g_173f670);
        g_173fe10 = true;
        g_173f640 = sub_0a42cb0;
    }
}

// @func 0x00a42cb0
// Release hook stored in g_173f640.
void sub_0a42cb0(int key)
{
    sub_0a43050(key);
}

// @func 0x00a42cc0
// Shuts the context pool down: frees every context and destroys the mutex.
void sub_0a42cc0(void)
{
    if (!g_173fe10)
        return;
    Lock(&g_173f670, 0xffffffff);
    for (int i = 0; i < kNumContexts; ++i)
        sub_0a42ba0(&g_173f690[i]);
    memset(g_173f690, 0, sizeof(g_173f690));
    g_173f640 = NULL;
    sub_0a42da0();
    g_173fe10 = false;
    DestroyMutex(&g_173f670);
}

// @func 0x00a42d70
// Locks the pool mutex (no-op before initialisation).
void sub_0a42d70(void)
{
    if (g_173fe10)
        Lock(&g_173f670, 0xffffffff);
}

// @func 0x00a42da0
// Unlocks the pool mutex (no-op before initialisation).
void sub_0a42da0(void)
{
    if (g_173fe10)
        Unlock(&g_173f670);
}

// @func 0x00a42dc0
// Empty.  No callers recorded.
void sub_0a42dc0(void)
{
}

// @func 0x00a42dd0
// Frees every used context whose Scream stream no longer exists
// (sub_0d66390(key) == NULL), under the library lock and the pool mutex;
// returns how many were freed.
int sub_0a42dd0(void)
{
    sub_0d37d40();
    int numFreed = 0;
    sub_0a42d70();
    for (int i = 0; i < kNumContexts; ++i) {
        Unk_SndStreamContext *ctx = &g_173f690[i];
        if (ctx->field_00 != 0 && sub_0d66390(ctx->field_00) == NULL) {
            sub_0a42ba0(ctx);
            memset(ctx, 0, sizeof(*ctx));
            ++numFreed;
        }
    }
    sub_0a42da0();
    sub_0d37d50();
    return numFreed;
}

// @func 0x00a42e90
// Finds the context of `key`; NULL when absent or before initialisation.
Unk_SndStreamContext *sub_0a42e90(int key)
{
    if (!g_173fe10)
        return NULL;
    sub_0a42d70();
    Unk_SndStreamContext *found = NULL;
    for (int32_t i = 0; i < kNumContexts; ++i) {
        // Q14: Use the unsigned array index for both the context key and the returned address.
        const uint32_t index = static_cast<uint32_t>(i);
        if (g_173f690[index].field_00 == key) {
            found = &g_173f690[index];
            break;
        }
    }
    sub_0a42da0();
    return found;
}

// @func 0x00a42f10
// Acquires the context of `key`: an existing one is reset, otherwise the first
// free one is initialised.  NULL when the pool is full or not initialised.
Unk_SndStreamContext *sub_0a42f10(int key)
{
    if (!g_173fe10)
        return NULL;
    sub_0a42d70();
    Unk_SndStreamContext *ctx = sub_0a42e90(key);
    if (ctx != NULL) {
        sub_0a42ba0(ctx);
    } else {
        for (int i = 0; i < kNumContexts; ++i) {
            if (g_173f690[i].field_00 == 0) {
                ctx = &g_173f690[i];
                sub_0a42b70(ctx, key);
                break;
            }
        }
    }
    sub_0a42da0();
    return ctx;
}

// @func 0x00a43050
// Releases the context of `key` (frees and zeroes it).
void sub_0a43050(int key)
{
    if (!g_173fe10)
        return;
    sub_0a42d70();
    Unk_SndStreamContext *ctx = sub_0a42e90(key);
    if (ctx != NULL) {
        sub_0a42ba0(ctx);
        memset(ctx, 0, sizeof(*ctx));
    }
    sub_0a42da0();
}

static int     sub_0a43240(const char *path, int64_t *outHandle, uint64_t a2, uint64_t a3, int64_t priority);
static int64_t sub_0a43370(int64_t handle, int64_t offset, int whence);
static int     sub_0a433d0(int64_t handle, void *buf, uint32_t size, uint32_t *outRead, uint64_t a4,
                    uint64_t a5, int64_t priority);
static int     sub_0a43470(int64_t handle);
static int     sub_0a434b0(const char *path, Unk_SndBitstream **outHandle, uint64_t a2, uint64_t a3,
                    int64_t priority, int bitstreamId);
static int     sub_0a43610(Unk_SndBitstream *h, uint64_t a1, int bitstreamId);
static int     sub_0a43750(Unk_SndBitstream *h, uint64_t a1, int bitstreamId);
static int     fiosSndStreamFileAsyncReadFunction(Unk_SndBitstream *h, void *buf, uint32_t size,
                                           int64_t offset, uint64_t a4, uint64_t a5,
                                           int64_t priority, int bitstreamId, int bufferId);
static int     sub_0a43a40(Unk_SndBitstream *h, uint64_t a1, int bitstreamId, int bufferId);
static int     sub_0a43bd0(Unk_SndBitstream *h, uint64_t a1, int bitstreamId);
static int     sub_0a43d10(Unk_SndBitstream *h, uint64_t a1, int bitstreamId);

// @func 0x00a43130
// Registers the file callbacks with Scream (once).  Slot roles INFERRED from
// the callbacks' own messages.
void sub_0a43130(void)
{
    if (g_173fe11)
        return;
    g_173fe11 = true;
    Unk_SndStreamFileFuncs funcs;
    memset(&funcs, 0, sizeof(funcs));
    funcs.slot[0]  = (void *)sub_0a43240;                          // open
    funcs.slot[1]  = NULL;
    funcs.slot[2]  = (void *)sub_0a43370;                          // seek
    funcs.slot[3]  = (void *)sub_0a433d0;                          // read
    funcs.slot[4]  = (void *)sub_0a43470;                          // close
    funcs.slot[5]  = (void *)sub_0a434b0;                          // async open
    funcs.slot[6]  = (void *)sub_0a43610;                          // async is-open-complete
    funcs.slot[7]  = (void *)sub_0a43750;                          // async open bitstream
    funcs.slot[8]  = (void *)fiosSndStreamFileAsyncReadFunction;   // async read
    funcs.slot[9]  = (void *)sub_0a43a40;                          // async is-read-complete
    funcs.slot[10] = (void *)sub_0a43bd0;                          // async close bitstream
    funcs.slot[11] = (void *)sub_0a43d10;                          // async close
    sub_0db0420(&funcs);
}

// @func 0x00a43220
// Unregisters the file callbacks.
void sub_0a43220(void)
{
    if (g_173fe11) {
        g_173fe11 = false;
        sub_0db0420(NULL);
    }
}

// Prefetch gate shared by both open paths.  Returns false when the open must
// fail; *pOnHdd tells whether the file was found on the HDD.
// INFERRED: written out at both sites in the image.
static inline bool SndPrefetchAllowsOpen(const char *path, bool *pOnHdd)
{
    *pOnHdd = false;
    if (g_1520720->vtbl->slot_38(g_1520720)) {
        *pOnHdd = g_1524a70.field_28->sub_0a498d0(path, INT64_MAX);
        if (!*pOnHdd && sub_0a4ca30(&g_1525260, path) < Unk_PrefetchPriority::kCritical)
            return false;
    }
    return true;
}

// @func 0x00a43240
// Open callback (own message 'fiosSndStreamFileOpenFunction: Failed to open
// file "%s"; error code %d.').  Opens synchronously; stores the file handle in
// *outHandle; queues a kNow prefetch unless the file is on the HDD.
int sub_0a43240(const char *path, int64_t *outHandle, uint64_t a2, uint64_t a3, int64_t priority)
{
    (void)a2; (void)a3;
    bool onHdd;
    if (!SndPrefetchAllowsOpen(path, &onHdd))
        return 0x81000602;
    int fh;
    int err = g_1743038.sub_0a489b0(path, &fh, 0, SndFiosPriority(priority));
    if (err != 0) {
        char msg[0x100];
        snprintf(msg, sizeof(msg),
                 "fiosSndStreamFileOpenFunction: Failed to open file \"%s\"; error code %d.\n", path, err);
        msg[sizeof(msg) - 1] = 0;
        return 0x81000602;
    }
    *outHandle = fh;
    if (!onHdd)
        PrefetchFile(&g_1525260, path, Unk_PrefetchPriority::kNow, 0, true);
    return 0;
}

// @func 0x00a43370
// Seek callback: returns the new position, or 0x81000603.  Scream whence 0 and
// 2 pass through, anything else becomes 1.
int64_t sub_0a43370(int64_t handle, int64_t offset, int whence)
{
    if (handle == -1 || (int)handle == 0)
        return 0x81000603;
    int64_t pos = offset;
    int fiosWhence = whence == 0 ? 0 : (whence == 2 ? 2 : 1);
    if (g_1743038.sub_0a49690((int)handle, offset, fiosWhence, &pos) > 0)
        return 0x81000603;
    return pos;
}

// @func 0x00a433d0
// Read callback (sync).  *outRead gets `size` on success (0 first).
int sub_0a433d0(int64_t handle, void *buf, uint32_t size, uint32_t *outRead, uint64_t a4,
                uint64_t a5, int64_t priority)
{
    (void)a4; (void)a5;
    if (handle == -1 || (int)handle == 0)
        return 0x81000604;
    if (size == 0) {
        if (outRead != NULL)
            *outRead = 0;
        return 0;
    }
    int prio = SndFiosPriority(priority);
    if (outRead != NULL)
        *outRead = 0;
    if (g_1743038.sub_0a48c00((int)handle, buf, size, NULL, 0, prio) > 0)
        return 0x81000604;
    if (outRead != NULL)
        *outRead = size;
    return 0;
}

// @func 0x00a43470
// Close callback (sync).
int sub_0a43470(int64_t handle)
{
    if (handle == -1 || (int)handle == 0)
        return 0x81000604;
    return g_1743038.sub_0a48ab0((int)handle) > 0 ? 0x81000605 : 0;
}

// @func 0x00a434b0
// Async open callback (own messages name fiosSndStreamFileAsyncOpenFunction).
// Starts an async open into bitstream record `bitstreamId`; *outHandle gets the
// record.
int sub_0a434b0(const char *path, Unk_SndBitstream **outHandle, uint64_t a2, uint64_t a3,
                int64_t priority, int bitstreamId)
{
    (void)a2; (void)a3;
    char msg[0x100];
    const char *fmt;
    if (outHandle == NULL || (*outHandle = NULL, path == NULL)) {
        fmt = "error: fiosSndStreamFileAsyncOpenFunction() invalid (null) arguments (bitstreamId %d).\n";
    } else if ((uint32_t)bitstreamId >= kNumBitstreams) {
        fmt = "error: fiosSndStreamFileAsyncOpenFunction() invalid bitstreamId (bitstreamId %d).\n";
    } else if (g_173fe20[bitstreamId].field_000 != 0) {
        fmt = "error: fiosSndStreamFileAsyncOpenFunction() bitstreamId already in use (bitstreamId %d).\n";
    } else {
        bool onHdd;
        if (!SndPrefetchAllowsOpen(path, &onHdd))
            return 0x81000602;
        Unk_SndBitstream *bs = &g_173fe20[bitstreamId];
        if (g_1743038.OpenAsync(path, &bs->field_000, &bs->field_004, 0, SndFiosPriority(priority)) != 0) {
            snprintf(msg, sizeof(msg),
                     "fiosSndStreamFileAsyncOpenFunction: Failed to open file \"%s\"; async op is NULL.\n", path);
            msg[sizeof(msg) - 1] = 0;
            return 0x81000602;
        }
        *outHandle = bs;
        return 0;
    }
    snprintf(msg, sizeof(msg), fmt, bitstreamId);
    msg[sizeof(msg) - 1] = 0;
    return 0x81000602;
}

// @func 0x00a43610
// Async is-open-complete callback (own messages name
// fiosSndStreamFileAsyncIsOpenCompleteFunction): 1 done, 0 pending, 0x81000602
// on error.
int sub_0a43610(Unk_SndBitstream *h, uint64_t a1, int bitstreamId)
{
    (void)a1;
    char msg[0x100];
    if (SndIsBadHandle(h)) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncIsOpenCompleteFunction() called with invalid async file handle 0x%08x.\n",
                 h);
        msg[sizeof(msg) - 1] = 0;
        return 0x81000602;
    }
    if (h != &g_173fe20[bitstreamId]) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncIsOpenCompleteFunction() bitstreamId mismatch (handle 0x%08x, bitstreamId %d).\n",
                 h, bitstreamId);
        msg[sizeof(msg) - 1] = 0;
        return 0x81000602;
    }
    if (h->field_004 == 0)
        return h->field_000 == 0 ? 0x81000602 : 1;
    int err;
    if (!g_1743038.sub_0a495b0(h->field_004, &err, NULL))
        return 0;
    g_1743038.ReleaseOp(h->field_004);
    h->field_004 = 0;
    if (err > 0) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncIsOpenCompleteFunction() async open error (handle 0x%08x, stream id %d, err %d).\n",
                 h, bitstreamId, err);
        msg[sizeof(msg) - 1] = 0;
        return 0x81000602;
    }
    return 1;
}

// @func 0x00a43750
// Async open-bitstream callback (own messages name
// fiosSndStreamFileAsyncOpenBitstreamFunction): lets bitstream `bitstreamId`
// share the file handle of `h` once h's open has completed.
int sub_0a43750(Unk_SndBitstream *h, uint64_t a1, int bitstreamId)
{
    (void)a1;
    char msg[0x100];
    if (SndIsBadHandle(h)) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncOpenBitstreamFunction() called with invalid async file handle 0x%08x.\n",
                 h);
    } else if ((uint32_t)bitstreamId >= kNumBitstreams) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncOpenBitstreamFunction() bitstreamId mismatch (handle 0x%08x, bitstreamId %d).\n",
                 h, bitstreamId);
    } else if (h->field_000 == 0 || h->field_004 != 0) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncOpenBitstreamFunction() fios file not open (handle 0x%08x, bitstreamId %d).\n",
                 h, bitstreamId);
    } else {
        Unk_SndBitstream *bs = &g_173fe20[bitstreamId];
        if (h != bs)
            bs->field_000 = h->field_000;
        return 0;
    }
    msg[sizeof(msg) - 1] = 0;
    return 0x81000602;
}

// @func 0x00a43810
// fiosSndStreamFileAsyncReadFunction (__FUNCTION__ in its assert).  Starts an
// async read of `size` bytes at `offset` into buffer slot `bufferId` of
// bitstream `bitstreamId`.  A slot still in use is waited for and released
// first ("buffer in use; blocking").
int fiosSndStreamFileAsyncReadFunction(Unk_SndBitstream *h, void *buf, uint32_t size,
                                       int64_t offset, uint64_t a4, uint64_t a5,
                                       int64_t priority, int bitstreamId, int bufferId)
{
    (void)a4; (void)a5;
    char msg[0x100];
    if (SndIsBadHandle(h)) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncReadFunction() called with invalid async file handle 0x%08x.\n", h);
        msg[sizeof(msg) - 1] = 0;
        return 0x81000604;
    }
    int64_t fh;   // INFERRED 64-bit: passed sign-extended to the warning text
    if ((uint32_t)bitstreamId > kNumBitstreams - 1 ||
        (fh = g_173fe20[bitstreamId].field_000, (int)fh != h->field_000)) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncReadFunction() bitstreamId mismatch (handle 0x%08x, bitstreamId %d).\n",
                 h, bitstreamId);
        msg[sizeof(msg) - 1] = 0;
        return 0x81000604;
    }
    if ((uint32_t)bufferId >= kNumReadOps) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncReadFunction() invalid buffer id (handle 0x%08x, bitstreamId %d, bufferId %d).\n",
                 h, bitstreamId, bufferId);
        msg[sizeof(msg) - 1] = 0;
        return 0x81000604;
    }
    if ((int)fh == 0) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncReadFunction() fios file not open (handle 0x%08x, bitstreamId %d).\n",
                 h, bitstreamId);
        msg[sizeof(msg) - 1] = 0;
        return 0x81000604;
    }
    if (size == 0)
        return 0;

    Unk_SndBitstream *pBitstream = &g_173fe20[bitstreamId];
    if (pBitstream->m_apReadOps[bufferId] != 0) {
        snprintf(msg, sizeof(msg),
                 "warning: fiosSndStreamFileAsyncReadFunction() buffer in use; blocking (handle 0x%08x, fios handle 0x%08x, bitstreamId %d, bufferId %d).\n",
                 h, fh, bitstreamId, bufferId);
        msg[sizeof(msg) - 1] = 0;
        int op = pBitstream->m_apReadOps[bufferId];
        pBitstream->m_apReadOps[bufferId] = 0;
        g_1743038.sub_0a49590(op);
        g_1743038.ReleaseOp(op);
    }
    int prio = SndFiosPriority(priority);
    RECON_ASSERT(NULL == pBitstream->m_apReadOps[bufferId], "NULL == pBitstream->m_apReadOps[bufferId]",
                 s_file, "fiosSndStreamFileAsyncReadFunction", 0x4eb);
    if (g_1743038.PreadAsync((int)fh, buf, offset, size, &pBitstream->m_apReadOps[bufferId], 0, prio) > 0)
        return 0x81000604;
    return 0;
}

// @func 0x00a43a40
// Async is-read-complete callback (own messages name
// fiosSndStreamFileAsyncIsReadCompleteFunction): 1 done (or no read pending),
// 0 pending, 0x81000604 on error.
int sub_0a43a40(Unk_SndBitstream *h, uint64_t a1, int bitstreamId, int bufferId)
{
    (void)a1;
    char msg[0x100];
    if (SndIsBadHandle(h)) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncIsReadCompleteFunction() called with invalid async file handle 0x%08x.\n",
                 h);
    } else if ((uint32_t)bitstreamId > kNumBitstreams - 1 || g_173fe20[bitstreamId].field_000 != h->field_000) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncIsReadCompleteFunction() bitstreamId mismatch (handle 0x%08x, bitstreamId %d).\n",
                 h, bitstreamId);
    } else if ((uint32_t)bufferId >= kNumReadOps) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncIsReadCompleteFunction() invalid buffer id (handle 0x%08x, bitstreamId %d, bufferId %d).\n",
                 h, bitstreamId, bufferId);
    } else {
        int *pOp = &g_173fe20[bitstreamId].m_apReadOps[bufferId];
        int op = *pOp;
        if (op == 0)
            return 1;
        int err;
        if (!g_1743038.sub_0a495b0(op, &err, NULL))
            return 0;
        *pOp = 0;
        g_1743038.sub_0a49590(op);
        g_1743038.ReleaseOp(op);
        if (err <= 0)
            return 1;
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncIsReadCompleteFunction() async read error (handle 0x%08x, stream id %d, bufferId %d, err %d).\n",
                 h, bitstreamId, bufferId, err);
    }
    msg[sizeof(msg) - 1] = 0;
    return 0x81000604;
}

// @func 0x00a43bd0
// Async close-bitstream callback (own messages name
// fiosSndStreamFileAsyncCloseBitstreamFunction): detaches bitstream
// `bitstreamId` (unless it is h's own record) and cancels its pending reads.
int sub_0a43bd0(Unk_SndBitstream *h, uint64_t a1, int bitstreamId)
{
    (void)a1;
    char msg[0x100];
    if (SndIsBadHandle(h)) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncCloseBitstreamFunction() called with invalid async file handle 0x%08x.\n",
                 h);
    } else if ((uint32_t)bitstreamId > kNumBitstreams - 1 || g_173fe20[bitstreamId].field_000 != h->field_000) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncCloseBitstreamFunction() bitstreamId mismatch (handle 0x%08x, bitstreamId %d).\n",
                 h, bitstreamId);
    } else if (g_173fe20[bitstreamId].field_000 == 0) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncCloseBitstreamFunction() fios file not open (handle 0x%08x, bitstreamId %d).\n",
                 h, bitstreamId);
    } else {
        Unk_SndBitstream *bs = &g_173fe20[bitstreamId];
        if (h != bs)
            bs->field_000 = 0;
        for (int i = 0; i < kNumReadOps; ++i) {
            int op = bs->m_apReadOps[i];
            if (op != 0) {
                bs->m_apReadOps[i] = 0;
                g_1743038.sub_0a49580(op);
                g_1743038.sub_0a49590(op);
                g_1743038.ReleaseOp(op);
            }
        }
        return 0;
    }
    msg[sizeof(msg) - 1] = 0;
    return 0x81000605;
}

// @func 0x00a43d10
// Async close callback (own messages name fiosSndStreamFileAsyncCloseFunction):
// closes every other bitstream sharing h's file, cancels h's pending open and
// reads, and closes the file.
int sub_0a43d10(Unk_SndBitstream *h, uint64_t a1, int bitstreamId)
{
    char msg[0x100];
    if (SndIsBadHandle(h)) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncCloseFunction() called with invalid async file handle 0x%08x.\n", h);
        msg[sizeof(msg) - 1] = 0;
        return 0x81000605;
    }
    if (h != &g_173fe20[bitstreamId]) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncCloseFunction() bitstreamId mismatch (handle 0x%08x, bitstreamId %d).\n",
                 h, bitstreamId);
        msg[sizeof(msg) - 1] = 0;
        return 0x81000605;
    }
    int fh = h->field_000;
    if (fh == 0) {
        snprintf(msg, sizeof(msg),
                 "error: fiosSndStreamFileAsyncCloseFunction() fios file not open (handle 0x%08x, bitstreamId %d).\n",
                 h, bitstreamId);
        msg[sizeof(msg) - 1] = 0;
        return 0x81000605;
    }
    for (uint64_t i = 0; i < kNumBitstreams; ++i) {
        if (i != (uint32_t)bitstreamId && g_173fe20[i].field_000 == fh) {
            snprintf(msg, sizeof(msg),
                     "warning: fiosSndStreamFileAsyncCloseFunction() called with open bitstreams; cleaning up manually (handle 0x%08x, bitstreamId %d).\n",
                     h, bitstreamId);
            msg[sizeof(msg) - 1] = 0;
            sub_0a43bd0(h, a1, (int)i);
        }
    }
    h->field_000 = 0;
    int openOp = h->field_004;
    if (openOp != 0) {
        snprintf(msg, sizeof(msg),
                 "warning: fiosSndStreamFileAsyncCloseFunction() encountered with pending open; forcing open op cancel (handle 0x%08x, bitstreamId %d).\n",
                 h, bitstreamId);
        msg[sizeof(msg) - 1] = 0;
        h->field_004 = 0;
        g_1743038.sub_0a49580(openOp);
        g_1743038.sub_0a49590(openOp);
        g_1743038.ReleaseOp(openOp);
    }
    for (int i = 0; i < kNumReadOps; ++i) {
        int op = h->m_apReadOps[i];
        if (op != 0) {
            snprintf(msg, sizeof(msg),
                     "warning: fiosSndStreamFileAsyncCloseFunction() encountered active read ops; this should be impossible (handle 0x%08x, bitstreamId %d).\n",
                     h, bitstreamId);
            msg[sizeof(msg) - 1] = 0;
            h->m_apReadOps[i] = 0;
            g_1743038.sub_0a49580(op);
            g_1743038.sub_0a49590(op);
            g_1743038.ReleaseOp(op);
        }
    }
    g_1743038.sub_0a48ab0(fh);
    return 0;
}

// @func 0x00a43f50
// Static initialiser of snd-streaming.cpp (listed in .ctors, slot 0x15552d0).
// INFERRED: generated from the definitions of the .bss objects above (an
// atomic store, the mutex object and the bitstream records are zeroed).
void sub_0a43f50(void)
{
    __atomic_store_n(&g_173f650, (int64_t)0, __ATOMIC_SEQ_CST);
    g_173f660 = 0;
    memset(&g_173f670, 0, sizeof(g_173f670));
    memset(g_173fe20, 0, sizeof(g_173fe20));
}
