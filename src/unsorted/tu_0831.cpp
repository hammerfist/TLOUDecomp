// Reconstruction of TU 831 (0x7fde00..0x7ff218, 15 functions).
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
    // Q14: enter the search at the first active link before testing for the list sentinel.
    Unk_RegionLink* pLink = p->m_list.m_active.m_pNext;
    Unk_RegionLink* pHead = &p->m_list.m_active;
    if (pLink == pHead)
        return NULL;
    do {
        if (NodeOf(pLink)->m_pRegion == pRegion)
            return NodeOf(pLink);
        pLink = pLink->m_pNext;
    } while (pLink != pHead);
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
    uint32_t id = *pId;   // Q14: the id is loaded before the region [V 0x7fe7fa]
    sub_07fed80(0x26919b57, pNode->m_pRegion, id);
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
    U32 senderPid = 0;   // Q14: declared before the record (order of the two zeroes, 0x7fedcb)
    Unk_ProcessHandleRec* pSenderRec = NULL;
    if (pContext)
    {
        pSenderRec = pContext->m_pHandle;
        senderPid = pContext->field_8c;
    }
    Unk_ProcessHandleRec* pTargetRec = pTarget->m_pHandle;
    const U32 targetPid = pTarget->field_8c;
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 3;
    p1.m_type = 0;
    p2.m_type = 0;
    p3.m_type = 0;
    *(U32*)&p0.m_value = id;   // 32-bit store [V 0x7fee16]
    p1.m_value = 0;
    p2.m_value = 0;
    p3.m_value = 0;
    sub_0a72150(pSenderRec, senderPid, &g_176fe00, msg, pTargetRec, targetPid,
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


#include "unk/msg.h"
inline void* operator new(size_t,void* p) noexcept { return p; }
extern uint8_t g_1647395;

// @func 0x007fde00
void sub_07fde00(Unk_07fde00* p,uint32_t id,bool notify) {
    new (p) Unk_07fde00;
    p->m_id=id;
    p->m_bNotify=notify;
    auto& list=p->m_list;
    list.m_active.m_pNext=list.m_active.m_pPrev=&list.m_active;
    list.m_free.m_pNext=list.m_free.m_pPrev=&list.m_free;
    list.m_numNodes=*(uint32_t*)((uint8_t*)g_1524a70.field_00+0x2fa4);
    list.m_pNodes=new Unk_RegionNode[list.m_numNodes];
    for (uint32_t i=0;i<list.m_numNodes;++i) {
        auto n=list.m_pNodes+i;
        n->m_level.m_pLevel=nullptr;
        n->m_level.m_id=0;
        n->m_pNext=&list.m_free;
        n->m_pPrev=list.m_free.m_pPrev;
        n->m_pPrev->m_pNext=n;
        list.m_free.m_pPrev=n;
    }
}
static void stay831(Unk_07fde00* p,Unk_Region* region,const uint32_t* id) {
    if (!p->m_bNotify || (g_1647395 && sub_0806ee0(region,0xd21293b8))) return;
    sub_0806f50(region,0xf131b5e1,*id,1);
    sub_07fed80(0xfd1c5374,region,*id);
}
static void overflow831(Unk_RegionNodeList& list,Unk_Region* region) {
    sub_0c85090(2,0xffff0000);
    sub_0c84610(2);
    sub_0c84640("REGION CONTROL OVERFLOW for '%s'\n","");
    sub_0c85090(2,~0u);
    sub_0c84610(6);
    sub_0c84a70("------------\nREGION CONTROL OVERFLOW for '%s':\n","");
    for (auto link=list.m_active.m_pNext;link!=&list.m_active;link=link->m_pNext) {
        auto r=NodeOf(link)->m_pRegion;
        sub_0c84610(6);
        sub_0c84a70("%s\n",r?(const char*)r->field_00:"<null>");
    }
    sub_0c84610(6);
    sub_0c84a70("%s\n",(const char*)region->field_00);
}
struct Candidates831 { Unk_Region** regions; int count; };
static const Candidates831* query831(Unk_07fde00* p,const Unk_Vec4* pos,uint32_t i) {
    auto levels=*(Level***)((uint8_t*)g_1524a70.field_48+0x70);
    return (const Candidates831*)sub_0799dd0(levels[i],pos,p->m_id);
}
static void update831(Unk_07fde00* p,const Unk_Vec4* previous,const Unk_Vec4* pos,
                      NdGameObject* owner,bool filter,float radius,float margin,bool moving) {
    auto& list=p->m_list;
    auto id=owner?&owner->field_a8:&p->m_id;
    for (auto link=list.m_active.m_pNext;link!=&list.m_active;) {
        auto n=NodeOf(link);
        link=link->m_pNext;
        if (sub_08082b0(&n->m_level)) {
            auto r=n->m_pRegion;
            if (filter && !(r->m_flags&4)) continue;
            if (sub_0807b90(r,pos,nullptr,false,false,nullptr,radius+margin)) {
                if (moving) stay831(p,r,id);
                continue;
            }
            ExitRegion(p,n,id);
        }
        FreeNode(&list,n);
    }
    uint32_t total=*(uint32_t*)((uint8_t*)g_1524a70.field_48+0x68);
    for (uint32_t i=0;i<total;++i) {
        auto candidates=query831(p,pos,i);
        for (int j=0;j<candidates->count;++j) {
            auto r=candidates->regions[j];
            if (filter && !(r->m_flags&4)) continue;
            if (!sub_0807b90(r,pos,nullptr,false,false,nullptr,radius)) continue;
            if (sub_07fe1c0(p,r)) {
                if (!moving) stay831(p,r,id);
                continue;
            }
            auto link=list.m_free.m_pNext;
            if (link==&list.m_free) {
                if (!moving) overflow831(list,r);
                continue;
            }
            link->m_pNext->m_pPrev=link->m_pPrev;
            link->m_pPrev->m_pNext=link->m_pNext;
            link->m_pNext=link->m_pPrev=nullptr;
            sub_07fe750(NodeOf(link),p,r,owner);
            link->m_pNext=list.m_active.m_pNext;
            link->m_pPrev=link->m_pNext->m_pPrev;
            link->m_pNext->m_pPrev=link;
            link->m_pPrev->m_pNext=link;
        }
    }
    if (!moving || !p->m_bNotify) return;
    for (uint32_t i=0;i<total;++i) {
        auto candidates=query831(p,pos,i);
        for (int j=0;j<candidates->count;++j) {
            auto r=candidates->regions[j];
            switch (sub_0807d70(r,previous,pos,radius)) {
            case 1:
                sub_07fed80(0xf17aea1,r,p->m_id);
                sub_0806f50(r,0x5b4bfb24,p->m_id,2);
                RegionExited(r);
                break;
            case 2:
                sub_0806f50(r,0x1157c38c,p->m_id,0);
                sub_07fed80(0x26919b57,r,p->m_id);
                RegionEntered(r);
                break;
            }
        }
    }
}

// @func 0x007fe1f0
void sub_07fe1f0(Unk_07fde00* p,const float* pos,void* owner,uint32_t filter,float radius) {
    update831(p,nullptr,(const Unk_Vec4*)pos,(NdGameObject*)owner,uint8_t(filter),radius,0,false);
}

// @func 0x007fe830
void sub_07fe830(void* p,const void* previous,const Unk_Vec4* pos,NdGameObject* owner,
                         uint32_t filter,float radius,float margin) {
    update831((Unk_07fde00*)p,(const Unk_Vec4*)previous,pos,owner,uint8_t(filter),radius,margin,true);
}
