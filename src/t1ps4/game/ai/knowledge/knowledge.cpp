// t1ps4/src/game/ai/knowledge/knowledge.cpp (TU 252, 0x219e20..0x21eff1, 63 functions; 62 here).
// Reconstruction by o55-gai-8.  Path from the asserts, e.g. GetEntityByGuid's
// 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/knowledge.cpp'.
//
// An NPC's knowledge (Npc +0xf40, 0x180 bytes; layout Unk_AiKnowledge in unk/game-ai.h): the list of
// entities it knows (intrusive, +0xb0), three fixed pools of influences (vision, inferred, noise;
// unk/game-ai.h, influence.cpp) linked into one list (sentinel +0xb8), the current target guid
// (+0xd4), a timed request flag (+0xd8 / +0xdc), the search knowledge and planner (+0x118 / +0x120)
// and a threat group (+0x130).  Two locks: a spin lock at +0x00 around the pools and the
// planner, and a recursive job lock at +0x10 around the entity walks.  The class name is
// UNRESOLVED (the assert texts give only method names); the declarations keep `void* pKnowledge`.
//
// Names with image evidence: the function-name strings of the asserts (GetEntityByGuid,
// HasExplosionEntity, HasDefendPoint, ClearDefendPoints, GetCurrentEntityGroup).
//
// UNRESOLVED: the meaning of the entity kinds (+0x48: 2 explosion and 7 defend point from the
// function names), of the request flag +0xd8 and of the pool-size words of Unk_AiKnowledgeParams.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"     // BoundFrame, Locator
#include "unk/process.h"         // Process, Unk_ProcessFromHandle, Clock
#include "unk/game-object.h"     // NdGameObject, SmokeBombList, sub_07c4000
#include "unk/ndlib-util.h"      // sub_0be8750
#include "unk/ai-coordinator.h"  // AiThreatGroup, Unk_ProcessFromHandleNoCheck
#include "unk/game-ai.h"         // Unk_AiKnowledge, influences, Unk_AiEntity

static_assert(offsetof(Unk_AiKnowledge, m_jobLock.m_count) == 0x20, "layout");
static_assert(offsetof(Unk_AiKnowledge, m_hOwner) == 0x40, "layout");
static_assert(offsetof(Unk_AiKnowledge, m_visionPool) == 0x68, "layout");
static_assert(offsetof(Unk_AiKnowledge, m_noisePool) == 0x98, "layout");
static_assert(offsetof(Unk_AiKnowledge, m_influences) == 0xc0, "layout");
static_assert(offsetof(Unk_AiKnowledge, field_0dc) == 0xdc, "layout");
static_assert(offsetof(Unk_AiKnowledge, field_100) == 0x100, "layout");
static_assert(offsetof(Unk_AiKnowledge, field_120) == 0x120, "layout");
static_assert(offsetof(Unk_AiKnowledge, field_178) == 0x178, "layout");
static_assert(sizeof(Unk_AiKnowledge) == 0x180, "layout");

#define KNOWLEDGE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/knowledge.cpp"

static inline Unk_AiKnowledge* Unk_Knowledge(void* p)
{
    return (Unk_AiKnowledge*)p;
}

// Entity list: next entity at +0x00, guid at +0x20, kind at +0x48. [V 0x21cef0, 0x21cf42]
static inline Unk_AiEntity* Unk_EntityNext(const Unk_AiEntity* p)
{
    return *(Unk_AiEntity* const*)p;
}
static inline U32 Unk_EntityGuid(const Unk_AiEntity* p)
{
    return *(const U32*)((const U8*)p + 0x20);
}
static inline Unk_AiEntity* Unk_EntityEnd(Unk_AiKnowledge* k)
{
    return (Unk_AiEntity*)&k->m_pEntityFirst;
}

// Spin lock +0x00. [V 0x21a4c9, 0x21a503]
static inline void Unk_KnowledgeLock(Unk_AiKnowledge* k)
{
    while (!__sync_bool_compare_and_swap(&k->m_lock, (I64)0, (I64)0x8000000000000000ULL))
        ;
    __builtin_ia32_lfence();
}
static inline void Unk_KnowledgeUnlock(Unk_AiKnowledge* k)
{
    __builtin_ia32_sfence();
    __sync_lock_test_and_set(&k->m_lock, (I64)0);
}

// Recursive job lock +0x10 (same scheme as the NPC manager lock). [V 0x21ce77..0x21cf93]
static inline void Unk_KnowledgeJobLock(Unk_NpcMgrLock* pLock)
{
    I64 id = Unk_NpcMgrLockOwnerId();
    while (pLock->m_owner != id && !__sync_bool_compare_and_swap(&pLock->m_owner, (I64)0, id))
        ;
    ++pLock->m_count;
    __builtin_ia32_lfence();
}
static inline void Unk_KnowledgeJobUnlock(Unk_NpcMgrLock* pLock)
{
    __builtin_ia32_sfence();
    I64 id = Unk_NpcMgrLockOwnerId();
    if (pLock->m_owner == id && --pLock->m_count == 0)
        __sync_lock_test_and_set(&pLock->m_owner, (I64)0);
}

// Lowest clear bit of a one-word bit array, -1 when full. [V 0x21d6a0..0x21d6c3]
static inline I64 Unk_FirstClearBit(const U64* pWords)
{
    for (U32 i = 0; i < 1; ++i) {
        U64 bit = ~pWords[i] & (pWords[i] + 1);
        if (bit != 0)
            return (I64)i * 64 + 63 - (I64)_lzcnt_u64(bit);
    }
    return -1;
}

