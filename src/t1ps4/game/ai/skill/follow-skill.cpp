// t1ps4/src/game/ai/skill/follow-skill.cpp (TU 277, 0x24ce80..0x24ea5a, 59 functions).
// Reconstruction by opus-night.  Path from the assert strings in ShouldFollow (0x24d391).
//
// FollowSkill (vtable 0x1497900, address point 0x1497910, 24 slots; base Unk_Skill,
// unk/game-skill.h): a buddy NPC with a follow request in its movement slot (Npc +0xf88, type
// 0x32b6f90c, request bit 0 clear) and a next follow evaluation (Npc +0xcd8 bit 7) follows its
// leader.  Five states, registered by the static initialiser in this order:
//   Follow      (vtable 0x14979d0, descriptor g_1587928): a BehaviorFollow child.
//   Stand       (vtable 0x1497a28, descriptor g_1587940): stands; after 301 ticks turns towards the
//               leader when the move target lies 90 degrees or more away from the leader.
//   Supply      (vtable 0x1497a80, descriptor g_15878e0): a BehaviorGive child built from the
//               skill's parameter block (+0x80), filled by the buddy combat logic.
//   MoveToBody  (vtable 0x1497ad8, descriptor g_15878f8): a BehaviorMoveTo to the point +0xa0
//               found by the buddy combat logic.
//   InspectBody (vtable 0x1497b30, descriptor g_1587910): looks at the point, plays a dialogue
//               request (id +0xb4, facts from +0xb8) and waits for an animation controller.
// The state classes share slots +0x38 / +0x40 (0x24db80 / 0x24db90, defined once here), so they
// are written with a common file-local base Unk_FollowSkillState [I].
//
// Names with image evidence: FollowSkill (name passed to the base constructor 0x253780), the
// five state names (registration strings), ShouldFollow (assert function name, expressions
// 'settings.m_hLeader.HandleValid()' and 'settings.m_pDcSettings').  Everything else is a
// placeholder.  The skill members +0xb0, +0xb4 and +0xb8 are read here but not written by this TU
// (writers UNRESOLVED).
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"            // Process, Clock, Unk_Event, g_17697c0, ProcessSnapshot
#include "unk/bound-frame.h"        // BoundFrame, Locator, UnkQ_InvRotate
#include "unk/simd-vec.h"
#include "unk/game-object.h"        // Character, NdGameObjectSnapshot, sub_07dc960, sub_0037890
#include "unk/gamelib-script.h"     // sub_0bebb00
#include "unk/ndlib-util.h"         // BoxedValue::GetPointer
#include "unk/behavior.h"           // Behavior, BehaviorFollow, Unk_GiveParams, Unk_GiveBehavior
#include "unk/behavior-params.h"    // BehaviorMoveTo
#include "unk/game-ai.h"            // Unk_FollowSettings, look/aim modes, buddy look/aim, AiRequest
#include "unk/ai-controller.h"      // Unk_NavCharacter, sub_08682a0, sub_086a760, sub_086b7d0
#include "unk/game-skill.h"         // Unk_Skill, Unk_SkillState, Unk_SkillStateDesc
#include "unk/game-net.h"           // sub_04d6c80
#include "unk/game-interactable.h"  // g_15198f8
#include "unk/movie.h"              // sub_0bc8af0
#include "unk/facts.h"              // FactDictionary, FactEntry, sub_0007480
#include "unk/sfx-process.h"        // g_16207d0
#include "unk/common-audio.h"       // g_1565d90, sub_0016fc0

#define FOLLOW_SKILL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/follow-skill.cpp"

void* operator new(size_t size);   // 0xc81010

// ---------------------------------------------------------------------------
// NPC members used here [V offsets].
// ---------------------------------------------------------------------------
static inline Unk_NavCharacter* Unk_NpcAsNav(Unk_Npc* pNpc) { return (Unk_NavCharacter*)(void*)pNpc; }
static inline Behavior* Unk_NpcBehavior(Unk_Npc* pNpc)   // +0xf00 the root behaviour [V]
{
    return *(Behavior**)((U8*)pNpc + 0xf00);
}
static inline const void* Unk_NpcRequestSlot(const Unk_Npc* pNpc)   // +0xf88 movement request slot [V]
{
    return *(const void* const*)((const U8*)pNpc + 0xf88);
}
// Npc +0xcd8 (16-bit flags), bit 7 'm_bHasNextFollowEval' (unk/game-ai.h, Unk_NpcFollowEval) [V].
static inline bool Unk_NpcHasNextFollowEval(const Unk_Npc* pNpc)
{
    return (*(const U16*)((const U8*)pNpc + 0xcd8) & 0x80) != 0;
}
static inline Unk_NpcFollowEval* Unk_NpcNextFollowEval(Unk_Npc* pNpc)   // +0x2bb0 [V]
{
    return (Unk_NpcFollowEval*)((U8*)pNpc + 0x2bb0);
}
static inline float Unk_NpcF2c40(const Unk_Npc* pNpc)   // +0x2c40 [V] a float compared with 20 (role UNRESOLVED)
{
    return *(const float*)((const U8*)pNpc + 0x2c40);
}
static inline void* Unk_NpcControllers(Unk_Npc* pNpc)   // +0x610 [V]
{
    return *(void**)((U8*)pNpc + 0x610);
}
// Controllers +0x08 -> +0x20: an object with a bool slot +0x60 and a slot +0x90 taking a U32
// (an animation controller [I]). [V 0x24e531, 0x24e636]
static inline void* Unk_NpcAnimCtrl(Unk_Npc* pNpc)
{
    return *(void**)(*(U8**)((U8*)Unk_NpcControllers(pNpc) + 8) + 0x20);
}
static inline I32 Unk_NpcFrame(Unk_Npc* pNpc)   // Process +0xb0 clock, m_frame [V]
{
    return Unk_NpcAsCharacter(pNpc)->field_b0->m_frame;
}

