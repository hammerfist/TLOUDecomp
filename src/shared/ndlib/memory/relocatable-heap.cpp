// relocatable-heap.cpp
//
// TU 1015, 42 functions, 0x00987040 .. 0x009899d1.  Reconstructed by recon-mem.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/memory/relocatable-heap.cpp
//
// What it is: RelocatableHeap (types in relocatable-heap.h), a heap whose
// blocks can be moved to close the gaps between them.  Init takes one memory
// range: the record array first, the 128-aligned heap after it.  Blocks are
// allocated at the end of a gap (AllocBlock); every update (vf_00) moves up to
// field_b8 (10) blocks down into earlier gaps and, when a gap of field_bc bytes
// cannot be found although enough memory is free, relocates more.  A moved
// block's object is told the delta through its slot +0x10, and an optional
// callback (field_08) sees every move.  Free memory may be filled with
// 0x7fbbeeee (sub_09889a0) so that ProcessHeap can scan for stale data.  The
// whole structure is guarded by a spin lock (Unk_SpinLock, unk/memory.h).
// The ProcessHeap (src/shared/ndlib/process/process-heap.cpp) derives from it.
//
// Names from strings: RelocatableHeap, RelocatableHeapRecord, Init,
// ValidateInternal, AllocBlock, NewRecord, CollapseGap, ShiftRecordDown,
// ShiftRecordUp, m_pFirstGap, m_activeRecordCount, m_maxRecordCount,
// maxNumItems, numBytes, memUsed, memFree, heapSize, iActiveCount, iDeadCount.
// Everything else is INFERRED; unnamed members keep sub_ names.
#include <string.h>

#include "unk/assert.h"
#include "unk/memory.h"       // spin lock, sub_0c76d00 (pattern fill)
#include "unk/nd-tu-statics.h"
#include "unk/startup.h"      // sub_0c84610, sub_0c84a70, g_1524a70
#include "relocatable-heap.h"

// @func 0x00987040 sym=_ZL11sub_0987040PcmPKcz
// @func 0x00987100 sym=_ZL11sub_0987100PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0987040, sub_0987100)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/memory/relocatable-heap.cpp";

static const uint64_t kFillPattern64 = 0x7fbbeeee7fbbeeeeull;   // sub_09889a0() twice

// Outside this TU.
void sub_006dc00(char* buf, const char* fmt, ...);   // devmenu.cpp (TU 74): vsnprintf into a 0x100-byte buffer
void sub_0bedd70(const char* fmt, ...);              // tu_1388.cpp: error print
extern uint8_t  g_179f820[];   // screen description; +0x34 / +0x3c / +0x40 int32 read here [V] [I]
extern bool     g_16e45b2;     // ValidateInternal runs only when set (or forced) [V] [I]
extern uint32_t g_17699fc;     // debug draw: scroll offset in bytes (zoom mode) [V] [I]

