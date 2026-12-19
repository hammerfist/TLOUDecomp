// t1ps4/src/game/ai/behavior/behavior-melee-approach.cpp (TU 148, 0x119e10..0x11d6ab, 54 functions;
// 54 reconstructed). Reconstruction by o55-gbeh-8 and pending3.  Path from the
// assert file string in CreateMeleeAdvanceBehavior; class names from the type records
// "BehaviorMeleeAdvanceSimple", "BehaviorMeleeFrenzyIntro", "BehaviorMeleeFrenzyOutro",
// "BehaviorMeleeAdvanceFrenzy", "BehaviorMeleeAdvanceFrenzySequence", "BehaviorMeleeAdvanceBloater"
// (docs/structures/type-system.md; Simple, Intro, Outro and the Sequence register with the parent
// "Behavior", Frenzy and Bloater with "BehaviorMeleeAdvanceSimple").
//
// CreateMeleeAdvanceBehavior builds the behaviour an AI skill runs to close in for a melee attack
// on m_hTarget of its Unk_MeleeAdvanceConfig (unk/behavior.h):
//   * BehaviorMeleeAdvanceSimple (type id 0xb71bb8a3, vt 0x1482a88, 0x80 bytes): moves to the
//     target's position (sub_011a4e0, else the target's locator) with a move mode from the
//     settings record (+0x18: 0, 1, 2), looks at the target, and runs the settings' script lambda
//     +0x10 with (npc user id, target user id).  The update fails when the target changes, and
//     ends (fail 0x7407ef45) once sub_011abe0 says the attack may start.
//   * BehaviorMeleeAdvanceBloater (vt 0x1482d58): Simple with the nav character's float +0x770+0xac
//     replaced by the settings' +0x48 while it runs.
//   * BehaviorMeleeAdvanceFrenzySequence (type id 0xa56f088c, vt 0x1482cc8, 0x98 bytes): runs its
//     three preallocated children in turn: BehaviorMeleeFrenzyIntro (0xbb810364, 0x38 bytes),
//     BehaviorMeleeAdvanceFrenzy (Simple's type id, vt 0x1482c38) and BehaviorMeleeFrenzyOutro
//     (0x67e6483a, 0x38 bytes).  Intro/Outro drive the NPC controller at +0x610 -> +8 -> +0x90.
//
#include <stddef.h>
#include <stdint.h>
#include <math.h>                 // acosf

#include "unk/static-init.h"
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/game-object.h"      // NdLocatableObject, NdGameObject, sub_07dcc00
#include "unk/nav.h"              // Unk_NavControl
#include "unk/ndlib-util.h"       // Unk_TypeRecord
#include "unk/ndlib-io.h"         // sub_0a75080, sub_0a750e0, sub_0a75130
#include "unk/script.h"           // EvalEx
#include "unk/anim-layer.h"       // sub_09fad80, sub_09cd890
#include "unk/gamelib-script.h"   // sub_0bebb00
#include "unk/ai-controller.h"    // Unk_NavCharacter, sub_08682a0, sub_086a250, sub_086b7d0
#include "unk/game-ai.h"
#include "unk/game-player.h"      // g_15f8988, sub_05b1b60, sub_05b2d60
#include "unk/behavior.h"

#define BEHAVIOR_MELEE_APPROACH_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-melee-approach.cpp"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kMeleeAdvanceSimpleTypeId   = 0xb71bb8a3;
static const U32 kMeleeFrenzyIntroTypeId     = 0xbb810364;
static const U32 kMeleeFrenzyOutroTypeId     = 0x67e6483a;
static const U32 kMeleeFrenzySequenceTypeId  = 0xa56f088c;

// The record at Unk_MeleeAdvanceConfig::m_pSettings (a script/DC record [I]); only the fields
// read in this TU.  Names [I].
struct Unk_MeleeAdvanceSettings
{
    U32                     m_id;          // +0x00 [V] passed to the melee magnet (sub_05b2d60)
    U8                      field_04;      // +0x04 [V] with Simple::field_51: complete in the update
    U8                      pad_05[0x0b];
    const Unk_ScriptLambda* field_10;      // +0x10 [V] run on start with (npc, target) user ids
    I32                     field_18;      // +0x18 [V] move mode 0, 1 or 2 (other: fail 0x1c5350b5)
    U8                      pad_1c[0x10];
    U32                     listId;        // +0x2c [V] animation list
    const Unk_ScriptLambda* field_30;      // +0x30 [V] (sub_011abe0)
    U8                      field_38;      // +0x38 [V] skip the npc check sub_00a0900 on start
    U8                      pad_39[0x0c];
    U8                      field_45;      // +0x45 [V] frenzy: plain Simple instead of the sequence
    U8                      pad_46;
    U8                      field_47;      // +0x47 [V] use entity direction
    float                   field_48;      // +0x48 [V] Bloater: nav value while running (> 0)
    U8                      field_4c;      // +0x4c [V] also switch the +0x610 slot +0x30 object
};

// Target position returned through a hidden pointer by sub_011a4e0 [V 0x119fbd]. [I] type
struct Unk_MeleeAdvanceTarget
{
    Unk_Vec4 m_pos;     // +0x00
    bool     m_valid;   // +0x10
};

// NPC members used here (the Npc layout lives with npc.cpp, TU 105). [V]
static inline void* Unk_NpcKnowledge(Unk_Npc* pNpc)   // +0xf40
{
    return *(void**)((U8*)pNpc + 0xf40);
}
static inline Process* Unk_NpcTargetProcess(Unk_Npc* pNpc)   // slot +0xb90 [V]
{
    typedef Process* (*Fn)(Unk_Npc*);
    return Unk_VirtualSlot<Fn>(pNpc, 0xb90)(pNpc);
}
// The controller at npc +0x610 -> +8 -> +0x90 [V]; slots +0x60, +0xc0 (bool), +0xc8, +0xd0.
static inline void* Unk_NpcCtrl90(Unk_Npc* pNpc)
{
    return *(void**)(*(U8**)(*(U8**)((U8*)pNpc + 0x610) + 8) + 0x90);
}
static inline NdLocatableObject* Unk_NpcAsLocatable(Unk_Npc* pNpc)
{
    return (NdLocatableObject*)(void*)pNpc;
}
static inline bool Unk_HandleValid(const Unk_ProcessHandle& h)
{
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id;
}

// ---------------------------------------------------------------------------
class BehaviorMeleeAdvanceSimple : public Behavior
{
public:
    BehaviorMeleeAdvanceSimple(const Unk_MeleeAdvanceConfig* pConfig);
    virtual ~BehaviorMeleeAdvanceSimple();
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent);   // 0x11b4f0
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);
    virtual const char* vf_68();

    static void* TypeFactory(void* pParams, void* pMem);
    Unk_AiEntity* sub_011a4c0(Unk_Npc* pNpc);
    Unk_MeleeAdvanceTarget sub_011a4e0(Unk_Npc* pNpc, Unk_AiEntity* pEntity);
    bool sub_011abe0(Unk_Npc* pNpc, Process* pOther, void* pArg);

    Unk_Vec4               field_40;   // +0x40 [V] move target (world space)
    U8                     field_50;   // +0x50 [V] fail 0x84b62d46 in the update (set by 0x11b4f0 [I])
    U8                     field_51;   // +0x51 [V] complete in the update when settings +0x04
    Unk_MeleeAdvanceConfig m_config;   // +0x58 [V]
    I32                    field_78;   // +0x78 [V] move mode used on start
};   // 0x80 [V]