template <typename Fn>
static inline Fn Unk_Slot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}

static inline bool Unk_HandleValid(const Unk_ProcessHandle& h)
{
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id;
}

// The leader's snapshot when it is of the type record returned by `typeRecord` (sub_04d6c80: the
// player snapshot class; sub_07dc960: NdGameObjectSnapshot), else NULL.  Inlined in this TU with
// the same instruction order as npc-follow.cpp's Unk_LeaderSnapshot. [V 0x24d24a, 0x24dcf9]
static inline ProcessSnapshot* Unk_LeaderSnapshotOf(const Unk_FollowSettings* pSettings, void* (*typeRecord)())
{
    Unk_ProcessHandleRec* pRec = pSettings->m_hLeader.m_pRec;
    U32 id = pSettings->m_hLeader.m_id;
    if (pRec == NULL || id == 0)
        return NULL;
    Process* p = pRec->m_pProcess;
    if (p == NULL || p->field_8c != id)
        return NULL;
    if (p->field_80 == NULL || !sub_0a73a90((const ProcessSnapshot*)p->field_80))
        return NULL;
    const U64 index = *(const U32*)((const U8*)typeRecord() + 0x14);
    ProcessSnapshot* pSnap = (ProcessSnapshot*)p->field_80;
    if (pSnap && (((const U64*)((const U8*)pSnap->m_pTypeRecord + 0x20))[index >> 6] & (1ull << (index & 63))))
        return pSnap;
    return NULL;
}

// The horizontal (x, z) part of v scaled by rsqrt of its squared length (no zero test). [V 0x24ddc0]
static inline __m128 Unk_NormalizeXZ(__m128 v)
{
    v = _mm_blend_ps(v, _mm_setzero_ps(), 0xa);
    return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3(v, v)));
}

// A fact set through map-array Set (same idiom as player-pickup.cpp): U32 (type 3) or bool
// (type 1, one byte written).
static inline void Unk_SetFactU32(FactDictionary* pDict, StringId32 key, U32 value)
{
    Unk_BoxedValue v;
    *(U32*)&v.m_value = value;
    v.m_type = 3;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}
static inline void Unk_SetFactBool(FactDictionary* pDict, StringId32 key, bool value)
{
    Unk_BoxedValue v;
    *(U8*)&v.m_value = value;
    v.m_type = 1;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}

static const U32 kBehaviorFollowTypeId = 0x51a93e62;      // BehaviorFollow
static const StringId32 kAiRequestFollow = 0x32b6f90c;    // follow request type (unk/game-ai.h)
static const StringId32 kEventRequest = 0xcbda08e8;       // event whose parameter 0 is a request

// ---------------------------------------------------------------------------

class FollowSkill : public Unk_Skill
{
public:
    FollowSkill();
    virtual ~FollowSkill();
    virtual bool Think(Unk_Npc* pNpc);
    virtual bool vf_30(Unk_Npc* pNpc);
    virtual void OnEnter(Unk_Npc* pNpc);
    virtual void OnExit(Unk_Npc* pNpc);
    virtual void vf_48(Unk_Npc* pNpc);
    virtual void vf_50(Unk_Npc* pNpc, Unk_Event* pEvent);
    virtual bool vf_68(Unk_Npc* pNpc, Unk_FollowSettings* pOut);
    virtual uint32_t vf_70();
    virtual const char* GetStateName();
    virtual void vf_80();
    virtual float vf_90(Unk_Npc* pNpc, U32 key);

    Unk_ProcessHandle sub_024cf00(Unk_Npc* pNpc);
    bool sub_024cf50(Unk_Npc* pNpc);
    bool sub_024d1b0(Unk_Npc* pNpc, Unk_Vec4* pOut);
    void sub_024d2f0();
    bool ShouldFollow(Unk_Npc* pNpc);
    void sub_024d420();
    void sub_024d440();
    bool sub_024d5f0(Unk_Npc* pNpc, Unk_GiveParams* pParams);
    void sub_024d750();
    bool sub_024d820();
    void sub_024d9a0();

    U8             m_stop : 1;    // +0x7f bit 0 (the base's tail padding) [V] set by vf_48, cleared by OnEnter / OnExit
    Unk_GiveParams m_giveParams;  // +0x80 [V] BehaviorGive parameters (Supply), reset by OnEnter and Supply
    Unk_Vec4       m_bodyPos;     // +0xa0 [V] world position filled by sub_01bd9e0 (MoveToBody, InspectBody) [I name]
    U32            field_b0;      // +0xb0 [V] passed to the animation controller's slot +0x90
    U32            field_b4;      // +0xb4 [V] dialogue request id
    U8             field_b8;      // +0xb8 [V] bits 0..3: four bool facts of the dialogue request
};

