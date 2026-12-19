// ndgi-orbis-device.cpp
// Original path: shared/src/ndlib/render/ndgi/ndgi-orbis-device.cpp (TU 1313)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ndgi/
//   ndgi-orbis-device.cpp' in the asserts (unique-cpp-path-string in the DB).
// Address range 0x0b32f10 - 0x0b49033, 282 functions.  Reconstructed by render-2 (partial: see the
// list of released functions at the end of this header).
// render-88: the creation functions (first pass by render-1, re-verified against the code):
// OrbisCreateTextureMap2d 0xb3e360 / 0xb3f430, 0xb3f960, OrbisCreateTextureMap3d 0xb3fe70, texture
// view 0xb406d0, CreateMip 0xb40c20 / 0xb41260 / 0xb41a50, render target 0xb425f0, depth surface
// 0xb42c70, NdgiCreateBuffer 0xb43120.
// render-89: the page allocator's Free, AllocateImp, page-range and delayed-clear functions (ported from
// render-33 / render-21, re-verified) and the static initialiser 0xb48ed0, at the end of the file.
//
// The PS4 ndgi device: the object pools of g_1961d20 (one 0x80-byte pool per object type, each a
// spin lock, a data array, a free/used bit mask and optional GPU-memory tracking), the typed
// Allocate* / free functions on top of them, and the per-pool statistics.
//
// Inlined header code (evidence: the __FILE__ strings of the inlined asserts):
//   * '.\corelib/containers/sorted-index-array.h': a sorted (index, value) array with an unsorted
//     tail (Add, Remove, Sort, FindFirstBiggestUnder, Validate), and a set of 16 such arrays keyed
//     by GPU address range (0x4800000 bytes per bucket) used by the pools for memory tracking.
//   * '.\corelib/util/bigsort.h': QuickSort (median of three, insertion sort below 7 elements,
//     explicit int stack in a caller-provided buffer).
//   * the spin lock idiom of unk/memory.h (Unk_SpinLockAcquire / Unk_SpinLockRelease).
//
// The types below (Unk_SortedIndexArray*, Unk_NdgiPool<T>, Unk_NdgiDevicePools and the element
// structs) are FILE-LOCAL views: no other reconstructed TU walks these layouts.  Other TUs see
// g_1961d20 only through the partial view Unk_NdgiObjectPool in unk/render.h (pool 3 +0x20 / +0x48
// = +0x1a0 / +0x1c8, consistent with this file) or through void* pool arguments.
// render-87 ported 19 functions of earlier passes by render-1, render-21 and render-33: 0xb385a0, the
// string table (0xb38dd0, 0xb391b0, 0xb39480), Compact 0xb398a0, 0xb3aa70, EnqueueContext 0xb3ac80 /
// 0xb3d630 and the packet filter 0xb3d300, the device initialisation 0xb3ae90, the page allocator's
// Initialize 0xb3b3e0 / 0xb3bd00, the 'FlipHandler' thread 0xb3c650, 0xb3ca90, InitSwapChain 0xb3cd30,
// WaitOnContextDone 0xb3d750, and the texture sizes 0xb3db40, 0xb3de10 and ComputeAlignemt 0xb3df70.

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"            // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/startup.h"           // Unk_AllocContext, sub_0c812c0
#include "unk/corelib-memory.h"    // operator new[] (size, context, align), sub_0c81070, sub_0c7cfe0, sub_0c7e290
#include "unk/level.h"             // sub_0c81270
#include "unk/msg.h"               // MsgSetThreadChannel, PrintToActiveMsgOutput
#include "unk/gnmx.h"
#include "unk/render.h"
#include "unk/ndlib-io.h"          // sub_037d320
#include "unk/ndlib-util.h"        // sub_09b1f00
#include "unk/process.h"           // __cxa_atexit, g_1520448 (__dso_handle)
#include "../../../corelib/memory/allocator-pool.h"   // Unk_Allocator_14f44d8 lock helpers
#include "unk/sce-gnm.h"           // sub_0e08f80, sub_0e09220
#include "../../../corelib/system/platform/thread-ps4.h"   // CreateThread, Join
#include "../../../corelib/system/platform/condition-variable-ps4.h"   // Lock, Unlock, Wait
#include <x86intrin.h>
#include <stdio.h>
// File-local: the original addresses it directly (mov [rip+g]), not through the GOT.
static uint32_t g_1a38db0;
static void* g_1a38da8;
static void* g_1a38da0;

#define NDGI_DEVICE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ndgi/ndgi-orbis-device.cpp"
#define SORTED_INDEX_ARRAY_FILE ".\\corelib/containers/sorted-index-array.h"
#define BIGSORT_FILE ".\\corelib/util/bigsort.h"
// The pool template methods are inline in the original (each instantiation is emitted inside its
// caller or in one out-of-line sub_ wrapper below); force that here.
#define NDGI_INLINE inline __attribute__((always_inline))

// @func 0x00b32f10 sym=_ZL11sub_0b32f10PcmPKcz
// @func 0x00b32fd0 sym=_ZL11sub_0b32fd0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b32f10, sub_0b32fd0)

// ===========================================================================================
// sorted-index-array.h (inlined corelib header; FILE-LOCAL view)
// ===========================================================================================

// One element: an index (the key; ~0 marks a removed element) and the value the array is sorted
// on [N 'm_elems[i].m_value'].
struct Unk_SortedIndexElem
{
    uint64_t m_index;   // +0x00 [V 0xb33b70]
    uint64_t m_value;   // +0x08 [N]
};

// 0x100018 bytes [V stride in 0xb340f0].
struct Unk_SortedIndexArray
{
    static const int32_t kMaxElements = 0x8000;   // [N 'kMaxElements', V 0xb33ae4]

    void Clear();
    void Compact();
    void Sort();
    void Add(uint64_t index, uint64_t value);
    void Remove(uint64_t index, uint64_t val);
    int32_t FindFirstBiggestUnder(uint64_t maxSize, uint64_t* pIndex);
    int32_t sub_0b33c70(int32_t lo, int32_t hi, uint64_t maxSize);
    int32_t sub_0b33cc0(uint64_t maxSize, int32_t count, uint64_t* pIndex);
    void Validate();

    Unk_SortedIndexElem m_elems[kMaxElements];     // +0x000000 [N 'm_elems']
    Unk_SortedIndexElem m_scratch[kMaxElements];   // +0x080000 merge buffer, also the QuickSort stack
    int32_t m_numSortedElems;                      // +0x100000 [N]
    int32_t m_100004;                              // +0x100004 first element FindFirstBiggestUnder searches [V]
    int32_t m_firstUnsortedElemIndex;              // +0x100008 [N]
    int32_t m_numUnsortedElems;                    // +0x10000c [N]
    int32_t m_100010;                              // +0x100010 unsorted count before the last compaction / sort [V]
    uint8_t m_100014;                              // +0x100014 not accessed here
    bool    m_bSortedHasHoles;                     // +0x100015 set by Remove in the sorted part [V]
    bool    m_bUnsortedHasHoles;                   // +0x100016 set by Remove in the unsorted part [V]
};

// Three-way comparison on m_value (only the out-of-line copy 0xb33200 survives; Validate inlines it).
static inline int32_t Ndgi_CompareSortedElems(const Unk_SortedIndexElem& a, const Unk_SortedIndexElem& b)
{
    if (a.m_value < b.m_value)
        return -1;
    return a.m_value > b.m_value;
}

// @func 0x00b33200
int32_t sub_0b33200(const Unk_SortedIndexElem* pA, const Unk_SortedIndexElem* pB)
{
    return Ndgi_CompareSortedElems(*pA, *pB);
}

// bigsort.h QuickSort on m_value (inlined into Sort).  pStack is an int stack of (lo, hi) pairs in
// a caller buffer of bufferSize; the assert line is 0x4f [N 'jstack <= (I32)bufferSize'].
static inline void Ndgi_QuickSort(Unk_SortedIndexElem* pElems, int32_t count, int32_t* pStack, int32_t bufferSize)
{
    int32_t lo = 0;
    int32_t hi = count - 1;
    int32_t jstack = 0;
    for (;;) {
        if (hi - lo < 7) {
            // Straight insertion for small ranges.  The inner bound is 0, not lo [V 0xb3365d].
            for (int32_t j = lo + 1; j <= hi; j++) {
                Unk_SortedIndexElem a = pElems[j];
                int32_t i;
                for (i = j - 1; i >= 0; i--) {
                    if (pElems[i].m_value <= a.m_value)
                        break;
                    pElems[i + 1] = pElems[i];
                }
                pElems[i + 1] = a;
            }
            if (jstack == 0)
                break;
            hi = pStack[jstack];
            lo = pStack[jstack - 1];
            jstack -= 2;
        } else {
            // Median of three into lo, lo + 1 and hi, then partition around pElems[lo + 1].
            int32_t mid = (lo + hi) >> 1;
            Unk_SortedIndexElem t = pElems[mid];
            pElems[mid] = pElems[lo + 1];
            pElems[lo + 1] = t;
            if (pElems[lo].m_value > pElems[hi].m_value) {
                t = pElems[lo]; pElems[lo] = pElems[hi]; pElems[hi] = t;
            }
            if (pElems[lo + 1].m_value > pElems[hi].m_value) {
                t = pElems[lo + 1]; pElems[lo + 1] = pElems[hi]; pElems[hi] = t;
            }
            if (pElems[lo].m_value > pElems[lo + 1].m_value) {
                t = pElems[lo]; pElems[lo] = pElems[lo + 1]; pElems[lo + 1] = t;
            }
            int32_t i = lo + 1;
            int32_t j = hi;
            Unk_SortedIndexElem a = pElems[lo + 1];
            for (;;) {
                do i++; while (i <= j && pElems[i].m_value < a.m_value);
                do j--; while (j >= i && pElems[j].m_value > a.m_value);
                if (j < i)
                    break;
                t = pElems[i]; pElems[i] = pElems[j]; pElems[j] = t;
            }
            pElems[lo + 1] = pElems[j];
            pElems[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= bufferSize, "jstack <= (I32)bufferSize", BIGSORT_FILE, "QuickSort", 0x4f);
            if (hi - i + 1 >= j - lo) {
                pStack[jstack] = hi;
                pStack[jstack - 1] = i;
                hi = j - 1;
            } else {
                pStack[jstack] = j - 1;
                pStack[jstack - 1] = lo;
                lo = i;
            }
        }
    }
}

// @func 0x00b330f0
void Unk_SortedIndexArray::Clear()
{
    m_numSortedElems = 0;
    m_numUnsortedElems = 0;
    m_100010 = 0;
    m_firstUnsortedElemIndex = 0;
}

// @func 0x00b33120
// Squeezes the removed elements (index ~0) out of the sorted part and of the unsorted tail.
void Unk_SortedIndexArray::Compact()
{
    if (m_bSortedHasHoles) {
        int32_t dest = 0;
        for (int64_t i = 0; i < m_numSortedElems; i++) {
            if (m_elems[i].m_index != (uint64_t)-1)
                m_elems[dest++] = m_elems[i];
        }
        m_numSortedElems = dest;
        m_bSortedHasHoles = false;
    }
    if (m_bUnsortedHasHoles) {
        int32_t dest = 0;
        for (int32_t i = m_firstUnsortedElemIndex; i < m_firstUnsortedElemIndex + m_numUnsortedElems; i++) {
            if (m_elems[i].m_index != (uint64_t)-1)
                m_elems[m_firstUnsortedElemIndex + dest++] = m_elems[i];
        }
        m_100010 = m_numUnsortedElems;
        m_numUnsortedElems = dest;
        m_bUnsortedHasHoles = false;
    }
}

// @func 0x00b33220
// [N assert function 'Sort'] Compacts, sorts the unsorted tail, merges it with the sorted part
// through m_scratch and recomputes m_100004.
void Unk_SortedIndexArray::Sort()
{
    Compact();
    Ndgi_QuickSort(&m_elems[m_firstUnsortedElemIndex], m_numUnsortedElems, (int32_t*)m_scratch, 0x80000);

    int32_t i = 0;
    int32_t dest = 0;
    int32_t j = m_firstUnsortedElemIndex;
    while (i < m_numSortedElems) {
        if (j >= m_firstUnsortedElemIndex + m_numUnsortedElems)
            break;
        if (m_elems[i].m_value < m_elems[j].m_value)
            m_scratch[dest++] = m_elems[i++];
        else
            m_scratch[dest++] = m_elems[j++];
    }
    for (; i < m_numSortedElems; i++)
        m_scratch[dest++] = m_elems[i];
    for (; j < m_firstUnsortedElemIndex + m_numUnsortedElems; j++)
        m_scratch[dest++] = m_elems[j];
    RECON_ASSERT(dest == m_numSortedElems + m_numUnsortedElems,
                 "dest == m_numSortedElems + m_numUnsortedElems", SORTED_INDEX_ARRAY_FILE, "Sort", 0x83);

    m_numSortedElems = dest;
    m_100010 = m_numUnsortedElems;
    m_numUnsortedElems = 0;
    m_firstUnsortedElemIndex = dest;
    memcpy(m_elems, m_scratch, (int64_t)dest * sizeof(Unk_SortedIndexElem));

    m_100004 = 0;
    uint64_t index;
    int32_t biggest = FindFirstBiggestUnder(1, &index);
    if (biggest != -1)
        m_100004 = biggest + 1;
}

// @func 0x00b33930
// [N assert function 'FindFirstBiggestUnder'] Binary search in the sorted part from m_100004 for
// the last element whose value is <= maxSize; stores its index (or ~0) and returns its position
// (or -1).
int32_t Unk_SortedIndexArray::FindFirstBiggestUnder(uint64_t maxSize, uint64_t* pIndex)
{
    int32_t result = -1;
    uint64_t index = (uint64_t)-1;
    if (m_numSortedElems != m_100004) {
        int32_t lo = m_100004;
        int32_t hi = m_numSortedElems - 1;
        while (lo < hi) {
            int32_t mid = (lo + hi + 1) / 2;
            if (m_elems[mid].m_value > maxSize)
                hi = mid - 1;
            else
                lo = mid;
        }
        int32_t biggest = lo;
        RECON_ASSERT(biggest < m_numSortedElems, "biggest < m_numSortedElems", SORTED_INDEX_ARRAY_FILE,
                     "FindFirstBiggestUnder", 0xd3);
        RECON_ASSERT(m_elems[biggest].m_value <= maxSize || biggest == 0,
                     "m_elems[biggest].m_value <= maxSize || biggest == 0", SORTED_INDEX_ARRAY_FILE,
                     "FindFirstBiggestUnder", 0xd4);
        RECON_ASSERT(biggest == m_numSortedElems - 1 || m_elems[biggest + 1].m_value >= m_elems[biggest].m_value,
                     "biggest == m_numSortedElems - 1 || m_elems[biggest + 1].m_value >= m_elems[biggest].m_value",
                     SORTED_INDEX_ARRAY_FILE, "FindFirstBiggestUnder", 0xd5);
        index = (uint64_t)-1;
        result = -1;
        if (m_elems[biggest].m_value <= maxSize) {
            index = m_elems[biggest].m_index;
            result = biggest;
        }
    }
    *pIndex = index;
    return result;
}

// @func 0x00b33ac0
// [N assert function 'Add'] Appends to the unsorted tail.
void Unk_SortedIndexArray::Add(uint64_t index, uint64_t value)
{
    RECON_ASSERT(m_firstUnsortedElemIndex + m_numUnsortedElems < kMaxElements,
                 "m_firstUnsortedElemIndex + m_numUnsortedElems < kMaxElements", SORTED_INDEX_ARRAY_FILE,
                 "Add", 0x93);
    Unk_SortedIndexElem& e = m_elems[m_firstUnsortedElemIndex + m_numUnsortedElems];
    e.m_index = index;
    e.m_value = value;
    m_numUnsortedElems++;
}

// @func 0x00b33b50
// [N assert function 'Remove'] Marks the element with this index as removed (index ~0); the
// value must match.
void Unk_SortedIndexArray::Remove(uint64_t index, uint64_t val)
{
    for (int64_t i = 0; i < m_numSortedElems; i++) {
        if (m_elems[i].m_index == index) {
            m_elems[i].m_index = (uint64_t)-1;
            RECON_ASSERT(m_elems[i].m_value == val, "m_elems[i].m_value == val", SORTED_INDEX_ARRAY_FILE,
                         "Remove", 0xa1);
            m_bSortedHasHoles = true;
            return;
        }
    }
    for (int32_t j = m_firstUnsortedElemIndex; j < m_firstUnsortedElemIndex + m_numUnsortedElems; j++) {
        if (m_elems[j].m_index == index) {
            m_elems[j].m_index = (uint64_t)-1;
            RECON_ASSERT(m_elems[j].m_value == val, "m_elems[j].m_value == val", SORTED_INDEX_ARRAY_FILE,
                         "Remove", 0xad);
            m_bUnsortedHasHoles = true;
            return;
        }
    }
}

// @func 0x00b33c70
// The binary search of FindFirstBiggestUnder on its own (no caller in the image).
int32_t Unk_SortedIndexArray::sub_0b33c70(int32_t lo, int32_t hi, uint64_t maxSize)
{
    while (lo < hi) {
        int32_t mid = (lo + hi + 1) / 2;
        if (m_elems[mid].m_value > maxSize)
            hi = mid - 1;
        else
            lo = mid;
    }
    return lo;
}

// @func 0x00b33cc0
// Backward linear search over the first count elements for a live element with value <= maxSize.
int32_t Unk_SortedIndexArray::sub_0b33cc0(uint64_t maxSize, int32_t count, uint64_t* pIndex)
{
    for (int32_t i = count - 1; i >= 0; i--) {
        if (m_elems[i].m_value <= maxSize && m_elems[i].m_index != (uint64_t)-1) {
            *pIndex = m_elems[i].m_index;
            return i;
        }
    }
    *pIndex = (uint64_t)-1;
    return -1;
}

// @func 0x00b33d20
// [N assert function 'Validate']
void Unk_SortedIndexArray::Validate()
{
    RECON_ASSERT(m_numUnsortedElems == 0, "m_numUnsortedElems == 0", SORTED_INDEX_ARRAY_FILE, "Validate", 0x102);
    for (int64_t i = 1; i < m_numSortedElems; i++) {
        int32_t c = Ndgi_CompareSortedElems(m_elems[i - 1], m_elems[i]);
        RECON_ASSERT(c == -1 || c == 0, "c == -1 || c == 0", SORTED_INDEX_ARRAY_FILE, "Validate", 0x106);
    }
}

// Sixteen sorted arrays, one per 0x4800000-byte range of GPU addresses from m_base, 0x1000188
// bytes [V allocation size in 0xb3593a].  Also from sorted-index-array.h [N 'sum == expectedNum'
// in 'Validate', 0xb342f8].
struct Unk_SortedIndexArraySet
{
    static const int32_t kNumBuckets = 16;
    static const int64_t kBucketSize = 0x4800000;

    void    Init(uint64_t base);
    int32_t GetBucket(uint64_t addr) const;
    bool    IsBelowBucketEnd(int32_t bucket, uint64_t addr) const;
    void    SortAll();
    void    Validate(int64_t expectedNum);
    void    Add(uint64_t index, uint64_t value, uint64_t addr);
    void    Remove(uint64_t index, uint64_t value, uint64_t addr);
    int32_t sub_0b34470(uint64_t maxSize, uint64_t addr, uint64_t* pIndex, int32_t* pBucket, int32_t startBucket);
    int32_t sub_0b34540(uint64_t maxSize, uint64_t addr, int32_t count, uint64_t* pIndex, int32_t* pBucket);

    Unk_SortedIndexArray m_arrays[kNumBuckets];   // +0x0000000
    uint64_t             m_base;                  // +0x1000180 [V 0xb33e00]
};

// @func 0x00b33e00
void Unk_SortedIndexArraySet::Init(uint64_t base)
{
    m_base = base;
    for (int32_t i = 0; i < kNumBuckets; i++)
        m_arrays[i].Clear();
}

// @func 0x00b34090
int32_t Unk_SortedIndexArraySet::GetBucket(uint64_t addr) const
{
    int64_t offset = (int64_t)(addr - m_base);
    if (offset < 0)
        return -1;
    int32_t bucket = (int32_t)(offset / kBucketSize);
    if ((uint32_t)bucket > 15)
        return -1;
    return bucket;
}

// @func 0x00b340d0
bool Unk_SortedIndexArraySet::IsBelowBucketEnd(int32_t bucket, uint64_t addr) const
{
    return m_base + (int64_t)(bucket + 1) * kBucketSize - 1 >= addr;
}

// @func 0x00b340f0
void Unk_SortedIndexArraySet::SortAll()
{
    for (int32_t i = 0; i < kNumBuckets; i++)
        m_arrays[i].Sort();
}

// @func 0x00b341c0
// [N assert function 'Validate', 'sum == expectedNum'] Validates every array (inlined) and checks
// the total number of sorted elements.
void Unk_SortedIndexArraySet::Validate(int64_t expectedNum)
{
    int32_t sum = 0;
    for (int64_t b = 0; b < kNumBuckets; b++) {
        m_arrays[b].Validate();
        sum += m_arrays[b].m_numSortedElems;
    }
    RECON_ASSERT(sum == expectedNum, "sum == expectedNum", SORTED_INDEX_ARRAY_FILE, "Validate", 0x157);
}

// @func 0x00b34330
void Unk_SortedIndexArraySet::Add(uint64_t index, uint64_t value, uint64_t addr)
{
    int32_t bucket = GetBucket(addr);
    if (bucket != -1)
        m_arrays[bucket].Add(index, value);
}

// @func 0x00b34420
void Unk_SortedIndexArraySet::Remove(uint64_t index, uint64_t value, uint64_t addr)
{
    int32_t bucket = GetBucket(addr);
    if (bucket != -1)
        m_arrays[bucket].Remove(index, value);
}

// @func 0x00b34470
// Searches the buckets from startBucket down to 0 (stopping at the first bucket that ends below
// addr) with FindFirstBiggestUnder; stores the bucket (or -1) and returns the position (or -1).
int32_t Unk_SortedIndexArraySet::sub_0b34470(uint64_t maxSize, uint64_t addr, uint64_t* pIndex,
                                             int32_t* pBucket, int32_t startBucket)
{
    *pIndex = (uint64_t)-1;
    for (int32_t b = startBucket; b >= 0; b--) {
        if (!IsBelowBucketEnd(b, addr))
            break;
        int32_t r = m_arrays[b].FindFirstBiggestUnder(maxSize, pIndex);
        if (r != -1) {
            *pBucket = b;
            return r;
        }
    }
    *pBucket = -1;
    return -1;
}

// @func 0x00b34540
// First the backward search over the first count elements of bucket *pBucket, then the buckets
// below it as in sub_0b34470.
int32_t Unk_SortedIndexArraySet::sub_0b34540(uint64_t maxSize, uint64_t addr, int32_t count, uint64_t* pIndex,
                                             int32_t* pBucket)
{
    *pIndex = (uint64_t)-1;
    int32_t bucket = *pBucket;
    int32_t r = m_arrays[bucket].sub_0b33cc0(maxSize, count, pIndex);
    if (r != -1)
        return r;
    *pIndex = (uint64_t)-1;
    for (int32_t b = bucket - 1; b >= 0; b--) {
        if (!IsBelowBucketEnd(b, addr))
            break;
        r = m_arrays[b].FindFirstBiggestUnder(maxSize, pIndex);
        if (r != -1) {
            *pBucket = b;
            return r;
        }
    }
    *pBucket = -1;
    return -1;
}

// ===========================================================================================
// Object pools (FILE-LOCAL view)
// ===========================================================================================

// Used/free mask of a pool [N 'm_mask.IsBitSet(idx)'], 0x20 bytes at pool +0x50.
struct Unk_NdgiPoolMask
{
    uint64_t* m_pBits;       // +0x00 [V]
    uint32_t  m_numWords;    // +0x08 [V]
    uint64_t  m_numBits;     // +0x10 [V]
    uint64_t  m_allocSize;   // +0x18 bytes allocated for m_pBits [V 0xb35904]

    bool IsBitSet(uint64_t idx) const { return (m_pBits[idx >> 6] >> (idx & 63)) & 1; }

    // Lowest clear bit at or after start (start == 0 scans from word 0); ~0 when full.
    NDGI_INLINE uint64_t FindFirstClearBit(uint64_t start) const
    {
        uint64_t w;
        if (start != 0) {
            uint64_t prev = start - 1;
            uint64_t bit = 1ULL << (prev & 63);
            w = prev >> 6;
            uint64_t x = (bit - 1) | bit | m_pBits[w];
            x = ~x & (x + 1);
            if (x != 0)
                return (prev | 63) - __builtin_clzll(x);
            for (w = w + 1; w < m_numWords; w++) {
                x = m_pBits[w];
                x = ~x & (x + 1);
                if (x != 0)
                    return ((w << 6) | 63) - __builtin_clzll(x);
            }
            return (uint64_t)-1;
        }
        for (w = 0; w < m_numWords; w++) {
            uint64_t x = m_pBits[w];
            x = ~x & (x + 1);
            if (x != 0)
                return ((w << 6) | 63) - __builtin_clzll(x);
        }
        return (uint64_t)-1;
    }
};

// One pool, 0x80 bytes [V stride in 0xb34710 / 0xb34970].  Assert texts name 'm_paData',
// 'IsValid(pData)', 'm_mask.IsBitSet(idx)' and the functions Initialize, Allocate, Add, Free.
template <typename T>
struct Unk_NdgiPool
{
    Unk_SpinLock             m_lock;       // +0x00 [V]
    T*                       m_paData;     // +0x20 [N]
    void*                    m_28;         // +0x28 mask storage [V 0xb358ed]
    uint64_t                 m_hint;       // +0x30 search start: last allocated / lowest freed index [V]
    uint64_t                 m_numUsed;    // +0x38 [V]
    uint64_t                 m_maxUsed;    // +0x40 high-water mark [V]
    uint64_t                 m_capacity;   // +0x48 [V]
    Unk_NdgiPoolMask         m_mask;       // +0x50 [N]
    Unk_SortedIndexArraySet* m_pTracker;   // +0x70 GPU-memory tracking, NULL unless enabled [V]
    uint8_t                  pad_78[8];

    Unk_NdgiPool()
    {
        __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
        m_lock.field_10 = 0;
        m_paData = NULL;
        m_numUsed = 0;
        // Each pool's entire 0x20-byte mask, including +0x0c, is reset.
        __builtin_memset(&m_mask, 0, sizeof(m_mask));
    }

    void Lock() { Unk_SpinLockAcquire(&m_lock.m_word); }
    void Unlock() { Unk_SpinLockRelease(&m_lock.m_word); }
    bool IsValid(const T* pData) const { return m_paData <= pData && pData < m_paData + m_capacity; }

    int32_t GetNumUsed()
    {
        Lock();
        int32_t n = (int32_t)m_numUsed;
        Unlock();
        return n;
    }

    // Line 0x139 [N 'Initialize'].
    NDGI_INLINE void Initialize(uint64_t count, bool bTrackMemory)
    {
        m_capacity = count;
        Unk_AllocContext ctx;
        ctx.field_00 = 0x2e;
        m_paData = new (&ctx, 0x40) T[count];
        RECON_ASSERT(m_paData, "m_paData", NDGI_DEVICE_FILE, "Initialize", 0x139);
        memset(m_paData, 0, count * sizeof(T));

        Unk_AllocContext maskCtx;
        maskCtx.field_00 = 0x2e;
        uint32_t allocSize = (uint32_t)(count + 63) & ~63u;   // INFERRED: bytes; 8x what the bits need
        void* pMask = sub_0c812c0(allocSize, &maskCtx, 0x40);
        uint32_t numWords = (uint32_t)((count + 63) >> 6);
        m_28 = pMask;
        m_mask.m_numBits = count;
        m_mask.m_numWords = numWords;
        m_mask.m_pBits = (uint64_t*)pMask;
        m_mask.m_allocSize = allocSize;
        memset(pMask, 0, (uint64_t)numWords * 8);

        m_hint = 0;
        m_numUsed = 0;
        m_maxUsed = 0;
        __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
        m_pTracker = NULL;
        if (bTrackMemory) {
            Unk_AllocContext trackCtx;
            trackCtx.field_00 = 0x2e;
            Unk_SortedIndexArraySet* pTracker =
                (Unk_SortedIndexArraySet*)sub_0c81270(sizeof(Unk_SortedIndexArraySet), &trackCtx, 0x10);
            // Only the arrays are cleared, not m_base, which Init sets [V 0xb35955: 0x1000180 bytes].
            memset(pTracker, 0, 0x1000180);
            m_pTracker = pTracker;
            pTracker->Init(g_19b3a50);
        }
    }

    // Marks the first free slot used; ~0 when the pool is full.  Caller holds the lock.
    NDGI_INLINE uint64_t TakeSlot()
    {
        uint64_t idx = m_mask.FindFirstClearBit(m_hint);
        if (idx == (uint64_t)-1)
            return idx;
        m_mask.m_pBits[idx >> 6] |= 1ULL << (idx & 63);
        uint64_t n = ++m_numUsed;
        m_hint = idx;
        if (n > m_maxUsed)
            m_maxUsed = n;
        return idx;
    }

    // Line 0x150 [N 'Allocate']: a zeroed element.
    NDGI_INLINE T* Allocate()
    {
        RECON_ASSERT(m_paData, "m_paData", NDGI_DEVICE_FILE, "Allocate", 0x150);
        Lock();
        uint64_t idx = TakeSlot();
        if (idx == (uint64_t)-1) {
            Unlock();
            RECON_TRAP();   // full pool: bare trap, no handler call [V 0xb3687f]
            return NULL;
        }
        Unlock();
        memset(&m_paData[idx], 0, sizeof(T));
        return &m_paData[idx];
    }

    // Line 0x169 [N 'Add']: a copy of *pData.
    NDGI_INLINE T* Add(const T* pData)
    {
        RECON_ASSERT(m_paData, "m_paData", NDGI_DEVICE_FILE, "Add", 0x169);
        Lock();
        uint64_t idx = TakeSlot();
        if (idx == (uint64_t)-1) {
            Unlock();
            RECON_TRAP();
            return NULL;
        }
        m_paData[idx] = *pData;
        Unlock();
        return &m_paData[idx];
    }

    // Line 0x183 [N 'Add']: a copy of *pData, recorded in the tracker under (slot, size) at addr.
    NDGI_INLINE T* Add(const T* pData, uint32_t size, uint64_t addr)
    {
        RECON_ASSERT(m_paData, "m_paData", NDGI_DEVICE_FILE, "Add", 0x183);
        Lock();
        uint64_t idx = TakeSlot();
        if (idx == (uint64_t)-1) {
            Unlock();
            RECON_TRAP();
            return NULL;
        }
        m_paData[idx] = *pData;
        if (m_pTracker)
            m_pTracker->Add((uint32_t)idx, size, addr);
        Unlock();
        return &m_paData[idx];
    }

    // Lines 0x1a0 / 0x1a5 [N 'Free'].
    NDGI_INLINE void Free(T* pData)
    {
        RECON_ASSERT(IsValid(pData), "IsValid(pData)", NDGI_DEVICE_FILE, "Free", 0x1a0);
        Lock();
        uint64_t idx = pData - m_paData;
        RECON_ASSERT(m_mask.IsBitSet(idx), "m_mask.IsBitSet(idx)", NDGI_DEVICE_FILE, "Free", 0x1a5);
        m_mask.m_pBits[idx >> 6] &= ~(1ULL << (idx & 63));
        m_numUsed--;
        if (idx < m_hint)
            m_hint = idx;
        memset(&m_paData[idx], 0, sizeof(T));
        Unlock();
    }

    // Lines 0x1b1 / 0x1b6 [N 'Free'], with tracking.
    NDGI_INLINE void Free(T* pData, uint64_t size, uint64_t addr)
    {
        RECON_ASSERT(IsValid(pData), "IsValid(pData)", NDGI_DEVICE_FILE, "Free", 0x1b1);
        Lock();
        uint64_t idx = pData - m_paData;
        RECON_ASSERT(m_mask.IsBitSet(idx), "m_mask.IsBitSet(idx)", NDGI_DEVICE_FILE, "Free", 0x1b6);
        m_mask.m_pBits[idx >> 6] &= ~(1ULL << (idx & 63));
        m_numUsed--;
        if (idx < m_hint)
            m_hint = idx;
        memset(&m_paData[idx], 0, sizeof(T));
        if (m_pTracker)
            m_pTracker->Remove((uint32_t)idx, size, addr);
        Unlock();
    }
};

// ---- pool element types (FILE-LOCAL; sizes from the pool strides, roles from the print names) --

// 'Buffer', 0x30 bytes.  +0x00 starts with a Gnm buffer descriptor: the base address is
// dword 0 | (dword 1 & 0xfff) << 32 [V 0xb36ccd].
struct Unk_NdgiBufferObj
{
    uint32_t m_00;
    uint32_t m_04;
    uint32_t m_08[5];
    uint32_t m_1c_lo : 31;
    uint32_t m_1c_bit31 : 1;   // cleared by the constructor [V 0xb35850]
    uint32_t m_20;             // memory context id of the buffer memory [V 0xb36cf3]
    uint64_t m_28;             // (+0x24 is padding: never copied [V 0xb36aab])

    Unk_NdgiBufferObj() : m_1c_bit31(0), m_20(0) {}
    // Q14: high word first in the OR, masked after widening [V 0xb36cd3].
    uint64_t GetBaseAddress() const { return (((uint64_t)m_04 & 0xfff) << 32) | (uint64_t)m_00; }
};

// 'Texture2d', 0x50 bytes.  +0x00 Gnm texture descriptor (sub_0e08a60 reads it).
struct Unk_NdgiTexture2dObj
{
    uint32_t m_00[12];
    uint32_t m_30;             // cleared by the constructor [V 0xb35c70]
    uint32_t m_34;             // size recorded by the tracker [V 0xb36034]
    uint32_t m_38[6];

    Unk_NdgiTexture2dObj() : m_30(0) {}
};

// 'Texture3d', 0x40 bytes.
struct Unk_NdgiTexture3dObj
{
    uint32_t m_00[12];
    uint32_t m_30;             // cleared by the constructor [V 0xb34f80]
    uint32_t m_34[3];

    Unk_NdgiTexture3dObj() : m_30(0) {}
};

// The other element types: only their sizes are known here [V 0xb34f10 allocation sizes].
struct Unk_NdgiBufferSharp { uint32_t m[4]; };
struct Unk_NdgiResourceViewObj { uint32_t m_00; uint32_t m_04; union { uint64_t m_08; const Unk_NdgiBufferSharp* u_pBuffer; }; };   // 'Resource Views', 0x10 [V 0xb38a65]
struct Unk_NdgiInputLayoutObj { uint64_t m_00; uint64_t m_08; };    // 'Input Layout', 0x10
struct Unk_NdgiBlendStateObj { uint64_t m_00; };                    // 'Blend State', 8
struct Unk_NdgiDepthStencilObj { uint64_t m_00; uint64_t m_08; };   // 'Depth/Stencil', 0x10
struct Unk_NdgiRasterizerObj { uint64_t m_00; };                    // 'Rasterizer State', 8
struct Unk_NdgiSamplerObj { uint64_t m_00; uint64_t m_08; };        // 'Sampler State', 0x10
struct Unk_NdgiStringObj                                            // 'Strings', 0x10, zeroed by the constructor
{
    uint64_t m_00;
    uint64_t m_08;
    Unk_NdgiStringObj() : m_00(0), m_08(0) {}
};

// The pool set g_1961d20 (0x10530 bytes).  Pool order and names from the statistics print
// 0xb34970.
struct Unk_NdgiDevicePools
{
    Unk_NdgiDevicePools();
    void* sub_0b34f10(uint32_t a);
    void  sub_0b34970();

