// t1ps4/src/game/ai/skill/flank-skill.cpp (TU 276, 0x24b780..0x24ce7b, 33 functions).
// Reconstruction by o55-gai-15.  Path from the assert strings (KickNavigationAnalysis 0x24c0c0,
// Eval 0x24c920).
//
// FlankSkill (vtable 0x1497780, address point 0x1497790; base Unk_Skill, unk/game-skill.h): the
// NPC flanks its current target entity.  It holds role 1 of the NPC's coordinator (+0xec0) while
// active and keeps the target's combat vector (sub_00b6af0), a static path search
// (BeginStaticPathFind, started by npc.cpp through KickNavigationAnalysis and collected by
// GatherNavigationAnalysis through sub_024c360) and its result path.  Two states:
//   Advance (vtable 0x1497850, descriptor g_15878a8): move to the post assigned by the post
//           selector 8 (12 with combat params +0x17), then go to Cover;
//   Cover   (vtable 0x14978a8, descriptor g_15878c0): take cover (BehaviorCover) and decide when
//           to advance again.
//
// Names with image evidence: FlankSkill (name passed to the base constructor), Advance / Cover
// (state names), KickNavigationAnalysis and Eval (assert function names), m_bCombatVectorValid
// (assert expression).  The other member names and the state class names are placeholders.
// The skill slot layout is the base's (relocations 0x1497790..0x1497848): this TU overrides the
// destructors, +0x28..+0x48, +0x70, +0x78, +0x80 and +0x90.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"          // Process, Clock, Unk_ProcessFromHandle, sub_0a71ca0, sub_0a80bb0
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_InvRotate
#include "unk/simd-vec.h"
#include "unk/game-object.h"      // Character, NdLocatableObject
#include "unk/behavior.h"         // Behavior, Unk_Npc, Unk_NpcAsCharacter
#include "unk/behavior-params.h"  // BehaviorMoveTo, BehaviorCover
#include "unk/game-ai.h"          // target entity, GetCombatParams, look/aim modes, npc.cpp helpers
#include "unk/gamelib-script.h"   // sub_0bebb00
#include "unk/ai-coordinator.h"   // Coordinator, AiThreatGroup
#include "unk/ailib.h"            // Unk_AiPostRef
#include "unk/nav.h"              // Unk_StaticPathFindParams, Unk_PathFindResults, Unk_PathWaypoints
#include "unk/game-net.h"         // Unk_NetHandleOf
#include "unk/common-audio.h"     // NpcAndNearestAlly, sub_00173a0, g_1565d90
#include "unk/sfx-process.h"      // sub_0703250
#include "unk/game-skill.h"       // Unk_Skill, Unk_SkillState, Unk_SkillStateDesc

