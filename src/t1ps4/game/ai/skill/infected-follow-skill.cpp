// t1ps4/src/game/ai/skill/infected-follow-skill.cpp (TU 287, 0x2577f0..0x25836b, 31 functions).
// Reconstruction by o55-gai-6.  Path from the assert string in GetLeaderPosPs (0x257c03).
//
// InfectedFollowSkill (vtable 0x14988e8, address point 0x14988f8, 24 slots; base Unk_Skill,
// unk/game-skill.h): an infected NPC without a live target follows a "leader", the first other
// NPC (NPC manager order) that is not dead (Character slot +0x6c0), not an enemy faction, passes
// slot +0xc38, lies within the infected params' squared distance (+0xac) and has a target entity
// without bit 3 of +0x1fe.  Two states (7-slot vtables: the state base's slots +0x38/+0x40 are
// absent here):
//   FollowLeader (vtable 0x14989b8, address point 0x14989c8, descriptor g_1587bc0): a
//     BehaviorMoveTo to the leader's position, retargeted when the leader is more than 2 away.
//   Listen (vtable 0x1498a00, address point 0x1498a10, descriptor g_1587bd8): a
//     BehaviorInfectedListen, at the point of the last event 0xc64ea670 when one was received.
//
// Names with image evidence: InfectedFollowSkill (name passed to the base constructor 0x253780),
// FollowLeader and Listen (state names), GetLeaderPosPs (assert function name, expression
// 'pOutPosPs').  FindLeader is a placeholder description, not a name: the member stays
// sub_0257850.  The state class names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"          // Process, Unk_Event, g_17697c0
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_Rotate, UnkQ_InvRotate
#include "unk/simd-vec.h"
#include "unk/game-object.h"      // Character, g_1645f10
#include "unk/gamelib-script.h"   // sub_0bebb00
#include "unk/behavior.h"         // Behavior, Unk_Npc, Unk_NpcAsCharacter
#include "unk/behavior-params.h"  // BehaviorMoveTo, BehaviorInfectedListen
#include "unk/game-ai.h"          // NPC manager access, sub_009c740, infected.cpp helpers, look/aim modes
#include "unk/ai-controller.h"    // Unk_NavCharacter, sub_08682a0, sub_086a250
#include "unk/game-skill.h"       // Unk_Skill, Unk_SkillState, Unk_SkillStateDesc

#define INFECTED_FOLLOW_SKILL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/infected-follow-skill.cpp"
#define NPC_H ".\\game/ai/agent/npc.h"

void* operator new(size_t size);   // 0xc81010

// ---------------------------------------------------------------------------
// NPC members used here [V offsets].
// ---------------------------------------------------------------------------
static inline Unk_NavCharacter* Unk_NpcAsNav(Unk_Npc* pNpc) { return (Unk_NavCharacter*)(void*)pNpc; }
static inline Behavior* Unk_NpcBehavior(Unk_Npc* pNpc)   // +0xf00 the root behaviour [V]
{
    return *(Behavior**)((U8*)pNpc + 0xf00);
}
static inline U8* Unk_NpcF18(Unk_Npc* pNpc)   // +0xf18 [V] object with an I32 at +0x840
{
    return *(U8**)((U8*)pNpc + 0xf18);
}
// Byte +0x1fe of a target entity; bit 3 tested here (meaning UNRESOLVED). [V 0x25788c]
static inline U8 Unk_EntityFlags1fe(const Unk_AiEntity* pEntity)
{
    return *((const U8*)pEntity + 0x1fe);
}

template <typename Fn>
static inline Fn Unk_Slot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}

static const U32 kBehaviorMoveToTypeId = 0xba209099;           // BehaviorMoveTo
static const U32 kBehaviorInfectedListenTypeId = 0x21aed58;    // BehaviorInfectedListen
static const I32 kListenStateId = (I32)0xe5fee850;             // descriptor +0x10 of the Listen state [I]
static const StringId32 kEventListenAt = 0xc64ea670;           // event carrying a point (param 0)

// ---------------------------------------------------------------------------