    Unk_NdgiPool<Unk_NdgiBufferObj>       m_buffers;        // +0x000 'Buffer'
    Unk_NdgiPool<Unk_NdgiTexture2dObj>    m_textures2d;     // +0x080 'Texture2d'
    Unk_NdgiPool<Unk_NdgiTexture3dObj>    m_textures3d;     // +0x100 'Texture3d'
    Unk_NdgiPool<Unk_NdgiResourceViewObj> m_views;          // +0x180 'Resource Views'
    Unk_NdgiPool<Unk_NdgiInputLayoutObj>  m_inputLayouts;   // +0x200 'Input Layout'
    Unk_NdgiPool<Unk_NdgiBlendStateObj>   m_blendStates;    // +0x280 'Blend State'
    Unk_NdgiPool<Unk_NdgiDepthStencilObj> m_depthStencils;  // +0x300 'Depth/Stencil'
    Unk_NdgiPool<Unk_NdgiRasterizerObj>   m_rasterizers;    // +0x380 'Rasterizer State'
    Unk_NdgiPool<Unk_NdgiSamplerObj>      m_samplers;       // +0x400 'Sampler State'
    Unk_SpinLock                          m_480;            // +0x480 [V 0xb348e3]; user UNRESOLVED
    Unk_NdgiPool<Unk_NdgiStringObj>       m_strings;        // +0x4a0 'Strings'
    uint64_t                              m_520[0x2000];    // +0x520 cleared by the constructor; role UNRESOLVED
    uint32_t                              m_10520;          // +0x10520
    uint32_t                              m_10524;          // +0x10524 0x9e3779b1 (golden-ratio hash constant)
    uint32_t                              m_10528;          // +0x10528 0x811c9dc5 (FNV-1a offset basis)
    uint32_t                              m_1052c;          // +0x1052c
};

// ===========================================================================================
// ndgi-orbis-mem-allocator.h (inlined header; FILE-LOCAL view, o55-ndgi-1)
// ===========================================================================================
// Evidence: the asserts of the Free slot 0xb440c0 name '.\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h',
// function 'Free', with the expressions 'ptr >= m_start && ptr < m_start + m_numPages * kPageSize'
// (line 0x1ca) and 'm_pageUsed.IsBitRangeAllSet(index, last)' (line 0x1d2).
// A page allocator derived from the corelib allocator base (vt_14f44d8), instantiated twice:
//   * g_19b3a00, vtable vt_14f07f0 (slots at 0x14f07f0), kPageSize 0x4000 [V shl 0xe];
//   * g_19b8770, vtable vt_14f08e0 (slots at 0x14f08e0), kPageSize 0x100 [V shl 8].
// Both are constructed by the static initialiser 0xb48ed0 (base constructor with a NULL name,
// +0x50 and +0x74 cleared, then a page bit set at +0x520 of 0x4850 / 0x80080 bytes cleared).
// Slots +0x40 (0xb44070) and +0x70 (0xb44470) are the same function in both vtables, so they are
// INFERRED to be inline virtuals of a non-template base class; every other slot is per instance.
// The template parameter stands for kPageSize [N]; the other template arguments of the original
// (the page counts behind the different bit-set sizes) are UNRESOLVED.

class Unk_NdgiMemAllocatorBase : public Unk_Allocator_14f44d8
{
public:
    NDGI_INLINE Unk_NdgiMemAllocatorBase() : Unk_Allocator_14f44d8(NULL) {}   // [V 0xb48ee1 NULL name]

    // @func 0x00b44070 sym=_ZN24Unk_NdgiMemAllocatorBase5vf_40Ev
    // vtable +0x40 of both instances: empty.
    virtual void vf_40() {}

    // @func 0x00b44470 sym=_ZN24Unk_NdgiMemAllocatorBase5vf_70EPv
    // vtable +0x70 of both instances: forwards to vf_68 (virtual call).
    virtual bool vf_70(void* p) { return vf_68(p); }
};

// --- render-89 (port of render-33's work): delayed-clear entry and bit arrays used by the class ---
// One delayed clear, 0x18 bytes [V stride 0xb48e64].  m_08 is the moved object, whose byte +0x40
// bit 0 is set while it is queued [V 0xb48e9b, 0xb48cb7].  Roles of the page fields [I] from
// Free (0xb440c0): a free of m_00 drops the object, a free of m_10 also queues m_10 (m_14).
struct Unk_OrbisDelayedClear
{
    uint32_t m_00;   // +0x00 first page
    uint32_t m_04;   // +0x04 number of pages
    uint8_t* m_08;   // +0x08
    uint32_t m_10;   // +0x10 second page
    uint8_t  m_14;   // +0x14 clear the second range too
};

// render-33: the bit arrays of the allocator (inlined bit-array code; FILE-LOCAL view).  Only
// 'IsBitRangeAllSet' is named by the image (assert text 'm_pageUsed.IsBitRangeAllSet(index, last)');
// the other method names are INFERRED from what the inlined code computes.  "Not found" is ~0.
// The bit index of an isolated bit is computed as (word * 64 | 63) - lzcnt [V 0xb4418a].
template <uint64_t kWords>
struct Unk_OrbisBitArray
{
    uint64_t m_words[kWords];

    static uint64_t BitIndex(uint64_t word, uint64_t isolated)
    {
        return (word * 64 | 63) - __builtin_clzll(isolated);
    }
    bool IsBitSet(uint64_t i) const
    {
        return (m_words[i >> 6] >> (i & 63)) & 1;
    }
    uint64_t FindFirstClearBit() const
    {
        for (uint64_t w = 0; w < kWords; w++) {
            uint64_t v = m_words[w];
            uint64_t clear = ~v & (v + 1);
            if (clear)
                return BitIndex(w, clear);
        }
        return ~0ULL;
    }
    // First clear bit after i.  The word of i is read without a bounds check [V 0xb44820].
    uint64_t FindNextClearBit(uint64_t i) const
    {
        uint64_t w = i >> 6;
        uint64_t bit = 1ULL << (i & 63);
        uint64_t v = m_words[w] | bit | (bit - 1);
        uint64_t clear = ~v & (v + 1);
        if (clear)
            return (i | 63) - __builtin_clzll(clear);
        for (w = w + 1; w <= kWords - 1; w++) {
            v = m_words[w];
            clear = ~v & (v + 1);
            if (clear)
                return BitIndex(w, clear);
        }
        return ~0ULL;
    }
    // First set bit after i.
    uint64_t FindNextSetBit(uint64_t i) const
    {
        uint64_t w = i >> 6;
        uint64_t bit = 1ULL << (i & 63);
        uint64_t v = m_words[w] & ~(bit | (bit - 1));
        uint64_t set = v & -v;
        if (set)
            return (i | 63) - __builtin_clzll(set);
        for (w = w + 1; w <= kWords - 1; w++) {
            v = m_words[w];
            set = v & -v;
            if (set)
                return BitIndex(w, set);
        }
        return ~0ULL;
    }
    void SetBit(uint64_t i)
    {
        m_words[i >> 6] |= 1ULL << (i & 63);
    }
    void ClearBit(uint64_t i)
    {
        m_words[i >> 6] &= ~(1ULL << (i & 63));
    }
    // Mask of the bits first..last of word w (both clamped to 0..63) [V 0xb44270..0xb442c2].
    static uint64_t RangeMask(uint64_t first, uint64_t last, uint32_t w)
    {
        int64_t lo = (int64_t)first - (int64_t)w * 64;
        int64_t hi = (int64_t)last - (int64_t)w * 64;
        lo = lo < 0 ? 0 : (lo > 63 ? 63 : lo);
        hi = hi < 0 ? 0 : (hi > 63 ? 63 : hi);
        return (~0ULL << lo) & (~0ULL >> (63 - hi));
    }
    static uint32_t ClampWord(uint64_t i)
    {
        uint32_t w = (uint32_t)(i >> 6);
        return w >= kWords - 1 ? (uint32_t)(kWords - 1) : w;
    }
    // [N 'IsBitRangeAllSet'] Bits first..last inclusive; word indices clamped to the array.
    bool IsBitRangeAllSet(uint64_t first, uint64_t last) const
    {
        uint32_t wLast = ClampWord(last);
        for (uint32_t w = ClampWord(first); w <= wLast; w++) {
            uint64_t mask = RangeMask(first, last, w);
            if ((m_words[w] & mask) != mask)
                return false;
        }
        return true;
    }
    bool IsBitRangeAllClear(uint64_t first, uint64_t last) const
    {
        uint32_t wLast = ClampWord(last);
        for (uint32_t w = ClampWord(first); w <= wLast; w++) {
            uint64_t mask = RangeMask(first, last, w);
            if ((~m_words[w] & mask) != mask)
                return false;
        }
        return true;
    }
    void SetBitRange(uint64_t first, uint64_t last)
    {
        uint32_t wLast = ClampWord(last);
        for (uint32_t w = ClampWord(first); w <= wLast; w++)
            m_words[w] |= RangeMask(first, last, w);
    }
    void ClearBitRange(uint64_t first, uint64_t last)
    {
        uint32_t wLast = ClampWord(last);
        for (uint32_t w = ClampWord(first); w <= wLast; w++)
            m_words[w] &= ~RangeMask(first, last, w);
    }
};

// Hierarchical array (render-33): one bit per page (m_bits) and two bits per block of
// 1 << kBlockShift pages: m_any, set while any page of the block is set, and m_summary, set while
// all of them are (0xb44a40 / 0xb45740 keep both; AllocateImp searches m_summary for a block with a
// clear page).  INFERRED: that m_any (+0x520) belongs to m_pageUsed; the sizes fill the cleared
// block exactly (see the allocator layout).
template <uint64_t kSummaryWords, uint64_t kWords, uint32_t kBlockShift>
struct Unk_OrbisHierBitArray
{
    Unk_OrbisBitArray<kSummaryWords> m_any;       // +0x00
    Unk_OrbisBitArray<kSummaryWords> m_summary;   // +0x28 / +0x40
    Unk_OrbisBitArray<kWords>        m_bits;      // +0x50 / +0x80

    // Recomputes the summary bit of one block [V 0xb4520a..0xb45323].
    void UpdateFullBit(uint32_t block)
    {
        uint64_t first = (uint64_t)block << kBlockShift;
        if (m_bits.IsBitRangeAllSet(first, first + (1ULL << kBlockShift) - 1))
            m_summary.SetBit(block);
        else
            m_summary.ClearBit(block);
    }
    // Recomputes the any-set bit of one block [V 0xb45df3..0xb45ed2].
    void UpdateAnyBit(uint32_t block)
    {
        uint64_t first = (uint64_t)block << kBlockShift;
        if (m_bits.IsBitRangeAllClear(first, first + (1ULL << kBlockShift) - 1))
            m_any.ClearBit(block);
        else
            m_any.SetBit(block);
    }
};

// --- end of the render-89 types ---

template <uint32_t kPageSize>
class Unk_NdgiMemAllocator : public Unk_NdgiMemAllocatorBase
{
public:
    // @func 0x00b34670 sym=_ZN20Unk_NdgiMemAllocatorILj16384EED2Ev
    // @func 0x00b34680 sym=_ZN20Unk_NdgiMemAllocatorILj256EED2Ev
    // @func 0x00b44040 sym=_ZN20Unk_NdgiMemAllocatorILj16384EED0Ev
    // @func 0x00b46660 sym=_ZN20Unk_NdgiMemAllocatorILj256EED0Ev
    // Destructor: only the base destructor (tail call sub_0c7e2e0); the 0xb3467x copies are the
    // ones registered with __cxa_atexit by 0xb48ed0.  Deleting destructors (D0): base destructor,
    // then operator delete.
    virtual ~Unk_NdgiMemAllocator() {}

    // Constructor, only inlined in the static initialiser 0xb48ed0 (render-89).  +0x60..+0x73 and
    // the delayed-clear entries are not cleared.
    NDGI_INLINE Unk_NdgiMemAllocator()
        : m_start(NULL), m_numPages(0), m_delayClearIndex(0), m_numDelayedClears()
    {
        memset(&m_pageUsed, 0, sizeof(m_pageUsed) + sizeof(m_2970));
    }

    // @func 0x00b44060 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE5vf_38Ebm
    // @func 0x00b46680 sym=_ZN20Unk_NdgiMemAllocatorILj256EE5vf_38Ebm
    // vtable +0x38: empty.
    virtual void vf_38(bool a1, U64 a2) {}

    // @func 0x00b44080 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE5vf_48EjjPKciS2_
    // @func 0x00b46690 sym=_ZN20Unk_NdgiMemAllocatorILj256EE5vf_48EjjPKciS2_
    // vtable +0x48 (allocate): Allocate with the last argument false.
    virtual void* vf_48(U32 size, U32 align, const char* file, int line, const char* func)
    {
        return Allocate(size, align, file, line, func, false);
    }

    // @func 0x00b440a0 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE5vf_50EjjPKciS2_
    // @func 0x00b466b0 sym=_ZN20Unk_NdgiMemAllocatorILj256EE5vf_50EjjPKciS2_
    // vtable +0x50: Allocate with the last argument true.
    // UNRESOLVED: allocator-pool.h declares the base slot as `void vf_50()` (the base body
    // 0xa5c0 returns 0); with that declaration this cannot be an override, so here it is a new
    // virtual with the allocate parameters (the vtable layout of this view is therefore not the
    // original's).
    virtual void* vf_50(U32 size, U32 align, const char* file, int line, const char* func)
    {
        return Allocate(size, align, file, line, func, true);
    }

    // vtable +0x58 (free): 0xb440c0 / 0xb466d0, defined at the end of the file (render-89).
    virtual void vf_58(void* p, const char* file, int line, const char* func);

    // @func 0x00b44460 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE5vf_60Ev
    // @func 0x00b46970 sym=_ZN20Unk_NdgiMemAllocatorILj256EE5vf_60Ev
    // vtable +0x60: initialised (has pages).
    virtual bool vf_60() { return m_numPages != 0; }

    // @func 0x00b44020 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE5vf_68EPv
    // @func 0x00b46980 sym=_ZN20Unk_NdgiMemAllocatorILj256EE5vf_68EPv
    // vtable +0x68: p is inside [m_start, m_start + m_numPages * kPageSize).
    virtual bool vf_68(void* p)
    {
        if ((char*)p < m_start)
            return false;
        return (char*)p < m_start + m_numPages * kPageSize;
    }

    // @func 0x00b44480 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE5vf_88Ev
    // @func 0x00b469a0 sym=_ZN20Unk_NdgiMemAllocatorILj256EE5vf_88Ev
    virtual void* vf_88() { return m_start; }

    // @func 0x00b44490 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE5vf_90Ev
    // @func 0x00b469b0 sym=_ZN20Unk_NdgiMemAllocatorILj256EE5vf_90Ev
    // vtable +0x90: total bytes (32-bit).
    virtual U32 vf_90() { return (U32)m_numPages * kPageSize; }

    // @func 0x00b346e0 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE5vf_98Ev
    // @func 0x00b469c0 sym=_ZN20Unk_NdgiMemAllocatorILj256EE5vf_98Ev
    // vtable +0x98: m_60 pages in bytes, read under the allocator lock.  sub_0b346a0 reads the
    // same value of g_19b3a00 as the free texture memory [I].
    virtual U32 vf_98()
    {
        sub_0c7e520();
        U32 bytes = (U32)m_60 * kPageSize;
        sub_0c7e5e0();
        return bytes;
    }

    // @func 0x00b444a0 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE5vf_a0Ev
    // @func 0x00b469f0 sym=_ZN20Unk_NdgiMemAllocatorILj256EE5vf_a0Ev
    // vtable +0xa0: m_68 pages in bytes (no lock).
    virtual U32 vf_a0() { return (U32)m_68 * kPageSize; }

    // @func 0x00b444b0 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE5vf_d0Ev
    // @func 0x00b46a00 sym=_ZN20Unk_NdgiMemAllocatorILj256EE5vf_d0Ev
    // vtable +0xd0: the same body as Unk_AllocatorPool_14f47b0::vf_d0.
    virtual void vf_d0()
    {
        if (field_08 != 0) {
            Unk_AllocatorField38* const p = field_38;
            if (p != NULL)
                p->vf_48();
        }
        field_08 = 0;
    }

    // Allocation over the page bit set (0xb444e0 / 0xb46a30), defined at the end of the file (render-89).  The last
    // argument is a byte on the stack [V 0xb444f1].
    void* Allocate(U32 size, U32 align, const char* file, int line, const char* func, bool b);

    char* m_start;      // +0x50 [N 'm_start'] [V 0xb44480]
    U64   m_numPages;   // +0x58 [N 'm_numPages'] [V 0xb44460]
    U64   m_60;         // +0x60 pages, read under the lock [V 0xb346ef]
    U64   m_68;         // +0x68 pages [V 0xb444a0]
    // render-89: the rest of the layout and the non-virtual members, defined at the end of the file.
    static const uint32_t kPageShift = kPageSize == 0x4000 ? 14 : 8;       // [V shifts] (INFERRED form)
    static const uint32_t kDelayQueueSize = 3;                             // [N, V 0xb48de0]
    static const uint32_t kMaxMoves = 0x10;                                // [N, V 0xb48e21]
    static const uint64_t kNumWords = kPageSize == 0x4000 ? 0x480 : 0x8000;   // [V clamps 0x47f / 0x7fff]
    static const uint64_t kSummaryWords = kPageSize == 0x4000 ? 5 : 8;        // [V 0xb4454e.., 0xb46aa9..]
    static const uint32_t kBlockShift = kPageSize == 0x4000 ? 8 : 12;         // pages per block, log2 [V 0xb44638, 0xb46be0]

    void sub_0b44a40(uint32_t page, uint32_t numPages);   // 0xb44a40 / 0xb46fe0: marks pages used
    void sub_0b45740(uint32_t page, uint32_t numPages);   // 0xb45740 / 0xb47ce0: marks pages free
    // render-87: 0xb3b3e0 / 0xb3bd00 [N assert function 'Initialize']; (memory, byte size) from the
    // caller 0xb3ae90 [V 0xb3b04d].
    void Initialize(void* pMemory, uint64_t size);
    void sub_0b48c00();                                   // runs the delayed clears (16 KB instance only)
    void DelayedClearPages(uint32_t page, uint32_t numPages, uint8_t* pObj, uint32_t otherPage);   // [N] 0xb48dc0

    uint8_t  m_70;                                  // +0x70 set by every page free [V 0xb45c9b]; tested by Compact [V 0xb39aa4]
    uint8_t  pad_71[3];
    uint32_t m_delayClearIndex;                     // +0x74 [N]
    uint32_t m_numDelayedClears[kDelayQueueSize];   // +0x78 [N]
    int64_t  m_88[kDelayQueueSize];                 // +0x88 frame number of each queue [V 0xb48eab]
    Unk_OrbisDelayedClear m_a0[kDelayQueueSize][kMaxMoves];   // +0xa0
    // +0x520: the page bit arrays, cleared by the constructor (0x4850 / 0x80080 bytes [V 0xb48f01,
    // 0xb48f64]); the sizes of the two arrays add up to that.  Bits at +0x570 / +0x5a0.
    Unk_OrbisHierBitArray<kSummaryWords, kNumWords, kBlockShift> m_pageUsed;   // +0x520 [N]
    // Set on every page of an allocation except its last [I from Free, which takes the first clear
    // bit after the freed page as the last page].
    Unk_OrbisBitArray<kNumWords> m_2970;            // +0x2970 / +0x405a0
};

template class Unk_NdgiMemAllocator<0x4000>;
template class Unk_NdgiMemAllocator<0x100>;

// @func 0x00b346a0
// Free texture memory in bytes (callers in texture-mgr.cpp): the 16 KB page count at +0x60 of the
// allocator g_19b3a00, masked to 18 bits, read under its lock.
// INFERRED: g_19b3a00 is (derived from) Unk_Allocator_14f44d8; the lock helpers are its members.
int64_t sub_0b346a0(void)
{
    Unk_Allocator_14f44d8* alloc = (Unk_Allocator_14f44d8*)(void*)g_19b3a00;
    alloc->sub_0c7e520();
    const uint64_t pages = *(const uint64_t*)(g_19b3a00 + 0x60);
    alloc->sub_0c7e5e0();
    return (int64_t)((pages & 0x3ffff) << 14);
}

// @func 0x00b34710
// Constructor, called by the static initialiser 0xb2dee0 (TU 1311).  m_pTracker is not cleared.
Unk_NdgiDevicePools::Unk_NdgiDevicePools()
{
    __sync_lock_test_and_set(&m_480.m_word, (int64_t)0);
    m_480.field_10 = 0;
    m_1052c = 0;
    for (int32_t i = 0; i < 0x2000; i++)
        m_520[i] = 0;
    m_10520 = 0;
    m_10524 = 0x9e3779b1;
    m_10528 = 0x811c9dc5;
}

// @func 0x00b34970
// Prints "used/capacity objects (max)" for every pool on message channel 2.
void Unk_NdgiDevicePools::sub_0b34970()
{
    static const char kFormat[] = "%-16s: %6d/%6d objects (max %6d)\n";
    int32_t n;
    n = m_textures2d.GetNumUsed();
    sub_0c84610(2);
    sub_0c84640(kFormat, "Texture2d", n, m_textures2d.m_capacity, m_textures2d.m_maxUsed);
    n = m_textures3d.GetNumUsed();
    sub_0c84610(2);
    sub_0c84640(kFormat, "Texture3d", n, m_textures3d.m_capacity, m_textures3d.m_maxUsed);
    n = m_buffers.GetNumUsed();
    sub_0c84610(2);
    sub_0c84640(kFormat, "Buffer", n, m_buffers.m_capacity, m_buffers.m_maxUsed);
    n = m_views.GetNumUsed();
    sub_0c84610(2);
    sub_0c84640(kFormat, "Resource Views", n, m_views.m_capacity, m_views.m_maxUsed);
    n = m_inputLayouts.GetNumUsed();
    sub_0c84610(2);
    sub_0c84640(kFormat, "Input Layout", n, m_inputLayouts.m_capacity, m_inputLayouts.m_maxUsed);
    n = m_blendStates.GetNumUsed();
    sub_0c84610(2);
    sub_0c84640(kFormat, "Blend State", n, m_blendStates.m_capacity, m_blendStates.m_maxUsed);
    n = m_depthStencils.GetNumUsed();
    sub_0c84610(2);
    sub_0c84640(kFormat, "Depth/Stencil", n, m_depthStencils.m_capacity, m_depthStencils.m_maxUsed);
    n = m_rasterizers.GetNumUsed();
    sub_0c84610(2);
    sub_0c84640(kFormat, "Rasterizer State", n, m_rasterizers.m_capacity, m_rasterizers.m_maxUsed);
    n = m_samplers.GetNumUsed();
    sub_0c84610(2);
    sub_0c84640(kFormat, "Sampler State", n, m_samplers.m_capacity, m_samplers.m_maxUsed);
    n = m_strings.GetNumUsed();
    sub_0c84610(2);
    sub_0c84640(kFormat, "Strings", n, m_strings.m_capacity, m_strings.m_maxUsed);
}

template <typename T>
static inline T* Ndgi_AllocateOrbisObject(uint32_t a);
struct Unk_NdgiObj1;

// @func 0x00b357f0
void sub_0b357f0(Unk_NdgiPool<Unk_NdgiBufferObj>* pPool, uint64_t count, bool bTrackMemory)
{
    pPool->Initialize(count, bTrackMemory);
}

// @func 0x00b35c10
void sub_0b35c10(Unk_NdgiPool<Unk_NdgiTexture2dObj>* pPool, uint64_t count, bool bTrackMemory)
{
    pPool->Initialize(count, bTrackMemory);
}

// @func 0x00b34f10
// Sizes every pool (only Texture2d tracks GPU memory) and returns a 1-byte object from
// AllocateOrbisObject.  UNRESOLVED: what the returned object and the argument are for.
void* Unk_NdgiDevicePools::sub_0b34f10(uint32_t a)
{
    sub_0b357f0(&m_buffers, 0x30000, false);
    sub_0b35c10(&m_textures2d, 0x4000, true);
    m_textures3d.Initialize(0x100, false);
    m_inputLayouts.Initialize(0x2000, false);
    m_views.Initialize(0x20000, false);
    m_blendStates.Initialize(0x400, false);
    m_depthStencils.Initialize(0x400, false);
    m_rasterizers.Initialize(0x400, false);
    m_samplers.Initialize(0x400, false);
    m_strings.Initialize(0x2000, false);
    return Ndgi_AllocateOrbisObject<Unk_NdgiObj1>(a);   // the 1-byte object of sub_0b387b0
}

// ---- Texture2d ------------------------------------------------------------------------------

// @func 0x00b36100
Unk_NdgiTexture2dObj* sub_0b36100(Unk_NdgiPool<Unk_NdgiTexture2dObj>* pPool, const Unk_NdgiTexture2dObj* pData,
                                  uint32_t size, uint64_t addr)
{
    return pPool->Add(pData, size, addr);
}

// @func 0x00b36470
void sub_0b36470(Unk_NdgiPool<Unk_NdgiTexture2dObj>* pPool, Unk_NdgiTexture2dObj* pData, uint64_t size,
                 uint64_t addr)
{
    pPool->Free(pData, size, addr);
}

// @func 0x00b36020
// [N assert function 'AddTextureMap2d'] Pooled: a tracked copy in the Texture2d pool; otherwise a
// separate heap copy (context 0x44).
Unk_NdgiTexture2dObj* AddTextureMap2d(Unk_NdgiDevicePools* pPools, const Unk_NdgiTexture2dObj* pDesc,
                                      uint32_t bPooled)
{
    if (bPooled) {
        uint32_t size = pDesc->m_34;
        return sub_0b36100(&pPools->m_textures2d, pDesc, size, (uint64_t)sub_0e08a60(pDesc) << 8);
    }
    Unk_AllocContext ctx;
    ctx.field_00 = 0x44;
    Unk_NdgiTexture2dObj* ret = (Unk_NdgiTexture2dObj*)sub_0c81270(sizeof(Unk_NdgiTexture2dObj), &ctx, 0x10);
    ret->m_30 = 0;   // the inlined constructor runs before the NULL test [V 0xb3607f]
    RECON_ASSERT(ret, "ret", NDGI_DEVICE_FILE, "AddTextureMap2d", 0x1ff);
    *ret = *pDesc;
    return ret;
}

// @func 0x00b36400
// Frees a pooled Texture2d (objects outside the pool are ignored).
void sub_0b36400(Unk_NdgiDevicePools* pPools, Unk_NdgiTexture2dObj* pTex)
{
    if (pPools->m_textures2d.IsValid(pTex)) {
        uint32_t size = pTex->m_34;
        sub_0b36470(&pPools->m_textures2d, pTex, size, (uint64_t)sub_0e08a60(pTex) << 8);
    }
}

// ---- Texture3d ------------------------------------------------------------------------------

// @func 0x00b366d0
Unk_NdgiTexture3dObj* sub_0b366d0(Unk_NdgiPool<Unk_NdgiTexture3dObj>* pPool)
{
    return pPool->Allocate();
}

// @func 0x00b368c0
void sub_0b368c0(Unk_NdgiPool<Unk_NdgiTexture3dObj>* pPool, Unk_NdgiTexture3dObj* pData)
{
    pPool->Free(pData);
}

// @func 0x00b36650
// [N assert function 'AllocateTextureMap3d'] Pooled: a zeroed pool element; otherwise a heap
// object (context 0x44) that is not cleared.
Unk_NdgiTexture3dObj* AllocateTextureMap3d(Unk_NdgiDevicePools* pPools, uint32_t bPooled)
{
    if (bPooled)
        return sub_0b366d0(&pPools->m_textures3d);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x44;
    Unk_NdgiTexture3dObj* ret = (Unk_NdgiTexture3dObj*)sub_0c81270(sizeof(Unk_NdgiTexture3dObj), &ctx, 0x10);
    ret->m_30 = 0;   // inlined constructor before the NULL test [V 0xb36683]
    RECON_ASSERT(ret, "ret", NDGI_DEVICE_FILE, "AllocateTextureMap3d", 0x229);
    return ret;
}

// @func 0x00b36890
void sub_0b36890(Unk_NdgiDevicePools* pPools, Unk_NdgiTexture3dObj* pTex)
{
    if (pPools->m_textures3d.IsValid(pTex))
        sub_0b368c0(&pPools->m_textures3d, pTex);
}

// ---- Buffer ---------------------------------------------------------------------------------

// @func 0x00b36ad0
Unk_NdgiBufferObj* sub_0b36ad0(Unk_NdgiPool<Unk_NdgiBufferObj>* pPool, const Unk_NdgiBufferObj* pData)
{
    return pPool->Add(pData);
}

// @func 0x00b36a20
// [N assert function 'AddBuffer'] The buffer pool is the first member of the pool set, so the
// pooled path passes the set pointer straight on.
Unk_NdgiBufferObj* AddBuffer(Unk_NdgiDevicePools* pPools, const Unk_NdgiBufferObj* pDesc, uint32_t bPooled)
{
    if (bPooled)
        return sub_0b36ad0(&pPools->m_buffers, pDesc);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x44;
    Unk_NdgiBufferObj* ret = (Unk_NdgiBufferObj*)sub_0c81270(sizeof(Unk_NdgiBufferObj), &ctx, 0x10);
    ret->m_1c_bit31 = 0;   // inlined constructor before the NULL test [V 0xb36a5f]
    ret->m_20 = 0;
    RECON_ASSERT(ret, "ret", NDGI_DEVICE_FILE, "AddBuffer", 0x251);
    *ret = *pDesc;
    return ret;
}

void sub_0b36d20(Unk_NdgiPool<Unk_NdgiBufferObj>* pPool, Unk_NdgiBufferObj* pData);

// @func 0x00b36ca0
// Frees a pooled buffer: its memory first (under its memory context), then the pool slot.
void sub_0b36ca0(Unk_NdgiPool<Unk_NdgiBufferObj>* pPool, Unk_NdgiBufferObj* pBuf)
{
    if (!pPool->IsValid(pBuf))
        return;
    uint64_t addr = pBuf->GetBaseAddress();
    if (addr) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctx;
        ctx.field_00 = pBuf->m_20;
        sub_0c7e290(&ctx);
        sub_0c81070((void*)addr);
    }
    sub_0b36d20(pPool, pBuf);
}

// @func 0x00b34690
// Empty function (no callers or references).
void sub_0b34690(void)
{
}


// @func 0x00b36d20
void sub_0b36d20(Unk_NdgiPool<Unk_NdgiBufferObj>* pPool, Unk_NdgiBufferObj* pData)
{
    pPool->Free(pData);
}

// ---- state objects: Allocate<Type>(pool set, bPooled) and the matching free -------------------
// Pooled: a zeroed element of the type's pool.  Otherwise a heap object (context 0x44, align 16)
// with the type's own 'ret' assert line.  The free functions release pooled objects only.


// @func 0x00b36f10
Unk_NdgiInputLayoutObj* sub_0b36f10(Unk_NdgiPool<Unk_NdgiInputLayoutObj>* pPool)
{
    return pPool->Allocate();
}

// @func 0x00b37100
void sub_0b37100(Unk_NdgiPool<Unk_NdgiInputLayoutObj>* pPool, Unk_NdgiInputLayoutObj* pData)
{
    pPool->Free(pData);
}

// @func 0x00b36e90
// [N assert function 'AllocateInputLayout', line 0x27f]
Unk_NdgiInputLayoutObj* AllocateInputLayout(void* pPool, uint32_t bPooled)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    if (bPooled)
        return sub_0b36f10(&pPools->m_inputLayouts);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x44;
    Unk_NdgiInputLayoutObj* ret = (Unk_NdgiInputLayoutObj*)sub_0c81270(sizeof(Unk_NdgiInputLayoutObj), &ctx, 0x10);
    RECON_ASSERT(ret, "ret", NDGI_DEVICE_FILE, "AllocateInputLayout", 0x27f);
    return ret;
}

// @func 0x00b370d0
void sub_0b370d0(void* pPool, void* p)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    Unk_NdgiInputLayoutObj* pObj = (Unk_NdgiInputLayoutObj*)p;
    if (pPools->m_inputLayouts.IsValid(pObj))
        sub_0b37100(&pPools->m_inputLayouts, pObj);
}

// @func 0x00b372e0
Unk_NdgiBlendStateObj* sub_0b372e0(Unk_NdgiPool<Unk_NdgiBlendStateObj>* pPool)
{
    return pPool->Allocate();
}

// @func 0x00b374d0
void sub_0b374d0(Unk_NdgiPool<Unk_NdgiBlendStateObj>* pPool, Unk_NdgiBlendStateObj* pData)
{
    pPool->Free(pData);
}

// @func 0x00b37260
// [N assert function 'AllocateBlendState', line 0x29b]
Unk_NdgiBlendStateObj* AllocateBlendState(void* pPool, uint32_t bPooled)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    if (bPooled)
        return sub_0b372e0(&pPools->m_blendStates);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x44;
    Unk_NdgiBlendStateObj* ret = (Unk_NdgiBlendStateObj*)sub_0c81270(sizeof(Unk_NdgiBlendStateObj), &ctx, 0x10);
    RECON_ASSERT(ret, "ret", NDGI_DEVICE_FILE, "AllocateBlendState", 0x29b);
    return ret;
}

// @func 0x00b374a0
void sub_0b374a0(void* pPool, void* p)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    Unk_NdgiBlendStateObj* pObj = (Unk_NdgiBlendStateObj*)p;
    if (pPools->m_blendStates.IsValid(pObj))
        sub_0b374d0(&pPools->m_blendStates, pObj);
}

// @func 0x00b376b0
Unk_NdgiDepthStencilObj* sub_0b376b0(Unk_NdgiPool<Unk_NdgiDepthStencilObj>* pPool)
{
    return pPool->Allocate();
}

// @func 0x00b378a0
void sub_0b378a0(Unk_NdgiPool<Unk_NdgiDepthStencilObj>* pPool, Unk_NdgiDepthStencilObj* pData)
{
    pPool->Free(pData);
}

// @func 0x00b37630
// [N assert function 'AllocateDepthStencilState', line 0x2b7]
Unk_NdgiDepthStencilObj* AllocateDepthStencilState(void* pPool, uint32_t bPooled)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    if (bPooled)
        return sub_0b376b0(&pPools->m_depthStencils);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x44;
    Unk_NdgiDepthStencilObj* ret = (Unk_NdgiDepthStencilObj*)sub_0c81270(sizeof(Unk_NdgiDepthStencilObj), &ctx, 0x10);
    RECON_ASSERT(ret, "ret", NDGI_DEVICE_FILE, "AllocateDepthStencilState", 0x2b7);
    return ret;
}

// @func 0x00b37870
void sub_0b37870(void* pPool, void* p)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    Unk_NdgiDepthStencilObj* pObj = (Unk_NdgiDepthStencilObj*)p;
    if (pPools->m_depthStencils.IsValid(pObj))
        sub_0b378a0(&pPools->m_depthStencils, pObj);
}

// @func 0x00b37a80
Unk_NdgiRasterizerObj* sub_0b37a80(Unk_NdgiPool<Unk_NdgiRasterizerObj>* pPool)
{
    return pPool->Allocate();
}

// @func 0x00b37c70
void sub_0b37c70(Unk_NdgiPool<Unk_NdgiRasterizerObj>* pPool, Unk_NdgiRasterizerObj* pData)
{
    pPool->Free(pData);
}

// @func 0x00b37a00
// [N assert function 'AllocateRasterizerState', line 0x2d3]
Unk_NdgiRasterizerObj* AllocateRasterizerState(void* pPool, uint32_t bPooled)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    if (bPooled)
        return sub_0b37a80(&pPools->m_rasterizers);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x44;
    Unk_NdgiRasterizerObj* ret = (Unk_NdgiRasterizerObj*)sub_0c81270(sizeof(Unk_NdgiRasterizerObj), &ctx, 0x10);
    RECON_ASSERT(ret, "ret", NDGI_DEVICE_FILE, "AllocateRasterizerState", 0x2d3);
    return ret;
}

// @func 0x00b37c40
void sub_0b37c40(void* pPool, void* p)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    Unk_NdgiRasterizerObj* pObj = (Unk_NdgiRasterizerObj*)p;
    if (pPools->m_rasterizers.IsValid(pObj))
        sub_0b37c70(&pPools->m_rasterizers, pObj);
}