#define FLANK_SKILL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/flank-skill.cpp"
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
static inline Coordinator* Unk_NpcCoordinator(Unk_Npc* pNpc)   // +0xec0 [V] (roles 1, 2, 10 used here)
{
    return *(Coordinator**)((U8*)pNpc + 0xec0);
}
static inline Behavior* Unk_NpcBehavior(Unk_Npc* pNpc)   // +0xf00 the root behaviour [V]
{
    return *(Behavior**)((U8*)pNpc + 0xf00);
}
static inline I32 Unk_NpcF08(Unk_Npc* pNpc)   // +0xf08 [V] a clock frame stamp [I]
{
    return *(I32*)((U8*)pNpc + 0xf08);
}
static inline U8* Unk_NpcF18(Unk_Npc* pNpc)   // +0xf18 [V] object with an I32 at +0x840
{
    return *(U8**)((U8*)pNpc + 0xf18);
}
static inline I32& Unk_NpcF98(Unk_Npc* pNpc)   // +0xf98 [V] set to the clock frame by Advance's Eval
{
    return *(I32*)((U8*)pNpc + 0xf98);
}
static inline void* Unk_Npc1000(Unk_Npc* pNpc)   // +0x1000 [V] tested against NULL; role UNRESOLVED
{
    return *(void**)((U8*)pNpc + 0x1000);
}
static inline I32 Unk_Npc600Stamp(Unk_Npc* pNpc)   // (+0x600)->+0x21c [V] a clock frame stamp; role UNRESOLVED
{
    return *(I32*)(*(U8**)((U8*)pNpc + 0x600) + 0x21c);
}
// Combat params byte +0x14 [V 0x24b8c1] (Unk_NpcCombatParams declares +0x17 and +0x18 only).
static inline bool Unk_CombatParams14(const Unk_NpcCombatParams* p)
{
    return *((const U8*)p + 0x14) != 0;
}
// Slot +0x850 of the NPC [V 0x24ba8b, 0x24bdf1]: the NPC's override returns an object whose +0x08 is
// compared with 0xac710200 (Character::vf_850 in unk/game-object.h is the base, returning 0).
struct Unk_Npc850
{
    U8  pad_00[8];
    U32 field_08;   // +0x08 [V]
};
static inline Unk_Npc850* Unk_NpcVf850(Unk_Npc* pNpc)
{
    typedef Unk_Npc850* (*Fn)(Unk_Npc*);
    return Unk_VirtualSlot<Fn>(pNpc, 0x850)(pNpc);
}

// Horizontal (XZ) squared distance from a position to the process of the target's +0x10 handle.
// The original does not test the process for NULL.
static inline float Unk_TargetDistXzSq(Unk_AiEntity* pTarget)
{
    Unk_Vec4 targetPos = sub_020cc60(pTarget);
    Process* pProc = Unk_ProcessFromHandle(pTarget->field_10.m_pRec, pTarget->field_10.m_id);
    __m128 d = _mm_sub_ps(targetPos.m, static_cast<NdLocatableObject*>(pProc)->m_boundFrame.GetLocatorWs().m_pos.m);
    d = _mm_mul_ps(d, d);
    return _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d)));
}

// ---------------------------------------------------------------------------

class FlankSkill : public Unk_Skill
{
public:
    FlankSkill();
    virtual ~FlankSkill();
    virtual bool Think(Unk_Npc* pNpc);
    virtual bool vf_30(Unk_Npc* pNpc);
    virtual void OnEnter(Unk_Npc* pNpc);
    virtual void OnExit(Unk_Npc* pNpc);
    virtual void vf_48(Unk_Npc* pNpc);
    virtual U32  vf_70();
    virtual const char* GetStateName();
    virtual void  vf_80();
    virtual float vf_90(Unk_Npc* pNpc, U32 key);

    bool sub_024b870(Unk_Npc* pNpc);
    void GoCover();
    void GoAdvance();
    void KickNavigationAnalysis(const Unk_StaticPathFindParams& params);
    void sub_024c360();

    I32                      m_savedF18_840;          // +0x080 [V] npc (+0xf18)->+0x840 saved by OnEnter, restored by OnExit
    Unk_CombatVector         m_combatVector;          // +0x090 [V] filled by OnEnter (sub_00b6af0)
    Unk_PathWaypoints        m_path;                  // +0x0b0 [V] copied from the search results by sub_024c360
    Unk_PathFindResults*     m_pPathFind;             // +0x4c0 [V] pending static search
    Unk_StaticPathFindParams m_pathParams;            // +0x4d0 [V] parameters of the last search
    U8                       m_flag0 : 1;             // +0x780 bit 0 [V] set by vf_48; vf_30 fails while set
    U8                       m_bCombatVectorValid : 1;   //    bit 1 [N assert]
    U8                       m_pathValid : 1;         //       bit 2 [V] the last search found a path [I]
};

// Advance and Cover share the empty slots +0x38 / +0x40 (0x24c630, 0x24c640): an intermediate
// class of this file [I].
class Unk_FlankState : public Unk_SkillState
{
public:
    Unk_FlankState() {}
    virtual void vf_38();
    virtual void vf_40();
};