class BehaviorMeleeAdvanceFrenzy : public BehaviorMeleeAdvanceSimple
{
public:
    BehaviorMeleeAdvanceFrenzy(const Unk_MeleeAdvanceConfig* pConfig) : BehaviorMeleeAdvanceSimple(pConfig) {}
    virtual ~BehaviorMeleeAdvanceFrenzy();
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);
    static void* TypeFactory(void* pParams, void* pMem);
};

class BehaviorMeleeAdvanceBloater : public BehaviorMeleeAdvanceSimple
{
public:
    BehaviorMeleeAdvanceBloater(const Unk_MeleeAdvanceConfig* pConfig) : BehaviorMeleeAdvanceSimple(pConfig) {}
    virtual ~BehaviorMeleeAdvanceBloater();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);   // 0x11d150
    static void* TypeFactory(void* pParams, void* pMem);

    float field_7c;   // +0x7c [V] saved nav value (sub_0869610 +0xac), restored on stop
};   // 0x80 [V]

class BehaviorMeleeFrenzyIntro : public Behavior
{
public:
    BehaviorMeleeFrenzyIntro();
    virtual ~BehaviorMeleeFrenzyIntro();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);
    static void* TypeFactory(void* pParams, void* pMem);

    U8 field_34;   // +0x34 [V] 1 until the first update
};   // 0x38 [V]

class BehaviorMeleeFrenzyOutro : public Behavior
{
public:
    BehaviorMeleeFrenzyOutro() : Behavior(kMeleeFrenzyOutroTypeId), field_34(0) {}
    virtual ~BehaviorMeleeFrenzyOutro();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);
    static void* TypeFactory(void* pParams, void* pMem);

    U8 field_34;   // +0x34 [V] set on start (never read here)
};   // 0x38 [V]

class BehaviorMeleeAdvanceFrenzySequence : public Behavior
{
public:
    enum { kMaxChildren = 3 };   // [V] bound of the add (0x11c982) and of the relocation
    BehaviorMeleeAdvanceFrenzySequence(const Unk_MeleeAdvanceConfig* pConfig);
    virtual ~BehaviorMeleeAdvanceFrenzySequence();
    virtual void vf_10();
    virtual void vf_18(I64 delta, char* lo, char* hi);
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent);
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);
    static void* TypeFactory(void* pParams, void* pMem);

    void AddChild(Behavior* pChild)   // [I] inlined three times in the constructor
    {
        if (m_count < kMaxChildren)
            m_children[m_count++] = pChild;
    }
    // [I] inlined in vf_50 and sub_011cdb0: start the next child; past the last one complete,
    // or start over when field_58_0 is set.  With no children and field_58_0 this never ends
    // (the image has a jump to itself at 0x11cd60): original behaviour, kept.
    void StartNextChild(Unk_Npc* pNpc)
    {
        while (m_index < m_count) {
            m_index++;
            if (m_index < m_count) {
                ChangeChildBehaviorPreallocated(pNpc, m_children[m_index]);
                return;
            }
            if (!field_58_0) {
                sub_010dae0();
                return;
            }
            m_index = -1;
        }
    }
    void sub_011cdb0(Unk_Npc* pNpc);
    bool sub_011ce80(Unk_Npc* pNpc);

    I32                    m_index;        // +0x34 [V] running child, -1 before the first
    I32                    m_count;        // +0x38 [V]
    Behavior*              m_children[kMaxChildren];   // +0x40 [V]
    U8                     field_58_0 : 1; // +0x58 bit 0 [V] cleared, never set here: loop [I]
    U8                     pad_58 : 7;
    Unk_MeleeAdvanceConfig m_config;       // +0x60 [V]
    Unk_ProcessHandle      field_80;       // +0x80 [V] the NPC's slot +0xb90 process on start
    U8                     field_90;       // +0x90 [V] event 0x539335e: sub_011ce80 on the next update
};   // 0x98 [V]

// ---------------------------------------------------------------------------

// @func 0x00119e10 sym=_ZN26BehaviorMeleeAdvanceSimple11TypeFactoryEPvS0_
// Type factory (BehaviorMeleeAdvanceSimple::$TypeFactory).
void* BehaviorMeleeAdvanceSimple::TypeFactory(void* pParams, void* pMem)
{
    if (pMem)
        return new (pMem) BehaviorMeleeAdvanceSimple((const Unk_MeleeAdvanceConfig*)pParams);
    return new BehaviorMeleeAdvanceSimple((const Unk_MeleeAdvanceConfig*)pParams);
}

// @func 0x00119eb0 sym=_ZN26BehaviorMeleeAdvanceSimpleC2EPK22Unk_MeleeAdvanceConfig
// No parameter-block assert: the config is copied as is (0x1a bytes).
BehaviorMeleeAdvanceSimple::BehaviorMeleeAdvanceSimple(const Unk_MeleeAdvanceConfig* pConfig)
    : Behavior(kMeleeAdvanceSimpleTypeId), field_50(0)
{
    m_config = *pConfig;
    field_51 = 0;
}

// Starts the move with mode `mode` (move-order argument `order`), looking at the target.
// The image has a full copy in each case of vf_50's switch (always_inline [I]).
static inline __attribute__((always_inline)) void Unk_MeleeAdvanceStartMove(BehaviorMeleeAdvanceSimple* pSelf, Unk_Npc* pNpc, U32 order,
                                             U32 mode, bool switchMode)
{
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    sub_08721b0(pChar, order, 1);
    {
        Unk_LookAimMode_1494d00 lookAt(Unk_ProcessFromHandle(pSelf->m_config.m_hTarget.m_pRec,
                                                             pSelf->m_config.m_hTarget.m_id));
        sub_00ac0f0(pChar, "", 0, "", &lookAt, 1, -1.0f);
    }
    Unk_NavMoveParams params;
    params.m_00 = 1.0f;
    params.m_04 = mode;
    params.m_08 = 0;
    params.m_0c = 1;
    params.m_10 = 0;
    for (int i = 0; i < 5; i++)
        params.m_18[i] = 0;
    sub_08699c0(pChar, &pSelf->field_40, &params);
    if (switchMode) {
        typedef void* (*FnGet)(void*);
        typedef void (*FnSet)(void*, U32);
        void* pCtrls = *(void**)((U8*)pNpc + 0x610);
        void* pObj = Unk_VirtualSlot<FnGet>(pCtrls, 0x30)(pCtrls);
        Unk_VirtualSlot<FnSet>(pObj, 0x230)(pObj, mode);
    }
    pSelf->field_78 = mode;
}