// Take a free influence from a pool, reset it (slot +0x00) and link it before the sentinel's m_10.
template <class T>
static inline T* Unk_AllocInfluence(Unk_AiKnowledge* k, Unk_AiInfluencePool<T>* pPool)
{
    Unk_KnowledgeLock(k);
    T* p = NULL;
    I64 i = Unk_FirstClearBit(pPool->m_bits);
    if (i != -1 && (U64)i < pPool->m_count) {
        pPool->m_bits[(U64)i >> 6] |= 1ULL << (i & 63);
        T* q = pPool->m_pBase + i;
        if (q) {
            q->vf_00();
            Unk_AiInfluence* pNext = k->m_influences.m_10;
            Unk_AiInfluence* pPrev = Unk_InfluenceLinks(pNext)->m_08;
            Unk_InfluenceLinks(q)->m_08 = pPrev;
            Unk_InfluenceLinks(q)->m_10 = pNext;
            Unk_InfluenceLinks(pPrev)->m_10 = q;
            Unk_InfluenceLinks(Unk_InfluenceLinks(q)->m_10)->m_08 = q;
            p = q;
        }
    }
    Unk_KnowledgeUnlock(k);
    return p;
}

// Unlink an influence, call its slot +0x08 and free its pool bit.
template <class T>
static inline void Unk_FreeInfluence(Unk_AiKnowledge* k, Unk_AiInfluencePool<T>* pPool, T* p)
{
    Unk_AiInfluence* pPrev = Unk_InfluenceLinks(p)->m_08;
    Unk_InfluenceLinks(pPrev)->m_10 = Unk_InfluenceLinks(p)->m_10;
    Unk_InfluenceLinks(Unk_InfluenceLinks(p)->m_10)->m_08 = pPrev;
    Unk_InfluenceLinks(p)->m_08 = NULL;
    Unk_InfluenceLinks(p)->m_10 = NULL;
    p->vf_08();
    Unk_KnowledgeLock(k);
    I32 i = (I32)(p - pPool->m_pBase);
    if (i >= 0 && (U32)i < pPool->m_count)
        pPool->m_bits[(U64)i >> 6] &= ~(1ULL << (i & 63));
    Unk_KnowledgeUnlock(k);
}

// @func 0x00219e20
Unk_AiKnowledgeParams::Unk_AiKnowledgeParams()
{
    m_counts[0] = 0x10;
    m_counts[1] = 0x10;
    m_counts[2] = 0x10;
    m_counts[3] = 0x10;
}

// @func 0x00219e30
Unk_AiKnowledge::Unk_AiKnowledge()
{
    __sync_lock_test_and_set(&m_lock, (I64)0);
    __sync_lock_test_and_set(&m_jobLock.m_owner, (I64)0);
    m_jobLock.m_count = 0;
    __sync_lock_test_and_set(&field_030, (I64)0);
    m_hOwner.m_pRec = NULL;
    m_hOwner.m_id = 0;
    field_060 = 0;
    m_visionPool.m_bits[0] = 0;
    m_inferredPool.m_bits[0] = 0;
    m_noisePool.m_bits[0] = 0;
    m_pEntityFirst = (Unk_AiEntity*)&m_pEntityFirst;
    m_pEntityLast = (Unk_AiEntity*)&m_pEntityFirst;
    m_influences.m_08 = (Unk_AiInfluence*)&m_pEntityLast;
    m_influences.m_10 = (Unk_AiInfluence*)&m_pEntityLast;
    field_0dc = 0;
    field_0e0 = 0xff;
    field_0e4 = 0;
    field_0e8 = 0;
    field_0ec = 0;
    field_100.m_pRec = NULL;
    field_100.m_id = 0;
    field_110 = 0;
    ((AiThreatGroup*)m_threatGroup)->sub_01ffa00();
    field_178 = 0;
    field_179 = 0;
}

// @func 0x0021a4c0
// Called from OnKillProcess: releases the search path planner.
void sub_021a4c0(void* pKnowledge)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Unk_KnowledgeLock(k);
    sub_02209e0(k->field_120);
    k->field_120 = NULL;
    Unk_KnowledgeUnlock(k);
}

// @func 0x0021a990
// Same body as 0x21ac60.
Unk_AiEntity* sub_021a990(void* pKnowledge)
{
    return Unk_Knowledge(pKnowledge)->m_pEntityFirst;
}

// @func 0x0021a9a0
// Same body as 0x21ac70.
Unk_AiEntity* sub_021a9a0(void* pKnowledge)
{
    return Unk_EntityEnd(Unk_Knowledge(pKnowledge));
}

// @func 0x0021ac60
Unk_AiEntity* sub_021ac60(void* pKnowledge)
{
    return Unk_Knowledge(pKnowledge)->m_pEntityFirst;
}

// @func 0x0021ac70
Unk_AiEntity* sub_021ac70(void* pKnowledge)
{
    return Unk_EntityEnd(Unk_Knowledge(pKnowledge));
}

// @func 0x0021ac80
// An inferred stimulus about pProcess, filled from the entity (sub_020b400 writes from +0x10),
// with byte +0x82 set, handed to 0x21aeb0.  No caller in the image.
void sub_021ac80(void* pKnowledge, const Unk_AiEntity* pEntity, Process* pProcess)
{
    Unk_AiInferredStimulus stim;
    stim.field_70 = Unk_ProcessHandle{pProcess->m_pHandle, pProcess->field_8c};
    ((U8*)&stim.field_80)[2] = 1;
    sub_020b400(pEntity, &stim.field_10);
    sub_021aeb0(pKnowledge, &stim);
}

// @func 0x0021b810
Unk_AiEntityNode* sub_021b810(void* pKnowledge)
{
    return (Unk_AiEntityNode*)Unk_Knowledge(pKnowledge)->m_influences.m_08;
}

// @func 0x0021b820
Unk_AiEntityNode* sub_021b820(void* pKnowledge)
{
    return (Unk_AiEntityNode*)&Unk_Knowledge(pKnowledge)->m_pEntityLast;
}

// @func 0x0021c1d0
// Clears the request flag once g_15761d0 +0x15c seconds (at 300 frames per second [I]) have passed
// on the owner's clock since 0x21ef50 set it.
void sub_021c1d0(void* pKnowledge)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Process* pOwner = Unk_ProcessFromHandleNoCheck(k->m_hOwner.m_pRec);
    I32 frames = (I32)(*(const float*)(g_15761d0 + 0x15c) * 300.0f);
    if (pOwner->field_b0->m_frame - k->field_0dc >= frames)
        k->field_0d8 = false;
}