class Unk_FlankAdvanceState : public Unk_FlankState
{
public:
    Unk_FlankAdvanceState(const Unk_SkillStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~Unk_FlankAdvanceState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool Eval();

    bool sub_024c650(Unk_Npc* pNpc);

    U8 m_moving;   // +0x1c [V] set once the move to the post has started [I]
};

class Unk_FlankCoverState : public Unk_FlankState
{
public:
    Unk_FlankCoverState(const Unk_SkillStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~Unk_FlankCoverState();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool Eval();
};

extern Unk_SkillStateDesc g_15878a8;   // Advance
extern Unk_SkillStateDesc g_15878c0;   // Cover
extern U8 g_15878a0;                   // [V] read by sub_024b870: flanking disabled while set [I]; never written in this TU

// @func 0x0024b780 sym=_ZN10FlankSkillC2Ev
// Caller sub_0275ab0.  The member stores are the inlined constructors of the path (count 0) and
// of the search parameters (null poly handles, +0x1f4 = -1).
FlankSkill::FlankSkill() : Unk_Skill("FlankSkill")
{
    m_path.m_count = 0;
    m_pathParams.field_040[0].m_index = 0;
    m_pathParams.field_040[0].m_iPoly = 0;
    m_pathParams.field_040[0].m_unique = 0;
    m_pathParams.field_040[1].m_index = 0;
    m_pathParams.field_040[1].m_iPoly = 0;
    m_pathParams.field_040[1].m_unique = 0;
    m_pathParams.field_1f4 = -1;
    m_pathParams.field_2a0[0].m_index = 0;
    m_pathParams.field_2a0[0].m_iPoly = 0;
    m_pathParams.field_2a0[0].m_unique = 0;
    m_pathParams.field_2a0[1].m_index = 0;
    m_pathParams.field_2a0[1].m_iPoly = 0;
    m_pathParams.field_2a0[1].m_unique = 0;
    m_flag0 = 0;
}

// @func 0x0024b840
const char* FlankSkill::GetStateName()
{
    const char* name = m_fsm.m_pState ? ((const Unk_SkillStateDesc*)m_fsm.m_pState->field_10)->m_name : NULL;
    return name ? name : "<no state>";
}

// @func 0x0024b870
// May the NPC flank: it has a target and a coordinator, g_15878a0 is clear; it holds role 10 of the
// coordinator unless (combat params +0x14 and more than one group member) or combat params +0x17;
// the target is of kind 3 or 4 and its stamp sub_020d070(1) at least 600 frames old; Npc +0x1000
// is NULL; the target's +0x38 process resolves, is of type 0xf7eda26f, and has a combat vector.
// `this` is unused.
bool FlankSkill::sub_024b870(Unk_Npc* pNpc)
{
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    Coordinator* pCoord = Unk_NpcCoordinator(pNpc);
    Unk_AiEntity* pTarget = sub_009c740(pChar);
    if (pTarget == NULL || pCoord == NULL || g_15878a0)
        return false;
    bool manyMembers = Unk_CombatParams14(GetCombatParams(pChar)) ? pCoord->m_group.sub_01d4ff0() > 1 : false;
    if (!(manyMembers | GetCombatParams(pChar)->field_17) && !pCoord->sub_01e2480(pChar, 10))
        return false;
    if ((U32)(pTarget->field_48 - 3) > 1)
        return false;
    if (sub_020c9f0(pTarget, sub_020d070(pTarget, 1)).m_value < 600)
        return false;
    if (Unk_Npc1000(pNpc) != NULL)
        return false;
    Process* pProc = Unk_ProcessFromHandle(pTarget->field_38.m_pRec, pTarget->field_38.m_id);
    if (pProc == NULL)
        return false;
    if (!sub_0bebb00(pProc->field_38, 0xf7eda26f))
        return false;
    Unk_ProcessHandle h;
    h.m_pRec = pProc->m_pHandle;
    h.m_id = pProc->field_8c;
    Unk_CombatVector cv;
    return sub_00b6af0(pChar, h, &cv);
}

// @func 0x0024ba30
// Can enter: sub_024b870 holds, sub_009f880 holds, sub_00ba380 does not; the target is not
// sub_020ec50 (unless combat params +0x17); not within 6 m (XZ) of the target's +0x10 process
// (unless combat params +0x17); coordinator role 2 empty and sub_01df3e0 false; then whether the
// coordinator lets the NPC take role 1 (vf_70 == 1).
bool FlankSkill::Think(Unk_Npc* pNpc)
{
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    AiThreatGroup* pThreats = sub_021de90(Unk_NpcKnowledge(pChar));   // result unused in the original
    (void)pThreats;
    Unk_AiEntity* pTarget = sub_009c740(pChar);
    if (!sub_024b870(pNpc))
        return false;
    if (!sub_009f880(pChar))
        return false;
    if (sub_00ba380(pChar))
        return false;
    Unk_NpcVf850(pNpc);   // result unused in the original
    if (sub_020ec50(pTarget) && !GetCombatParams(pChar)->field_17)
        return false;
    if (36.0f > Unk_TargetDistXzSq(pTarget) && !GetCombatParams(pChar)->field_17)
        return false;
    Coordinator* pCoord = Unk_NpcCoordinator(pNpc);
    if (pCoord->sub_01e31f0(2))
        return false;
    if (sub_01df3e0(pCoord))
        return false;
    I32 minAge = (I32)0xc0000000;
    return pCoord->vf_70(pChar, 1, &minAge) == 1;
}

// @func 0x0024bbd0
// Start flanking: fetch the target's combat vector, reset the look/aim mode, save and set the
// NPC's +0xf18 mode (2), mark the target (flag 0x4000000), reset the post selector, take role 1,
// start a dialogue request (0x4cdd43c4 with an ally near, else 0x63a7d5fa) and enter Cover when
// the NPC's slot +0x850 object has id 0xac710200, else Advance.  No NULL check on the target.
void FlankSkill::OnEnter(Unk_Npc* pNpc)
{
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    Unk_AiEntity* pTarget = sub_009c740(pChar);
    Process* pProc = Unk_ProcessFromHandle(pTarget->field_38.m_pRec, pTarget->field_38.m_id);
    m_bCombatVectorValid = sub_00b6af0(pChar, Unk_NetHandleOf(pProc), &m_combatVector);
    sub_00c0d00(pChar, "", 0, "", 3);
    sub_00c0e20(pChar);
    // npc.h GetConfiguration (assert line 0x303), inlined.
    RECON_ASSERT(*(U8**)((U8*)pNpc + 0xf30), "m_pConfiguration", NPC_H, "GetConfiguration", 0x303);
    **(U8**)((U8*)pNpc + 0xf30) |= 4;
    U8* pF18 = Unk_NpcF18(pNpc);
    m_savedF18_840 = *(I32*)(pF18 + 0x840);
    *(I32*)(pF18 + 0x840) = 2;
    *(U32*)((U8*)pTarget + 0x1fc) |= 0x4000000;
    m_flag0 = 0;
    m_pathValid = 0;
    m_pPathFind = NULL;
    sub_08681a0(pChar)->field_38 = 2;
    ResetSelector(pChar, GetCombatParams(pChar)->field_17 ? 0xc : 8, true);
    if (Coordinator* pCoord = Unk_NpcCoordinator(pNpc))
        pCoord->sub_01e3080(pChar, 1);
    NpcAndNearestAlly sel(pChar, 2, 0.0f, 0.0f);
    sub_00173a0(g_1565d90, sel.m_numSpeakers >= 2 ? 0x4cdd43c4 : 0x63a7d5fa, &sel, NULL, NULL);
    Unk_Npc850* p850 = Unk_NpcVf850(pNpc);
    if (p850 != NULL && p850->field_08 == 0xac710200)
        m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878c0, NULL, 0);
    else
        m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878a8, NULL, 0);
}

