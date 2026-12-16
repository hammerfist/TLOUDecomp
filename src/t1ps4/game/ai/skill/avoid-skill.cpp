// t1ps4/src/game/ai/skill/avoid-skill.cpp (TU 300, 0x270cc0..0x271547, 24 functions; all
// reconstructed here).  Reconstruction by o55-gai-4.  Path from the assert strings in
// FindAvoidObject (0x270db7).
//
// AvoidSkill (vtable 0x149a818, address point 0x149a828; base Unk_Skill, unk/game-skill.h): the
// NPC keeps out of the way of the nearest object found through its knowledge (FindAvoidObject:
// entities of kind 1 whose process is a Character (type id 0xa5a63e9b) and whose +0x11a8 object
// returns, through slot +0x80, an object without flag 0x200 at +0x4a0).  One state, "Avoid"
// (vtable 0x149a8e8, address point 0x149a8f8, descriptor g_1588340), which runs a BehaviorAvoid
// (behavior-avoid.cpp, TU 153) away from that object.
//
// Names with image evidence: AvoidSkill (name passed to the base constructor 0x253780), Avoid
// (state name), FindAvoidObject (assert function name, expressions 'pEntity' and
// 'pEntity->IsValid()').  The state class name is a placeholder.
//
// 0x271150, 0x2711d0, 0x271250 and the state's Eval 0x271460 completed by o55-gai-5 (24 of 24)
// once BehaviorAvoid moved to unk/behavior-params.h.  0x271250 and FindAvoidObject do not use
// their `this`: the callers leave rdi undefined (dead argument), so which class owns 0x271150,
// 0x2711d0 and 0x271250 is not visible in the code; they are AvoidSkill members here [I].
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"          // Process, Unk_ProcessFromHandle
#include "unk/bound-frame.h"      // BoundFrame
#include "unk/simd-vec.h"
#include "unk/game-object.h"      // Character, NdLocatableObject
#include "unk/gamelib-script.h"   // sub_0bebb00
#include "unk/behavior.h"         // Behavior, Unk_Npc, Unk_NpcAsCharacter
#include "unk/behavior-params.h"  // BehaviorAvoid
#include "unk/game-ai.h"          // knowledge entity list, sub_020aed0, sub_020c870, sub_0869fc0
#include "unk/ai-coordinator.h"   // Unk_ProcessFromHandleNoCheck
#include "unk/game-skill.h"       // Unk_Skill, Unk_SkillState, Unk_SkillStateDesc

#define AVOID_SKILL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/avoid-skill.cpp"

void* operator new(size_t size);   // 0xc81010

// ---------------------------------------------------------------------------
// NPC members used here [V offsets].
// ---------------------------------------------------------------------------
static inline BoundFrame& Unk_NpcFrame(Unk_Npc* pNpc)   // +0xd0
{
    return Unk_NpcAsCharacter(pNpc)->m_boundFrame;
}
static inline Behavior* Unk_NpcBehavior(Unk_Npc* pNpc)   // +0xf00 the root behaviour [V]
{
    return *(Behavior**)((U8*)pNpc + 0xf00);
}
// A character's object at +0x11a8 (type UNRESOLVED); its slot +0x80 returns the object to avoid.
static inline void* Unk_Char11a8(Process* pChar)
{
    return *(void**)((U8*)pChar + 0x11a8);
}
// Flag byte +0x4a1 of the object to avoid; bit 1 excludes it. [V]
static inline U8 Unk_AvoidObjFlags4a1(const NdLocatableObject* pObj)
{
    return *((const U8*)pObj + 0x4a1);
}
// An entity of the knowledge list: its first qword is the next entity. [V; unk/game-ai.h note]
static inline Unk_AiEntity* Unk_EntityNext(Unk_AiEntity* pEntity)
{
    return *(Unk_AiEntity**)pEntity;
}

template <typename Fn>
static inline Fn Unk_Slot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}

static const U32 kCharacterTypeId = 0xa5a63e9b;   // type id tested on the entity's process [I name]
static const U32 kBehaviorAvoidTypeId = 0x15a00e3f;   // BehaviorAvoid (behavior-avoid.cpp)

// ---------------------------------------------------------------------------

class AvoidSkill : public Unk_Skill
{
public:
    AvoidSkill();
    virtual ~AvoidSkill();
    virtual bool Think(Unk_Npc* pNpc);
    virtual bool vf_30(Unk_Npc* pNpc);
    virtual void OnEnter(Unk_Npc* pNpc);
    virtual void OnExit(Unk_Npc* pNpc);
    virtual void vf_48(Unk_Npc* pNpc);
    virtual const char* GetStateName();
    virtual void vf_80();

    NdLocatableObject* FindAvoidObject(Unk_Npc* pNpc);
    void sub_02710e0();
    bool sub_0271150(Unk_Npc* pNpc);
    bool sub_02711d0(Unk_Npc* pNpc);
    void sub_0271250(Unk_Npc* pNpc, const BehaviorAvoid::Params* pParams);