// World position of a game object.  The Locator temporary sits above the caller's locals in
// 0x21c6b0 (an inlined helper's slot) [V rbp-0x30].
static inline Unk_Vec4 Unk_ObjectPosWs(NdGameObject* pObj)
{
    return pObj->m_boundFrame.GetLocatorWs().m_pos;
}

// @func 0x0021c6b0
// A smoke cloud touches the segment from pPos to the owner's position.
bool sub_021c6b0(void* pKnowledge, const Unk_Vec4* pPos)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Process* pOwner = Unk_ProcessFromHandle(k->m_hOwner);
    Unk_Vec4 from = *pPos;
    Unk_Vec4 to = Unk_ObjectPosWs(static_cast<NdGameObject*>(pOwner));
    return sub_07c4000()->sub_07c4330(from, to);
}

// @func 0x0021ce40
// The current target entity (guid +0xd4), NULL when none.
Unk_AiEntity* sub_021ce40(void* pKnowledge)
{
    U32 guid = Unk_Knowledge(pKnowledge)->field_0d4;
    if (guid == 0)
        return NULL;
    return GetEntityByGuid(pKnowledge, guid);
}

// @func 0x0021ce60
Unk_AiEntity* GetEntityByGuid(void* pKnowledge, U32 guid)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Unk_KnowledgeJobLock(&k->m_jobLock);
    Unk_AiEntity* pFound = NULL;
    for (Unk_AiEntity* pEntity = k->m_pEntityFirst; pEntity != Unk_EntityEnd(k);
         pEntity = Unk_EntityNext(pEntity)) {
        RECON_ASSERT(pEntity, "pEntity", KNOWLEDGE_FILE, "GetEntityByGuid", 0x2a6);
        if (sub_020aed0(pEntity) && Unk_EntityGuid(pEntity) == guid) {
            pFound = pEntity;
            break;
        }
    }
    Unk_KnowledgeJobUnlock(&k->m_jobLock);
    return pFound;
}

// @func 0x0021d1f0
// Called by entity.cpp 0x20df61 with an entity (result unused).
bool sub_021d1f0(void* pKnowledge, Unk_AiEntity* pEntity)
{
    return false;
}

// @func 0x0021d200
// An id for the process: its user id when no entity has that guid, else (and for NULL, with
// 0x5cc185fe) sub_0be8750 of it with the next value of the counter +0xd0.  No caller in the image.
U32 sub_021d200(void* pKnowledge, const Process* pProcess)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    if (pProcess) {
        U32 id = pProcess->field_a8;
        if (!GetEntityByGuid(pKnowledge, id))
            return id;
        return sub_0be8750(id, ++k->field_0d0, false);
    }
    return sub_0be8750(0x5cc185fe, ++k->field_0d0, false);
}

// @func 0x0021d450
// Called by $script::npc-forget-target: removes the entity with the guid.
bool sub_021d450(void* pKnowledge, U32 guid)
{
    Unk_AiEntity* pEntity = GetEntityByGuid(pKnowledge, guid);
    if (pEntity) {
        sub_021b5b0(pKnowledge, pEntity);
        return true;
    }
    return false;
}

// @func 0x0021d670
AiInfluenceVision* sub_021d670(void* pKnowledge)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    return Unk_AllocInfluence(k, &k->m_visionPool);
}

// @func 0x0021d740
Unk_AiInfluenceInferred* sub_021d740(void* pKnowledge)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    return Unk_AllocInfluence(k, &k->m_inferredPool);
}

// @func 0x0021da80
Unk_AiInfluenceNoise* sub_021da80(void* pKnowledge)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    return Unk_AllocInfluence(k, &k->m_noisePool);
}

// @func 0x0021db50
Unk_AiEntityNode* sub_021db50(void* pKnowledge)
{
    return (Unk_AiEntityNode*)Unk_Knowledge(pKnowledge)->m_influences.m_08;
}

// @func 0x0021db60
Unk_AiEntityNode* sub_021db60(void* pKnowledge)
{
    return (Unk_AiEntityNode*)&Unk_Knowledge(pKnowledge)->m_pEntityLast;
}

// @func 0x0021db70
void sub_021db70(void* pKnowledge, AiInfluenceVision* pInfluence)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Unk_FreeInfluence(k, &k->m_visionPool, pInfluence);
}

// @func 0x0021dc00
void sub_021dc00(void* pKnowledge, Unk_AiInfluenceNoise* pInfluence)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Unk_FreeInfluence(k, &k->m_noisePool, pInfluence);
}

// @func 0x0021dca0
void sub_021dca0(void* pKnowledge, Unk_AiInfluenceInferred* pInfluence)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Unk_FreeInfluence(k, &k->m_inferredPool, pInfluence);
}

// @func 0x0021de90
AiThreatGroup* sub_021de90(void* pKnowledge)
{
    return (AiThreatGroup*)Unk_Knowledge(pKnowledge)->m_threatGroup;
}

// @func 0x0021dea0
// An entity of kind 2.
bool HasExplosionEntity(void* pKnowledge)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Unk_KnowledgeJobLock(&k->m_jobLock);
    bool found = false;
    for (Unk_AiEntity* pEntity = k->m_pEntityFirst; pEntity != Unk_EntityEnd(k);
         pEntity = Unk_EntityNext(pEntity)) {
        RECON_ASSERT(pEntity, "pEntity", KNOWLEDGE_FILE, "HasExplosionEntity", 0x46a);
        if (pEntity->field_48 == 2) {
            found = true;
            break;
        }
    }
    Unk_KnowledgeJobUnlock(&k->m_jobLock);
    return found;
}