class Unk_FollowSkillState : public Unk_SkillState
{
public:
    Unk_FollowSkillState() {}
    virtual void vf_38();
    virtual void vf_40();
    FollowSkill* Self() const { return (FollowSkill*)m_pOwner; }
};

class Unk_FollowState : public Unk_FollowSkillState
{
public:
    Unk_FollowState(const Unk_SkillStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~Unk_FollowState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool Eval();
};

class Unk_StandState : public Unk_FollowSkillState
{
public:
    Unk_StandState(const Unk_SkillStateDesc* pDesc) : m_startFrame(0) { m_pDesc = pDesc; }
    virtual ~Unk_StandState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool Eval();

    I32 m_startFrame;   // +0x1c [V] clock frame at OnEnter [I name]; object size 0x20 [V 0x24d8a9]
};

class Unk_SupplyState : public Unk_FollowSkillState
{
public:
    Unk_SupplyState(const Unk_SkillStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~Unk_SupplyState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool Eval();
};

class Unk_MoveToBodyState : public Unk_FollowSkillState
{
public:
    Unk_MoveToBodyState(const Unk_SkillStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~Unk_MoveToBodyState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool Eval();
};

class Unk_InspectBodyState : public Unk_FollowSkillState
{
public:
    Unk_InspectBodyState(const Unk_SkillStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~Unk_InspectBodyState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool Eval();
    bool sub_024e5e0();

    U8 m_waiting;   // +0x1c [V] result of sub_024e5e0 (not set by the constructor) [I name]
};

// The descriptors are compared through GOT entries (0x1512bf0, 0x1512cb8, 0x1512b30), so they
// have external linkage [V]; defined with the static initialiser at the end of the file.
extern Unk_SkillStateDesc g_1587928;   // Follow
extern Unk_SkillStateDesc g_1587940;   // Stand
extern Unk_SkillStateDesc g_15878e0;   // Supply
extern Unk_SkillStateDesc g_15878f8;   // MoveToBody
extern Unk_SkillStateDesc g_1587910;   // InspectBody

static inline const Unk_SkillStateDesc* Unk_StateDesc(const Unk_FsmState* pState)
{
    return (const Unk_SkillStateDesc*)pState->field_10;
}


// @func 0x0024ce80 sym=_ZN11FollowSkillC2Ev
// Caller sub_0275ab0.
FollowSkill::FollowSkill() : Unk_Skill("FollowSkill")
{
    m_stop = 0;
}

// @func 0x0024cec0
const char* FollowSkill::GetStateName()
{
    const char* name = m_fsm.m_pState ? Unk_StateDesc(m_fsm.m_pState)->m_name : NULL;
    return name ? name : "<no state>";
}

// @func 0x0024cef0
// Vtable slot +0x68: the follow settings from the request slot.
bool FollowSkill::vf_68(Unk_Npc* pNpc, Unk_FollowSettings* pOut)
{
    return sub_00e38c0(Unk_NpcAsCharacter(pNpc), pOut);
}

// @func 0x0024cf00
// The leader handle of the NPC's follow settings (sub_00de9f0).  `this` is unused.  No callers.
Unk_ProcessHandle FollowSkill::sub_024cf00(Unk_Npc* pNpc)
{
    Unk_FollowSettings settings;
    sub_00de9f0(Unk_NpcAsCharacter(pNpc), &settings);
    return settings.m_hLeader;
}

// @func 0x0024cf50
// Same code as Think (0x24d000), outside the vtable; no callers.  Inlined into vf_30.
bool FollowSkill::sub_024cf50(Unk_Npc* pNpc)
{
    if (sub_0bc8af0(0))
        return false;
    const void* pSlot = Unk_NpcRequestSlot(pNpc);
    if (pSlot == NULL || !Unk_NpcHasNextFollowEval(pNpc))
        return false;
    const Unk_02387d0* pReq = sub_02387d0(pSlot);
    if (pReq == NULL || (pReq->field_50 & 1))
        return false;
    Unk_FollowSettings settings;
    return vf_68(pNpc, &settings);
}

// @func 0x0024d000
// Can run while sub_0bc8af0(0) is false, the NPC has a follow request whose bit 0 is clear and a
// next follow evaluation, and the follow settings (slot +0x68) are available.
bool FollowSkill::Think(Unk_Npc* pNpc)
{
    if (sub_0bc8af0(0))
        return false;
    const void* pSlot = Unk_NpcRequestSlot(pNpc);
    if (pSlot == NULL || !Unk_NpcHasNextFollowEval(pNpc))
        return false;
    const Unk_02387d0* pReq = sub_02387d0(pSlot);
    if (pReq == NULL || (pReq->field_50 & 1))
        return false;
    Unk_FollowSettings settings;
    return vf_68(pNpc, &settings);
}

// @func 0x0024d0b0
// Reset the BehaviorGive parameters, set the NPC's move index from bit 3 of the request (no NULL
// check on the request) unless sub_08682a0 is 3..5, then MoveToBody when the buddy combat logic
// has a body position, else Follow or Stand.
void FollowSkill::OnEnter(Unk_Npc* pNpc)
{
    m_stop = 0;
    m_giveParams = Unk_GiveParams();
    sub_086a760(Unk_NpcAsNav(pNpc));
    U8 reqFlags = sub_02387d0(Unk_NpcRequestSlot(pNpc))->field_50;
    U32 mode = sub_08682a0(Unk_NpcAsNav(pNpc));
    U32 current = sub_08682a0(Unk_NpcAsNav(pNpc));
    if (mode - 3 >= 3) {
        U32 wanted = (reqFlags >> 3) & 1;
        if (current != wanted)
            sub_086a1d0(Unk_NpcAsCharacter(pNpc), wanted, -1);
    }
    if (sub_024d1b0(pNpc, &m_bodyPos))
        m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878f8, NULL, 0);
    else if (ShouldFollow(pNpc))
        m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587928, NULL, 0);
    else
        m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587940, NULL, 0);
}

// @func 0x0024d1b0
// Outside MoveToBody, InspectBody and Supply: when the leader (follow settings, sub_00de9f0) is a
// live player snapshot (sub_04d6c80) and the NPC has a buddy combat logic, its sub_01bd9e0 (a body
// position into *pOut [I]).  False otherwise.
bool FollowSkill::sub_024d1b0(Unk_Npc* pNpc, Unk_Vec4* pOut)
{
    if (Unk_FsmState* pState = m_fsm.m_pState) {
        const Unk_SkillStateDesc* pDesc = Unk_StateDesc(pState);
        if (pDesc == &g_1587910 || pDesc == &g_15878e0 || pDesc == &g_15878f8)
            return false;
    }
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    Unk_FollowSettings settings;
    sub_00de9f0(pChar, &settings);
    if (Unk_LeaderSnapshotOf(&settings, sub_04d6c80) == NULL)
        return false;
    void* pLogic = Unk_NpcBuddyCombatLogic(pChar);
    if (pLogic == NULL)
        return false;
    return sub_01bd9e0(pLogic, pChar, pOut);
}

// @func 0x0024d2f0
// No callers or table references.
void FollowSkill::sub_024d2f0()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878f8, NULL, 0);
}

