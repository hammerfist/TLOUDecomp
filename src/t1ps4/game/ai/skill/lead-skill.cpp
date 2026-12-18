// t1ps4/src/game/ai/skill/lead-skill.cpp (TU 294, 0x265df0..0x2666a9, 24 functions).
// Reconstruction by o55-gskill-1.  Path from the assert strings (Think, Eval).
//
// LeadSkill (vtable 0x1499bf0, address point 0x1499c00; base Unk_Skill, unk/game-skill.h): the
// NPC moves towards the position of its leader (the follow request at Npc +0xf88, requests.cpp)
// with a move-to behaviour, while the request names a leader whose DC settings (LookupPointer of
// the request's id) give the distances.  One state, "Lead" (vtable 0x1499cc0, descriptor
// g_1588038), whose Eval issues or retargets the move.
//
// Names with image evidence: LeadSkill (name passed to the base constructor), Lead (state name),
// Think and Eval (assert function names, 'pSettings').  Other names are placeholders.
// The skill slot layout is the same as close-in-skill.cpp's (CloseInSkill).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"         // Process, Unk_ProcessFromHandleNoMark
#include "unk/bound-frame.h"     // BoundFrame, Locator, UnkQ_InvRotate
#include "unk/simd-vec.h"
#include "unk/script.h"          // LookupPointer
#include "unk/game-object.h"     // Character, NdLocatableObject
#include "unk/behavior.h"        // Behavior, Unk_Npc, Unk_NpcAsCharacter
#include "unk/behavior-params.h" // BehaviorMoveTo
#include "unk/game-ai.h"         // sub_02387d0, look/aim modes, sub_00ac0f0, sub_0869fc0
#include "unk/ai-controller.h"   // Unk_NavCharacter, sub_0867170, sub_086a760, sub_08682a0
#include "unk/game-skill.h"      // Unk_Skill, Unk_SkillState, Unk_SkillStateDesc

#define LEAD_SKILL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/lead-skill.cpp"

void* operator new(size_t size);   // 0xc81010

// ---------------------------------------------------------------------------
// NPC members used here [V offsets].
// ---------------------------------------------------------------------------
static inline Unk_NavCharacter* Unk_NpcAsNav(Unk_Npc* pNpc) { return (Unk_NavCharacter*)(void*)pNpc; }
static inline BoundFrame& Unk_NpcFrame(Unk_Npc* pNpc)   // +0xd0
{
    return Unk_NpcAsCharacter(pNpc)->m_boundFrame;
}
static inline U64 Unk_NpcFlagsCd0(const Unk_Npc* pNpc)   // +0xcd0 [V] bit 56 tested
{
    return *(const U64*)((const U8*)pNpc + 0xcd0);
}
static inline Behavior* Unk_NpcBehavior(Unk_Npc* pNpc)   // +0xf00 the root behaviour [V]
{
    return *(Behavior**)((U8*)pNpc + 0xf00);
}
static inline const void* Unk_NpcRequestSlot(const Unk_Npc* pNpc)   // +0xf88 [V] (sub_02387d0)
{
    return *(const void* const*)((const U8*)pNpc + 0xf88);
}
static inline void* Unk_NpcControllers(Unk_Npc* pNpc)   // +0x610 [V]
{
    return *(void**)((U8*)pNpc + 0x610);
}
static inline __m128 Unk_NpcPosPs(const Unk_Npc* pNpc)   // +0x110 frame locator position, parent space
{
    return *(const __m128*)((const U8*)pNpc + 0x110);
}
static inline __m128 Unk_Npc3170(const Unk_Npc* pNpc)   // +0x3170 [V] a world position [I]
{
    return *(const __m128*)((const U8*)pNpc + 0x3170);
}

template <typename Fn>
static inline Fn Unk_Slot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}

// DC settings of a lead request (LookupPointer of the request's +0x08).  File-local: only this TU
// reads it.  Roles [I].
struct Unk_LeadSettings
{
    U32   field_00;
    float field_04;   // +0x04 [V] lead distance (compared squared)
    float field_08;   // +0x08 [V] second distance (move mode)
};

// ---------------------------------------------------------------------------