// @func 0x00b37e50
Unk_NdgiSamplerObj* sub_0b37e50(Unk_NdgiPool<Unk_NdgiSamplerObj>* pPool)
{
    return pPool->Allocate();
}

// @func 0x00b38040
void sub_0b38040(Unk_NdgiPool<Unk_NdgiSamplerObj>* pPool, Unk_NdgiSamplerObj* pData)
{
    pPool->Free(pData);
}

// @func 0x00b37dd0
// [N assert function 'AllocateSamplerState', line 0x2ef]
Unk_NdgiSamplerObj* AllocateSamplerState(void* pPool, uint32_t bPooled)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    if (bPooled)
        return sub_0b37e50(&pPools->m_samplers);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x44;
    Unk_NdgiSamplerObj* ret = (Unk_NdgiSamplerObj*)sub_0c81270(sizeof(Unk_NdgiSamplerObj), &ctx, 0x10);
    RECON_ASSERT(ret, "ret", NDGI_DEVICE_FILE, "AllocateSamplerState", 0x2ef);
    return ret;
}

// @func 0x00b38010
void sub_0b38010(void* pPool, void* p)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    Unk_NdgiSamplerObj* pObj = (Unk_NdgiSamplerObj*)p;
    if (pPools->m_samplers.IsValid(pObj))
        sub_0b38040(&pPools->m_samplers, pObj);
}

// ---- heap objects: AllocateOrbisObject<T> / the matching free --------------------------------
// The pool argument is never read.  a != 0 selects allocation context 0x2e, else 0x44.  The
// type's constructor runs before the NULL test (no test in the new-expression) [V 0xb381ce].
// The free functions only act when a != 0, and always use context 0x2e and operator delete.

template <typename T>
static NDGI_INLINE T* Ndgi_AllocateOrbisObject(uint32_t a)
{
    Unk_AllocContext ctx;
    ctx.field_00 = !a ? 0x44 : 0x2e;
    T* ret = (T*)sub_0c81270(sizeof(T), &ctx, 0x10);
    ret->Construct();
    RECON_ASSERT(ret, "ret", NDGI_DEVICE_FILE, "AllocateOrbisObject", 0x111);
    return ret;
}

static NDGI_INLINE void Ndgi_FreeOrbisObject(void* p, uint32_t a)
{
    if (a) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctx;
        ctx.field_00 = 0x2e;
        sub_0c7e290(&ctx);
        if (p)
            operator delete(p);
    }
}

// Object types: sizes from the allocations, one field from each constructor.  Roles from the
// callers in ndgi-orbis.cpp (TU 1311) [I].
struct Unk_NdgiVertexShaderObj { uint8_t m_00[0x14]; uint32_t m_14; uint8_t m_18[0x68]; void Construct() { m_14 = 0; } };  // 0x80, caller 0xb2a760
struct Unk_NdgiPixelShaderObj { uint8_t m_00[8]; uint32_t m_08; uint8_t m_0c[0x74]; void Construct() { m_08 = 0; } };     // 0x80, caller 0xb2ab40
struct Unk_NdgiGeometryShaderObj { uint8_t m_00[0x10]; uint32_t m_10; uint32_t m_14; void Construct() { m_10 = 0; } };     // 0x18, caller 0xb2b050
struct Unk_NdgiComputeShaderObj { uint8_t m_00[0x10]; uint32_t m_10; uint8_t m_14[0x6c]; void Construct() { m_10 = 0; } };  // 0x80, caller 0xb2b3d0
struct Unk_NdgiObj40 { uint8_t m_00[0x40]; void Construct() {} };                                                          // 0x40, no caller
struct Unk_NdgiObj3c { uint8_t m_00[0x34]; uint32_t m_34; uint32_t m_38; void Construct() { m_34 = 0; } };                // 0x3c, no caller
struct Unk_NdgiObj1 { uint8_t m_00; void Construct() {} };                                                                 // 1 byte, caller 0xb2d850
struct Unk_NdgiObj8 { uint64_t m_00; void Construct() {} };                                                                // 8, no caller
struct Unk_NdgiObj100 { uint8_t m_00[0x100]; void Construct() {} };                                                        // 0x100, no caller

// @func 0x00b381a0
void* sub_0b381a0(void* pPool, uint32_t a)
{
    return Ndgi_AllocateOrbisObject<Unk_NdgiVertexShaderObj>(a);
}

// @func 0x00b38220
void sub_0b38220(void* pPool, void* pVertexShader, uint32_t a)
{
    Ndgi_FreeOrbisObject(pVertexShader, a);
}

// @func 0x00b38270
void* sub_0b38270(void* pPool, uint32_t a)
{
    return Ndgi_AllocateOrbisObject<Unk_NdgiPixelShaderObj>(a);
}

// @func 0x00b382f0
void sub_0b382f0(void* pPool, void* pPixelShader, uint32_t a)
{
    Ndgi_FreeOrbisObject(pPixelShader, a);
}

// @func 0x00b38340
// [N assert function 'AllocateOrbisMemoryBuffer', line 0x120] Allocated with the array allocator
// (sub_0c812c0) but freed by sub_0b383b0 with operator delete.
void* AllocateOrbisMemoryBuffer(void* pPool, uint32_t size, uint32_t align, uint32_t a)
{
    Unk_AllocContext ctx;
    ctx.field_00 = !a ? 0x44 : 0x2e;
    void* ret = sub_0c812c0(size, &ctx, align);
    RECON_ASSERT(ret, "ret", NDGI_DEVICE_FILE, "AllocateOrbisMemoryBuffer", 0x120);
    return ret;
}

// @func 0x00b383b0
void sub_0b383b0(void* pPool, void* pGnmShader, uint32_t a)
{
    Ndgi_FreeOrbisObject(pGnmShader, a);
}

// @func 0x00b38400
void* sub_0b38400(void* pPool, uint32_t a)
{
    return Ndgi_AllocateOrbisObject<Unk_NdgiGeometryShaderObj>(a);
}

// @func 0x00b38480
void sub_0b38480(void* pPool, void* p, uint32_t a)
{
    Ndgi_FreeOrbisObject(p, a);
}

// @func 0x00b384d0
void* sub_0b384d0(void* pPool, uint32_t a)
{
    return Ndgi_AllocateOrbisObject<Unk_NdgiComputeShaderObj>(a);
}

// @func 0x00b38550
void sub_0b38550(void* pPool, void* p, uint32_t a)
{
    Ndgi_FreeOrbisObject(p, a);
}

// 0xe888 bytes, the size of a device context (0xb3ca90 builds g_1a39198 the same way); the
// constructor is the Gnmx context set-up 0xdd9a50 [V 0xb385d1].  INFERRED: an Unk_GfxContext.
struct Unk_NdgiGfxContextObj { uint8_t m_00[0xe888]; void Construct() { sub_0dd9a50((Unk_GnmxGfxContext*)(void*)this); } };

// @func 0x00b385a0
// A device-context-sized object (0xe888 bytes); no caller.
void* sub_0b385a0(void* pPool, uint32_t a)
{
    return Ndgi_AllocateOrbisObject<Unk_NdgiGfxContextObj>(a);
}

// @func 0x00b38620
void* sub_0b38620(void* pPool, uint32_t a)
{
    return Ndgi_AllocateOrbisObject<Unk_NdgiObj40>(a);
}

// @func 0x00b38690
void sub_0b38690(void* pPool, void* p, uint32_t a)
{
    Ndgi_FreeOrbisObject(p, a);
}

// @func 0x00b386e0
void* sub_0b386e0(void* pPool, uint32_t a)
{
    return Ndgi_AllocateOrbisObject<Unk_NdgiObj3c>(a);
}

// @func 0x00b38760
void sub_0b38760(void* pPool, void* p, uint32_t a)
{
    Ndgi_FreeOrbisObject(p, a);
}

// @func 0x00b387b0
void* sub_0b387b0(void* pPool, uint32_t a)
{
    return Ndgi_AllocateOrbisObject<Unk_NdgiObj1>(a);
}

// @func 0x00b38820
void sub_0b38820(void* pPool, void* p, uint32_t a)
{
    Ndgi_FreeOrbisObject(p, a);
}

// @func 0x00b38870
void* sub_0b38870(void* pPool, uint32_t a)
{
    return Ndgi_AllocateOrbisObject<Unk_NdgiObj8>(a);
}

// @func 0x00b388e0
void* sub_0b388e0(void* pPool, uint32_t a)
{
    return Ndgi_AllocateOrbisObject<Unk_NdgiObj100>(a);
}

// @func 0x00b38950
void sub_0b38950(void* pPool, void* p, uint32_t a)
{
    Ndgi_FreeOrbisObject(p, a);
}

// @func 0x00b389a0
void sub_0b389a0(void* pPool, void* p, uint32_t a)
{
    Ndgi_FreeOrbisObject(p, a);
}

// ---- resource views --------------------------------------------------------------------------

// @func 0x00b38a80
Unk_NdgiResourceViewObj* sub_0b38a80(Unk_NdgiPool<Unk_NdgiResourceViewObj>* pPool)
{
    return pPool->Allocate();
}

// @func 0x00b389f0
// [N assert function 'AllocateShaderResource', line 0x37e]
Unk_NdgiResourceViewObj* AllocateShaderResource(void* pPool, uint32_t bPooled, uint32_t value)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    Unk_NdgiResourceViewObj* pResource;
    if (bPooled) {
        pResource = sub_0b38a80(&pPools->m_views);
    } else {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x44;
        pResource = (Unk_NdgiResourceViewObj*)sub_0c81270(sizeof(Unk_NdgiResourceViewObj), &ctx, 0x10);
    }
    RECON_ASSERT(pResource, "pResource", NDGI_DEVICE_FILE, "AllocateShaderResource", 0x37e);
    pResource->m_00 = value;
    pResource->m_04 = 0xffffffff;
    return pResource;
}

// @func 0x00b38c70
void sub_0b38c70(Unk_NdgiPool<Unk_NdgiResourceViewObj>* pPool, Unk_NdgiResourceViewObj* pData)
{
    pPool->Free(pData);
}

// @func 0x00b38c40
void sub_0b38c40(void* pPool, void* p)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    Unk_NdgiResourceViewObj* pObj = (Unk_NdgiResourceViewObj*)p;
    if (pPools->m_views.IsValid(pObj))
        sub_0b38c70(&pPools->m_views, pObj);
}

// ---- interned strings (pool +0x4a0, hash table +0x520) -----------------------------------------
// The table at +0x520 is the hash table of ndlib/util/splash.h (assert file of the
// inlined Insert): 0x800 buckets of four 32-bit keys and four 32-bit payloads, two hash
// functions (bucket = (key * mult) >> 21 with mult = +0x10004 or +0x10008), a used count at
// +0x10000 and the 'empty' payload at +0x1000c (also what a failed lookup returns).  A key's
// payload is its pool index + 1.  [V 0xb38e49..0xb38ef6, 0xb391bb..0xb3946f]  Field names INFERRED.
struct Unk_NdgiSplashTable
{
    uint32_t m_buckets[0x800][8];   // +0x00000 keys [0..3], payloads [4..7]
    uint32_t m_count;               // +0x10000
    uint32_t m_mult1;               // +0x10004 0x9e3779b1
    uint32_t m_mult2;               // +0x10008 0x811c9dc5
    uint32_t m_empty;               // +0x1000c
};

static inline Unk_NdgiSplashTable* Ndgi_StringTable(Unk_NdgiDevicePools* pPools)
{
    return (Unk_NdgiSplashTable*)(void*)pPools->m_520;
}

// Lookup: both buckets compared at once; the payload of the matching slot, or m_empty.
static NDGI_INLINE uint32_t Ndgi_SplashFind(const Unk_NdgiSplashTable* t, uint32_t key)
{
    const uint32_t b1 = (t->m_mult1 * key) >> 21;
    const uint32_t b2 = (t->m_mult2 * key) >> 21;
    const __m128i k = _mm_set1_epi32((int32_t)key);
    const __m128i e1 = _mm_cmpeq_epi32(k, _mm_loadu_si128((const __m128i*)&t->m_buckets[b1][0]));
    const __m128i e2 = _mm_cmpeq_epi32(k, _mm_loadu_si128((const __m128i*)&t->m_buckets[b2][0]));
    const __m128i miss = _mm_xor_si128(_mm_or_si128(e2, e1), _mm_set1_epi32(-1));
    const __m128i v = _mm_or_si128(_mm_and_si128(e2, _mm_loadu_si128((const __m128i*)&t->m_buckets[b2][4])),
                                   _mm_and_si128(e1, _mm_loadu_si128((const __m128i*)&t->m_buckets[b1][4])));
    const uint32_t none = (uint32_t)_mm_extract_epi32(miss, 2) & (uint32_t)_mm_extract_epi32(miss, 1) &
                          (t->m_empty & (uint32_t)_mm_cvtsi128_si32(miss)) & (uint32_t)_mm_extract_epi32(miss, 3);
    return ((uint32_t)_mm_extract_epi32(v, 1) | (uint32_t)_mm_cvtsi128_si32(v)) |
           ((uint32_t)_mm_extract_epi32(v, 3) | (uint32_t)_mm_extract_epi32(v, 2)) | none;
}

// Remove (inlined in 0xb39480): the key's slot in bucket 1, else bucket 2, gets key 0 and the
// empty payload; nothing when the key is in neither.
static NDGI_INLINE void Ndgi_SplashRemove(Unk_NdgiSplashTable* t, uint32_t key)
{
    const uint32_t b1 = (t->m_mult1 * key) >> 21;
    const uint32_t b2 = (t->m_mult2 * key) >> 21;
    for (uint32_t j = 0; j < 4; j++) {
        if (t->m_buckets[b1][j] == key) {
            t->m_buckets[b1][4 + j] = t->m_empty;
            t->m_buckets[b1][j] = 0;
            t->m_count--;
            return;
        }
    }
    for (uint32_t j = 0; j < 4; j++) {
        if (t->m_buckets[b2][j] == key) {
            t->m_buckets[b2][4 + j] = t->m_empty;
            t->m_buckets[b2][j] = 0;
            t->m_count--;
            return;
        }
    }
}

Unk_NdgiStringObj* sub_0b38fe0(Unk_NdgiPool<Unk_NdgiStringObj>* pPool, const Unk_NdgiStringObj* pData);
bool sub_0b391b0(Unk_NdgiSplashTable* t, uint32_t key, uint32_t payload);
void sub_0b39720(Unk_NdgiPool<Unk_NdgiStringObj>* pPool, Unk_NdgiStringObj* pData);

// @func 0x00b38dd0
// Interns a string (caller 0xb3a9e0), under the lock +0x480: a string already known by
// its id (StringToStringId) gets its reference count (+0x00 of its 'Strings' entry) raised;
// otherwise a copy is allocated in the caller's context and added with count 1, the context
// (+0x04) and the copy (+0x08), and its index + 1 inserted in the table.  Returns the stored copy
// (NULL for NULL, without locking).
const char* sub_0b38dd0(Unk_NdgiDevicePools* pPools, const char* pString, const Unk_AllocContext* pCtx)
{
    if (pString == NULL)
        return NULL;
    Unk_SpinLockAcquire(&pPools->m_480.m_word);
    const uint32_t id = StringToStringId(pString, true);
    const uint32_t payload = Ndgi_SplashFind(Ndgi_StringTable(pPools), id);
    const char* ret;
    if (payload != 0) {
        Unk_NdgiStringObj* pEntry = &pPools->m_strings.m_paData[payload - 1];
        ++*(uint32_t*)&pEntry->m_00;
        ret = (const char*)pEntry->m_08;
    } else {
        const int32_t size = (int32_t)(strlen(pString) + 1);
        Unk_AllocContext ctx;
        ctx.field_00 = pCtx->field_00;
        char* pCopy = (char*)sub_0c811e0(size < 0 ? (size_t)-1 : (size_t)(int64_t)size, &ctx);
        memcpy(pCopy, pString, (size_t)(int64_t)size);
        Unk_NdgiStringObj obj;
        obj.m_00 = 1 | ((uint64_t)pCtx->field_00 << 32);
        obj.m_08 = (uint64_t)pCopy;
        Unk_NdgiStringObj* pEntry = sub_0b38fe0(&pPools->m_strings, &obj);
        sub_0b391b0(Ndgi_StringTable(pPools), id, (uint32_t)(pEntry - pPools->m_strings.m_paData) + 1);
        ret = (const char*)pEntry->m_08;
    }
    Unk_SpinLockRelease(&pPools->m_480.m_word);
    return ret;
}

// @func 0x00b38fe0
Unk_NdgiStringObj* sub_0b38fe0(Unk_NdgiPool<Unk_NdgiStringObj>* pPool, const Unk_NdgiStringObj* pData)
{
    return pPool->Add(pData);
}

// @func 0x00b391b0
// splash.h Insert (out of line).  A key already present must carry the same payload
// (assert 'payload == lookup', splash.h line 0x97; true is returned either way).  Otherwise the
// first slot with the empty payload in bucket 1, then bucket 2, takes it.  With both full, the
// first entry of bucket 2 (odd tries: bucket 1) is evicted, the bucket shifted down one and the
// new entry appended, and the evicted entry is inserted next; false after 0x10000 evictions.
bool sub_0b391b0(Unk_NdgiSplashTable* t, uint32_t key, uint32_t payload)
{
    const uint32_t lookup = Ndgi_SplashFind(t, key);
    if (lookup != t->m_empty) {
        if (lookup != payload)
            RECON_ASSERT(false, "payload == lookup", ".\\ndlib/util/splash.h", "Insert", 0x97);
        return true;
    }
    for (uint32_t tries = 1;; tries++) {
        const uint32_t b1 = (t->m_mult1 * key) >> 21;
        for (uint32_t j = 0; j < 4; j++) {
            if (t->m_buckets[b1][4 + j] == t->m_empty) {
                t->m_buckets[b1][4 + j] = payload;
                t->m_buckets[b1][j] = key;
                t->m_count++;
                return true;
            }
        }
        const uint32_t b2 = (t->m_mult2 * key) >> 21;
        for (uint32_t j = 0; j < 4; j++) {
            if (t->m_buckets[b2][4 + j] == t->m_empty) {
                t->m_buckets[b2][4 + j] = payload;
                t->m_buckets[b2][j] = key;
                t->m_count++;
                return true;
            }
        }
        uint32_t* b = t->m_buckets[((tries - 1) & 1) ? b1 : b2];
        const uint32_t oldKey = b[0];
        const uint32_t oldPayload = b[4];
        b[4] = b[5];
        b[0] = b[1];
        b[5] = b[6];
        b[1] = b[2];
        b[6] = b[7];
        b[2] = b[3];
        b[7] = payload;
        b[3] = key;
        if (tries > 0xffff)
            return false;
        key = oldKey;
        payload = oldPayload;
    }
}

// @func 0x00b39480
// Releases an interned string (caller 0xb3aa10), under the lock +0x480: when its entry
// has a positive count that drops to 0, the copy is freed in its context (+0x04), the entry is
// returned to the pool and the id removed from the table.  Unknown strings are ignored.
void sub_0b39480(Unk_NdgiDevicePools* pPools, const char* pString)
{
    if (pString == NULL)
        return;
    Unk_SpinLockAcquire(&pPools->m_480.m_word);
    const uint32_t id = StringToStringId(pString, true);
    const uint32_t payload = Ndgi_SplashFind(Ndgi_StringTable(pPools), id);
    if (payload != 0) {
        Unk_NdgiStringObj* pEntry = &pPools->m_strings.m_paData[payload - 1];
        int32_t* pCount = (int32_t*)&pEntry->m_00;
        if (*pCount > 0 && --*pCount == 0) {
            sub_0c7cfe0("", 0, "");
            Unk_AllocContext ctx;
            ctx.field_00 = (uint32_t)(pEntry->m_00 >> 32);
            sub_0c7e290(&ctx);
            if ((void*)pEntry->m_08 != NULL)
                sub_0c81070((void*)pEntry->m_08);
            sub_0b39720(&pPools->m_strings, pEntry);
            Ndgi_SplashRemove(Ndgi_StringTable(pPools), id);
        }
    }
    Unk_SpinLockRelease(&pPools->m_480.m_word);
}

// @func 0x00b39720
void sub_0b39720(Unk_NdgiPool<Unk_NdgiStringObj>* pPool, Unk_NdgiStringObj* pData)
{
    pPool->Free(pData);
}

// Compact, defined below.  Arguments: the 16 KB allocator, the graphics context and the Texture2d
// pool [V 0xb39880, 0xb398b4..0xb398c5].
void sub_0b398a0(void* p0, void* p1, void* p2);

// @func 0x00b39880
void sub_0b39880(void* pPool, void* p)
{
    sub_0b398a0(g_19b3a00, p, (char*)pPool + 0x80);
}

// First clear page at or after word w of the page bits (whole words; ~0 when none).
static inline uint64_t Compact_FirstClearFromWord(const Unk_OrbisBitArray<0x480>& bits, uint64_t w)
{
    for (; w <= 0x47f; ++w) {
        const uint64_t v = bits.m_words[w];
        const uint64_t clear = ~v & (v + 1);
        if (clear)
            return Unk_OrbisBitArray<0x480>::BitIndex(w, clear);
    }
    return ~0ULL;
}

// @func 0x00b398a0
// [N assert function 'Compact', lines 0x280..0x2c1 of ndgi-orbis-mem-allocator.h].
// Defragments the 16 KB page allocator (p0 = g_19b3a00, through sub_0b39880) by moving textures
// of the Texture2d pool (p2) down into free page runs with GPU copies on pCtx (p1).  Under the
// allocator lock and the pool lock it runs the delayed clears, advances the delay queue and
// sorts the pool's tracking arrays.  Then, while the last free set m_70 and at most 0x10 moves
// / 0x4000 pages have been done: for the free run [freeStart, usedStart) it looks for the
// tracked texture (memory context 0xe) of the highest bucket at or above usedStart that fits
// (FindFirstBiggestUnder, then the earlier elements and lower buckets), and lying between
// usedStart and the end of the pages; it copies it to freeStart, moves its tracking entry and
// base address, marks the destination used and queues the source for a delayed clear.  When
// nothing fits it moves on to the next free run.  m_70 ends up set when something moved.
// INFERRED: a member of the allocator in the original (the asserts name 'Compact' in the
// allocator header); written as a free function because only the 16 KB instance has it and
// its address-named prototype is used by sub_0b39880.  The image inlines sub_0b34470 / sub_0b34540 and
// the tracking Add / Remove; they are called here.
void sub_0b398a0(void* p0, void* p1, void* p2)
{
    Unk_NdgiMemAllocator<0x4000>* alloc = (Unk_NdgiMemAllocator<0x4000>*)p0;
    Unk_GfxContext* pCtx = (Unk_GfxContext*)p1;
    Unk_NdgiPool<Unk_NdgiTexture2dObj>* texMaps = (Unk_NdgiPool<Unk_NdgiTexture2dObj>*)p2;
    const uint64_t kPageSize = 0x4000;
    alloc->sub_0c7e520();
    texMaps->Lock();
    alloc->sub_0b48c00();
    alloc->m_delayClearIndex = (alloc->m_delayClearIndex + 1) % 3;
    alloc->m_numDelayedClears[alloc->m_delayClearIndex] = 0;

    // First free page: the first block of m_summary with a free page, then the page bits.
    const uint64_t block = alloc->m_pageUsed.m_summary.FindFirstClearBit();
    uint64_t nextClear;
    if (block == 0)
        nextClear = alloc->m_pageUsed.m_bits.FindFirstClearBit();
    else
        nextClear = Compact_FirstClearFromWord(alloc->m_pageUsed.m_bits, (((block << 8) - 1) >> 6) + 1);
    if (nextClear == ~0ULL)
        nextClear = alloc->m_numPages;
    uint64_t freeStart = alloc->m_numPages;
    uint64_t usedStart = freeStart;
    texMaps->m_pTracker->SortAll();

    uint32_t moves = 0;
    uint32_t movedPages = 0;
    while (alloc->m_70) {
        bool advance = true;
        while (moves <= 0xf) {
            if (nextClear >= alloc->m_numPages)
                goto done;
            if (freeStart >= alloc->m_numPages)
                break;
            const uint64_t numDstPages = usedStart - freeStart;
            if (movedPages + numDstPages > 0x4000)
                break;
            const uint64_t lastSize = numDstPages * kPageSize;
            const uint64_t usedAddr = (uint64_t)alloc->m_start + usedStart * kPageSize;
            Unk_SortedIndexArraySet* tracker = texMaps->m_pTracker;
            uint64_t idx;
            int32_t bucket;
            int32_t pos = tracker->sub_0b34470(lastSize, usedAddr, &idx, &bucket, 15);
            Unk_NdgiTexture2dObj* pTex = NULL;
            while (pos != -1) {
                if (idx != ~0ULL) {
                    RECON_ASSERT(texMaps->m_mask.IsBitSet(idx), "texMaps.m_mask.IsBitSet(idx)",
                                 ".\\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h", "Compact", 0x280);
                    Unk_NdgiTexture2dObj* p = &texMaps->m_paData[idx];
                    RECON_ASSERT(p->m_34 <= lastSize, "texMaps.m_paData[idx].GetSize() <= lastSize",
                                 ".\\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h", "Compact", 0x281);
                    if (p->m_30 == 0xe && p->m_34 <= lastSize) {
                        const uint64_t addr = (uint64_t)sub_0e08a60(p) << 8;
                        if (addr >= (uint64_t)alloc->m_start + usedStart * kPageSize &&
                            addr < (uint64_t)alloc->m_start + alloc->m_numPages * kPageSize) {
                            pTex = p;
                            break;
                        }
                    }
                }
                pos = tracker->sub_0b34540(lastSize, usedAddr, pos, &idx, &bucket);
            }
            if (pTex == NULL || pTex->m_34 == 0)
                break;

            const uint32_t size = pTex->m_34;
            const uint64_t srcAddr = (uint64_t)sub_0e08a60(pTex) << 8;
            const uint64_t numSrcPages = (size + kPageSize - 1) >> 14;
            const uint64_t srcOffs = srcAddr - (uint64_t)alloc->m_start;
            const uint64_t srcPage = srcOffs >> 14;
            RECON_ASSERT(usedStart > freeStart, "lastSet > lastClear", ".\\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h",
                         "Compact", 0x2b9);
            RECON_ASSERTF(srcOffs / kPageSize * kPageSize == srcOffs, "srcOffs / kPageSize * kPageSize == srcOffs",
                          ".\\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h", "Compact", 0x2bd, "source offset = %d",
                          srcOffs);
            RECON_ASSERTF((uint32_t)numSrcPages <= (uint32_t)numDstPages, "numSrcPages <= numDstPages",
                          ".\\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h", "Compact", 0x2bf,
                          "src-pages = %d, dst-pages = %d", (uint32_t)numSrcPages, (uint32_t)numDstPages);
            RECON_ASSERTF((uint32_t)(numSrcPages + freeStart) <= (uint32_t)srcPage, "dstPage + numSrcPages <= srcPage",
                          ".\\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h", "Compact", 0x2c1,
                          "overlap dst:%d, num:%d, src:%d", freeStart, (uint32_t)numSrcPages, (uint32_t)srcPage);
            const uint64_t dstAddr = (uint64_t)alloc->m_start + freeStart * kPageSize;
            sub_0b2e770(pCtx, dstAddr, srcAddr, size >> 2, true);
            tracker = texMaps->m_pTracker;
            tracker->Remove(idx, pTex->m_34, (uint64_t)sub_0e08a60(pTex) << 8);
            sub_0e081a0(pTex, (uint32_t)(dstAddr >> 8));
            tracker = texMaps->m_pTracker;
            tracker->Add(idx, pTex->m_34, (uint64_t)sub_0e08a60(pTex) << 8);
            alloc->sub_0b44a40((uint32_t)freeStart, (uint32_t)numSrcPages);
            alloc->DelayedClearPages((uint32_t)srcPage, (uint32_t)numSrcPages, (uint8_t*)pTex, (uint32_t)freeStart);
            movedPages += (uint32_t)numSrcPages;
            freeStart += numSrcPages;
            ++moves;
            if (freeStart >= usedStart)
                break;
            if (!alloc->m_70) {
                advance = false;
                break;
            }
        }
        if (!advance || moves > 0xf)
            break;
        // Next free run: from the end of this one.
        freeStart = nextClear;
        usedStart = alloc->m_pageUsed.m_bits.FindNextSetBit(freeStart);
        if (usedStart == ~0ULL)
            usedStart = alloc->m_numPages;
        nextClear = alloc->m_pageUsed.m_bits.FindNextClearBit(usedStart);
        if (nextClear == ~0ULL)
            nextClear = alloc->m_numPages;
    }
done:
    alloc->m_70 = moves != 0;
    texMaps->Unlock();
    alloc->sub_0c7e5e0();
}

// File-local: the path buffer of sub_0b3a3d0 sits directly below the saved registers at
// rbp-0x428 [V 0xb3a435], an 8-aligned slot, so it is an object rather than a 16-aligned char
// array.  INFERRED: a fixed-size path string; only its characters are used here.
struct Ndgi_PathBuffer
{
    char m_str[0x400];
};

// @func 0x00b3a3d0
// Writes "<dir>/vram-bufs.csv": name, size and memory context of every Buffer slot below the
// used count (free slots in that range are printed too, as zeroed entries).
void sub_0b3a3d0(Unk_NdgiDevicePools* pPools)
{
    pPools->m_buffers.Lock();
    Ndgi_PathBuffer path;
    sub_037d320(path.m_str, "%s/vram-bufs.csv", (const char*)g_1524a70.field_00 + 0x918);
    FILE* f = fopen(path.m_str, "w");
    if (f == NULL)
        return;   // Original bug: returns with the Buffer pool still locked [V 0xb3a469].
    fwrite("Name,Size\n", 10, 1, f);
    for (uint64_t i = 0; i < pPools->m_buffers.m_numUsed; i++) {
        Unk_NdgiBufferObj* pBuf = &pPools->m_buffers.m_paData[i];
        const char* pName = (const char*)pBuf->m_28;
        uint32_t size = pBuf->m_08[2];
        Unk_AllocContext ctx;
        ctx.field_00 = pBuf->m_20;
        if (pName == NULL)
            pName = "unknown";
        fprintf(f, "\"%s\",%d,%s\n", pName, size, sub_0c80b50(&ctx));
    }
    pPools->m_buffers.Unlock();
    fclose(f);
}

// @func 0x00b3a530
void sub_0b3a530(Unk_NdgiDevicePools* pPools)
{
    pPools->m_textures2d.Lock();
    pPools->m_textures2d.Unlock();
}

// @func 0x00b3a590
void sub_0b3a590(Unk_NdgiDevicePools* pPools)
{
    pPools->m_textures2d.Lock();
    pPools->m_textures2d.Unlock();
}

// ---- global accessors ------------------------------------------------------------------------

// @func 0x00b3a5f0
void* sub_0b3a5f0(void)
{
    return g_1a38da0;
}

// @func 0x00b3a600
void sub_0b3a600(void)
{
    (*(Unk_NdgiDevicePools**)g_1a38da0)->sub_0b34970();
}

// @func 0x00b3a610
void* sub_0b3a610(void)
{
    return g_1a38da8;
}

// @func 0x00b3a620
uint32_t sub_0b3a620(void)
{
    return (uint32_t)(*(int64_t*)sub_09b1f00() % 3);
}

// @func 0x00b3a650
int64_t sub_0b3a650(void)
{
    return *(int64_t*)sub_09b1f00();
}

// @func 0x00b3a660
uint32_t sub_0b3a660(void)
{
    return g_1a38db0;
}

// @func 0x00b3a670
// Display gamma from a 0..100 brightness [I]; also stores 200 + 2 * value at g_181a770 +0x7f0.
void sub_0b3a670(float value)
{
    SceVideoOutColorSettings settings;
    sceVideoOutColorSettingsSetGamma_(&settings, (100.0f - value) / 250.0f + 0.8f, sizeof(settings));
    sceVideoOutAdjustColor_(g_1a38db0, &settings, sizeof(settings));
    *(float*)(g_181a770 + 0x7f0) = value / 100.0f * 200.0f + 200.0f;
}

// File-local: the original reads and writes them rip-direct [V 0xb3a700, 0xb3a740, 0xb3a790].
static void* g_1a38db8;     // 0xc0 bytes, context 0x2e, created by sub_0b3a700
static void* g_1a38dc0;     // 0x16800000 bytes, context 0xf, created by sub_0b3a740
static void* g_1a38dc8;     // 0x3a8000 bytes, context 0xf, created by sub_0b3a790
// File-local: every reference in the image is in this file, rip-direct [V 0xb3a803, 0xb3a813, 0xb3a8c6].
static void*    g_1a38df0[2];  // indexed by sub_0b3a800
static void*    g_1a38e00[2];  // indexed by sub_0b3a810, filled by sub_0b3a820
static Unk_NdgiThreadContext g_1a38e80[6];   // ndjob::kMaxWorkerThreads = 6 [V 0xb3a889]
static uint32_t* g_1a39180;   // array indexed by sub_0b3aa50 [V 0xb3aa57]

// @func 0x00b3a700
// INFERRED: the return value (rax holds the pointer on both paths).
void* sub_0b3a700(void)
{
    if (g_1a38db8 == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x2e;
        g_1a38db8 = sub_0c813a0(0xc0, &ctx, 4);
    }
    return g_1a38db8;
}

// @func 0x00b3a740
void* sub_0b3a740(uint32_t* pSize)
{
    *pSize = 0x16800000;
    if (g_1a38dc0 == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0xf;
        g_1a38dc0 = sub_0c813a0(0x16800000, &ctx, 4);
    }
    return g_1a38dc0;
}

// @func 0x00b3a790
void* sub_0b3a790(uint32_t* pSize)
{
    *pSize = 0x3a8000;
    if (g_1a38dc8 == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0xf;
        g_1a38dc8 = sub_0c813a0(0x3a8000, &ctx, 4);
    }
    return g_1a38dc8;
}

// @func 0x00b3a7e0
void* sub_0b3a7e0(void)
{
    return g_1a38dd0;
}

// @func 0x00b3a7f0
void* sub_0b3a7f0(void)
{
    return g_1a38de0;
}

// @func 0x00b3a800
void* sub_0b3a800(int32_t index)
{
    return g_1a38df0[index];
}

// @func 0x00b3a810
void* sub_0b3a810(int32_t id)
{
    return g_1a38e00[id];
}

// @func 0x00b3a820
void sub_0b3a820(void)
{
    uint32_t size = sub_0dd5a20(0x80);
    Unk_AllocContext ctx0;
    ctx0.field_00 = 0x31;
    g_1a38e00[0] = sub_0c812c0(size, &ctx0, 0x400);
    Unk_AllocContext ctx1;
    ctx1.field_00 = 0x31;
    g_1a38e00[1] = sub_0c812c0(size, &ctx1, 0x400);
}

// ---- per-thread command buffers --------------------------------------------------------------

// @func 0x00b3a880
// [N assert function 'GetThreadContext', line 0x51b]
Unk_NdgiThreadContext* GetThreadContext(uint64_t threadIndex)
{
    RECON_ASSERT(threadIndex < 6, "threadIndex < ndjob::kMaxWorkerThreads", NDGI_DEVICE_FILE,
                 "GetThreadContext", 0x51b);
    return &g_1a38e80[threadIndex];
}

// @func 0x00b3a8e0
// GetThreadContext inlined for the current worker thread [N same assert, line 0x51b].
Unk_NdgiCommandBuffer* sub_0b3a8e0(void)
{
    uint64_t threadIndex = sub_0c69540();
    RECON_ASSERT(threadIndex < 6, "threadIndex < ndjob::kMaxWorkerThreads", NDGI_DEVICE_FILE,
                 "GetThreadContext", 0x51b);
    return g_1a38e80[threadIndex].m_cmdBuf;
}