// @func 0x0021dfd0
// An entity of kind 7.
bool HasDefendPoint(void* pKnowledge)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Unk_KnowledgeJobLock(&k->m_jobLock);
    bool found = false;
    for (Unk_AiEntity* pEntity = k->m_pEntityFirst; pEntity != Unk_EntityEnd(k);
         pEntity = Unk_EntityNext(pEntity)) {
        RECON_ASSERT(pEntity, "pEntity", KNOWLEDGE_FILE, "HasDefendPoint", 0x47c);
        if (pEntity->field_48 == 7) {
            found = true;
            break;
        }
    }
    Unk_KnowledgeJobUnlock(&k->m_jobLock);
    return found;
}

// @func 0x0021e100
// Removes the first entity of kind 7 (only one, despite the name).
void ClearDefendPoints(void* pKnowledge)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Unk_KnowledgeJobLock(&k->m_jobLock);
    for (Unk_AiEntity* pEntity = k->m_pEntityFirst; pEntity != Unk_EntityEnd(k);
         pEntity = Unk_EntityNext(pEntity)) {
        RECON_ASSERT(pEntity, "pEntity", KNOWLEDGE_FILE, "ClearDefendPoints", 0x48e);
        if (pEntity->field_48 == 7) {
            sub_021b5b0(pKnowledge, pEntity);
            break;
        }
    }
    Unk_KnowledgeJobUnlock(&k->m_jobLock);
}

// @func 0x0021e370
// Adds the entities of the kind to the group until it holds more than 7.
void GetCurrentEntityGroup(void* pKnowledge, AiThreatGroup* pGroup, I32 kind)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Unk_KnowledgeJobLock(&k->m_jobLock);
    for (Unk_AiEntity* pEntity = k->m_pEntityFirst; pEntity != Unk_EntityEnd(k);
         pEntity = Unk_EntityNext(pEntity)) {
        RECON_ASSERT(pEntity, "pEntity", KNOWLEDGE_FILE, "GetCurrentEntityGroup", 0x4ac);
        if (pEntity->field_48 == kind) {
            if (pGroup->sub_01ffbd0() > 7)
                break;
            pGroup->AddThreat(pEntity);
        }
    }
    Unk_KnowledgeJobUnlock(&k->m_jobLock);
}

// @func 0x0021e600
void sub_021e600(void* pKnowledge, AiThreatGroup* pGroup)
{
    GetCurrentEntityGroup(pKnowledge, pGroup, 1);
}

// @func 0x0021eed0
void sub_021eed0(void* pKnowledge, AiThreatGroup* pGroup)
{
    GetCurrentEntityGroup(pKnowledge, pGroup, 5);
}

// @func 0x0021eee0
void sub_021eee0(void* pKnowledge, AiThreatGroup* pGroup)
{
    GetCurrentEntityGroup(pKnowledge, pGroup, 6);
}

// @func 0x0021eef0
void sub_021eef0(void* pKnowledge, AiThreatGroup* pGroup)
{
    GetCurrentEntityGroup(pKnowledge, pGroup, 2);
}

// @func 0x0021ef00
// The entity of the object has sub_020c870 == 1 and passes sub_020d0c0(2, limit).
bool sub_021ef00(void* pKnowledge, Unk_ProcessHandle hObject, Unk_AiFrame limit)
{
    Unk_AiEntity* pEntity = GetEntityAssociatedWithGameObject(pKnowledge, hObject);
    if (!pEntity)
        return false;
    if (sub_020c870(pEntity) != 1)
        return false;
    return sub_020d0c0(pEntity, 2, limit);
}

// @func 0x0021ef50
// Sets the request flag and stamps it with the owner's clock frame.
void sub_021ef50(void* pKnowledge)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Process* pOwner = Unk_ProcessFromHandleNoCheck(k->m_hOwner.m_pRec);
    k->field_0dc = pOwner->field_b0->m_frame;
    k->field_0d8 = true;
}

// @func 0x0021efd0
bool sub_021efd0(void* pKnowledge)
{
    return Unk_Knowledge(pKnowledge)->field_0d8;
}

// @func 0x0021efe0
void sub_021efe0(void* pKnowledge)
{
    Unk_Knowledge(pKnowledge)->field_0d8 = false;
}

// @func 0x0021eff0
void sub_021eff0(void* pKnowledge)
{
}

#include "unk/ai-knowledge-252.h"

// @func 0x0021a810
void sub_021a810(void* p,Process* oldProcess,Process* newProcess)
{
    auto k=Unk_Knowledge(p);
    JobGuard guard(k);
    for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);e=Unk_EntityNext(e)) {
        RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"InformOfProcessChange",0x9c);
        RECON_ASSERT(sub_020aed0(e),"pEntity->IsValid()",KNOWLEDGE_FILE,"InformOfProcessChange",0x9d);
        sub_0211760(e,oldProcess,newProcess);
    }
}

// @func 0x0021b5b0
void sub_021b5b0(void* p,E* e)
{
    if(!e) return;
    auto k=Unk_Knowledge(p);
    PoolGuard pool(k);
    JobGuard guard(k);
    notify252(handle252(resolve252(k->m_hOwner)),0x6870df47,{Unk_EntityGuid(e),0,3});
    unlink252(k,e);
    I32 index=((U8*)e-at252<U8*>(k,0x58))/0x230;
    if(index>=0 && U32(index)<at252<U32>(k,0x50))
        (&k->field_060)[index>>6]&=~(1ULL<<(index&63));
}

// @func 0x0021c270
void UpdateCurrentThreatGroup(void* p)
{
    auto k=Unk_Knowledge(p);
    PoolGuard pool(k);
    JobGuard guard(k);
    auto threats=(AiThreatGroup*)k->m_threatGroup;
    threats->sub_01ffa10();
    for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);e=Unk_EntityNext(e)) {
        RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"UpdateCurrentThreatGroup",0x43e);
        if((at252<U8>(e,0x1fe)&8) || e->field_48==7 || sub_020c870(e)!=3 || U32(e->field_48)-3>1) continue;
        auto obj=resolve252(e->field_38);
        if(!obj || !Unk_TypeRecordIsA(obj->field_38,&g_1645530)) continue;
        if(slot252<bool>(obj,0x6c0)||slot252<bool>(obj,0x6c8)) continue;
        if(threats->sub_01ffbd0()>8) break;
        threats->AddThreat(e);
    }
}