// Colour as passed to the window-context draw functions (4 bytes r, g, b, a in
// memory order).  INFERRED: the constructor is not constexpr (the function-local
// statics below have guard variables).
struct Unk_Color32
{
    Unk_Color32(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
    uint8_t m_r, m_g, m_b, m_a;
};
inline Unk_Color32::Unk_Color32(uint8_t r, uint8_t g, uint8_t b, uint8_t a) : m_r(r), m_g(g), m_b(b), m_a(a)
{
}
// window-context.cpp (TU 1257), roles INFERRED from the arguments.
void sub_0ac50e0(void* pCtx, Unk_Color32 color, float x0, float y0, float x1, float y1);   // filled rectangle
void sub_0ac4e40(void* pCtx, Unk_Color32 color, float x0, float y0, float x1, float y1);   // line

// @func 0x00988990
// Alignment of every block (callers in other TUs, e.g. process-spawn-info.cpp).
uint32_t sub_0988990()
{
    return 0x80;
}

// @func 0x009889a0
// Fill pattern of free memory (ProcessHeap::ScanForProcessDroppings).
uint32_t sub_09889a0()
{
    return 0x7fbbeeee;
}

// @func 0x00987220
// Default debug draw placement, from the screen description g_179f820.
Unk_RelocHeapDrawParams::Unk_RelocHeapDrawParams()
{
    field_00 = *(const int32_t*)(g_179f820 + 0x3c);
    field_04 = *(const int32_t*)(g_179f820 + 0x40);
    field_08 = 0x14;
    field_0c = 5;
    field_10 = 8;
    field_14 = *(const int32_t*)(g_179f820 + 0x34) - 0x28;
    field_18 = 1;
}

// @func 0x00987260
RelocatableHeap::RelocatableHeap() : field_08(NULL)
{
    m_pHeapStart = NULL;
    m_pHeapEnd = NULL;
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    m_lock.field_10 = 0;
    field_e0 = 0x10;
    field_e4 = -1;
    field_f2 = 0;
    field_f0 = 0;
    field_e8 = 0;
    field_e9 = 0;
    field_ea = 0;
    field_eb = 0;
    field_ec = 0;
    field_ed = 0;
    field_ee = 0;
    field_ef = 0;
    field_f3 = 1;
    field_b8 = 10;
}

// @func 0x009872e0
// Function name and texts from its assert.  The record array takes the start
// of the memory, the heap the 128-aligned rest.
void RelocatableHeap::Init(void* pMem, uint64_t numBytes, uint32_t maxNumItems, uint32_t a4, uint32_t a5)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    const uint64_t recordBytes = (uint64_t)maxNumItems * sizeof(RelocatableHeapRecord);
    RECON_ASSERTF(recordBytes <= numBytes, "maxNumItems * sizeof(RelocatableHeapRecord) <= numBytes", s_file, "Init",
                  0x57, "Supplied insufficient memory for relo heap: %d bytes for %d records", numBytes, maxNumItems);
    m_maxRecordCount = maxNumItems;
    m_activeRecordCount = 0;
    field_b4 = a4;
    field_bc = a5;
    m_pRecords = (RelocatableHeapRecord*)pMem;
    m_pHeapStart = (uint8_t*)(((uintptr_t)pMem + recordBytes + 0x7f) & ~(uintptr_t)0x7f);
    m_pHeapEnd = (uint8_t*)(((uintptr_t)pMem + numBytes) & ~(uintptr_t)0x7f);
    sub_0987440();
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00987440
// Fills the whole range with the pattern, makes the active list empty
// (head <-> tail) and puts every record on the dead list in array order.
void RelocatableHeap::sub_0987440()
{
    sub_0c76d00(m_pRecords, kFillPattern64, (uint32_t)(m_pHeapEnd - (uint8_t*)m_pRecords));
    m_head.m_pNext = &m_tail;
    m_head.m_pPrev = &m_tail;
    m_head.m_pMem = m_pHeapStart;
    m_head.m_allocatedSize = 0;
    m_tail.m_pNext = &m_head;
    m_tail.m_pPrev = &m_head;
    m_tail.m_pMem = m_pHeapEnd;
    m_tail.m_allocatedSize = 0;
    m_deadList.m_pNext = &m_deadList;
    m_deadList.m_pPrev = &m_deadList;
    m_deadList.m_pMem = NULL;
    m_deadList.m_allocatedSize = 0;

    RelocatableHeapRecord* pPrev = &m_deadList;
    uint32_t i = 0;
    for (; i < m_maxRecordCount - 1; ++i) {
        m_pRecords[i].sub_0989bc0(pPrev, &m_pRecords[i + 1]);
        pPrev = &m_pRecords[i];
    }
    m_pRecords[i].sub_0989bc0(pPrev, &m_deadList);

    m_pFirstGap = &m_head;
    field_b0 = 0;
    field_eb = 0;
}

// @func 0x00987560
// The only virtual function: per-update validation and relocation step.
void RelocatableHeap::vf_00()
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    ValidateInternal(false);
    if (field_f3)
        sub_0987870();
    Unk_SpinLockRelease(&m_lock.m_word);
}

#define RH_VALIDATE(cond, text, line)                                         \
    do {                                                                      \
        RECON_ASSERT(cond, text, s_file, "ValidateInternal", line);           \
        if (!(cond))                                                          \
            return false;                                                     \
    } while (0)

// @func 0x009875f0
// Function name and texts from its asserts.  Skipped (true) unless the global
// switch g_16e45b2 is set or force is passed.
bool RelocatableHeap::ValidateInternal(bool force)
{
    if (!g_16e45b2 && !force)
        return true;

    RelocatableHeapRecord* pFirstGap = m_head.sub_0989c40() ? &m_head : NULL;
    uint32_t memFree = (uint32_t)m_head.sub_0989c40();
    uint32_t memUsed = 0;
    uint32_t iActiveCount = 0;
    for (RelocatableHeapRecord* p = m_head.m_pNext; p != &m_tail; p = p->m_pNext) {
        if (!p->Validate())
            return false;
        memUsed += p->sub_0989c10();
        if (p->sub_0989c40()) {
            memFree += p->sub_0989c40();
            if (!pFirstGap)
                pFirstGap = p;
        }
        ++iActiveCount;
    }
    RH_VALIDATE(pFirstGap == m_pFirstGap, "pFirstGap == m_pFirstGap", 0x1ab);

    const uint64_t heapSize = m_pHeapEnd - m_pHeapStart;
    RH_VALIDATE((uint32_t)(memUsed + memFree) == heapSize, "(memUsed + memFree) == heapSize", 0x1b1);

    uint32_t iDeadCount = 0;
    for (RelocatableHeapRecord* p = m_deadList.m_pNext; p != &m_deadList; p = p->m_pNext) {
        if (!p->Validate())
            return false;
        ++iDeadCount;
    }
    RH_VALIDATE(iActiveCount == m_activeRecordCount, "iActiveCount == m_activeRecordCount", 0x1bd);
    RH_VALIDATE((iActiveCount + iDeadCount) == m_maxRecordCount, "(iActiveCount + iDeadCount) == m_maxRecordCount",
                0x1c1);
    return true;
}

