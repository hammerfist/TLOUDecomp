// tu_1213.cpp
//
// TU 1213, 6 functions, 0x00a75800 .. 0x00a75c47.  No path string in the TU.
//
// What it is: helpers that turn a StringIdSelection (unk/text.h, TU 1383) of
// process user ids into processes / process handles, through the process manager
// lookup sub_0a7a3d0(&g_1769bb0, userId).  The "B" variants pass the result through
// sub_07dbfd0, a checked downcast (INFERRED; its owner class is UNRESOLVED, the
// results keep the Process offsets +0x78 / +0x8c).  Names are INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/msg.h"       // ScopedTempAllocator
#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/text.h"      // StringIdSelection, Unk_SpinLock helpers (unk/memory.h)

Process* sub_07dbfd0(Process* p);   // 0x7dbfd0 checked downcast, NULL when not of the class [I]
void* operator new[](size_t size);

// @func 0x00a75800 sym=_ZL11sub_0a75800PcmPKcz
// @func 0x00a758c0 sym=_ZL11sub_0a758c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a75800, sub_0a758c0)

// Handle written by the list functions (16 bytes per entry).
struct Unk_ProcessHandleOut
{
    Unk_ProcessHandleRec* m_pRec;   // +0x00 [V] Process+0x78
    U32                   m_id;     // +0x08 [V] Process+0x8c
    U32                   pad_0c;
};

// @func 0x00a759e0
// INFERRED: the process selected when exactly one id is in the selection, else NULL.
Process* sub_0a759e0(StringIdSelection* pSel)
{
    Unk_SpinLockAcquire(&pSel->m_lock.m_word);
    StringId32 id = 0;
    if (pSel->m_count == 1)
        id = *pSel->m_pIds;
    Unk_SpinLockRelease(&pSel->m_lock.m_word);
    return sub_0a7a3d0(&g_1769bb0, id);
}

// @func 0x00a75a60
// INFERRED: same as sub_0a759e0, downcast through sub_07dbfd0.
Process* sub_0a75a60(StringIdSelection* pSel)
{
    Unk_SpinLockAcquire(&pSel->m_lock.m_word);
    StringId32 id = 0;
    if (pSel->m_count == 1)
        id = *pSel->m_pIds;
    Unk_SpinLockRelease(&pSel->m_lock.m_word);
    return sub_07dbfd0(sub_0a7a3d0(&g_1769bb0, id));
}

// @func 0x00a75ae0
// INFERRED: handles of the selected processes that still exist; returns the count.
// The id copy lives in temp memory (ScopedTempAllocator, never freed explicitly).
U32 sub_0a75ae0(StringIdSelection* pSel, Unk_ProcessHandleOut* pOut, U32 maxCount)
{
    ScopedTempAllocator tmp("", 0, "");
    U32 n = 0;
    U32* pIds = new U32[maxCount];
    U32 count = pSel->sub_0beae30(pIds, maxCount);
    for (; count != 0; --count, ++pIds) {
        Process* p = sub_0a7a3d0(&g_1769bb0, *pIds);
        if (p) {
            // Q14: entry address taken before both reads and the count bumped after them,
            // the order the original's loads and stores keep.
            Unk_ProcessHandleOut* pEntry = &pOut[n];
            Unk_ProcessHandleRec* pRec = p->m_pHandle;
            U32 id = p->field_8c;
            n++;
            pEntry->m_pRec = pRec;
            pEntry->m_id = id;
        }
    }
    return n;
}

// @func 0x00a75b90
// INFERRED: same as sub_0a75ae0, only processes accepted by sub_07dbfd0.
U32 sub_0a75b90(StringIdSelection* pSel, Unk_ProcessHandleOut* pOut, U32 maxCount)
{
    ScopedTempAllocator tmp("", 0, "");
    U32 n = 0;
    U32* pIds = new U32[maxCount];
    U32 count = pSel->sub_0beae30(pIds, maxCount);
    for (; count != 0; --count, ++pIds) {
        Process* p = sub_07dbfd0(sub_0a7a3d0(&g_1769bb0, *pIds));
        if (p) {
            // Q14: entry address taken before both reads and the count bumped after them,
            // the order the original's loads and stores keep.
            Unk_ProcessHandleOut* pEntry = &pOut[n];
            Unk_ProcessHandleRec* pRec = p->m_pHandle;
            U32 id = p->field_8c;
            n++;
            pEntry->m_pRec = pRec;
            pEntry->m_id = id;
        }
    }
    return n;
}