class LeadSkill : public Unk_Skill
{
public:
    LeadSkill();
    virtual ~LeadSkill();
    virtual bool Think(Unk_Npc* pNpc);
    virtual bool vf_30(Unk_Npc* pNpc);
    virtual void OnEnter(Unk_Npc* pNpc);
    virtual void OnExit(Unk_Npc* pNpc);
    virtual void vf_48(Unk_Npc* pNpc);
    virtual U32  vf_70();
    virtual const char* GetStateName();
    virtual void  vf_80();
    virtual float vf_90(Unk_Npc* pNpc, U32 key);

    bool     sub_0265e50(Unk_Npc* pNpc);
    Unk_Vec4 sub_0265f10(Unk_Npc* pNpc);
    void     sub_0266170();

    U8 m_flag : 1;   // +0x7f bit 0 (the base's tail padding) [V] set by vf_48, cleared by OnEnter / OnExit
};

class Unk_LeadState : public Unk_SkillState
{
public:
    Unk_LeadState(const Unk_SkillStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~Unk_LeadState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool Eval();
    virtual void vf_38();
    virtual void vf_40();

    U8 field_1c;   // +0x1c [V] cleared by OnEnter; object size 0x20 [V 0x266299]

    LeadSkill* GetSkill() const { return (LeadSkill*)m_pOwner; }
};

static Unk_SkillState* CreateLeadState(const Unk_SkillStateDesc* pDesc, void* pBuf);

// Static data (0x1588030): one integer set to 0 by the initialiser [V]; no readers in the
// image.  Type UNRESOLVED (written as a one-member struct so that it is initialised dynamically).
struct Unk_LeadStatic
{
    I32 m_value;
    Unk_LeadStatic(I32 v) : m_value(v) {}
};
static Unk_LeadStatic g_1588030(0);
Unk_SkillStateDesc g_1588038(CreateLeadState, "Lead", 3);   // Lead (initialiser 0x266680, see the end of the file)


// @func 0x00265df0 sym=_ZN9LeadSkillC2Ev
// Caller sub_0275ab0.
LeadSkill::LeadSkill() : Unk_Skill("LeadSkill")
{
    m_flag = 0;
}

// @func 0x00265e20
const char* LeadSkill::GetStateName()
{
    const char* name = m_fsm.m_pState ? ((const Unk_SkillStateDesc*)m_fsm.m_pState->field_10)->m_name : NULL;
    return name ? name : "<no state>";
}

// @func 0x00265e50
// True when the NPC has a request slot, flag bit 56 (+0xcd0) is set, the request (sub_02387d0)
// exists with its bit 0 (+0x50) set and its leader handle resolves to a live process.  `this` is
// unused.
bool LeadSkill::sub_0265e50(Unk_Npc* pNpc)
{
    const void* pSlot = Unk_NpcRequestSlot(pNpc);
    if (pSlot == NULL)
        return false;
    if (!((Unk_NpcFlagsCd0(pNpc) >> 56) & 1))
        return false;
    const Unk_02387d0* pReq = sub_02387d0(pSlot);
    if (pReq == NULL)
        return false;
    if (!(pReq->field_50 & 1))
        return false;
    return Unk_ProcessFromHandleNoMark(pReq->field_40, pReq->field_48) != NULL;
}

// @func 0x00265f10
// The lead target in the NPC's parent space: the position +0x3170 when flag bit 56 is set, else
// the leader's world position (its frame at +0xd0; no NULL check on the request or the leader).
// `this` is unused (callers pass no value).
Unk_Vec4 LeadSkill::sub_0265f10(Unk_Npc* pNpc)
{
    const Locator* pSpace;
    __m128 posWs;
    if (!((Unk_NpcFlagsCd0(pNpc) >> 56) & 1)) {
        const Unk_02387d0* pReq = sub_02387d0(Unk_NpcRequestSlot(pNpc));
        Process* pLeader = Unk_ProcessFromHandleNoMark(pReq->field_40, pReq->field_48);
        pSpace = Unk_NpcFrame(pNpc).GetParentSpace();
        posWs = static_cast<NdLocatableObject*>(pLeader)->m_boundFrame.GetLocatorWs().m_pos.m;
    } else {
        pSpace = Unk_NpcFrame(pNpc).GetParentSpace();
        posWs = Unk_Npc3170(pNpc);
    }
    Unk_Vec4 r;
    r.m = UnkQ_InvRotate(pSpace->m_rot.m, _mm_sub_ps(posWs, pSpace->m_pos.m));
    return r;
}

// @func 0x00266070
// Name: Think [string-evidence: assert function name, expression 'pSettings', line 0x52].
// Runs while the NPC has a leader and the lead target is farther (horizontally) than the
// settings' distance.
bool LeadSkill::Think(Unk_Npc* pNpc)
{
    if (!sub_0265e50(pNpc))
        return false;
    const Unk_LeadSettings* pSettings =
        (const Unk_LeadSettings*)LookupPointer(sub_02387d0(Unk_NpcRequestSlot(pNpc))->field_08);
    RECON_ASSERT(pSettings, "pSettings", LEAD_SKILL_FILE, "Think", 0x52);
    __m128 d = _mm_sub_ps(sub_0265f10(pNpc).m, Unk_NpcPosPs(pNpc));
    d = _mm_mul_ps(d, d);
    float distSq = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d)));
    return distSq > pSettings->field_04 * pSettings->field_04;
}