// @func 0x0024be40
// No callers or table references.
void FlankSkill::GoCover()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878c0, NULL, 0);
}

// @func 0x0024be60
// No callers or table references.
void FlankSkill::GoAdvance()
{
    m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878a8, NULL, 0);
}

// @func 0x0024be80
void FlankSkill::vf_48(Unk_Npc* pNpc)
{
    m_flag0 = 1;
}

// @func 0x0024be90
void FlankSkill::OnExit(Unk_Npc* pNpc)
{
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    sub_08681a0(pChar)->field_38 = 0;
    I32* pF18_840 = (I32*)(Unk_NpcF18(pNpc) + 0x840);
    *pF18_840 = m_savedF18_840;
    sub_00c0e30(pChar);
    m_flag0 = 0;
    m_bCombatVectorValid = 0;
    m_pathValid = 0;
    if (Coordinator* pCoord = Unk_NpcCoordinator(pNpc)) {
        pCoord->sub_01e3100(pChar, 10);
        pCoord->sub_01e3100(pChar, 1);
    }
}

// @func 0x0024bf10
// Update: false when sub_024b870 fails.  With combat params +0x17, more than 10 s after the NPC's
// +0xf08 stamp, and a target whose sub_020ca10(-1) stamp is at least 151 frames old: send event
// 0xcf2b8111 to the NPC itself and spawn sound 0x51fd83f5 at its position.  Then false while
// m_flag0 is set, else the base state update.
bool FlankSkill::vf_30(Unk_Npc* pNpc)
{
    if (!sub_024b870(pNpc))
        return false;
    if (pNpc != NULL && GetCombatParams(Unk_NpcAsCharacter(pNpc))->field_17) {
        I32 frames = Unk_NpcClockFrame(pNpc) - Unk_NpcF08(pNpc);
        Unk_AiEntity* pTarget = sub_009c740(Unk_NpcAsCharacter(pNpc));
        if (pTarget != NULL && (float)frames / 300.0f > 10.0f &&
            sub_020c9f0(pTarget, sub_020ca10(pTarget, -1)).m_value >= 0x97) {
            Unk_BoxedValue p0, p1, p2, p3, ret;
            p0.m_value = 0;
            p0.m_type = 0;
            p1.m_value = 0;
            p1.m_type = 0;
            p2.m_value = 0;
            p2.m_type = 0;
            p3.m_value = 0;
            p3.m_type = 0;
            Process* pSelf = Unk_NpcAsProcess(pNpc);
            sub_0a71ca0(&ret, NULL, 0, 0xcf2b8111, pSelf->m_pHandle, pSelf->field_8c, &p0, &p1, &p2, &p3);
            Locator loc = Unk_NpcFrame(pNpc).GetLocatorWs();
            alignas(16) U8 info[0x220];   // sound-process spawn info (sfx-process.cpp) [I size]
            sub_0703250(info, 0x51fd83f5, loc.m_pos, 0);
            sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        }
    }
    if (m_flag0)
        return false;
    return sub_0253a80();
}