// First record at or after p with a gap behind it, else the tail.
inline RelocatableHeapRecord* RelocatableHeap::FindGapFrom(RelocatableHeapRecord* p)
{
    while (p->sub_0989c40() == 0) {
        p = p->m_pNext;
        if (p == &m_tail)
            return &m_tail;
    }
    return p;
}

// @func 0x00987870
// Relocation step (lock held): field_b8 moves; then, when at least field_bc
// bytes are free but no gap of that size exists, twice as many moves, and if
// that is still not enough, as many moves as there are blocks.
void RelocatableHeap::sub_0987870()
{
    field_eb = 0;
    const uint32_t numRelocs = field_b8;
    if (field_ec)
        sub_09884d0(numRelocs);
    else
        sub_0988550(numRelocs);

    if (field_bc == 0 || sub_0987fe0() < field_bc || sub_0987f90(field_bc) != &m_tail)
        return;

    char msg[0x100];
    sub_006dc00(msg,
                "Failed to find a %dk gap in the relocatable heap, triggering extra relocations! (%d free)\n",
                field_bc >> 10, sub_0987fe0());
    sub_0bedd70(msg);
    sub_0988550(field_b8 * 2);
    if (sub_0987f90(field_bc) != &m_tail)
        return;

    char tmp[0x100];
    sub_006dc00(tmp,
                "Extra relocations failed to create a %dk gap in the relocatable heap, relocating the entire heap! "
                "(%d free)\n",
                field_bc >> 10, sub_0987fe0());
    strncpy(msg, tmp, sizeof(msg) - 1);
    msg[sizeof(msg) - 1] = 0;
    sub_0bedd70(msg);
    sub_0988550(m_activeRecordCount);
}

// @func 0x00987ac0
// The memory holding the heap object or its records moved by delta: fix
// every pointer into [lo, hi).
void RelocatableHeap::sub_0987ac0(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    for (uint32_t i = 0; i < m_maxRecordCount; ++i)
        m_pRecords[i].sub_0989df0(delta, lo, hi);
    m_head.sub_0989df0(delta, lo, hi);
    m_tail.sub_0989df0(delta, lo, hi);
    m_deadList.sub_0989df0(delta, lo, hi);
    Unk_RelocatePointer(m_pFirstGap, delta, lo, hi);
    Unk_RelocatePointer(m_pRecords, delta, lo, hi);
    Unk_RelocatePointer(m_pHeapStart, delta, lo, hi);
    Unk_RelocatePointer(m_pHeapEnd, delta, lo, hi);
}

// @func 0x00987be0
void RelocatableHeap::sub_0987be0()
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    sub_0987440();
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00987c60
// Function name from its message.  The block goes at the end of the first gap
// that fits, or (bLargest) of the largest gap, then taking at least half of
// that gap (but no more than the gap).  NULL when there is no gap or record.
RelocatableHeapRecord* RelocatableHeap::AllocBlock(uint64_t size, bool bLargest)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    ValidateInternal(false);
    RelocatableHeapRecord* const pGap = bLargest ? sub_0987f10() : sub_0987f90(size);
    RelocatableHeapRecord* pResult = NULL;
    if (pGap == &m_tail || (!bLargest && pGap->sub_0989c40() < size)) {
        sub_0c84610(6);
        sub_0c84a70(" RelocatableHeap::AllocBlock() FindGap failed. blockSize = %d \n", size);
        sub_0c84610(6);
        sub_0c84a70(" Total Size: %d\n", sub_0987fe0());
    } else {
        RelocatableHeapRecord* const pRec = NewRecord();
        if (pRec != &m_deadList) {
            pRec->m_pMem = pGap->sub_0989c80();
            pRec->m_pObject = NULL;
            if (bLargest) {
                const uint64_t gap = pGap->sub_0989c40();
                uint64_t s = gap >> 1;
                if (s <= size)
                    s = size;
                if (s >= gap)
                    s = gap;
                size = s;
            }
            pRec->m_allocatedSize = (uint32_t)size;
            ++m_activeRecordCount;
            pRec->sub_0989bf0(pGap, pGap->m_pNext);
            if (m_pFirstGap == pGap)
                m_pFirstGap = FindGapFrom(pGap);
            ValidateInternal(false);
            pResult = pRec;
        }
    }
    Unk_SpinLockRelease(&m_lock.m_word);
    return pResult;
}

