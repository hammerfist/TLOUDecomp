// t1ps4/src/game/ai/knowledge/knowledge.cpp (TU 252, 0x219e20..0x21eff1, 63 functions; 38 here).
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
// Not reconstructed here (left for later; still unclaimed): the initialisation 0x219f20,
// InformOfProcessChange 0x21a810, InferStimuliFromAlly 0x21a9b0, 0x21a520, 0x21acf0, 0x21aeb0,
// PrepareToUpdate 0x21b0a0, 0x21b5b0, Update 0x21b830, 0x21bea0, UpdateCurrentThreatGroup
// 0x21c270, GetEntityCount 0x21c500, CreateEntity 0x21c780, GetEntityAssociatedWithGameObject
// 0x21cab0 / 0x21cc50, 0x21cfb0, HasEntityForGameObject 0x21d270, 0x21d480, 0x21d810,
// AttributeStimulusToEntityExact 0x21dd40, 0x21e240, RemoveBodyEntities 0x21e4c0,
// GetCurrentVisibleDeadBodiesGroup 0x21e610; 0x21c150 calls a method of the file-local
// Unk_TargetAppraiser class of target-appraiser.cpp (no shared declaration).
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
    stim.field_70.m_pRec = pProcess->m_pHandle;
    stim.field_70.m_id = pProcess->field_8c;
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

// @func 0x0021c6b0
// A smoke cloud touches the segment from pPos to the owner's position.
bool sub_021c6b0(void* pKnowledge, const Unk_Vec4* pPos)
{
    Unk_AiKnowledge* k = Unk_Knowledge(pKnowledge);
    Process* pOwner = Unk_ProcessFromHandle(k->m_hOwner.m_pRec, k->m_hOwner.m_id);
    Unk_Vec4 from = *pPos;
    Locator loc = static_cast<NdGameObject*>(pOwner)->m_boundFrame.GetLocatorWs();
    Unk_Vec4 to = loc.m_pos;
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