// @func 0x00b3a940
// [N 'AssertIfThreadContextInUse', lines 0x53c / 0x53f]
void AssertIfThreadContextInUse(void)
{
    uint64_t threadIndex = sub_0c69540();
    Unk_NdgiThreadContext& ctx = g_1a38e80[threadIndex < 6 ? threadIndex : 0];   // INFERRED form of the clamp
    Unk_NdgiCommandBuffer& cmdBuf0 = ctx.m_cmdBuf[0];
    Unk_NdgiCommandBuffer& cmdBuf1 = ctx.m_cmdBuf[1];
    RECON_ASSERT(cmdBuf0.m_bInUse == false, "cmdBuf0.m_bInUse == false", NDGI_DEVICE_FILE,
                 "AssertIfThreadContextInUse", 0x53c);
    RECON_ASSERT(cmdBuf1.m_bInUse == false, "cmdBuf1.m_bInUse == false", NDGI_DEVICE_FILE,
                 "AssertIfThreadContextInUse", 0x53f);
}

// @func 0x00b3a9e0
// Interns a string in the pool set g_1961d20; the context is copied before the call.
const char* sub_0b3a9e0(const char* pString, const Unk_AllocContext* pCtx)
{
    Unk_AllocContext ctx = *pCtx;
    return sub_0b38dd0((Unk_NdgiDevicePools*)&g_1961d20, pString, &ctx);
}

// @func 0x00b3aa10
void sub_0b3aa10(const char* pString)
{
    sub_0b39480((Unk_NdgiDevicePools*)&g_1961d20, pString);
}

// @func 0x00b3aa30
uint32_t sub_0b3aa30(void)
{
    return 0;
}

// @func 0x00b3aa40
void sub_0b3aa40(void)
{
}

// @func 0x00b3aa50
void* sub_0b3aa50(int32_t index)
{
    return g_1a39180 + index;
}

// @func 0x00b3aa60
uint32_t sub_0b3aa60(void)
{
    return 0;
}

// @func 0x00b3aa70
// Device start-up for rendering (caller RenderFrameJob): the two 0x400-aligned
// arrays of g_1a38df0 (context 0x32; the sizing call of sub_0b3a820), the command buffers of
// the six worker-thread contexts, and the 'prep-device-render-ctxt' context, which is begun,
// reset to the default hardware state, set up and submitted (0xb3ac80) at once.
void sub_0b3aa70(void)
{
    uint32_t size = sub_0dd5a20(0x80);
    Unk_AllocContext ctx0;
    ctx0.field_00 = 0x32;
    g_1a38df0[0] = sub_0c812c0(size, &ctx0, 0x400);
    Unk_AllocContext ctx1;
    ctx1.field_00 = 0x32;
    g_1a38df0[1] = sub_0c812c0(size, &ctx1, 0x400);

    for (int32_t i = 0; i < 6; i++)   // unrolled in the image [V 0xb3aabe..0xb3ab44]
        sub_0b2d600(&g_1a38e80[i], 0x1000000, 0x800000);

    Unk_AllocContext ctx2;
    ctx2.field_00 = 0x32;
    // UNRESOLVED: roles of the first, third and fourth arguments (0, -1, -1).
    Unk_GfxContext* pCtx = sub_0b4ab00(0, (void*)"prep-device-render-ctxt", 0xffffffff, (void*)-1, &ctx2);
    sub_0b2b930(pCtx, 0);
    uint8_t* p = (uint8_t*)pCtx;
    if (*(void**)(p + 0x40) != NULL)   // dispatch command buffer [I]
        sub_0e0b970(p + 0x40);
    sub_0df9910((Unk_GnmxGfxContext*)pCtx);
    *(uint32_t*)(p + 0xe83c) = 0;
    sub_0dfccf0((Unk_GnmxGfxContext*)pCtx, 0x38, 0x2e000000, 1);
    Unk_Gnmx1824* pCue = (Unk_Gnmx1824*)(p + 0x2e8);
    sub_0dd5fb0(pCue, sub_0b3a700());
    if (g_181a770[0xd7]) {
        sub_0dd5fc0(pCue, 0, g_1a38dd0);
        sub_0df9df0((Unk_GnmxGfxContext*)pCtx, 0x120, 0x500);
        sub_0dd5fc0(pCue, 1, g_1a38de0);
        sub_0df9e20((Unk_GnmxGfxContext*)pCtx, 0x120, 0xd);
    }
    sub_0b2ba90(pCtx, 0);
    sub_0b2bba0(pCtx, NULL);
    sub_0b3ac80(pCtx);
}

// The submit queue g_1a392d0 (class file-local in submit-queue.cpp, TU 1316): only the two Add
// overloads called here are repeated.  [V submit-queue.cpp 0xb500a0, 0xb50200]
struct Unk_GfxCmdBuffers;
struct Unk_GfxCmdBuffer;
class Unk_SubmitQueue
{
public:
    void Add(Unk_GfxCmdBuffers* pBuffers, int64_t mode, void* pArg);           // 0xb500a0
    void Add(Unk_GfxCmdBuffer* pBuffer, int64_t mode, void* p00, void* pArg);  // 0xb50200
};
static inline Unk_SubmitQueue* Ndgi_SubmitQueue() { return (Unk_SubmitQueue*)(void*)&g_1a392d0; }

// Context-register cache of 0xb3d300: last value of eleven registers and a 'valid' bit each.
// The caller 0xb3ac80 starts every value at 0xfffffffe with no bit set [V 0xb3adad..0xb3adc7].
struct Unk_NdgiCtxRegCache
{
    uint32_t m_values[11];   // +0x00
    uint32_t pad_2c;
    uint64_t m_valid;        // +0x30 bit i: m_values[i] holds a value
};
void sub_0b3d300(uint32_t* pPacket, Unk_NdgiCtxRegCache* pCache);   // packet filter, defined below

// @func 0x00b3ac80
// 'EnqueueContext' [N assert function name].  Queues a closed graphics context for
// submission (callers RenderFrameJob, KickOffRenderJob, 0xb3aa70, ...): pending read-backs
// (+0xe898) go to g_19734e0 first; asserts closed (line 0x846), magic (0x84c) and begun (0x84d);
// +0xe889 is set.  With g_181a770 +0xd6 set the draw commands are run through the packet filter
// 0xb3d300 first (redundant context-register writes become NOPs).  The context's command buffers,
// id +0xe87c and +0xe890 are added to the submit queue.
void sub_0b3ac80(Unk_GfxContext* pGfx)
{
    Unk_NdgiDeviceContext* pCtx = (Unk_NdgiDeviceContext*)(void*)pGfx;
    if (pCtx->field_e898 != 0)
        sub_0b28dd0(g_19734e0, pGfx);
    RECON_ASSERT(pCtx->m_closed, "pDeferredContext->Closed()", NDGI_DEVICE_FILE, "EnqueueContext", 0x846);
    pCtx->field_e889 = 1;
    RECON_ASSERT(pCtx->field_e878 == 0xd01ebeaf, "pOrbisDefCtxt->m_magic == 0xD01EBEAF", NDGI_DEVICE_FILE,
                 "EnqueueContext", 0x84c);
    RECON_ASSERTF(pCtx->field_e88a, "pDeferredContext->ReadyForSubmit()", NDGI_DEVICE_FILE, "EnqueueContext", 0x84d,
                  "Did you forget to call pDeferredContext->Begin()?\n");
    if (g_181a770[0xd6]) {
        Unk_NdgiCtxRegCache cache;   // 8-aligned at rbp-0x48 [V 0xb3ada9]
        for (uint32_t i = 0; i < 11; i++)
            cache.m_values[i] = 0xfffffffe;
        cache.m_valid = 0;
        const uint32_t end = (uint32_t)(uintptr_t)pCtx->field_0010;
        const uint32_t* pBegin = *(const uint32_t**)(void*)pCtx;
        sub_0b4eea0(pBegin, end - (uint32_t)(uintptr_t)pBegin,
                    (void (*)(const uint32_t*, void*))(void*)sub_0b3d300, &cache);
    }
    Ndgi_SubmitQueue()->Add((Unk_GfxCmdBuffers*)(void*)pCtx, (int64_t)pCtx->field_e87c, pCtx->field_e890);
}

// @func 0x00b3ae10
// Creates the 8-byte object at g_1a38da0 on first use; its only field points at the pool set.
void* sub_0b3ae10(void)
{
    if (g_1a38da0 == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x2e;
        void** p = (void**)sub_0c81190(8, &ctx);
        *p = NULL;   // constructor store before the NULL test [V 0xb3ae3b]
        g_1a38da0 = p;
        if (p == NULL)
            return NULL;
        *p = &g_1961d20;
        return p;
    }
    return g_1a38da0;
}

// @func 0x00b3ae70
uint64_t sub_0b3ae70(void* p, void* pOut, uint8_t flag)
{
    *(uint64_t*)(g_181a770 + 0x750) = sub_0c7d010(3);
    return 0;
}

// [N assert function 'Initialize', line 0xb2 of ndgi-orbis-mem-allocator.h: 'totalSize <=
// kMaxTotalMemory'].  Takes over 'size' bytes at pMemory (caller 0xb3ae90), rounded
// up to whole pages.  Every page bit past the end is set, so it can never be allocated; the
// any-set bit of every block from the one holding the end onwards is set, and so is the full bit
// of every such block, except the block holding the end when it is only partly past it.  All
// pages are free (m_60) and the high-water mark is 0.  The bit loops are vectorised in the image.
// @func 0x00b3b3e0 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE10InitializeEPvm
// @func 0x00b3bd00 sym=_ZN20Unk_NdgiMemAllocatorILj256EE10InitializeEPvm
template <uint32_t kPageSize>
void Unk_NdgiMemAllocator<kPageSize>::Initialize(void* pMemory, uint64_t size)
{
    const uint64_t kMaxTotalMemory = kNumWords * 64 * kPageSize;   // 0x48000000 / 0x20000000 [V]
    const uint64_t totalSize = (size + kPageSize - 1) & ~((uint64_t)kPageSize - 1);
    RECON_ASSERT(totalSize <= kMaxTotalMemory, "totalSize <= kMaxTotalMemory",
                 ".\\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h", "Initialize", 0xb2);
    const uint64_t numPages = (size + kPageSize - 1) >> kPageShift;
    m_numPages = numPages;
    m_start = (char*)pMemory;
    m_70 = 1;
    m_pageUsed.m_bits.SetBitRange(numPages, kNumWords * 64 - 1);
    m_60 = m_numPages;
    m_68 = 0;
    const uint64_t kLastBlock = ((kNumWords * 64) >> kBlockShift) - 1;   // 0x11f / 0x1ff [V]
    const uint64_t pages = m_numPages;
    const uint32_t block = (uint32_t)(pages >> kBlockShift);   // 32-bit compare below [V 0xb3b676]
    if (block > kLastBlock)
        return;
    m_pageUsed.m_any.SetBitRange(block, kLastBlock);
    if (((uint32_t)pages & ~((1u << kBlockShift) - 1)) == m_numPages)
        m_pageUsed.m_summary.SetBitRange(block, kLastBlock);
    else
        m_pageUsed.m_summary.SetBitRange(block + 1, kLastBlock);
}

template void Unk_NdgiMemAllocator<0x4000>::Initialize(void*, uint64_t);
template void Unk_NdgiMemAllocator<0x100>::Initialize(void*, uint64_t);

// Same-TU functions used by 0xb3ae90, defined below.
uint32_t sub_0b3c620(void);
void     sub_0b3ca90(void);
void*    sub_0b3c650(void* arg);   // 'FlipHandler' thread entry

// @func 0x00b3ae90
// Device initialisation (caller 0xa86a90), returns false on failure:
// the 'GpuEvent' mutex g_1a391b0 and condition variable g_1a391d0; the two GPU page allocators
// (g_19b3a00 under context 0xe, g_19b8770 under 0x10: registered, no tracker, thread safe; the
// 16 KB one with sub_0c7e5f0(false)); the heaps of contexts 0xf / 0xd / 0x11 over the memory of
// ids 0x87 / 0x84 / 0x85; the page allocators over ids 0x86 / 0x88 (Initialize); the 8-byte
// object g_1a38da8 that points at a pool-set object (sub_0b34f10(1)); video out opened on the
// joined thread 'VideoOutOpen' (sub_0b3c620); the 'FLIP QUEUE' event queue with the flip event;
// the 'FlipHandler' thread; then the buffers g_1a38dd0 / g_1a38de0, the format table
// (sub_0b27450), g_1a39180 (0x400 bytes, cleared), the worker command buffers and g_1a38df0.
bool sub_0b3ae90(uint8_t flag, void* p)   // unk/render.h prototype; neither argument is read [V]
{
    (void)flag;
    (void)p;
    Unk_MutexDesc mutexDesc;
    mutexDesc.field_00 = 0;
    sub_0c81730(&mutexDesc, "GpuEvent");
    CreateMutex(&mutexDesc, &g_1a391b0);
    Unk_CondVarDesc cvDesc;
    sub_0c81bc0(&cvDesc, NULL);
    CreateConditionVariable(&cvDesc, &g_1a391d0);

    // g_19b3a00 / g_19b8770 are declared uint8_t[] in unk/render.h (see the allocator section).
    Unk_Allocator_14f44d8* pPages16k = (Unk_Allocator_14f44d8*)g_19b3a00;
    Unk_AllocContext ctxE;
    ctxE.field_00 = 0xe;
    RegisterAllocator(&ctxE, (Unk_Allocator*)pPages16k);
    pPages16k->SetTracker(NULL);
    MakeThreadSafe((Unk_c7e4c0_this*)pPages16k);
    pPages16k->sub_0c7e5f0(false);
    Unk_Allocator_14f44d8* pPages256 = (Unk_Allocator_14f44d8*)g_19b8770;
    Unk_AllocContext ctx10;
    ctx10.field_00 = 0x10;
    RegisterAllocator(&ctx10, (Unk_Allocator*)pPages256);
    pPages256->SetTracker(NULL);
    MakeThreadSafe((Unk_c7e4c0_this*)pPages256);

    Unk_AllocContext ctx;
    ctx.field_00 = 0xf;
    Unk_Allocator* pHeap = sub_0c7d170(&ctx);
    void* pMem = sub_0c7cf50(0x87, "", 0, "");
    sub_0c7ec20(pHeap, pMem, sub_0c7d010(0x87));
    ctx.field_00 = 0xd;
    pHeap = sub_0c7d170(&ctx);
    pMem = sub_0c7cf50(0x84, "", 0, "");
    sub_0c7ec20(pHeap, pMem, sub_0c7d010(0x84));
    ctx.field_00 = 0x11;
    pHeap = sub_0c7d170(&ctx);
    pMem = sub_0c7cf50(0x85, "", 0, "");
    sub_0c7ec20(pHeap, pMem, sub_0c7d010(0x85));
    pMem = sub_0c7cf50(0x86, "", 0, "");
    ((Unk_NdgiMemAllocator<0x4000>*)pPages16k)->Initialize(pMem, sub_0c7d010(0x86));
    pMem = sub_0c7cf50(0x88, "", 0, "");
    ((Unk_NdgiMemAllocator<0x100>*)pPages256)->Initialize(pMem, sub_0c7d010(0x88));

    if (g_1a38da8 == NULL) {
        void* pObj = ((Unk_NdgiDevicePools*)&g_1961d20)->sub_0b34f10(1);
        if (pObj == NULL)
            return false;
        Unk_AllocContext ctx2e;
        ctx2e.field_00 = 0x2e;
        void** pBox = (void**)sub_0c81190(8, &ctx2e);
        *pBox = NULL;   // constructor store before the NULL test [V 0xb3b0c4]
        g_1a38da8 = pBox;
        if (pBox == NULL)
            return false;
        *pBox = pObj;
    }

    Unk_ThreadAttr attr;
    attr.field_00 = 0x8000;
    attr.field_08 = 0x2bc;
    attr.m_cpuAffinity = 0xffffffff;
    attr.field_10 = 1;   // joinable
    strcpy(attr.field_14, "VideoOutOpen");   // INFERRED form of the constant name stores [V 0xb3b118]
    // UNRESOLVED: sub_0b3c620 is defined as uint32_t (void) (render-2) but used as a thread entry.
    Unk_Thread thread = CreateThread(&attr, (Unk_ThreadEntry)sub_0b3c620, NULL);
    Join(&thread);
    sub_0c82720(&thread);
    if ((int32_t)g_1a38db0 < 0) {
        sub_0c84610(6);   // MsgSetThreadChannel
        sub_0c84a70("sceVideoOutOpen failed: 0x%08X\n", g_1a38db0);
        return false;
    }
    int32_t ret = sceKernelCreateEqueue(&g_1a39188, "FLIP QUEUE");
    if (ret != 0) {
        sub_0c84610(6);
        sub_0c84a70("sceKernelCreateEqueue failed: 0x%08X\n", ret);
        return false;
    }
    ret = sceVideoOutAddFlipEvent(g_1a39188, g_1a38db0, NULL);
    if (ret != 0) {
        sub_0c84610(6);
        sub_0c84a70("sceVideoOutAddFlipEvent failed: 0x%08X\n", ret);
        return false;
    }
    Unk_ThreadAttr flipAttr;
    flipAttr.field_00 = 0x8000;
    flipAttr.field_08 = 0x2bc;
    flipAttr.m_cpuAffinity = 0xffffffff;
    flipAttr.field_10 = 0;
    strcpy(flipAttr.field_14, "FlipHandler");
    Unk_Thread flipThread = CreateThread(&flipAttr, sub_0b3c650, NULL);
    sub_0c82720(&flipThread);
    sub_0b3ca90();

    uint32_t size;
    void* pBuf = sub_0b3a740(&size);
    sub_0dde960(g_1a38dd0, pBuf, size);
    pBuf = sub_0b3a790(&size);
    sub_0dde960(g_1a38de0, pBuf, size);
    sub_0b27450();
    Unk_AllocContext ctx2e;
    ctx2e.field_00 = 0x2e;
    g_1a39180 = (uint32_t*)sub_0c811e0(0x400, &ctx2e);
    memset(g_1a39180, 0, 0x400);
    for (int32_t i = 0; i < 6; i++)   // unrolled in the image [V 0xb3b323..0xb3b366]
        sub_0b2d5e0(&g_1a38e80[i]);
    sub_0b2d720();
    sub_0b2d7a0();

    uint32_t arraySize = sub_0dd5a20(0x80);
    Unk_AllocContext ctx0;
    ctx0.field_00 = 0x32;
    g_1a38df0[0] = sub_0c812c0(arraySize, &ctx0, 0x400);
    Unk_AllocContext ctx1;
    ctx1.field_00 = 0x32;
    g_1a38df0[1] = sub_0c812c0(arraySize, &ctx1, 0x400);
    return true;
}

// @func 0x00b3db30
bool sub_0b3db30(void)
{
    return true;
}

// @func 0x00b3db40
// Byte size of all mips and array slices of a 2D texture description (one qword):
// bits 0..15 width, 16..31 height, 32..39 mip count, 40..47 slice count, 48..63 ndgi format.
// Formats 0x46..0x53 are block compressed: the row is ((w + 3) & ~3) * 4 * bits / 8 bytes, and
// there are (h + 3) / 4 rows.  Per-mip products are 32-bit [V 0xb3dd74..0xb3dd84].  No callers
// (2D counterpart of 0xb3de10).
uint64_t sub_0b3db40(const uint64_t* pDesc)
{
    const uint64_t q = *pDesc;
    const uint32_t format = (uint32_t)(q >> 48);
    const uint32_t bits = GetBitSize(format);
    uint64_t total = 0;
    const uint32_t numSlices = (uint8_t)(q >> 40);
    if (numSlices == 0)
        return total;
    const uint32_t numMips = (uint8_t)(q >> 32);
    if (numMips == 0)
        return total;
    const uint32_t width = (uint16_t)q;
    const uint32_t height = (uint32_t)q >> 16;
    if (format - 0x46 < 0xe) {
        for (uint32_t s = 0; s != numSlices; s++) {
            for (uint32_t i = 0; i != numMips; i++) {
                uint32_t w = width >> i;
                if (w <= 1)
                    w = 1;
                uint32_t h = height >> i;
                if (h <= 1)
                    h = 1;
                const uint32_t row = (((w * 4 + 12) & 0xfffffff0u) * bits) >> 3;
                total += (uint32_t)(row * (uint32_t)(((uint64_t)h + 3) >> 2));
            }
        }
    } else {
        for (uint32_t s = 0; s != numSlices; s++) {
            for (uint32_t i = 0; i != numMips; i++) {
                uint32_t w = width >> i;
                if (w <= 1)
                    w = 1;
                uint32_t h = height >> i;
                if (h <= 1)
                    h = 1;
                total += (uint32_t)(((w * bits) >> 3) * h);
            }
        }
    }
    return total;
}

// @func 0x00b3de10
// Byte size of all mips of a 3D texture description: +0 width, +2 height, +4 depth (u16 each),
// +6 mip count (u8), +8 ndgi format.  Formats 0x46..0x53 are block compressed (4x4 blocks; the
// height and depth are both rounded up to multiples of 4).  No callers.
uint64_t sub_0b3de10(const uint64_t* pDesc)
{
    uint64_t q0 = pDesc[0];
    uint32_t format = (uint16_t)pDesc[1];
    uint32_t numMips = (uint8_t)(q0 >> 48);
    uint32_t bits = GetBitSize(format);
    uint64_t total = 0;
    if (numMips == 0)
        return total;
    uint32_t width = (uint16_t)q0;
    uint32_t height = (uint32_t)q0 >> 16;
    uint32_t depth = (uint16_t)(q0 >> 32);
    if (format - 0x46 < 0xe) {
        for (uint32_t i = 0; i != numMips; i++) {
            uint32_t w = width >> i;
            if (w <= 1)
                w = 1;
            uint32_t h = height >> i;
            if (h <= 1)
                h = 1;
            uint32_t d = depth >> i;
            if (d <= 1)
                d = 1;
            uint32_t rowBytes = ((w * 4 + 0xc) & ~0xfu) * bits >> 3;
            total += (uint32_t)(((uint64_t)d + 3) >> 2) * (uint32_t)(((uint64_t)h + 3) >> 2) * rowBytes;
        }
    } else {
        for (uint32_t i = 0; i != numMips; i++) {
            uint32_t w = width >> i;
            if (w <= 1)
                w = 1;
            uint32_t h = height >> i;
            if (h <= 1)
                h = 1;
            uint32_t d = depth >> i;
            if (d <= 1)
                d = 1;
            total += d * h * (w * bits >> 3);
        }
    }
    return total;
}

// @func 0x00b3df30
uint32_t sub_0b3df30(int32_t a)
{
    return a != 5;
}

// @func 0x00b3df40
// GPU address of a texture handle's descriptor.
uint64_t sub_0b3df40(void** ppTex)
{
    return (uint64_t)sub_0e08a60(*ppTex) << 8;
}

// @func 0x00b3df60
uint64_t sub_0b3df60(void** ppTex)
{
    uint8_t* p = (uint8_t*)*ppTex;
    if (p == NULL)
        return 0;
    return *(uint32_t*)(p + 0x34);
}

// @func 0x00b3df70
// 'ComputeAlignemt' [N assert function name, spelling as in the image].  GPU alignment
// of a texture description (two qwords): +0 width (16 bits), height (16), mip count (8), slice
// count (8), +6 ndgi format (16); +8 sample count (8), bit 37 render target, bit 38 depth
// stencil, bit 50 cube, bit 62 fixed tile mode 8.  Render targets and depth stencils are
// asserted against (not handled).  Returns 0 when the computed size is 0.  No callers.
uint64_t ComputeAlignemt(const uint64_t* pDesc)
{
    RECON_ASSERT(((pDesc[0] >> 33) & 0x7f) == 0 || (pDesc[1] & 0xfe) < 2,
                 "desc.m_mipLevels <= 1 || desc.m_sampleCount <= 1", NDGI_DEVICE_FILE, "ComputeAlignemt", 0x98f);
    RECON_ASSERT((uint8_t)pDesc[1] < 9, "desc.m_sampleCount <= 8", NDGI_DEVICE_FILE, "ComputeAlignemt", 0x990);
    const uint32_t samples = (uint8_t)pDesc[1];
    const uint32_t logSamples = samples > 4 ? 3 : samples > 2 ? 2 : (samples > 1 ? 1 : 0);
    const bool cube = (pDesc[1] & 0x4000000000000ULL) != 0;
    uint32_t slices = (uint8_t)(pDesc[0] >> 40);
    if (cube)
        slices /= 6;
    RECON_ASSERT(!((pDesc[1] >> 37) & 1), "!(desc.m_bindFlags & ndgi::kBindRenderTarget)", NDGI_DEVICE_FILE,
                 "ComputeAlignemt", 0x99e);
    RECON_ASSERT(!((pDesc[1] >> 38) & 1), "!(desc.m_bindFlags & ndgi::kBindDepthStencil)", NDGI_DEVICE_FILE,
                 "ComputeAlignemt", 0x99f);
    const uint32_t format = GetFormat(*((const uint16_t*)pDesc + 3));
    uint32_t tileMode;
    if ((((const uint8_t*)pDesc)[0xf] & 0x40) == 0) {
        const int32_t ret = sub_0cd2410(sub_0e091d0(), &tileMode, 7, format, (uint8_t)pDesc[1]);
        RECON_ASSERT(ret == 0, "ret == sce::GpuAddress::kStatusSuccess", NDGI_DEVICE_FILE, "ComputeAlignemt", 0x9ab);
    } else {
        tileMode = 8;
    }
    uint8_t texture[0x50] __attribute__((aligned(32)));
    memset(texture, 0, sizeof(texture));
    Unk_GnmTexSpec spec;
    sub_0e06c80(&spec);
    spec.field_00 = cube ? 0xb : (logSamples != 0 ? 0xf : 0xd);
    spec.field_04 = (uint16_t)pDesc[0];
    spec.field_08 = (uint32_t)pDesc[0] >> 16;
    spec.field_0c = 1;
    spec.field_10 = 0;
    spec.field_14 = (uint8_t)(pDesc[0] >> 32);
    spec.field_18 = slices;
    spec.field_1c = format;
    spec.field_20 = tileMode;
    spec.field_24 = sub_0e091d0();
    spec.field_28 = logSamples;
    const int32_t ret = sub_0e06ca0(texture, &spec);
    RECON_ASSERTF(ret == 0, "ret == SCE_GNM_OK", NDGI_DEVICE_FILE, "ComputeAlignemt", 0x9c0,
                  "Cannot initialize GNM texture! error=%08x\n", ret);
    const uint64_t sizeAlign = sub_0e07220(texture);
    return (uint32_t)sizeAlign != 0 ? sizeAlign >> 32 : 0;
}

// ---- pre-tiled texture creation (0xb3f430) --------------------------------------------------
// Parameter list from the two calls below [V 0xb3f40d, 0xb3f932]; role UNRESOLVED.
void* sub_0b3f430(const Unk_AllocContext* pCtx, const void* pData, uint32_t size, const uint64_t* pDesc);

// 0xb3e360 (texture creation) is declared again further down, next to its other callers.
void* sub_0b3e360(const Unk_AllocContext* pCtx, const uint64_t* pDesc, const void* pInit, void** ppSecond);

// @func 0x00b3e2d0
// Allocation context from *pMemType, then 0xb3e360.  When it also returns a second texture,
// ppSecond must be given ('pSecondTexture', line 0xb98) and receives it.  pDevice is not read.
void* CreateTextureMap2d(void* pDevice, const uint32_t* pMemType, const Unk_TextureDesc2d* pDesc,
                         const Unk_TextureInitData* pInit, void** ppSecond)
{
    (void)pDevice;
    void* second = NULL;
    Unk_AllocContext ctx = { *pMemType };
    void* ret = sub_0b3e360(&ctx, (const uint64_t*)pDesc, pInit, &second);
    if (ret && second) {
        RECON_ASSERT(ppSecond, "pSecondTexture", NDGI_DEVICE_FILE, "CreateTextureMap2d", 0xb98);
        *ppSecond = second;
    }
    return ret;
}

// ---- texture creation helpers (render-88) ------------------------------------------------------
// Code repeated in the creation functions below; the split into helpers is INFERRED.

// log2 of a sample count, at most 3 [V 0xb3e438..0xb3e457].
static inline uint32_t Ndgi_LogSamples(uint32_t samples)
{
    return samples > 4 ? 3 : samples > 2 ? 2 : (samples > 1 ? 1 : 0);
}

// False for the usages 4, 7 and 8, which get no memory of their own (mask 0x190) [V 0xb3e891..0xb3e8a2].
static inline bool Ndgi_UsageHasMemory(uint32_t usage)
{
    return usage != 4 && usage != 7 && usage != 8;
}

// Gnm depth format of an ndgi format, and whether it has a stencil plane [V 0xb3e574..0xb3e6e1].
static inline uint32_t Ndgi_DepthFormat(uint32_t format, uint32_t* pStencil)
{
    *pStencil = 0;
    switch (format) {
    case 0x27: return 3;
    case 0x35: return 1;
    case 0x13:
    case 0x15:
    case 0x2c: *pStencil = 1; return 3;
    }
    return 0;
}

// Gnm description of a 2D texture from the first qword of an ndgi description (width, height and
// mip count) [V 0xb3e5bf..0xb3e666].
static inline void Ndgi_InitTexSpec2d(Unk_GnmTexSpec* pSpec, uint32_t type, uint64_t dims, uint32_t slices,
                                      uint32_t dataFormat, uint32_t tileMode, uint32_t logSamples)
{
    sub_0e06c80(pSpec);
    pSpec->field_00 = type;
    pSpec->field_04 = (uint16_t)dims;
    pSpec->field_08 = (uint32_t)dims >> 16;
    pSpec->field_0c = 1;
    pSpec->field_10 = 0;
    pSpec->field_14 = (uint8_t)(dims >> 32);
    pSpec->field_18 = slices;
    pSpec->field_1c = dataFormat;
    pSpec->field_20 = tileMode;
    pSpec->field_24 = sub_0e091d0();
    pSpec->field_28 = logSamples;
}

// Statistics: render targets (desc +0x08 bit 37) count in g_1a391f0[2], depth targets (bit 38) in [3],
// others in [0], each with its high-water mark four entries on [V 0xb3ea3f..0xb3eaaf].
static inline void Ndgi_CountTextureMemory(const uint64_t* pDesc, uint32_t size)
{
    const uint32_t flags = *(const uint32_t*)((const uint8_t*)pDesc + 0xc);
    const uint32_t slot = (flags & 0x20) ? 2 : (flags & 0x40) ? 3 : 0;
    g_1a391f0[slot] += size;
    if (g_1a391f0[slot] > g_1a391f0[slot + 4])
        g_1a391f0[slot + 4] = g_1a391f0[slot];
}