// @func 0x00266130
void LeadSkill::OnEnter(Unk_Npc* pNpc)
{
    m_flag = 0;
    sub_086a760(Unk_NpcAsNav(pNpc));
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1588038, NULL, 0);
}

// @func 0x00266170
// No callers or table references.
void LeadSkill::sub_0266170()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1588038, NULL, 0);
}

// @func 0x00266190
void LeadSkill::vf_48(Unk_Npc* pNpc)
{
    m_flag = 1;
}

// @func 0x002661a0
void LeadSkill::OnExit(Unk_Npc* pNpc)
{
    m_flag = 0;
}

// @func 0x002661b0
// Update: stop once vf_48 ran or the leader is gone; otherwise set the look/aim mode (priority 0)
// and run the state machine.  The plain mode (vt 0x1494f88) is used without a buddy look/aim
// component, or when sub_08682a0 is 1 and the NPC's slot +0x748 agrees; else the buddy mode.
bool LeadSkill::vf_30(Unk_Npc* pNpc)
{
    if (m_flag)
        return false;
    if (!sub_0265e50(pNpc))
        return false;
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    if (Unk_NpcBuddyLookAim(pChar) == NULL ||
        (sub_08682a0(Unk_NpcAsNav(pNpc)) == 1 && pChar->vf_748())) {
        // Q14: a lifetime-extended temporary keeps its own frame slot [V 0x266206]
        Unk_LookAimMode_1494f88&& mode = Unk_LookAimMode_1494f88();
        sub_00ac0f0(pChar, "", 0, "", &mode, 0, -1.0f);
    } else {
        Unk_BuddyLookAimMode mode;
        sub_00ac0f0(pChar, "", 0, "", &mode, 0, -1.0f);
    }
    return sub_0253a80();
}

// @func 0x00266280
void LeadSkill::vf_80()
{
}

// @func 0x00266290
// The state's create function (registered with g_1588038).
static Unk_SkillState* CreateLeadState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_LeadState(pDesc);
}

// @func 0x002662d0 sym=_ZN9LeadSkillD2Ev
LeadSkill::~LeadSkill()
{
}

// @func 0x002662f0 sym=_ZN9LeadSkillD0Ev

// @func 0x00266320
U32 LeadSkill::vf_70()
{
    return 0xa0;
}

// @func 0x00266330
float LeadSkill::vf_90(Unk_Npc* pNpc, U32 key)
{
    return 1.0f;
}

// @func 0x00266340 sym=_ZN13Unk_LeadStateD2Ev
Unk_LeadState::~Unk_LeadState()
{
}

// @func 0x00266350 sym=_ZN13Unk_LeadStateD0Ev

// @func 0x00266360
void Unk_LeadState::OnEnter()
{
    field_1c = 0;
}

// @func 0x00266370
void Unk_LeadState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_NpcBehavior(pNpc)->DestroyChildBehavior(pNpc);
}

