// shared/src/gamelib/ndphys/cloth.cpp (TU 960, 0x939190..0x93b903, 24 functions).
// Reconstruction by o55-gphys-5.  Path from the assert file string.
//
// Cloth bookkeeping: the cloth owners (g_clothOwners, 64 process handles under a spin lock),
// the list of their composite-body parts, and the deferred release of cloth GPU buffers (up to
// kMaxClothReleaseInfos records of 0x220 bytes, released frames later by ClothReleaseBuffers).
// Declarations in unk/ndphys.h.
//
// Names with image evidence (assert function strings): AddClothOwner, ClothRelease;
// g_clothOwners, kMaxClothOwners, g_clothReleaseInfoCount, kMaxClothReleaseInfos, m_bufferCount and
// m_frameNumber from the assert text.
//
// Left out (claims released), not reconstructed faithfully in this batch (render, debug-menu and
// joint-debug code whose callees are not declared yet): 0x939580 (88), 0x9395f0 (238),
// 0x9396e0 (1599), 0x939d20 (184, debug menu), 0x939de0 (427), 0x939f90 (134), 0x93a040 (600),
// 0x93a2c0 (284), 0x93a3e0 OutputClothJoints (1116), 0x93a880 (203), 0x93a950 ClothReleaseBuffers
// (466), 0x93ab30 (87), 0x93aca0 (566), 0x93aee0 (2596).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/memory.h"          // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/startup.h"         // Unk_AllocContext
#include "unk/corelib-memory.h"  // operator new[](size, context, align)
#include "unk/process.h"         // Process, Unk_ProcessFromHandle
#include "unk/ndlib-util.h"      // sub_09b1f00
#include "unk/game-object.h"     // NdGameObject (field_210)
#include "unk/ndphys.h"

#define CLOTH_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/cloth.cpp"

enum { kMaxClothOwners = 64 };         // [N assert text] [V 0x939300]
enum { kMaxClothReleaseInfos = 64 };   // [N assert text] [V 0x93abb0]

static I32 g_16e18e8;   // g_clothReleaseInfoCount [N assert text]; accessed rip-relative [V 0x93aba7]

// The handle still names a live process (no access bookkeeping).
static inline bool HandleIsValid(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return false;
    Process* p = h.m_pRec->m_pProcess;
    return p != NULL && p->field_8c == h.m_id;
}

static inline Process* HandleToProcess(const Unk_ProcessHandle& h)
{
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

static inline Unk_CompositeBody* CompositeBodyOf(Process* p)
{
    return (Unk_CompositeBody*)((NdGameObject*)p)->field_210;
}

// @func 0x00939190
void AddClothOwner(Process* pOwner)
{
    Unk_SpinLockAcquire(&g_16e1e90);
    bool found = false;
    for (U64 ii = 0; ii < kMaxClothOwners; ii++) {
        RECON_ASSERT(HandleToProcess(g_16e1a90[ii]) != pOwner, "g_clothOwners[ii].ToProcess() != pOwner", CLOTH_FILE,
                     "AddClothOwner", 0x57);
        if (!HandleIsValid(g_16e1a90[ii])) {
            g_16e1a90[ii].m_pRec = pOwner ? pOwner->m_pHandle : NULL;
            g_16e1a90[ii].m_id = pOwner ? pOwner->field_8c : 0;
            found = true;
            break;
        }
    }
    RECON_ASSERTF(found, "found", CLOTH_FILE, "AddClothOwner", 0x61,
                  "Out of cloth owner slots, please increase kMaxClothOwners in cloth.cpp");
    Unk_SpinLockRelease(&g_16e1e90);
}

// @func 0x009393a0
// Every body of every cloth owner's composite body, in a new array (allocation context 0xb,
// alignment 4) terminated by NULL.  The caller does not free it in this TU.
void** sub_09393a0()
{
    U32 count = 0;
    for (U64 ii = 0; ii < kMaxClothOwners; ii++) {
        Process* pOwner = HandleToProcess(g_16e1a90[ii]);
        if (pOwner && CompositeBodyOf(pOwner))
            count += CompositeBodyOf(pOwner)->field_38;
    }
    Unk_AllocContext context;
    context.field_00 = 0xb;
    void** pList = new (&context, 4) void*[count + 1];
    memset(pList, 0, (count + 1) * sizeof(void*));
    void** pOut = pList;
    for (U64 ii = 0; ii < kMaxClothOwners; ii++) {
        Process* pOwner = HandleToProcess(g_16e1a90[ii]);
        if (pOwner && CompositeBodyOf(pOwner)) {
            for (U32 i = 0; i < CompositeBodyOf(pOwner)->field_38; i++)
                *pOut++ = sub_091a360(CompositeBodyOf(pOwner), i);
        }
    }
    return pList;
}

// @func 0x009395e0
// Empty; one caller (0xa8ecb0).  Parameters UNRESOLVED.
void sub_09395e0()
{
}

// Unreferenced functions returning 3 (no callers, no table slots); parameters UNRESOLVED.
// @func 0x0093a020
U32 sub_093a020()
{
    return 3;
}

// @func 0x0093a030
U32 sub_093a030()
{
    return 3;
}

// Unreferenced empty functions; parameters UNRESOLVED.
// @func 0x0093a2a0
void sub_093a2a0()
{
}

// @func 0x0093a2b0
void sub_093a2b0()
{
}

// @func 0x0093a840
// Sets byte +0x4f3 of every body of the cloth owners (the list is not freed here).
void sub_093a840()
{
    void** pList = sub_09393a0();
    for (void** p = pList; *p; p++)
        ((U8*)*p)[0x4f3] = 1;
}

// @func 0x0093ab90
// Unreferenced empty function; parameters UNRESOLVED.
void sub_093ab90()
{
}

// @func 0x0093aba0
// Queues the cloth's buffers for release: the frame number, field_528, field_540 and the 25
// buffers at +0x560, plus field_4b0 when field_1d8 is set.  Overflow asserts and still writes.
void ClothRelease(const Unk_ClothBody* pCloth)
{
    RECON_ASSERT(g_16e18e8 < kMaxClothReleaseInfos, "g_clothReleaseInfoCount < kMaxClothReleaseInfos", CLOTH_FILE,
                 "ClothRelease", 0x4f2);
    Unk_ClothReleaseInfo* pInfo = &g_16d9040[g_16e18e8++];
    pInfo->m_frameNumber = *(const U64*)sub_09b1f00();
    pInfo->field_200 = pCloth->field_528;
    pInfo->m_bufferCount = 1;
    pInfo->m_buffers[0] = pCloth->field_540;
    for (U32 i = 0; i < 25; i++)
        pInfo->m_buffers[pInfo->m_bufferCount++] = pCloth->field_560[i].field_00;
    pInfo->field_218 = NULL;
    if (pCloth->field_1d8)
        pInfo->field_218 = pCloth->field_4b0;
}
