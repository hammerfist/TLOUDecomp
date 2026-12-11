// t1ps4/src/game/ai/skill/charge-skill.cpp (TU 291, 0x262db0..0x263757, 24 functions).
// Reconstruction by o55-gai-4.  Path from the assert string in MoveTo (0x263549).
//
// ChargeSkill (vtable 0x14996e8, address point 0x14996f8; base Unk_Skill, unk/game-skill.h): the
// NPC charges its current target entity.  It may run while the target is inside the NPC's zone
// and the NPC holds (or may take) role 9 of the coordinator at Npc +0xec0 (combat coordinator
// [I], unk/ai-coordinator.h).  One state, "Charge" (vtable 0x14997b8, address point 0x14997c8,
// descriptor g_1587f50), whose MoveTo starts a move-to behaviour to the target's position.
//
// Names with image evidence: ChargeSkill (name passed to the base constructor 0x253780),
// Charge (state name), MoveTo (assert function name, expression 'pTargetEntity', line 0xd2).
// The state class name is a placeholder.  The skill slot layout is the same as
// close-in-skill.cpp's and lead-skill.cpp's, except slot +0x50 (see sub_0263350).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"          // Process, Clock, Unk_ProcessFromHandle
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_InvRotate
#include "unk/simd-vec.h"
#include "unk/game-object.h"      // Character, NdLocatableObject
#include "unk/behavior.h"         // Behavior, Unk_Npc, Unk_NpcAsCharacter
#include "unk/behavior-params.h"  // BehaviorMoveTo
#include "unk/game-ai.h"          // target entity, GetCombatParams, look/aim modes, npc.cpp helpers
#include "unk/ai-coordinator.h"   // Coordinator
#include "unk/region.h"           // Unk_Zone, sub_0860500
#include "unk/nav.h"              // Unk_NavControl
#include "unk/game-skill.h"       // Unk_Skill, Unk_SkillState, Unk_SkillStateDesc

#define CHARGE_SKILL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/charge-skill.cpp"
#define NPC_H ".\\game/ai/agent/npc.h"

void* operator new(size_t size);   // 0xc81010

// ---------------------------------------------------------------------------
// NPC members used here [V offsets].
// ---------------------------------------------------------------------------
static inline BoundFrame& Unk_NpcFrame(Unk_Npc* pNpc)   // +0xd0
{
    return Unk_NpcAsCharacter(pNpc)->m_boundFrame;
}
static inline I32 Unk_NpcClockFrame(Unk_Npc* pNpc)   // +0xb0 clock, +0x10 frame
{
    return Unk_NpcAsProcess(pNpc)->field_b0->m_frame;
}
static inline Coordinator* Unk_NpcCoordinator(Unk_Npc* pNpc)   // +0xec0 [V] (role 9 used here)
{
    return *(Coordinator**)((U8*)pNpc + 0xec0);
}
static inline Behavior* Unk_NpcBehavior(Unk_Npc* pNpc)   // +0xf00 the root behaviour [V]
{
    return *(Behavior**)((U8*)pNpc + 0xf00);
}
static inline U8* Unk_NpcF18(Unk_Npc* pNpc)   // +0xf18 [V] object with an I32 at +0x840
{
    return *(U8**)((U8*)pNpc + 0xf18);
}
static inline I32 Unk_NpcFac(Unk_Npc* pNpc)   // +0xfac [V] a clock frame stamp [I]
{
    return *(I32*)((U8*)pNpc + 0xfac);
}
static inline void* Unk_Npc1000(Unk_Npc* pNpc)   // +0x1000 [V] tested against NULL; role UNRESOLVED
{
    return *(void**)((U8*)pNpc + 0x1000);
}

// Target position: sub_020b6c0 of sub_020cc60's value (an inline helper in the original [I]: the
// temporary shares its stack slot with later locals).
static inline Unk_Vec4 Unk_EntityPos(const Unk_AiEntity* pEntity)
{
    return sub_020b6c0(pEntity, sub_020cc60(pEntity));
}

template <typename Fn>
static inline Fn Unk_Slot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}

// ---------------------------------------------------------------------------