// @func 0x0024d310
// Name: ShouldFollow [string-evidence: assert function name, lines 0x106 / 0x107].  With a next
// follow evaluation: the follow settings (slot +0x68, result unused) must name a live leader and a
// DC settings record (asserted); true when EvaluateFollowPosition answers 6.
bool FollowSkill::ShouldFollow(Unk_Npc* pNpc)
{
    if (!Unk_NpcHasNextFollowEval(pNpc))
        return false;
    Unk_FollowSettings settings;
    vf_68(pNpc, &settings);
    RECON_ASSERT(Unk_HandleValid(settings.m_hLeader), "settings.m_hLeader.HandleValid()", FOLLOW_SKILL_FILE,
                 "ShouldFollow", 0x106);
    RECON_ASSERT(settings.m_pDcSettings, "settings.m_pDcSettings", FOLLOW_SKILL_FILE, "ShouldFollow", 0x107);
    Unk_FollowEval eval;
    EvaluateFollowPosition(Unk_NpcAsCharacter(pNpc), &settings, Unk_NpcNextFollowEval(pNpc), &eval);
    return eval.m_result == 6;
}

// @func 0x0024d420
// No callers or table references.
void FollowSkill::sub_024d420()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587928, NULL, 0);
}

// @func 0x0024d440
// No callers or table references.
void FollowSkill::sub_024d440()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587940, NULL, 0);
}

// @func 0x0024d460
void FollowSkill::vf_48(Unk_Npc* pNpc)
{
    m_stop = 1;
}

// @func 0x0024d470
void FollowSkill::OnExit(Unk_Npc* pNpc)
{
    m_stop = 0;
    sub_0108a70(Unk_NpcAsCharacter(pNpc));
}

// @func 0x0024d480
// Update: stop once vf_48 ran or the conditions of Think fail.  Switch to MoveToBody when a body
// position is found, else to Supply when the buddy combat logic fills the BehaviorGive
// parameters; update the buddy combat logic, set the buddy look/aim mode (priority 0) and run the
// state machine.
bool FollowSkill::vf_30(Unk_Npc* pNpc)
{
    if (m_stop)
        return false;
    if (!sub_024cf50(pNpc))
        return false;
    if (sub_024d1b0(pNpc, &m_bodyPos))
        m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878f8, NULL, 0);
    else if (sub_024d5f0(pNpc, &m_giveParams))
        m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878e0, NULL, 0);
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    if (void* pLogic = Unk_NpcBuddyCombatLogic(pChar))
        sub_01b7180(pLogic, pChar);
    Unk_BuddyLookAimMode mode;
    sub_00ac0f0(pChar, "", 0, "", &mode, 0, -1.0f);
    return sub_0253a80();
}

// @func 0x0024d5f0
// Outside MoveToBody, InspectBody and Supply, unless the difficulty (sub_00727f0) is 5: when the
// leader is a live player snapshot and the buddy combat logic has bit 6 of its first byte set,
// its sub_01bd520 with the leader's snapshot and *pParams.  False otherwise.
bool FollowSkill::sub_024d5f0(Unk_Npc* pNpc, Unk_GiveParams* pParams)
{
    if (Unk_FsmState* pState = m_fsm.m_pState) {
        const Unk_SkillStateDesc* pDesc = Unk_StateDesc(pState);
        if (pDesc == &g_1587910 || pDesc == &g_15878e0 || pDesc == &g_15878f8)
            return false;
    }
    if (g_15198f8.sub_00727f0() == 5)
        return false;
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    Unk_FollowSettings settings;
    sub_00de9f0(pChar, &settings);
    ProcessSnapshot* pLeader = Unk_LeaderSnapshotOf(&settings, sub_04d6c80);
    if (pLeader == NULL)
        return false;
    void* pLogic = Unk_NpcBuddyCombatLogic(pChar);
    if (pLogic == NULL)
        return false;
    if (!(*(const U8*)pLogic & 0x40))
        return false;
    return sub_01bd520(pLogic, pChar, pLeader, pParams);
}