// @func 0x00987f10
// Record followed by the largest gap (the tail when there is no gap).
RelocatableHeapRecord* RelocatableHeap::sub_0987f10()
{
    RelocatableHeapRecord* pBest = &m_tail;
    uint64_t bestSize = 0;
    for (RelocatableHeapRecord* p = m_pFirstGap; p != &m_tail;) {
        const uint64_t gap = p->sub_0989c40();
        if (gap > bestSize) {
            pBest = p;
            bestSize = gap;
        }
        do
            p = p->m_pNext;
        while (p != &m_tail && p->sub_0989c40() == 0);
    }
    return pBest;
}

// @func 0x00987f90
// First record from m_pFirstGap with a gap of at least size, else the tail.
RelocatableHeapRecord* RelocatableHeap::sub_0987f90(uint64_t size)
{
    RelocatableHeapRecord* p = m_pFirstGap;
    RelocatableHeapRecord* const pTail = &m_tail;
    // Q14: the entry test and the loop test are separate [V 0x987fab, 0x987fc1].
    if (pTail != p) {
        do {
            if (p->sub_0989c40() >= size)
                return p;
            p = p->m_pNext;
        } while (p != pTail);
    }
    return pTail;
}

// @func 0x00987fe0
// Sum of all gaps (32-bit).
uint32_t RelocatableHeap::sub_0987fe0()
{
    uint32_t total = 0;
    for (RelocatableHeapRecord* p = &m_head; p != &m_tail; p = p->m_pNext)
        total += (uint32_t)p->sub_0989c40();
    return total;
}

// @func 0x00988030
// Function name from its message.  Takes the first dead record.  When there is
// none the message is printed and the dead-list sentinel itself is returned.
RelocatableHeapRecord* RelocatableHeap::NewRecord()
{
    RelocatableHeapRecord* const p = m_deadList.m_pNext;
    if (p == &m_deadList) {
        sub_0c84610(6);
        sub_0c84a70(" RelocatableHeap::NewRecord() ran out of records!\n");
    } else {
        p->m_pMem = NULL;
        p->m_allocatedSize = 0;
        p->field_24 = 0;
        p->sub_0989cb0();
    }
    return p;
}

// @func 0x00988090
// First record from pStart with a gap of at least size, else the tail.
RelocatableHeapRecord* RelocatableHeap::sub_0988090(uint64_t size, RelocatableHeapRecord* pStart)
{
    for (RelocatableHeapRecord* p = pStart; p != &m_tail; p = p->m_pNext) {
        if (p->sub_0989c40() >= size)
            return p;
    }
    return &m_tail;
}

// @func 0x009880e0
// True when AllocBlock(size, false) would find a gap and a free record.
bool RelocatableHeap::sub_09880e0(uint64_t size)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    const bool ok = sub_0987f90(size) != &m_tail && m_deadList.m_pNext != &m_deadList;
    Unk_SpinLockRelease(&m_lock.m_word);
    return ok;
}

// @func 0x009881a0
// Frees a block: optional pattern fill, first-gap update, record back to the
// dead list.
void RelocatableHeap::sub_09881a0(RelocatableHeapRecord* pRec)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    ValidateInternal(false);
    if (field_eb && pRec->m_allocatedSize)
        sub_0c76d00(pRec->m_pMem, kFillPattern64, pRec->m_allocatedSize);
    RelocatableHeapRecord* const pPrev = pRec->m_pPrev;
    if (m_pFirstGap == pRec || pPrev->m_pMem < m_pFirstGap->m_pMem)
        m_pFirstGap = pPrev;
    --m_activeRecordCount;
    pRec->sub_0989cb0();
    sub_09882a0(pRec);
    pRec->m_allocatedSize = 0;
    pRec->m_pMem = NULL;
    pRec->m_pObject = NULL;
    ValidateInternal(false);
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x009882a0
void RelocatableHeap::sub_09882a0(RelocatableHeapRecord* pRec)
{
    pRec->sub_0989bf0(&m_deadList, m_deadList.m_pNext);
}

// @func 0x009882c0
// Shrinks a block to newSize (aligned up to 0x80); the freed tail is filled
// when field_eb is set.  No lock is taken.
void RelocatableHeap::sub_09882c0(RelocatableHeapRecord* pRec, uint64_t newSize)
{
    ValidateInternal(false);
    const uint64_t aligned = (newSize + 0x7f) & ~(uint64_t)0x7f;
    if (aligned < pRec->m_allocatedSize) {
        uint8_t* const pOldEnd = pRec->sub_0989c80();
        pRec->m_allocatedSize = (uint32_t)aligned;
        uint8_t* const pNewEnd = pRec->sub_0989c80();
        if (field_eb)
            sub_0c76d00(pNewEnd, kFillPattern64, pOldEnd - pNewEnd);
        if (m_pFirstGap && pRec->m_pMem < m_pFirstGap->m_pMem)
            m_pFirstGap = pRec;
    }
    ValidateInternal(false);
}

