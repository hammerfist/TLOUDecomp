// tagged-heap.cpp
//
// TU 1475, 17 functions, 0x00c64dd0 .. 0x00c68561.
//
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/containers/tagged-heap.cpp'
// (assertions in AllocateTagIndex and Allocate).
//
// Class 'TaggedHeap' (see unk/memory.h, C view Unk_TaggedHeap): fixed-size blocks
// over one memory range, each allocated block owned by one of at most 32 tags.
// Freeing a tag releases all its blocks at once.  Names from assert strings:
// AllocateTagIndex, Allocate, tagIndex, kInvalidTag, m_lastAllocatedBlockIndex,
// m_blockCount; GetBlockSize / GetBlockCount are from allocator-tagged-heap.cpp.
// Methods are written as free functions taking the object pointer (same ABI).
#include <string.h>

#include "unk/assert.h"
#include "unk/memory.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/containers/tagged-heap.cpp";

static const uint64_t kNone = ~(uint64_t)0;

static inline void InitLock(Unk_SpinLock* lock)
{
    __sync_lock_test_and_set(&lock->m_word, (int64_t)0);   // xchg [lock], 0
    lock->field_10 = 0;
}

// Slot of `tag` among the registered tags (set bits of field_4340 below 32), or -1.
static inline uint64_t FindTagSlot(const Unk_TaggedHeap* heap, uint64_t tag)
{
    for (uint64_t m = heap->field_4340; m != 0; m &= m - 1) {
        const uint64_t i = (uint64_t)__builtin_ctzll(m);
        if (i >= kTaggedHeapMaxTags)
            break;
        if (heap->field_4240[i] == tag)
            return i;
    }
    return kNone;
}

static inline uint32_t CountBits(const uint64_t* words)
{
    uint64_t n = 0;
    for (int w = 0; w < kTaggedHeapBitWords; ++w)
        n += (uint64_t)__builtin_popcountll(words[w]);
    return (uint32_t)n;                                     // truncated to 32 bits (mov eax, ecx)
}

static inline bool TestBit(const uint64_t* words, uint64_t i)
{
    return ((words[i >> 6] >> (i & 63)) & 1) != 0;
}

// First clear bit of the block-in-use set, or -1.
static inline uint64_t FirstClearBlock(const Unk_TaggedHeap* heap)
{
    for (uint64_t w = 0; w < kTaggedHeapBitWords; ++w) {
        const uint64_t free = ~heap->field_40[w];
        if (free != 0)
            return (w << 6) + (uint64_t)__builtin_ctzll(free);
    }
    return kNone;
}

// First clear bit strictly above `i`, or -1.
static inline uint64_t NextClearBlock(const Unk_TaggedHeap* heap, uint64_t i)
{
    const uint64_t bit = (uint64_t)1 << (i & 63);
    uint64_t w = i >> 6;
    const uint64_t free = ~(heap->field_40[w] | bit | (bit - 1));
    if (free != 0)
        return (w << 6) + (uint64_t)__builtin_ctzll(free);
    for (++w; w < kTaggedHeapBitWords; ++w) {
        const uint64_t f = ~heap->field_40[w];
        if (f != 0)
            return (w << 6) + (uint64_t)__builtin_ctzll(f);
    }
    return kNone;
}

// Inlined into the constructor, Init and both reset functions.
static inline void ResetInline(Unk_TaggedHeap* heap)
{
    Unk_SpinLockAcquire(&heap->m_lock.m_word);
    memset(heap->field_40, 0, 0x4200);                      // in-use set + all 32 per-tag sets
    heap->m_lastAllocatedBlockIndex = heap->field_30 - 1;
    heap->field_4348 = 0;
    heap->field_4350 = 0xffffffff;
    Unk_SpinLockRelease(&heap->m_lock.m_word);
}

static inline void ClearTagSlots(Unk_TaggedHeap* heap)
{
    for (int i = 0; i < kTaggedHeapMaxTags; ++i) {
        memset(heap->field_240[i], 0, sizeof(heap->field_240[i]));
        heap->field_4240[i] = kTaggedHeapInvalidTag;
    }
    heap->field_4340 = 0;
}

// @func 0x00c64dd0
// INFERRED: constructor (fully unrolled in the image, hence its size).
// UNRESOLVED: meaning of field_4350 (0xffffffff) and field_4358 (1); neither is
// read in this TU.
void sub_0c64dd0(Unk_TaggedHeap* heap)
{
    InitLock(&heap->m_lock);
    memset(&heap->field_20, 0, 0x4220);                     // +0x20 .. +0x4240
    heap->field_4340 = 0;
    heap->field_4348 = 0;
    heap->field_4350 = 0xffffffff;
    heap->field_4358 = 1;
    heap->field_4359 = 1;
    ClearTagSlots(heap);
    ResetInline(heap);
}

// @func 0x00c66220
// INFERRED role: free every block (all tags stay registered); the peak counter
// is cleared.
void sub_0c66220(Unk_TaggedHeap* heap)
{
    ResetInline(heap);
}