class ChargeSkill : public Unk_Skill
{
public:
    ChargeSkill();
    virtual ~ChargeSkill();
    virtual bool Think(Unk_Npc* pNpc);
    virtual bool vf_30(Unk_Npc* pNpc);
    virtual void OnEnter(Unk_Npc* pNpc);
    virtual void OnExit(Unk_Npc* pNpc);
    virtual void vf_48(Unk_Npc* pNpc);
    virtual U32  vf_70();
    virtual const char* GetStateName();
    virtual void vf_80();

    bool sub_0262e10(Unk_Npc* pNpc);
    void sub_02632a0();
    void sub_0263350(Unk_Npc* pNpc, void* pEvent);

    U8 m_flag : 1;   // +0x7f bit 0 (the base's tail padding) [V] set by vf_48, cleared by OnExit
};

class Unk_ChargeState : public Unk_SkillState
{
public:
    Unk_ChargeState(const Unk_SkillStateDesc* pDesc) : Unk_SkillState(pDesc) {}
    virtual ~Unk_ChargeState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool Eval();
    virtual void vf_38();
    virtual void vf_40();
    virtual void MoveTo();   // +0x48
};

extern Unk_SkillStateDesc g_1587f50;   // Charge


// @func 0x00262db0 sym=_ZN11ChargeSkillC2Ev
// Caller sub_0275ab0.
ChargeSkill::ChargeSkill() : Unk_Skill("ChargeSkill")
{
    m_flag = 0;
}

// @func 0x00262de0
const char* ChargeSkill::GetStateName()
{
    const char* name = m_fsm.m_pState ? ((const Unk_SkillStateDesc*)m_fsm.m_pState->field_10)->m_name : NULL;
    return name ? name : "<no state>";
}

// @func 0x00262e10
// May the NPC charge its target: it has one, Npc +0x1000 is NULL and the target lies in the NPC's
// zone (radius 0.5).  With combat params +0x17 set: true within 1500 frames (5 s) of the stamp
// +0xfac, or when the target's stamp sub_020b3c0(-1) is less than 3 s old and its stamp
// sub_020ca10(-1) less than 600 frames old.  Otherwise false when Character::vf_740 or
// sub_00b74e0 holds, or when the target's +0x78 stamp is at most 149 frames old and its
// sub_020b3c0(-1) stamp more than 900; else whether the NPC holds role 9 of the coordinator
// (false without one).  `this` is unused.
bool ChargeSkill::sub_0262e10(Unk_Npc* pNpc)
{
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    Unk_AiEntity* pTarget = sub_009c740(pChar);
    if (pTarget == NULL || Unk_Npc1000(pNpc) != NULL)
        return false;
    Unk_Vec4 targetPos = Unk_EntityPos(pTarget);
    bool result = false;
    if (sub_0860500(sub_00b8630(pChar), &targetPos, NULL, 0.5f)) {
        if (GetCombatParams(pChar)->field_17) {
            result = true;
            if (Unk_NpcClockFrame(pNpc) - Unk_NpcFac(pNpc) < 1500)
                return result;
            if ((float)sub_020c9f0(pTarget, sub_020b3c0(pTarget, -1)).m_value / 300.0f < 3.0f &&
                sub_020c9f0(pTarget, sub_020ca10(pTarget, -1)).m_value < 600)
                return result;
        }
        if (pChar->vf_740() || sub_00b74e0(pChar))
            return false;
        if (sub_020c9f0(pTarget, pTarget->field_78).m_value <= 0x95 &&
            sub_020c9f0(pTarget, sub_020b3c0(pTarget, -1)).m_value > 0x384)
            return false;
        Coordinator* pCoord = Unk_NpcCoordinator(pNpc);
        if (pCoord == NULL)
            return false;
        return pCoord->sub_01e2480(pChar, 9);
    }
    return result;
}