// @func 0x00119f10
// Start.  Fails: 0xb3399ac6 no settings, 0xbf6a6c1 stale target handle, 0x2168ea13 the npc check
// sub_00a0900(0xfd2167a6) refused (unless settings +0x38), 0xdb13afdc no target position,
// 0x1c5350b5 unknown move mode.
void BehaviorMeleeAdvanceSimple::vf_50(Unk_Npc* pNpc)
{
    Behavior::vf_50(pNpc);
    const Unk_MeleeAdvanceSettings* pSettings = m_config.m_pSettings;
    if (!pSettings) {
        sub_010dd90(0xb3399ac6);
        return;
    }
    if (!Unk_HandleValid(m_config.m_hTarget)) {
        sub_010dd90(0xbf6a6c1);
        return;
    }
    if (!pSettings->field_38 && !sub_00a0900(Unk_NpcAsCharacter(pNpc), 0xfd2167a6)) {
        sub_010dd90(0x2168ea13);
        return;
    }

    if (GetEntityAssociatedWithGameObject(Unk_NpcKnowledge(pNpc), m_config.m_hTarget)) {
        Unk_MeleeAdvanceTarget target =
            sub_011a4e0(pNpc, GetEntityAssociatedWithGameObject(Unk_NpcKnowledge(pNpc), m_config.m_hTarget));
        if (!target.m_valid) {
            sub_010dd90(0xdb13afdc);
            return;
        }
        field_40 = target.m_pos;
    } else {
        // No knowledge entity: the NPC's own position (rsi = npc + 0xd0 [V 0x119ffa]).
        Locator locWs = Unk_NpcAsLocatable(pNpc)->m_boundFrame.GetLocatorWs();
        field_40 = locWs.m_pos;
    }

    Unk_NavCharacter* pNav = (Unk_NavCharacter*)(void*)pNpc;
    if (sub_08682a0(pNav) != 1)
        sub_086a250(pNav, 1, 0xffffffff);

    const bool switchMode = m_config.m_pSettings->field_4c;
    switch (m_config.m_pSettings->field_18) {
    case 0:
        Unk_MeleeAdvanceStartMove(this, pNpc, 2, 0, switchMode);
        break;
    case 1:
        Unk_MeleeAdvanceStartMove(this, pNpc, 2, 1, switchMode);
        break;
    case 2:
        Unk_MeleeAdvanceStartMove(this, pNpc, 0, 2, switchMode);
        break;
    default:
        sub_010dd90(0x1c5350b5);
        break;
    }

    if (m_status != kStatusFailed && m_config.m_pSettings->field_10) {
        Unk_ScriptValue args[2];
        args[0].m_u64 = Unk_NpcAsProcess(pNpc)->field_a8;
        U32 targetId = 0;
        if (Unk_NpcTargetProcess(pNpc))
            targetId = Unk_NpcTargetProcess(pNpc)->field_a8;
        args[1].m_u64 = targetId;
        EvalEx(m_config.m_pSettings->field_10, 2, args);
    }

    Unk_NavControl* pNavCtrl = sub_08681a0(Unk_NpcAsCharacter(pNpc));
    Process* pTarget = Unk_NpcTargetProcess(pNpc);
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pTarget) {
        pRec = pTarget->m_pHandle;
        id = pTarget->field_8c;
    }
    pNavCtrl->field_70 = (uint64_t)pRec;
    pNavCtrl->field_78 = id;
}

// @func 0x0011a4c0
// No callers (an inline emitted once [I]): the knowledge entity of the target.
Unk_AiEntity* BehaviorMeleeAdvanceSimple::sub_011a4c0(Unk_Npc* pNpc)
{
    return GetEntityAssociatedWithGameObject(Unk_NpcKnowledge(pNpc), m_config.m_hTarget);
}

// Stop body shared by Simple, Frenzy and Bloater (inlined in each [V]).
static inline void Unk_MeleeAdvanceStop(Unk_Npc* pNpc)
{
    Character* pChar = Unk_NpcAsCharacter(pNpc);
    Unk_NavControl* pNavCtrl = sub_08681a0(pChar);
    pNavCtrl->field_70 = 0;
    pNavCtrl->field_78 = 0;
    sub_00c0d00(pChar, "", 0, "", 1);
    sub_0872260(pChar, 1);
    sub_00a0a00(pChar, 0xfd2167a6);
}

// @func 0x0011a970
// Stop: clears the nav control's target handle, resets the look/aim mode (priority 1).
void BehaviorMeleeAdvanceSimple::vf_58(Unk_Npc* pNpc)
{
    Behavior::vf_58(pNpc);
    Unk_MeleeAdvanceStop(pNpc);
}

// @func 0x0011a9d0
// Update.  Fails: 0xb3399ac6 no settings, 0x1b23d95d the target is no longer the NPC's current
// target entity, 0x84b62d46 field_50, 0x7407ef45 the attack may start (sub_011abe0), 0xdb13afdc
// no target position, 0xb375efc5 sub_086b7d0 false.
void BehaviorMeleeAdvanceSimple::vf_60(Unk_Npc* pNpc)
{
    if (!m_config.m_pSettings) {
        sub_010dd90(0xb3399ac6);
        return;
    }
    Unk_AiEntity* pEntity = GetEntityAssociatedWithGameObject(Unk_NpcKnowledge(pNpc), m_config.m_hTarget);
    if (pEntity != sub_009c740(Unk_NpcAsCharacter(pNpc))) {
        sub_010dd90(0x1b23d95d);
        return;
    }
    if (field_51 && m_config.m_pSettings->field_04) {
        sub_010dae0();
        return;
    }
    if (field_50) {
        sub_010dd90(0x84b62d46);
        return;
    }
    if (m_status != kStatusRunning)
        return;

    if (sub_011abe0(pNpc, NULL, NULL)) {
        void* pMagnet = sub_05b1b60(Unk_ProcessFromHandle(m_config.m_hTarget));
        if (pMagnet)
            sub_05b2d60(pMagnet, m_config.m_pSettings->m_id, Unk_NpcAsProcess(pNpc));
        sub_010dd90(0x7407ef45);
        return;
    }

    if (GetEntityAssociatedWithGameObject(Unk_NpcKnowledge(pNpc), m_config.m_hTarget)) {
        Unk_MeleeAdvanceTarget target =
            sub_011a4e0(pNpc, GetEntityAssociatedWithGameObject(Unk_NpcKnowledge(pNpc), m_config.m_hTarget));
        if (target.m_valid)
            field_40 = target.m_pos;
        else
            sub_010dd90(0xdb13afdc);
    }
    if (!sub_086b7d0((Unk_NavCharacter*)(void*)pNpc)) {
        sub_010dd90(0xb375efc5);
        return;
    }
    sub_086a6b0(Unk_NpcAsCharacter(pNpc), &field_40);
    sub_0869620(Unk_NpcAsCharacter(pNpc), &field_40);
    if (field_50)
        sub_010dd90(0x84b62d46);
}