    U8   m_active;   // +0x7f (the base's tail padding) [V] latched by Think, set by OnEnter, cleared by OnExit [I name]
    U8   field_80;   // +0x80 [V] set by vf_48, cleared by OnEnter (compared with 0: a byte, not a bool [I])
};

class Unk_AvoidState : public Unk_SkillState
{
public:
    Unk_AvoidState(const Unk_SkillStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~Unk_AvoidState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool Eval();
    AvoidSkill* Self() const { return (AvoidSkill*)m_pOwner; }
    virtual void vf_38();
    virtual void vf_40();
};

extern Unk_SkillStateDesc g_1588340;   // Avoid


// @func 0x00270cc0 sym=_ZN10AvoidSkillC2Ev
// Caller sub_0275ab0.
AvoidSkill::AvoidSkill() : Unk_Skill("AvoidSkill")
{
    m_active = 0;
}

// @func 0x00270cf0
const char* AvoidSkill::GetStateName()
{
    const char* name = m_fsm.m_pState ? ((const Unk_SkillStateDesc*)m_fsm.m_pState->field_10)->m_name : NULL;
    return name ? name : "<no state>";
}

// @func 0x00270d20
// Can enter once an object to avoid has been found; the result latches in m_active.
bool AvoidSkill::Think(Unk_Npc* pNpc)
{
    if (!m_active && FindAvoidObject(pNpc) != NULL)
        m_active = 1;
    return m_active != 0;
}

// @func 0x00270d60
// Name: FindAvoidObject [string-evidence: assert function name, lines 0x56 / 0x57].  The nearest
// (3D distance) object to avoid among the NPC's known entities: kind 1 (sub_020c870), process
// alive and a Character, its +0x11a8 object present, that object's slot +0x80 result non-NULL
// without bit 1 of +0x4a1.  `this` is unused.
NdLocatableObject* AvoidSkill::FindAvoidObject(Unk_Npc* pNpc)
{
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    Unk_AiEntity* pEntity = sub_021ac60(Unk_NpcKnowledge(pChar));
    Unk_AiEntity* pEnd = sub_021ac70(Unk_NpcKnowledge(pChar));
    NdLocatableObject* pBest = NULL;
    __m128 bestDist = _mm_set1_ps(3.40282347e+38f);
    for (; pEntity != pEnd; pEntity = Unk_EntityNext(pEntity)) {
        RECON_ASSERT(pEntity, "pEntity", AVOID_SKILL_FILE, "FindAvoidObject", 0x56);
        RECON_ASSERT(sub_020aed0(pEntity), "pEntity->IsValid()", AVOID_SKILL_FILE, "FindAvoidObject", 0x57);
        if (sub_020c870(pEntity) != 1)
            continue;
        if (Unk_ProcessFromHandle(pEntity->field_38.m_pRec, pEntity->field_38.m_id) == NULL)
            continue;
        if (!sub_0bebb00(Unk_ProcessFromHandleNoCheck(pEntity->field_38.m_pRec)->field_38, kCharacterTypeId))
            continue;
        void* pObj = Unk_Char11a8(Unk_ProcessFromHandleNoCheck(pEntity->field_38.m_pRec));
        if (pObj == NULL)
            continue;
        NdLocatableObject* pAvoid = Unk_Slot<NdLocatableObject* (*)(void*)>(pObj, 0x80)(pObj);
        if (pAvoid == NULL || (Unk_AvoidObjFlags4a1(pAvoid) & 2))
            continue;
        __m128 npcPos = Unk_NpcFrame(pNpc).GetLocatorWs().m_pos.m;
        __m128 d = _mm_sub_ps(pAvoid->m_boundFrame.GetLocatorWs().m_pos.m, npcPos);
        __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
        if (UnkV_AllTrue(_mm_cmplt_ps(dist, bestDist))) {
            bestDist = dist;
            pBest = pAvoid;
        }
    }
    return pBest;
}

// @func 0x002710c0
void AvoidSkill::OnEnter(Unk_Npc* pNpc)
{
    m_active = 1;
    field_80 = 0;
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1588340, NULL, 0);
}

// @func 0x002710e0
// No callers or table references.
void AvoidSkill::sub_02710e0()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1588340, NULL, 0);
}

// @func 0x00271100
// Update: run the state machine; still active while it runs and vf_48 has not been called.
bool AvoidSkill::vf_30(Unk_Npc* pNpc)
{
    m_active = sub_0253a80();
    if (!m_active)
        return false;
    return field_80 == 0;
}

// @func 0x00271130
void AvoidSkill::OnExit(Unk_Npc* pNpc)
{
    m_active = 0;
}

// @func 0x00271140
void AvoidSkill::vf_80()
{
}