class InfectedFollowSkill : public Unk_Skill
{
public:
    InfectedFollowSkill();
    virtual ~InfectedFollowSkill();
    virtual bool Think(Unk_Npc* pNpc);
    virtual bool vf_30(Unk_Npc* pNpc);
    virtual void OnEnter(Unk_Npc* pNpc);
    virtual void OnExit(Unk_Npc* pNpc);
    virtual void vf_48(Unk_Npc* pNpc);
    virtual void vf_50(Unk_Npc* pNpc, Unk_Event* pEvent);
    virtual bool vf_58();
    virtual const char* GetStateName();
    virtual void vf_80();
    virtual int32_t vf_b8(void* a1, void* a2, void* a3, void* a4);

    Character* sub_0257850();
    bool GetLeaderPosPs(Unk_Vec4* pOutPosPs);
    void sub_0257af0();
    void sub_0257ce0();
    float sub_0257c90(void* a1, U32 a2);   // vtable slot +0x90 (see the function)

    Unk_SMathVec4 field_80;      // +0x80 [V] point of the last event 0xc64ea670
    U8            m_stop : 1;    // +0x90 bit 0 [V] set by vf_48, cleared by OnEnter [I name]
    U8            m_hasPoint : 1;// +0x90 bit 1 [V] field_80 is valid; cleared by Listen's OnExit [I name]
};

class Unk_FollowLeaderState : public Unk_SkillState
{
public:
    Unk_FollowLeaderState(const Unk_SkillStateDesc* pDesc) : Unk_SkillState(pDesc) {}
    virtual ~Unk_FollowLeaderState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool Eval();
    InfectedFollowSkill* Self() const { return (InfectedFollowSkill*)m_pOwner; }
};

class Unk_ListenState : public Unk_SkillState
{
public:
    Unk_ListenState(const Unk_SkillStateDesc* pDesc) : Unk_SkillState(pDesc) {}
    virtual ~Unk_ListenState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool Eval();
    InfectedFollowSkill* Self() const { return (InfectedFollowSkill*)m_pOwner; }
};

extern Unk_SkillStateDesc g_1587bc0;   // FollowLeader
extern Unk_SkillStateDesc g_1587bd8;   // Listen


// @func 0x002577f0 sym=_ZN19InfectedFollowSkillC2Ev
// Caller sub_0275ab0.
InfectedFollowSkill::InfectedFollowSkill() : Unk_Skill("InfectedFollowSkill")
{
    m_stop = 0;
    m_hasPoint = 0;
}

// @func 0x00257830
// Can run while there is a leader.
bool InfectedFollowSkill::Think(Unk_Npc* pNpc)
{
    return sub_0257850() != NULL;
}

// @func 0x00257850
// The leader to follow, or NULL.  None when the NPC fails its slot +0xc40 or has a target entity
// without bit 3 of +0x1fe.  Otherwise the first NPC of the manager that is not dead (slot +0x6c0),
// is no enemy of the NPC's faction (g_1645f10), passes slot +0xc38, lies within
// sub_0133640(npc)->field_ac (squared distance, world positions) and has a target entity without
// bit 3 of +0x1fe.  The NPC itself is not skipped explicitly.
Character* InfectedFollowSkill::sub_0257850()
{
    Character* pNpc = Unk_NpcAsCharacter(m_pOwner);
    if (!Unk_Slot<bool (*)(Character*)>(pNpc, 0xc40)(pNpc))
        return NULL;
    if (Unk_AiEntity* pTarget = sub_009c740(pNpc)) {
        if (!(Unk_EntityFlags1fe(pTarget) & 8))
            return NULL;
    }
    float maxDistSq = sub_0133640(pNpc)->field_ac;
    __m128 pos = pNpc->m_boundFrame.GetLocatorWs().m_pos.m;
    U8 faction = pNpc->field_178;
    Unk_NpcManagerAccess access;
    U32 count = access.m_pMgr->m_numNpc;
    for (U32 i = 0; i < count; i++) {
        Character* pOther = static_cast<Character*>(sub_00c9250(access.m_pMgr, i));
        if (pOther == NULL)
            continue;
        if (Unk_Slot<bool (*)(Character*)>(pOther, 0x6c0)(pOther))
            continue;
        if (g_1645f10.sub_07ce550(pOther->field_178, faction))
            continue;
        if (!Unk_Slot<bool (*)(Character*)>(pOther, 0xc38)(pOther))
            continue;
        __m128 d = _mm_sub_ps(pos, pOther->m_boundFrame.GetLocatorWs().m_pos.m);
        if (_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d))) > maxDistSq)
            continue;
        Unk_AiEntity* pTarget = sub_009c740(pOther);
        if (pTarget != NULL && !(Unk_EntityFlags1fe(pTarget) & 8))
            return pOther;
    }
    return NULL;
}