// @func 0x0021c500
I32 GetEntityCount(void* p,I32 type)
{
    auto k=Unk_Knowledge(p);
    JobGuard guard(k);
    I32 count=0;
    for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);e=Unk_EntityNext(e)) {
        RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"GetEntityCount",0x1be);
        if(sub_020aed0(e) && (type<=0 || sub_020c870(e)==type)) ++count;
    }
    return count;
}

// @func 0x0021c780
E* CreateEntity(void* p,U32 guid)
{
    auto k=Unk_Knowledge(p);
    PoolGuard pool(k);
    JobGuard guard(k);
    E* entity=nullptr;
    auto bit=Unk_FirstClearBit(&k->field_060);
    if(bit!=-1 && bit<at252<U32>(k,0x50)) {
        k->field_060|=1ULL<<bit;
        entity=(E*)(at252<U8*>(k,0x58)+bit*0x230);
    }
    if(!entity) {
        for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);e=Unk_EntityNext(e)) {
            RECON_ASSERT(e,"pPotentialEntity",KNOWLEDGE_FILE,"CreateEntity",0x1fc);
            RECON_ASSERT(sub_020aed0(e),"pPotentialEntity->IsValid()",KNOWLEDGE_FILE,"CreateEntity",0x1fd);
            if((U32(e->field_48)<2 || sub_020af80(e)) &&
               (!entity || at252<I32>(e,0x28)<at252<I32>(entity,0x28))) entity=e;
        }
        if(!entity) return nullptr;
        unlink252(k,entity);
    }
    sub_020abb0(entity,(Character*)resolve252(k->m_hOwner),guid);
    sub_020dbc0(entity);
    auto tail=k->m_pEntityLast;
    auto next=Unk_EntityNext(tail);
    at252<E*>(entity,0)=next;
    at252<E*>(entity,8)=tail;
    at252<E*>(next,8)=entity;
    at252<E*>(tail,0)=entity;
    return entity;
}

// @func 0x0021cab0
E* sub_021cab0(void* p,Unk_ProcessHandle h)
{
    auto k=Unk_Knowledge(p);
    JobGuard guard(k);
    for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);e=Unk_EntityNext(e)) {
        RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"GetEntityAssociatedWithGameObject",0x242);
        RECON_ASSERT(sub_020aed0(e),"pEntity->IsValid()",KNOWLEDGE_FILE,"GetEntityAssociatedWithGameObject",0x243);
        if(e->field_48!=5 && e->field_38.m_pRec==h.m_pRec && e->field_38.m_id==h.m_id) return e;
    }
    return nullptr;
}

// @func 0x0021cc50
E* sub_021cc50(void* p,U32 id)
{
    auto k=Unk_Knowledge(p);
    JobGuard guard(k);
    for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);e=Unk_EntityNext(e)) {
        RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"GetEntityAssociatedWithGameObject",0x254);
        RECON_ASSERT(sub_020aed0(e),"pEntity->IsValid()",KNOWLEDGE_FILE,"GetEntityAssociatedWithGameObject",0x255);
        auto actor=resolve252(e->field_38);
        if(actor && at252<U32>(actor,0xa8)==id) return e;
    }
    return nullptr;
}

// @func 0x0021cfb0
void sub_021cfb0(void* p,E* target)
{
    auto k=Unk_Knowledge(p);
    PoolGuard pool(k);
    U32 id=target?Unk_EntityGuid(target):0,oldId=k->field_0d4;
    if(id==oldId) return;
    k->field_0d4=id;
    if(target) sub_020f270(target);
    auto old=GetEntityByGuid(k,oldId);
    Process* prev=nullptr;
    if(old) {
        sub_020f280(old);
        prev=resolve252(old->field_38);
    }
    auto owner=handle252(resolve252(k->m_hOwner));
    Unk_BoxedValue arg;
    sub_0becb20((BoxedValue*)&arg,handle252(prev));
    notify252(owner,0xb369089b,arg);
}

// @func 0x0021c150
void sub_021c150(void* p)
{
    auto owner=Unk_ProcessFromHandleNoCheck(Unk_Knowledge(p)->m_hOwner.m_pRec);
    auto appraiser=at252<void*>(owner,0xf48);
    if(appraiser) sub_021cfb0(p,Unk_AppraisedTarget(appraiser));
}

// @func 0x0021d270
bool HasEntityForGameObject(void* p,Process* obj)
{
    auto k=Unk_Knowledge(p);
    JobGuard guard(k);
    for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);e=Unk_EntityNext(e)) {
        RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"HasEntityForGameObject",0x2d2);
        if(sub_020aed0(e) && resolve252(e->field_38)==obj && (e->field_48|4)!=5) return true;
    }
    return false;
}

// @func 0x0021dd40
E* AttributeStimulusToEntityExact(void* p,void* stimulus)
{
    auto k=Unk_Knowledge(p);
    JobGuard guard(k);
    for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);e=Unk_EntityNext(e)) {
        RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"AttributeStimulusToEntityExact",0x3c7);
        if(sub_020aed0(e) && slot252<bool>(stimulus,0x20,e)) return e;
    }
    return nullptr;
}

// @func 0x0021e240
void sub_021e240(void* p)
{
    auto k=Unk_Knowledge(p);
    JobGuard guard(k);
    for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);e=Unk_EntityNext(e)) {
        RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"ClearRequestMakeMeTarget",0x49f);
        at252<U8>(e,0x1ff)&=~8;
    }
}

// @func 0x0021e4c0
void RemoveBodyEntities(void* p)
{
    auto k=Unk_Knowledge(p);
    JobGuard guard(k);
    for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);) {
        auto next=Unk_EntityNext(e);
        RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"RemoveBodyEntities",0x4c3);
        if(e->field_48==9) sub_021b5b0(k,e);
        e=next;
    }
}

