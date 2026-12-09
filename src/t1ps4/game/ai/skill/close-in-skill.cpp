// t1ps4/src/game/ai/skill/close-in-skill.cpp (TU 302, 0x2723c0..0x272eab, 31 functions).
// Reconstruction by opus55-speech-1.  Path from the assert strings; CloseInSkill is the
// name passed to the base constructor, the state names CloseIn / Zone are registered by
// the static initialiser, DoMove / OnEnter come from assert function names.
//
// CloseInSkill (vtable 0x149ab78): the NPC closes in on its target entity.  Two states
// on the skill's state machine:
//   CloseIn (vtable 0x149ac48, desc g_15883f0): move to the target with a move-to
//           behaviour while it is out of the combat range;
//   Zone    (vtable 0x149aca8, desc g_1588408): shoot while moving to a point of the
//           NPC's zone.
// The state base class (simple-locomotion.cpp, TU 114) is declared below as
// Unk_SkillState.  Class names other than CloseInSkill are INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/ndlib-util.h"   // Unk_Fsm_14f2948, Unk_FsmStateDesc

#define CLOSE_IN_SKILL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/close-in-skill.cpp"
#define ARCHETYPE_H ".\\game/ai/skill/archetype.h"

template <typename Fn>
static inline Fn Unk_Slot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}

// ---------------------------------------------------------------------------
// The NPC (npc.cpp, TU 105) as far as it is used here [V offsets].
// ---------------------------------------------------------------------------
struct Unk_ArchetypeInfo
{
    U8    pad_00[0xc0];
    float field_c0;   // +0xc0 [V] scaled by 300 into a time threshold
};
struct Unk_BehaviorNode
{
    U8  pad_00[8];
    U32 m_flags;   // +0x08 [V]
};
struct Unk_BehaviorMgr   // npc +0xf00 (behavior.cpp, TU 131)
{
    U8                pad_00[0x28];
    Unk_BehaviorNode* m_pChild;   // +0x28 [V]
};
struct Unk_NpcF18
{
    U8  pad_000[0x840];
    I32 field_840;   // +0x840 [V]
};
struct Unk_Npc
{
    U8                 pad_0000[0xd0];
    BoundFrame         m_frame;          // +0x00d0 [V]
    U8                 pad_0130[0xcd0 - 0x130];
    U64                m_flagsCd0;       // +0x0cd0 [V] bit 48 tested
    U8                 pad_0cd8[0xf00 - 0xcd8];
    Unk_BehaviorMgr*   m_pBehaviors;     // +0x0f00 [V]
    U8                 pad_0f08[0x10];
    Unk_NpcF18*        m_pF18;           // +0x0f18 [V]
    U8                 pad_0f20[0x1040 - 0xf20];
    Unk_ArchetypeInfo* m_pInfo;          // +0x1040 [V] the archetype's m_pInfo

    // archetype.h GetInfo (assert 'm_pInfo', line 0x24), inlined.
    const Unk_ArchetypeInfo* GetInfo()
    {
        RECON_ASSERT(m_pInfo, "m_pInfo", ARCHETYPE_H, "GetInfo", 0x24);
        return m_pInfo;
    }
};

// knowledge/entity.cpp (TU 248): the target entity.
struct Unk_EntityTime   // returned through sret [I]
{
    I32 m_value;
    U32 pad;
    Unk_EntityTime(const Unk_EntityTime& o) : m_value(o.m_value) {}
};
struct Unk_EntityPosKey   // filled by sub_020cc60, consumed by sub_020b6c0 [I]
{
    U8 data[0x10];
};
struct Unk_TargetEntity
{
    U8  pad_000[0x28];
    U32 field_28;    // +0x28 [V]
    U8  pad_02c[0x1fc - 0x2c];
    U32 m_flags;     // +0x1fc [V] 0x100 visible [I], 0x4000, 0x4000000 set on enter
};
Unk_EntityPosKey sub_020cc60(const Unk_TargetEntity* pEntity);
Unk_Vec4         sub_020b6c0(const Unk_TargetEntity* pEntity, const Unk_EntityPosKey& key);
Unk_EntityTime   sub_020c9f0(const Unk_TargetEntity* pEntity, const U32& time);

static inline Unk_Vec4 Unk_EntityPos(const Unk_TargetEntity* pEntity)
{
    return sub_020b6c0(pEntity, sub_020cc60(pEntity));
}