// @func 0x0011abe0
// May the attack start: runs the settings' lambda +0x30 with eight arguments (npc user id, target
// user id, path turns at most 20 degrees, seconds since start, distance to the target (the path
// length when the NPC has a path), pOther's user id, pArg, the settings), with the script message
// channel set to 0 and g_15f8988 byte +0x20 cleared around the call.  True at once when settings
// +0x45 is clear and sub_00c42f0 holds.  False without settings or lambda.
bool BehaviorMeleeAdvanceSimple::sub_011abe0(Unk_Npc* pNpc, Process* pOther, void* pArg)
{
    if (!m_config.m_pSettings || !m_config.m_pSettings->field_30)
        return false;

    float dist = 0.0f;
    if (Unk_NpcTargetProcess(pNpc)) {
        Unk_Vec4 npcPos = Unk_NpcAsLocatable(pNpc)->m_boundFrame.GetLocatorWs().m_pos;
        Unk_Vec4 targetPos = ((NdLocatableObject*)Unk_NpcTargetProcess(pNpc))->m_boundFrame.GetLocatorWs().m_pos;
        __m128 d = _mm_sub_ps(targetPos.m, npcPos.m);
        dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    }

    bool straight = true;
    if (const Unk_PathWaypoints* pPath = (const Unk_PathWaypoints*)sub_086b860((Unk_NavCharacter*)(void*)pNpc)) {
        float angle = acosf(pPath->sub_0897370(3.40282347e+38f, 0.0f)) * 57.29578f;
        straight = !(angle > 20.0f);
        dist = pPath->sub_08975f0();
    }

    Unk_ProcessFrames frames = sub_010e580(pNpc);
    float seconds = (float)frames.m_value;
    if (!m_config.m_pSettings->field_45 && sub_00c42f0(Unk_NpcAsCharacter(pNpc)))
        return true;
    seconds /= 300.0f;

    Unk_ScriptValue args[8];
    args[0].m_u64 = Unk_NpcAsProcess(pNpc)->field_a8;
    U32 targetId = 0;
    if (Unk_NpcTargetProcess(pNpc))
        targetId = Unk_NpcTargetProcess(pNpc)->field_a8;
    args[1].m_u64 = targetId;
    args[2].m_u64 = straight;
    args[3].m_u64 = 0;
    args[4].m_u64 = 0;
    args[3].m_float = seconds;
    args[4].m_float = dist;
    U32 otherId = 0;
    if (pOther)
        otherId = pOther->field_a8;
    args[5].m_u64 = otherId;
    args[6].m_ptr = pArg;
    U8 saved = g_15f8988[0x20];
    g_15f8988[0x20] = 0;
    args[7].m_ptr = (void*)m_config.m_pSettings;
    sub_0bbbb80(0);
    bool result = EvalEx(m_config.m_pSettings->field_30, 8, args).m_i32 != 0;
    sub_0bbbb70();
    g_15f8988[0x20] = saved;
    return result;
}

// @func 0x0011b970
// Slot +0x68 of Simple, Frenzy and Bloater: NULL (the base returns ""). UNRESOLVED: role.
const char* BehaviorMeleeAdvanceSimple::vf_68()
{
    return NULL;
}

// ---------------------------------------------------------------------------
// BehaviorMeleeFrenzyIntro

// @func 0x0011b980 sym=_ZN24BehaviorMeleeFrenzyIntro11TypeFactoryEPvS0_
void* BehaviorMeleeFrenzyIntro::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x38);
    new (pMem) BehaviorMeleeFrenzyIntro();
    return pMem;
}

// @func 0x0011b9d0 sym=_ZN24BehaviorMeleeFrenzyIntroC2Ev
// No direct callers: inlined into the factory and the sequence's constructor.
BehaviorMeleeFrenzyIntro::BehaviorMeleeFrenzyIntro() : Behavior(kMeleeFrenzyIntroTypeId), field_34(1)
{
}

// The frenzy cooldown stamp in the bss record g_15f8988 (+0x60) [V].
static inline I32* Unk_FrenzyStamp()
{
    return (I32*)(g_15f8988 + 0x60);
}

// @func 0x0011ba00
// Start: a stamp older than 0.75 s is cleared; fails (0xd43a173d) unless the stamp has expired or
// the controller (slot +0xc0) allows it; otherwise starts the controller (slot +0xc8) and sets the
// stamp to now + 0.75 s.
void BehaviorMeleeFrenzyIntro::vf_50(Unk_Npc* pNpc)
{
    I32* pStamp = Unk_FrenzyStamp();
    if ((float)*pStamp / 300.0f > 0.0f) {
        if (sub_0a75130(pStamp) > 0.75f)
            *pStamp = 0;
    }
    bool expired = true;
    if ((float)*pStamp / 300.0f > 0.0f)
        expired = sub_0a750e0(pStamp);

    typedef bool (*FnTest)(void*);
    typedef void (*FnStart)(void*);
    void* pCtrl = Unk_NpcCtrl90(pNpc);
    bool allowed = Unk_VirtualSlot<FnTest>(pCtrl, 0xc0)(pCtrl);
    if (!expired && !allowed) {
        sub_010dd90(0xd43a173d);
        return;
    }
    sub_08691d0(Unk_NpcAsCharacter(pNpc), "", 0, "");
    pCtrl = Unk_NpcCtrl90(pNpc);
    Unk_VirtualSlot<FnStart>(pCtrl, 0xc8)(pCtrl);
    sub_0a75080(pStamp, 0.75f);
}

// @func 0x0011bb10
// Update: completes on the second update.
void BehaviorMeleeFrenzyIntro::vf_60(Unk_Npc* pNpc)
{
    if (!field_34)
        sub_010dae0();
    field_34 = 0;
}

// @func 0x0011bb40
// Stop: undoes sub_08691d0 when sub_0869230 holds.
void BehaviorMeleeFrenzyIntro::vf_58(Unk_Npc* pNpc)
{
    if (sub_0869230(Unk_NpcAsCharacter(pNpc)))
        sub_0869210(Unk_NpcAsCharacter(pNpc), "", 0, "");
}

// ---------------------------------------------------------------------------

// @func 0x0011bb80 sym=_ZN24BehaviorMeleeFrenzyOutro11TypeFactoryEPvS0_
void* BehaviorMeleeFrenzyOutro::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x38);
    new (pMem) BehaviorMeleeFrenzyOutro();
    return pMem;
}

// @func 0x0011bbd0 sym=_ZN26BehaviorMeleeAdvanceFrenzy11TypeFactoryEPvS0_
void* BehaviorMeleeAdvanceFrenzy::TypeFactory(void* pParams, void* pMem)
{
    if (pMem)
        return new (pMem) BehaviorMeleeAdvanceFrenzy((const Unk_MeleeAdvanceConfig*)pParams);
    return new BehaviorMeleeAdvanceFrenzy((const Unk_MeleeAdvanceConfig*)pParams);
}

// @func 0x0011bc70 sym=_ZN34BehaviorMeleeAdvanceFrenzySequence11TypeFactoryEPvS0_
void* BehaviorMeleeAdvanceFrenzySequence::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x98);
    new (pMem) BehaviorMeleeAdvanceFrenzySequence((const Unk_MeleeAdvanceConfig*)pParams);
    return pMem;
}

// @func 0x0011bcb0 sym=_ZN27BehaviorMeleeAdvanceBloater11TypeFactoryEPvS0_
void* BehaviorMeleeAdvanceBloater::TypeFactory(void* pParams, void* pMem)
{
    if (pMem)
        return new (pMem) BehaviorMeleeAdvanceBloater((const Unk_MeleeAdvanceConfig*)pParams);
    return new BehaviorMeleeAdvanceBloater((const Unk_MeleeAdvanceConfig*)pParams);
}