// @func 0x0024d750
// No callers or table references.
void FollowSkill::sub_024d750()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878e0, NULL, 0);
}

// @func 0x0024d770
// Pass the event to the current child behaviour; for event 0xcbda08e8 carrying a follow request
// (parameter 0, a pointer), set the NPC's move index from the request's bit 3 when it differs.
void FollowSkill::vf_50(Unk_Npc* pNpc, Unk_Event* pEvent)
{
    if (Behavior* pChild = Unk_NpcBehavior(pNpc)->m_pChildBehavior)
        pChild->vf_20((Unk_BehaviorRunner*)(void*)pNpc, pEvent);
    if (pEvent->m_message != kEventRequest)
        return;
    const Unk_BoxedValue* pParam = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
    const Unk_02380e0* pReq = (const Unk_02380e0*)Unk_AsBoxed(pParam)->GetPointer();
    if (pReq->sub_0238000() != kAiRequestFollow)
        return;
    U32 wanted = pReq->m_bit3;
    if (sub_08682a0(Unk_NpcAsNav(pNpc)) != wanted)
        sub_086a1d0(Unk_NpcAsCharacter(pNpc), wanted, -1);
}

// @func 0x0024d810
void FollowSkill::vf_80()
{
}

// @func 0x0024d820
// Is the current state Supply, MoveToBody or InspectBody?  No callers or table references; the
// same test opens sub_024d1b0 and sub_024d5f0.
bool FollowSkill::sub_024d820()
{
    Unk_FsmState* pState = m_fsm.m_pState;
    if (pState == NULL)
        return false;
    const Unk_SkillStateDesc* pDesc = Unk_StateDesc(pState);
    return pDesc == &g_15878e0 || pDesc == &g_15878f8 || pDesc == &g_1587910;
}

// @func 0x0024d860
// The Follow state's create function (registered with g_1587928).
static Unk_SkillState* CreateFollowState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_FollowState(pDesc);
}

// @func 0x0024d8a0
// The Stand state's create function (registered with g_1587940).
static Unk_SkillState* CreateStandState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_StandState(pDesc);
}

// @func 0x0024d8e0
// The Supply state's create function (registered with g_15878e0).
static Unk_SkillState* CreateSupplyState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_SupplyState(pDesc);
}

// @func 0x0024d920
// The MoveToBody state's create function (registered with g_15878f8).
static Unk_SkillState* CreateMoveToBodyState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_MoveToBodyState(pDesc);
}

// @func 0x0024d960
// The InspectBody state's create function (registered with g_1587910).
static Unk_SkillState* CreateInspectBodyState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_InspectBodyState(pDesc);
}

// @func 0x0024d9a0
// No callers or table references.
void FollowSkill::sub_024d9a0()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587910, NULL, 0);
}

// @func 0x0024d9c0 sym=_ZN11FollowSkillD2Ev
FollowSkill::~FollowSkill()
{
}

// @func 0x0024d9e0 sym=_ZN11FollowSkillD0Ev

// @func 0x0024da10
uint32_t FollowSkill::vf_70()
{
    return 0xa0;
}

// @func 0x0024da20
float FollowSkill::vf_90(Unk_Npc* pNpc, U32 key)
{
    return 1.0f;
}

// @func 0x0024da30 sym=_ZN15Unk_FollowStateD2Ev
Unk_FollowState::~Unk_FollowState()
{
}

// @func 0x0024da40 sym=_ZN15Unk_FollowStateD0Ev

// @func 0x0024da50
// Replace the child with a BehaviorFollow (parameter bits +0x04 = 1) and ask the buddy look/aim
// component to look at the player (600 ticks, priority 2).
void Unk_FollowState::OnEnter()
{
    Unk_Npc* pNpc = GetNpc();
    BehaviorFollow::Params params;
    params.field_04 = 1;
    Unk_NpcBehavior(pNpc)->sub_010df00(pNpc);
    BehaviorFollow* pBehavior = new BehaviorFollow(&params);
    Unk_NpcBehavior(pNpc)->ChangeChildBehavior(pNpc, pBehavior);
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    if (Unk_BuddyLookAim* pLookAim = Unk_NpcBuddyLookAim(pChar)) {
        Unk_AiFrame duration;
        duration.m_value = 600;
        pLookAim->sub_01d3510(pChar, duration, 2);
    }
}

// @func 0x0024daf0
void Unk_FollowState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_NpcBehavior(pNpc)->DestroyChildBehavior(pNpc);
}