Unk_TargetEntity* sub_009c740(Unk_Npc* pNpc);   // current target entity [I]
bool              sub_009f880(Unk_Npc* pNpc);
I32               sub_00a07a0(Unk_Npc* pNpc);
void*             sub_00b8630(Unk_Npc* pNpc);   // the NPC's zone [I]
void              sub_00c0e30(Unk_Npc* pNpc);
void              sub_086a1d0(Unk_Npc* pNpc, I32 a, I32 b);
bool              sub_0860500(void* pZone, const Unk_Vec4* pPos, void* p, float radius);   // zone.cpp
bool              sub_0374d10(Unk_Vec4* pOut, void* pZone, const Locator* pSpace, I32 n); // nav-game-util.cpp

struct Unk_CombatParams
{
    U32   field_00;
    float field_04;   // +0x04 [V] range
};
const Unk_CombatParams* GetCombatParams(Unk_Npc* pNpc);

// behavior.cpp (TU 131)
void sub_010dfa0(Unk_BehaviorMgr* pMgr, Unk_Npc* pNpc);
void sub_010df00(Unk_BehaviorMgr* pMgr, Unk_Npc* pNpc);
void ChangeChildBehavior(Unk_BehaviorMgr* pMgr, Unk_Npc* pNpc, void* pBehavior);

// look-aim.cpp (TU 209): a look/aim request object and the holder kept in behaviour
// parameters.  Two request kinds are built here (vtables 0x1494eb0, 0x1494f88).
class Unk_LookAimBase
{
public:
    Unk_LookAimBase();    // 0x1a9090
    ~Unk_LookAimBase();   // 0x1a90a0
    void* m_vptr;
};
class Unk_LookAimEb0 : public Unk_LookAimBase {};
class Unk_LookAimF88 : public Unk_LookAimBase {};
struct Unk_LookAimHolder
{
    void Set(const Unk_LookAimBase& req);   // 0x1ab5d0
    ~Unk_LookAimHolder();                   // 0x1ab580
    U8 data[0x40];
};

// behavior-move-to.cpp (TU 128): move-to parameters (constructor 0x10bc90).
struct Unk_MoveToParams
{
    Unk_MoveToParams(I32 mode);   // 0x10bc90
    U8                pad_00[0x10];
    Unk_Vec4          m_pos;        // +0x10 [V] target, parent space
    U8                pad_20[0x24];
    float             field_44;     // +0x44 [V]
    float             field_48;     // +0x48 [V]
    I32               field_4c;     // +0x4c [V]
    Unk_LookAimHolder m_lookAim;    // +0x50 [V]
    I32               field_90;
    I32               field_94;     // +0x94 [V]
};
void sub_010be60(void* pBehavior, const Unk_MoveToParams& params);   // BehaviorMoveTo constructor (0x140 bytes)

// BehaviorShootMoving (TU 137) parameters (constructor 0x111000).
struct Unk_ShootMovingParams
{
    Unk_ShootMovingParams();      // 0x111000
    U8                pad_00[0x20];
    Unk_Vec4          m_pos;        // +0x20 [V]
    U8                pad_30[0x24];
    float             field_54;     // +0x54 [V]
    float             field_58;     // +0x58 [V]
    I32               field_5c;     // +0x5c [V]
    Unk_LookAimHolder m_lookAim;    // +0x60 [V]
    I32               field_a0;
    I32               field_a4;     // +0xa4 [V]
};
class BehaviorShootMoving
{
public:
    BehaviorShootMoving(const Unk_ShootMovingParams& params);   // 0x111080
    U8 data[0x150];
};