// @func 0x0011bd50
// Frenzy: the sequence, or a plain Simple when the settings' +0x45 is set; otherwise Bloater
// (m_bloaterCharge) or Simple.
Behavior* CreateMeleeAdvanceBehavior(const Unk_MeleeAdvanceConfig* pConfig)
{
    RECON_ASSERT(!pConfig->m_frenzy || !pConfig->m_bloaterCharge, "!pConfig->m_frenzy || !pConfig->m_bloaterCharge",
                 BEHAVIOR_MELEE_APPROACH_FILE, "CreateMeleeAdvanceBehavior", 0x3d3);
    if (pConfig->m_frenzy) {
        if (pConfig->m_pSettings && pConfig->m_pSettings->field_45)
            return new BehaviorMeleeAdvanceSimple(pConfig);
        return new BehaviorMeleeAdvanceFrenzySequence(pConfig);
    }
    if (pConfig->m_bloaterCharge)
        return new BehaviorMeleeAdvanceBloater(pConfig);
    return new BehaviorMeleeAdvanceSimple(pConfig);
}

// @func 0x0011be90
// No callers or table references found: true for a melee-advance behaviour (Simple or a class
// derived from it, by type record) or the frenzy sequence.  UNRESOLVED: who calls it.
bool sub_011be90(const Behavior* pBehavior)
{
    return sub_0bebb00(pBehavior->field_18, kMeleeAdvanceSimpleTypeId) ||
           pBehavior->m_typeId == kMeleeFrenzySequenceTypeId;
}

// @func 0x0011bec0 sym=_ZN26BehaviorMeleeAdvanceSimpleD2Ev
// @func 0x0011bed0 sym=_ZN26BehaviorMeleeAdvanceSimpleD0Ev
BehaviorMeleeAdvanceSimple::~BehaviorMeleeAdvanceSimple()
{
}

// @func 0x0011bef0 sym=_ZN24BehaviorMeleeFrenzyIntroD2Ev
// @func 0x0011bf00 sym=_ZN24BehaviorMeleeFrenzyIntroD0Ev
BehaviorMeleeFrenzyIntro::~BehaviorMeleeFrenzyIntro()
{
}

// @func 0x0011c620 sym=_ZN24BehaviorMeleeFrenzyOutroD2Ev
// @func 0x0011c630 sym=_ZN24BehaviorMeleeFrenzyOutroD0Ev
BehaviorMeleeFrenzyOutro::~BehaviorMeleeFrenzyOutro()
{
}

// @func 0x0011c650
// Start: complete at once when the NPC's slot +0x6c0 or the +0x610 -> +8 -> +0x18 object's slot
// +0x60 says so; otherwise start the controller's outro (slot +0xd0).
void BehaviorMeleeFrenzyOutro::vf_50(Unk_Npc* pNpc)
{
    typedef bool (*FnTest)(void*);
    typedef void (*FnRun)(void*);
    if (Unk_VirtualSlot<FnTest>(pNpc, 0x6c0)(pNpc) ||
        Unk_VirtualSlot<FnTest>(*(void**)(*(U8**)(*(U8**)((U8*)pNpc + 0x610) + 8) + 0x18), 0x60)(
            *(void**)(*(U8**)(*(U8**)((U8*)pNpc + 0x610) + 8) + 0x18))) {
        sub_010dae0();
        return;
    }
    void* pCtrl = Unk_NpcCtrl90(pNpc);
    Unk_VirtualSlot<FnRun>(pCtrl, 0xd0)(pCtrl);
    field_34 = 1;
}

// @func 0x0011c6c0
// Stop: empty.
void BehaviorMeleeFrenzyOutro::vf_58(Unk_Npc* pNpc)
{
}

// @func 0x0011c6d0
// Update: complete once the controller's slot +0x60 is false.
void BehaviorMeleeFrenzyOutro::vf_60(Unk_Npc* pNpc)
{
    typedef bool (*FnTest)(void*);
    void* pCtrl = Unk_NpcCtrl90(pNpc);
    if (!Unk_VirtualSlot<FnTest>(pCtrl, 0x60)(pCtrl))
        sub_010dae0();
}

// @func 0x0011c710 sym=_ZN26BehaviorMeleeAdvanceFrenzyD2Ev
// @func 0x0011c720 sym=_ZN26BehaviorMeleeAdvanceFrenzyD0Ev
BehaviorMeleeAdvanceFrenzy::~BehaviorMeleeAdvanceFrenzy()
{
}

// @func 0x0011c740
// Stop: Simple's stop (inlined).
void BehaviorMeleeAdvanceFrenzy::vf_58(Unk_Npc* pNpc)
{
    BehaviorMeleeAdvanceSimple::vf_58(pNpc);
}

// Failed or completed.  The status is read once into a local: the original tests the whole dword
// ((s & 2) | 1) == 3 instead of a byte bit test [V 0x11c7b8, 0x11cdfd].
static inline bool Unk_BehaviorEnded(const Behavior* pBehavior)
{
    U32 status = pBehavior->m_status;
    return status == Behavior::kStatusFailed || status == Behavior::kStatusCompleted;
}

// @func 0x0011c7a0
// Update: Simple's; while running, fails (0x65ea35fc) unless the NPC's animation state is
// 0x85510166 or 0x1c0c0612.  Once failed or completed: updates the target's melee magnet and
// completes (a failed behaviour is turned into a completed one: original behaviour, kept).
void BehaviorMeleeAdvanceFrenzy::vf_60(Unk_Npc* pNpc)
{
    BehaviorMeleeAdvanceSimple::vf_60(pNpc);
    if (!Unk_BehaviorEnded(this)) {
        U32 state = sub_09cd890(sub_09fad80(sub_07dcc00((NdGameObject*)(void*)pNpc)));
        if (state != 0x85510166 && state != 0x1c0c0612)
            sub_010dd90(0x65ea35fc);
    }
    if (Unk_BehaviorEnded(this)) {
        void* pMagnet = sub_05b1b60(Unk_ProcessFromHandle(m_config.m_hTarget));
        if (pMagnet && m_config.m_pSettings)
            sub_05b2d60(pMagnet, m_config.m_pSettings->m_id, Unk_NpcAsProcess(pNpc));
        sub_010dae0();
    }
}

// @func 0x0011c8c0 sym=_ZN34BehaviorMeleeAdvanceFrenzySequenceC2EPK22Unk_MeleeAdvanceConfig
// Builds the three children with operator new: Intro, Frenzy (same config), Outro.
BehaviorMeleeAdvanceFrenzySequence::BehaviorMeleeAdvanceFrenzySequence(const Unk_MeleeAdvanceConfig* pConfig)
    : Behavior(kMeleeFrenzySequenceTypeId), m_index(-1), m_count(0), m_children(), field_58_0(0)
{
    field_80.m_pRec = NULL;
    field_80.m_id = 0;
    m_config = *pConfig;
    field_90 = 0;
    AddChild(new BehaviorMeleeFrenzyIntro());
    AddChild(new BehaviorMeleeAdvanceFrenzy(pConfig));
    AddChild(new BehaviorMeleeFrenzyOutro());
}

// @func 0x0011ca40 sym=_ZN34BehaviorMeleeAdvanceFrenzySequenceD2Ev
// @func 0x0011ca50 sym=_ZN34BehaviorMeleeAdvanceFrenzySequenceD0Ev
BehaviorMeleeAdvanceFrenzySequence::~BehaviorMeleeAdvanceFrenzySequence()
{
}

// @func 0x0011ca70
// Slot +0x10 forwarded to every child.
void BehaviorMeleeAdvanceFrenzySequence::vf_10()
{
    for (int i = 0; i < m_count; i++)
        m_children[i]->vf_10();
}