void sub_020b400(const E*,void*);
U32 sub_07c1f30(Character*,U32,Process**);
Character* sub_0095ba0(Process*);
I32 sub_01061e0(NdGameObject*);

// @func 0x0021a9b0
void InferStimuliFromAlly(void* p,Character* ally)
{
    auto foreign=at252<K*>(ally,0xf40);
    if(!foreign || g_15761d0[0]) return;
    JobGuard guard(Unk_Knowledge(p));
    for(auto e=foreign->m_pEntityFirst;e!=Unk_EntityEnd(foreign);) {
        RECON_ASSERT(e,"pForeignEnt",KNOWLEDGE_FILE,"InferStimuliFromAlly",0xb5);
        RECON_ASSERT(sub_020aed0(e),"pForeignEnt->IsValid()",KNOWLEDGE_FILE,"InferStimuliFromAlly",0xb6);
        auto current=e;
        e=Unk_EntityNext(e);
        int type=sub_020c870(current);
        if(!resolve252(current->field_38) || type==1 || U32(current->field_48)-3>1) continue;
        Unk_AiInferredStimulus stim;
        stim.field_70=handle252(ally);
        at252<U8>(&stim,0x82)=1;
        sub_020b400(current,&stim.field_10);
        sub_021aeb0(p,&stim);
    }
}

// @func 0x0021acf0
void sub_021acf0(void* p)
{
    auto owner=(Character*)resolve252(Unk_Knowledge(p)->m_hOwner);
    Process* objects[12];
    I32 count=sub_07c1f30(owner,12,objects);
    for(I32 i=0;i<count;++i) {
        auto other=sub_0095ba0(objects[i]);
        if(!other) continue;
        auto frame=at252<U32>(at252<void*>(owner,0xb0),0x10);
        Unk_AiInferredStimulus stim;
        at252<U8>(&stim,0x81)=0;
        stim.field_70=stim.field_10=handle252(other);
        stim.field_24=frame;
        stim.field_20=sub_01061e0((NdGameObject*)other);
        stim.field_60|=2;
        stim.field_2c=frame;
        stim.field_28=0;
        stim.field_58=frame;
        stim.field_30=at252<BoundFrame>(other,0xd0).GetLocatorWs().m_pos;
        sub_021aeb0(p,&stim);
    }
}

struct InfluenceGuard252 {
    K* k;
    explicit InfluenceGuard252(K* p):k(p){
        while(!__sync_bool_compare_and_swap(&k->field_030,(I64)0,(I64)0x8000000000000000ULL)) {}
        __builtin_ia32_lfence();
    }
    ~InfluenceGuard252(){
        __builtin_ia32_sfence();
        __sync_lock_test_and_set(&k->field_030,0);
    }
};
template<class T> static void receive252(K* k,Unk_AiInfluencePool<T>* pool,void* stimulus,bool create)
{
    InfluenceGuard252 guard(k);
    auto end=(Unk_AiInfluence*)&k->m_pEntityLast;
    auto q=k->m_influences.m_08;
    while(q!=end && !slot252<bool>(q,0x28,stimulus)) q=Unk_InfluenceLinks(q)->m_08;
    if(q==end) q=create?Unk_AllocInfluence(k,pool):nullptr;
    if(q) slot252<void>(q,0x30,stimulus);
}

// @func 0x0021aeb0
void sub_021aeb0(void* p,Unk_AiInferredStimulus* stim)
{
    auto k=Unk_Knowledge(p);
    auto owner=(Character*)resolve252(k->m_hOwner);
    if(!owner || k->field_179) return;
    sub_0228960(stim,owner);
    receive252(k,&k->m_inferredPool,stim,true);
}

// @func 0x0021d480
void sub_021d480(void* p,Unk_AiVisionStimulus* stim)
{
    auto k=Unk_Knowledge(p);
    auto owner=(Character*)resolve252(k->m_hOwner);
    if(!owner || k->field_179) return;
    sub_02284c0(stim,owner);
    receive252(k,&k->m_visionPool,stim,at252<I32>(stim,0x58)>0);
}

// @func 0x0021d810
void sub_021d810(void* p,const Unk_AiNoiseEvent* stim)
{
    auto k=Unk_Knowledge(p);
    auto owner=resolve252(k->m_hOwner);
    if(!owner || k->field_179) return;
    sub_0228be0((Unk_AiNoiseEvent*)stim);
    if(resolve252(at252<Unk_ProcessHandle>(stim,0x30))!=owner)
        receive252(k,&k->m_noisePool,(void*)stim,true);
}

Process* sub_00c9250(Unk_NpcManager*,U32);

// @func 0x0021b0a0
void sub_021b0a0(void* p)
{
    auto k=Unk_Knowledge(p);
    auto owner=resolve252(k->m_hOwner);
    if(k->field_179) return;
    bool dead=slot252<bool>(owner,0x6c0);
    {
        JobGuard guard(k);
        for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);) {
            RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"PrepareToUpdate",dead?0xfc:0x11a);
            RECON_ASSERT(sub_020aed0(e),"pEntity->IsValid()",KNOWLEDGE_FILE,"PrepareToUpdate",dead?0xfd:0x11b);
            auto next=Unk_EntityNext(e);
            if(dead || sub_020af80(e)) sub_021b5b0(k,e);
            e=next;
        }
        if(dead) {
            InfluenceGuard252 lock(k);
            for(auto q=k->m_influences.m_08;q!=(Unk_AiInfluence*)&k->m_pEntityLast;) {
                RECON_ASSERT(q,"pInf",KNOWLEDGE_FILE,"PrepareToUpdate",0x109);
                auto next=Unk_InfluenceLinks(q)->m_08;
                slot252<void>(q,0x38,k);
                q=next;
            }
            k->field_179=1;
            return;
        }
    }
    if(!slot252<bool>(owner,0xc40)) return;
    Unk_NpcManagerAccess access;
    for(U32 i=0;i<at252<U32>(access.m_pMgr,0);++i) {
        auto npc=sub_00c9250(access.m_pMgr,i);
        if(npc!=owner && g_1645f10.sub_07ce520(at252<U8>(npc,0x178),at252<U8>(owner,0x178)) &&
           slot252<bool>(npc,0xc38) && at252<U32>(npc,0xfa0)==at252<U32>(owner,0xfa0))
            InferStimuliFromAlly(k,(Character*)npc);
    }
}