// @func 0x00271150
// No callers or table references; the same code as 0x2711d0 and the state's Eval.  With an
// object to avoid: run a BehaviorAvoid away from it (radius 3), true.
bool AvoidSkill::sub_0271150(Unk_Npc* pNpc)
{
    NdLocatableObject* pObj = FindAvoidObject(pNpc);
    if (pObj == NULL)
        return false;
    BehaviorAvoid::Params params;
    // Q14: the object's handle (record, id) is read whole before it is stored, as in the original.
    Unk_ProcessHandleRec* pRec = pObj->m_pHandle;
    U32 id = pObj->field_8c;
    params.m_hObjRec = pRec;
    params.m_hObjId = id;
    params.field_40 = 3.0f;
    sub_0271250(pNpc, &params);
    return true;
}

// @func 0x002711d0
// No callers or table references; the same code as 0x271150.
bool AvoidSkill::sub_02711d0(Unk_Npc* pNpc)
{
    NdLocatableObject* pObj = FindAvoidObject(pNpc);
    if (pObj == NULL)
        return false;
    BehaviorAvoid::Params params;
    // Q14: the object's handle (record, id) is read whole before it is stored, as in the original.
    Unk_ProcessHandleRec* pRec = pObj->m_pHandle;
    U32 id = pObj->field_8c;
    params.m_hObjRec = pRec;
    params.m_hObjId = id;
    params.field_40 = 3.0f;
    sub_0271250(pNpc, &params);
    return true;
}

// @func 0x00271250
// Give a running BehaviorAvoid child of the NPC's root behaviour the new parameters; otherwise
// replace the child with a new BehaviorAvoid.  `this` is unused.
void AvoidSkill::sub_0271250(Unk_Npc* pNpc, const BehaviorAvoid::Params* pParams)
{
    Behavior* pChild = Unk_NpcBehavior(pNpc)->m_pChildBehavior;
    if (!pChild || !sub_0bebb00(pChild->field_18, kBehaviorAvoidTypeId) ||
        pChild->m_status == Behavior::kStatusFailed || pChild->m_status == Behavior::kStatusCompleted) {
        Unk_NpcBehavior(pNpc)->sub_010df00(pNpc);
        BehaviorAvoid* pNew = new BehaviorAvoid(pParams);
        Unk_NpcBehavior(pNpc)->ChangeChildBehavior(pNpc, pNew);
    } else {
        ((BehaviorAvoid*)pChild)->m_params = *pParams;
    }
}

// @func 0x00271350
// The state's create function (registered with g_1588340).
static Unk_SkillState* CreateAvoidState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_AvoidState(pDesc);
}

// @func 0x00271390 sym=_ZN10AvoidSkillD2Ev
AvoidSkill::~AvoidSkill()
{
}

// @func 0x002713b0 sym=_ZN10AvoidSkillD0Ev

// @func 0x002713e0
void AvoidSkill::vf_48(Unk_Npc* pNpc)
{
    field_80 = 1;
}

// @func 0x002713f0 sym=_ZN14Unk_AvoidStateD2Ev
Unk_AvoidState::~Unk_AvoidState()
{
}

// @func 0x00271400 sym=_ZN14Unk_AvoidStateD0Ev

// @func 0x00271410
void Unk_AvoidState::OnEnter()
{
}

// @func 0x00271420
void Unk_AvoidState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_NpcBehavior(pNpc)->DestroyChildBehavior(pNpc);
    sub_0869fc0(Unk_NpcAsCharacter(pNpc), 4.0f);
}

// @func 0x00271460
// Update: keep avoiding the nearest object (radius 3); false once there is none.
bool Unk_AvoidState::Eval()
{
    Unk_Npc* pNpc = GetNpc();
    NdLocatableObject* pObj = Self()->FindAvoidObject(pNpc);
    if (pObj == NULL)
        return false;
    BehaviorAvoid::Params params;
    // Q14: the object's handle (record, id) is read whole before it is stored, as in the original.
    Unk_ProcessHandleRec* pRec = pObj->m_pHandle;
    U32 id = pObj->field_8c;
    params.m_hObjRec = pRec;
    params.m_hObjId = id;
    params.field_40 = 3.0f;
    Self()->sub_0271250(pNpc, &params);
    return true;
}

// @func 0x002714e0
void Unk_AvoidState::vf_38()
{
}

// @func 0x002714f0
void Unk_AvoidState::vf_40()
{
}

// Static data (0x1588330): four integers set by the initialiser [V]; no readers in this TU (the
// same values as close-in-skill.cpp's g_15883e0).  Type UNRESOLVED.
struct Unk_AvoidTimes
{
    I32 a, b, c, d;
    Unk_AvoidTimes(I32 a_, I32 b_, I32 c_, I32 d_) : a(a_), b(b_), c(c_), d(d_) {}
};
static Unk_AvoidTimes g_1588330(0, 150, 300, 300);
Unk_SkillStateDesc g_1588340(CreateAvoidState, "Avoid", 3);

// @func 0x00271500 sym=_GLOBAL__sub_I_avoid_skill.cpp
// Static initialiser of the two objects above.
