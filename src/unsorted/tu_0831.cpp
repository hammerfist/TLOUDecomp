// Reconstruction of TU 831 (0x7fde00..0x7ff218, 15 functions; partial, see "Not reconstructed").
// Reconstruction by o55-glp-1.
// No source-path string (no asserts).  The TU sits between gamelib/player/nd-player-collision.cpp
// (TU 830) and the gamelib/region TUs (region-shared.cpp TU 833, region.cpp TU 834) and only
// calls region.cpp; the file name is not evidenced.
//
// Contents: Unk_07fde00 (unk/region.h; vtable 0x14e3bd0, slot 0 relocate), an object that keeps
// track of the regions its owner is in.  It owns a pool of 0x28-byte nodes (Unk_RegionNode:
// link, region, level handle of the region's level) on two intrusive lists, the regions the owner
// is in and the free nodes.  Leaving a region (owner destroyed 0x7fe060 / 0x7fdf10, level gone
// 0x7fefa0) sends event 0xf17aea1 to the region's process, evaluates region script 0x5b4bfb24,
// calls RegionExited and kills the region process of a state-2 control; entering (0x7fe750)
// spawns the region process, evaluates script 0x1157c38c, sends 0x26919b57 and calls
// RegionEntered.  The notifications are sent only when m_bNotify is set.  Users: NdGameObject
// (+0x2c8), the Listener of tu_0733.cpp, Player, the camera manager.
//
// Not reconstructed (claims released; UNRESOLVED):
// * 0x7fde00, the constructor: unk/region.h declares it as a free function
//   sub_07fde00(Unk_07fde00*, uint32_t, bool) (tu_0733.cpp calls it that way), but the code stores
//   the vtable, i.e. it is a C++ constructor.  Proposal: declare Unk_07fde00(uint32_t id, bool b)
//   and write the Listener's allocation as a new-expression.
// * 0x7fe1f0 (1368 bytes, update with a position) and 0x7fe830 (1353 bytes): region queries and
//   enter / exit bookkeeping over the region tables; left for later.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // Process, GetContextProcess, sub_0a72150, g_176fe00, g_1769bb0, sub_0a780a0
#include "unk/startup.h"       // g_17152a0
#include "unk/level.h"         // Unk_LevelHandle
#include "unk/game-object.h"   // NdGameObject
#include "unk/ndlib-fx.h"      // RegionEntered, RegionExited
#include "unk/script.h"        // Unk_ScriptValue
#include "unk/region.h"        // Unk_07fde00, Unk_Region, Unk_RegionControl, region.cpp functions

// File-local: the node layout is touched only by this TU (other TUs see Unk_RegionNode*).
// Default construction (in the constructor's new[]) zeroes the link and the level handle. [V 0x7fde90]
struct Unk_RegionNode : public Unk_RegionLink
{
    Unk_Region*     m_pRegion;   // +0x10 [V 0x7fe771]
    Unk_LevelHandle m_level;     // +0x18 [V 0x7fe781] handle of m_pRegion->m_pLevel; a NULL level
                                 //       means the region's level is gone
};

static inline Unk_RegionNode* NodeOf(Unk_RegionLink* pLink)
{
    return static_cast<Unk_RegionNode*>(pLink);
}

// Unlinks a node from the list it is in and appends it to the free list.
static inline void FreeNode(Unk_RegionNodeList* pList, Unk_RegionNode* pNode)
{
    pNode->m_pNext->m_pPrev = pNode->m_pPrev;
    pNode->m_pPrev->m_pNext = pNode->m_pNext;
    pNode->m_pNext = NULL;
    pNode->m_pPrev = NULL;
    pNode->m_pPrev = pList->m_free.m_pPrev;
    pNode->m_pNext = &pList->m_free;
    pList->m_free.m_pPrev = pNode;
    pNode->m_pPrev->m_pNext = pNode;
}