// @func 0x0011cab0
// Relocate: children other than the running one relocate themselves (the base relocates that one
// through m_pChildBehavior), then every child pointer in [lo, hi) is moved.
void BehaviorMeleeAdvanceFrenzySequence::vf_18(I64 delta, char* lo, char* hi)
{
    Behavior* pChild = m_pChildBehavior;
    for (int i = 0; i < kMaxChildren; i++) {
        if (m_children[i] != pChild && m_children[i])
            m_children[i]->vf_18(delta, lo, hi);
        char* q = (char*)m_children[i];
        if (q < hi && q >= lo && q)
            m_children[i] = (Behavior*)(q + delta);
    }
    Behavior::vf_18(delta, lo, hi);
}

// @func 0x0011cbe0
// Events (only when no response is set yet): 0xe03a32 answers whether the intro or the advance
// runs (bool); 0x539335e sets field_90; 0xa01b47d updates the NPC's melee magnet and answers
// true; 0x6d4cc5bb answers the settings id (0 without settings).
void BehaviorMeleeAdvanceFrenzySequence::vf_30(Unk_BehaviorRunner* pRunner, void* pRawEvent)
{
    Unk_Event* pEvent = (Unk_Event*)pRawEvent;
    if (pEvent->m_response.m_type != 0)
        return;
    switch (pEvent->m_message) {
    case 0xe03a32: {
        Unk_BoxedValue v;
        *(bool*)&v.m_value = (U32)m_index < 2;
        v.m_type = 1;
        pEvent->m_response = v;
        break;
    }
    case 0x539335e:
        field_90 = 1;
        break;
    case 0xa01b47d: {
        Unk_Npc* pNpc = (Unk_Npc*)(void*)pRunner;
        void* pMagnet = sub_00a0930(Unk_NpcAsCharacter(pNpc));
        if (pMagnet)
            sub_05b2d60(pMagnet, m_config.m_pSettings->m_id, Unk_NpcAsProcess(pNpc));
        Unk_BoxedValue v;
        *(bool*)&v.m_value = true;
        v.m_type = 1;
        pEvent->m_response = v;
        break;
    }
    case 0x6d4cc5bb:
        if (m_config.m_pSettings) {
            *(U32*)&pEvent->m_response.m_value = m_config.m_pSettings->m_id;
            pEvent->m_response.m_type = 3;
        } else {
            *(U32*)&pEvent->m_response.m_value = 0;
            pEvent->m_response.m_type = 3;
        }
        break;
    }
}

// @func 0x0011ccd0
// Start: remember the NPC's slot +0xb90 process, then start the first child.
void BehaviorMeleeAdvanceFrenzySequence::vf_50(Unk_Npc* pNpc)
{
    Process* pTarget = Unk_NpcTargetProcess(pNpc);
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pTarget) {
        pRec = pTarget->m_pHandle;
        id = pTarget->field_8c;
    }
    field_80.m_pRec = pRec;
    field_80.m_id = id;
    Behavior::vf_50(pNpc);
    m_index = -1;
    StartNextChild(pNpc);
}

// @func 0x0011cd70
// Update.
void BehaviorMeleeAdvanceFrenzySequence::vf_60(Unk_Npc* pNpc)
{
    if (field_90)
        sub_011ce80(pNpc);
    field_90 = 0;
    sub_011cdb0(pNpc);
}

// @func 0x0011cdb0
// While this runs and the running child has ended: fail with the child's reason if it failed,
// else start the next child.
void BehaviorMeleeAdvanceFrenzySequence::sub_011cdb0(Unk_Npc* pNpc)
{
    while (!Unk_BehaviorEnded(this)) {
        Behavior* pChild = m_pChildBehavior;
        if (!pChild || !Unk_BehaviorEnded(pChild))
            return;
        if (pChild->m_status != kStatusCompleted) {
            sub_010dd90(pChild->field_0c);
            return;
        }
        StartNextChild(pNpc);
    }
}

// @func 0x0011d030 sym=_ZN27BehaviorMeleeAdvanceBloaterD2Ev
// @func 0x0011d040 sym=_ZN27BehaviorMeleeAdvanceBloaterD0Ev
BehaviorMeleeAdvanceBloater::~BehaviorMeleeAdvanceBloater()
{
}

// @func 0x0011d060
// Start: saves the nav value +0xac of sub_0869610 and replaces it with the settings' +0x48
// when positive, then Simple's start.
void BehaviorMeleeAdvanceBloater::vf_50(Unk_Npc* pNpc)
{
    field_7c = *(float*)((U8*)sub_0869610(Unk_NpcAsCharacter(pNpc)) + 0xac);
    if (m_config.m_pSettings) {
        float f = m_config.m_pSettings->field_48;
        if (f > 0.0f)
            *(float*)((U8*)sub_0869610(Unk_NpcAsCharacter(pNpc)) + 0xac) = f;
    }
    BehaviorMeleeAdvanceSimple::vf_50(pNpc);
}

// @func 0x0011d0d0
// Stop: Simple's stop (inlined), then restores the nav value.
void BehaviorMeleeAdvanceBloater::vf_58(Unk_Npc* pNpc)
{
    BehaviorMeleeAdvanceSimple::vf_58(pNpc);
    *(float*)((U8*)sub_0869610(Unk_NpcAsCharacter(pNpc)) + 0xac) = field_7c;
}

#include "unk/player-melee-action.h"
#include "unk/melee-script.h"

struct Unk_Context589;
bool sub_05e4070(Unk_Context589*, const Unk_ScriptLambda*, const U8*);
bool sub_05e4bf0(BoundFrame*, BoundFrame*, void**, void*, const U8*, Unk_MeleeProbeResult*,
                 Process*, Process*, Process*, Process*, Unk_Vec4*, bool, void*, void*);
void* sub_0bc4cb0(U32, bool);
Unk_Vec4 sub_0871ac0(Unk_NavCharacter*, const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*, bool*, bool);

template<class T> static T& meleeField(const void* p, int offset)
{
    return *(T*)((U8*)p + offset);
}
template<class R, class... Args> static R meleeCall(void* object, int offset, Args... args)
{
    typedef R (*Fn)(void*, Args...);
    return Unk_VirtualSlot<Fn>(object, offset)(object, args...);
}

// @func 0x0011bf20 sym=_ZN20Unk_MeleeProbeResultC2Ev
// The four BoundFrame members have their own default constructors. Preserve
// the vector storage and the padding between the four handle records.
Unk_MeleeProbeResult::Unk_MeleeProbeResult()
{
    for (int i = 0; i < 4; ++i) {
        meleeField<U64>(this, 0x200 + i*16) = 0;
        meleeField<U32>(this, 0x208 + i*16) = 0;
    }
    for (int i = 0; i < 4; ++i) {
        int base = 0x240 + i*0x48;
        meleeField<U64>(this, base) = 0;
        for (int j = 0; j < 7; ++j) {
            int offset = base + 8 + 8*j;
            meleeField<U16>(this, offset) = 0;
            meleeField<U32>(this, offset+4) = 0;
            meleeField<U16>(this, offset+2) = 0;
        }
        meleeField<U32>(this, base+0x40) = 0;
    }
    meleeField<U64>(this, 0x380) = 0;
    meleeField<U32>(this, 0x388) = 0;
    meleeField<U32>(this, 0x390) = 0;
}