// @func 0x00257a30
void InfectedFollowSkill::OnEnter(Unk_Npc* pNpc)
{
    if (sub_08682a0(Unk_NpcAsNav(pNpc)) != 1)
        sub_086a250(Unk_NpcAsNav(pNpc), 1, 0xffffffff);
    *(I32*)(Unk_NpcF18(pNpc) + 0x840) = 2;
    // npc.h GetConfiguration (assert line 0x303), inlined.
    RECON_ASSERT(*(U8**)((U8*)pNpc + 0xf30), "m_pConfiguration", NPC_H, "GetConfiguration", 0x303);
    **(U8**)((U8*)pNpc + 0xf30) |= 4;
    // UNRESOLVED: NPC slot +0xe98, called with 0 (esi); role and parameter type unknown.
    Unk_Slot<void (*)(Unk_Npc*, U32)>(pNpc, 0xe98)(pNpc, 0);
    m_stop = 0;
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587bd8, NULL, 0);
}

// @func 0x00257af0
// No callers or table references.
void InfectedFollowSkill::sub_0257af0()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587bd8, NULL, 0);
}

// @func 0x00257b10
// Update: once vf_48 asked to stop, carry on only while in the Listen state.
bool InfectedFollowSkill::vf_30(Unk_Npc* pNpc)
{
    if (m_stop) {
        Unk_FsmState* pState = m_fsm.m_pState;
        if (pState == NULL)
            return false;
        if (((const Unk_SkillStateDesc*)pState->field_10)->field_10 != kListenStateId)
            return false;
    }
    return sub_0253a80();
}

// @func 0x00257b40
void InfectedFollowSkill::vf_48(Unk_Npc* pNpc)
{
    m_stop = 1;
}

// @func 0x00257b50
// Event 0xc64ea670: keep its first parameter (as a point) and listen there.
void InfectedFollowSkill::vf_50(Unk_Npc* pNpc, Unk_Event* pEvent)
{
    if (pEvent->m_message != kEventListenAt)
        return;
    const Unk_BoxedValue* pParam = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
    field_80 = Unk_AsBoxed(pParam)->GetAsPoint();
    m_hasPoint = 1;
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587bd8, NULL, 0);
}

// @func 0x00257bc0
void InfectedFollowSkill::OnExit(Unk_Npc* pNpc)
{
}

// @func 0x00257bd0
int32_t InfectedFollowSkill::vf_b8(void* a1, void* a2, void* a3, void* a4)
{
    return -1;
}

// @func 0x00257be0
// Name: GetLeaderPosPs [string-evidence: assert function name, expression 'pOutPosPs', line
// 0xae].  The leader's position in its own parent space (BoundFrame m_loc).  No callers.
bool InfectedFollowSkill::GetLeaderPosPs(Unk_Vec4* pOutPosPs)
{
    RECON_ASSERT(pOutPosPs, "pOutPosPs", INFECTED_FOLLOW_SKILL_FILE, "GetLeaderPosPs", 0xae);
    Character* pLeader = sub_0257850();
    if (pLeader == NULL)
        return false;
    *pOutPosPs = pLeader->m_boundFrame.m_loc.m_pos;
    return true;
}

// @func 0x00257c50
const char* InfectedFollowSkill::GetStateName()
{
    const char* name = m_fsm.m_pState ? ((const Unk_SkillStateDesc*)m_fsm.m_pState->field_10)->m_name : NULL;
    return name ? name : "<no-state>";
}

// @func 0x00257c80
void InfectedFollowSkill::vf_80()
{
}

// @func 0x00257c90
// Vtable slot +0x90 [V relocation 0x1498988]: sub_0135d10(owner, a2), a float.  UNRESOLVED:
// unk/game-skill.h declares the slot as `float vf_90()` (lead-skill.cpp and close-in-skill.cpp
// override it that way), but this body reads edx, so the slot takes (rsi, edx); rsi is unused
// and its type unknown.  Written as a non-virtual member (as charge-skill.cpp does for +0x50).
float InfectedFollowSkill::sub_0257c90(void* a1, U32 a2)
{
    return sub_0135d10(Unk_NpcAsCharacter(m_pOwner), a2);
}

