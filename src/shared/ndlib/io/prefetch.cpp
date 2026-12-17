// prefetch.cpp
//
// TU 1174, 24 functions, 0x00a4b3e0 .. 0x00a4cb33.  Reconstructed by a recon-io
// helper.  Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/prefetch.cpp
//
// What it is: a background file prefetcher (one instance, g_1525260, 0x790
// bytes; class name UNRESOLVED) that warms the FIOS2 caches by reading queued
// files in 0x80000-byte steps through the engine file system's PrefetchAsync.
//  * Queue: up to min((heapSize - 0x1800) / 20, 6000) entries (16-byte records
//    plus a 32-bit string id each, from a temporary AllocatorHeap over memory-map
//    id 0x20) with a 94-word used-bit array.  A file is identified by
//    StringToStringId(path); its path is stored split into a folder (up to 48
//    distinct folders of 128 bytes) and a name (0xc8000-byte name buffer, reset
//    when the queue drains).  Paths must start with the prefix given to Init
//    (the game's root directory) unless g_15259f0 is set.
//  * Priorities kVeryLow..kNow (names from the table at 0x14ec420).  Queueing a
//    file again only updates its priority; queueing above the current read's
//    priority sets the abort flag (+0x10).
//  * Update (0xa4c3b0, called by PreProcessUpdate): when idle, picks the highest
//    priority entry >= minPriority (ties: same folder, smallest name), drops it
//    if the file is on the HDD (DiscMap), else starts reading it.  Statistics
//    are printed to message channel 2 when g_17543fc is set.
//  * Completion (0xa4c1c0, via sub_0a4c190): a full 0x80000 step continues the
//    file; a short step (or an abort, or a game-side veto when nothing above
//    kHigh is running) ends it and frees the entry.
// Everything runs under the mutex at +0x740.
//
// Names: PrefetchFile (lead), Init / Lock (assert function names, kept in notes),
// m_prefetchMutexInitialized, m_numFolders, m_maxFolders, m_offsetFilenames,
// m_maxFilenames (assert text), kVeryLow..kNow (name table).  The Mutex
// constructor assert ('.\corelib/system/platform/mutex.h', 'Mutex') is inlined
// into the constructor 0xa4b5e0.
//
// UNRESOLVED (Section B interface): PrefetchAsync's priority parameter is
// declared bool in Section B; the image passes -2 (0xfffffffe) at both sites.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"           // g_1524a70, PushAllocator/PopAllocator, sub_0c7d010, sub_09b32f0, sub_0c84610, g_153d958
#include "unk/corelib-memory.h"    // sub_0c7cf50
#include "unk/msg.h"               // sub_0c84640 'PrintToActiveMsgOutput'
#include "unk/ndlib-util.h"        // StringToStringId
#include "unk/ndlib-io.h"
#include "../../corelib/memory/allocator-heap.h"          // AllocatorHeap
#include "../../corelib/system/platform/mutex-ps4.h"     // Lock, Unlock, CreateMutex, DestroyMutex

// @func 0x00a4b3e0 sym=_ZL11sub_0a4b3e0PcmPKcz
// @func 0x00a4b4a0 sym=_ZL11sub_0a4b4a0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a4b3e0, sub_0a4b4a0)

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/prefetch.cpp";

enum {
    kNumBitWords   = 94,       // used-bit words at +0x28
    kMaxEntries    = 0x1770,   // 6000
    kMaxFolders    = 0x30,
    kFolderLen     = 128,
    kFilenameBytes = 0xc8000,
    kReadStep      = 0x80000,
};

// Priority names (.relro 0x14ec420).
static const char *const g_14ec420[6] = { "kVeryLow", "kLow", "kMedium", "kHigh", "kCritical", "kNow" };

// .bss of this TU (INFERRED ownership: between TU 1174's and TU 1177's objects).
uint32_t g_17543f8;   // high-water of queued entries
bool     g_17543fc;   // print statistics (also read by 0x6ded0)

static inline Unk_Mutex *PfMutex(Unk_Prefetcher *self)
{
    return reinterpret_cast<Unk_Mutex *>(self->field_740);
}