// @func 0x0024db10
// Update: Stand once the BehaviorFollow child is gone, failed or completed.  Always true.
bool Unk_FollowState::Eval()
{
    Behavior* pChild = Unk_NpcBehavior(GetNpc())->m_pChildBehavior;
    // No (BehaviorFollow) child counts as completed; the status test is (status & 2) | 1 == 3
    // at 0x24db44.
    const U32 status = (pChild != NULL && sub_0bebb00(pChild->field_18, kBehaviorFollowTypeId))
                       ? pChild->m_status : Behavior::kStatusCompleted;
    if (status == Behavior::kStatusFailed || status == Behavior::kStatusCompleted)
        Self()->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587940, NULL, 0);
    return true;
}

// @func 0x0024db80
// Slot +0x38 of all five state vtables.
void Unk_FollowSkillState::vf_38()
{
}

// @func 0x0024db90
// Slot +0x40 of all five state vtables.
void Unk_FollowSkillState::vf_40()
{
}

// @func 0x0024dba0 sym=_ZN14Unk_StandStateD2Ev
Unk_StandState::~Unk_StandState()
{
}

// @func 0x0024dbb0 sym=_ZN14Unk_StandStateD0Ev

// @func 0x0024dbc0
// sub_0869fc0(1), latch the clock frame and ask the buddy look/aim component to look at the
// player (450 ticks, priority 2).
void Unk_StandState::OnEnter()
{
    Unk_Npc* pNpc = GetNpc();
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    sub_0869fc0(pChar, 1.0f);
    m_startFrame = Unk_NpcFrame(pNpc);
    if (Unk_BuddyLookAim* pLookAim = Unk_NpcBuddyLookAim(pChar)) {
        Unk_AiFrame duration;
        duration.m_value = 450;
        pLookAim->sub_01d3510(pChar, duration, 2);
    }
}

// @func 0x0024dc30
void Unk_StandState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_NpcBehavior(pNpc)->DestroyChildBehavior(pNpc);
}

// @func 0x0024dc50
// Update: Follow when ShouldFollow holds.  From 301 ticks after OnEnter: the angle between the
// horizontal directions from the NPC to its move target (sub_086a810) and to the leader (the
// leader's snapshot frame; no NULL check on the snapshot) is computed; at 90 degrees or more the
// NPC is turned towards the leader (sub_086a6b0) and ordered to its own position (sub_0869710,
// speed 1).  Always true.
bool Unk_StandState::Eval()
{
    FollowSkill* pSkill = Self();
    Unk_Npc* pNpc = pSkill->m_pOwner;
    if (pSkill->ShouldFollow(pNpc)) {
        pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587928, NULL, 0);
        return true;
    }
    if (Unk_NpcFrame(pNpc) - m_startFrame < 0x12d)
        return true;
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    Unk_FollowSettings settings;
    sub_00de9f0(pChar, &settings);
    NdGameObjectSnapshot* pLeader = (NdGameObjectSnapshot*)Unk_LeaderSnapshotOf(&settings, sub_07dc960);
    __m128 npcPos = pChar->m_boundFrame.GetLocatorWs().m_pos.m;
    Unk_Vec4 movePos = sub_086a810(Unk_NpcAsNav(pNpc));
    BoundFrame& leaderFrame = pLeader->m_boundFrame;
    __m128 leaderPos = leaderFrame.GetLocatorWs().m_pos.m;
    __m128 toMove = Unk_NormalizeXZ(_mm_sub_ps(movePos.m, npcPos));
    __m128 toLeader = Unk_NormalizeXZ(_mm_sub_ps(leaderPos, npcPos));
    __m128 prod = _mm_mul_ps(toLeader, toMove);
    float dot = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(prod), UnkV_Splat2(prod)));
    float c = dot > 1.0f ? 1.0f : (dot > -1.0f ? dot : -1.0f);
    float angle = acosf(c) * 57.29578f;
    if (angle >= 90.0f) {
        Unk_Vec4 facePos = leaderFrame.GetLocatorWs().m_pos;
        sub_086a6b0(pChar, &facePos);
        Unk_Vec4 posPs = pChar->m_boundFrame.m_loc.m_pos;
        Unk_NavMoveParams params;
        params.m_00 = 1.0f;
        params.m_04 = 0;
        params.m_08 = 0;
        params.m_0c = 0;
        params.m_10 = 0;
        for (int i = 0; i < 5; i++)
            params.m_18[i] = 0;
        sub_0869710(pChar, &posPs, &params);
    }
    return true;
}

// @func 0x0024df30 sym=_ZN15Unk_SupplyStateD2Ev
Unk_SupplyState::~Unk_SupplyState()
{
}

// @func 0x0024df40 sym=_ZN15Unk_SupplyStateD0Ev

// @func 0x0024df50
// Replace the child with a BehaviorGive built from the skill's parameters, reset them and ask the
// buddy look/aim component to look at the player (600 ticks, priority 2).
void Unk_SupplyState::OnEnter()
{
    FollowSkill* pSkill = Self();
    Unk_Npc* pNpc = pSkill->m_pOwner;
    Unk_NpcBehavior(pNpc)->sub_010df00(pNpc);
    Unk_GiveBehavior* pBehavior = new Unk_GiveBehavior(&pSkill->m_giveParams);
    Unk_NpcBehavior(pNpc)->ChangeChildBehavior(pNpc, pBehavior);
    // The assignment includes the byte of flags, but leaves the trailing padding alone.
    Unk_GiveParams defaults;
    __builtin_memcpy(&pSkill->m_giveParams, &defaults, 0x11);
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    if (Unk_BuddyLookAim* pLookAim = Unk_NpcBuddyLookAim(pChar)) {
        Unk_AiFrame duration;
        duration.m_value = 600;
        pLookAim->sub_01d3510(pChar, duration, 2);
    }
}