// @func 0x00257ca0
// The FollowLeader state's create function (registered with g_1587bc0).
static Unk_SkillState* CreateFollowLeaderState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_FollowLeaderState(pDesc);
}

// @func 0x00257ce0
// No callers or table references.
void InfectedFollowSkill::sub_0257ce0()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587bc0, NULL, 0);
}

// @func 0x00257d00
// The Listen state's create function (registered with g_1587bd8).
static Unk_SkillState* CreateListenState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_ListenState(pDesc);
}

// @func 0x00257d40 sym=_ZN19InfectedFollowSkillD2Ev
InfectedFollowSkill::~InfectedFollowSkill()
{
}

// @func 0x00257d60 sym=_ZN19InfectedFollowSkillD0Ev

// @func 0x00257d90
bool InfectedFollowSkill::vf_58()
{
    return false;
}

// @func 0x00257da0 sym=_ZN21Unk_FollowLeaderStateD2Ev
Unk_FollowLeaderState::~Unk_FollowLeaderState()
{
}

// @func 0x00257db0 sym=_ZN21Unk_FollowLeaderStateD0Ev

// @func 0x00257dc0
// Move to the leader: its position is taken to world space through the NPC's parent space,
// adjusted by sub_0137bf0 (2, 4) when that succeeds and brought back, then a BehaviorMoveTo
// (move mode 1, no stop distance, field_98 1, look/aim mode vt 0x1494ef8) replaces the child.
void Unk_FollowLeaderState::OnEnter()
{
    Unk_Npc* pNpc = GetNpc();
    Character* pLeader = Self()->sub_0257850();
    if (pLeader == NULL)
        return;
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    Unk_Vec4 posPs = pLeader->m_boundFrame.m_loc.m_pos;
    const Locator* pSpace = pChar->m_boundFrame.GetParentSpace();
    Unk_Vec4 posWs = _mm_add_ps(UnkQ_Rotate(pSpace->m_rot.m, posPs.m), pSpace->m_pos.m);
    if (sub_0137bf0(pChar, &posWs, &posWs, 2.0f, 4.0f)) {
        pSpace = pChar->m_boundFrame.GetParentSpace();
        posPs = UnkQ_InvRotate(pSpace->m_rot.m, _mm_sub_ps(posWs.m, pSpace->m_pos.m));
    }
    Unk_NpcBehavior(pNpc)->sub_010df00(pNpc);
    BehaviorMoveTo::Params params(0);
    params.m_pos = posPs;
    params.field_44 = -1.0f;
    params.field_4c = 1;
    params.field_9c = 1.0f;
    params.field_98 = 1;
    params.m_lookAim = Unk_LookAimMode_1494ef8();
    BehaviorMoveTo* pBehavior = new BehaviorMoveTo(&params);
    Unk_NpcBehavior(pNpc)->ChangeChildBehavior(pNpc, pBehavior);
}

// @func 0x00257ff0
void Unk_FollowLeaderState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    // UNRESOLVED: NPC +0x610 -> +0x08 -> +0xa0 object, slot +0xc8 called without arguments.
    void* pObj = *(void**)(*(U8**)(*(U8**)((U8*)pNpc + 0x610) + 8) + 0xa0);
    Unk_Slot<void (*)(void*)>(pObj, 0xc8)(pObj);
    Unk_NpcBehavior(pNpc)->DestroyChildBehavior(pNpc);
}