// @func 0x00266390
// Name: Eval [string-evidence: assert function name, expression 'pSettings', line 0xa6].
// Within 0.25 (squared, horizontal) of the target, or when the current move-to child has failed
// or completed: sub_0869fc0(10).  Farther than max(settings +4, controller value 1): start a
// move-to behaviour to the target (or retarget the running one); the move mode is 1 when also
// farther than max(settings +8, controller value 0).  Otherwise, without a move-to child and
// when sub_0867170 is false: sub_0869fc0(10).  Always true.
bool Unk_LeadState::Eval()
{
    Unk_Npc* pNpc = GetNpc();
    const Unk_02387d0* pReq = sub_02387d0(Unk_NpcRequestSlot(pNpc));
    Unk_Vec4 target = GetSkill()->sub_0265f10(pNpc);
    __m128 d = _mm_sub_ps(target.m, Unk_NpcPosPs(pNpc));
    d = _mm_mul_ps(d, d);
    __m128 distSq = _mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d));

    Behavior* pChild = Unk_NpcBehavior(pNpc)->m_pChildBehavior;
    BehaviorMoveTo* pMoveTo = NULL;
    if (pChild && sub_0bebb00(pChild->field_18, 0xba209099))   // BehaviorMoveTo type id
        pMoveTo = (BehaviorMoveTo*)pChild;

    const Unk_LeadSettings* pSettings = (const Unk_LeadSettings*)LookupPointer(pReq->field_08);
    RECON_ASSERT(pSettings, "pSettings", LEAD_SKILL_FILE, "Eval", 0xa6);

    // UNRESOLVED: the object returned by slot +0x30 of the NPC's controllers and its slot +0x1c8
    // (two float results for arguments 1 and 0).
    void* pCtrl = Unk_Slot<void* (*)(void*)>(Unk_NpcControllers(pNpc), 0x30)(Unk_NpcControllers(pNpc));
    typedef float (*GetFloatFn)(void*, I32, I32);
    float ctrl1 = Unk_Slot<GetFloatFn>(pCtrl, 0x1c8)(pCtrl, 1, 0);
    float ctrl0 = Unk_Slot<GetFloatFn>(pCtrl, 0x1c8)(pCtrl, 0, 0);

    float dist2 = _mm_cvtss_f32(distSq);
    if (dist2 < 0.25f) {
        sub_0869fc0(Unk_NpcAsCharacter(pNpc), 10.0f);
        return true;
    }
    float far = pSettings->field_04;
    float near = pSettings->field_08;
    if (pMoveTo && (pMoveTo->m_status == Behavior::kStatusFailed || pMoveTo->m_status == Behavior::kStatusCompleted)) {
        sub_0869fc0(Unk_NpcAsCharacter(pNpc), 10.0f);
        return true;
    }
    float farDist = far > ctrl1 ? far : ctrl1;
    if (dist2 > farDist * farDist) {
        float nearDist = near > ctrl0 ? near : ctrl0;
        BehaviorMoveTo::Params params(0);
        params.m_pos = target;
        params.field_4c = dist2 > nearDist * nearDist;
        params.field_48 = -1.0f;
        params.field_44 = -1.0f;
        params.field_94 = 0;
        params.m_lookAim = Unk_LookAimMode_1494ef8();
        params.field_98 = 1;
        if (pMoveTo == NULL ||
            pMoveTo->m_status == Behavior::kStatusFailed || pMoveTo->m_status == Behavior::kStatusCompleted) {
            Unk_NpcBehavior(pNpc)->sub_010df00(pNpc);
            BehaviorMoveTo* pBehavior = new BehaviorMoveTo(&params);
            Unk_NpcBehavior(pNpc)->ChangeChildBehavior(pNpc, pBehavior);
        } else {
            pMoveTo->sub_010c9c0(pNpc, &params.m_pos, params.field_4c);
        }
    } else if (pMoveTo == NULL && !sub_0867170(Unk_NpcAsNav(pNpc))) {
        sub_0869fc0(Unk_NpcAsCharacter(pNpc), 10.0f);
    }
    return true;
}

// @func 0x00266660
void Unk_LeadState::vf_38()
{
}

// @func 0x00266670
void Unk_LeadState::vf_40()
{
}

// @func 0x00266680 sym=_GLOBAL__sub_I_lead_skill.cpp
// Static initialiser of g_1588030 and g_1588038 (defined after the class declarations).
