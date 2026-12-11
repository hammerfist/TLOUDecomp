// ndgi-orbis-device.cpp
// Original path: shared/src/ndlib/render/ndgi/ndgi-orbis-device.cpp (TU 1313)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ndgi/
//   ndgi-orbis-device.cpp' in the asserts (unique-cpp-path-string in the DB).
// Address range 0x0b32f10 - 0x0b49033, 282 functions.  Reconstructed by render-2 (partial: see the
// list of released functions at the end of this header).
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
#include "../../../corelib/memory/allocator-pool.h"   // Unk_Allocator_14f44d8 lock helpers
#include <stdio.h>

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
    int32_t end = m_firstUnsortedElemIndex + m_numUnsortedElems;
    for (int64_t j = m_firstUnsortedElemIndex; (int32_t)j < end; j++) {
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
        m_mask.m_pBits = NULL;
        m_mask.m_numWords = 0;
        m_mask.m_numBits = 0;
        m_mask.m_allocSize = 0;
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
    NDGI_INLINE void Free(T* pData, uint32_t size, uint64_t addr)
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
    uint64_t GetBaseAddress() const { return (uint64_t)m_00 | ((uint64_t)(m_04 & 0xfff) << 32); }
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
struct Unk_NdgiResourceViewObj { uint32_t m_00; uint32_t m_04; uint64_t m_08; };   // 'Resource Views', 0x10 [V 0xb38a65]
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
void sub_0b36470(Unk_NdgiPool<Unk_NdgiTexture2dObj>* pPool, Unk_NdgiTexture2dObj* pData, uint32_t size,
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

static NDGI_INLINE void* Ndgi_AllocateUnpooled(uint64_t size, const char* pFunc, int line)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x44;
    void* ret = sub_0c81270(size, &ctx, 0x10);
    RECON_ASSERT(ret, "ret", NDGI_DEVICE_FILE, pFunc, line);
    return ret;
}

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
void* AllocateInputLayout(void* pPool, uint32_t bPooled)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    if (bPooled)
        return sub_0b36f10(&pPools->m_inputLayouts);
    return Ndgi_AllocateUnpooled(sizeof(Unk_NdgiInputLayoutObj), "AllocateInputLayout", 0x27f);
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
void* AllocateBlendState(void* pPool, uint32_t bPooled)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    if (bPooled)
        return sub_0b372e0(&pPools->m_blendStates);
    return Ndgi_AllocateUnpooled(sizeof(Unk_NdgiBlendStateObj), "AllocateBlendState", 0x29b);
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
void* AllocateDepthStencilState(void* pPool, uint32_t bPooled)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    if (bPooled)
        return sub_0b376b0(&pPools->m_depthStencils);
    return Ndgi_AllocateUnpooled(sizeof(Unk_NdgiDepthStencilObj), "AllocateDepthStencilState", 0x2b7);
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
void* AllocateRasterizerState(void* pPool, uint32_t bPooled)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    if (bPooled)
        return sub_0b37a80(&pPools->m_rasterizers);
    return Ndgi_AllocateUnpooled(sizeof(Unk_NdgiRasterizerObj), "AllocateRasterizerState", 0x2d3);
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
void* AllocateSamplerState(void* pPool, uint32_t bPooled)
{
    Unk_NdgiDevicePools* pPools = (Unk_NdgiDevicePools*)pPool;
    if (bPooled)
        return sub_0b37e50(&pPools->m_samplers);
    return Ndgi_AllocateUnpooled(sizeof(Unk_NdgiSamplerObj), "AllocateSamplerState", 0x2ef);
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
    ctx.field_00 = a ? 0x2e : 0x44;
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
    ctx.field_00 = a ? 0x2e : 0x44;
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
// sub_0b38dd0 (intern), sub_0b391b0 (inline splash.h Insert) and sub_0b39480 (release) are not
// reconstructed in this file (UNRESOLVED: the SIMD hash table of ndlib/util/splash.h).
const char* sub_0b38dd0(Unk_NdgiDevicePools* pPools, const char* pString, const Unk_AllocContext* pCtx);
void sub_0b39480(Unk_NdgiDevicePools* pPools, const char* pString);

// @func 0x00b38fe0
Unk_NdgiStringObj* sub_0b38fe0(Unk_NdgiPool<Unk_NdgiStringObj>* pPool, const Unk_NdgiStringObj* pData)
{
    return pPool->Add(pData);
}

// @func 0x00b39720
void sub_0b39720(Unk_NdgiPool<Unk_NdgiStringObj>* pPool, Unk_NdgiStringObj* pData)
{
    pPool->Free(pData);
}

// sub_0b398a0 (2856 bytes) is not reconstructed; its signature is UNRESOLVED (three pointer
// arguments [V 0xb39880]).
void sub_0b398a0(void* p0, void* p1, void* p2);

// @func 0x00b39880
void sub_0b39880(void* pPool, void* p)
{
    sub_0b398a0(g_19b3a00, p, (char*)pPool + 0x80);
}

// @func 0x00b3a3d0
// Writes "<dir>/vram-bufs.csv": name, size and memory context of every Buffer slot below the
// used count (free slots in that range are printed too, as zeroed entries).
void sub_0b3a3d0(Unk_NdgiDevicePools* pPools)
{
    pPools->m_buffers.Lock();
    char path[0x400];
    sub_037d320(path, "%s/vram-bufs.csv", (const char*)g_1524a70.field_00 + 0x918);
    FILE* f = fopen(path, "w");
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

// @func 0x00b3db30
bool sub_0b3db30(void)
{
    return true;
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

// ---- pre-tiled texture creation (0xb3f430, 1.2 KB, not reconstructed) -----------------------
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

// @func 0x00b3f400
// No direct callers.  The first argument is not read.
void* sub_0b3f400(void* p, const Unk_AllocContext* pCtx, const void* pData, uint32_t size, const uint64_t* pDesc)
{
    (void)p;
    Unk_AllocContext ctx = { pCtx->field_00 };
    return sub_0b3f430(&ctx, pData, size, pDesc);
}

// @func 0x00b3f920
// Pre-tiled texture (CreatePreTiledTexture, UpdateStreamingState): *ppTex = the new object;
// non-zero when it is not NULL.  pDevice is not read.
// UNRESOLVED: the original returns a bool in al [V 0xb3f946]; unk/render.h declares uint32_t.
uint32_t sub_0b3f920(void** ppTex, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const void* pData,
                     uint32_t size, const uint64_t* pDesc)
{
    (void)pDevice;
    Unk_AllocContext ctx = { pCtx->field_00 };
    void* tex = sub_0b3f430(&ctx, pData, size, pDesc);
    *ppTex = tex;
    return tex != NULL;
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
    return status.fullWidth > 1920 && status.fullHeight > 1080;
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
    sub_0b2a760(ppShader, pDevice, &ctx, pData, size, name);
}

// @func 0x00b3da10
void sub_0b3da10(Unk_GfxDevice* pDevice, const uint32_t* pMemType, void** ppShader, const void* pData,
                 uint64_t size, const char* name)
{
    Unk_AllocContext ctx = { *pMemType };
    sub_0b2b3d0(ppShader, pDevice, &ctx, pData, size, name);
}

// @func 0x00b3da40
// UNRESOLVED: size and name are also passed in r8 / r9 [V 0xb3da40]; 0xb2b050 is declared with four.
void sub_0b3da40(Unk_GfxDevice* pDevice, const uint32_t* pMemType, void** ppShader, const void* pData,
                 uint64_t size, const char* name)
{
    (void)size;
    (void)name;
    Unk_AllocContext ctx = { *pMemType };
    sub_0b2b050(ppShader, pDevice, &ctx, pData);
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
// sub_0b3e360 (4.2 KB, texture creation) and sub_0b3fe70 (1.1 KB) are not reconstructed here;
// parameter lists from the calls below [V 0xb3fb11, 0xb3fe57], roles UNRESOLVED.
void* sub_0b3e360(const Unk_AllocContext* pCtx, const uint64_t* pDesc, const void* pInit, void** ppSecond);
void* sub_0b3fe70(const Unk_AllocContext* pCtx, const uint64_t* pDesc, const void* pInit);

// @func 0x00b3fae0
// [N assert function 'Create', line 0xbde: 'pSecondTexture']
uint32_t sub_0b3fae0(void** ppTex, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const uint64_t* pDesc,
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

// @func 0x00b402d0
// [N assert function 'Create', line 0xcab]
uint32_t sub_0b402d0(void** ppObj, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const uint64_t* pDesc,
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
// Same-TU functions not reconstructed in this file; parameters from abi [V].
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

// The ndgi format of a texture object (+0x26) ('textureMap.GetDesc().m_format' [N]).
static inline uint32_t Ndgi_TextureFormat(const void* pTex)
{
    return *(const uint16_t*)((const uint8_t*)pTex + 0x26);
}

// 0xb406d0 (1 KB, view creation) is not reconstructed; parameter list from the call [V 0xb40b8e].
void* sub_0b406d0(void* pTex, uint32_t mips);

// @func 0x00b40af0
// View Create (assert function 'Create', lines 0xd5e / 0xd5f): only when the handle is still
// empty.  pDevice and the last argument are not read.
// UNRESOLVED: the original returns a bool in al [V 0xb40b96]; unk/render.h declares uint32_t.
uint32_t sub_0b40af0(void** ppView, Unk_GfxDevice* pDevice, void* pTex, uint32_t mips, uint32_t a)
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

// @func 0x00b41740
// First argument unread; tail call.  UNRESOLVED: the return type of sub_0b41750.
void* sub_0b41740(void* pDevice, void* p)
{
    return sub_0b41750(p);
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
    *(uint32_t*)((uint8_t*)*ph + 0x20) = *pValue;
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
    return (uint64_t)p[0] | ((uint64_t)(p[1] & 0xfff) << 32);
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

// @func 0x00b438f0
bool sub_0b438f0(void* const* ph)
{
    return *ph != NULL;
}

// First 16 bytes of a buffer object (the descriptor words) [V 0xb43963]. FILE-LOCAL.
struct Unk_NdgiQword2 { uint64_t m_00; uint64_t m_08; };

// @func 0x00b43960
Unk_NdgiQword2 sub_0b43960(void* const* ph)
{
    return *(const Unk_NdgiQword2*)*ph;
}

// @func 0x00b43c50
// Only for views whose dword 0 has type bits 2 or 3.
void sub_0b43c50(void* const* ppView, uint32_t firstMip, uint32_t numMips)
{
    uint8_t* pObj = (uint8_t*)*ppView;
    uint32_t type = *(uint32_t*)pObj & 3;
    if (type == 3 || type == 2)
        sub_0e071d0(*(void**)(pObj + 8), firstMip, numMips);
}