// @func 0x00988360
// Fills every gap with the pattern and remembers that it did.
void RelocatableHeap::sub_0988360()
{
    for (RelocatableHeapRecord* p = &m_head; p != &m_tail; p = p->m_pNext) {
        const uint32_t gap = p->sub_0989c40();
        if (gap)
            sub_0c76d00(p->sub_0989c80(), kFillPattern64, gap);
    }
    field_eb = 1;
}

// @func 0x009883e0
// Walks backwards from pStart to the first record whose gap is at least size;
// NULL when the head is reached (the head itself is not checked).
RelocatableHeapRecord* RelocatableHeap::sub_09883e0(uint64_t size, RelocatableHeapRecord* pStart)
{
    for (RelocatableHeapRecord* p = pStart; p != &m_head; p = p->m_pPrev) {
        if (p->sub_0989c40() >= size)
            return p;
    }
    return NULL;
}

// @func 0x00988440
bool RelocatableHeap::sub_0988440(bool force)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    const bool ok = ValidateInternal(force);
    Unk_SpinLockRelease(&m_lock.m_word);
    return ok;
}

// @func 0x009884d0
// Shifts blocks after the first gap down by their own gap (ShiftRecordDown)
// until numRelocs moves were made.
void RelocatableHeap::sub_09884d0(uint32_t numRelocs)
{
    if (m_pFirstGap == &m_tail)
        return;
    RelocatableHeapRecord* p = m_pFirstGap->m_pNext;
    if (p == &m_tail)
        return;
    const uint32_t target = numRelocs + field_b0;
    do {
        if (p->m_pPrev->sub_0989c40()) {
            ShiftRecordDown(p);
            if (field_b0 == target)
                return;
        }
        p = p->m_pNext;
    } while (p != &m_tail);
}

// @func 0x00988550
// Moves movable blocks down into the nearest earlier gap that can take them
// (a gap directly in front also counts the block's own size), relinking the
// record behind that gap, until numRelocs moves were made.
void RelocatableHeap::sub_0988550(uint32_t numRelocs)
{
    RelocatableHeapRecord* pGap = m_pFirstGap;
    if (pGap == &m_tail)
        return;
    RelocatableHeapRecord* p = pGap->m_pNext;
    if (p == &m_tail)
        return;
    const uint32_t limit = field_b0 + numRelocs;
    if (field_b0 >= limit)
        return;

    uint8_t* gapMem = pGap->m_pMem;
    RelocatableHeapRecord* gapNext = p;
    do {
        if (p->m_pObject->vf_20()) {
            const uint32_t size = p->sub_0989c10();
            uint8_t* const recMem = p->m_pMem;
            uint32_t avail = (p == gapNext ? size : 0) + (uint32_t)pGap->sub_0989c40();
            bool below = gapMem < recMem;
            while (below && size > avail) {
                pGap = gapNext;
                if (pGap == &m_tail)
                    return;
                while (pGap->sub_0989c40() == 0) {
                    pGap = pGap->m_pNext;
                    if (pGap == &m_tail)
                        return;
                }
                gapMem = pGap->m_pMem;
                gapNext = pGap->m_pNext;
                avail = (p == gapNext ? size : 0) + (uint32_t)pGap->sub_0989c40();
                below = gapMem < recMem;
            }
            if (below && size <= avail) {
                const bool adjacent = (p == gapNext);
                ValidateInternal(false);
                sub_0988bf0(p, pGap->sub_0989c80());
                if (!adjacent) {
                    p->sub_0989cb0();
                    p->sub_0989bf0(pGap, gapNext);
                }
                RelocatableHeapRecord* const pOldFirstGap = m_pFirstGap;
                RelocatableHeapRecord* const pNewGap = FindGapFrom(p);
                if (pOldFirstGap == pGap)
                    m_pFirstGap = pNewGap;
                ValidateInternal(false);
                if (pNewGap == &m_tail)
                    return;
                pGap = pNewGap;
                gapMem = pNewGap->m_pMem;
                gapNext = pNewGap->m_pNext;
            }
        }
        p = p->m_pNext;
    } while (p != &m_tail && field_b0 < limit);
}

// @func 0x009887c0
// Size of the whole Init range in use (records + heap), 32-bit.
uint32_t RelocatableHeap::sub_09887c0()
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    const uint32_t size = (uint32_t)(m_pHeapEnd - (uint8_t*)m_pRecords);
    Unk_SpinLockRelease(&m_lock.m_word);
    return size;
}