// ---------------------------------------------------------------------------
// Skill base (skill.cpp, TU 282).
// ---------------------------------------------------------------------------
class Unk_Skill
{
public:
    Unk_Skill(const char* name);   // 0x253780
    virtual ~Unk_Skill() {}
    virtual void vf_10(void* pOwner);
    virtual void vf_18();
    virtual void vf_20(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual bool vf_28(Unk_Npc* pNpc);
    virtual bool vf_30(Unk_Npc* pNpc);
    virtual void OnEnter(Unk_Npc* pNpc);
    virtual void OnExit(Unk_Npc* pNpc);
    virtual void vf_48();
    virtual void vf_50();
    virtual void vf_58();
    virtual void vf_60();
    virtual void vf_68();
    virtual U32  vf_70();
    virtual const char* GetStateName();
    virtual void  vf_80();
    virtual void  vf_88();
    virtual float vf_90();

    bool sub_0253a80();

    Unk_Fsm_14f2948 m_fsm;              // +0x08 [V]
    Unk_Npc*        m_pOwner;           // +0x68 [V]
    const char*     m_pName;            // +0x70 [V]
    U32             m_nameId;           // +0x78 [V]
    I32             m_skillNum : 16;    // +0x7c
    U32             m_highPriority : 1;
    U32             m_wantHighPriority : 1;
    U32             m_flag18 : 1;
    U32             m_bits19 : 5;
    U32             m_closeInFlag : 1;  // bit 24 (byte +0x7f bit 0) [V] set by vf_48 [I]
};

// State descriptor registered by sub_00e9700 (simple-locomotion.cpp): create function,
// name at +8, priority.
class Unk_SkillState;
struct Unk_SkillStateDesc
{
    typedef Unk_SkillState* (*CreateFn)(const Unk_SkillStateDesc* pDesc, void* pBuf);
    Unk_SkillStateDesc(CreateFn create, const char* name, I32 priority);   // 0xe9700
    CreateFn    m_create;
    const char* m_name;     // +0x08 [V]
    I32         field_10;
    I32         m_priority;
};

// State base (simple-locomotion.cpp, TU 114): owner +8, descriptor +0x10, +0x18 cleared.
class Unk_SkillState
{
public:
    Unk_SkillState(const Unk_SkillStateDesc* pDesc) : m_pDesc(pDesc), field_18(0) {}
    virtual ~Unk_SkillState() {}
    virtual void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);   // 0xea2d0
    virtual void OnEnter() = 0;
    virtual void OnExit() = 0;
    virtual void vf_28();                                             // 0x2414d0
    virtual bool vf_30() = 0;
    virtual void vf_38();
    virtual void vf_40();

    Unk_Skill*                m_pOwner;   // +0x08 [V]
    const Unk_SkillStateDesc* m_pDesc;    // +0x10 [V]
    I32                       field_18;   // +0x18 [V]

    Unk_Npc* GetNpc() const { return m_pOwner->m_pOwner; }
};

// ---------------------------------------------------------------------------

class CloseInSkill : public Unk_Skill
{
public:
    CloseInSkill();
    virtual ~CloseInSkill();
    virtual bool vf_28(Unk_Npc* pNpc);
    virtual bool vf_30(Unk_Npc* pNpc);
    virtual void OnEnter(Unk_Npc* pNpc);
    virtual void OnExit(Unk_Npc* pNpc);
    virtual void vf_48();
    virtual U32  vf_70();
    virtual const char* GetStateName();
    virtual void  vf_80();
    virtual float vf_90();

    bool sub_02725c0(Unk_Npc* pNpc);
    void GoCloseIn();
    void GoZone();
};

class Unk_CloseInState : public Unk_SkillState
{
public:
    Unk_CloseInState(const Unk_SkillStateDesc* pDesc) : Unk_SkillState(pDesc) {}
    virtual ~Unk_CloseInState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool vf_30();
    virtual void DoMove();
};

class Unk_ZoneState : public Unk_SkillState
{
public:
    Unk_ZoneState(const Unk_SkillStateDesc* pDesc) : Unk_SkillState(pDesc) {}
    virtual ~Unk_ZoneState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool vf_30();
};

extern Unk_SkillStateDesc g_15883f0;   // CloseIn
extern Unk_SkillStateDesc g_1588408;   // Zone

// @func 0x002723c0 sym=_ZN12CloseInSkillC2Ev
// Caller sub_0275ab0.
CloseInSkill::CloseInSkill() : Unk_Skill("CloseInSkill")
{
    m_closeInFlag = 0;
}

// @func 0x002723f0
const char* CloseInSkill::GetStateName()
{
    const char* name = m_fsm.m_pState ? ((const Unk_SkillStateDesc*)m_fsm.m_pState->field_10)->m_name : NULL;
    return name ? name : "<no state>";
}

// @func 0x00272420
// Can enter: the NPC has a visible target (flags 0x100 without 0x4000) inside its zone,
// farther than 1.1 times the combat range; when sub_009f880 fails, sub_02725c0 decides.
bool CloseInSkill::vf_28(Unk_Npc* pNpc)
{
    if (sub_00a07a0(pNpc) == 0x13)
        return false;
    if (!sub_009f880(pNpc))
        return sub_02725c0(pNpc);
    Unk_TargetEntity* pTarget = sub_009c740(pNpc);
    if (pTarget == NULL)
        return false;
    if ((pTarget->m_flags & 0x4100) != 0x100)
        return false;
    void* pZone = sub_00b8630(pNpc);
    Unk_Vec4 targetPos = Unk_EntityPos(pTarget);
    if (!sub_0860500(pZone, &targetPos, NULL, 0.5f))
        return false;
    __m128 npcPos = pNpc->m_frame.GetLocatorWs().m_pos.m;
    __m128 d = _mm_sub_ps(npcPos, Unk_EntityPos(pTarget).m);
    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    return dist > GetCombatParams(pNpc)->field_04 * 1.1f;
}