// @func 0x00b3e360
// 'OrbisCreateTextureMap2d' [N assert function, lines 0x9cc..0xad1].  Creates a 2D
// texture object with its own GPU memory (callers 0xb3fae0 'Create', 0xb3e2d0, render-target and
// texture code) from a description (see 0xb3f430 for the bits).  Three kinds:
// - render target (bit 37): tile mode for kind 2, or 1 with bit 44, or linear (8) with bit 62;
//   memory context 8 / 0xd / 0x11 / 0x35 asserted;
// - depth target (bit 38): Gnm depth / stencil formats from the ndgi format (0x27 -> 3, 0x35 -> 1,
//   0x13 / 0x15 / 0x2c -> 3 with stencil), depth tile mode (2 becomes 0 for one sample, else 1);
//   with a stencil plane a second texture (stencil format, kind 5) is created and returned in
//   *ppSecond (it is not counted in the statistics);
// - texture: tile mode for kind 7 (8 when linear; the query is made anyway), memory context 0xd /
//   0xe / 0x11 asserted; on allocation failure 'Ran out of Texture / Render Target memory!'; with
//   pInit (one 16-byte record per slice and mip, first qword the source) every surface is tiled
//   into place; the mips are limited to the description's count; format 0x26 gets the channel
//   selects 0x324.
// NULL when a tile mode cannot be computed (render target, texture, stencil: objects created so
// far are leaked) or the texture size is 0 (texture only).  The object is added like
// AddTextureMap2d (pooled unless usage 5) and its size counted as in Ndgi_CountTextureMemory.
// The memory type is 0x6d (0x6e with bit 61), 0x10 for usage 1 / 9 textures.
void* sub_0b3e360(const Unk_AllocContext* pCtx, const uint64_t* pDesc, const void* pInit, void** ppSecond)
{
    const uint8_t* pD = (const uint8_t*)pDesc;
    RECON_ASSERT(!((pDesc[0] & 0xfe00000000ULL) && (pDesc[1] & 0xfe) >= 2),
                 "desc.m_mipLevels <= 1 || desc.m_sampleCount <= 1", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d",
                 0x9cc);
    const uint64_t usage = pDesc[1] & 0xffff0000;
    RECON_ASSERT((uint8_t)pDesc[1] < 9, "desc.m_sampleCount <= 8", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d",
                 0x9d0);
    const uint32_t logSamples = Ndgi_LogSamples((uint8_t)pDesc[1]);
    const uint64_t q1 = pDesc[1];
    const bool cube = (q1 & 0x4000000000000ULL) != 0;
    Unk_NdgiTexture2dObj tex;
    memset(&tex, 0, sizeof(tex));
    uint8_t* pT = (uint8_t*)&tex;
    uint32_t slices = (uint8_t)(pDesc[0] >> 40);
    if (cube)
        slices /= 6;
    const uint32_t memType = (uint32_t)((q1 >> 61) & 1) + 0x6d;
    const uint32_t flags = (uint32_t)(q1 >> 32);
    const uint32_t ndgiFormat = (uint32_t)(pDesc[0] >> 48);
    const uint32_t type = cube ? 0xb : (logSamples != 0 ? 0xf : 0xd);
    Unk_GnmTexSpec spec;
    if (flags & 0x20) {
        // ---- render target ----
        const uint32_t gfmt = GetFormat(ndgiFormat);
        uint32_t tileMode;
        if ((pDesc[1] >> 62) & 1) {
            tileMode = 8;
        } else if (sub_0cd2410(sub_0e091d0(), &tileMode, 2 - (uint32_t)((pDesc[1] >> 44) & 1), gfmt, pD[8]) != 0) {
            return NULL;
        }
        Ndgi_InitTexSpec2d(&spec, type, pDesc[0], slices, gfmt, tileMode, logSamples);
        const int32_t ret = sub_0e06ca0(&tex, &spec);
        RECON_ASSERTF(ret == 0, "ret == SCE_GNM_OK", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d", 0xa08,
                      "Cannot initialize GNM texture! error=%08x\n", ret);
        const uint64_t sizeAlign = sub_0e07220(&tex);
        const uint32_t memContext = pCtx->field_00;
        RECON_ASSERT(memContext <= 0x35 && ((0x20000000022100ULL >> memContext) & 1),
                     "memContext == kAllocIoRenderTargetHeap || memContext == kAllocIoRenderTarget || memContext == "
                     "kAllocDebug || memContext == kAllocScreenshotBuffer",
                     NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d", 0xa0d);
        void* pBase = NULL;
        if (Ndgi_UsageHasMemory(((const uint16_t*)pDesc)[5])) {
            Unk_AllocContext ctx;
            ctx.field_00 = pCtx->field_00;
            pBase = sub_0c813a0((uint32_t)sizeAlign, &ctx, (uint32_t)(sizeAlign >> 32));
            RECON_ASSERT(pBase, "baseAddress", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d", 0xa16);
        }
        sub_0e081a0(&tex, (uint32_t)((uint64_t)pBase >> 8));
        sub_0e08d30(&tex, memType);
        memcpy(pT + 0x20, pDesc, 0x10);
        tex.m_34 = (uint32_t)sizeAlign;
        tex.m_30 = pCtx->field_00;
    } else if (flags & 0x40) {
        // ---- depth target (and its stencil texture) ----
        uint32_t stencil;
        const uint32_t zFormat = Ndgi_DepthFormat(ndgiFormat, &stencil);
        const uint32_t dataFormat = sub_0ddf410(zFormat);
        uint32_t tileMode;
        if (sub_0cd2410(sub_0e091d0(), &tileMode, 4, dataFormat, 1u << logSamples) != 0)
            return NULL;
        if (tileMode == 2)
            tileMode = pD[8] != 1;
        Ndgi_InitTexSpec2d(&spec, type, pDesc[0], slices, dataFormat, tileMode, logSamples);
        int32_t ret = sub_0e06ca0(&tex, &spec);
        RECON_ASSERTF(ret == 0, "ret == SCE_GNM_OK", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d", 0xa48,
                      "Cannot initialize GNM texture! error=%08x\n", ret);
        const uint64_t sizeAlign = sub_0e07220(&tex);
        RECON_ASSERT(pCtx->field_00 == 0xd || pCtx->field_00 == 0x11,
                     "memContext == kAllocIoRenderTargetHeap || memContext == kAllocIoRenderTarget", NDGI_DEVICE_FILE,
                     "OrbisCreateTextureMap2d", 0xa4d);
        void* pBase = NULL;
        if (Ndgi_UsageHasMemory(((const uint16_t*)pDesc)[5])) {
            Unk_AllocContext ctx;
            ctx.field_00 = pCtx->field_00;
            pBase = sub_0c813a0((uint32_t)sizeAlign, &ctx, (uint32_t)(sizeAlign >> 32));
        }
        sub_0e081a0(&tex, (uint32_t)((uint64_t)pBase >> 8));
        sub_0e08d30(&tex, memType);
        memcpy(pT + 0x20, pDesc, 0x10);
        tex.m_34 = (uint32_t)sizeAlign;
        tex.m_30 = pCtx->field_00;
        if (stencil) {
            RECON_ASSERT(ppSecond != NULL, "ppStencilTexture != NULL", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d",
                         0xa5e);
            Unk_NdgiTexture2dObj st;
            memset(&st, 0, sizeof(st));
            const uint32_t stencilFormat = sub_0ddf440(stencil, 4);
            uint32_t stencilTile;
            if (sub_0cd2410(sub_0e091d0(), &stencilTile, 5, stencilFormat, pD[8]) != 0)
                return NULL;
            Unk_GnmTexSpec spec2;
            Ndgi_InitTexSpec2d(&spec2, type, pDesc[0], slices, stencilFormat, stencilTile, logSamples);
            ret = sub_0e06ca0(&st, &spec2);
            RECON_ASSERTF(ret == 0, "ret == SCE_GNM_OK", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d", 0xa7d,
                          "Cannot initialize GNM texture! error=%08x\n", ret);
            const uint64_t stencilSize = sub_0e07220(&st);
            void* pStencilBase = NULL;
            if (Ndgi_UsageHasMemory(((const uint16_t*)pDesc)[5])) {
                Unk_AllocContext ctx;
                ctx.field_00 = pCtx->field_00;
                pStencilBase = sub_0c813a0((uint32_t)stencilSize, &ctx, (uint32_t)(stencilSize >> 32));
                RECON_ASSERT(pStencilBase, "baseAddress", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d", 0xa87);
            }
            sub_0e081a0(&st, (uint32_t)((uint64_t)pStencilBase >> 8));
            sub_0e08d30(&st, memType);
            memcpy((uint8_t*)&st + 0x20, pDesc, 0x10);
            st.m_34 = (uint32_t)stencilSize;
            st.m_30 = pCtx->field_00;
            *ppSecond = AddTextureMap2d((Unk_NdgiDevicePools*)&g_1961d20, &st, usage != 0x50000);
        }
    } else {
        // ---- texture ----
        const uint32_t gfmt = GetFormat(ndgiFormat);
        uint32_t tileMode;
        if (sub_0cd2410(sub_0e091d0(), &tileMode, 7, gfmt, pD[8]) != 0)
            return NULL;
        if (pD[0xf] & 0x40)
            tileMode = 8;
        Ndgi_InitTexSpec2d(&spec, type, pDesc[0], slices, gfmt, tileMode, logSamples);
        const int32_t ret = sub_0e06ca0(&tex, &spec);
        RECON_ASSERTF(ret == 0, "ret == SCE_GNM_OK", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d", 0xab6,
                      "Cannot initialize GNM texture! error=%08x\n", ret);
        const uint64_t sizeAlign = sub_0e07220(&tex);
        const uint32_t size = (uint32_t)sizeAlign;
        if (size == 0)
            return NULL;
        const uint32_t memContext = pCtx->field_00;
        RECON_ASSERT(memContext <= 0x11 && ((0x26000u >> memContext) & 1),
                     "memContext == kAllocIoTexture || memContext == kAllocIoRenderTarget || memContext == "
                     "kAllocIoRenderTargetHeap",
                     NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d", 0xabc);
        uint8_t* pBase = NULL;
        if (Ndgi_UsageHasMemory(((const uint16_t*)pDesc)[5])) {
            Unk_AllocContext ctx;
            ctx.field_00 = pCtx->field_00;
            pBase = (uint8_t*)sub_0c813a0(size, &ctx, (uint32_t)(sizeAlign >> 32));
            RECON_ASSERTF(pBase, "baseAddress", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d", 0xac4,
                          "Ran out of %s memory!", pCtx->field_00 == 0xe ? "Texture" : "Render Target");
        }
        if (pInit != NULL && (pDesc[0] & 0xff0000000000ULL)) {
            for (uint32_t slice = 0; slice < pD[5]; ++slice) {
                for (uint32_t mip = 0; mip < pD[4]; ++mip) {
                    uint64_t surfaceOffset = 0;
                    uint64_t surfaceSize = 0;
                    sub_0cdc9f0(&surfaceOffset, &surfaceSize, &tex, mip, slice);
                    RECON_ASSERT(surfaceOffset + surfaceSize <= size,
                                 "surfaceOffset + surfaceSize <= sizeAlign.m_size", NDGI_DEVICE_FILE,
                                 "OrbisCreateTextureMap2d", 0xad1);
                    Unk_GpuTilingParams tp;
                    sub_0cdbb10(&tp, &tex, mip, slice);
                    sub_0cdd1b0(pBase + surfaceOffset, ((void* const*)pInit)[(pD[4] * slice + mip) * 2], &tp);
                }
            }
        }
        sub_0e081a0(&tex, (uint32_t)((uint64_t)pBase >> 8));
        sub_0e08d30(&tex, (*(const uint16_t*)(pD + 0xa) | 8) == 9 ? 0x10 : memType);
        sub_0e071d0(&tex, 0, pD[4] - 1);
        memcpy(pT + 0x20, pDesc, 0x10);
        tex.m_34 = size;
        tex.m_30 = pCtx->field_00;
        if ((uint8_t)gfmt == 0x26)
            *(uint32_t*)(pT + 0xc) = (*(const uint32_t*)(pT + 0xc) & 0xfffff000) | 0x324;
    }
    Unk_NdgiTexture2dObj* pNew = AddTextureMap2d((Unk_NdgiDevicePools*)&g_1961d20, &tex, usage != 0x50000);
    Ndgi_CountTextureMemory(pDesc, tex.m_34);
    return pNew;
}

// @func 0x00b3f400
// No direct callers.  The first argument is not read.
void* sub_0b3f400(void* p, const Unk_AllocContext* pCtx, const void* pData, uint32_t size, const uint64_t* pDesc)
{
    (void)p;
    Unk_AllocContext ctx = { pCtx->field_00 };
    return sub_0b3f430(&ctx, pData, size, pDesc);
}

// @func 0x00b3f430
// 'OrbisCreateTextureMap2d' [N assert function, lines 0xb1a..0xb54].  Creates a 2D
// texture object over memory the caller provides (pData, 'size' bytes; callers 0xb3f400,
// 0xb3f920) from a description: q0 width (16), height (16), mip count (8), slice count (8),
// ndgi format (16); q1 sample count (8), usage (16), bit 37 render target, bit 38 depth,
// bit 50 cube (slices / 6), bit 61 memory type 0x6e over 0x6d, bit 62 linear (tile mode 8).
// NULL when the tile mode cannot be computed or the texture size is 0.  For format 0x26 the
// channel selects are forced to 0x324.  'size' is recorded at +0x34 and counted into
// g_1a391f0 (render targets [2], depth [3], others [0]; high-water marks four entries on).
// The object is added like AddTextureMap2d (pooled unless usage 5).
void* sub_0b3f430(const Unk_AllocContext* pCtx, const void* pData, uint32_t size, const uint64_t* pDesc)
{
    const uint8_t* pD = (const uint8_t*)pDesc;
    RECON_ASSERT(!((pDesc[0] & 0xfe00000000ULL) && (pDesc[1] & 0xfe) >= 2),
                 "desc.m_mipLevels <= 1 || desc.m_sampleCount <= 1", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d",
                 0xb1a);
    const uint64_t usage = pDesc[1] & 0xffff0000;
    RECON_ASSERT((uint8_t)pDesc[1] < 9, "desc.m_sampleCount <= 8", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d",
                 0xb1e);
    const uint32_t logSamples = Ndgi_LogSamples((uint8_t)pDesc[1]);
    const uint64_t q1 = pDesc[1];
    const bool cube = (q1 & 0x4000000000000ULL) != 0;
    Unk_NdgiTexture2dObj tex;
    memset(&tex, 0, sizeof(tex));
    uint32_t slices = (uint8_t)(pDesc[0] >> 40);
    if (cube)
        slices /= 6;
    const uint32_t gfmt = GetFormat((uint32_t)(pDesc[0] >> 48));
    uint32_t tileMode;
    if (pD[0xf] & 0x40) {
        tileMode = 8;
    } else if (sub_0cd2410(sub_0e091d0(), &tileMode, 7, gfmt, 1) != 0) {
        return NULL;
    }
    Unk_GnmTexSpec spec;
    Ndgi_InitTexSpec2d(&spec, cube ? 0xb : (logSamples != 0 ? 0xf : 0xd), pDesc[0], slices, gfmt, tileMode, logSamples);
    const int32_t ret = sub_0e06ca0(&tex, &spec);
    RECON_ASSERTF(ret == 0, "ret == SCE_GNM_OK", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d", 0xb4e,
                  "Cannot initialize GNM texture! error=%08x\n", ret);
    const uint32_t texSize = (uint32_t)sub_0e07220(&tex);
    if (texSize == 0)
        return NULL;
    RECON_ASSERT(texSize <= size, "sizeAlign.m_size <= size", NDGI_DEVICE_FILE, "OrbisCreateTextureMap2d", 0xb54);
    sub_0e081a0(&tex, (uint32_t)((uint64_t)pData >> 8));
    if ((*(const uint16_t*)(pD + 0xa) | 8) == 9)
        sub_0e08d30(&tex, 0x10);
    else
        sub_0e08d30(&tex, (uint32_t)((q1 >> 61) & 1) + 0x6d);
    sub_0e071d0(&tex, 0, pD[4] - 1);
    uint8_t* pT = (uint8_t*)&tex;
    memcpy(pT + 0x20, pDesc, 0x10);
    tex.m_34 = size;
    tex.m_30 = pCtx->field_00;
    if ((uint8_t)gfmt == 0x26)
        *(uint32_t*)(pT + 0xc) = (*(const uint32_t*)(pT + 0xc) & 0xfffff000) | 0x324;
    Ndgi_CountTextureMemory(pDesc, size);
    return AddTextureMap2d((Unk_NdgiDevicePools*)&g_1961d20, &tex, usage != 0x50000);
}

// @func 0x00b3f920
// Pre-tiled texture (CreatePreTiledTexture, UpdateStreamingState): *ppTex = the new object;
// non-zero when it is not NULL.  pDevice is not read.
// The original returns the comparison in AL [V 0xb3f946].
bool sub_0b3f920(void** ppTex, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const void* pData,
                     uint32_t size, const uint64_t* pDesc)
{
    (void)pDevice;
    Unk_AllocContext ctx = { pCtx->field_00 };
    void* tex = sub_0b3f430(&ctx, pData, size, pDesc);
    *ppTex = tex;
    return tex != NULL;
}

// @func 0x00b3f960
// Sets the GPU address of a 2D texture of type (desc bits 16..31) 7, 8 or 4 (Gnm setBaseAddress256).
void sub_0b3f960(void** ppTex, void* pData)
{
    if (((uint32_t)sub_0b3fa80(ppTex)->m_08 & 0xffff0000) == 0x70000 ||
        ((uint32_t)sub_0b3fa80(ppTex)->m_08 & 0xffff0000) == 0x80000 ||
        ((uint32_t)sub_0b3fa80(ppTex)->m_08 & 0xffff0000) == 0x40000) {
        if (*ppTex)
            sub_0e081a0(*ppTex, (uint32_t)((uint64_t)pData >> 8));
    }
}

// @func 0x00b3fa80
// [N assert function 'GetDesc', line 0xbf8]
const Unk_NdgiTexDesc* sub_0b3fa80(void* const* ppTex)
{
    void* const& m_pNdgiObject = *ppTex;
    RECON_ASSERT(m_pNdgiObject, "m_pNdgiObject", NDGI_DEVICE_FILE, "GetDesc", 0xbf8);
    return (const Unk_NdgiTexDesc*)((uint8_t*)m_pNdgiObject + 0x20);
}

// @func 0x00b3fb90
// [N assert function 'SetDesc', line 0xbf2]
void sub_0b3fb90(void* const* ppTex, const Unk_NdgiTexDesc* pDesc)
{
    void* const& m_pNdgiObject = *ppTex;
    RECON_ASSERT(m_pNdgiObject, "m_pNdgiObject", NDGI_DEVICE_FILE, "SetDesc", 0xbf2);
    *(Unk_NdgiTexDesc*)((uint8_t*)m_pNdgiObject + 0x20) = *pDesc;
}

// @func 0x00b3fdf0
// Copies size bytes to pBase + the texture's GPU address.
void sub_0b3fdf0(void** ppTex, uint8_t* pBase, uint64_t size, const void* pSrc)
{
    uint64_t addr = (uint64_t)sub_0e08a60(*ppTex) << 8;
    memcpy(pBase + addr, pSrc, size);
}

// @func 0x00b3fe30
uint32_t sub_0b3fe30(void** ppObj)
{
    uint8_t* p = (uint8_t*)*ppObj;
    if (p == NULL)
        return 0;
    return *(uint32_t*)(p + 0x34);
}

// ---- video out -------------------------------------------------------------------------------

// @func 0x00b3c620
uint32_t sub_0b3c620(void)
{
    g_1a38db0 = sceVideoOutOpen(0, 0, 0, NULL);
    sub_0c823c0(NULL);
    return 0;
}

// Flip-thread state (TU 1313 .bss): the next frame number whose flip tick is still to be stamped.
static int64_t g_1a39190;

// @func 0x00b3c650
// 'FlipHandler' thread entry (started by 0xb3ae90): waits on the flip queue g_1a39188
// (1 ms timeout unless g_181a770[+0x7ce] is set) for up to 8 events.  For a flip event (filter
// -13) the event data >> 16 is the frame number: every frame from g_1a39190 to it gets the
// current TSC at +0x9e0 of its frame parameters, and when that frame (> 0) has a float ring at
// +0xa10, the time since the previous frame's tick, in seconds, is pushed into it under the
// spin lock at +0xa18.  Any other event is reported with the time since start-up.  Each batch
// ends with a broadcast of g_1a391d0.  A wait error is reported and ends the thread
// (sub_0c823c0(NULL)).  The argument is not read.
// INFERRED: +0xa10 / +0xa18 of the frame parameters are a ring pointer and a lock pointer
// (render.h has them as m_a10 and padding).
void* sub_0b3c650(void* arg)
{
    (void)arg;
    bool stop = false;
    while (!stop) {
        int32_t count = 0;
        uint32_t timeout = 1000;
        SceKernelEvent events[8];
        const int32_t ret = sceKernelWaitEqueue(g_1a39188, events, 8, &count, g_181a770[0x7ce] ? NULL : &timeout);
        if (ret == (int32_t)0x8002003c)   // timed out
            continue;
        if (ret != 0) {
            sub_0c84610(6);
            sub_0c84a70("Can't Read Flip EventQueue Properly - 0x%08X\n", ret);
            stop = true;
            continue;
        }
        for (int64_t i = 0; i < count; ++i) {
            const uint64_t delta = __builtin_ia32_rdtsc() - g_1b76778;
            const uint64_t freq = g_153d958;
            const uint64_t q = delta / freq;
            const int32_t filter = sceKernelGetEventFilter(&events[i]);
            if (filter != -13) {
                const float t = (float)q + (float)(delta - q * freq) / (float)freq;
                sub_0c84610(6);
                sub_0c84a70("%.7f - Unknown Event Occurred (%d)\n", (double)t, filter);
                continue;
            }
            const int64_t frame = (int64_t)sceKernelGetEventData(&events[i]) >> 16;
            const uint64_t now = __builtin_ia32_rdtsc();
            for (int64_t f = g_1a39190; f <= frame; ++f) {
                uint8_t* pParams = (uint8_t*)sub_09b1e60(f);
                if (pParams)
                    *(uint64_t*)(pParams + 0x9e0) = now;
            }
            g_1a39190 = frame + 1;
            uint8_t* pParams = (uint8_t*)sub_09b1e60(frame);
            if (frame <= 0 || *(Unk_FloatRing**)(pParams + 0xa10) == NULL)
                continue;
            volatile int64_t* pLock = *(volatile int64_t**)(pParams + 0xa18);
            Unk_SpinLockAcquire(pLock);
            const uint8_t* pPrev = (const uint8_t*)sub_09b1e60(frame - 1);
            Unk_FloatRing* ring = *(Unk_FloatRing**)(pParams + 0xa10);
            const uint64_t ticks = *(const uint64_t*)(pParams + 0x9e0) - *(const uint64_t*)(pPrev + 0x9e0);
            const uint64_t f2 = g_153d958;
            const uint64_t secs = ticks / f2;
            const float dt = (float)secs + (float)(ticks - secs * f2) / (float)f2;
            int32_t n = ring->count;
            int32_t write;
            if (n == ring->capacity) {
                write = ring->write;
                ring->count = n - 1;
                ring->start = ring->start + 1;
                if (ring->start - n >= 0)
                    ring->start -= n;
                n = n - 1;
            } else {
                write = ring->write;
            }
            ring->count = n + 1;
            ring->write = write + 1 == ring->capacity ? 0 : write + 1;
            ring->data[write] = dt;
            Unk_SpinLockRelease(pLock);
        }
        Lock(&g_1a391b0, 0xffffffff);
        Broadcast(&g_1a391d0, &g_1a391b0);
        Unlock(&g_1a391b0);
    }
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x00b3ca90
// Creates the immediate device context g_1a39198 (caller 0xb3ae90): 0xe888 bytes under
// allocation context 0x2e (align 0x80, no NULL assert), set up by 0xdd9a50, tagged 0xd01ebeaf / -1 at
// +0xe878 / +0xe87c [V 0xb3cada], then given three 0x400-aligned buffers (two of 0x400 bytes and one
// of sub_0dd5a20(0x80) bytes) through 0xdd9ab0, reset by 0xdd9b90 and configured with 0xdfcfa0
// values 1, 6 and 7.  Roles INFERRED.
void sub_0b3ca90(void)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x2e;
    Unk_GnmxGfxContext* pCtx = (Unk_GnmxGfxContext*)sub_0c81270(0xe888, &ctx, 0x80);
    sub_0dd9a50(pCtx);
    g_1a39198 = pCtx;
    *(uint32_t*)((uint8_t*)pCtx + 0xe878) = 0xd01ebeaf;
    *(uint32_t*)((uint8_t*)pCtx + 0xe87c) = 0xffffffff;
    Unk_AllocContext ctxA;
    ctxA.field_00 = 0x2e;
    void* pDcb = sub_0c812c0(0x400, &ctxA, 0x400);
    Unk_AllocContext ctxB;
    ctxB.field_00 = 0x2e;
    void* pCcb = sub_0c812c0(0x400, &ctxB, 0x400);
    const uint32_t size = sub_0dd5a20(0x80);
    Unk_AllocContext ctxC;
    ctxC.field_00 = 0x2e;
    void* pBuf = sub_0c812c0(size, &ctxC, 0x400);
    sub_0dd9ab0((Unk_GnmxGfxContext*)g_1a39198, pBuf, 0x80, pDcb, 0x400, pCcb, 0x400);
    sub_0dd9b90((Unk_GnmxGfxContext*)g_1a39198);
    sub_0dfcfa0((Unk_GnmxGfxContext*)g_1a39198, 1);
    sub_0dfcfa0((Unk_GnmxGfxContext*)g_1a39198, 6);
    sub_0dfcfa0((Unk_GnmxGfxContext*)g_1a39198, 7);
}

// @func 0x00b3cba0
int32_t sub_0b3cba0(void)
{
    int32_t ret = sceVideoOutSetFlipRate(g_1a38db0, *(int32_t*)((uint8_t*)g_1524a70.field_00 + 0x2f64) != 0);
    if (ret != 0) {
        sub_0c84610(6);   // MsgSetThreadChannel
        sub_0c84a70("sceVideoOutSetFlipRate failed: 0x%08X\n", ret);
    }
    return ret;
}

// @func 0x00b3cc00
// [N assert function 'DoesTvSupportHdr', line 0x6e6]
bool DoesTvSupportHdr(void)
{
    SceVideoOutDeviceCapabilityInfo info;
    int32_t ret = sceVideoOutGetDeviceCapabilityInfo_(g_1a38db0, &info, sizeof(info));
    RECON_ASSERTF(ret == 0, "ret == SCE_VIDEO_OUT_OK", NDGI_DEVICE_FILE, "DoesTvSupportHdr", 0x6e6,
                  "sceVideoOutGetDeviceCapabilityInfo failed: 0x%08X\n", ret);
    return (uint8_t)info.capability >> 7;
}

// @func 0x00b3cc90
// [N assert function 'DoesTvSupport4K', line 0x6f1]
bool DoesTvSupport4K(void)
{
    SceVideoOutResolutionStatus status;
    int32_t ret = sceVideoOutGetResolutionStatus(g_1a38db0, &status);
    RECON_ASSERTF(ret == 0, "ret == SCE_VIDEO_OUT_OK", NDGI_DEVICE_FILE, "DoesTvSupport4K", 0x6f1,
                  "sceVideoOutGetResolutionStatus failed: 0x%08X\n", ret);
    uint64_t size;   // both dimensions are read as one 8-byte word [V 0xb3cd0a]
    memcpy(&size, &status.fullWidth, sizeof(size));
    return (uint32_t)size > 1920 && (uint32_t)(size >> 32) > 1080;
}

// @func 0x00b3cd30
// 'InitSwapChain' [N, lines 0x6e6..0x775].  (Re)registers the three back buffers
// (g_17a1290 +0x7a00) with video out for display format 'format' (callers 0xa86a90, BeginFrame):
// 0x1c / 0x1d sRGB (pixel format 0x80002200; with g_181a770[+0x7d2] the output mode is reset to
// any), 0x5b 0x80000000, 0x64 0xc1060000, 0x65 HDR10 (0x88740000 with mode byte 6 = 0xc when the
// TV supports HDR and g_181a770 +0x7ec is set, else 0x88000000; the DoesTvSupportHdr check is
// inlined).  g_181a770[+0x7d2] records whether HDR output is on.  If buffers were registered, it
// waits for the previous frame's GPU work, flips to blank, waits for the flip and unregisters
// them (resubmitting every 33 ms while video out reports them busy).  Then it registers the new
// ones and sets the flip rate.  Unknown formats assert and are handled as 0x1c.  The other
// arguments are not read.
bool InitSwapChain(uint32_t a, uint32_t width, uint32_t height, uint32_t format, uint64_t h)
{
    (void)a;
    (void)width;
    (void)height;
    (void)h;
    uint8_t rt[3][0x40];
    void** pSurfaces = *(void***)(g_17a1290 + 0x7a00);
    for (int i = 0; i < 3; ++i)
        memcpy(rt[i], pSurfaces[i], 0x40);
    union {
        SceVideoOutDeviceCapabilityInfo info;
        SceVideoOutMode mode;
        SceVideoOutBufferAttribute attr;
    } u;
    uint32_t pixelFormat;
    bool hdr = false;
    switch (format) {
    case 0x5b:
        pixelFormat = 0x80000000;
        break;
    case 0x64:
        pixelFormat = 0xc1060000;
        break;
    case 0x65: {
        int32_t ret = sceVideoOutGetDeviceCapabilityInfo_(g_1a38db0, &u.info, sizeof(u.info));
        RECON_ASSERTF(ret == 0, "ret == SCE_VIDEO_OUT_OK", NDGI_DEVICE_FILE, "DoesTvSupportHdr", 0x6e6,
                      "sceVideoOutGetDeviceCapabilityInfo failed: 0x%08X\n", ret);
        const bool tvHdr = (int8_t)u.info.capability < 0;
        sceVideoOutModeSetAny_(&u.mode, sizeof(u.mode));
        pixelFormat = 0x88000000;
        if (tvHdr && *(const uint32_t*)(g_181a770 + 0x7ec) != 0) {
            pixelFormat = 0x88740000;
            hdr = true;
            u.mode.m_data[6] = 0xc;
        }
        ret = sceVideoOutConfigureOutputMode_(g_1a38db0, 0, &u.mode, NULL, 0x20, 0x10);
        RECON_ASSERTF(ret == 0, "ret == SCE_VIDEO_OUT_OK", NDGI_DEVICE_FILE, "InitSwapChain", 0x728,
                      "sceVideoOutConfigureOutputMode failed: 0x%08X\n", ret);
        break;
    }
    default:
        RECON_ASSERTF(false, NULL, NDGI_DEVICE_FILE, "InitSwapChain", 0x72d, "Unknown display format %d!", format);
        // falls through
    case 0x1c:
    case 0x1d:
        pixelFormat = 0x80002200;
        if (g_181a770[0x7d2]) {
            sceVideoOutModeSetAny_(&u.mode, sizeof(u.mode));
            const int32_t ret = sceVideoOutConfigureOutputMode_(g_1a38db0, 0, &u.mode, NULL, 0x20, 0x10);
            RECON_ASSERTF(ret == 0, "ret == SCE_VIDEO_OUT_OK", NDGI_DEVICE_FILE, "InitSwapChain", 0x736,
                          "sceVideoOutConfigureOutputMode failed: 0x%08X\n", ret);
        }
        break;
    }
    g_181a770[0x7d2] = hdr;
    const uint32_t dims = *(const uint32_t*)(rt[0] + 0x3c);
    const uint32_t pitch = (*(const uint32_t*)(rt[0] + 4) & 0x7ff) * 8 + 8;
    sceVideoOutSetBufferAttribute(&u.attr, pixelFormat, 0, 0, (uint16_t)dims, dims >> 16, pitch);
    void* addresses[3];
    for (int i = 0; i < 3; ++i)
        addresses[i] = (void*)((uint64_t)sub_0df7a60(rt[i]) << 8);
    if (g_1538320 >= 0) {
        if (*(const int64_t*)sub_09b1f00() > 0) {
            const int64_t prev = *(const int64_t*)sub_09b1f00() - 1;
            Unk_1972cd0* pFrame = sub_0b28560((uint32_t)prev);
            while (*(const int64_t*)pFrame->m_20 != prev)
                sub_0c823f0(1);
        }
        int32_t ret = sceVideoOutSubmitFlip(g_1a38db0, -1, 1, 0);
        RECON_ASSERT(ret == 0, "ret == SCE_VIDEO_OUT_OK", NDGI_DEVICE_FILE, "InitSwapChain", 0x75d);
        do {
            sub_0c823f0(1);
            ret = sceVideoOutIsFlipPending(g_1a38db0);
            RECON_ASSERT(ret >= 0, "ret >= 0", NDGI_DEVICE_FILE, "InitSwapChain", 0x764);
        } while (ret > 0);
        while ((ret = sceVideoOutUnregisterBuffers(g_1a38db0, g_1538320)) == (int32_t)0x80290009) {
            sub_0c823f0(0x21);
            sceVideoOutSubmitFlip(g_1a38db0, -1, 1, 0);
        }
        RECON_ASSERT(ret == 0, "ret == SCE_VIDEO_OUT_OK", NDGI_DEVICE_FILE, "InitSwapChain", 0x775);
    }
    g_1538320 = sceVideoOutRegisterBuffers(g_1a38db0, 0, addresses, 3, &u.attr);
    if (g_1538320 < 0) {
        sub_0c84610(6);
        sub_0c84a70("sceVideoOutRegisterBuffers failed");
        return false;
    }
    const int32_t ret = sceVideoOutSetFlipRate(g_1a38db0, *(int32_t*)((uint8_t*)g_1524a70.field_00 + 0x2f64) != 0);
    if (ret != 0) {
        sub_0c84610(6);
        sub_0c84a70("sceVideoOutSetFlipRate failed: 0x%08X\n", ret);
        return false;
    }
    return true;
}

// ---- submission ------------------------------------------------------------------------------

// @func 0x00b3d300
// Packet filter (function pointer passed by 0xb3ac80).  For a SET_CONTEXT_REG packet
// (opcode 0x69) every register written is looked up among eleven cached registers (byte
// offsets 0x70c, 0x710, 0x714, 0x6e0, 0x81c, 0x6c4, 0x6cc, 0x6d0, 0x6d8, 0x80c, 0x23c -> slots 0..10)
// and stored in the cache.  When every register of the packet was cached with the same value
// already, the packet is overwritten with a NOP of the same length.  Quirk kept: a packet with
// a register count of 0 always becomes a NOP [V 0xb3d326].  Later registers are still stored
// once the packet is known not to be redundant.
void sub_0b3d300(uint32_t* pPacket, Unk_NdgiCtxRegCache* pCache)
{
    if ((pPacket[0] & 0xff00) != 0x6900)
        return;
    if ((pPacket[0] & 0x3fff0000) != 0) {
        uint64_t reg = (uint64_t)pPacket[1] << 2;
        bool redundant = true;
        for (int64_t i = 0; i < (int64_t)((pPacket[0] >> 16) & 0x3fff); i++, reg += 4) {
            const uint32_t value = pPacket[2 + i];
            int slot;
            switch (reg) {
            case 0x70c: slot = 0; break;
            case 0x710: slot = 1; break;
            case 0x714: slot = 2; break;
            case 0x6e0: slot = 3; break;
            case 0x81c: slot = 4; break;
            case 0x6c4: slot = 5; break;
            case 0x6cc: slot = 6; break;
            case 0x6d0: slot = 7; break;
            case 0x6d8: slot = 8; break;
            case 0x80c: slot = 9; break;
            case 0x23c: slot = 10; break;
            default:    slot = -1; break;
            }
            bool same = false;
            if (slot >= 0) {
                const uint64_t bit = 1ULL << slot;
                if (redundant && (pCache->m_valid & bit) != 0)
                    same = pCache->m_values[slot] == value;
                pCache->m_values[slot] = value;
                pCache->m_valid |= bit;
            }
            redundant = same;
        }
        if (!redundant)
            return;
    }
    const uint32_t count = (pPacket[0] >> 16) & 0x3fff;
    Unk_GnmCmdCursor cursor;
    cursor.m_pBegin = pPacket;
    cursor.m_pEnd = pPacket + count + 2;
    cursor.m_pCmd = pPacket;
    sub_0de8310(&cursor, count + 2);
}

// @func 0x00b3d630
// 'EnqueueContext' [N assert function name], compute overload.  Asserts the compute
// context is closed (sub_0b2d120, line 0x862) and adds its command buffer (+0x00) to the submit
// queue with mode -1, *ppArg and the context's +0x08 (callers AppendAsyncComputeJobs,
// 0xab2170, the thunk 0xb2d1e0).
void sub_0b3d630(void** ppCompute, void** ppArg)
{
    RECON_ASSERT(sub_0b2d120(ppCompute), "pComputeContext->Closed()", NDGI_DEVICE_FILE, "EnqueueContext", 0x862);
    Ndgi_SubmitQueue()->Add((Unk_GfxCmdBuffer*)ppCompute[0], -1, *ppArg, ppCompute[1]);
}

// ---- ndgi-orbis.cpp helpers (sub_0b28a30 / sub_0b28f30, roles UNRESOLVED) ----------------------

// @func 0x00b3d6a0
void sub_0b3d6a0(bool flag)
{
    sub_0b28a30(g_1a39198, flag);
    sub_0b28f30(g_19734e0);
}

// @func 0x00b3d6d0
void sub_0b3d6d0(void)
{
    sub_0b28a30(g_1a39198, 1);
    sub_0b28810();
    sub_0b28f30(g_19734e0);
}

// @func 0x00b3d700
// Spins on sub_0b28f30 until *pValue becomes 1 (plain reloads, no barrier) [V 0xb3d738].
void sub_0b3d700(volatile int64_t* pValue)
{
    sub_0b28a30(g_1a39198, 1);
    while (*pValue != 1)
        sub_0b28f30(g_19734e0);
}

// @func 0x00b3d750
// [N assert function 'WaitOnContextDone', line 0x8e5]  Waits until the frame block
// of `frame` has been submitted (+0x9d0 set), then until sub_09b2010 reports the frame done,
// waking on g_1a391d0 every 250 ms.  A wait of more than 2 s without a GPU stall (sub_09b33b0
// false) dumps the draw state and the hardware status and asserts; the time is measured again
// from the last stall.  Stores the GPU clock (Hz) in *pGpuClock [I role].
void WaitOnContextDone(int64_t frame, double* pGpuClock)
{
    Unk_FrameParams* pFrame = (Unk_FrameParams*)sub_09b1e60(frame);
    while (*(uint64_t*)((uint8_t*)pFrame + 0x9d0) == 0)
        sub_0c823f0(1);   // Thread::SleepMs
    uint64_t start = __builtin_ia32_rdtsc();
    Lock(&g_1a391b0, 0xffffffff);
    while (!sub_09b2010(frame)) {
        Wait(&g_1a391d0, &g_1a391b0, 0xfa);
        Unlock(&g_1a391b0);
        bool bStalled = sub_09b33b0();
        uint64_t now = __builtin_ia32_rdtsc();
        if (bStalled) {
            start = now;
        } else {
            uint64_t elapsed = now - start;
            uint64_t freq = g_153d958;
            uint64_t secs = elapsed / freq;
            if ((float)secs + (float)(elapsed - secs * freq) / (float)freq > 2.0f) {
                sub_103aac0((Unk_DrawContext*)pFrame);
                sub_0c84610(6);   // MsgSetThreadChannel
                sub_0c84a70("Dumping hardware status (look at target manager console):\n");
                sub_0e08f80(0);
                RECON_ASSERTF(false, NULL, NDGI_DEVICE_FILE, "WaitOnContextDone", 0x8e5,
                              "A frame did not complete in %.2f seconds.", 2.0);
                goto done;   // the mutex is not held here
            }
            _mm_pause();
        }
        Lock(&g_1a391b0, 0xffffffff);
    }
    Unlock(&g_1a391b0);
done:
    *pGpuClock = (double)sub_0e09220();
}

// ---- per-frame render-target entries of g_17a1290 (index = frame % 3) --------------------------

// ---- shader creation thunks (callers in ingame-shaders.cpp) --------------------------------
// Each one copies the memory type into an allocation context and calls the creator in TU 1311
// with the arguments reordered: (ppShader, pDevice, &ctx, pData, size, name), plus a zero stack
// argument.
// UNRESOLVED: the declarations of 0xb2a760, 0xb2b3d0 and 0xb2b050 do not take that seventh
// argument (0xb2a760 never reads it; 0xb2b050 is declared with four), so it is passed only to
// 0xb2ab40, where it is bPatchDepth.  The callee's bool result passes through in rax in the
// original; these thunks are declared void (unk/render.h).

// @func 0x00b3d9b0
void sub_0b3d9b0(Unk_GfxDevice* pDevice, const uint32_t* pMemType, void** ppShader, const void* pData,
                 uint64_t size, const char* name)
{
    Unk_AllocContext ctx = { *pMemType };
    patchShaderEnableInterpolationAtSample(ppShader, pDevice, &ctx, pData, size, name, false);
}

// @func 0x00b3d9e0
void sub_0b3d9e0(Unk_GfxDevice* pDevice, const uint32_t* pMemType, void** ppShader, const void* pData,
                 uint64_t size, const char* name)
{
    Unk_AllocContext ctx = { *pMemType };
    sub_0b2a760(ppShader, pDevice, &ctx, pData, size, name, false);
}

// @func 0x00b3da10
void sub_0b3da10(Unk_GfxDevice* pDevice, const uint32_t* pMemType, void** ppShader, const void* pData,
                 uint64_t size, const char* name)
{
    Unk_AllocContext ctx = { *pMemType };
    sub_0b2b3d0(ppShader, pDevice, &ctx, pData, size, name, false);
}

// @func 0x00b3da40
void sub_0b3da40(Unk_GfxDevice* pDevice, const uint32_t* pMemType, void** ppShader, const void* pData,
                 uint64_t size, const char* name)
{
    Unk_AllocContext ctx = { *pMemType };
    sub_0b2b050(ppShader, pDevice, &ctx, pData, size, name, false);
}

// @func 0x00b3da70
void* sub_0b3da70(void)
{
    int64_t frame = *(int64_t*)sub_09b1f00();
    return (*(void***)(g_17a1290 + 0x7a28))[(uint32_t)(frame % 3)];
}

// @func 0x00b3dab0
void* sub_0b3dab0(uint32_t index)
{
    int64_t frame = *(int64_t*)sub_09b1f00();
    return (*(void***)(g_17a1290 + 0x7a30))[(uint32_t)(frame % 3)];
}

// @func 0x00b3daf0
void* sub_0b3daf0(void)
{
    int64_t frame = *(int64_t*)sub_09b1f00();
    return (*(void***)(g_17a1290 + 0x7a38))[(uint32_t)(frame % 3)];
}

// ---- texture handles (a handle is one pointer, m_pNdgiObject) --------------------------------
// Parameter lists also from the calls below [V 0xb3fb11, 0xb3fe57].
void* sub_0b3e360(const Unk_AllocContext* pCtx, const uint64_t* pDesc, const void* pInit, void** ppSecond);
void* sub_0b3fe70(const Unk_AllocContext* pCtx, const uint64_t* pDesc, const void* pInit);

// @func 0x00b3fae0
// [N assert function 'Create', line 0xbde: 'pSecondTexture']
bool sub_0b3fae0(void** ppTex, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const uint64_t* pDesc,
                     void* a, void* b)
{
    void** pSecondTexture = (void**)b;
    void* pSecond = NULL;
    Unk_AllocContext ctx = *pCtx;
    void* pTex = sub_0b3e360(&ctx, pDesc, a, &pSecond);
    if (pTex != NULL && pSecond != NULL) {
        RECON_ASSERT(pSecondTexture, "pSecondTexture", NDGI_DEVICE_FILE, "Create", 0xbde);
        *ppTex = pTex;
        *pSecondTexture = pSecond;
        return true;
    }
    if (pTex != NULL) {
        *ppTex = pTex;
        return true;
    }
    *ppTex = NULL;
    return false;
}

// @func 0x00b3fbf0 sym=_Z11sub_0b3fbf0PPv
// Releases a 2D texture: unless its type (desc bits 16..31) is 7, 8 or 4, the GPU memory is
// freed and counted out of g_1a391f0; pool objects are also returned to the Texture2d pool.
void sub_0b3fbf0(void** ppTex)
{
    if (*ppTex == NULL)
        return;
    sub_0b2dbc0(ppTex);
    if (((uint32_t)sub_0b3fa80(ppTex)->m_08 & 0xffff0000) != 0x70000 &&
        ((uint32_t)sub_0b3fa80(ppTex)->m_08 & 0xffff0000) != 0x80000 &&
        ((uint32_t)sub_0b3fa80(ppTex)->m_08 & 0xffff0000) != 0x40000) {
        Unk_NdgiTexture2dObj* pObj = (Unk_NdgiTexture2dObj*)*ppTex;
        uint64_t size = pObj->m_34;
        uint32_t addr = sub_0e08a60(pObj);
        if (addr != 0) {
            uint32_t flags = ((Unk_NdgiTexture2dObj*)*ppTex)->m_00[11];
            if (flags & 0x20)
                g_1a391f0[2] -= size;
            else if (flags & 0x40)
                g_1a391f0[3] -= size;
            else
                g_1a391f0[0] -= size;
            sub_0c7cfe0("", 0, (const char*)pObj);   // UNRESOLVED: the object pointer is passed as the third argument
            Unk_AllocContext ctx;
            ctx.field_00 = ((Unk_NdgiTexture2dObj*)*ppTex)->m_30;
            sub_0c7e290(&ctx);
            sub_0c81070((void*)((uint64_t)addr << 8));
        }
        Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)&g_1961d20;
        Unk_NdgiTexture2dObj* pTex = (Unk_NdgiTexture2dObj*)*ppTex;
        if (pPools->m_textures2d.IsValid(pTex))
            sub_0b36470(&pPools->m_textures2d, pTex, pTex->m_34, (uint64_t)sub_0e08a60(pTex) << 8);
    }
    *ppTex = NULL;
}

// @func 0x00b3fe40
void* sub_0b3fe40(Unk_GfxDevice* pDevice, const uint32_t* pMemType, const uint64_t* pDesc, const void* pInit)
{
    Unk_AllocContext ctx;
    ctx.field_00 = *pMemType;
    return sub_0b3fe70(&ctx, pDesc, pInit);
}

// @func 0x00b3fe70
// 'OrbisCreateTextureMap3d' [N assert function, lines 0xc2d..0xc6f].  Creates a 3D
// texture object (callers 0xb3fe40, 0xb402d0) from a description: q0 width (16), height (16),
// depth (16), mip count (8, at most 1); q1 ndgi format (16), usage (16), bit 61 selects memory
// type 0x6e over 0x6d.  The tile mode is computed for a 3D texture of one sample; on failure a
// message is printed and NULL returned (the object is leaked).  NULL as well when the size is 0.
// GPU memory comes from the caller's context unless the usage is 4, 7 or 8; with pInit (one
// 16-byte record per mip, first qword the source) every mip is tiled into place.  The object
// keeps the description at +0x20, the context at +0x30 and the size at +0x34; the size is
// counted into g_1a391f0[0] with its high-water mark in g_1a391f0[4].
void* sub_0b3fe70(const Unk_AllocContext* pCtx, const uint64_t* pDesc, const void* pInit)
{
    const uint8_t* pD = (const uint8_t*)pDesc;
    RECON_ASSERT(!(pDesc[0] & 0xfe000000000000ULL), "desc.m_mipLevels <= 1", NDGI_DEVICE_FILE,
                 "OrbisCreateTextureMap3d", 0xc2d);
    Unk_NdgiTexture3dObj* pTex =
        AllocateTextureMap3d((Unk_NdgiDevicePools*)&g_1961d20, (pDesc[1] & 0xffff0000) != 0x50000);
    if (pTex == NULL)
        return NULL;
    const uint64_t q1 = pDesc[1];
    const uint32_t gfmt = GetFormat((uint16_t)q1);
    uint32_t tileMode;
    if (sub_0cd2410(sub_0e091d0(), &tileMode, 8, gfmt, 1) != 0) {
        puts("Cannot compute the tile mode for the texture");
        return NULL;
    }
    Unk_GnmTexSpec spec;
    sub_0e06c80(&spec);
    const uint64_t q0 = pDesc[0];
    spec.field_00 = 0xa;
    spec.field_04 = (uint16_t)q0;
    spec.field_08 = (uint32_t)q0 >> 16;
    spec.field_0c = (uint16_t)(q0 >> 32);
    spec.field_10 = 0;
    spec.field_14 = (uint8_t)(q0 >> 48);
    spec.field_18 = 1;
    spec.field_1c = gfmt;
    spec.field_20 = tileMode;
    spec.field_24 = sub_0e091d0();
    spec.field_28 = 0;
    const int32_t ret = sub_0e06ca0(pTex, &spec);
    RECON_ASSERTF(ret == 0, "ret == SCE_GNM_OK", NDGI_DEVICE_FILE, "OrbisCreateTextureMap3d", 0xc55,
                  "Cannot initialize GNM texture! error=%08x\n", ret);
    const uint64_t sizeAlign = sub_0e07220(pTex);
    const uint32_t size = (uint32_t)sizeAlign;
    if (size == 0)
        return NULL;
    uint8_t* pBase = NULL;
    if (Ndgi_UsageHasMemory(*(const uint16_t*)(pD + 0xa))) {
        Unk_AllocContext ctx;
        ctx.field_00 = pCtx->field_00;
        pBase = (uint8_t*)sub_0c813a0(size, &ctx, (uint32_t)(sizeAlign >> 32));
        RECON_ASSERT(pBase, "baseAddress", NDGI_DEVICE_FILE, "OrbisCreateTextureMap3d", 0xc61);
    }
    if (pInit != NULL && pD[6] != 0) {
        for (uint32_t mip = 0; mip < pD[6]; ++mip) {
            uint64_t surfaceOffset = 0;
            uint64_t surfaceSize = 0;
            sub_0cdc9f0(&surfaceOffset, &surfaceSize, pTex, mip, 0);
            Unk_GpuTilingParams tp;
            sub_0cdbb10(&tp, pTex, mip, 0);
            RECON_ASSERT(surfaceOffset + surfaceSize <= size, "surfaceOffset + surfaceSize <= sizeAlign.m_size",
                         NDGI_DEVICE_FILE, "OrbisCreateTextureMap3d", 0xc6f);
            sub_0cdd1b0(pBase + surfaceOffset, ((void* const*)pInit)[mip * 2], &tp);
        }
    }
    sub_0e081a0(pTex, (uint32_t)((uint64_t)pBase >> 8));
    if ((*(const uint16_t*)(pD + 0xa) | 8) == 9)
        sub_0e08d30(pTex, 0x10);
    else
        sub_0e08d30(pTex, (uint32_t)((q1 >> 61) & 1) + 0x6d);
    sub_0e071d0(pTex, 0, pD[6] - 1);
    pTex->m_34[0] = size;
    memcpy((uint8_t*)pTex + 0x20, pDesc, 0x10);
    pTex->m_30 = pCtx->field_00;
    g_1a391f0[0] += size;
    if (g_1a391f0[0] > g_1a391f0[4])
        g_1a391f0[4] = g_1a391f0[0];
    return pTex;
}

// @func 0x00b402d0
// [N assert function 'Create', line 0xcab]
bool sub_0b402d0(void** ppObj, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const uint64_t* pDesc,
                     void* a)
{
    RECON_ASSERT(*ppObj == NULL, "m_pNdgiObject == NULL", NDGI_DEVICE_FILE, "Create", 0xcab);
    Unk_AllocContext ctx = *pCtx;
    *ppObj = sub_0b3fe70(&ctx, pDesc, a);
    return *ppObj != NULL;
}

// @func 0x00b40360
// [N assert function 'SetDesc', line 0xcbd] (3D texture handle)
void sub_0b40360(void* const* ppObj, const Unk_NdgiTexDesc* pDesc)
{
    void* const& m_pNdgiObject = *ppObj;
    RECON_ASSERT(m_pNdgiObject, "m_pNdgiObject", NDGI_DEVICE_FILE, "SetDesc", 0xcbd);
    *(Unk_NdgiTexDesc*)((uint8_t*)m_pNdgiObject + 0x20) = *pDesc;
}

// @func 0x00b403c0
// [N assert function 'GetDesc', line 0xcc3] (3D texture handle)
const Unk_NdgiTexDesc* sub_0b403c0(void* const* ppObj)
{
    void* const& m_pNdgiObject = *ppObj;
    RECON_ASSERT(m_pNdgiObject, "m_pNdgiObject", NDGI_DEVICE_FILE, "GetDesc", 0xcc3);
    return (const Unk_NdgiTexDesc*)((uint8_t*)m_pNdgiObject + 0x20);
}

// @func 0x00b40420
// Releases a 3D texture (GPU memory counted out of g_1a391f0[0], pool slot returned).
void sub_0b40420(void** ppObj)
{
    Unk_NdgiTexture3dObj* pObj = (Unk_NdgiTexture3dObj*)*ppObj;
    if (pObj == NULL)
        return;
    uint64_t size = pObj->m_34[0];
    uint32_t addr = sub_0e08a60(pObj);
    if (addr != 0) {
        g_1a391f0[0] -= size;
        sub_0c7cfe0("", 0, (const char*)pObj);   // UNRESOLVED: as in sub_0b3fbf0
        Unk_AllocContext ctx;
        ctx.field_00 = ((Unk_NdgiTexture3dObj*)*ppObj)->m_30;
        sub_0c7e290(&ctx);
        sub_0c81070((void*)((uint64_t)addr << 8));
    }
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)&g_1961d20;
    Unk_NdgiTexture3dObj* pTex = (Unk_NdgiTexture3dObj*)*ppObj;
    if (pPools->m_textures3d.IsValid(pTex))
        sub_0b368c0(&pPools->m_textures3d, pTex);
    *ppObj = NULL;
}

// The handle argument of the next two functions is passed by value (one pointer) [V 0xb404db].
static NDGI_INLINE Unk_NdgiTexDesc Ndgi_GetDescByValue(void* m_pNdgiObject)
{
    RECON_ASSERT(m_pNdgiObject, "m_pNdgiObject", NDGI_DEVICE_FILE, "GetDesc", 0xbf8);
    return *(const Unk_NdgiTexDesc*)((uint8_t*)m_pNdgiObject + 0x20);
}

// @func 0x00b404d0
// A new texture with the description of pSrcTex and another format; first argument unread.
void* sub_0b404d0(void* pUnused, void* pSrcTex, uint16_t format)
{
    Unk_NdgiTexDesc desc = Ndgi_GetDescByValue(pSrcTex);
    desc.m_format = format;
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    return sub_0b3e360(&ctx, (const uint64_t*)&desc, NULL, NULL);
}

// @func 0x00b40550
// [N assert function 'CreateFeedbackTexture', line 0xcea]; pDevice unread.
bool CreateFeedbackTexture(void** ppTex, Unk_GfxDevice* pDevice, void* pSrcTex, uint16_t format)
{
    RECON_ASSERT(!*ppTex, "!m_pNdgiObject", NDGI_DEVICE_FILE, "CreateFeedbackTexture", 0xcea);
    Unk_NdgiTexDesc desc = Ndgi_GetDescByValue(pSrcTex);
    desc.m_format = format;
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    void* p = sub_0b3e360(&ctx, (const uint64_t*)&desc, NULL, NULL);
    if (p == NULL)
        return false;
    *ppTex = p;
    return true;
}

// ---- views and buffer handles ----------------------------------------------------------------
// Same-TU functions defined further down; parameters from abi [V].
void* sub_0b406d0(void* pTexture, uint32_t format);
void* sub_0b41750(void* p);

// @func 0x00b40620
// Read-back of a texture (caller 0xba2d00): untile mip 0 / slice 0 of the Gnm texture in *ppTex
// into pDst with the GpuAddress library, after checking the buffer is large enough.
void FinalizeReadBack(void** ppTex, void* pDst, uint32_t bufferSize)
{
    Unk_GpuTilingParams tp;
    sub_0cdbb10(&tp, *ppTex, 0, 0);
    uint64_t untiledSize;
    uint32_t align;
    sub_0cdc3e0(&untiledSize, &align, &tp);
    RECON_ASSERT((uint64_t)bufferSize >= untiledSize, "bufferSize >= untiledSize", NDGI_DEVICE_FILE,
                 "FinalizeReadBack", 0xd05);
    sub_0cdd540(pDst, (uint64_t)sub_0e08a60(*ppTex) << 8, &tp);
}

// @func 0x00b406c0
// pDevice unread; tail call.
void* sub_0b406c0(void* pDevice, void* pTexture, uint32_t format)
{
    return sub_0b406d0(pTexture, format);
}

// Defined below, next to their other users.
static inline Unk_NdgiResourceViewObj* Ndgi_AllocateShaderResource(uint32_t bPooled, uint32_t value);
static inline const Unk_NdgiTexDesc& Ndgi_GetDesc2d(void* m_pNdgiObject);

// 's_textureVramAllocator.IsValidPtr' [N]: inside the pages of g_19b3a00 (m_start +0x50, m_numPages
// +0x58, 16 KB each) [V 0xb40827..0xb4084e].
static inline bool Ndgi_IsVramAllocatorPtr(uint64_t addr)
{
    const uint64_t start = *(const uint64_t*)(g_19b3a00 + 0x50);
    const uint64_t numPages = *(const uint64_t*)(g_19b3a00 + 0x58);
    return start <= addr && addr < start + (numPages << 14);
}

// @func 0x00b406d0
// 'NdgiCreateTexture' [N assert function, line 0xd1e].  Texture view of a 2D texture
// in ndgi format 'format' (callers 0xb406c0, 0xb40af0).  When the format is the texture's own,
// or sub_0ddb920 rejects the new Gnm format, the view (type 2) points at the texture itself.
// Otherwise (type 10) a copy of the texture object is made with the new format in its
// description and in its T# (data / number format in dword 1, channel selects in dword 3) and
// added like AddTextureMap2d (pooled unless usage 5); NULL when the pool add fails (the view
// object is leaked then [V 0xb40a98]).  Textures in the VRAM allocator are asserted against.
// sub_0b40af0 passes its 'mips' argument here: it is compared with the format [V 0xb4077b].
void* sub_0b406d0(void* pTex, uint32_t format)
{
    const bool bPooled = (Ndgi_GetDesc2d(pTex).m_08 & 0xffff0000) != 0x50000;
    uint32_t newFormat = GetFormat(format);
    const Unk_NdgiTexDesc* pDesc = &Ndgi_GetDesc2d(pTex);
    const bool reinterpret = pDesc->m_format != format && sub_0ddb920(&newFormat);
    Unk_NdgiResourceViewObj* pResource = Ndgi_AllocateShaderResource(bPooled, reinterpret * 8 + 2);
    if (!reinterpret) {
        pResource->m_08 = (uint64_t)pTex;
        return pResource;
    }
    Unk_NdgiTexture2dObj tex;
    memset(&tex, 0, sizeof(tex));
    uint8_t* pDst = (uint8_t*)&tex;
    const uint64_t base = (uint64_t)sub_0e08a60(pTex) << 8;
    RECON_ASSERTF(!Ndgi_IsVramAllocatorPtr(base),
                  "!s_textureVramAllocator.IsValidPtr(textureMap.Get()->m_texture.getBaseAddress())",
                  NDGI_DEVICE_FILE, "NdgiCreateTexture", 0xd1e, "Views into vram allocator not supported yet - PKE");
    Ndgi_GetDesc2d(pTex);
    memcpy(pDst + 0x20, pDesc, 0x10);
    *(uint16_t*)(pDst + 0x26) = (uint16_t)format;
    memcpy(pDst, pTex, 0x20);   // the T#
    uint32_t gfmt = GetFormat(format);
    uint32_t* pWords = (uint32_t*)pDst;
    pWords[1] = (pWords[1] & 0xc00fffff) | ((gfmt & 0x3f) << 20) | ((gfmt << 18) & 0x3c000000);
    uint32_t w3 = pWords[3] & 0xfffff000;
    w3 |= sub_0ddf8b0(&gfmt, 0) & 7;
    w3 |= (sub_0ddf8b0(&gfmt, 1) & 7) << 3;
    w3 |= (sub_0ddf8b0(&gfmt, 2) & 7) << 6;
    w3 |= (sub_0ddf8b0(&gfmt, 3) & 7) << 9;
    pWords[3] = w3;
    tex.m_30 = 0;
    Unk_NdgiTexture2dObj* pNew = AddTextureMap2d((Unk_NdgiDevicePools*)&g_1961d20, &tex, bPooled);
    if (pNew == NULL)
        return NULL;
    pResource->m_08 = (uint64_t)pNew;
    return pResource;
}

// The ndgi format of a texture object (+0x26) ('textureMap.GetDesc().m_format' [N]): bits 48..63
// of the description's first word, compared with kNumFormats as a 64-bit value [V movzx word
// +0x26; cmp rax, 0x67 at 0xb40bc6, like the 3D form below].
static inline uint64_t Ndgi_TextureFormat(const void* pTex)
{
    return *(const uint64_t*)((const uint8_t*)pTex + 0x20) >> 48;
}

// 0xb406d0 (view creation): parameter list also from the call [V 0xb40b8e].
void* sub_0b406d0(void* pTex, uint32_t mips);

// @func 0x00b40af0
// View Create (assert function 'Create', lines 0xd5e / 0xd5f): only when the handle is still
// empty.  pDevice and the last argument are not read.
// Returns a bool in al [V 0xb40b96].
bool sub_0b40af0(void** ppView, Unk_GfxDevice* pDevice, void* pTex, uint32_t mips, uint32_t a)
{
    (void)pDevice;
    (void)a;
    RECON_ASSERT(pTex && Ndgi_TextureFormat(pTex) < 0x67,
                 "textureMap.Get() != NULL && textureMap.GetDesc().m_format < kNumFormats", NDGI_DEVICE_FILE,
                 "Create", 0xd5e);
    RECON_ASSERT(*ppView == NULL, "m_pNdgiObject == NULL", NDGI_DEVICE_FILE, "Create", 0xd5f);
    if (*ppView)
        return false;
    *ppView = sub_0b406d0(pTex, mips);
    return true;
}

// @func 0x00b40bb0
// Point an existing view (+0x08) at another texture; false when the handle is empty.
bool UpdateMap(void** ppView, void* pTexture)
{
    RECON_ASSERT(pTexture && Ndgi_TextureFormat(pTexture) < 0x67,
                 "textureMap.Get() != NULL && textureMap.GetDesc().m_format < kNumFormats", NDGI_DEVICE_FILE,
                 "UpdateMap", 0xd6e);
    void* view = *ppView;
    if (!view)
        return false;
    *(void**)((uint8_t*)view + 8) = pTexture;
    return true;
}

// @func 0x00b40c20
// 'CreateMip' [N assert function, lines 0xd7a / 0xd7b] for a 2D texture.  Creates a
// view (type 6) of mip 'mip' and array slice 'slice' of pTex (callers CreateTexture 0xabc690 and
// 0xabc160): a copy of pTex's object whose description has the shifted sizes (at least 1), one
// mip and at least one slice, whose T# is limited to that mip (sub_0e071d0) and to that slice
// (base and last array index in dword 5), added like AddTextureMap2d (pooled unless pTex's usage
// is 5).  Textures inside the VRAM allocator g_19b3a00 are asserted against ('Views into vram
// allocator not supported yet', line 0xd3a).  pDevice and a are not read.  Original bug kept: a
// failed pool add leaks the view object and returns true with *ppView NULL [V 0xb40f0d].
// a6 (the callers' seventh argument, on the stack) is never read.  UNRESOLVED: the original
// returns a bool in al; unk/render.h declares uint32_t.
bool sub_0b40c20(void** ppView, Unk_GfxDevice* pDevice, void* pTex, uint32_t a, uint32_t slice, uint32_t mip,
                     uint32_t a6)
{
    (void)pDevice;
    (void)a;
    (void)a6;
    RECON_ASSERT(pTex && Ndgi_TextureFormat(pTex) < 0x67,
                 "textureMap.Get() != NULL && textureMap.GetDesc().m_format < kNumFormats", NDGI_DEVICE_FILE,
                 "CreateMip", 0xd7a);
    RECON_ASSERT(*ppView == NULL, "m_pNdgiObject == NULL", NDGI_DEVICE_FILE, "CreateMip", 0xd7b);
    if (*ppView)
        return false;
    const bool bPooled = (Ndgi_GetDesc2d(pTex).m_08 & 0xffff0000) != 0x50000;
    const uint64_t base = (uint64_t)sub_0e08a60(pTex) << 8;
    RECON_ASSERTF(!Ndgi_IsVramAllocatorPtr(base),
                  "!s_textureVramAllocator.IsValidPtr(srcTextureMap.Get()->m_texture.getBaseAddress())",
                  NDGI_DEVICE_FILE, "NdgiCreateTextureMip", 0xd3a, "Views into vram allocator not supported yet - PKE");
    Unk_NdgiResourceViewObj* pResource = Ndgi_AllocateShaderResource(bPooled, 6);
    Unk_NdgiTexture2dObj tex;
    memset(&tex, 0, sizeof(tex));
    const uint8_t* pSrc = (const uint8_t*)pTex;
    uint8_t* pDst = (uint8_t*)&tex;
    const uint64_t dims = *(const uint64_t*)(pSrc + 0x20);
    *(uint64_t*)(pDst + 0x28) = *(const uint64_t*)(pSrc + 0x28);
    uint32_t w = (uint16_t)dims >> mip;
    if (w <= 1)
        w = 1;
    uint32_t h = ((uint32_t)dims >> 16) >> mip;
    if (h <= 1)
        h = 1;
    const uint64_t slices = dims & 0xff0000000000ULL;
    *(uint64_t*)(pDst + 0x20) = (uint64_t)(uint16_t)w | ((uint64_t)h << 16) | 0x100000000ULL |
                                (slices != 0 ? slices : 0x10000000000ULL) | (dims & 0xffff000000000000ULL);
    memcpy(pDst, pSrc, 0x20);   // the T#
    sub_0e071d0(&tex, mip, mip);
    uint32_t* pWord5 = (uint32_t*)(pDst + 0x14);
    *pWord5 = (*pWord5 & 0xfc000000) | ((slice << 13) & 0x3ffe000) | (slice & 0x1fff);
    tex.m_30 = 0;
    Unk_NdgiTexture2dObj* pNew = AddTextureMap2d((Unk_NdgiDevicePools*)&g_1961d20, &tex, bPooled);
    if (pNew == NULL) {
        *ppView = NULL;
        return true;
    }
    pResource->m_08 = (uint64_t)pNew;
    *ppView = pResource;
    return true;
}

// ---- view / texture handle accessors (o55-ndgi-1) -------------------------------------------
// A view handle is one pointer to a 0x10-byte resource view (Unk_NdgiResourceViewObj): dword 0
// holds the view type in bits 0..1 (1 buffer view [V 0xb439b5], 2 and 3 texture views), +0x08
// the viewed object (a Gnm texture for types 2 / 3, a buffer descriptor otherwise).

static inline uint32_t Ndgi_ViewType(const void* pView)
{
    return *(const uint32_t*)pView & 3;
}

// The Gnm texture of a texture view, NULL for other views [V 0xb43bee..0xb43bfd].
static inline const Unk_TSharp32* Ndgi_ViewTexture(const void* pView)
{
    const Unk_TSharp32* pTex = NULL;
    uint32_t type = Ndgi_ViewType(pView);
    // Q14: the two texture view types are tested separately (cmp 3, cmp 2 [V 0xb43bf3]); one
    // combined test folds into a single compare.
    if (type == 2)
        pTex = *(const Unk_TSharp32* const*)((const uint8_t*)pView + 8);
    else if (type == 3)
        pTex = *(const Unk_TSharp32* const*)((const uint8_t*)pView + 8);
    return pTex;
}

// AllocateShaderResource (0xb389f0) as inlined into its callers below: the NULL store after a
// failed assert lets the compiler end that path with ud2 [V 0xb43a00].
static NDGI_INLINE Unk_NdgiResourceViewObj* Ndgi_AllocateShaderResource(uint32_t bPooled, uint32_t value)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)&g_1961d20;
    Unk_NdgiResourceViewObj* pResource;
    if (bPooled) {
        pResource = sub_0b38a80(&pPools->m_views);
    } else {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x44;
        pResource = (Unk_NdgiResourceViewObj*)sub_0c81270(sizeof(Unk_NdgiResourceViewObj), &ctx, 0x10);
    }
    RECON_ASSERT(pResource, "pResource", NDGI_DEVICE_FILE, "AllocateShaderResource", 0x37e);
    pResource->m_00 = value;
    pResource->m_04 = 0xffffffff;
    return pResource;
}