// @func 0x0024e010
void Unk_SupplyState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_NpcBehavior(pNpc)->DestroyChildBehavior(pNpc);
}

// @func 0x0024e030
// Update: once the child is gone, failed or completed, Follow or Stand (ShouldFollow).  The child
// type is not checked.  Always true.
bool Unk_SupplyState::Eval()
{
    FollowSkill* pSkill = Self();
    Unk_Npc* pNpc = pSkill->m_pOwner;
    Behavior* pChild = Unk_NpcBehavior(pNpc)->m_pChildBehavior;
    // No child counts as completed; the status test is (status & 2) | 1 == 3 at 0x24e04e.
    const U32 status = pChild != NULL ? pChild->m_status : Behavior::kStatusCompleted;
    if (status == Behavior::kStatusFailed || status == Behavior::kStatusCompleted) {
        if (pSkill->ShouldFollow(pNpc))
            pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587928, NULL, 0);
        else
            pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587940, NULL, 0);
    }
    return true;
}

// @func 0x0024e0a0 sym=_ZN19Unk_MoveToBodyStateD2Ev
Unk_MoveToBodyState::~Unk_MoveToBodyState()
{
}

// @func 0x0024e0b0 sym=_ZN19Unk_MoveToBodyStateD0Ev

// @func 0x0024e0c0
// Look at the body position (priority 0) and replace the child with a BehaviorMoveTo to it
// (parent space; done within 5, move mode 0, field_94 0).
void Unk_MoveToBodyState::OnEnter()
{
    Unk_Npc* pNpc = Self()->m_pOwner;
    BehaviorMoveTo::Params params(0);
    FollowSkill* pSkill = Self();
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    const Locator* pSpace = pChar->m_boundFrame.GetParentSpace();
    __m128 posPs = UnkQ_InvRotate(pSpace->m_rot.m, _mm_sub_ps(pSkill->m_bodyPos.m, pSpace->m_pos.m));
    Unk_LookAimAtPoint mode(pSkill->m_bodyPos, false);
    sub_00ac0f0(pChar, "", 0, "", &mode, 0, -1.0f);
    params.m_pos = posPs;
    params.field_4c = 0;
    params.field_94 = 0;
    params.field_44 = 5.0f;
    params.field_48 = 5.0f;
    Unk_NpcBehavior(pNpc)->sub_010df00(pNpc);
    BehaviorMoveTo* pBehavior = new BehaviorMoveTo(&params);
    Unk_NpcBehavior(pNpc)->ChangeChildBehavior(pNpc, pBehavior);
}

// @func 0x0024e240
void Unk_MoveToBodyState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_NpcBehavior(pNpc)->DestroyChildBehavior(pNpc);
    Unk_BuddyLookAimMode mode;
    sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", &mode, 0, -1.0f);
}

// @func 0x0024e2b0
// Update.  Follow when the NPC has a next follow evaluation with +0x2c40 above 20 and both bits
// 0x14 of its flags.  Otherwise, with the body within 3 (world distance): InspectBody; with the
// child failed or completed: InspectBody when it completed (or the body is near), else Stand;
// without a child: Stand.  Always true.
bool Unk_MoveToBodyState::Eval()
{
    FollowSkill* pSkill = Self();
    Unk_Npc* pNpc = pSkill->m_pOwner;
    if (Unk_NpcHasNextFollowEval(pNpc) && Unk_NpcF2c40(pNpc) > 20.0f &&
        (Unk_NpcNextFollowEval(pNpc)->m_flags & 0x14) == 0x14) {
        pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587928, NULL, 0);
        return true;
    }
    Locator loc = Unk_NpcAsCharacter(pNpc)->m_boundFrame.GetLocatorWs();
    __m128 d = _mm_sub_ps(pSkill->m_bodyPos.m, loc.m_pos.m);
    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    Behavior* pChild = Unk_NpcBehavior(pNpc)->m_pChildBehavior;
    bool near = dist < 3.0f;
    if (pChild != NULL) {
        if (!near && pChild->m_status != Behavior::kStatusFailed && pChild->m_status != Behavior::kStatusCompleted)
            return true;
        if (near || pChild->m_status == Behavior::kStatusCompleted)
            pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587910, NULL, 0);
        else
            pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587940, NULL, 0);
    } else if (near) {
        pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587910, NULL, 0);
    } else {
        pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587940, NULL, 0);
    }
    return true;
}

// @func 0x0024e400 sym=_ZN20Unk_InspectBodyStateD2Ev
Unk_InspectBodyState::~Unk_InspectBodyState()
{
}

// @func 0x0024e410 sym=_ZN20Unk_InspectBodyStateD0Ev

// @func 0x0024e420
// sub_0869fc0(1), look at the body position (priority 0), then start the inspection.
void Unk_InspectBodyState::OnEnter()
{
    FollowSkill* pSkill = Self();
    Unk_Npc* pNpc = pSkill->m_pOwner;
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    sub_0869fc0(pChar, 1.0f);
    {
        Unk_LookAimAtPoint mode(pSkill->m_bodyPos, false);
        sub_00ac0f0(pChar, "", 0, "", &mode, 0, -1.0f);
    }
    m_waiting = sub_024e5e0();
}