extern I32 g_1586a84,g_1586a88;
void sub_020dc00(E*,void*);
const Process* sub_07be6b0(const Process*);

// @func 0x0021bea0
void sub_021bea0(void* p)
{
    auto k=Unk_Knowledge(p);
    auto owner=resolve252(k->m_hOwner);
    I64 current;
    do current=k->field_030&0x7fffffffffffffffLL;
    while(!__sync_bool_compare_and_swap(&k->field_030,current,current+1));
    __builtin_ia32_lfence();
    for(auto q=k->m_influences.m_08;q!=(Unk_AiInfluence*)&k->m_pEntityLast;q=Unk_InfluenceLinks(q)->m_08) {
        if(!slot252<bool>(owner,0xcd0,q)) continue;
        auto stim=slot252<void*>(q,0x18);
        ++(slot252<U32>(stim,0)==0xdf63802c?g_1586a84:g_1586a88);
        auto e=AttributeStimulusToEntityExact(k,stim);
        if(e) {
            slot252<void>(q,0x50,e);
            if((at252<U8>(owner,0x494)&2) && slot252<U32>(stim,0)==0xdf63802c)
                at252<I32>(e,0x1f4)=sub_020ae90().m_value;
        }
        auto obj=slot252<Process*>(stim,8);
        if(!slot252<bool>(q,0x40,handle252(obj),!e)) continue;
        if(!e) {
            auto actor=obj?sub_07be6b0(obj):nullptr;
            if(actor && slot252<bool>(actor,0x6c8)) continue;
            e=CreateEntity(k,sub_021d200(k,slot252<Process*>(stim,0x10)));
        }
        if(e) sub_020dc00(e,stim);
    }
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(&k->field_030,1);
}

#include "unk/startup.h"
#include "unk/game-net.h"
struct Unk_Npc;
U32 sub_00a4870(Character*);
bool sub_00a48e0(Unk_Npc*);

// @func 0x0021e610
void sub_021e610(void* p,AiThreatGroup* group,I32 strict,Unk_AiFrame* minAge,float distance)
{
    auto k=Unk_Knowledge(p);
    auto owner=[&](){return resolve252(k->m_hOwner);};
    auto origin=at252<BoundFrame>(owner(),0xd0).GetLocatorWs().m_pos;
    Unk_ScopedProcessWriteLock access("",0,"");
    JobGuard guard(k);
    for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);e=Unk_EntityNext(e)) {
        RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"GetCurrentVisibleDeadBodiesGroup",0x4dd);
        if(e->field_48==9 && sub_020c9f0(e,at252<Unk_AiFrame>(e,0x24)).m_value<minAge->m_value) continue;
        if(slot252<bool>(g_156a488,0x50)) {
            auto source=resolve252(at252<Unk_ProcessHandle>(e,0x198));
            if(!source || !Unk_TypeRecordIsA(source->field_38,&g_1645530) ||
               at252<U32>(source,0x3b8)!=0xcde4b742) continue;
        }
        if(e->field_48!=9) continue;
        if(sub_020c9f0(e,at252<Unk_AiFrame>(e,0x7c)).m_value>=150) {
            bool focused=sub_00a48e0((Unk_Npc*)owner());
            if((U8)strict || !focused) continue;
        }
        auto obj=(U8)strict?nullptr:resolve252(e->field_38);
        bool match=obj && obj->field_a8==sub_00a4870((Character*)owner());
        if(sub_00a48e0((Unk_Npc*)owner()) && !match) continue;
        auto pos=sub_020b6c0(e,sub_020cc60(e));
        auto rot=at252<BoundFrame>(owner(),0xd0).GetLocatorWs().m_rot;
        if(!match) {
            auto delta=pos.m-origin.m;
            auto n=UnkV_Dot3(delta,delta);
            if(!(distance>UnkV_SafeSqrt(n)[0])) continue;
            auto z=_mm_setr_ps(0,0,1,0);
            auto dir=UnkV_NormalizeOr(delta,n,z);
            if(!(UnkV_Dot3(dir,UnkQ_Rotate(rot.m,z))[0]>.5f)) continue;
        }
        if(group->sub_01ffbd0()>7) break;
        if(at252<U8>(e,0x1fd)&1) group->AddThreat(e);
    }
}

template<class T> static void initPool252(Unk_AiInfluencePool<T>& pool,U32 count)
{
    pool.m_count=I32(count)<17?count:16;
    pool.m_pBase=new T[pool.m_count];
    pool.m_bits[0]=0;
    for(U32 i=0;i<pool.m_count;++i) {
        auto q=pool.m_pBase+i;
        Unk_InfluenceLinks(q)->m_08=Unk_InfluenceLinks(q)->m_10=nullptr;
    }
}

