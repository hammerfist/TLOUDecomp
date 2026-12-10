// t1ps4/src/game/ai/behavior/behavior.cpp (TU 131, 0x10d9b0..0x10e638, 31 functions).
// Reconstruction by o55-gbeh-1.  Path from the assert file string
// "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior.cpp".
//
// Behavior: the base of the NPC behaviour tree (declared in unk/behavior.h).  A behaviour
// lives in the NPC's BehaviorAllocator (+0xef8); a parent starts one child at a time
// (ChangeChildBehavior), updates the chain top-down every frame (0x10e200), and passes
// events down (vf_20) or up (vf_28) the chain.  Status 0..3 ("created", "running",
// "failed", "complete", table 0x1481a90).
//
// Names with image evidence: Behavior (type record), DestroyChildBehavior,
// ChangeChildBehavior, ChangeChildBehaviorPreallocated (assert function names),
// m_pChildBehavior, m_status, m_allocMarker, kStatusCreated,
// BehaviorAllocator::kInvalidMarker (assert expressions).
//
// The NPC handle s_hNpc (0x1576b60) is set by every tree update; the status setters
// dereference it (with the process access hooks) and drop the result: a debug/log use
// compiled out [I].  vf_50 / vf_58 likewise test whether the NPC is in the debug process
// selection and ignore the answer.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"   // g_1a89ce8, Unk_TypeRecord
#include "unk/text.h"         // StringIdSelection
#include "unk/game-ai.h"      // g_15761d0
#include "unk/behavior.h"

#define BEHAVIOR_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior.cpp"

void operator delete(void* p) noexcept;

// Handle of the NPC whose tree is being updated (0x1576b60 / 0x1576b68; static: accessed
// with rip-relative loads).
struct Unk_BehaviorNpcHandle : public Unk_ProcessHandle
{
    Unk_BehaviorNpcHandle() { m_pRec = NULL; m_id = 0; }
};
static Unk_BehaviorNpcHandle s_hNpc;

// 0x1576b58: a dword zeroed by the static initialiser, not otherwise used here (UNRESOLVED).
static struct Unk_1576b58 { U32 m_value; Unk_1576b58() : m_value(0) {} } s_1576b58;

static const char* const s_statusNames[4] = { "created", "running", "failed", "complete" };   // 0x1481a90

// Dereference s_hNpc; the process is not used (as compiled).
static inline void Unk_TouchBehaviorNpc()
{
    Unk_ProcessFromHandle(s_hNpc.m_pRec, s_hNpc.m_id);
}

// Debug switch g_15761d0[0x64]: test whether the NPC is in the debug process selection.
// The answer is not used (as compiled).
static inline void Unk_TestDebugSelection(Unk_Npc* pNpc)
{
    if (!g_15761d0[0x64])
        return;
    StringIdSelection* pSel = sub_0a73e90();
    if (pNpc == NULL)
        return;
    Process* pSelf = Unk_NpcAsProcess(pNpc);
    Unk_ProcessHandleRec* pRec = pSelf->m_pHandle;
    if (pRec == NULL)
        return;
    U32 id = pSelf->field_8c;
    if (id == 0)
        return;
    Process* p = pRec->m_pProcess;
    if (p == NULL || p->field_8c != id)
        return;
    ProcessSnapshot* s = (ProcessSnapshot*)p->field_80;
    if (s == NULL || !sub_0a73a90(s))
        return;
    const U64 index = *(const U32*)((const U8*)sub_0a73930() + 0x14);
    const U64 mask = 1ull << index;
    const U64 offset = (index >> 6) * 8;
    s = (ProcessSnapshot*)p->field_80;
    if (s == NULL || !(*(const U64*)((const U8*)s->m_pTypeRecord + 0x20 + offset) & mask))
        return;
    pSel->sub_0bead10(s->field_20);
}

// @func 0x0010d9b0 sym=_ZN8Behavior11TypeFactoryEPvS0_
// Type factory of the abstract base (the image names it Behavior::$TypeFactory).
void* Behavior::TypeFactory(void* pParams, void* pMem)
{
    return NULL;
}