// @func 0x002725c0
// True when the NPC has no target, or the target's time (sub_020c9f0) exceeds the
// archetype threshold (info +0xc0 * 300, 1500 without info).  `this` is unused.
bool CloseInSkill::sub_02725c0(Unk_Npc* pNpc)
{
    Unk_TargetEntity* pTarget = sub_009c740(pNpc);
    if (pTarget == NULL)
        return true;
    if ((pNpc->m_flagsCd0 >> 48) & 1) {
        if (!sub_009f880(pNpc))
            return true;
    }
    const Unk_ArchetypeInfo* pInfo = pNpc->GetInfo();
    I32 threshold = pInfo ? (I32)(pInfo->field_c0 * 300.0f) : 1500;
    U32 time = pTarget->field_28;
    return sub_020c9f0(pTarget, time).m_value > threshold;
}

// @func 0x00272690
void CloseInSkill::OnEnter(Unk_Npc* pNpc)
{
    m_closeInFlag = 0;
    sub_086a1d0(pNpc, 1, -1);
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)(sub_009f880(pNpc) ? &g_15883f0 : &g_1588408), NULL, 0);
    if (Unk_TargetEntity* pTarget = sub_009c740(pNpc))
        pTarget->m_flags |= 0x4000000;
}

// @func 0x00272700
void CloseInSkill::GoCloseIn()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15883f0, NULL, 0);
}

// @func 0x00272720
void CloseInSkill::GoZone()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_1588408, NULL, 0);
}

// @func 0x00272740
void CloseInSkill::vf_48()
{
    m_closeInFlag = 1;
}

// @func 0x00272750
void CloseInSkill::OnExit(Unk_Npc* pNpc)
{
    sub_00c0e30(pNpc);
    m_closeInFlag = 0;
}

// @func 0x00272770
bool CloseInSkill::vf_30(Unk_Npc* pNpc)
{
    if (m_closeInFlag)
        return false;
    typedef bool (*FnBool)(Unk_Npc*);
    bool b = Unk_Slot<FnBool>(pNpc, 0xc48)(pNpc);
    pNpc->m_pF18->field_840 = b * 2;
    return sub_0253a80();
}

// @func 0x002727c0
void CloseInSkill::vf_80()
{
}

// @func 0x002727d0
static Unk_SkillState* CreateCloseInState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_CloseInState(pDesc);
}

// @func 0x00272810
static Unk_SkillState* CreateZoneState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_ZoneState(pDesc);
}

// @func 0x00272850 sym=_ZN12CloseInSkillD2Ev
CloseInSkill::~CloseInSkill()
{
}

// @func 0x00272870 sym=_ZN12CloseInSkillD0Ev

// @func 0x002728a0
U32 CloseInSkill::vf_70()
{
    return 0xa0;
}

// @func 0x002728b0
float CloseInSkill::vf_90()
{
    return 1.0f;
}

// @func 0x002728c0 sym=_ZN16Unk_CloseInStateD2Ev
Unk_CloseInState::~Unk_CloseInState()
{
}

// @func 0x002728d0 sym=_ZN16Unk_CloseInStateD0Ev

// @func 0x002728e0
void Unk_CloseInState::OnEnter()
{
    DoMove();
}

// @func 0x002728f0
void Unk_CloseInState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    sub_010dfa0(pNpc->m_pBehaviors, pNpc);
}

// @func 0x00272910
// While the visible target is out of combat range, move again; true when moving.
bool Unk_CloseInState::vf_30()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_TargetEntity* pTarget = sub_009c740(pNpc);
    if (pTarget == NULL || !(pTarget->m_flags & 0x100))
        return false;
    __m128 npcPos = pNpc->m_frame.GetLocatorWs().m_pos.m;
    __m128 d = _mm_sub_ps(npcPos, Unk_EntityPos(pTarget).m);
    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    if (GetCombatParams(pNpc)->field_04 > dist)
        return false;
    DoMove();
    return true;
}