// @func 0x0011c350
bool sub_011c350(const Unk_05f0b40* node, void* context)
{
    if (!node)
        return false;
    if (!context)
        return true;
    const auto& lambda = meleeField<const Unk_ScriptLambda*>(node, 8);
    bool debug = lambda && g_15f8988[0x20];
    if (debug) {
        sub_0c84ff0(24, 5);
        sub_0c84ff0(24, 0);
    }
    bool pass = sub_05e4070((Unk_Context589*)context, lambda, NULL);
    if (debug) {
        sub_0c84ff0(24, pass ? 4 : 1);
        sub_0c84ff0(24, 0);
    }
    return pass;
}

static bool idsDone(const Unk_011c3f0::Frame& f)
{
    auto ids = f.node->ids;
    return f.id == ids->data + ids->count;
}
static bool childrenDone(const Unk_011c3f0::Frame& f)
{
    auto children = f.node->children;
    return f.child == children->data + children->count;
}
static void stepFrame(Unk_011c3f0::Frame& f)
{
    if (!idsDone(f))
        ++f.id;
    else if (!childrenDone(f))
        ++f.child;
}

// @func 0x0011c3f0
// Depth-first iteration of animation ids. A parent's child pointer still
// refers to the current branch until the iterator unwinds to the parent.
void sub_011c3f0(Unk_011c3f0* it, bool advance)
{
    if (advance)
        stepFrame(it->frames[it->depth]);
    while (idsDone(it->frames[it->depth])) {
        auto& current = it->frames[it->depth];
        if (childrenDone(current)) {
            if (!it->depth)
                return;
            stepFrame(it->frames[--it->depth]);
            continue;
        }
        const auto node = *current.child;
        if (!sub_011c350(node, it->field_c8)) {
            stepFrame(current);
            continue;
        }
        ++it->depth;
        RECON_ASSERT(it->depth < 8, "m_currentDepth < kMaxDepth",
                     ".\\game/player/melee/melee-attack-list-iterator.h", "Advance", 0xa8);
        it->frames[it->depth] = {node, node->ids->data, node->children->data};
    }
}

// @func 0x0011ae60
// Find the closest usable start position across the configured animation list.
Unk_MeleeAdvanceTarget sub_011ae60(Unk_Npc* n, const Unk_MeleeAdvanceSettings* settings, Character* other)
{
    BoundFrame start, end;
    auto& frame = Unk_NpcAsLocatable(n)->m_boundFrame;
    Unk_Vec4 dir;
    __m128 forward = _mm_setr_ps(0,0,1,0);
    if (other) {
        auto pos = other->m_boundFrame.GetLocatorWs().m_pos;
        auto d = _mm_blend_ps(pos.m-frame.GetLocatorWs().m_pos.m, _mm_setzero_ps(), 10);
        dir = UnkV_NormalizeOr(d, UnkV_Dot3(d,d), forward);
    } else {
        dir = UnkQ_Rotate(frame.GetLocatorWs().m_rot.m, forward);
    }
    void* attachment = NULL;
    Unk_MeleeAdvanceTarget best = {};
    Unk_MeleeProbeResult probe;
    if (auto player = sub_049c950(other))
        probe = meleeCall<Unk_MeleeProbeResult>(meleeField<void*>(player,0x1170),0x198,n,other);
    auto root = (const Unk_05f0b40*)sub_05ec450(settings->listId, NULL, NULL);
    if (!root)
        return best;
    auto origin = frame.GetLocatorWs().m_pos;
    Unk_011c3f0 it = {};
    it.frames[0] = {root,root->ids->data,root->children->data};
    if (!root->ids->count && root->children->count)
        sub_011c3f0(&it, false);
    float nearest = 3.40282347e+38f;
    for (; !idsDone(it.frames[0]) || !childrenDone(it.frames[0]); sub_011c3f0(&it, true)) {
        auto record = (const U8*)sub_0bc4cb0(*it.frames[it.depth].id, false);
        if (!record || !meleeField<void*>(record,0x20) || (record[14] >= 6 && record[14] < 14))
            continue;
        auto data = meleeField<void*>(record,0x20);
        auto anim = sub_09f99e0(sub_07dcc00((NdGameObject*)n), meleeField<U32>(data,8));
        if (!anim)
            continue;
        U8 aux[16] = {};
        sub_05e4bf0(&start, &end, &attachment, aux, record, &probe, (Process*)n, other,
                    NULL, NULL, &dir, false, NULL, NULL);
        Unk_AnimJointSqt joint;
        sub_09dc5a0(meleeCall<U32>(n,0x2c0), anim, 0xeb87513f, &joint, false, false, 0, 0);
        auto loc = start.GetLocatorWs();
        auto offset = UnkQ_InvRotate(joint.m_rot.m, _mm_setzero_ps()-joint.m_trans.m);
        auto pos = loc.m_pos.m + UnkQ_Rotate(loc.m_rot.m, offset);
        start.GetLocatorWs();
        auto d = pos-origin.m;
        auto dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d,d)));
        if (dist < nearest) {
            best.m_pos = pos;
            best.m_valid = true;
            nearest = dist;
        }
    }
    return best;
}

// @func 0x0011a4e0
Unk_MeleeAdvanceTarget BehaviorMeleeAdvanceSimple::sub_011a4e0(Unk_Npc* n, Unk_AiEntity* entity)
{
    auto& frame = Unk_NpcAsLocatable(n)->m_boundFrame;
    if (!entity)
        return {frame.GetLocatorWs().m_pos, true};
    auto pos = sub_020b6c0(entity, sub_020cc60(entity));
    auto& h = entity->field_38;
    auto player = sub_049c950(Unk_ProcessFromHandle(h.m_pRec,h.m_id));
    if (player && sub_04a0870(player)) {
        if (auto obj = meleeCall<NdLocatableObject*>(meleeField<void*>(player,0x1180),0x88))
            pos = obj->m_boundFrame.GetLocatorWs().m_pos;
    }
    Unk_FindNavMeshParams q = {};
    q.m_pos = pos;
    q.m_radius = 1.5f;
    q.m_yThreshold = 1.25f;
    sub_089a6e0(g_1520860, &q);
    if (!q.m_pMesh)
        return {};
    pos = q.m_pos;
    auto settings = m_config.m_pSettings;
    if (!field_51 && settings->field_04) {
        auto& target = m_config.m_hTarget;
        auto p = (Character*)sub_07be670(Unk_ProcessFromHandle(target.m_pRec,target.m_id));
        auto candidate = sub_011ae60(n,settings,p);
        if (candidate.m_valid) {
            auto d = frame.GetLocatorWs().m_pos.m-candidate.m_pos.m;
            if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d,d))) < .5f)
                field_51 = 1;
            else
                pos = candidate.m_pos;
        }
    }
    auto parent = frame.GetParentSpace();
    Unk_Vec4 local(UnkQ_InvRotate(parent->m_rot.m, pos.m-parent->m_pos.m));
    settings = m_config.m_pSettings;
    Unk_Vec4 direction(settings && settings->field_47 ? meleeField<__m128>(entity,0xb0) : _mm_setzero_ps());
    Unk_Vec4 limits(_mm_set1_ps(20));
    bool valid;
    auto adjusted = sub_0871ac0((Unk_NavCharacter*)n,&local,&direction,&limits,&valid,false);
    if (valid) {
        parent = frame.GetParentSpace();
        pos = UnkQ_Rotate(parent->m_rot.m, adjusted.m)+parent->m_pos.m;
    }
    return {pos,true};
}