// Buffer type: the low 16 bits of the descriptor word at +0x18 (compared as 64 bits [V 0xb4397d]).
static inline uint64_t Ndgi_BufferType(const void* pBuffer)
{
    return ((const Unk_NdgiBufferDesc*)((const uint8_t*)pBuffer + 0x10))->field_08 & 0xffff;
}

// ---- texture views and UAVs (o55-ndgi-1) ------------------------------------------------------
// Resource view types (dword 0, Unk_NdgiResourceViewObj::m_00 'm_type' [N GetVSharp]): 1 buffer
// ('kOsrBufferRef' [N]), 2 RW texture (NdgiCreateRwBuffer), 3 texture view; 6, 7 and 0xa are
// released by sub_0b41620 / sub_0b421e0 with their texture.  m_04 is 'm_counterIndex' [N] for
// RW buffers, else ~0; +0x08 the viewed object ('u_pBuffer' [N] for buffers).

// Descriptor of the texture objects whose GetDesc asserts at line 0xcc3 (the 0xcbd / 0xcc3 handle
// class, '3D' in this file): +0x08 low 16 bits the format ('m_format' [N], 64-bit compares
// [V 0xb4110a]), bits 16..31 the usage ('m_usage' [N]; 5 = heap objects, context 0x44).
// FILE-LOCAL.
struct Unk_NdgiTex3dDesc
{
    uint8_t  pad_00[8];
    uint64_t m_08;
};

static NDGI_INLINE const Unk_NdgiTex3dDesc& Ndgi_GetDesc3d(void* m_pNdgiObject)
{
    RECON_ASSERT(m_pNdgiObject, "m_pNdgiObject", NDGI_DEVICE_FILE, "GetDesc", 0xcc3);
    return *(const Unk_NdgiTex3dDesc*)((uint8_t*)m_pNdgiObject + 0x20);
}

static inline uint64_t Ndgi_Tex3dFormat(const void* pTex)
{
    return ((const Unk_NdgiTex3dDesc*)((const uint8_t*)pTex + 0x20))->m_08 & 0xffff;
}

// The texture view (type 3) of a 0xcc3-class texture; heap view when its usage is 5.
static NDGI_INLINE Unk_NdgiResourceViewObj* Ndgi_CreateTexture3dView(void* pTex)
{
    bool bPooled = (Ndgi_GetDesc3d(pTex).m_08 & 0xffff0000) != 0x50000;
    Unk_NdgiResourceViewObj* pResource = Ndgi_AllocateShaderResource(bPooled, 3);
    pResource->m_08 = (uint64_t)pTex;
    return pResource;
}

// @func 0x00b41010
// Texture view of pTexture (caller post-lut.cpp); pDevice and format are not read.
void* sub_0b41010(Unk_GfxDevice* pDevice, void* pTexture, uint32_t format)
{
    (void)pDevice;
    (void)format;
    return Ndgi_CreateTexture3dView(pTexture);
}

// @func 0x00b410f0
// [N assert function 'Create', lines 0xdcb / 0xdcc] The same view into an empty handle.
bool sub_0b410f0(void** ppView, Unk_GfxDevice* pDevice, void* pObj, uint32_t a, uint32_t b)
{
    (void)pDevice;
    (void)a;
    (void)b;
    RECON_ASSERT(pObj && Ndgi_Tex3dFormat(pObj) < 0x67,
                 "textureMap.Get() != NULL && textureMap.GetDesc().m_format < kNumFormats", NDGI_DEVICE_FILE,
                 "Create", 0xdcb);
    RECON_ASSERT(*ppView == NULL, "m_pNdgiObject == NULL", NDGI_DEVICE_FILE, "Create", 0xdcc);
    if (*ppView)
        return false;
    *ppView = Ndgi_CreateTexture3dView(pObj);
    return true;
}

// @func 0x00b41260
// 'CreateMip' [N assert function, lines 0xddb / 0xddc] for a 3D texture.  Creates a
// view (type 7) of mip 'mip' of pTex: a new Texture3d object whose description is pTex's with
// the sizes shifted down (at least 1) and one mip, initialised as a Gnm 3D texture
// ('NdgiCreateTextureMip', line 0xdb5) with pTex's data format, tile mode and (for multisampled
// T# types) fragment count, and pointed at that mip's memory inside pTex.  Pooled unless pTex's
// usage is 5.  pDevice and a are not read.  Original bug kept: when the texture object cannot
// be allocated the view object is leaked and true is returned with *ppView NULL [V 0xb41418].
bool sub_0b41260(void** ppView, Unk_GfxDevice* pDevice, void* pTex, uint32_t a, uint32_t mip)
{
    (void)pDevice;
    (void)a;
    RECON_ASSERT(pTex && Ndgi_Tex3dFormat(pTex) < 0x67,
                 "textureMap.Get() != NULL && textureMap.GetDesc().m_format < kNumFormats", NDGI_DEVICE_FILE,
                 "CreateMip", 0xddb);
    RECON_ASSERT(*ppView == NULL, "m_pNdgiObject == NULL", NDGI_DEVICE_FILE, "CreateMip", 0xddc);
    if (*ppView)
        return false;
    const bool bPooled = (Ndgi_GetDesc3d(pTex).m_08 & 0xffff0000) != 0x50000;
    Unk_NdgiResourceViewObj* pResource = Ndgi_AllocateShaderResource(bPooled, 7);
    Unk_NdgiTexture3dObj* pNew = AllocateTextureMap3d((Unk_NdgiDevicePools*)&g_1961d20, bPooled);
    if (pNew == NULL) {
        *ppView = NULL;
        return true;
    }
    const uint8_t* pSrc = (const uint8_t*)pTex;
    uint8_t* pDst = (uint8_t*)pNew;
    const uint64_t dims = *(const uint64_t*)(pSrc + 0x20);
    *(uint64_t*)(pDst + 0x28) = *(const uint64_t*)(pSrc + 0x28);
    uint32_t w = (uint16_t)dims >> mip;
    if (w <= 1)
        w = 1;
    uint32_t h = ((uint32_t)dims >> 16) >> mip;
    if (h <= 1)
        h = 1;
    uint32_t d = (uint16_t)(dims >> 32) >> mip;
    if (d <= 1)
        d = 1;
    *(uint64_t*)(pDst + 0x20) = (uint64_t)(uint16_t)w | ((uint64_t)h << 16) | ((uint64_t)(d & 0xffff) << 32) |
                                0x1000000000000ULL;
    Unk_GnmTexSpec spec;
    sub_0e06c80(&spec);
    spec.field_00 = 0xa;
    spec.field_04 = *(const uint16_t*)(pDst + 0x20);
    spec.field_08 = *(const uint16_t*)(pDst + 0x22);
    spec.field_0c = *(const uint16_t*)(pDst + 0x24);
    spec.field_10 = 0;
    spec.field_14 = pDst[0x26];
    spec.field_18 = 1;
    spec.field_1c = sub_0e073b0(pTex);
    const uint32_t word3 = *(const uint32_t*)(pSrc + 0xc);
    spec.field_20 = (word3 >> 20) & 0x1f;
    spec.field_24 = sub_0e091d0();
    spec.field_28 = word3 > 0xdfffffff ? (word3 >> 16) & 0xf : 0;
    const int32_t ret = sub_0e06ca0(pNew, &spec);
    RECON_ASSERTF(ret == 0, "ret == SCE_GNM_OK", NDGI_DEVICE_FILE, "NdgiCreateTextureMip", 0xdb5,
                  "Cannot initialize GNM texture! error=%08x\n", ret);
    uint64_t offset, size;
    sub_0cdc9f0(&offset, &size, pTex, mip, 0);
    sub_0e081a0(pNew, (uint32_t)((((uint64_t)sub_0e08a60(pTex) << 8) + offset) >> 8));
    sub_0e08d30(pNew, sub_0e08db0(pTex));
    pNew->m_30 = 0;
    pResource->m_08 = (uint64_t)pNew;
    *ppView = pResource;
    return true;
}