// @func 0x00262fc0
// Can enter: the target exists, and (combat params +0x17 within 1500 frames of +0xfac) or: both
// target handles (+0x38, +0x10) resolve, the target is within 10 m (horizontally) of the +0x10
// process, unless vf_740 or combat params +0x17 hold; then role 9 of the coordinator: released
// when sub_0262e10 fails, assigned when vf_70 allows it.
bool ChargeSkill::Think(Unk_Npc* pNpc)
{
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    Unk_AiEntity* pTarget = sub_009c740(pChar);
    if (pTarget == NULL)
        return false;
    if (GetCombatParams(pChar)->field_17 && Unk_NpcClockFrame(pNpc) - Unk_NpcFac(pNpc) < 1500)
        return true;
    if (Unk_ProcessFromHandle(pTarget->field_38.m_pRec, pTarget->field_38.m_id) == NULL)
        return false;
    Unk_Vec4 targetPos = sub_020cc60(pTarget);
    Process* pProc = Unk_ProcessFromHandle(pTarget->field_10.m_pRec, pTarget->field_10.m_id);
    // No NULL check on pProc in the original.
    __m128 d = _mm_sub_ps(targetPos.m, static_cast<NdLocatableObject*>(pProc)->m_boundFrame.GetLocatorWs().m_pos.m);
    d = _mm_mul_ps(d, d);
    float distSq = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d)));
    if (distSq > 100.0f && !pChar->vf_740() && !GetCombatParams(pChar)->field_17)
        return false;
    Coordinator* pCoord = Unk_NpcCoordinator(pNpc);
    if (pCoord == NULL)
        return false;
    if (!sub_0262e10(pNpc)) {
        pCoord->sub_01e3100(pChar, 9);
        return false;
    }
    I32 minAge = (I32)0xc0000000;
    if (pCoord->vf_70(pChar, 9, &minAge) == 1) {
        pCoord->sub_01e3080(pChar, 9);
        return true;
    }
    return false;
}

// @func 0x00263200
void ChargeSkill::OnEnter(Unk_Npc* pNpc)
{
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    sub_08681a0(pChar)->field_38 = 0;
    sub_00c0e20(pChar);
    // npc.h GetConfiguration (assert line 0x303), inlined.
    RECON_ASSERT(*(U8**)((U8*)pNpc + 0xf30), "m_pConfiguration", NPC_H, "GetConfiguration", 0x303);
    **(U8**)((U8*)pNpc + 0xf30) |= 4;
    *(I32*)(Unk_NpcF18(pNpc) + 0x840) = 2;
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587f50, NULL, 0);
}

// @func 0x002632a0
// No callers or table references.
void ChargeSkill::sub_02632a0()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587f50, NULL, 0);
}

// @func 0x002632c0
bool ChargeSkill::vf_30(Unk_Npc* pNpc)
{
    if (m_flag)
        return false;
    if (!sub_0262e10(pNpc))
        return false;
    return sub_0253a80();
}

// @func 0x002632f0
void ChargeSkill::vf_48(Unk_Npc* pNpc)
{
    m_flag = 1;
}

// @func 0x00263300
void ChargeSkill::OnExit(Unk_Npc* pNpc)
{
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    sub_08681a0(pChar)->field_38 = 0;
    sub_00c0e30(pChar);
    m_flag = 0;
    if (Coordinator* pCoord = Unk_NpcCoordinator(pNpc))
        pCoord->sub_01e3170(pChar, 9);
}

// @func 0x00263350
// Vtable slot +0x50 of ChargeSkill [V relocation 0x1499748]: pass an event to the NPC's current
// child behaviour (Behavior::vf_20) and then to the current state (slot +0x38 with the NPC, the
// skill and the event).  UNRESOLVED: unk/game-skill.h declares Unk_Skill::vf_50 and
// Unk_SkillState::vf_38 without parameters (their base bodies are empty), so this is written as
// a non-virtual member and the state slot is called through the vtable; giving both slots these
// parameters in the shared header is proposed to its owner.
void ChargeSkill::sub_0263350(Unk_Npc* pNpc, void* pEvent)
{
    if (Behavior* pChild = Unk_NpcBehavior(pNpc)->m_pChildBehavior)
        pChild->vf_20((Unk_BehaviorRunner*)(void*)pNpc, pEvent);
    if (Unk_FsmState* pState = m_fsm.m_pState) {
        typedef void (*EventFn)(Unk_FsmState*, Unk_Npc*, ChargeSkill*, void*);
        Unk_Slot<EventFn>(pState, 0x38)(pState, pNpc, this, pEvent);
    }
}