// @func 0x0024c0c0
// Name: KickNavigationAnalysis [string-evidence: assert function name].  Caller sub_00b6100
// (npc.cpp).  Start a static path search and keep its parameters.
void FlankSkill::KickNavigationAnalysis(const Unk_StaticPathFindParams& params)
{
    RECON_ASSERT(m_bCombatVectorValid, "m_bCombatVectorValid", FLANK_SKILL_FILE, "KickNavigationAnalysis", 0xf3);
    m_pPathFind = BeginStaticPathFind(params, "", 0, "", 3);
    // The aligned blocks leave gaps at +0x004, +0x1b4, +0x1f8, +0x264 and +0x28c.
    m_pathParams.field_000 = params.field_000;
    auto copy = [&](U32 start, U32 end) {
        __builtin_memmove((U8*)&m_pathParams + start, (const U8*)&params + start, end - start);
    };
    copy(0x010, 0x1b4);
    copy(0x1c0, 0x1f8);
    copy(0x200, 0x264);
    copy(0x270, 0x28c);
    copy(0x290, 0x2b0);
}

// @func 0x0024c360
// Caller GatherNavigationAnalysis (0x9fc30).  Wait for the pending search, keep its path when one
// was found (results +0x421), and forget the search.
void FlankSkill::sub_024c360()
{
    if (m_pPathFind) {
        sub_0899850(m_pPathFind);
        const Unk_PathFindResults* pResults = m_pPathFind;
        if (pResults->field_421) {
            m_pathValid = 1;
            m_path.m_count = pResults->m_count;
            for (I32 i = 0; i < Unk_PathWaypoints::kMaxCount; i++)
                m_path.m_points[i] = pResults->m_points[i];
        } else {
            m_pathValid = 0;
        }
    }
    m_pPathFind = NULL;
}