// @func 0x00b41620
// Releases a view: debug side-table release (sub_0b2dde0, TU 1311), then for view types 6 / 0xa
// the 2D texture and for type 7 the 0xcc3-class texture when they are pool objects, then the
// view's own pool slot.
void sub_0b41620(void** ppView)
{
    if (*ppView == NULL)
        return;
    sub_0b2dde0(ppView);
    Unk_NdgiResourceViewObj* pView = (Unk_NdgiResourceViewObj*)*ppView;
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)&g_1961d20;
    switch (pView->m_00) {
    case 6:
    case 0xa: {
        Unk_NdgiTexture2dObj* pTex = (Unk_NdgiTexture2dObj*)pView->m_08;
        if (pPools->m_textures2d.IsValid(pTex))
            sub_0b36470(&pPools->m_textures2d, pTex, pTex->m_34, (uint64_t)sub_0e08a60(pTex) << 8);
        break;
    }
    case 7: {
        Unk_NdgiTexture3dObj* pTex = (Unk_NdgiTexture3dObj*)pView->m_08;
        if (pPools->m_textures3d.IsValid(pTex))
            sub_0b368c0(&pPools->m_textures3d, pTex);
        break;
    }
    }
    pView = (Unk_NdgiResourceViewObj*)*ppView;
    if (pPools->m_views.IsValid(pView))
        sub_0b38c70(&pPools->m_views, pView);
    *ppView = NULL;
}

// @func 0x00b41740
// First argument unread; tail call.  UNRESOLVED: the return type of sub_0b41750.
void* sub_0b41740(void* pDevice, void* p)
{
    return sub_0b41750(p);
}

// The 2D texture descriptor by reference ('GetDesc', line 0xbf8).
static NDGI_INLINE const Unk_NdgiTexDesc& Ndgi_GetDesc2d(void* m_pNdgiObject)
{
    RECON_ASSERT(m_pNdgiObject, "m_pNdgiObject", NDGI_DEVICE_FILE, "GetDesc", 0xbf8);
    return *(const Unk_NdgiTexDesc*)((uint8_t*)m_pNdgiObject + 0x20);
}

// @func 0x00b41750
// [N assert function 'NdgiCreateRwBuffer', lines 0xe0d / 0xe11] RW view (type 2) of a 2D
// texture.  The usage may not be kUsageImmutable (1) or kUsageImmutableResident (9) [V the
// `(usage | 8) == 9` test at 0xb417ed], and the Gnm texture may not have the read-only memory
// type 0x10 (sub_0e08db0, getResourceMemoryType [N]).
void* sub_0b41750(void* pTex)
{
    bool bPooled = (Ndgi_GetDesc2d(pTex).m_08 & 0xffff0000) != 0x50000;
    Unk_NdgiResourceViewObj* pShaderResource = Ndgi_AllocateShaderResource(bPooled, 2);
    RECON_ASSERT((Ndgi_GetDesc2d(pTex).m_08 & 0xffff0000) != 0x10000 &&
                     (Ndgi_GetDesc2d(pTex).m_08 & 0xffff0000) != 0x90000,
                 "textureMap.GetDesc().m_usage != kUsageImmutable && textureMap.GetDesc().m_usage != "
                 "kUsageImmutableResident",
                 NDGI_DEVICE_FILE, "NdgiCreateRwBuffer", 0xe0d);
    pShaderResource->m_08 = (uint64_t)pTex;
    RECON_ASSERT(sub_0e08db0(pTex) != 0x10,
                 "pShaderResource->u_pTexture2d->m_texture.getResourceMemoryType() != "
                 "sce::Gnm::kResourceMemoryTypeRO",
                 NDGI_DEVICE_FILE, "NdgiCreateRwBuffer", 0xe11);
    return pShaderResource;
}

// @func 0x00b418c0
// Same code as sub_0b41010 (caller post-lut.cpp, the "UAV" of the LUT).
void* sub_0b418c0(Unk_GfxDevice* pDevice, void* pTexture, uint32_t format)
{
    (void)pDevice;
    (void)format;
    return Ndgi_CreateTexture3dView(pTexture);
}

// @func 0x00b419a0
// [N assert function 'Create', lines 0xe57 / 0xe58] RW view of a 2D texture into an empty handle.
bool sub_0b419a0(void** ppUav, Unk_GfxDevice* pDevice, void* pTex, uint32_t mips)
{
    (void)pDevice;
    (void)mips;
    RECON_ASSERT(pTex && Ndgi_TextureFormat(pTex) < 0x67,
                 "textureMap.Get() != NULL && textureMap.GetDesc().m_format < kNumFormats", NDGI_DEVICE_FILE,
                 "Create", 0xe57);
    RECON_ASSERT(*ppUav == NULL, "m_pNdgiObject == NULL", NDGI_DEVICE_FILE, "Create", 0xe58);
    if (*ppUav)
        return false;
    *ppUav = sub_0b41750(pTex);
    return true;
}

// @func 0x00b41a50
// 'CreateMip' [N assert function, lines 0xe67 / 0xe68] of a UAV.  As 0xb40c20 for
// mip 'mip' and slice 'slice' of a 2D texture (view type 6 as well), but the description gets
// exactly one slice, immutable textures are asserted against ('NdgiCreateRwBufferMip', line
// 0xe26) and the VRAM assert is line 0xe1d.  pDevice and a are not read.  Original bug kept: a
// failed pool add leaks the view object and returns true with *ppUav NULL [V 0xb41d65].
// UNRESOLVED: the original returns a bool in al; unk/render.h declares uint32_t.
bool sub_0b41a50(void** ppUav, Unk_GfxDevice* pDevice, void* pTex, uint32_t a, uint32_t slice, uint32_t mip)
{
    (void)pDevice;
    (void)a;
    RECON_ASSERT(pTex && Ndgi_TextureFormat(pTex) < 0x67,
                 "textureMap.Get() != NULL && textureMap.GetDesc().m_format < kNumFormats", NDGI_DEVICE_FILE,
                 "CreateMip", 0xe67);
    RECON_ASSERT(*ppUav == NULL, "m_pNdgiObject == NULL", NDGI_DEVICE_FILE, "CreateMip", 0xe68);
    if (*ppUav)
        return false;
    const bool bPooled = (Ndgi_GetDesc2d(pTex).m_08 & 0xffff0000) != 0x50000;
    const uint64_t base = (uint64_t)sub_0e08a60(pTex) << 8;
    RECON_ASSERTF(!Ndgi_IsVramAllocatorPtr(base),
                  "!s_textureVramAllocator.IsValidPtr(textureMap.Get()->m_texture.getBaseAddress())",
                  NDGI_DEVICE_FILE, "NdgiCreateRwBufferMip", 0xe1d, "Views into vram allocator not supported yet - PKE");
    Unk_NdgiResourceViewObj* pResource = Ndgi_AllocateShaderResource(bPooled, 6);
    Unk_NdgiTexture2dObj tex;
    memset(&tex, 0, sizeof(tex));
    const uint8_t* pSrc = (const uint8_t*)pTex;
    uint8_t* pDst = (uint8_t*)&tex;
    RECON_ASSERT(((*(const uint32_t*)(pSrc + 0x28) >> 16) | 8) != 9,
                 "desc.m_usage != kUsageImmutable && desc.m_usage != kUsageImmutableResident", NDGI_DEVICE_FILE,
                 "NdgiCreateRwBufferMip", 0xe26);
    const uint64_t dims = *(const uint64_t*)(pSrc + 0x20);
    *(uint64_t*)(pDst + 0x28) = *(const uint64_t*)(pSrc + 0x28);
    uint32_t w = (uint16_t)dims >> mip;
    if (w <= 1)
        w = 1;
    uint32_t h = ((uint32_t)dims >> 16) >> mip;
    if (h <= 1)
        h = 1;
    *(uint64_t*)(pDst + 0x20) = (uint64_t)(uint16_t)w | ((uint64_t)h << 16) | 0x10100000000ULL |
                                (dims & 0xffff000000000000ULL);
    memcpy(pDst, pSrc, 0x20);   // the T#
    sub_0e071d0(&tex, mip, mip);
    uint32_t* pWord5 = (uint32_t*)(pDst + 0x14);
    *pWord5 = (*pWord5 & 0xfc000000) | ((slice << 13) & 0x3ffe000) | (slice & 0x1fff);
    tex.m_30 = 0;
    Unk_NdgiTexture2dObj* pNew = AddTextureMap2d((Unk_NdgiDevicePools*)&g_1961d20, &tex, bPooled);
    if (pNew == NULL) {
        *ppUav = NULL;
        return true;
    }
    pResource->m_08 = (uint64_t)pNew;
    *ppUav = pResource;
    return true;
}

// @func 0x00b41e70
// [N assert function 'Create', lines 0xe77 / 0xe78] Texture view (type 3) of a 0xcc3-class
// texture into an empty handle.
bool sub_0b41e70(void** ppUav, Unk_GfxDevice* pDevice, void* pObj, uint32_t a)
{
    (void)pDevice;
    (void)a;
    RECON_ASSERT(pObj && Ndgi_Tex3dFormat(pObj) < 0x67,
                 "textureMap3d.Get() != NULL && textureMap3d.GetDesc().m_format < kNumFormats", NDGI_DEVICE_FILE,
                 "Create", 0xe77);
    RECON_ASSERT(*ppUav == NULL, "m_pNdgiObject == NULL", NDGI_DEVICE_FILE, "Create", 0xe78);
    if (*ppUav)
        return false;
    *ppUav = Ndgi_CreateTexture3dView(pObj);
    return true;
}

// The 16-byte Gnm buffer descriptor (V#) a buffer view points to (+0x08).  FILE-LOCAL.
// @func 0x00b41fe0
// [N GetVSharp, lines 0xe87..0xe89] The V# of a buffer view (type 1, 'kOsrBufferRef'), with Gnm
// memory type 0x6d (sub_0dde5d0).
Unk_VSharp GetVSharp(const uint64_t* pView)
{
    Unk_NdgiResourceViewObj* const& m_pNdgiObject = *(Unk_NdgiResourceViewObj* const*)pView;
    RECON_ASSERT(m_pNdgiObject, "m_pNdgiObject", NDGI_DEVICE_FILE, "GetVSharp", 0xe87);
    RECON_ASSERT(m_pNdgiObject->m_00 == 1, "m_pNdgiObject->m_type == kOsrBufferRef", NDGI_DEVICE_FILE,
                 "GetVSharp", 0xe88);
    RECON_ASSERT(m_pNdgiObject->u_pBuffer, "m_pNdgiObject->u_pBuffer", NDGI_DEVICE_FILE, "GetVSharp", 0xe89);
    const Unk_NdgiBufferSharp* pSrc = m_pNdgiObject->u_pBuffer;
    Unk_NdgiBufferSharp v;
    v.m[0] = pSrc->m[0];
    v.m[1] = pSrc->m[1];
    v.m[2] = pSrc->m[2];
    v.m[3] = pSrc->m[3];
    sub_0dde5d0(&v, 0x6d);
    Unk_VSharp r;
    memcpy(&r, &v, sizeof(r));
    return r;
}

// @func 0x00b420e0
// [N GetVSharpAsReadOnly, lines 0xe98..0xe9a] The same with memory type 0x10
// ('kResourceMemoryTypeRO' [N, assert text at 0xb41851]).
Unk_VSharp GetVSharpAsReadOnly(const uint64_t* pView)
{
    Unk_NdgiResourceViewObj* const& m_pNdgiObject = *(Unk_NdgiResourceViewObj* const*)pView;
    RECON_ASSERT(m_pNdgiObject, "m_pNdgiObject", NDGI_DEVICE_FILE, "GetVSharpAsReadOnly", 0xe98);
    RECON_ASSERT(m_pNdgiObject->m_00 == 1, "m_pNdgiObject->m_type == kOsrBufferRef", NDGI_DEVICE_FILE,
                 "GetVSharpAsReadOnly", 0xe99);
    RECON_ASSERT(m_pNdgiObject->u_pBuffer, "m_pNdgiObject->u_pBuffer", NDGI_DEVICE_FILE, "GetVSharpAsReadOnly",
                 0xe9a);
    Unk_NdgiBufferSharp v = *m_pNdgiObject->u_pBuffer;
    sub_0dde5d0(&v, 0x10);
    Unk_VSharp r;
    r.m_00 = (uint64_t)v.m[0] | ((uint64_t)v.m[1] << 32);
    r.m_08 = (uint64_t)v.m[2] | ((uint64_t)v.m[3] << 32);
    return r;
}

// @func 0x00b421e0
// Releases a RW view: for type 6 its 2D texture (pool objects only), then the view's pool slot.
void sub_0b421e0(void** ppUav)
{
    Unk_NdgiResourceViewObj* pView = (Unk_NdgiResourceViewObj*)*ppUav;
    if (pView == NULL)
        return;
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)&g_1961d20;
    if (pView->m_00 == 6) {
        Unk_NdgiTexture2dObj* pTex = (Unk_NdgiTexture2dObj*)pView->m_08;
        if (pPools->m_textures2d.IsValid(pTex))
            sub_0b36470(&pPools->m_textures2d, pTex, pTex->m_34, (uint64_t)sub_0e08a60(pTex) << 8);
        pView = (Unk_NdgiResourceViewObj*)*ppUav;
    }
    if (pPools->m_views.IsValid(pView))
        sub_0b38c70(&pPools->m_views, pView);
    *ppUav = NULL;
}

// Next counter index for RW buffers, capped at 0x100.  Zeroed (xchg) by the static initialiser
// 0xb48ed0; accessed rip-relative [V 0xb4231a], hence file-static here.
static uint64_t g_1a38d90;

// NdgiCreateRwBuffer for buffers (line 0xec4), inlined into sub_0b423c0 and emitted as 0xb422b0.
static NDGI_INLINE Unk_NdgiResourceViewObj* Ndgi_CreateRwBuffer(void* pBuffer, bool bCounter)
{
    Unk_NdgiResourceViewObj* pShaderResource = Ndgi_AllocateShaderResource(Ndgi_BufferType(pBuffer) != 5, 1);
    pShaderResource->m_08 = (uint64_t)pBuffer;
    if (bCounter) {
        if (g_1a38d90 < 0x100)
            pShaderResource->m_04 = (uint32_t)__sync_fetch_and_add(&g_1a38d90, 1);
        else
            pShaderResource->m_04 = 0xffffffff;
        RECON_ASSERT((int32_t)pShaderResource->m_04 >= 0, "pShaderResource->m_counterIndex >= 0", NDGI_DEVICE_FILE,
                     "NdgiCreateRwBuffer", 0xec4);
    }
    return pShaderResource;
}

// @func 0x00b422b0
// [N assert function 'NdgiCreateRwBuffer', line 0xec4] (no caller); the first argument is not read.
void* sub_0b422b0(void* pDevice, void* pBuffer, bool bCounter)
{
    (void)pDevice;
    return Ndgi_CreateRwBuffer(pBuffer, bCounter);
}

// @func 0x00b423c0
// [N assert function 'Create', line 0xed2] RW view of a buffer into an empty handle.
bool sub_0b423c0(void** ppUav, Unk_GfxDevice* pDevice, void* pBuf, uint8_t bCounter)
{
    (void)pDevice;
    RECON_ASSERT(*ppUav == NULL, "m_pNdgiObject == NULL", NDGI_DEVICE_FILE, "Create", 0xed2);
    if (*ppUav)
        return false;
    *ppUav = Ndgi_CreateRwBuffer(pBuf, bCounter);
    return true;
}

// ---- colour surfaces ------------------------------------------------------------------------
// 0xb425f0 (surface creation): parameter list also from the calls
// [V 0xb42596, 0xb42ad8, 0xb42b92].
void* sub_0b425f0(const Unk_AllocContext* pCtx, void* pTex, uint32_t format, uint32_t mip, uint32_t firstSlice,
                  uint32_t numSlices);

// @func 0x00b42530
// A heap handle (8 bytes, context 0x44 for usage 5, else 0x2e) holding the surface of mip 0 /
// slice 0 of pTex in its own format; NULL when no surface was made.  (no caller)
void** sub_0b42530(void* pDevice, const Unk_AllocContext* pCtx, void* pTex)
{
    (void)pDevice;
    Unk_AllocContext ctx = *pCtx;
    void* pSurface = sub_0b425f0(&ctx, pTex, Ndgi_GetDesc2d(pTex).m_format, 0, 0, 1);
    void** ph = NULL;
    if (pSurface) {
        Unk_AllocContext hctx;
        hctx.field_00 = (Ndgi_GetDesc2d(pTex).m_08 & 0xffff0000) == 0x50000 ? 0x44 : 0x2e;
        ph = (void**)sub_0c81190(8, &hctx);
        *ph = pSurface;
    }
    return ph;
}

// @func 0x00b425f0
// Creates the Gnm render-target object (0x40 bytes; context 0x2e, or 0x44 for usage
// 5) of a 2D texture (callers 0xb42530, 0xb42a20, 0xb42ab0, 0xb42b60).  Textures with more than
// one mip use sub_0df72d0 on mip 'mip'.  Otherwise the target is described from the texture:
// tile mode computed (surface kind 2, or 1 with desc +0x28 bit 44; a result of 2 becomes 1) or 8
// with desc +0x28 bit 62; sample / fragment counts from the sample count byte; its memory is the
// texture's slice 'firstSlice' of mip 'mip', and the two auxiliary surfaces (desc +0x28 bits 63
// and 56) are allocated in the caller's context unless desc +0x2a is 4, 7 or 8; the slice range is
// 0..numSlices - 1.  Both paths then set the data format GetFormat(format).  NULL when the tile
// mode cannot be computed ('Cannot compute the tile mode...') or the init fails (the object is
// leaked then [V 0xb4289b]).
void* sub_0b425f0(const Unk_AllocContext* pCtx, void* pTex, uint32_t format, uint32_t mip, uint32_t firstSlice,
                  uint32_t numSlices)
{
    uint8_t* pRT = (uint8_t*)Ndgi_AllocateOrbisObject<Unk_NdgiObj40>((Ndgi_GetDesc2d(pTex).m_08 & 0xffff0000) !=
                                                                     0x50000);
    if (pRT == NULL)
        return NULL;
    const uint8_t* pSrc = (const uint8_t*)pTex;
    const uint64_t dims = *(const uint64_t*)(pSrc + 0x20);
    if ((dims & 0xfe00000000ULL) != 0) {
        const uint32_t word3 = *(const uint32_t*)(pSrc + 0xc);
        sub_0df72d0(pRT, pTex, mip, word3 > 0xdfffffff ? (word3 >> 16) & 0xf : 0, 0, 0);
    } else {
        const uint32_t gfmt = GetFormat((uint32_t)(dims >> 48));
        uint32_t tileMode;
        if (((*(const uint64_t*)(pSrc + 0x28) >> 62) & 1) == 0) {
            const uint64_t q = *(const uint64_t*)(pSrc + 0x28);
            const uint32_t kind = 2 - (uint32_t)((q >> 44) & 1);
            if (sub_0cd2410(sub_0e091d0(), &tileMode, kind, gfmt, pSrc[0x28]) != 0) {
                sub_0c84610(6);   // MsgSetThreadChannel
                sub_0c84a70("Cannot compute the tile mode for the render target surface\n");
                return NULL;
            }
            if (tileMode == 2)
                tileMode = 1;
        } else {
            tileMode = 8;
        }
        const uint64_t q = *(const uint64_t*)(pSrc + 0x28);
        const uint32_t samples = (uint8_t)q;
        uint32_t logSamples, logFragments;
        if (samples > 8) {
            logSamples = 4;
            logFragments = 3;
        } else if (samples > 4) {
            logSamples = logFragments = 3;
        } else if (samples > 2) {
            logSamples = logFragments = 2;
        } else {
            logSamples = logFragments = samples > 1 ? 1 : 0;
        }
        const uint64_t hi = q >> 48;
        const uint32_t fmaskBit = (uint32_t)hi & 0x100;
        Unk_GnmRtSpec spec;
        sub_0df6750(&spec);
        const uint64_t d = *(const uint64_t*)(pSrc + 0x20);
        spec.field_00 = (uint16_t)d;
        spec.field_04 = (uint32_t)d >> 16;
        spec.field_08 = 0;
        spec.field_0c = (uint8_t)(d >> 40);
        spec.field_10 = gfmt;
        spec.field_14 = tileMode;
        spec.field_18 = sub_0e091d0();
        spec.field_1c = logSamples;
        spec.field_20 = logFragments;
        spec.field_24 = (spec.field_24 & 0xfffffffc) | (fmaskBit >> 7) | (uint32_t)(q >> 63);
        if (sub_0df67a0(pRT, &spec) != 0)
            return NULL;
        const uint64_t cmask = sub_0df7000(pRT);
        const uint64_t fmask = sub_0df70a0(pRT);
        uint64_t offset, size;
        sub_0cdc9f0(&offset, &size, pTex, mip, firstSlice);
        const uint64_t base = ((uint64_t)sub_0e08a60(pTex) << 8) + offset;
        uint64_t cmaskAddr = 0;
        uint64_t fmaskAddr256 = 0;
        if (Ndgi_UsageHasMemory(*(const uint16_t*)(pSrc + 0x2a))) {
            if ((int16_t)hi < 0) {
                Unk_AllocContext c;
                c.field_00 = pCtx->field_00;
                cmaskAddr = (uint64_t)sub_0c813a0((uint32_t)cmask, &c, (uint32_t)(cmask >> 32));
            }
            if (fmaskBit != 0) {
                Unk_AllocContext c;
                c.field_00 = pCtx->field_00;
                fmaskAddr256 = (uint64_t)sub_0c813a0((uint32_t)fmask, &c, (uint32_t)(fmask >> 32)) >> 8;
            }
        }
        sub_0df7930(pRT, (uint32_t)(base >> 8));
        *(uint32_t*)(pRT + 0x1c) = (uint32_t)(cmaskAddr >> 8);
        sub_0df7ca0(pRT, (uint32_t)fmaskAddr256);
        uint32_t* pView = (uint32_t*)(pRT + 0xc);
        *pView = (*pView & 0xff001800) | (((numSlices - 1) << 13) & 0xffe000);
    }
    sub_0df6b90(pRT, GetFormat(format));
    return pRT;
}

// @func 0x00b42a20
// The surface of mip 0 / slice 0 into an empty handle.  (no caller)
bool sub_0b42a20(void** ppSurface, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, void* pTex)
{
    (void)pDevice;
    if (*ppSurface)
        return false;
    Unk_AllocContext ctx = *pCtx;
    *ppSurface = sub_0b425f0(&ctx, pTex, Ndgi_GetDesc2d(pTex).m_format, 0, 0, 1);
    return true;
}

// @func 0x00b42ab0
// A heap handle holding a surface with explicit format / mip / slices.  (no caller)
void** sub_0b42ab0(void* pDevice, const Unk_AllocContext* pCtx, void* pTex, uint32_t format, uint32_t mip,
                   uint32_t firstSlice, uint32_t numSlices)
{
    (void)pDevice;
    Unk_AllocContext ctx = *pCtx;
    void* pSurface = sub_0b425f0(&ctx, pTex, format, mip, firstSlice, numSlices);
    if (pSurface == NULL)
        return NULL;
    Unk_AllocContext hctx;
    hctx.field_00 = (Ndgi_GetDesc2d(pTex).m_08 & 0xffff0000) == 0x50000 ? 0x44 : 0x2e;
    void** ph = (void**)sub_0c81190(8, &hctx);
    *ph = pSurface;
    return ph;
}

// @func 0x00b42b60
// The same into an empty handle (callers render-target-mgr.cpp).
bool sub_0b42b60(void** ppSurface, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, void* pTex,
                     uint32_t format, uint32_t mip, uint32_t firstSlice, uint32_t numSlices)
{
    (void)pDevice;
    if (*ppSurface)
        return false;
    Unk_AllocContext ctx = *pCtx;
    *ppSurface = sub_0b425f0(&ctx, pTex, format, mip, firstSlice, numSlices);
    return true;
}

// @func 0x00b42bb0
// Releases a colour surface (heap object, context 0x2e).
void sub_0b42bb0(void** ppSurface)
{
    void* pSurface = *ppSurface;
    if (pSurface) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctx;
        ctx.field_00 = 0x2e;
        sub_0c7e290(&ctx);
        operator delete(pSurface);
        *ppSurface = NULL;
    }
}

// @func 0x00b42c00
// [N assert function 'CreateDepthSurface', line 0x101e] Not implemented on Orbis: an assert with
// a message and no expression text, then false.  Parameters UNRESOLVED (none read; no caller).
bool sub_0b42c00(void)
{
    RECON_ASSERTF(false, NULL, NDGI_DEVICE_FILE, "CreateDepthSurface", 0x101e,
                  "Orbis version of ndgi::Device::CreateDepthSurface() has not been implemented!");
    return false;
}

// @func 0x00b42c70
// Creates a depth surface object (0x3c bytes; context 0x2e, or 0x44 for usage 5) for
// mip 'mip', slices firstSlice.. of the depth texture pTex (callers in render-target-mgr.cpp).
// With ppSource the source surface's first 0x34 bytes and +0x34 are copied and +0x38 cleared.
// Otherwise +0x34 is the caller's context and +0x38 1; the depth format follows the ndgi format
// (0x27 -> 3, 0x35 -> 1, 0x13 / 0x15 / 0x2c -> 3 with a stencil plane, else 0); the tile mode is
// computed (a result of 2 becomes 0 for one sample, else 1); the auxiliary surface is allocated
// in the caller's context unless desc +0x2a is 4, 7 or 8; depth (and stencil, from *ppStencil)
// addresses point at the mip / slice inside the textures; slice range 0..numSlices - 1.  False on
// any failure after the allocation (the object is leaked then).  pDevice, format and a6 unread.
// UNRESOLVED: the original returns a bool in al; unk/render.h declares uint32_t.
bool sub_0b42c70(void** ppSurface, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, void* pTex,
                     void* const* ppStencil, uint32_t format, uint32_t a6, uint32_t mip, uint32_t firstSlice,
                     uint32_t numSlices, void* const* ppSource)
{
    (void)pDevice;
    (void)format;
    (void)a6;
    Ndgi_GetDesc2d(pTex);   // result unused; a NULL texture asserts twice [V 0xb42c97..0xb42cfe]
    const uint32_t ctxId = pCtx->field_00;
    uint8_t* pObj = (uint8_t*)Ndgi_AllocateOrbisObject<Unk_NdgiObj3c>((Ndgi_GetDesc2d(pTex).m_08 & 0xffff0000) !=
                                                                      0x50000);
    if (pObj == NULL)
        return false;
    if (ppSource != NULL) {
        memcpy(pObj, *ppSource, 0x34);
        *(uint32_t*)(pObj + 0x34) = *(const uint32_t*)((const uint8_t*)*ppSource + 0x34);
        pObj[0x38] = 0;
        *ppSurface = pObj;
        return true;
    }
    *(uint32_t*)(pObj + 0x34) = ctxId;
    pObj[0x38] = 1;
    const uint8_t* pSrc = (const uint8_t*)pTex;
    uint32_t stencil;
    const uint32_t zFormat = Ndgi_DepthFormat((uint32_t)(*(const uint64_t*)(pSrc + 0x20) >> 48), &stencil);
    const uint32_t logSamples = Ndgi_LogSamples(pSrc[0x28]);
    uint32_t dataFormat = sub_0ddf410(zFormat);
    uint32_t tileMode;
    if (sub_0cd2410(sub_0e091d0(), &tileMode, 4, dataFormat, 1u << logSamples) != 0)
        return false;
    if (tileMode == 2)
        tileMode = pSrc[0x28] != 1;
    Unk_GnmDepthSpec spec;
    sub_0ddf9f0(&spec);
    const uint32_t dims = *(const uint32_t*)(pSrc + 0x20);
    spec.field_00 = (uint16_t)dims;
    spec.field_04 = dims >> 16;
    spec.field_08 = 0;
    spec.field_0c = numSlices;
    spec.field_10 = sub_0ddf630(&dataFormat);
    spec.field_14 = stencil;
    spec.field_18 = tileMode;
    spec.field_1c = sub_0e091d0();
    spec.field_20 = logSamples;
    spec.field_24 |= 1;
    if (sub_0ddfa40(pObj, &spec) != 0)
        return false;
    sub_0de02c0(pObj);
    const uint64_t aux = sub_0de0380(pObj);
    void* pAux = NULL;
    if (Ndgi_UsageHasMemory(*(const uint16_t*)(pSrc + 0x2a))) {
        Unk_AllocContext c;
        c.field_00 = ctxId;
        pAux = sub_0c813a0((uint32_t)aux, &c, (uint32_t)(aux >> 32));
        if (pAux == NULL)
            return false;
    }
    *(uint32_t*)(pObj + 0x24) = (uint32_t)((uint64_t)pAux >> 8);
    uint64_t offset, size;
    uint32_t stencil256 = 0;
    if (stencil) {
        void* pStencil = *ppStencil;
        sub_0cdc9f0(&offset, &size, pStencil, mip, firstSlice);
        stencil256 = (uint32_t)((((uint64_t)sub_0e08a60(pStencil) << 8) + offset) >> 8);
    }
    sub_0cdc9f0(&offset, &size, pTex, mip, firstSlice);
    const uint32_t z256 = (uint32_t)((((uint64_t)sub_0e08a60(pTex) << 8) + offset) >> 8);
    sub_0de10b0(pObj, z256);
    sub_0de1370(pObj, z256);
    sub_0de1630(pObj, stencil256);
    sub_0de1930(pObj, stencil256);
    uint32_t* pView = (uint32_t*)(pObj + 0x20);
    *pView = (*pView & 0xff001800) | (((numSlices - 1) << 13) & 0xffe000);
    *ppSurface = pObj;
    return true;
}

// INFERRED: the delete-with-context macro (the two calls before a delete), inlined.  In
// sub_0b43050 the final delete's context sits above the first one in the frame, as an
// inlined helper's local does; the first one reads its id only after sub_0c7cfe0, so it is
// written out in place.
static inline void Ndgi_SetDeleteContext(uint32_t id)
{
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx;
    ctx.field_00 = id;
    sub_0c7e290(&ctx);
}

// @func 0x00b43050
// Releases a depth surface (heap object, context 0x2e).  When the byte at +0x38 is set and the
// dword at +0x24 (GPU address >> 8) is non-zero, that memory is freed first with operator
// delete[] under the context id at +0x34.
void sub_0b43050(void** ppSurface)
{
    uint8_t* pObj = (uint8_t*)*ppSurface;
    if (pObj == NULL)
        return;
    if (*(uint8_t*)(pObj + 0x38) && *(uint32_t*)(pObj + 0x24)) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctx;
        ctx.field_00 = *(uint32_t*)((uint8_t*)*ppSurface + 0x34);
        sub_0c7e290(&ctx);
        uint64_t addr = *(uint32_t*)((uint8_t*)*ppSurface + 0x24);
        if (addr)
            sub_0c81070((void*)(addr << 8));
        pObj = (uint8_t*)*ppSurface;
    }
    Ndgi_SetDeleteContext(0x2e);
    if (pObj)
        operator delete(pObj);
    *ppSurface = NULL;
}

// ---- buffers ---------------------------------------------------------------------------------
// 0xb43120 (1 KB, buffer creation; asserts 'Could not allocate memory for single frame
// buffer!'): parameter list also from the calls [V 0xb43111, 0xb43524].
void* sub_0b43120(const Unk_AllocContext* pCtx, const void* pDesc, const void* pData, uint32_t a, bool b);

// @func 0x00b430f0
// Buffer creation with a copy of the context; the first argument is not read (callers
// dynamic-buffer.cpp and others).
void* sub_0b430f0(void* pDevice, const Unk_AllocContext* pCtx, const void* pDesc, const void* pData, uint32_t a,
                  bool b)
{
    (void)pDevice;
    Unk_AllocContext ctx = *pCtx;
    return sub_0b43120(&ctx, pDesc, pData, a, b);
}

// @func 0x00b43120
// 'NdgiCreateBuffer' [N assert function, lines 0x1068 / 0x1099].  Creates a buffer
// object (callers 0xb430f0, 0xb43500) from a description: q0 low dword size, bit 32 'strided',
// bit 34 raw bytes, bit 54 structured; q1 low word usage, bits 16..31 stride.  Memory: none for
// usage 4, 7 and 8; the caller's pInit for usage 9; else a new 0x40-aligned block of the size
// rounded up to 16 in the caller's context (on failure the buffer list is written to
// vram-bufs.csv and an assert raised), filled from pInit when given.  The V# is built for the
// kind and format, with memory type 0x10 for usage 1 / 9 and raw buffers, 0x6d otherwise; the
// object (V#, description, context, 0) is added like AddBuffer (pooled unless usage 5).
// Original bug kept: the statistics update for bTrack reads the stride and record count of the
// V# before it is built (both 0), so it only round-trips g_1a391f0[1] through a float
// [V 0xb4323f..0xb432cf]; g_1a391f0[5] is its high-water mark.
void* sub_0b43120(const Unk_AllocContext* pCtx, const void* pBufferDesc, const void* pInit, uint32_t format,
                  bool bTrack)
{
    const uint64_t* pDesc = (const uint64_t*)pBufferDesc;
    Unk_NdgiBufferObj obj;
    memset(&obj, 0, sizeof(obj));
    uint8_t* pObj = (uint8_t*)&obj;
    const uint32_t usage = (uint16_t)pDesc[1];
    void* pMem = NULL;
    if (usage != 7 && usage != 8 && usage != 4) {
        pMem = (void*)pInit;
        if (usage != 9) {
            Unk_AllocContext ctx;
            ctx.field_00 = pCtx->field_00;
            pMem = sub_0c812c0(((uint64_t)(uint32_t)pDesc[0] + 0xf) & 0x1fffffff0ULL, &ctx, 0x40);
            if (pMem == NULL) {
                sub_0b3a3d0((Unk_NdgiDevicePools*)&g_1961d20);
                RECON_ASSERTF(false, NULL, NDGI_DEVICE_FILE, "NdgiCreateBuffer", 0x1068,
                              "Could not allocate memory for single frame buffer!");
            }
            if (usage != 5 && bTrack) {
                const uint32_t vStride = (obj.m_04 >> 16) & 0x3fff;
                const uint32_t vSize = (vStride ? vStride : 1) * obj.m_08[0];
                g_1a391f0[1] += vSize / 1024.0f / 1024.0f;
                if (g_1a391f0[1] > g_1a391f0[5])
                    g_1a391f0[5] = g_1a391f0[1];
            }
        }
        if (pInit != NULL && pMem != NULL && usage != 9)
            memcpy(pMem, pInit, (uint32_t)pDesc[0]);
    }
    const uint64_t q0 = pDesc[0];
    if ((q0 >> 34) & 1) {
        sub_0dde840(pObj, pMem, (uint32_t)q0);
    } else if ((q0 >> 54) & 1) {
        const uint32_t stride = (uint32_t)pDesc[1] >> 16;
        sub_0dde770(pObj, pMem, stride, (uint32_t)q0 / stride);
    } else if (format == 0) {
        sub_0dde870(pObj, pMem, (uint32_t)q0);
    } else {
        const uint32_t gfmt = GetFormat(format);
        const uint32_t count = (uint32_t)(pDesc[0] * 8) / GetBitSize(format);
        if ((pDesc[0] >> 32) & 1) {
            RECON_ASSERT(((uint32_t)pDesc[1] & 0xffff0000) != 0, "desc.m_stride > 0", NDGI_DEVICE_FILE,
                         "NdgiCreateBuffer", 0x1099);
            sub_0dde540(pObj, (uint64_t)pMem, gfmt, (uint16_t)(pDesc[1] >> 16), count);
        } else {
            sub_0dde680(pObj, (uint64_t)pMem, gfmt, count);
        }
    }
    if ((((uint16_t)pDesc[1] | 8) == 9) || ((pDesc[0] >> 34) & 1))
        sub_0dde5d0(pObj, 0x10);
    else
        sub_0dde5d0(pObj, 0x6d);
    memcpy(pObj + 0x10, pDesc, 0x10);
    obj.m_20 = pCtx->field_00;
    obj.m_28 = 0;
    return AddBuffer((Unk_NdgiDevicePools*)&g_1961d20, &obj, usage != 5);
}

// @func 0x00b43500
// The same into a handle (10 callers 0xb492c0..0xb49900); true when a buffer was made.
bool sub_0b43500(void** ppBuf, void* pDevice, const Unk_AllocContext* pCtx, const void* pDesc, const void* pData,
                 uint32_t a, bool b)
{
    (void)pDevice;
    Unk_AllocContext ctx = *pCtx;
    *ppBuf = sub_0b43120(&ctx, pDesc, pData, a, b);
    return *ppBuf != NULL;
}