// @func 0x0024e4b0
void Unk_InspectBodyState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_BuddyLookAimMode mode;
    sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", &mode, 0, -1.0f);
}

// @func 0x0024e510
// Update.  Without controllers or an animation controller: Follow.  While waiting: once the
// animation controller's slot +0x60 is false, Follow or Stand (ShouldFollow).  Otherwise Follow
// under MoveToBody's follow condition, else retry the inspection.  Always true.
bool Unk_InspectBodyState::Eval()
{
    FollowSkill* pSkill = Self();
    Unk_Npc* pNpc = pSkill->m_pOwner;
    void* pCtrls = Unk_NpcControllers(pNpc);
    void* pAnim = pCtrls ? Unk_NpcAnimCtrl(pNpc) : NULL;
    if (pAnim != NULL) {
        if (m_waiting) {
            if (Unk_Slot<bool (*)(void*)>(pAnim, 0x60)(pAnim))
                return true;
            if (pSkill->ShouldFollow(pNpc))
                pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587928, NULL, 0);
            else
                pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587940, NULL, 0);
            return true;
        }
        if (!(Unk_NpcHasNextFollowEval(pNpc) && Unk_NpcF2c40(pNpc) > 20.0f &&
              (Unk_NpcNextFollowEval(pNpc)->m_flags & 0x14) == 0x14)) {
            m_waiting = sub_024e5e0();
            return true;
        }
    }
    pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1587928, NULL, 0);
    return true;
}

// @func 0x0024e5e0
// Start the inspection; true when the state should wait for the animation controller.  False
// when sub_086b7d0 holds or the object of the controllers' slot +0x30 answers its slot +0x60.
// Otherwise (true): when the animation controller exists, its slot +0x90 gets the skill's
// +0xb0, a dialogue request (id: skill +0xb4) is made with the facts 0xb01c028e = the NPC's user
// id, 0x794b37d3 = the player's user id and four bools from bits 0..3 of the skill's +0xb8, and
// sub_0037890 is called (empty debug output).
bool Unk_InspectBodyState::sub_024e5e0()
{
    FollowSkill* pSkill = Self();
    Unk_Npc* pNpc = pSkill->m_pOwner;
    void* pCtrls = Unk_NpcControllers(pNpc);
    if (sub_086b7d0(Unk_NpcAsNav(pNpc)))
        return false;
    void* pObj = Unk_Slot<void* (*)(void*)>(pCtrls, 0x30)(pCtrls);
    if (Unk_Slot<bool (*)(void*)>(pObj, 0x60)(pObj))
        return false;
    void* pAnim = *(void**)(*(U8**)((U8*)pCtrls + 8) + 0x20);
    if (pAnim == NULL)
        return true;
    Unk_Slot<void (*)(void*, U32)>(pAnim, 0x90)(pAnim, pSkill->field_b0);
    Character* pPlayer = GetPlayer(0);
    FactEntry entries[16];
    FactDictionary facts;
    facts.m_entries = entries;
    facts.m_capacity = 16;
    facts.m_count = 0;
    Unk_SetFactU32(&facts, 0xb01c028e, Unk_NpcAsCharacter(pNpc)->field_a8);
    Unk_SetFactU32(&facts, 0x794b37d3, pPlayer->field_a8);
    Unk_SetFactBool(&facts, 0x04702672, pSkill->field_b8 & 1);
    Unk_SetFactBool(&facts, 0x5ee7ee81, (pSkill->field_b8 >> 1) & 1);
    Unk_SetFactBool(&facts, 0x99a4405a, (pSkill->field_b8 >> 2) & 1);
    Unk_SetFactBool(&facts, 0xdcdca712, (pSkill->field_b8 >> 3) & 1);
    sub_0016fc0(g_1565d90, pSkill->field_b4, &facts, &g_16207d0, NULL);
    // Compiled-out debug output: (npc, "", 300 ticks, white).
    I32 duration = 300;
    Unk_Vec4 color = _mm_set1_ps(1.0f);
    sub_0037890(Unk_NpcAsCharacter(pNpc), "", &duration, &color);
    return true;
}

// Static data (0x15878d8): one integer set to 0 by the initialiser [V]; no readers in this TU.
// Type UNRESOLVED (written as a one-member struct so that it is initialised dynamically, as in
// lead-skill.cpp).
struct Unk_FollowStatic
{
    I32 m_value;
    Unk_FollowStatic(I32 v) : m_value(v) {}
};
static Unk_FollowStatic g_15878d8(0);
Unk_SkillStateDesc g_1587928(CreateFollowState, "Follow", 3);
Unk_SkillStateDesc g_1587940(CreateStandState, "Stand", 3);
Unk_SkillStateDesc g_15878e0(CreateSupplyState, "Supply", 3);
Unk_SkillStateDesc g_15878f8(CreateMoveToBodyState, "MoveToBody", 3);
Unk_SkillStateDesc g_1587910(CreateInspectBodyState, "InspectBody", 3);

// @func 0x0024e9b0 sym=_GLOBAL__sub_I_follow_skill.cpp
// Static initialiser of the six objects above.