// @func 0x0024c3f0
void FlankSkill::vf_80()
{
}

// @func 0x0024c400
// The Advance state's create function (registered with g_15878a8).
static Unk_SkillState* CreateFlankAdvanceState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_FlankAdvanceState(pDesc);
}

// @func 0x0024c440
// The Cover state's create function (registered with g_15878c0).
static Unk_SkillState* CreateFlankCoverState(const Unk_SkillStateDesc* pDesc, void* pBuf)
{
    return new Unk_FlankCoverState(pDesc);
}

// @func 0x0024c480 sym=_ZN10FlankSkillD2Ev
FlankSkill::~FlankSkill()
{
}

// @func 0x0024c4a0 sym=_ZN10FlankSkillD0Ev

// @func 0x0024c4d0
U32 FlankSkill::vf_70()
{
    return 0xa0;
}

// @func 0x0024c4e0
float FlankSkill::vf_90(Unk_Npc* pNpc, U32 key)
{
    return 1.0f;
}

// @func 0x0024c4f0 sym=_ZN21Unk_FlankAdvanceStateD2Ev
Unk_FlankAdvanceState::~Unk_FlankAdvanceState()
{
}

// @func 0x0024c500 sym=_ZN21Unk_FlankAdvanceStateD0Ev

// @func 0x0024c510
void Unk_FlankAdvanceState::OnEnter()
{
    m_moving = 0;
}

// @func 0x0024c520
void Unk_FlankAdvanceState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_NpcBehavior(pNpc)->DestroyChildBehavior(pNpc);
}

// @func 0x0024c540
// Set the NPC's move index (sub_086a1d0: 2 when its position passes sub_00ba700 and fails
// sub_00ba7e0, or with combat params +0x17; else 1).  Once moving: go to Cover when the child
// behaviour is gone or has failed / completed; true.  Otherwise start the move (sub_024c650); when
// that fails, stamp Npc +0xf98 with the clock frame and return false.
bool Unk_FlankAdvanceState::Eval()
{
    Unk_Skill* pSkill = m_pOwner;
    Unk_Npc* pNpc = pSkill->m_pOwner;
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    Unk_Vec4 pos = Unk_NpcFrame(pNpc).GetLocatorWs().m_pos;
    I32 index = ((sub_00ba700(pChar, pos) && !sub_00ba7e0(pChar, pos)) || GetCombatParams(pChar)->field_17) ? 2 : 1;
    sub_086a1d0(pChar, index, -1);
    if (m_moving) {
        Behavior* pChild = Unk_NpcBehavior(pNpc)->m_pChildBehavior;
        if (pChild == NULL || pChild->m_status == Behavior::kStatusFailed ||
            pChild->m_status == Behavior::kStatusCompleted)
            pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878c0, NULL, 0);
        return true;
    }
    if (sub_024c650(pNpc))
        return true;
    Unk_NpcF98(pNpc) = Unk_NpcClockFrame(pNpc);
    return false;
}

// @func 0x0024c630
void Unk_FlankState::vf_38()
{
}