// @func 0x0011b4f0
void BehaviorMeleeAdvanceSimple::vf_30(Unk_BehaviorRunner* r, void* raw)
{
    auto n = (Unk_Npc*)r;
    auto evt = (Unk_Event*)raw;
    auto respond = [&](bool b) {
        meleeField<bool>(&evt->m_response,0) = b;
        evt->m_response.m_type = 1;
    };
    auto arg = [&](int i) -> Unk_BoxedValue& {
        return evt->m_numParams > i ? evt->m_params[i] : *(Unk_BoxedValue*)&g_17697c0;
    };
    auto source = [&]() {
        auto& handle = arg(0);
        return Unk_ProcessFromHandle((Unk_ProcessHandleRec*)handle.m_value, handle.m_extra);
    };
    auto& settings = m_config.m_pSettings;
    switch (evt->m_message) {
    case 0x17d413a1:
        field_50 = 1;
        settings = nullptr;
        break;
    case 0x6d4cc5bb:
        meleeField<U32>(&evt->m_response,0) = settings ? settings->m_id : 0;
        evt->m_response.m_type = 3;
        break;
    case 0x39265039: {
        auto other = source();
        auto ptr = Unk_AsBoxed(&arg(1))->GetPointer();
        respond((other != (Process*)n || ptr != settings) && sub_011abe0(n,other,ptr));
        break;
    }
    case 0xa01b47d:
        if (auto m = sub_00a0930((Character*)n))
            sub_05b2d60(m,settings->m_id,(Process*)n);
        respond(true);
        break;
    case 0x6584ecf7:
        respond(settings && !settings->field_38 && !field_50);
        break;
    case 0x58a7db89:
        if (auto other = source()) {
            auto pos = meleeField<BoundFrame>(other,0xd0).GetLocatorWs().m_pos;
            auto d = Unk_NpcAsLocatable(n)->m_boundFrame.GetLocatorWs().m_pos.m - pos.m;
            if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d,d))) < 4)
                respond(false);
        }
        break;
    case 0x8445aef4: {
        auto ptr = Unk_AsBoxed(&arg(0))->GetPointer();
        auto& h = m_config.m_hTarget;
        if (ptr == Unk_ProcessFromHandle(h.m_pRec,h.m_id) && settings && !settings->field_38)
            field_50 = 1;
        break;
    }
    }
}

// @func 0x0011ce80
bool BehaviorMeleeAdvanceFrenzySequence::sub_011ce80(Unk_Npc* n)
{
    auto ctrl = meleeCall<void*>(meleeField<void*>(n,0x610),0x60);
    if (!meleeCall<bool>(ctrl,0x110))
        return false;
    auto target = Unk_NpcTargetProcess(n);
    if (!target)
        return false;
    auto pos = meleeField<BoundFrame>(target,0xd0).GetLocatorWs().m_pos;
    auto d = _mm_blend_ps(pos.m - Unk_NpcAsLocatable(n)->m_boundFrame.GetLocatorWs().m_pos.m,
                          _mm_setzero_ps(),10);
    if (!(_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d,d))) < 4))
        return false;
    Unk_Request598 req;
    req.player = (Character*)n;
    req.target = (Process*)sub_07be670(target);
    Unk_Action598 action;
    sub_05e98b0(&action,&req,sub_05ec450(0x64e7341a,nullptr,nullptr));
    if (!action.record)
        return false;
    sub_010dae0();
    sub_05dfc70(&action);
    return true;
}

// @func 0x0011d150
void BehaviorMeleeAdvanceBloater::vf_60(Unk_Npc* n)
{
    BehaviorMeleeAdvanceSimple::vf_60(n);
    if (!Unk_BehaviorEnded(this)) {
        auto target = field_40.m;
        auto& f = Unk_NpcAsLocatable(n)->m_boundFrame;
        auto axis = UnkQ_Rotate(f.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
        auto pos = f.GetLocatorWs().m_pos.m;
        auto d = pos + axis*UnkV_Dot3(target-pos,axis) - target;
        auto sq = UnkV_Dot3(d,d);
        auto adjusted = target + UnkV_NormalizeOr(d,sq,_mm_setzero_ps()) *
                                 _mm_min_ps(UnkV_SafeSqrt(sq),_mm_set1_ps(.5f));
        auto ctrl = meleeCall<void*>(meleeField<void*>(n,0x610),0x30);
        auto parent = f.GetParentSpace();
        Unk_Vec4 local(UnkQ_InvRotate(parent->m_rot.m,adjusted-parent->m_pos.m));
        if (meleeCall<bool>(ctrl,0x218,&local))
            sub_010dae0();
    }
    if (Unk_BehaviorEnded(this)) {
        auto h = m_config.m_hTarget;
        if (auto m = sub_05b1b60(Unk_ProcessFromHandle(h.m_pRec,h.m_id)))
            sub_05b2d60(m,m_config.m_pSettings->m_id,(Process*)n);
    }
}

static Unk_StaticWord g_15777d0(0);
static Unk_StaticWord g_15777d4(150);
static Unk_StaticWord g_15777d8(300);
static Unk_StaticWord g_15777dc(300);
Unk_TypeRecord g_15777e0,g_1577870,g_1577900,g_1577990,g_1577a20,g_1577ab0;

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x0011d440 sym=_GLOBAL__sub_I_behavior_melee_approach.cpp
struct Unk_Init148 {
    Unk_Init148()
    {
        auto reg = [](Unk_TypeRecord& r,const char* name,const char* base,U32 bytes,Unk_TypeCreateFn create) {
            U32 id = StringToStringId(name,true);
            sub_0beb8e0(&r,(void*)name,id,create,bytes,StringToStringId(base,true));
            __cxa_atexit((void(*)(void*))sub_0bebaa0,&r,g_1520448);
        };
        reg(g_15777e0,"BehaviorMeleeAdvanceSimple","Behavior",
            sizeof(BehaviorMeleeAdvanceSimple),BehaviorMeleeAdvanceSimple::TypeFactory);
        reg(g_1577870,"BehaviorMeleeFrenzyIntro","Behavior",
            sizeof(BehaviorMeleeFrenzyIntro),BehaviorMeleeFrenzyIntro::TypeFactory);
        reg(g_1577900,"BehaviorMeleeFrenzyOutro","Behavior",
            sizeof(BehaviorMeleeFrenzyOutro),BehaviorMeleeFrenzyOutro::TypeFactory);
        reg(g_1577990,"BehaviorMeleeAdvanceFrenzy","BehaviorMeleeAdvanceSimple",
            sizeof(BehaviorMeleeAdvanceFrenzy),BehaviorMeleeAdvanceFrenzy::TypeFactory);
        reg(g_1577a20,"BehaviorMeleeAdvanceFrenzySequence","Behavior",
            sizeof(BehaviorMeleeAdvanceFrenzySequence),BehaviorMeleeAdvanceFrenzySequence::TypeFactory);
        reg(g_1577ab0,"BehaviorMeleeAdvanceBloater","BehaviorMeleeAdvanceSimple",
            sizeof(BehaviorMeleeAdvanceBloater),BehaviorMeleeAdvanceBloater::TypeFactory);
    }
} s_init148;
}  // namespace