// Exit notifications of a node whose region's level is still loaded.  While g_17152a0 is set the
// node is only cleared.  pId: the owner's +0xa8, or the object's own id.
static inline void ExitRegion(Unk_07fde00* p, Unk_RegionNode* pNode, const uint32_t* pId)
{
    if (g_17152a0)
    {
        pNode->m_pRegion = NULL;
        return;
    }
    if (p->m_bNotify)
    {
        sub_07fed80(0xf17aea1, pNode->m_pRegion, *pId);
        sub_0806f50(pNode->m_pRegion, 0x5b4bfb24, *pId, 2);
        RegionExited(pNode->m_pRegion);
        Unk_RegionControl* pControl = pNode->m_pRegion->m_pControl;
        if (pControl && (pControl->m_state & 2))
            sub_0805550(pControl, 7);
    }
    pNode->m_pRegion = NULL;
}

// @func 0x007fdf10
void sub_07fdf10(Unk_07fde00* p, Process* pOwner)
{
    Unk_RegionLink* pHead = &p->m_list.m_active;
    for (Unk_RegionLink* pLink = pHead->m_pNext; pLink != pHead;)
    {
        Unk_RegionNode* pNode = NodeOf(pLink);
        pLink = pLink->m_pNext;
        if (sub_08082b0(&pNode->m_level))
            ExitRegion(p, pNode, pOwner ? &pOwner->field_a8 : &p->m_id);
        FreeNode(&p->m_list, pNode);
    }
}

// @func 0x007fe060
// Leaves every region (owner destroyed).  Same code as sub_07fdf10.
void sub_07fe060(Unk_07fde00* p, NdGameObject* pOwner)
{
    Unk_RegionLink* pHead = &p->m_list.m_active;
    for (Unk_RegionLink* pLink = pHead->m_pNext; pLink != pHead;)
    {
        Unk_RegionNode* pNode = NodeOf(pLink);
        pLink = pLink->m_pNext;
        if (sub_08082b0(&pNode->m_level))
            ExitRegion(p, pNode, pOwner ? &pOwner->field_a8 : &p->m_id);
        FreeNode(&p->m_list, pNode);
    }
}

// @func 0x007fe1b0
void sub_07fe1b0(Unk_07fde00* p, uint32_t a, uint32_t b)
{
}

// @func 0x007fe1c0
Unk_RegionNode* sub_07fe1c0(Unk_07fde00* p, Unk_Region* pRegion)
{
    Unk_RegionLink* pHead = &p->m_list.m_active;
    for (Unk_RegionLink* pLink = pHead->m_pNext; pLink != pHead; pLink = pLink->m_pNext)
    {
        if (NodeOf(pLink)->m_pRegion == pRegion)
            return NodeOf(pLink);
    }
    return NULL;
}

// @func 0x007fe750
void sub_07fe750(Unk_RegionNode* pNode, Unk_07fde00* p, Unk_Region* pRegion, NdGameObject* pOwner)
{
    pNode->m_pRegion = pRegion;
    Unk_LevelHandle h;
    sub_0808290(&h, pRegion->m_pLevel);
    pNode->m_level.m_id = h.m_id;
    pNode->m_level.m_pLevel = h.m_pLevel;
    if (!p->m_bNotify)
        return;
    Unk_RegionControl* pControl = pRegion->m_pControl;
    if (pControl && pControl->m_state && sub_08052d0(pControl))
        sub_0805390(pControl, pNode->m_pRegion);
    const uint32_t* pId = pOwner ? &pOwner->field_a8 : &p->m_id;
    sub_0806f50(pNode->m_pRegion, 0x1157c38c, *pId, 0);
    sub_0a780a0(&g_1769bb0, true);
    sub_07fed80(0x26919b57, pNode->m_pRegion, *pId);
    sub_0a780a0(&g_1769bb0, false);
    RegionEntered(pRegion);
}

// @func 0x007fed80
// Not sent while the context process's type id (+0x30) is 0x263b65f2.  Sender: the context
// process (or none); parameter 0: id as a string id (boxed type 3).
void sub_07fed80(uint32_t msg, Unk_Region* pRegion, uint32_t id)
{
    if (GetContextProcess()->field_30 == 0x263b65f2)
        return;
    Unk_RegionControl* pControl = pRegion->m_pControl;
    if (!pControl)
        return;
    Process* pTarget = sub_0805250(pControl);
    if (!pTarget)
        return;
    Process* pContext = GetContextProcess();
    Unk_ProcessHandleRec* pSenderRec = NULL;
    U32 senderPid = 0;
    if (pContext)
    {
        pSenderRec = pContext->m_pHandle;
        senderPid = pContext->field_8c;
    }
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 3;
    p1.m_type = 0;
    p2.m_type = 0;
    p3.m_type = 0;
    *(U32*)&p0.m_value = id;   // 32-bit store [V 0x7fee16]
    p1.m_value = 0;
    p2.m_value = 0;
    p3.m_value = 0;
    sub_0a72150(pSenderRec, senderPid, &g_176fe00, msg, pTarget->m_pHandle, pTarget->field_8c,
                &p0, &p1, &p2, &p3);
}