// @func 0x0010d9c0 sym=_ZN8BehaviorC2Ej
Behavior::Behavior(U32 typeId)
{
    m_status = kStatusCreated;
    m_started = 0;
    m_allocMarker = BehaviorAllocator::kInvalidMarker;
    field_0c = 0;
    m_typeId = typeId;
    field_20 = NULL;
    m_pChildBehavior = NULL;
    field_30 = 0x7fffffff;
    field_18 = sub_0bebb70(&g_1a89ce8, typeId);
}

// @func 0x0010da10
void Behavior::vf_70(Unk_Npc* pNpc)
{
    vf_50(pNpc);
    m_started = 1;
}

// @func 0x0010da30
// A running behaviour is stopped (vf_58) and marked completed.
void Behavior::vf_78(Unk_Npc* pNpc)
{
    if (m_status == kStatusRunning) {
        vf_58(pNpc);
        Unk_TouchBehaviorNpc();
        m_status = kStatusCompleted;
        field_0c = 0;
    }
}

// @func 0x0010dae0
void Behavior::sub_010dae0()
{
    Unk_TouchBehaviorNpc();
    m_status = kStatusCompleted;
    field_0c = 0;
}

// @func 0x0010db70
void Behavior::vf_50(Unk_Npc* pNpc)
{
    Unk_TestDebugSelection(pNpc);
}

// @func 0x0010dc20
void Behavior::vf_58(Unk_Npc* pNpc)
{
    Unk_TestDebugSelection(pNpc);
    if (m_pChildBehavior)
        m_pChildBehavior->vf_78(pNpc);
}

// @func 0x0010dcf0 sym=_ZN8BehaviorD2Ev
// @func 0x0010dd00 sym=_ZN8BehaviorD0Ev
Behavior::~Behavior()
{
}

// @func 0x0010dd10
// Relocate the parent and child pointers when they lie in [lo, hi); the child relocates
// itself first.
void Behavior::vf_18(I64 delta, char* lo, char* hi)
{
    char* q = (char*)field_20;
    if (q < hi && q >= lo && q)
        field_20 = (Behavior*)(q + delta);
    if (m_pChildBehavior) {
        m_pChildBehavior->vf_18(delta, lo, hi);
        q = (char*)m_pChildBehavior;
        if (q < hi && q >= lo && q)
            m_pChildBehavior = (Behavior*)(q + delta);
    }
}

// @func 0x0010dd80
void Behavior::sub_010dd80(U32 marker)
{
    m_allocMarker = marker;
}

// @func 0x0010dd90
void Behavior::sub_010dd90(U32 reason)
{
    Unk_TouchBehaviorNpc();
    m_status = kStatusFailed;
    field_0c = reason;
}

// @func 0x0010de30
void Behavior::sub_010de30()
{
    Unk_TouchBehaviorNpc();
    if (m_status == kStatusCompleted) {
        m_status = kStatusRunning;
        field_0c = 0;
    }
}

// @func 0x0010ded0
const char* Behavior::sub_010ded0() const
{
    return s_statusNames[m_status];
}

// @func 0x0010def0
void Behavior::sub_010def0(Behavior* pParent)
{
    field_20 = pParent;
}

// @func 0x0010df00
void Behavior::sub_010df00(Unk_Npc* pNpc)
{
    DestroyChildBehavior(pNpc);
    Unk_NpcBehaviorAllocator(pNpc)->Open();
}

// @func 0x0010dfa0
// Stop the child if it was started and free the allocator back to this behaviour's marker.
void Behavior::DestroyChildBehavior(Unk_Npc* pNpc)
{
    if (m_pChildBehavior) {
        if (m_pChildBehavior->m_status != kStatusCreated)
            m_pChildBehavior->vf_78(pNpc);
        RECON_ASSERT(m_allocMarker != BehaviorAllocator::kInvalidMarker,
                     "m_allocMarker != BehaviorAllocator::kInvalidMarker", BEHAVIOR_FILE, "DestroyChildBehavior", 0xe8);
        Unk_NpcBehaviorAllocator(pNpc)->FreeToMarker(m_allocMarker);
        m_pChildBehavior = NULL;
    }
}