// Number of queued entries (popcount of the used bits).
static inline uint32_t PfCount(const Unk_Prefetcher *self)
{
    uint64_t n = 0;
    for (int w = 0; w < kNumBitWords; ++w)
        n += (uint64_t)__builtin_popcountll(self->field_028[w]);
    return (uint32_t)n;
}

// First used index at or after word `w`, above bit `skipBelow` in that word;
// ~0u when none.  INFERRED: the bit-array iterator inlined in Update.
static inline uint32_t PfScan(const Unk_Prefetcher *self, uint32_t w, uint64_t word)
{
    for (;;) {
        uint64_t low = word & (0 - word);
        if (low != 0)
            return (w << 6) + (63 - (uint32_t)__builtin_clzll(low));
        if (++w >= kNumBitWords)
            return ~0u;
        word = self->field_028[w];
    }
}
static inline uint32_t PfFirstUsed(const Unk_Prefetcher *self)
{
    return PfScan(self, 0, self->field_028[0]);
}
static inline uint32_t PfNextUsed(const Unk_Prefetcher *self, uint32_t idx)
{
    uint64_t bit = 1ull << (idx & 63);
    return PfScan(self, idx >> 6, self->field_028[idx >> 6] & ~(bit | (bit - 1)));
}

// Path prefix test shared by PrefetchFile and 0xa4bf50.  An empty prefix
// rejects every path (as compiled).  INFERRED: an inlined helper.
static inline bool PfHasPrefix(const Unk_Prefetcher *self, const char *path)
{
    int n = self->field_734;
    if (n == 0)
        return false;
    const char *p = self->field_334;
    for (; n != 0; --n, ++path, ++p) {
        if (*path != *p)
            return false;
        if (*path == 0)
            break;
    }
    return true;
}

// @func 0x00a4b5c0
// Empty.  No callers recorded.
void sub_0a4b5c0(void)
{
}

// @func 0x00a4b5d0
// Empty.  No callers recorded.
void sub_0a4b5d0(void)
{
}