// @func 0x00988840
uint32_t RelocatableHeap::sub_0988840()
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    uint32_t total = 0;
    for (RelocatableHeapRecord* p = &m_head; p != &m_tail; p = p->m_pNext)
        total += p->sub_0989c40();
    Unk_SpinLockRelease(&m_lock.m_word);
    return total;
}

// @func 0x009888e0
// Largest gap (32-bit).
uint32_t RelocatableHeap::sub_09888e0()
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    uint32_t largest = 0;
    for (RelocatableHeapRecord* p = &m_head; p != &m_tail; p = p->m_pNext) {
        const uint32_t gap = p->sub_0989c40();
        if (gap && gap > largest)
            largest = gap;
    }
    Unk_SpinLockRelease(&m_lock.m_word);
    return largest;
}

// @func 0x009889b0
// Function name from its message: closes the gap behind pRec by shifting the
// next block down.
void RelocatableHeap::CollapseGap(RelocatableHeapRecord* pRec)
{
    RelocatableHeapRecord* const pNext = pRec->m_pNext;
    if (pNext == &m_tail) {
        sub_0c84610(6);
        sub_0c84a70(" RelocatableHeap::CollapseGap(): end of list\n");
        return;
    }
    ShiftRecordDown(pNext);
}

// @func 0x009889e0
// Function name from its message: moves the block down over the gap in front
// of it (when its object allows).
void RelocatableHeap::ShiftRecordDown(RelocatableHeapRecord* pRec)
{
    ValidateInternal(false);
    RelocatableHeapRecord* const pPrev = pRec->m_pPrev;
    const uint64_t gap = pPrev->sub_0989c40();
    if (gap == 0) {
        sub_0c84610(6);
        sub_0c84a70(" RelocatableHeap::ShiftRecordDown(): no gap\n");
        return;
    }
    if (pRec->m_pObject->vf_20()) {
        sub_0988bf0(pRec, pRec->m_pMem - gap);
        if (m_pFirstGap == pPrev)
            m_pFirstGap = pRec;
    }
    ValidateInternal(false);
}

// @func 0x00988af0
// Function name from its message: moves the block up over the gap behind it.
void RelocatableHeap::ShiftRecordUp(RelocatableHeapRecord* pRec)
{
    ValidateInternal(false);
    const uint64_t gap = pRec->sub_0989c40();
    if (gap == 0) {
        sub_0c84610(6);
        sub_0c84a70(" RelocatableHeap::ShiftRecordUp(): no gap\n");
        return;
    }
    if (pRec->m_pObject->vf_20()) {
        sub_0988bf0(pRec, pRec->m_pMem + gap);
        if (m_pFirstGap == pRec)
            m_pFirstGap = pRec->m_pPrev;
    }
    ValidateInternal(false);
}

// @func 0x00988bf0
// Moves one block to pDest: callback, object fix-up (delta, old range),
// memmove, record update, move count.  Links are not changed.
void RelocatableHeap::sub_0988bf0(RelocatableHeapRecord* pRec, uint8_t* pDest)
{
    uint8_t* const pOld = pRec->m_pMem;
    const int64_t delta = pDest - pOld;
    const uint64_t size = pRec->sub_0989c10();
    if (field_08)
        field_08(pRec, size, delta);
    pRec->m_pObject->vf_10(delta, (uintptr_t)pOld, (uintptr_t)(pOld + size));
    memmove(pDest, pRec->m_pMem, size);
    pRec->m_pMem = pDest;
    pRec->m_pObject = (Unk_RelocatableObject*)pDest;
    ++field_b0;
}

// @func 0x00988c90
// Mirror of sub_0988550 from the tail: moves movable blocks up to the end of a
// later gap.  Faithful quirks: the search stops the whole pass (instead of
// skipping the block) when no gap is found, and the remembered gap address is
// not refreshed after a move.
void RelocatableHeap::sub_0988c90(uint32_t numRelocs)
{
    RelocatableHeapRecord* p = m_tail.m_pPrev;
    if (p == &m_head)
        return;
    const uint32_t limit = field_b0 + numRelocs;
    if (field_b0 >= limit)
        return;

    uint8_t* gapMem = p->m_pMem;
    RelocatableHeapRecord* pGap = p;
    do {
        uint8_t* const recMem = p->m_pMem;
        if (p->m_pObject->vf_20()) {
            const uint32_t size = p->sub_0989c10();
            uint32_t gapSize = pGap->sub_0989c40();
            uint8_t* gapEnd = pGap->sub_0989c80();
            uint32_t avail = (pGap == p ? size : 0) + gapSize;
            bool tooSmall = size > avail;
            bool below = gapMem < recMem;
            if (!below && tooSmall) {
                for (;;) {
                    if (pGap == &m_head)
                        break;
                    pGap = pGap->m_pPrev;
                    if (pGap == &m_head)
                        return;
                    while (pGap->sub_0989c40() == 0) {
                        pGap = pGap->m_pPrev;
                        if (pGap == &m_head)
                            return;
                    }
                    if (pGap == NULL)
                        return;
                    gapMem = pGap->m_pMem;
                    gapSize = pGap->sub_0989c40();
                    gapEnd = pGap->sub_0989c80();
                    avail = (pGap == p ? size : 0) + gapSize;
                    tooSmall = size > avail;
                    below = gapMem < recMem;
                    if (below || !tooSmall)
                        break;
                }
            }
            if (tooSmall || below)
                return;
            ValidateInternal(false);
            sub_0988bf0(p, gapEnd + gapSize - size);
            RelocatableHeapRecord* const pPrev = p->m_pPrev;
            if (p != pGap) {
                p->sub_0989cb0();
                p->sub_0989bf0(pGap, pGap->m_pNext);
            }
            if (recMem <= m_pFirstGap->m_pMem)
                m_pFirstGap = pPrev;
            ValidateInternal(false);
        }
        p = p->m_pPrev;
    } while (p != &m_head && field_b0 < limit);
}