// @func 0x0024c640
void Unk_FlankState::vf_40()
{
}

// @func 0x0024c650
// Move to the post assigned by selector 8 (12 with combat params +0x17).  True when the selector
// is not set (nothing to do) or the move was started; false when the assigned post is not valid.
bool Unk_FlankAdvanceState::sub_024c650(Unk_Npc* pNpc)
{
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    I32 selector = GetCombatParams(pChar)->field_17 ? 0xc : 8;
    bool result = true;
    if (sub_00c2390(pChar, selector)) {
        Unk_AiPostRef post = GetAssignedPost(pChar, selector);
        if (sub_06dab00(&post)) {
            Unk_AiPostRef postCopy;
            sub_06da320(&postCopy, &post);
            sub_00c2630(pChar, &postCopy);
            BehaviorMoveTo::Params params(0);
            params.m_hAp = Unk_ApHandle(sub_06da880(&post));
            const Locator* pSpace = Unk_NpcFrame(pNpc).GetParentSpace();
            Unk_Vec4 postPos = sub_06da820(&post);
            params.m_pos.m = UnkQ_InvRotate(pSpace->m_rot.m, _mm_sub_ps(postPos.m, pSpace->m_pos.m));
            params.field_94 = 0;
            params.m_lookAim = Unk_LookAimMode_1494f88();
            params.field_48 = -1.0f;
            params.field_44 = -1.0f;
            params.field_4c = 1;
            Unk_NpcBehavior(pNpc)->sub_010df00(pNpc);
            BehaviorMoveTo* pBehavior = new BehaviorMoveTo(&params);
            Unk_NpcBehavior(pNpc)->ChangeChildBehavior(pNpc, pBehavior);
            m_moving = 1;
        } else {
            result = false;
        }
    }
    return result;
}

// @func 0x0024c870 sym=_ZN19Unk_FlankCoverStateD2Ev
Unk_FlankCoverState::~Unk_FlankCoverState()
{
}

// @func 0x0024c880 sym=_ZN19Unk_FlankCoverStateD0Ev

// @func 0x0024c890
void Unk_FlankCoverState::OnEnter()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_NpcBehavior(pNpc)->sub_010df00(pNpc);
    BehaviorCover::Params params;
    BehaviorCover* pBehavior = new BehaviorCover(&params);
    Unk_NpcBehavior(pNpc)->ChangeChildBehavior(pNpc, pBehavior);
}

// @func 0x0024c900
void Unk_FlankCoverState::OnExit()
{
    Unk_Npc* pNpc = GetNpc();
    Unk_NpcBehavior(pNpc)->DestroyChildBehavior(pNpc);
}