// @func 0x00219f20
void sub_0219f20(K* k,Character* owner,const Unk_AiKnowledgeParams* params)
{
    PoolGuard pool(k);
    JobGuard guard(k);
    InfluenceGuard252 influences(k);
    k->m_hOwner=handle252(owner);
    k->field_179=0;
    U32 n=I32(params->m_counts[0])<17?params->m_counts[0]:16;
    at252<U32>(k,0x50)=n;
    auto data=new U8[0x230ULL*n];
    for(U32 i=0;i<n;++i) sub_020a550((E*)(data+i*0x230));
    at252<U8*>(k,0x58)=data;
    k->field_060=0;
    for(U32 i=0;i<n;++i) sub_020a960((E*)(data+i*0x230));
    initPool252(k->m_visionPool,params->m_counts[1]);
    initPool252(k->m_noisePool,params->m_counts[2]);
    for(U32 i=0;i<k->m_noisePool.m_count;++i) {
        auto noise=k->m_noisePool.m_pBase+i;
        at252<I32>(noise,0x94)=at252<I32>(noise,0x98)=at252<I32>(noise,0x9c)=at252<I32>(noise,0xac)=0;
        at252<I32>(noise,0xa4)=at252<I32>(noise,0xa8)=-1;
    }
    initPool252(k->m_inferredPool,params->m_counts[3]);
    k->m_pEntityFirst=k->m_pEntityLast=Unk_EntityEnd(k);
    ((AiThreatGroup*)k->m_threatGroup)->sub_01ffa10();
    k->m_influences.m_08=k->m_influences.m_10=(Unk_AiInfluence*)&k->m_pEntityLast;
    k->field_0d0=k->field_0d4=0;
    k->field_0d8=false;
    k->field_0dc=0xc0000000;
    auto level=(Unk_AiLevel233*)::operator new(0x28);
    sub_01d4c00(level);
    k->field_110=(uintptr_t)level;
    sub_01d4c20(level,owner);
    auto search=(Unk_SearchKnowledge*)::operator new(0x1190);
    sub_0229310(search);
    k->field_118=search;
    sub_0229810(search,owner);
    auto planner=(Unk_SearchPathPlanner*)::operator new(0x17c0);
    sub_02204a0(planner);
    k->field_120=planner;
    sub_0220840(planner,owner);
    auto env=(U8*)::operator new(0x310);
    at252<void**>(env,0)=vt_014961a8+2;
    clearEnv252(env+0x10);
    at252<Unk_ProcessHandle>(env,0x2f8)=handle252(nullptr);
    k->pad_128=(uintptr_t)env;
    initEnv252(env,owner);
}

// @func 0x0021a520
void sub_021a520(void* p,intptr_t delta,uintptr_t lo,uintptr_t hi)
{
    auto k=Unk_Knowledge(p);
    auto adjust=[&](void* addr) {
        auto& value=*(uintptr_t*)addr;
        if(value && value>=lo && value<hi) value+=delta;
    };
    adjust(&k->pad_050[1]);
    adjust(&k->m_visionPool.m_pBase);
    adjust(&k->m_inferredPool.m_pBase);
    adjust(&k->m_noisePool.m_pBase);
    for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);e=Unk_EntityNext(e))
        sub_020aeb0(e,delta,(const void*)lo,(const void*)hi);
    auto relocateList=[&](U8* end,int offset) {
        auto first=at252<U8*>(end,offset);
        if(!first) return;
        for(auto node=first;node!=end;) {
            auto next=at252<U8*>(node,offset);
            adjust(node+offset);
            adjust(node+offset+8);
            node=next;
        }
        adjust(end+offset);
        adjust(end+offset+8);
    };
    relocateList((U8*)&k->m_pEntityFirst,0);
    relocateList((U8*)&k->m_pEntityLast,8);
    ((AiThreatGroup*)k->m_threatGroup)->sub_01ffb90(delta,(char*)lo,(char*)hi);
    adjust(&k->field_110);
    if(k->field_118) {
        sub_0229a10((Unk_SearchKnowledge*)k->field_118,delta,lo,hi);
        adjust(&k->field_118);
    }
    if(k->field_120) {
        sub_0220a20(k->field_120,delta,(const void*)lo,(const void*)hi);
        adjust(&k->field_120);
    }
    if(k->pad_128) {
        moveEnv252((void*)k->pad_128);
        adjust(&k->pad_128);
    }
}

// @func 0x0021b830
void sub_021b830(void* p)
{
    auto k=Unk_Knowledge(p);
    auto owner=(Character*)resolve252(k->m_hOwner);
    if(k->field_179) return;
    auto updateInfluences=[&](bool clear) {
        InfluenceGuard252 lock(k);
        for(auto q=k->m_influences.m_08;q!=(Unk_AiInfluence*)&k->m_pEntityLast;) {
            RECON_ASSERT(q,"pInf",KNOWLEDGE_FILE,"Update",clear?0x14d:0x16e);
            auto next=Unk_InfluenceLinks(q)->m_08;
            if(!clear && !slot252<bool>(q->vf_18(),0x18)) q->Update(owner);
            if(clear || q->vf_48()) q->vf_38(k);
            q=next;
        }
    };
    if(k->field_178) {
        updateInfluences(true);
        return;
    }
    {
        JobGuard guard(k);
        for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);) {
            RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"Update",0x15d);
            RECON_ASSERT(sub_020aed0(e),"pEntity->IsValid()",KNOWLEDGE_FILE,"Update",0x15e);
            auto next=Unk_EntityNext(e);
            sub_020dbc0(e);
            e=next;
        }
    }
    updateInfluences(false);
    sub_021bea0(k);
    bool changed=false;
    {
        JobGuard guard(k);
        for(auto e=k->m_pEntityFirst;e!=Unk_EntityEnd(k);) {
            RECON_ASSERT(e,"pEntity",KNOWLEDGE_FILE,"Update",0x18c);
            RECON_ASSERT(sub_020aed0(e),"pEntity->IsValid()",KNOWLEDGE_FILE,"Update",0x18d);
            auto next=Unk_EntityNext(e);
            sub_020ddd0(e);
            if(sub_020bec0(e) || (at252<U8>(e,0x1fd)&2)) changed=true;
            e=next;
        }
    }
    if(changed) if(auto appraiser=at252<void*>(owner,0xf48)) at252<I32>(appraiser,0x24)=0;
    sub_021c150(k);
    sub_021c1d0(k);
    UpdateCurrentThreatGroup(k);
    if(k->field_110) sub_01d4c50((Unk_AiLevel233*)k->field_110);
    PoolGuard pool(k);
    sub_0229a40((Unk_SearchKnowledge*)k->field_118,owner);
    sub_0220a30(k->field_120);
    updateEnv252((void*)k->pad_128,owner);
}