// @func 0x002633b0
void ChargeSkill::vf_80()
{
}

// @func 0x002633c0
// The state's create function (registered with g_1587f50).
static Unk_SkillState* CreateChargeState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_ChargeState(pDesc);
}

// @func 0x00263400 sym=_ZN11ChargeSkillD2Ev
ChargeSkill::~ChargeSkill()
{
}

// @func 0x00263420 sym=_ZN11ChargeSkillD0Ev

// @func 0x00263450
U32 ChargeSkill::vf_70()
{
    return 0xa0;
}

// @func 0x00263460 sym=_ZN15Unk_ChargeStateD2Ev
Unk_ChargeState::~Unk_ChargeState()
{
}

// @func 0x00263470 sym=_ZN15Unk_ChargeStateD0Ev

// @func 0x00263480
void Unk_ChargeState::OnEnter()
{
    MoveTo();
}

// @func 0x00263490
void Unk_ChargeState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_NpcBehavior(pNpc)->DestroyChildBehavior(pNpc);
}

// @func 0x002634b0
// While the target is visible (flags 0x100 [I]), move again; true when moving.
bool Unk_ChargeState::Eval()
{
    Unk_AiEntity* pTarget = sub_009c740(Unk_NpcAsCharacter(GetNpc()));
    if (pTarget == NULL)
        return false;
    if (!(Unk_AiEntityFlags(pTarget) & 0x100))
        return false;
    MoveTo();
    return true;
}

// @func 0x002634f0
void Unk_ChargeState::vf_38()
{
}

// @func 0x00263500
void Unk_ChargeState::vf_40()
{
}

// @func 0x00263510
// Name: MoveTo [string-evidence: assert function name].  Replace the child behaviour with a
// move-to behaviour to the target's position (NPC parent space).  Move mode 2, or 0 after
// sub_086a1d0(4, -1) when combat params +0x17 is set and +0x18 clear.
void Unk_ChargeState::MoveTo()
{
    Unk_Npc* pNpc = GetNpc();
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    Unk_AiEntity* pTargetEntity = sub_009c740(pChar);
    RECON_ASSERT(pTargetEntity, "pTargetEntity", CHARGE_SKILL_FILE, "MoveTo", 0xd2);
    Unk_Vec4 targetPos = Unk_EntityPos(pTargetEntity);
    BehaviorMoveTo::Params params(0);
    const Locator* pSpace = Unk_NpcFrame(pNpc).GetParentSpace();
    params.m_pos.m = UnkQ_InvRotate(pSpace->m_rot.m, _mm_sub_ps(targetPos.m, pSpace->m_pos.m));
    params.field_94 = 0;
    if (GetCombatParams(pChar)->field_17 && !GetCombatParams(pChar)->field_18) {
        sub_086a1d0(pChar, 4, -1);
        params.field_4c = 0;
    } else {
        params.field_4c = 2;
    }
    params.field_48 = -1.0f;
    params.field_44 = -1.0f;
    params.m_lookAim = Unk_LookAimMode_1494eb0();
    Unk_NpcBehavior(pNpc)->sub_010df00(pNpc);
    BehaviorMoveTo* pBehavior = new BehaviorMoveTo(&params);
    Unk_NpcBehavior(pNpc)->ChangeChildBehavior(pNpc, pBehavior);
}

// Static data (0x1587f40): four integers set by the initialiser [V]; no readers in this TU (the
// same values as close-in-skill.cpp's g_15883e0).  Type UNRESOLVED.
struct Unk_ChargeTimes
{
    I32 a, b, c, d;
    Unk_ChargeTimes(I32 a_, I32 b_, I32 c_, I32 d_) : a(a_), b(b_), c(c_), d(d_) {}
};
static Unk_ChargeTimes g_1587f40(0, 150, 300, 300);
Unk_SkillStateDesc g_1587f50(CreateChargeState, "Charge", 3);

// @func 0x00263710 sym=_GLOBAL__sub_I_charge_skill.cpp
// Static initialiser of the two objects above.