// @func 0x0024c920
// Name: Eval [string-evidence: assert function name].  False (leave the skill [I]) unless the NPC
// is the ideal member for role 1, the target is not sub_020ec50 (unless combat params +0x17), at
// least 6 m away (XZ), role 2 is empty and sub_01df3e0 is false.  Then: back to Advance when
// sub_00c2730 fails and the post selector is set.  When sub_01df3e0 holds or the target is within
// 7 m, ask for role 2 (ShouldApproach, vf_70) and return false.  Otherwise restart the cover
// behaviour when it ended (or go to Advance when it failed with reason 0x281a29c5), and go to
// Advance after more than 6000 frames since the (+0x600)->+0x21c stamp, or without combat params
// +0x17 after 1201 frames, or (601 frames and the threat group's sub_01ffe00, or the target's
// sub_020ca10(-1) stamp at least 601 frames old) - unless smoke (sub_021c6b0) or sub_00ba380.
bool Unk_FlankCoverState::Eval()
{
    Unk_Skill* pSkill = m_pOwner;
    Unk_Npc* pNpc = pSkill->m_pOwner;
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    AiThreatGroup* pThreats = sub_021de90(Unk_NpcKnowledge(pChar));
    Coordinator* pCoord = Unk_NpcCoordinator(pNpc);
    Unk_AiEntity* pTarget = sub_009c740(pChar);
    if (!pCoord->sub_01e2fc0(pChar, 1))
        return false;
    if (sub_020ec50(pTarget) && !GetCombatParams(pChar)->field_17)
        return false;
    if (36.0f > Unk_TargetDistXzSq(pTarget))
        return false;
    if (pCoord->sub_01e31f0(2))
        return false;
    if (sub_01df3e0(pCoord))
        return false;
    bool combat17 = GetCombatParams(pChar)->field_17;
    if (!sub_00c2730(pChar) && sub_00c2390(pChar, combat17 ? 0xc : 8)) {
        pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878a8, NULL, 0);
        return true;
    }
    Behavior* pChild = Unk_NpcBehavior(pNpc)->m_pChildBehavior;
    if (sub_01df3e0(pCoord) || 49.0f > Unk_TargetDistXzSq(pTarget)) {
        if (!ShouldApproach(pCoord, pChar))
            return false;
        I32 minAge = 0;
        if (pCoord->vf_70(pChar, 2, &minAge) == 1)
            pCoord->sub_01e3080(pChar, 2);
        return false;
    }
    if (pChild == NULL || pChild->m_status == Behavior::kStatusFailed ||
        pChild->m_status == Behavior::kStatusCompleted) {
        // Original bug: without a child behaviour the reason is read through NULL (load from 0xc).
        U32 reason = pChild->field_0c;
        if (reason == 0) {
            RECON_ASSERT(!"Jason wants to know if/when this happens",
                         "!\"Jason wants to know if/when this happens\"", FLANK_SKILL_FILE, "Eval", 0x207);
        } else if (reason == 0x281a29c5) {
            pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878a8, NULL, 0);
            return true;
        }
        Unk_NpcBehavior(pNpc)->DestroyChildBehavior(pNpc);
        Unk_NpcBehavior(pNpc)->sub_010df00(pNpc);
        BehaviorCover::Params params;
        BehaviorCover* pBehavior = new BehaviorCover(&params);
        Unk_NpcBehavior(pNpc)->ChangeChildBehavior(pNpc, pBehavior);
    }
    I32 frames = Unk_NpcClockFrame(pNpc) - Unk_Npc600Stamp(pNpc);
    void* pKnowledge = Unk_NpcKnowledge(pChar);
    Unk_Vec4 targetPos = sub_020b6c0(pTarget, sub_020cc60(pTarget));
    if (sub_021c6b0(pKnowledge, &targetPos))
        return true;
    if (sub_00ba380(pChar))
        return true;
    if (frames >= 0x4b1) {
        const Unk_NpcCombatParams* pParams = GetCombatParams(pChar);
        if (frames <= 0x1770 && pParams->field_17)
            return true;
    } else {
        if (!((frames >= 0x259 && pThreats->sub_01ffe00()) ||
              sub_020c9f0(pTarget, sub_020ca10(pTarget, -1)).m_value >= 0x259))
            return true;
        if (GetCombatParams(pChar)->field_17)
            return true;
    }
    pSkill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&g_15878a8, NULL, 0);
    return true;
}

// Static data (0x1587890): four integers set by the initialiser [V]; no readers in this TU (the
// same values as close-in-skill.cpp's g_15883e0).  Type UNRESOLVED.
struct Unk_FlankTimes
{
    I32 a, b, c, d;
    Unk_FlankTimes(I32 a_, I32 b_, I32 c_, I32 d_) : a(a_), b(b_), c(c_), d(d_) {}
};
static Unk_FlankTimes g_1587890(0, 150, 300, 300);
U8 g_15878a0;
Unk_SkillStateDesc g_15878a8(CreateFlankAdvanceState, "Advance", 3);
Unk_SkillStateDesc g_15878c0(CreateFlankCoverState, "Cover", 3);

// @func 0x0024ce10 sym=_GLOBAL__sub_I_flank_skill.cpp
// Static initialiser of the objects above (g_15878a0 is zero-initialised).