// @func 0x00c662c0
// Byte-identical copy of sub_0c66220 (a second method with the same body).
void sub_0c662c0(Unk_TaggedHeap* heap)
{
    ResetInline(heap);
}

// @func 0x00c66360
// INFERRED: Init(blockSize, mem, memSize, mode).  Mode 1 makes Allocate search
// from the last allocated block first.  No check that the block count fits the
// 4096-bit sets (UNRESOLVED whether the caller guarantees it).
void sub_0c66360(Unk_TaggedHeap* heap, int64_t blockSize, uint8_t* mem, uint64_t memSize,
                 uint32_t searchFromLast)
{
    heap->field_4359 = (searchFromLast == 1);
    heap->field_20 = mem;
    heap->field_28 = blockSize;
    heap->field_30 = (int64_t)(memSize / (uint64_t)blockSize);
    ClearTagSlots(heap);
    ResetInline(heap);
}

// @func 0x00c67790
// INFERRED: RegisterTag.  Returns false when the tag is already registered,
// otherwise takes a slot (AllocateTagIndex) and returns true.  Not locked.
bool sub_0c67790(Unk_TaggedHeap* heap, uint64_t tag)
{
    if (FindTagSlot(heap, tag) != kNone)
        return false;
    AllocateTagIndex(heap, tag);
    return true;
}

// @func 0x00c67820
// Slot index of a registered tag, or -1.
uint64_t sub_0c67820(const Unk_TaggedHeap* heap, uint64_t tag)
{
    return FindTagSlot(heap, tag);
}

// @func 0x00c678a0
// Name evidence: assert function string 'AllocateTagIndex' (line 0x182).
// Takes the first unused slot whose tag value is -1.
uint64_t AllocateTagIndex(Unk_TaggedHeap* heap, uint64_t tag)
{
    const uint64_t used = heap->field_4340;
    uint64_t free = ~used & (used + 1);                     // lowest clear bit
    uint64_t i = free ? (uint64_t)(63 - __builtin_clzll(free)) : kNone;
    while (i < kTaggedHeapMaxTags) {
        if (heap->field_4240[i] == kTaggedHeapInvalidTag) {
            heap->field_4240[i] = tag;
            heap->field_4340 |= (uint64_t)1 << (i & 63);
            return i;
        }
        const uint64_t bit = (uint64_t)1 << (i & 63);
        const uint64_t v = heap->field_4340 | bit | (bit - 1);
        free = ~v & (v + 1);
        if (free == 0)
            break;
        i = (uint64_t)(63 - __builtin_clzll(free)) | (i & ~(uint64_t)63);   // same word
    }
    RECON_ASSERTF(false, "tagIndex != -1", s_file, "AllocateTagIndex", 0x182,
                  "Ran out of tags in the tagged allocator");
    return kNone;
}

// @func 0x00c679c0
// INFERRED: UnregisterTag - frees the tag's blocks, then releases its slot.
void sub_0c679c0(Unk_TaggedHeap* heap, uint64_t tag)
{
    const uint64_t i = FindTagSlot(heap, tag);
    if (i == kNone)
        return;
    sub_0c67a80(heap, tag);
    heap->field_4240[i] = kTaggedHeapInvalidTag;
    heap->field_4340 &= ~((uint64_t)1 << (i & 63));
}

// @func 0x00c67a80
// INFERRED: FreeTag - releases every block owned by the tag.  The peak counter
// (field_4348) is updated from the in-use count before the lock is taken.
void sub_0c67a80(Unk_TaggedHeap* heap, uint64_t tag)
{
    const int64_t used = (int64_t)((uint64_t)CountBits(heap->field_40) * (uint64_t)heap->field_28);
    if (used > heap->field_4348)
        heap->field_4348 = used;

    Unk_SpinLockAcquire(&heap->m_lock.m_word);
    const uint64_t i = FindTagSlot(heap, tag);
    if (i != kNone) {
        for (int w = 0; w < kTaggedHeapBitWords; ++w)
            heap->field_40[w] &= ~heap->field_240[i][w];
        memset(heap->field_240[i], 0, sizeof(heap->field_240[i]));
    }
    Unk_SpinLockRelease(&heap->m_lock.m_word);
}

// @func 0x00c67e50
// INFERRED: IsTagRegistered.
bool sub_0c67e50(const Unk_TaggedHeap* heap, uint64_t tag)
{
    return FindTagSlot(heap, tag) != kNone;
}

// @func 0x00c67ee0
// Free bytes: (block count - blocks in use) * block size.
int64_t sub_0c67ee0(const Unk_TaggedHeap* heap)
{
    return (int64_t)(((uint64_t)heap->field_30 - (uint64_t)CountBits(heap->field_40)) *
                     (uint64_t)heap->field_28);
}