// @func 0x0010e030
void Behavior::ChangeChildBehavior(Unk_Npc* pNpc, Behavior* pNewBehavior)
{
    if (pNewBehavior)
        pNewBehavior->vf_10();
    Unk_NpcBehaviorAllocator(pNpc)->Close();
    RECON_ASSERT(!m_pChildBehavior && "Behavior::ChangeChildBehavior(): Child should have been destroyed by this point!",
                 "!m_pChildBehavior && \"Behavior::ChangeChildBehavior(): Child should have been destroyed by this point!\"",
                 BEHAVIOR_FILE, "ChangeChildBehavior", 0xad);
    if (pNewBehavior) {
        pNewBehavior->sub_010dd80(Unk_NpcBehaviorAllocator(pNpc)->m_marker);
        RECON_ASSERT(pNewBehavior->m_status == kStatusCreated, "pNewBehavior->m_status == kStatusCreated",
                     BEHAVIOR_FILE, "ChangeChildBehavior", 0xb6);
        pNewBehavior->m_status = kStatusRunning;
        pNewBehavior->field_20 = this;
        pNewBehavior->field_30 = Unk_NpcAsProcess(pNpc)->field_b0->m_frame;
        pNewBehavior->vf_70(pNpc);
    }
    m_pChildBehavior = pNewBehavior;
}

// @func 0x0010e130
// Like ChangeChildBehavior for a behaviour that is not in the allocator: the old child is
// stopped and detached (reset to created), not freed.
void Behavior::ChangeChildBehaviorPreallocated(Unk_Npc* pNpc, Behavior* pNewBehavior)
{
    if (m_pChildBehavior) {
        if (m_pChildBehavior->m_status != kStatusCreated)
            m_pChildBehavior->vf_78(pNpc);
        Behavior* pOld = m_pChildBehavior;
        pOld->field_20 = NULL;
        pOld->m_status = kStatusCreated;
    }
    if (pNewBehavior) {
        pNewBehavior->sub_010dd80(Unk_NpcBehaviorAllocator(pNpc)->m_marker);
        RECON_ASSERT(pNewBehavior->m_status == kStatusCreated, "pNewBehavior->m_status == kStatusCreated",
                     BEHAVIOR_FILE, "ChangeChildBehaviorPreallocated", 0xd3);
        pNewBehavior->m_status = kStatusRunning;
        pNewBehavior->field_20 = this;
        pNewBehavior->field_30 = Unk_NpcAsProcess(pNpc)->field_b0->m_frame;
        pNewBehavior->vf_70(pNpc);
    }
    m_pChildBehavior = pNewBehavior;
}

// @func 0x0010e200
// Update a running behaviour after its child; a behaviour that has stopped running since
// it was started gets vf_58 once.
void Behavior::sub_010e200(Unk_Npc* pNpc)
{
    Process* pSelf = Unk_NpcAsProcess(pNpc);
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pNpc) {
        pRec = pSelf->m_pHandle;
        id = pSelf->field_8c;
    }
    s_hNpc.m_pRec = pRec;
    s_hNpc.m_id = id;
    if (m_status == kStatusRunning) {
        if (m_pChildBehavior)
            m_pChildBehavior->sub_010e200(pNpc);
        vf_60(pNpc);
        m_started = 1;
    }
    if (m_started && m_status != kStatusRunning) {
        vf_58(pNpc);
        m_started = 0;
    }
}

// @func 0x0010e290
bool Behavior::vf_38(Unk_Npc* pNpc, void* pOut)
{
    if (m_pChildBehavior)
        return m_pChildBehavior->vf_38(pNpc, pOut);
    return false;
}

// @func 0x0010e2b0 sym=_Z11sub_010e2b0P8BehaviorP18Unk_BehaviorRunnerjPK14Unk_BoxedValueS5_S5_S5_
Unk_BehaviorEventResponse sub_010e2b0(Behavior* pBehavior, Unk_BehaviorRunner* pNpc, StringId32 msg,
                                      const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                                      const Unk_BoxedValue* p2, const Unk_BoxedValue* p3)
{
    Unk_Event ev;
    sub_0084f80(&ev, msg, NULL, 0, p0, p1, p2, p3);
    pBehavior->vf_20(pNpc, &ev);
    Unk_BehaviorEventResponse r(ev.m_response);
    sub_0a72680(&ev);
    return r;
}