// @func 0x00272a30
void Unk_SkillState::vf_38()
{
}

// @func 0x00272a40
void Unk_SkillState::vf_40()
{
}

// @func 0x00272a50
// DoMove (string-evidence): replace the child behaviour with a move to the target
// position (in the NPC's parent space).
void Unk_CloseInState::DoMove()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_TargetEntity* pTargetEntity = sub_009c740(pNpc);
    RECON_ASSERT(pTargetEntity, "pTargetEntity", CLOSE_IN_SKILL_FILE, "DoMove", 0xa2);
    Unk_Vec4 targetPos = Unk_EntityPos(pTargetEntity);
    Unk_MoveToParams params(0);
    const Locator* pSpace = pNpc->m_frame.GetParentSpace();
    params.m_pos = UnkQ_InvRotate(pSpace->m_rot.m, _mm_sub_ps(targetPos.m, pSpace->m_pos.m));
    params.field_94 = 0;
    params.field_4c = 1;
    params.field_48 = -1.0f;
    params.field_44 = -1.0f;
    params.m_lookAim.Set(Unk_LookAimEb0());
    sub_010df00(pNpc->m_pBehaviors, pNpc);
    void* pBehavior = operator new(0x140);
    sub_010be60(pBehavior, params);
    ChangeChildBehavior(pNpc->m_pBehaviors, pNpc, pBehavior);
}

// @func 0x00272c20 sym=_ZN13Unk_ZoneStateD2Ev
Unk_ZoneState::~Unk_ZoneState()
{
}

// @func 0x00272c30 sym=_ZN13Unk_ZoneStateD0Ev

// @func 0x00272c40
// OnEnter (string-evidence): shoot while moving to a point of the zone (sub_0374d10).
void Unk_ZoneState::OnEnter()
{
    Unk_Npc* pNpc = GetNpc();
    void* pZone = sub_00b8630(pNpc);
    Unk_Vec4 moveToPosPs;
    if (!sub_0374d10(&moveToPosPs, pZone, pNpc->m_frame.GetParentSpace(), 10))
        return;
    const __m128 expMask = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 xyz = _mm_permute_ps(moveToPosPs.m, 0xa4);
    RECON_ASSERT(_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(xyz, expMask), expMask)) == 0,
                 "IsFinite(moveToPosPs)", CLOSE_IN_SKILL_FILE, "OnEnter", 0xe9);
    Unk_ShootMovingParams params;
    params.m_pos = moveToPosPs;
    params.m_lookAim.Set(Unk_LookAimF88());
    params.field_a4 = 0;
    params.field_5c = 1;
    params.field_54 = -1.0f;
    params.field_58 = -1.0f;
    sub_010dfa0(pNpc->m_pBehaviors, pNpc);
    sub_010df00(pNpc->m_pBehaviors, pNpc);
    BehaviorShootMoving* pBehavior = new BehaviorShootMoving(params);
    ChangeChildBehavior(pNpc->m_pBehaviors, pNpc, pBehavior);
}

// @func 0x00272dd0
void Unk_ZoneState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    sub_010dfa0(pNpc->m_pBehaviors, pNpc);
}

// @func 0x00272df0
// Keep zoning while sub_009f880 fails, the target is stale (sub_02725c0) and the child
// behaviour has not finished (flag 2).
bool Unk_ZoneState::vf_30()
{
    Unk_Npc* pNpc = GetNpc();
    CloseInSkill* pSkill;   // INFERRED: the callee ignores `this`; the original passes no value
    if (!sub_009f880(pNpc) && pSkill->sub_02725c0(pNpc)) {
        if (Unk_BehaviorNode* pChild = pNpc->m_pBehaviors->m_pChild)
            return ((pChild->m_flags & 2) | 1) != 3;
    }
    return false;
}

// Static data (0x15883e0): four integers set by the initialiser [V]; no readers in this TU.
struct Unk_CloseInTimes
{
    I32 a, b, c, d;
    Unk_CloseInTimes(I32 a_, I32 b_, I32 c_, I32 d_) : a(a_), b(b_), c(c_), d(d_) {}
};
Unk_CloseInTimes g_15883e0(0, 150, 300, 300);
Unk_SkillStateDesc g_15883f0(CreateCloseInState, "CloseIn", 3);
Unk_SkillStateDesc g_1588408(CreateZoneState, "Zone", 3);

// @func 0x00272e40 sym=_GLOBAL__sub_I_close_in_skill.cpp
// Static initialiser of the three objects above.