// @func 0x007fee70
const Unk_ParamEntry* sub_07fee70(Unk_07fde00* p, uint32_t key)
{
    Unk_RegionLink* pHead = &p->m_list.m_active;
    for (Unk_RegionLink* pLink = pHead->m_pNext; pLink != pHead; pLink = pLink->m_pNext)
    {
        Unk_RegionNode* pNode = NodeOf(pLink);
        if (sub_08082b0(&pNode->m_level))
        {
            const Unk_ParamEntry* pEntry = sub_0806410(pNode->m_pRegion, key);
            if (pEntry)
                return pEntry;
        }
    }
    return NULL;
}

// @func 0x007feed0
bool sub_07feed0(Unk_07fde00* p, uint32_t nameId)
{
    Unk_RegionLink* pHead = &p->m_list.m_active;
    for (Unk_RegionLink* pLink = pHead->m_pNext; pLink != pHead; pLink = pLink->m_pNext)
    {
        Unk_RegionNode* pNode = NodeOf(pLink);
        if (sub_08082b0(&pNode->m_level) && pNode->m_pRegion->m_nameId == nameId)
            return true;
    }
    return false;
}

// @func 0x007fef30
void sub_07fef30(Unk_07fde00* p, Unk_RegionVisitFn fn, void* pUser)
{
    Unk_RegionLink* pHead = &p->m_list.m_active;
    for (Unk_RegionLink* pLink = pHead->m_pNext; pLink != pHead; pLink = pLink->m_pNext)
    {
        Unk_RegionNode* pNode = NodeOf(pLink);
        if (sub_08082b0(&pNode->m_level) && !fn(pNode->m_pRegion, p, pUser))
            return;
    }
}

// @func 0x007fefa0
// Leaves the regions of level pLevel (the level is going away).
void sub_07fefa0(Unk_07fde00* p, void* pLevel, NdGameObject* pObj)
{
    Unk_RegionLink* pHead = &p->m_list.m_active;
    for (Unk_RegionLink* pLink = pHead->m_pNext; pLink != pHead;)
    {
        Unk_RegionNode* pNode = NodeOf(pLink);
        pLink = pLink->m_pNext;
        if (sub_08082b0(&pNode->m_level) == pLevel)
        {
            ExitRegion(p, pNode, pObj ? &pObj->field_a8 : &p->m_id);
            FreeNode(&p->m_list, pNode);
        }
    }
}

// @func 0x007ff0f0
void Unk_07fde00::vf_00(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    m_list.sub_07ff100(delta, lo, hi);
}

static inline void RelocLink(Unk_RegionLink*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (Unk_RegionLink*)(q + delta);
}

// Relocates the links of every node of a list, then the head (skipped for a list never linked).
static inline void RelocList(Unk_RegionLink* pHead, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    if (!pHead->m_pNext)
        return;
    for (Unk_RegionLink* pLink = pHead->m_pNext; pLink != pHead;)
    {
        Unk_RegionLink* pNext = pLink->m_pNext;
        RelocLink(pLink->m_pNext, delta, lo, hi);
        RelocLink(pLink->m_pPrev, delta, lo, hi);
        pLink = pNext;
    }
    RelocLink(pHead->m_pNext, delta, lo, hi);
    RelocLink(pHead->m_pPrev, delta, lo, hi);
}

// @func 0x007ff100
void Unk_RegionNodeList::sub_07ff100(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    RelocList(&m_active, delta, lo, hi);
    RelocList(&m_free, delta, lo, hi);
    char* q = (char*)m_pNodes;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pNodes = (Unk_RegionNode*)(q + delta);
}