// @func 0x00988f20
// One relocation step for every block, alternating between moving up
// (sub_0988c90) and down.
void RelocatableHeap::sub_0988f20()
{
    const uint32_t n = m_activeRecordCount;
    if (n == 0)
        return;
    if (field_f2)
        sub_0988c90(n);
    else if (field_ec)
        sub_09884d0(n);
    else
        sub_0988550(n);
    field_f2 ^= 1;
}

// @func 0x00988fd0
// Moves one block into the first gap that can take it (not its own gap),
// relinks it there and recomputes m_pFirstGap from the head.
void RelocatableHeap::sub_0988fd0(RelocatableHeapRecord* pRec)
{
    if (!pRec->m_pObject->vf_20())
        return;
    if (m_pFirstGap == &m_tail)
        return;
    const uint32_t size = pRec->sub_0989c10();
    RelocatableHeapRecord* pGap = sub_0987f90(size);
    if (pGap == &m_tail)
        return;
    if (pGap == pRec) {
        pGap = sub_0988090(size, pRec->m_pNext);
        if (pGap == &m_tail)
            return;
    }
    ValidateInternal(false);
    sub_0988bf0(pRec, pGap->sub_0989c80());
    pRec->sub_0989cb0();
    pRec->sub_0989bf0(pGap, pGap->m_pNext);
    m_pFirstGap = FindGapFrom(&m_head);
    ValidateInternal(false);
}

// @func 0x00989190
// Empty in this build (debug output compiled out); called from
// snapshot-node-heap.cpp (0x9bb400) with two pointer arguments.
void RelocatableHeap::sub_0989190(void* a1, void* a2)
{
    (void)a1;
    (void)a2;
}