// @func 0x0010e330 sym=_Z11sub_010e330P8BehaviorP18Unk_BehaviorRunnerjPK14Unk_BoxedValueS5_S5_S5_
Unk_BehaviorEventResponse sub_010e330(Behavior* pBehavior, Unk_BehaviorRunner* pNpc, StringId32 msg,
                                      const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                                      const Unk_BoxedValue* p2, const Unk_BoxedValue* p3)
{
    Unk_Event ev;
    sub_0084f80(&ev, msg, NULL, 0, p0, p1, p2, p3);
    if (pBehavior->m_pChildBehavior)
        pBehavior->m_pChildBehavior->vf_20(pNpc, &ev);
    Unk_BehaviorEventResponse r(ev.m_response);
    sub_0a72680(&ev);
    return r;
}

// @func 0x0010e3c0
void Behavior::vf_20(Unk_BehaviorRunner* pNpc, void* pEvent)
{
    if (m_pChildBehavior)
        m_pChildBehavior->vf_20(pNpc, pEvent);
    vf_30(pNpc, pEvent);
}

// @func 0x0010e410 sym=_Z11sub_010e410P8BehaviorP18Unk_BehaviorRunnerjPK14Unk_BoxedValueS5_S5_S5_
Unk_BehaviorEventResponse sub_010e410(Behavior* pBehavior, Unk_BehaviorRunner* pNpc, StringId32 msg,
                                      const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                                      const Unk_BoxedValue* p2, const Unk_BoxedValue* p3)
{
    Unk_Event ev;
    sub_0084f80(&ev, msg, NULL, 0, p0, p1, p2, p3);
    pBehavior->vf_28(pNpc, &ev);
    Unk_BehaviorEventResponse r(ev.m_response);
    sub_0a72680(&ev);
    return r;
}

// @func 0x0010e490 sym=_Z11sub_010e490P8BehaviorP18Unk_BehaviorRunnerjPK14Unk_BoxedValueS5_S5_S5_
Unk_BehaviorEventResponse sub_010e490(Behavior* pBehavior, Unk_BehaviorRunner* pNpc, StringId32 msg,
                                      const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                                      const Unk_BoxedValue* p2, const Unk_BoxedValue* p3)
{
    Unk_Event ev;
    sub_0084f80(&ev, msg, NULL, 0, p0, p1, p2, p3);
    if (pBehavior->field_20)
        pBehavior->field_20->vf_28(pNpc, &ev);
    Unk_BehaviorEventResponse r(ev.m_response);
    sub_0a72680(&ev);
    return r;
}

// @func 0x0010e520
void Behavior::vf_28(Unk_BehaviorRunner* pNpc, void* pEvent)
{
    vf_30(pNpc, pEvent);
    if (field_20)
        field_20->vf_28(pNpc, pEvent);
}

// @func 0x0010e570
void Behavior::vf_40()
{
}

// @func 0x0010e580
Unk_ProcessFrames Behavior::sub_010e580(Unk_Npc* pNpc) const
{
    Unk_ProcessFrames r;
    r.m_value = Unk_NpcAsProcess(pNpc)->field_b0->m_frame - field_30;
    return r;
}

// @func 0x0010e5a0
bool Behavior::sub_010e5a0(Unk_Npc* pNpc, const Unk_ProcessFrames* pFrames) const
{
    return Unk_NpcAsProcess(pNpc)->field_b0->m_frame - field_30 >= pFrames->m_value;
}

// Type record "Behavior" (no parent, abstract: the factory returns NULL).
static void RegisterTypes()
{
    StringId32 id = StringToStringId("Behavior", true);
    sub_0beb8e0(&g_1576b70, (void*)"Behavior", id, (Unk_TypeCreateFn)Behavior::TypeFactory, 0x38, 0);
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1576b70, g_1520448);
}

// @func 0x0010e5c0 sym=_GLOBAL__sub_I_behavior.cpp
// Static initialiser: s_hNpc, s_1576b58 and the "Behavior" type record.
static struct Unk_Init131 { Unk_Init131() { RegisterTypes(); } } s_init131;