// @func 0x00a4b5e0
// Constructor (no callers recorded; g_1525260 lives in .data of another TU).
// Includes the inlined Mutex constructor of '.\corelib/system/platform/mutex.h'.
void sub_0a4b5e0(Unk_Prefetcher *self)
{
    self->field_000 = -1;
    uint64_t *bits = self->field_028;   // Q14: address taken before the first memset [V 0xa4b5fe]
    memset(&self->field_018, 0, 0x304);   // +0x18 .. +0x31c
    self->field_320 = NULL;
    self->field_328 = NULL;
    self->field_330 = 0;
    self->field_738 = 1;
    self->m_prefetchMutexInitialized = false;
    RECON_ASSERT(((uintptr_t)self->field_740 & 0xf) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/mutex.h", "Mutex", 0x47);
    memset(bits, 0, sizeof(self->field_028));
    self->field_334[0] = 0;
    memset(self->field_740, 0, sizeof(self->field_740));
}

void sub_0a4c370(Unk_Prefetcher *self, uint32_t index);

// @func 0x00a4b690
// Init (assert function name).  Creates the mutex, allocates the folder table,
// the name buffer and the entry arrays from a temporary heap over memory-map id
// 0x20, stores the prefix, and clears the queue.
void sub_0a4b690(Unk_Prefetcher *self, Unk_FileSystem *fs, Unk_PackageMgr *pkgMgr,
                 const char *prefix, bool flag)
{
    RECON_ASSERT(self->m_prefetchMutexInitialized == false, "m_prefetchMutexInitialized == false",
                 s_file, "Init", 0x3f);
    Unk_MutexDesc desc;
    desc.field_00 = 1;
    sub_0c81730(&desc, NULL);
    CreateMutex(&desc, PfMutex(self));
    self->m_prefetchMutexInitialized = true;

    uint32_t heapSize = (uint32_t)sub_0c7d010(0x20);
    void *heapMem = sub_0c7cf50(0x20, "", 0, "");
    uint64_t heapBytes = heapSize;   // Q14: widened once, before the heap is constructed [V 0xa4b765]
    {
        AllocatorHeap heap(NULL);
        heap.sub_0c7ec20(heapMem, heapBytes);
        PushAllocator((Unk_Allocator *)&heap, "", 0, "");
        self->m_numFolders = 0;
        self->m_maxFolders = kMaxFolders;
        self->field_768 = (char (*)[kFolderLen])new char[kMaxFolders * kFolderLen];
        self->m_maxFilenames = kFilenameBytes;
        self->m_offsetFilenames = 0;
        self->field_780 = 0;
        self->field_770 = new char[kFilenameBytes];
        uint32_t n = (uint32_t)((heapBytes - kMaxFolders * kFolderLen) / 20);
        if (n > kMaxEntries)
            n = kMaxEntries;
        self->field_318 = n;
        if (n != 0) {
            self->field_018 = new Unk_PrefetchEntry[n];
            memset(self->field_018, 0, n * sizeof(Unk_PrefetchEntry));
            self->field_020 = new uint32_t[n];
            memset(self->field_020, 0, n * sizeof(uint32_t));
        }
        PopAllocator();
    }

    strncpy(self->field_334, prefix, sizeof(self->field_334));
    self->field_334[sizeof(self->field_334) - 1] = 0;
    self->field_734 = (int32_t)strlen(self->field_334);
    memset(self->field_028, 0, sizeof(self->field_028));
    self->field_320 = fs;
    self->field_328 = pkgMgr;
    self->field_738 = flag;
    self->field_010 = 0;

    Lock(PfMutex(self), 0xffffffff);
    for (uint32_t i = 0; i < self->field_318; ++i)
        sub_0a4c370(self, i);
    Unlock(PfMutex(self));
}

// @func 0x00a4b960
// Clears the whole queue under the mutex.  No callers recorded.
void sub_0a4b960(Unk_Prefetcher *self)
{
    Lock(PfMutex(self), 0xffffffff);
    for (uint32_t i = 0; i < self->field_318; ++i)
        sub_0a4c370(self, i);
    Unlock(PfMutex(self));
}

// @func 0x00a4b9f0
// (g_17543f8 - queued) * 100 / g_17543f8, or 100 when there are no entries.
// No callers recorded.  INFERRED: a "percent done against the high-water mark".
float sub_0a4b9f0(const Unk_Prefetcher *self)
{
    if (self->field_318 == 0)
        return 100.0f;
    uint32_t high = g_17543f8;
    uint32_t queued = PfCount(self);
    return ((float)high - (float)queued) * 100.0f / (float)high;
}

// @func 0x00a4ba50
// Shutdown: forgets the file system and package manager, destroys the mutex.
void sub_0a4ba50(Unk_Prefetcher *self)
{
    self->field_320 = NULL;
    self->field_328 = NULL;
    if (self->m_prefetchMutexInitialized) {
        self->m_prefetchMutexInitialized = false;
        DestroyMutex(PfMutex(self));
    }
}

// @func 0x00a4ba80
// PrefetchFile (lead; __FUNCTION__ in its asserts).  Queues `path` at
// `priority` (kVeryLow..kNow).  Returns the entry index, 0 when the file is on
// the HDD (nothing to do), -1 on error (bad arguments, prefix mismatch, queue,
// folder or name storage full).  An already queued file gets the new priority.
int PrefetchFile(Unk_Prefetcher *self, const char *path, int priority, uint8_t a4, bool a5)
{
    int result = 0;
    Lock(PfMutex(self), 0xffffffff);
    if (g_1524a70.field_28->sub_0a498d0(path, INT64_MAX))
        goto done;
    result = -1;
    if (path == NULL || (uint32_t)priority > Unk_PrefetchPriority::kNow || path[0] == 0 ||
        self->field_734 < 0)
        goto done;
    if (!g_15259f0 && !PfHasPrefix(self, path))
        goto done;
    {
        uint32_t id = StringToStringId(path, false);
        if (self->field_004 < priority)
            self->field_010 = 1;
        for (uint32_t i = 0; i < self->field_318; ++i) {
            if (self->field_020[i] == id) {
                self->field_018[i].field_05 = (int8_t)priority;
                result = (int)i;
                goto done;
            }
        }

        uint32_t index = ~0u;
        for (uint32_t w = 0; w < kNumBitWords; ++w) {
            uint64_t freeBit = ~self->field_028[w] & (self->field_028[w] + 1);
            if (freeBit != 0) {
                index = (w << 6) + (63 - (uint32_t)__builtin_clzll(freeBit));
                break;
            }
        }
        if (index == ~0u || index >= self->field_318)
            goto done;
        self->field_020[index] = id;

        const char *rel = path + self->field_734;
        if (*rel == 0)
            goto done;
        int len = (int)strlen(rel);
        RECON_ASSERT(len < 128, "len < 128", s_file, "PrefetchFile", 0xdd);
        char folder[kFolderLen];
        strncpy(folder, rel, kFolderLen - 1);
        if (len == 1)
            goto done;
        // Split at the last '/' (searched from folder[len - 1] down to folder[1]).
        int nameLen = 0;
        char *p = &folder[len - 1];
        while (*p != '/') {
            ++nameLen;
            --p;
            if (len - 1 == nameLen)
                goto done;
        }
        *p = 0;
        const char *name = p + 1;

        uint32_t f = 0;
        for (; f < self->m_numFolders; ++f) {
            if (strcmp(folder, self->field_768[f]) == 0)
                break;
        }
        if (f == self->m_numFolders)
            strcpy(self->field_768[self->m_numFolders++], folder);
        RECON_ASSERT(self->m_numFolders < self->m_maxFolders, "m_numFolders < m_maxFolders",
                     s_file, "PrefetchFile", 0xf6);
        RECON_ASSERT(self->m_offsetFilenames + nameLen + 1 < self->m_maxFilenames,
                     "m_offsetFilenames + nameLen + 1 < m_maxFilenames", s_file, "PrefetchFile", 0xf8);

        char *dst = self->field_770 + self->m_offsetFilenames;
        self->field_018[index].field_08 = dst;
        strcpy(dst, name);
        self->m_offsetFilenames += nameLen + 1;
        if (self->m_offsetFilenames > self->field_780)
            self->field_780 = self->m_offsetFilenames;

        Unk_PrefetchEntry *e = &self->field_018[index];
        e->field_07 = (uint8_t)f;
        e->field_05 = (int8_t)priority;
        e->field_06 = a4;
        e->field_00 = 0;
        e->field_04 = (priority > Unk_PrefetchPriority::kHigh) & a5;
        self->field_028[index >> 6] |= 1ull << (index & 63);
        result = (int)index;
    }
done:
    Unlock(PfMutex(self));
    return result;
}

// @func 0x00a4bf30
// Priority name ("<unknown>" outside kVeryLow..kNow).
const char *sub_0a4bf30(int priority)
{
    // Q14: in-range test first [V 0xa4bf33].
    if ((uint32_t)priority <= Unk_PrefetchPriority::kNow)
        return g_14ec420[priority];
    return "<unknown>";
}

// @func 0x00a4bf50
// True when entry `index` no longer belongs to `path` or has read at least
// `bytes`; false for NULL/empty paths or a prefix mismatch.
bool sub_0a4bf50(Unk_Prefetcher *self, const char *path, int index, uint32_t bytes)
{
    bool result = false;
    Lock(PfMutex(self), 0xffffffff);
    if (path != NULL && path[0] != 0 && (g_15259f0 || PfHasPrefix(self, path))) {
        uint32_t id = StringToStringId(path, false);
        result = true;
        if (id == self->field_020[index])
            result = self->field_018[index].field_00 >= bytes;
    }
    Unlock(PfMutex(self));
    return result;
}

// @func 0x00a4c050
// As 0xa4bf50 with a precomputed string id (0 gives false).  No callers recorded.
bool sub_0a4c050(Unk_Prefetcher *self, uint32_t id, int index, uint32_t bytes)
{
    bool result = false;
    Lock(PfMutex(self), 0xffffffff);
    if (id != 0) {
        result = true;
        if (self->field_020[index] == id)
            result = self->field_018[index].field_00 >= bytes;
    }
    Unlock(PfMutex(self));
    return result;
}

// @func 0x00a4c0d0
// Priority of the entry being read; when idle, kHigh if anything is queued,
// else kVeryLow.
int sub_0a4c0d0(const Unk_Prefetcher *self)
{
    if (self->field_000 >= 0)
        return self->field_018[self->field_000].field_05;
    return PfCount(self) != 0 ? Unk_PrefetchPriority::kHigh : Unk_PrefetchPriority::kVeryLow;
}

// @func 0x00a4c110
// Copies the name of the file being read into out[size] ("" when idle).
// No callers recorded.
void sub_0a4c110(Unk_Prefetcher *self, char *out, int size)
{
    if (out == NULL || size <= 0)
        return;
    Lock(PfMutex(self), 0xffffffff);
    out[0] = 0;
    if (self->field_000 >= 0) {
        strncpy(out, self->field_018[self->field_000].field_08, size);
        out[size - 1] = 0;
    }
    Unlock(PfMutex(self));
}

void sub_0a4c1c0(Unk_Prefetcher *self, int op);

// @func 0x00a4c190
// PrefetchAsync completion function: forwards to g_1525260 unless the game is
// quitting (sub_09b32f0).
void sub_0a4c190(int32_t op)
{
    if (sub_09b32f0())
        return;
    sub_0a4c1c0(&g_1525260, op);
}

// @func 0x00a4c1c0
// Read-step completion (see the file comment).
void sub_0a4c1c0(Unk_Prefetcher *self, int op)
{
    Lock(PfMutex(self), 0xffffffff);
    if (self->field_000 >= 0) {
        int64_t bytes = 0;
        if (self->field_320->sub_0a495b0(op, NULL, &bytes)) {
            if (self->field_010 == 0 &&
                !(g_1520720->vtbl->slot_38(g_1520720) && sub_0a4c0d0(&g_1525260) <= Unk_PrefetchPriority::kHigh)) {
                if (bytes == kReadStep) {
                    self->field_018[self->field_000].field_00 += kReadStep;
                    if (self->field_000 != -1) {
                        const Unk_PrefetchEntry *e = &self->field_018[self->field_000];
                        char path[0x100];
                        snprintf(path, sizeof(path), "%s%s/%s", self->field_334, self->field_768[e->field_07],
                                 e->field_08);
                        e = &self->field_018[self->field_000];
                        self->field_320->PrefetchAsync(path, e->field_00, e->field_04 ? 0x7fffffff : kReadStep,
                                                       -2, sub_0a4c190);
                    }
                    Unlock(PfMutex(self));
                    return;
                }
                (void)__rdtsc();   // INFERRED: an end-time read whose value is unused
                sub_0a4c370(self, (uint32_t)self->field_000);
            }
            self->field_000 = -1;
        }
    }
    Unlock(PfMutex(self));
}

// @func 0x00a4c370
// Frees entry `index` (bounds-checked; no lock).
void sub_0a4c370(Unk_Prefetcher *self, uint32_t index)
{
    if (index < self->field_318) {
        self->field_018[index].field_08 = NULL;
        self->field_020[index] = 0;
        // Q14: word index taken from the zero-extended index [V 0xa4c3a3].
        self->field_028[(uint64_t)index >> 6] &= ~(1ull << (index & 63));
    }
}

// @func 0x00a4c3b0
// Update (see the file comment).  Called by PreProcessUpdate.
void sub_0a4c3b0(Unk_Prefetcher *self, int minPriority)
{
    if (!sub_0791870())
        return;
    Lock(PfMutex(self), 0xffffffff);
    uint64_t t0 = __rdtsc();
    uint32_t numQueued = PfCount(self);
    uint64_t t1;
    if (numQueued == 0) {
        self->m_offsetFilenames = 0;
        t1 = __rdtsc();
    } else {
        if (self->field_000 == -1) {
            uint32_t folder = 0xffffffff;
            for (;;) {
                int best = -1;
                int bestPriority = -1;
                char bestName[kFolderLen];
                for (uint32_t idx = PfFirstUsed(self); idx < self->field_318; idx = PfNextUsed(self, idx)) {
                    const Unk_PrefetchEntry *e = &self->field_018[idx];
                    int p = e->field_05;
                    if (p < minPriority)
                        continue;
                    if (p > bestPriority) {
                        best = (int)idx;
                        memcpy(bestName, e->field_08, sizeof(bestName));   // INFERRED: 128-byte copy
                        bestPriority = p;
                        folder = e->field_07;
                    } else if (p == bestPriority && folder == e->field_07 &&
                               strcmp(e->field_08, bestName) < 0) {
                        best = (int)idx;
                        memcpy(bestName, e->field_08, sizeof(bestName));
                    }
                }
                if (best == -1)
                    break;
                char path[0x100];
                const Unk_PrefetchEntry *e = &self->field_018[best];
                snprintf(path, sizeof(path), "%s%s/%s", self->field_334, self->field_768[e->field_07], e->field_08);
                if (self->field_320->sub_0a498d0(path, INT64_MAX)) {
                    // On the HDD: nothing to warm; drop it and choose again.
                    sub_0a4c370(self, (uint32_t)best);
                    numQueued = PfCount(self);
                    continue;
                }
                if (best >= 0) {
                    self->field_010 = 0;
                    self->field_004 = bestPriority;
                    self->field_000 = best;
                    e = &self->field_018[self->field_000];
                    snprintf(path, sizeof(path), "%s%s/%s", self->field_334, self->field_768[e->field_07],
                             e->field_08);
                    if (self->field_018[self->field_000].field_00 == 0)
                        self->field_008 = __rdtsc();
                    e = &self->field_018[self->field_000];
                    self->field_320->PrefetchAsync(path, e->field_00, e->field_04 ? 0x7fffffff : kReadStep, -2,
                                                   sub_0a4c190);
                }
                break;
            }
        }
        t1 = __rdtsc();
        if (numQueued > g_17543f8)
            g_17543f8 = numQueued;
    }

    if (g_17543fc) {
        uint64_t dt = t1 - t0;
        uint64_t freq = g_153d958;
        float seconds = (float)(dt / freq) + (float)(dt % freq) / (float)freq;
        sub_0c84610(2);
        sub_0c84640("[PREFETCH] %u / %d (high: %u)\n", numQueued, self->field_318, g_17543f8);
        sub_0c84610(2);
        sub_0c84640("[PREFETCH] Filenames %u / %d (high: %u)\n", self->m_offsetFilenames, self->m_maxFilenames,
                    self->field_780);
        sub_0c84610(2);
        sub_0c84640("[PREFETCH] min priority: %s (%i)\n", sub_0a4bf30(minPriority), minPriority);
        sub_0c84610(2);
        // INFERRED: the second time and the count are constants (1.0, 0) in the image.
        sub_0c84640("[PREFETCH] %.3fms / %.3fms (%i) %s\n", (double)(seconds * 1000.0f), 1.0, 0,
                    self->field_000 >= 0 ? "[File Op In Progress]" : "");
        if (self->field_000 >= 0) {
            sub_0c84610(2);
            const Unk_PrefetchEntry *e = &self->field_018[self->field_000];
            sub_0c84640("[PREFETCH] %6.2f - %s (%i) - %s\n", (double)((float)e->field_00 * (1.0f / 1048576.0f)),
                        sub_0a4bf30(e->field_05), (int)e->field_05, e->field_08);
        }
    }
    Unlock(PfMutex(self));
}

// @func 0x00a4ca20
// True while a file is being read.  No callers recorded.
bool sub_0a4ca20(const Unk_Prefetcher *self)
{
    return self->field_000 >= 0;
}

// @func 0x00a4ca30
// Priority at which `path` is queued, -1 when it is not.
int sub_0a4ca30(Unk_Prefetcher *self, const char *path)
{
    int result = -1;
    Lock(PfMutex(self), 0xffffffff);
    uint32_t id = StringToStringId(path, false);
    for (uint32_t i = 0; i < self->field_318; ++i) {
        if (id == self->field_020[i]) {   // Q14: operand order [V 0xa4ca80]
            result = self->field_018[i].field_05;
            break;
        }
    }
    Unlock(PfMutex(self));
    return result;
}

// @func 0x00a4cab0
// Lock (assert function name): locks the mutex and asserts success.
// No callers recorded.
void sub_0a4cab0(Unk_Prefetcher *self)
{
    bool success = Lock(PfMutex(self), 0xffffffff);
    RECON_ASSERT(success, "success", s_file, "Lock", 0x272);
}

// @func 0x00a4cb00
// Unlocks the mutex.  No callers recorded.
void sub_0a4cb00(Unk_Prefetcher *self)
{
    Unlock(PfMutex(self));
}

// @func 0x00a4cb10
// Number of queued entries.  No callers recorded.
uint32_t sub_0a4cb10(const Unk_Prefetcher *self)
{
    return PfCount(self);
}