// @func 0x00c67f10
// Name evidence: assert function string 'Allocate' (lines 0x91, 0x99, 0xaa).
// First fit of ceil(size / blockSize) consecutive free blocks.  With field_4359
// set, the first pass starts after m_lastAllocatedBlockIndex and a second pass
// starts at block 0.  `align` is not read (blocks are the alignment).  Returns
// NULL when the tag is not registered or nothing fits.
// UNRESOLVED (faithful): when no clear bit exists the candidate is -1 and the
// range check is done with wrapped arithmetic, exactly as in the image.
void* sub_0c67f10(Unk_TaggedHeap* heap, int64_t size, uint32_t align, uint64_t tag)
{
    (void)align;
    Unk_SpinLockAcquire(&heap->m_lock.m_word);

    if (!(tag != kTaggedHeapInvalidTag))
        RECON_ASSERT_FAIL("tag != kInvalidTag", s_file, "Allocate", "", 0x91);

    void* result = NULL;
    const uint64_t slot = FindTagSlot(heap, tag);
    if (slot == kNone) {
        RECON_ASSERT_FAIL("false", s_file, "Allocate", "", 0x99);
        Unk_SpinLockRelease(&heap->m_lock.m_word);
        return NULL;
    }

    const uint64_t blockSize = (uint64_t)heap->field_28;
    const uint64_t numBlocks = ((uint64_t)size + blockSize - 1) / blockSize;
    bool firstPass = true;
    uint64_t prev = kNone;
    for (;;) {
        uint64_t cand;
        if (prev != kNone) {
            cand = NextClearBlock(heap, prev);
        } else if (heap->field_4359 && firstPass) {
            if (!(heap->m_lastAllocatedBlockIndex >= 0 && heap->m_lastAllocatedBlockIndex < heap->field_30))
                RECON_ASSERT_FAIL("m_lastAllocatedBlockIndex >= 0 && m_lastAllocatedBlockIndex < m_blockCount",
                                  s_file, "Allocate", "", 0xaa);
            cand = NextClearBlock(heap, (uint64_t)heap->m_lastAllocatedBlockIndex);
        } else {
            cand = FirstClearBlock(heap);
        }

        if (cand + numBlocks > (uint64_t)heap->field_30) {
            if (firstPass && heap->field_4359) {
                firstPass = false;
                prev = kNone;
                continue;
            }
            break;                                          // nothing fits
        }

        bool busy = false;
        for (uint64_t i = 0; i < numBlocks; ++i) {
            if (TestBit(heap->field_40, cand + i)) {
                busy = true;
                break;
            }
        }
        if (busy) {
            prev = cand;
            continue;
        }
        if (cand == kNone)
            continue;                                       // image: re-runs the search with the same `prev`

        for (uint64_t i = 0; i < numBlocks; ++i) {
            const uint64_t b = cand + i;
            const uint64_t bit = (uint64_t)1 << (b & 63);
            heap->field_40[b >> 6] |= bit;
            heap->field_240[slot][b >> 6] |= bit;
        }
        heap->m_lastAllocatedBlockIndex = (int64_t)(numBlocks + cand - 1);
        result = heap->field_20 + cand * blockSize;
        break;
    }

    Unk_SpinLockRelease(&heap->m_lock.m_word);
    return result;
}

// @func 0x00c68360
// Empty.  INFERRED: destructor.
void sub_0c68360(Unk_TaggedHeap* heap)
{
    (void)heap;
}

// Index of the block containing p, or -1 when p is outside the heap.
// False when p is outside the heap range; the index is not range-checked further.
static inline bool BlockIndexOf(const Unk_TaggedHeap* heap, const void* p, uint64_t* pIndex)
{
    const uint8_t* q = (const uint8_t*)p;
    if (heap->field_20 > q)
        return false;
    if (heap->field_20 + heap->field_30 * heap->field_28 <= q)
        return false;
    *pIndex = (uint64_t)((int64_t)(q - heap->field_20) / heap->field_28);
    return true;
}

// @func 0x00c68370
// INFERRED: is p inside an allocated block (any tag)?
bool sub_0c68370(const Unk_TaggedHeap* heap, const void* p)
{
    uint64_t b;
    if (!BlockIndexOf(heap, p, &b))
        return false;
    return TestBit(heap->field_40, b);
}

// @func 0x00c683c0
// INFERRED: is p inside a block allocated with `tag`?
bool sub_0c683c0(const Unk_TaggedHeap* heap, const void* p, uint64_t tag)
{
    const uint64_t slot = FindTagSlot(heap, tag);
    if (slot == kNone)
        return false;
    uint64_t b;
    if (!BlockIndexOf(heap, p, &b))
        return false;
    return TestBit(heap->field_40, b) & TestBit(heap->field_240[slot], b);
}

// @func 0x00c684b0
// INFERRED: bytes held by `tag` (its block count * block size); 0 if unknown.
int64_t sub_0c684b0(const Unk_TaggedHeap* heap, uint64_t tag)
{
    const uint64_t slot = FindTagSlot(heap, tag);
    if (slot == kNone)
        return 0;
    return (int64_t)((uint64_t)CountBits(heap->field_240[slot]) * (uint64_t)heap->field_28);
}

// @func 0x00c68560
// Empty function at the end of the TU; arguments and role UNRESOLVED.
void sub_0c68560(void)
{
}