// @func 0x009891a0
// Debug draw of the heap as a bar: one pixel column per blocksPerColumn
// 128-byte blocks, one rectangle per block (red shades: field_24 set, magenta:
// movable, blue: fixed; three shades alternate), the record with index
// field_e4 highlighted.  In zoom mode (field_ea) the view scrolls with two pad
// buttons and arrows mark more data on either side.  pCtx may be NULL (then
// only the movability queries run).
void RelocatableHeap::sub_09891a0(void* pCtx, const Unk_RelocHeapDrawParams* pParams)
{
    const Unk_Color32 kFixed[3] = {Unk_Color32(0x00, 0x00, 0xff, 0xff), Unk_Color32(0x50, 0x50, 0xff, 0xff),
                                   Unk_Color32(0xa0, 0xa0, 0xff, 0xff)};
    const Unk_Color32 kMovable[3] = {Unk_Color32(0xff, 0x00, 0xff, 0xff), Unk_Color32(0xff, 0x50, 0xff, 0xff),
                                     Unk_Color32(0xff, 0xa0, 0xff, 0xff)};
    const Unk_Color32 kPinned[3] = {Unk_Color32(0xff, 0x00, 0x00, 0xff), Unk_Color32(0xff, 0x50, 0x50, 0xff),
                                    Unk_Color32(0xff, 0xa0, 0xa0, 0xff)};
    static const Unk_Color32 s_highlight(0xff, 0xff, 0x00, 0xf0);    // g_16e45b8
    static const Unk_Color32 s_background(0x00, 0x00, 0x00, 0xff);   // g_16e45c8

    uint8_t* viewStart = m_pHeapStart;
    int32_t numColumns;
    int32_t blocksPerColumn;
    if (field_ea) {
        if (field_e0 <= 0)
            field_e0 = 1;
        blocksPerColumn = field_e0;
        numColumns = pParams->field_14;
    } else {
        const int32_t heapBytes = (int32_t)(m_pHeapEnd - m_pHeapStart);
        const int32_t numBlocks = heapBytes / 128 + ((heapBytes & 0x7f) != 0);
        blocksPerColumn = numBlocks / pParams->field_14 + (numBlocks % pParams->field_14 != 0);
        numColumns = numBlocks / blocksPerColumn + (numBlocks % blocksPerColumn != 0);
    }
    const uint32_t maxScroll =
        (uint32_t)(int32_t)(m_pHeapEnd - m_pHeapStart) - (numColumns / 10) * blocksPerColumn * 0x500;

    if (field_ea) {
        const uint8_t* const pState = (const uint8_t*)g_1524a70.field_20;
        if (!pState[0x17]) {
            const uint32_t step = (numColumns / 10) * blocksPerColumn * 128;
            const uint8_t* const pPad = (const uint8_t*)g_1524a70.field_18;
            if ((*(const uint64_t*)(pPad + 0x910) & 0x8004) == 0x8004 && g_17699fc != 0)
                g_17699fc -= step;
            if ((*(const uint64_t*)(pPad + 0x910) & 0x8008) == 0x8008 && g_17699fc < maxScroll) {
                const uint32_t scroll = g_17699fc + step;
                g_17699fc = scroll >= maxScroll ? maxScroll : scroll;
            }
        }
        viewStart = m_pHeapStart + g_17699fc;
    }

    const int32_t left = pParams->field_00 + pParams->field_08;
    const int32_t top = pParams->field_04 + pParams->field_0c;
    const int32_t bottom = top + pParams->field_10;
    const int32_t right = left + numColumns;
    if (pCtx)
        sub_0ac50e0(pCtx, s_background, (float)(left - 1), (float)(top - 1), (float)(right + 1), (float)(bottom + 1));

    RelocatableHeapRecord* pSelected = NULL;
    int32_t selX0 = 0;
    int32_t selX1 = 0;
    uint32_t index = 0;
    for (RelocatableHeapRecord* p = m_head.m_pNext; p != &m_tail; p = p->m_pNext, ++index) {
        if (index == (uint32_t)field_e4)
            pSelected = p;
        const int32_t offset = (int32_t)(p->m_pMem - viewStart);
        const int32_t endOffset = offset + (int32_t)p->sub_0989c10();
        const int32_t col0 = (offset / 128) / blocksPerColumn;
        const int32_t endBlocks = endOffset / 128 + ((endOffset & 0x7f) != 0);
        int32_t x1 = endBlocks / blocksPerColumn + (endBlocks % blocksPerColumn != 0);
        int32_t x0 = col0 + left;
        if (x0 > right || x1 < 0)
            continue;
        x1 += left;
        if (col0 < 0)
            x0 = left;
        if (x1 > right)
            x1 = right;
        if (index == (uint32_t)field_e4) {
            selX1 = x1;
            selX0 = x0;
        }
        const Unk_Color32* pColor;
        if (p->field_24)
            pColor = &kPinned[index % 3];
        else if (p->m_pObject && p->m_pObject->vf_20())
            pColor = &kMovable[index % 3];
        else
            pColor = &kFixed[index % 3];
        if (pCtx)
            sub_0ac50e0(pCtx, *pColor, (float)x0, (float)top, (float)x1, (float)bottom);
    }

    if (pSelected && pCtx)
        sub_0ac50e0(pCtx, s_highlight, (float)selX0, (float)top, (float)selX1, (float)bottom);

    if (pCtx && field_ea) {
        const int32_t halfHeight = pParams->field_10 / 2;
        const int32_t midY = halfHeight + top;
        if (g_17699fc != 0) {
            const float x = (float)(left - 3);
            const float tipX = (float)(left - 3 - halfHeight);
            sub_0ac4e40(pCtx, s_highlight, x, (float)top, x, (float)bottom);
            sub_0ac4e40(pCtx, s_highlight, x, (float)bottom, tipX, (float)midY);
            sub_0ac4e40(pCtx, s_highlight, tipX, (float)midY, x, (float)top);
        }
        if (g_17699fc < maxScroll) {
            const float x = (float)(right + 3);
            const float tipX = (float)(halfHeight + right + 1);
            sub_0ac4e40(pCtx, s_highlight, x, (float)top, x, (float)bottom);
            sub_0ac4e40(pCtx, s_highlight, x, (float)bottom, tipX, (float)midY);
            sub_0ac4e40(pCtx, s_highlight, tipX, (float)midY, x, (float)top);
        }
    }
}

// @func 0x009899c0
// Empty in this build; no callers.
void RelocatableHeap::sub_09899c0()
{
}

// @func 0x009899d0
// Empty in this build (dump compiled out); called by script code (0xbc5cf0)
// with a message output and two zero arguments.
void RelocatableHeap::sub_09899d0(void* pMsgOutput, int a2, int a3)
{
    (void)pMsgOutput;
    (void)a2;
    (void)a3;
}