// @func 0x00258030
// Update.  Requests 0x587a7479 (sub_0132e00, argument 0x857fd497) while the object of NPC slot
// +0x370 fails its slot +0xd8.  Without a BehaviorMoveTo child: stop (vf_48).  When it failed or
// completed: Listen.  Otherwise retarget it (mode 3) when the leader is more than 2 from its
// target.  Always true.
bool Unk_FollowLeaderState::Eval()
{
    InfectedFollowSkill* pSkill = Self();
    Unk_Npc* pNpc = pSkill->m_pOwner;
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    void* pObj = Unk_Slot<void* (*)(Character*)>(pChar, 0x370)(pChar);
    if (!Unk_Slot<bool (*)(void*)>(pObj, 0xd8)(pObj))
        sub_0132e00(0x587a7479, pChar, 0x857fd497);
    Behavior* pChild = Unk_NpcBehavior(pNpc)->m_pChildBehavior;
    if (pChild == NULL || !sub_0bebb00(pChild->field_18, kBehaviorMoveToTypeId)) {
        pSkill->vf_48(pNpc);
    } else if (pChild->m_status == Behavior::kStatusFailed || pChild->m_status == Behavior::kStatusCompleted) {
        pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587bd8, NULL, 0);
    } else if (Character* pLeader = pSkill->sub_0257850()) {
        Unk_Vec4 leaderPos = pLeader->m_boundFrame.m_loc.m_pos;
        BehaviorMoveTo* pMoveTo = (BehaviorMoveTo*)pChild;
        Unk_Vec4 targetPos = pMoveTo->sub_010c6f0(pNpc);
        __m128 d = _mm_sub_ps(leaderPos.m, targetPos.m);
        if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))) > 2.0f)
            pMoveTo->sub_010c9c0(pNpc, &leaderPos, 3);
    }
    return true;
}

// @func 0x002581a0 sym=_ZN15Unk_ListenStateD2Ev
Unk_ListenState::~Unk_ListenState()
{
}

// @func 0x002581b0 sym=_ZN15Unk_ListenStateD0Ev

// @func 0x002581c0
// Replace the child with a BehaviorInfectedListen at the skill's event point.
void Unk_ListenState::OnEnter()
{
    InfectedFollowSkill* pSkill = Self();
    BehaviorInfectedListen::Params params;
    Unk_Npc* pNpc = pSkill->m_pOwner;
    params.field_29 = pSkill->m_hasPoint;
    params.m_pos = pSkill->field_80;
    params.field_24 = 1;
    Unk_NpcBehavior(pNpc)->sub_010df00(pNpc);
    BehaviorInfectedListen* pBehavior = new BehaviorInfectedListen(&params);
    Unk_NpcBehavior(pNpc)->ChangeChildBehavior(pNpc, pBehavior);
}

// @func 0x00258250
void Unk_ListenState::OnExit()
{
    InfectedFollowSkill* pSkill = Self();
    Unk_Npc* pNpc = pSkill->m_pOwner;
    pSkill->m_hasPoint = 0;
    Unk_NpcBehavior(pNpc)->DestroyChildBehavior(pNpc);
}

// @func 0x00258270
// Update: once the listen behaviour is gone, failed or completed, follow a leader if there is
// one, else stop (vf_48).  Always true.
bool Unk_ListenState::Eval()
{
    InfectedFollowSkill* pSkill = Self();
    Unk_Npc* pNpc = pSkill->m_pOwner;
    Behavior* pChild = Unk_NpcBehavior(pNpc)->m_pChildBehavior;
    if (pChild == NULL || !sub_0bebb00(pChild->field_18, kBehaviorInfectedListenTypeId) ||
        pChild->m_status == Behavior::kStatusFailed || pChild->m_status == Behavior::kStatusCompleted) {
        if (pSkill->sub_0257850() != NULL)
            pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587bc0, NULL, 0);
        else
            pSkill->vf_48(pNpc);
    }
    return true;
}

// Static data (0x1587bb0): four integers set by the initialiser [V]; no readers in this TU (the
// same values as avoid-skill.cpp's g_1588330).  Type UNRESOLVED.
struct Unk_InfectedFollowTimes
{
    I32 a, b, c, d;
    Unk_InfectedFollowTimes(I32 a_, I32 b_, I32 c_, I32 d_) : a(a_), b(b_), c(c_), d(d_) {}
};
static Unk_InfectedFollowTimes g_1587bb0(0, 150, 300, 300);
Unk_SkillStateDesc g_1587bc0(CreateFollowLeaderState, "FollowLeader", 3);
Unk_SkillStateDesc g_1587bd8(CreateListenState, "Listen", 3);

// @func 0x00258300 sym=_GLOBAL__sub_I_infected_follow_skill.cpp
// Static initialiser of the three objects above.