// @func 0x00b43540
void sub_0b43540(void* const* ph, const Unk_NdgiBufferDesc* pDesc)
{
    *(Unk_NdgiBufferDesc*)((uint8_t*)*ph + 0x10) = *pDesc;
}

// @func 0x00b43550 sym=_Z11sub_0b43550PKPv
// Also declared in unk/render.h as `const uint32_t* sub_0b43550(void** ppBuf)` (a separate overload,
// not defined): same function.
Unk_NdgiBufferDesc* sub_0b43550(void* const* ph)
{
    return (Unk_NdgiBufferDesc*)((uint8_t*)*ph + 0x10);
}

// @func 0x00b43560
void sub_0b43560(void* const* ph, const uint32_t* pValue)
{
    uint8_t* pDesc = (uint8_t*)*ph;   // loaded before the value [V]
    *(uint32_t*)(pDesc + 0x20) = *pValue;
}

// @func 0x00b43570
// Releases a buffer: debug side-table release (sub_0b2dba0, TU 1311), the statistic
// g_1a391f0[1] decreases by stride * count / 1024 / 1024 (float arithmetic on the uint64_t),
// then pool buffers free their memory and slot (sub_0b36ca0 inlined).
void sub_0b43570(void** ppBuffer)
{
    if (*ppBuffer == NULL)
        return;
    sub_0b2dba0(ppBuffer);
    Unk_NdgiBufferObj* pBuf = (Unk_NdgiBufferObj*)*ppBuffer;
    uint32_t stride = (pBuf->m_04 >> 16) & 0x3fff;
    uint32_t size = (stride ? stride : 1) * pBuf->m_08[0];
    g_1a391f0[1] -= size / 1024.0f / 1024.0f;
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)&g_1961d20;
    if (pPools->m_buffers.IsValid(pBuf)) {
        uint64_t addr = pBuf->GetBaseAddress();
        if (addr) {
            sub_0c7cfe0("", 0, "");
            Unk_AllocContext ctx;
            ctx.field_00 = pBuf->m_20;
            sub_0c7e290(&ctx);
            sub_0c81070((void*)addr);
        }
        sub_0b36d20(&pPools->m_buffers, pBuf);
    }
    *ppBuffer = NULL;
}

// @func 0x00b436b0
// New memory of `size` bytes for the buffer (context 0x33 for type 4, else 0x45, alignment 16),
// returned.  For buffer types 4, 7 and 8 (u16 at +0x18, 32-bit compares [V 0xb436f6]) a heap
// copy of the buffer object (context 0x45) named 'Unique Copy' is made over that memory, with
// Gnm memory type 0x10 (read-only), descriptor type 1 and bit 63 set, and stored in
// *ppUniqueCopy.
void* sub_0b436b0(void** pAlloc, uint64_t size, void** ppUniqueCopy)
{
    Unk_NdgiBufferObj* pBuf = (Unk_NdgiBufferObj*)*pAlloc;
    Unk_AllocContext ctx;
    ctx.field_00 = Ndgi_BufferType(pBuf) == 4 ? 0x33 : 0x45;
    uint64_t addr = (uint64_t)sub_0c812c0(size, &ctx, 0x10);
    uint32_t type = *(uint16_t*)((uint8_t*)pBuf + 0x18);
    if (type == 4 || type == 7 || type == 8) {
        Unk_AllocContext copyCtx;
        copyCtx.field_00 = 0x45;
        Unk_NdgiBufferObj* pCopy = new (&copyCtx) Unk_NdgiBufferObj;
        *pCopy = *pBuf;
        pCopy->m_20 = 0x45;
        pCopy->m_28 = (uint64_t)"Unique Copy";
        pCopy->m_00 = (uint32_t)addr;
        pCopy->m_04 = (pCopy->m_04 & 0xfffff000) | ((uint32_t)(addr >> 32) & 0xfff);
        sub_0dde5d0(pCopy, 0x10);
        Unk_NdgiBufferDesc* pDesc = (Unk_NdgiBufferDesc*)((uint8_t*)pCopy + 0x10);
        Unk_NdgiBufferDesc desc = *pDesc;
        desc.field_08 = (desc.field_08 & 0x7fffffffffff0000ULL) | 0x8000000000000001ULL;
        *pDesc = desc;
        *ppUniqueCopy = pCopy;
    }
    return (void*)addr;
}

// @func 0x00b437d0
// Only for buffers of type 2 (u16 at +0x18).
void sub_0b437d0(void** pAlloc, Unk_GfxContext* pCtx, void* p, uint32_t size)
{
    void* pObj = *pAlloc;
    if (*(uint16_t*)((uint8_t*)pObj + 0x18) == 2)
        sub_0b305d0(pCtx, pObj, (uint64_t)p, size);
}

// @func 0x00b437f0
void sub_0b437f0(void** ph, void** ppCompute, uint64_t src, uint32_t size)
{
    void* pObj = *ph;
    if (*(uint16_t*)((uint8_t*)pObj + 0x18) == 2)
        sub_0b2ce70(ppCompute, pObj, src, size);
}

// @func 0x00b43810
// Sets the 44-bit base address of the buffer descriptor (dword 0, low 12 bits of dword 1).
void sub_0b43810(void* const* ph, uint64_t addr)
{
    uint32_t* p = (uint32_t*)*ph;
    p[0] = (uint32_t)addr;
    p[1] = (p[1] & 0xfffff000) | ((uint32_t)(addr >> 32) & 0xfff);
}

// @func 0x00b43830
uint64_t sub_0b43830(void* const* ppGpu)
{
    const uint32_t* p = (const uint32_t*)*ppGpu;
    // Q14: high word first in the OR, masked after widening, as the image does [V 0xb43838].
    return (((uint64_t)p[1] & 0xfff) << 32) | (uint64_t)p[0];
}

// @func 0x00b43850
// Same body as sub_0b43810; size unread.
void sub_0b43850(const uint64_t* pBuffer, const void* pGpuAddr, uint32_t size)
{
    uint32_t* p = (uint32_t*)*pBuffer;
    uint64_t addr = (uint64_t)pGpuAddr;
    p[0] = (uint32_t)addr;
    p[1] = (p[1] & 0xfffff000) | ((uint32_t)(addr >> 32) & 0xfff);
}

// @func 0x00b43870
// New memory for a buffer: size = dword +0x10 of the object, context 0x33 for buffer type 4
// (u16 at +0x18), else 0x45, alignment 16.  The descriptor copy at +0x10 gets bit 63
// (m_bUniqueDynamicSingleFrameCopy, see Unk_NdgiBufferDesc) and the base address is replaced.
void sub_0b43870(void** ppBuffer)
{
    uint8_t* pObj = (uint8_t*)*ppBuffer;
    Unk_AllocContext ctx;
    ctx.field_00 = (((Unk_NdgiBufferDesc*)(pObj + 0x10))->field_08 & 0xffff) == 4 ? 0x33 : 0x45;
    uint64_t addr = (uint64_t)sub_0c812c0(*(uint32_t*)(pObj + 0x10), &ctx, 0x10);
    Unk_NdgiBufferDesc* pDesc = (Unk_NdgiBufferDesc*)((uint8_t*)*ppBuffer + 0x10);
    Unk_NdgiBufferDesc desc = *pDesc;
    desc.field_08 |= 0x8000000000000000ULL;
    *pDesc = desc;
    uint32_t* p = (uint32_t*)*ppBuffer;
    p[0] = (uint32_t)addr;
    p[1] = (p[1] & 0xfffff000) | ((uint32_t)(addr >> 32) & 0xfff);
}

// @func 0x00b438f0
bool sub_0b438f0(void* const* ph)
{
    return *ph != NULL;
}

// @func 0x00b43900
// Typed V# (Gnm sub_0dde540) over the buffer memory at byte offset `offset`.
Unk_VSharp sub_0b43900(const uint64_t* pBuffer, uint32_t offset, uint32_t stride, uint32_t format,
                       uint32_t numElements)
{
    const uint32_t* p = (const uint32_t*)*pBuffer;
    // Q14: operand order as sub_0b43830, base before offset [V 0xb4392c].
    uint64_t addr = ((((uint64_t)p[1] & 0xfff) << 32) | (uint64_t)p[0]) + (uint64_t)offset;
    Unk_VSharp v;
    sub_0dde540(&v, addr, GetFormat(format), stride, numElements);
    return v;
}

// First 16 bytes of a buffer object (the descriptor words) [V 0xb43963]. FILE-LOCAL.
struct Unk_NdgiQword2 { uint64_t m_00; uint64_t m_08; };

// @func 0x00b43960
Unk_NdgiQword2 sub_0b43960(void* const* ph)
{
    return *(const Unk_NdgiQword2*)*ph;
}

// @func 0x00b43970
// Buffer view (type 1) of pBuffer; buffers of type 5 (u16 at +0x18) get a heap view.  pDevice and
// the last argument are not read.
void* sub_0b43970(void* pDevice, void* pBuffer, uint32_t unused)
{
    (void)pDevice;
    (void)unused;
    Unk_NdgiResourceViewObj* pResource =
        Ndgi_AllocateShaderResource(Ndgi_BufferType(pBuffer) != 5, 1);
    pResource->m_08 = (uint64_t)pBuffer;
    return pResource;
}

// @func 0x00b43a10
// The same into a handle, only when it is still empty.  pDevice and a are not read.
bool sub_0b43a10(void** ppView, Unk_GfxDevice* pDevice, void* pBuf, uint32_t a)
{
    (void)pDevice;
    (void)a;
    if (*ppView)
        return false;
    Unk_NdgiResourceViewObj* pResource =
        Ndgi_AllocateShaderResource(Ndgi_BufferType(pBuf) != 5, 1);
    pResource->m_08 = (uint64_t)pBuf;
    *ppView = pResource;
    return true;
}

// @func 0x00b43ac0
// V# of a buffer view after Gnm sub_0dde5d0(&v, 0x10) (no caller).
Unk_VSharp sub_0b43ac0(const uint64_t* pView)
{
    const Unk_NdgiBufferSharp* pSrc = *(const Unk_NdgiBufferSharp* const*)((const uint8_t*)*pView + 8);
    Unk_NdgiBufferSharp v;
    v.m[0] = pSrc->m[0];
    v.m[1] = pSrc->m[1];
    v.m[2] = pSrc->m[2];
    v.m[3] = pSrc->m[3];
    sub_0dde5d0(&v, 0x10);
    Unk_VSharp r;
    memcpy(&r, &v, sizeof(r));
    return r;
}

// @func 0x00b43b10
Unk_VSharp sub_0b43b10(const uint64_t* pView)
{
    Unk_NdgiBufferSharp v = **(const Unk_NdgiBufferSharp* const*)((const uint8_t*)*pView + 8);
    sub_0dde5d0(&v, 0x10);
    Unk_VSharp r;
    r.m_00 = (uint64_t)v.m[0] | ((uint64_t)v.m[1] << 32);
    r.m_08 = (uint64_t)v.m[2] | ((uint64_t)v.m[3] << 32);
    return r;
}

// @func 0x00b43b60
// Typed V# at an offset into the memory of a buffer view, then sub_0dde5d0(&v, 0x10).
Unk_VSharp sub_0b43b60(const uint64_t* pView, uint32_t offset, uint32_t stride, uint32_t format,
                       uint32_t numElements)
{
    const uint32_t* p = *(const uint32_t* const*)((const uint8_t*)*pView + 8);
    // Q14: operand order as sub_0b43830, base before offset [V 0xb4392c].
    uint64_t addr = ((((uint64_t)p[1] & 0xfff) << 32) | (uint64_t)p[0]) + (uint64_t)offset;
    Unk_VSharp v;
    sub_0dde540(&v, addr, GetFormat(format), stride, numElements);
    sub_0dde5d0(&v, 0x10);
    return v;
}

// @func 0x00b43be0
// A copy of the Gnm texture of a texture view after Gnm sub_0e08d30(&t, 0x10).
Unk_TSharp32 sub_0b43be0(const uint64_t* pTex)
{
    const Unk_TSharp32* pSrc = Ndgi_ViewTexture((const void*)*pTex);
    Unk_TSharp32 t;
    // Q14: copied dword by dword (8 dword moves [V 0xb43c01..0xb43c34]); a struct copy is one
    // 32-byte move.
    for (uint32_t i = 0; i < 8; i++)
        t.m[i] = pSrc->m[i];
    sub_0e08d30(&t, 0x10);
    return t;
}

// @func 0x00b43c50
// Only for views whose dword 0 has type bits 2 or 3.
void sub_0b43c50(void* const* ppView, uint32_t firstMip, uint32_t numMips)
{
    uint8_t* pObj = (uint8_t*)*ppView;
    uint32_t type = *(uint32_t*)pObj & 3;
    // Q14: the two texture view types are tested separately (cmp 3, cmp 2 [V 0xb43c58]).
    if (type == 2)
        sub_0e071d0(*(void**)(pObj + 8), firstMip, numMips);
    else if (type == 3)
        sub_0e071d0(*(void**)(pObj + 8), firstMip, numMips);
}

// @func 0x00b43c70
// Texture views (type 2) only: sets bits 26..29 of texture dword 1 to 9.
void sub_0b43c70(void* const* ppView)
{
    uint8_t* pObj = (uint8_t*)*ppView;
    if ((*(uint32_t*)pObj & 3) == 2) {
        uint32_t* pTex = *(uint32_t**)(pObj + 8);
        pTex[1] = (pTex[1] & 0xc3ffffff) | 0x24000000;
    }
}

// @func 0x00b43ca0
// Texture views (type 2) only: clears bits 26..29 of texture dword 1.
void sub_0b43ca0(void* const* ppView)
{
    uint8_t* pObj = (uint8_t*)*ppView;
    if ((*(uint32_t*)pObj & 3) == 2) {
        uint32_t* pTex = *(uint32_t**)(pObj + 8);
        pTex[1] &= 0xc3ffffff;
    }
}

// @func 0x00b43cc0
// Texture views: bits 16..19 of texture dword 3, or 0 when bits 29..31 of that dword are all set
// (value >= 0xe0000000); 0 for other views.
uint32_t sub_0b43cc0(void* const* ppView)
{
    const uint8_t* pObj = (const uint8_t*)*ppView;
    uint32_t type = *(const uint32_t*)pObj & 3;
    if (type == 3 || type == 2) {
        uint32_t w = (*(const uint32_t* const*)(pObj + 8))[3];
        if (w <= 0xdfffffff)
            return (w >> 16) & 0xf;
        return 0;
    }
    return 0;
}

// @func 0x00b43d00
// Stores a value in the side table of g_1973990 for the object (sub_0b2de20, TU 1311).
// INFERRED: p is a 32-bit value; the callee reads esi only.
void sub_0b43d00(void* const* ppTexture, void* p)
{
    sub_0b2de20(*ppTexture, (uint32_t)(uint64_t)p);
}

// @func 0x00b43d10
// The side-table value of the object (sub_0b2de60), zero-extended [V 0xb43d1c].
uint64_t sub_0b43d10(void* const* ppView)
{
    return sub_0b2de60(*ppView);
}

// @func 0x00b43d20
void sub_0b43d20(void** ppView, int16_t index)
{
    sub_0b2dea0(*ppView, index);
}

// @func 0x00b43d30
// Tail call with the arguments unchanged (rsi passed on without extension, hence uint64_t).
void sub_0b43d30(void* pArray, uint64_t count)
{
    sub_0b2ded0((uint32_t*)pArray, count);
}

// @func 0x00b43d40
// CPU address of the viewed memory: for texture views the Gnm base address (<< 8) when the
// texture pointer is non-NULL, otherwise the 44-bit base address of the buffer descriptor.  A
// texture view with a NULL texture reads the descriptor through NULL (original behaviour).
void* sub_0b43d40(const uint64_t* pView)
{
    const uint8_t* pObj = (const uint8_t*)*pView;
    uint32_t type = *(const uint32_t*)pObj & 3;
    const uint32_t* pDesc;
    if (type == 2 || type == 3) {
        pDesc = *(const uint32_t* const*)(pObj + 8);
        if (pDesc)
            return (void*)((uint64_t)sub_0e08a60(pDesc) << 8);
    } else {
        pDesc = *(const uint32_t* const*)(pObj + 8);
    }
    // Q14: as sub_0b43830 [V 0xb43d75].
    return (void*)((((uint64_t)pDesc[1] & 0xfff) << 32) | (uint64_t)pDesc[0]);
}

// @func 0x00b43d90
// Size in bytes of the viewed memory.  Texture views: (bits 13..26 of dword 4 + 1) * the element
// size from sub_0ddf5d0 (of the sub_0e073b0 result) * (bits 14..27 of dword 2 + 1).  Buffer
// views: stride (u16 at +6, low 14 bits; 0 counts as 1) * dword 2.
uint32_t sub_0b43d90(const uint64_t* pView)
{
    const uint8_t* pObj = (const uint8_t*)*pView;
    uint32_t type = *(const uint32_t*)pObj & 3;
    const uint8_t* pDesc;
    if (type == 2 || type == 3) {
        pDesc = *(const uint8_t* const*)(pObj + 8);
        if (pDesc) {
            uint32_t fmt = sub_0e073b0(pDesc);
            uint32_t elem = sub_0ddf5d0(&fmt);
            return (((*(const uint32_t*)(pDesc + 0x10) >> 13) & 0x3fff) + 1) * elem *
                   (((*(const uint32_t*)(pDesc + 8) >> 14) & 0x3fff) + 1);
        }
    } else {
        pDesc = *(const uint8_t* const*)(pObj + 8);
    }
    uint32_t stride = *(const uint16_t*)(pDesc + 6) & 0x3fff;
    return (stride ? stride : 1) * *(const uint32_t*)(pDesc + 8);
}

// @func 0x00b43e10
// A copy of the Gnm texture of a texture view (NULL is read for other views).
Unk_TSharp32 sub_0b43e10(const uint64_t* pView)
{
    return *Ndgi_ViewTexture((const void*)*pView);
}

// @func 0x00b43e40
// Same code as sub_0b43be0 (no caller).
Unk_TSharp32 sub_0b43e40(const uint64_t* pView)
{
    const Unk_TSharp32* pSrc = Ndgi_ViewTexture((const void*)*pView);
    Unk_TSharp32 t;
    // Q14: copied dword by dword (8 dword moves [V 0xb43c01..0xb43c34]); a struct copy is one
    // 32-byte move.
    for (uint32_t i = 0; i < 8; i++)
        t.m[i] = pSrc->m[i];
    sub_0e08d30(&t, 0x10);
    return t;
}

// @func 0x00b43eb0
// True when the 44-bit base address of a buffer descriptor is non-zero.
bool sub_0b43eb0(const uint32_t* pDesc)
{
    // Q14: as sub_0b43830 [V 0xb43eb5].
    return ((((uint64_t)pDesc[1] & 0xfff) << 32) | (uint64_t)pDesc[0]) != 0;
}

// @func 0x00b43ed0
// Tail call into Gnm with the arguments unchanged.
void sub_0b43ed0(void* pBuffer, uint32_t a)
{
    sub_0e08d30(pBuffer, a);
}

// @func 0x00b43ee0
// AllocateOrbisObject of an 8-byte object (context 0x2e), cleared after the assert; the
// arguments are not read.
void* sub_0b43ee0(Unk_GfxDevice* pDevice, uint32_t kind)
{
    (void)pDevice;
    (void)kind;
    Unk_NdgiObj8* p = Ndgi_AllocateOrbisObject<Unk_NdgiObj8>(1);
    p->m_00 = 0;
    return p;
}

// @func 0x00b43f50
// AllocateOrbisObject of a 0x100-byte object (context 0x2e); the argument is not read.
void* sub_0b43f50(void* pDevice)
{
    (void)pDevice;
    return Ndgi_AllocateOrbisObject<Unk_NdgiObj100>(1);
}

// @func 0x00b43fc0
void* sub_0b43fc0(Unk_VsSignature* pSig)
{
    (void)pSig;
    return NULL;
}

// @func 0x00b43fd0
uint64_t sub_0b43fd0(Unk_VsSignature* pSig)
{
    (void)pSig;
    return 0;
}

// @func 0x00b43fe0
// Input layout through sub_0b2a640 (TU 1311) into a local handle.
// UNRESOLVED: pCode and codeSize are also passed (r8 / r9) [V 0xb43fe8..0xb44002]; sub_0b2a640
// is defined with four parameters and does not read them.
void* sub_0b43fe0(Unk_GfxDevice* pDevice, const Unk_VertexElemDesc* pDesc, uint32_t count, void* pCode,
                  uint64_t codeSize)
{
    (void)pCode;
    (void)codeSize;
    void* pLayout = NULL;
    sub_0b2a640(&pLayout, pDevice, pDesc, count);
    return pLayout;
}

// ===========================================================================================
// ndgi-orbis-mem-allocator.h, rest of the page allocator (render-89, ported from render-33 / render-21)
// ===========================================================================================

// Free (slot +0x58: 0xb440c0 / 0xb466d0)
// [N assert function 'Free', lines 0x1ca / 0x1d2 of ndgi-orbis-mem-allocator.h]
// The last page of the allocation is the first clear bit of m_2970 after the first page (the first
// page itself when its bit is clear), clamped to the last page.  The 16 KB allocator first looks for
// the page in the delayed-clear queues: a match drops the queued object instead of freeing (the
// pages are freed when the queue runs, sub_0b48c00).  The 256-byte instance has no such search.
// @func 0x00b440c0 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE5vf_58EPvPKciS3_
// @func 0x00b466d0 sym=_ZN20Unk_NdgiMemAllocatorILj256EE5vf_58EPvPKciS3_
template <uint32_t kPageSize>
void Unk_NdgiMemAllocator<kPageSize>::vf_58(void* p, const char* file, int line, const char* func)
{
    RECON_ASSERT((char*)p >= m_start && (char*)p < m_start + m_numPages * kPageSize,
                 "ptr >= m_start && ptr < m_start + m_numPages * kPageSize",
                 ".\\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h", "Free", 0x1ca);
    sub_0c7e520();
    uint64_t index = ((uint64_t)((char*)p - m_start)) >> kPageShift;
    uint64_t last = index;
    if (m_2970.IsBitSet(index))
        last = m_2970.FindNextClearBit(index);
    if (last == ~0ULL || last >= m_numPages)
        last = m_numPages - 1;
    RECON_ASSERT(m_pageUsed.m_bits.IsBitRangeAllSet(index, last), "m_pageUsed.IsBitRangeAllSet(index, last)",
                 ".\\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h", "Free", 0x1d2);
    if (kPageShift == 14) {   // INFERRED form: only the 16 KB instance searches the queues
        for (uint32_t q = 0; q < kDelayQueueSize; q++) {
            for (uint64_t j = 0; j < m_numDelayedClears[q]; j++) {
                Unk_OrbisDelayedClear* e = &m_a0[q][j];
                if (index == e->m_00) {
                    e->m_08 = NULL;
                    sub_0c7e5e0();
                    return;
                }
                if (index == e->m_10) {
                    e->m_14 = 1;
                    e->m_08 = NULL;
                    sub_0c7e5e0();
                    return;
                }
            }
        }
    }
    sub_0b45740((uint32_t)index, (uint32_t)last + 1 - (uint32_t)index);
    sub_0c7e5e0();
    sub_0c7e3c0(p, file, line, func, 0);
}

// The allocation 0xb444e0 / 0xb46a30 (live class member `Allocate`).
// [N assert function 'AllocateImp', line 0x1bd; inlined PostAllocate of corelib/memory/memory.h, 0xdc]
// First fit: start at the first clear page of the first block whose summary bit is clear; at
// each clear page, the free run ends at the next used page; the run start is rounded up to the
// alignment (in pages).  A run that does not fit continues after the used page, or, past the
// current summary block, at the next block with a clear summary bit.  The pages are marked by
// sub_0b44a40.  bTry: try-lock, no out-of-memory asserts.
// @func 0x00b444e0 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE8AllocateEjjPKciS2_b
// @func 0x00b46a30 sym=_ZN20Unk_NdgiMemAllocatorILj256EE8AllocateEjjPKciS2_b
template <uint32_t kPageSize>
void* Unk_NdgiMemAllocator<kPageSize>::Allocate(U32 size, U32 align, const char* file, int line,
                                                     const char* func, bool bTry)
{
    (void)func;
    if (size == 0) {
        // UNRESOLVED: a bare trap without an assert-handler call [V 0xb4453b -> 0xb44a0f].
        if (!bTry)
            RECON_TRAP();
        return NULL;
    }
    if (align < kPageSize)
        align = kPageSize;
    bool bAssert;   // INFERRED form of r13: set when not trying (0xb4454b)
    if (bTry) {
        if (!sub_0c7e590())
            return NULL;
        bAssert = false;
    } else {
        sub_0c7e520();
        bAssert = true;
    }

    void* pData = NULL;
    U32 sizeUp = size + (kPageSize - 1);
    uint64_t block = m_pageUsed.m_summary.FindFirstClearBit();
    uint64_t page = block == 0 ? m_pageUsed.m_bits.FindFirstClearBit()
                               : m_pageUsed.m_bits.FindNextClearBit((block << kBlockShift) - 1);
    uint32_t numPages = sizeUp >> kPageShift;
    uint32_t alignPages = align >> kPageShift;
    while (page != ~0ULL) {
        // As in the image: a run that would end exactly at the last page is refused (>=) [V 0xb446ce].
        if (page + numPages >= m_numPages)
            break;
        uint64_t used = m_pageUsed.m_bits.FindNextSetBit(page);
        if (used == ~0ULL)
            used = m_numPages;
        uint64_t start = ((uint32_t)page + alignPages - 1) & (uint32_t)-alignPages;
        if (start + numPages <= used) {
            pData = (void*)(m_start + (start << kPageShift));
            sub_0b44a40((uint32_t)start, numPages);
            break;
        }
        if (used >= (block << kBlockShift) + (1ULL << kBlockShift)) {
            block = m_pageUsed.m_summary.FindNextClearBit(block);
            // NOTE: when no summary bit is left (~0), the search below reads a word far outside
            // the array; kept as in the image [V 0xb447c4, 0xb44820].
            used = (block << kBlockShift) - 1;
        }
        page = m_pageUsed.m_bits.FindNextClearBit(used);
    }
    sub_0c7e5e0();

    if ((bAssert || (pData != NULL && bTry)) && pData == NULL && field_40) {
        RECON_ASSERTF(false, "pData", ".\\corelib/memory/memory.h", "PostAllocate", 0xdc,
                      "Allocation failed: %llu bytes %d aligned in %s:%d.\n%s [F:%llu T:%llu]",
                      (U64)(sizeUp & ~(kPageSize - 1)), align, sub_0c86bc0(file), line, sub_0c7d630(),
                      (U64)vf_98(), (U64)vf_90());
    }
    if (pData == NULL && !bTry && field_40) {
        RECON_ASSERTF(false, "pData", ".\\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h", "AllocateImp", 0x1bd,
                      "This OrbisMemoryAllocator has run out of memory.\n");
        return NULL;
    }
    return pData;
}

// Marks numPages pages from `page` used (0xb44a40 / 0xb46fe0): the page bits, the
// run bits of m_2970 (all but the last page), the any-set bits of the blocks, the summary bits of
// the first and last block (recomputed) and of the blocks in between (set), then the free-page
// count and its high-water mark.  The bit loops are vectorised in the image.
// @func 0x00b44a40 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE11sub_0b44a40Ejj
// @func 0x00b46fe0 sym=_ZN20Unk_NdgiMemAllocatorILj256EE11sub_0b44a40Ejj
template <uint32_t kPageSize>
void Unk_NdgiMemAllocator<kPageSize>::sub_0b44a40(uint32_t page, uint32_t numPages)
{
    uint32_t last = page + numPages - 1;
    m_pageUsed.m_bits.SetBitRange(page, last);
    m_2970.SetBitRange(page, last);
    m_2970.ClearBit(last);
    uint32_t firstBlock = page >> kBlockShift;
    uint32_t lastBlock = last >> kBlockShift;
    m_pageUsed.m_any.SetBitRange(firstBlock, lastBlock);
    m_pageUsed.UpdateFullBit(firstBlock);
    if (firstBlock + 1 < lastBlock)
        m_pageUsed.m_summary.SetBitRange(firstBlock + 1, lastBlock - 1);
    if (firstBlock < lastBlock)
        m_pageUsed.UpdateFullBit(lastBlock);
    m_60 -= numPages;
    uint64_t used = m_numPages - m_60;
    if (used > m_68)
        m_68 = used;
}

// Marks numPages pages from `page` free (0xb45740 / 0xb47ce0): the page and run bits,
// the free-page count, the flag m_70, both block bits of the first and last block (recomputed)
// and of the blocks in between (cleared).
// @func 0x00b45740 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE11sub_0b45740Ejj
// @func 0x00b47ce0 sym=_ZN20Unk_NdgiMemAllocatorILj256EE11sub_0b45740Ejj
template <uint32_t kPageSize>
void Unk_NdgiMemAllocator<kPageSize>::sub_0b45740(uint32_t page, uint32_t numPages)
{
    uint32_t last = page + numPages - 1;
    m_pageUsed.m_bits.ClearBitRange(page, last);
    m_2970.ClearBitRange(page, last);
    m_60 += numPages;
    m_70 = 1;
    uint32_t firstBlock = page >> kBlockShift;
    uint32_t lastBlock = last >> kBlockShift;
    m_pageUsed.UpdateFullBit(firstBlock);
    m_pageUsed.UpdateAnyBit(firstBlock);
    if ((uint64_t)firstBlock + 1 < lastBlock) {
        m_pageUsed.m_summary.ClearBitRange((uint64_t)firstBlock + 1, lastBlock - 1);
        m_pageUsed.m_any.ClearBitRange((uint64_t)firstBlock + 1, lastBlock - 1);
    }
    if (firstBlock < lastBlock) {
        m_pageUsed.UpdateFullBit(lastBlock);
        m_pageUsed.UpdateAnyBit(lastBlock);
    }
}

// @func 0x00b48c00 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE11sub_0b48c00Ev
// Runs the delayed clears of the next two queues (16 KB allocator): the queue after the current
// one always, the other one once the frame block of its frame number has +0x9d8 set.  Each entry
// frees (sub_0b45740) its first range, unmarks the object and, when m_14 is set, its second range.
template <uint32_t kPageSize>
void Unk_NdgiMemAllocator<kPageSize>::sub_0b48c00()
{
    for (uint32_t k = 1; k <= 2; k++) {
        uint32_t i = (m_delayClearIndex + k) % kDelayQueueSize;
        if (m_numDelayedClears[i] == 0)
            continue;
        if (*(uint64_t*)((uint8_t*)sub_09b1e60(m_88[i]) + 0x9d8) == 0 &&
            i != (m_delayClearIndex + 1) % kDelayQueueSize)
            continue;
        for (uint64_t j = 0; j < m_numDelayedClears[i]; j++) {
            Unk_OrbisDelayedClear* e = &m_a0[i][j];
            sub_0b45740(e->m_00, e->m_04);
            if (e->m_08)
                e->m_08[0x40] &= ~1;
            if (e->m_14)
                sub_0b45740(e->m_10, e->m_04);
        }
        m_numDelayedClears[i] = 0;
    }
}

// @func 0x00b48dc0 sym=_ZN20Unk_NdgiMemAllocatorILj16384EE17DelayedClearPagesEjjPhj
// [N assert function 'DelayedClearPages', lines 0x11d / 0x11e of ndgi-orbis-mem-allocator.h]
// Queues a page range in the current delay queue with the current frame number (16 KB allocator).
template <uint32_t kPageSize>
void Unk_NdgiMemAllocator<kPageSize>::DelayedClearPages(uint32_t page, uint32_t numPages, uint8_t* pObj,
                                                          uint32_t otherPage)
{
    RECON_ASSERT(m_delayClearIndex < kDelayQueueSize,
                 "m_delayClearIndex >= 0 && m_delayClearIndex < kDelayQueueSize",
                 ".\\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h", "DelayedClearPages", 0x11d);
    RECON_ASSERT(m_numDelayedClears[m_delayClearIndex] < kMaxMoves,
                 "m_numDelayedClears[m_delayClearIndex] < kMaxMoves",
                 ".\\ndlib/render/ndgi/ndgi-orbis-mem-allocator.h", "DelayedClearPages", 0x11e);
    Unk_OrbisDelayedClear* e = &m_a0[m_delayClearIndex][m_numDelayedClears[m_delayClearIndex]];
    e->m_00 = page;
    e->m_04 = numPages;
    e->m_08 = pObj;
    e->m_14 = 0;
    e->m_10 = otherPage;
    pObj[0x40] |= 1;
    m_88[m_delayClearIndex] = *(int64_t*)sub_09b1f00();
    m_numDelayedClears[m_delayClearIndex]++;
}

// The explicit class instantiations above only cover the members defined before them.
template void  Unk_NdgiMemAllocator<0x4000>::vf_58(void*, const char*, int, const char*);
template void  Unk_NdgiMemAllocator<0x100>::vf_58(void*, const char*, int, const char*);
template void* Unk_NdgiMemAllocator<0x4000>::Allocate(U32, U32, const char*, int, const char*, bool);
template void* Unk_NdgiMemAllocator<0x100>::Allocate(U32, U32, const char*, int, const char*, bool);
template void  Unk_NdgiMemAllocator<0x4000>::sub_0b44a40(uint32_t, uint32_t);
template void  Unk_NdgiMemAllocator<0x100>::sub_0b44a40(uint32_t, uint32_t);
template void  Unk_NdgiMemAllocator<0x4000>::sub_0b45740(uint32_t, uint32_t);
template void  Unk_NdgiMemAllocator<0x100>::sub_0b45740(uint32_t, uint32_t);
// Only the 16 KB instance has these two in the image.
template void  Unk_NdgiMemAllocator<0x4000>::sub_0b48c00();
template void  Unk_NdgiMemAllocator<0x4000>::DelayedClearPages(uint32_t, uint32_t, uint8_t*, uint32_t);

inline void* operator new(size_t, void* p) throw() { return p; }

// The complete destructors 0xb34670 / 0xb34680, reached by symbol (a destructor has no address in C++).
void sub_0b34670(void* pThis) __asm__("_ZN20Unk_NdgiMemAllocatorILj16384EED1Ev");
void sub_0b34680(void* pThis) __asm__("_ZN20Unk_NdgiMemAllocatorILj256EED1Ev");

// @func 0x00b48ed0 sym=_GLOBAL__sub_I_ndgi_orbis_device.cpp
// Static initialiser (no callers; its address is in the init table at 0x15554a8).  In order: the two
// page allocators with their destructors registered, the statics g_1a38d10..g_1a38d90, g_1a391a0, and
// the 'GpuEvent' mutex / condition variable storage cleared (0x20 bytes each).
// INFERRED: written as one constructor; in the original these are the initialisers of the separate
// globals.  The allocators are built in place because unk/render.h declares g_19b3a00 / g_19b8770 as
// uint8_t[].
static struct Unk_InitNdgiOrbisDevice
{
    NDGI_INLINE Unk_InitNdgiOrbisDevice()
    {
        new ((void*)g_19b3a00) Unk_NdgiMemAllocator<0x4000>();
        __cxa_atexit(sub_0b34670, g_19b3a00, g_1520448);
        new ((void*)g_19b8770) Unk_NdgiMemAllocator<0x100>();
        __cxa_atexit(sub_0b34680, g_19b8770, g_1520448);
        memset(&g_1a38d10, 0, sizeof(g_1a38d10));
        memset(&g_1a38d30, 0, sizeof(g_1a38d30));
        memset(&g_1a38d50, 0, sizeof(g_1a38d50));
        memset(&g_1a38d70, 0, sizeof(g_1a38d70));
        g_1a38d88 = 0;
        __sync_lock_test_and_set(&g_1a38d90, (uint64_t)0);   // xchg [V 0xb4900f]
        g_1a391a0 = 0x9829aa6a;
        memset(&g_1a391b0, 0, 0x20);
        memset(&g_1a391d0, 0, 0x20);
    }
} s_initNdgiOrbisDevice;
