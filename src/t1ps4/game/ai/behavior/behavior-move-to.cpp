// t1ps4/src/game/ai/behavior/behavior-move-to.cpp (TU 128, 0x10bc90..0x10cdaf, 28 functions).
// Reconstruction by o55-gbeh-4.  Path from the assert file string in Start ('IsFinite(m_startPosPs)');
// class name from the type record "BehaviorMoveTo" (parent "Behavior", 0x140 bytes).
//
// BehaviorMoveTo (vtable 0x14817a0, 17 slots, type id 0xba209099; class in unk/behavior-params.h):
// walks the NPC to a point or an action pack (parameters +0x10 / +0x20).  Start (vf_50) records the
// start position, picks the move mode (sub_010c1d0: 0 inside field_44 of the target, 1 or 0 from
// the distance to the start position and the NPC's +0x668, else the parameter mode field_4c), sets
// the look/aim mode and, after an optional delay of field_a0 clock frames, issues the move order
// (sub_010c590).  The update (vf_60) follows the nav move state: 0/2 moving (fail 0x3e82d92d after
// 300 frames, reissue when the mode changes or the order is dirty, at most every 61 frames), 3
// arrived (reissue when dirty, else complete), 4 failed (fail 0xb840f19e).  The setters
// sub_010c990..sub_010cbf0 change the parameters of a running move and mark it dirty (field_139).
// Slot +0x80 (vf_80, parameter assignment) is shared with BehaviorShootMoving (vtable slot
// 0x1481f38), which derives from this class (protected constructor 0x10bd70).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_InvRotate
#include "unk/game-object.h"      // NdLocatableObject
#include "unk/ndlib-util.h"       // Unk_TypeRecord
#include "unk/gamelib-script.h"   // sub_0898540
#include "unk/nav.h"              // Unk_ActionPack, Unk_NavControl, sub_0878740
#include "unk/ai-controller.h"    // Unk_NavCharacter, sub_08693c0, sub_086a680
#include "unk/game-ai.h"
#include "unk/behavior.h"
#include "unk/behavior-params.h"  // BehaviorMoveTo

#define BEHAVIOR_MOVE_TO_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-move-to.cpp"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kBehaviorMoveToTypeId = 0xba209099;

static inline NdLocatableObject* Unk_NpcLocatable(Unk_Npc* pNpc) { return (NdLocatableObject*)(void*)pNpc; }
static inline Unk_NavCharacter* Unk_NpcNavChar(Unk_Npc* pNpc) { return (Unk_NavCharacter*)(void*)pNpc; }
// Position in parent space (m_boundFrame.m_loc.m_pos, +0x110). [V]
static inline const Unk_Vec4& Unk_NpcPosPs(Unk_Npc* pNpc) { return Unk_NpcLocatable(pNpc)->m_boundFrame.m_loc.m_pos; }
static inline I32 Unk_NpcFrame(Unk_Npc* pNpc) { return Unk_NpcAsProcess(pNpc)->field_b0->m_frame; }
static inline U32 Unk_NpcField668(Unk_Npc* pNpc) { return *(const U32*)((const U8*)pNpc + 0x668); }   // npc +0x668 [V] role UNRESOLVED

// Lanes x, y, z are finite (w ignored).  [V 0x10c0a7]
static inline bool IsFinite3(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), inf);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, inf)) == 0;
}

static inline float MaxF(float a, float b) { return a > b ? a : b; }

// Squared distance below which a new position does not count as a move: 0.1 * 0.1
// (0x3c23d70b, one ulp above 0.01f). [V 0x10cbcd]
static const float kMinMove = 0.1f;

extern Unk_TypeRecord g_1576958;   // BehaviorMoveTo type record

// @func 0x0010bc90 sym=_ZN14BehaviorMoveTo6ParamsC2Ej
// 30 callers (behaviour, skill and script code).  typeId 0 selects BehaviorMoveTo's.
BehaviorMoveTo::Params::Params(U32 typeId)
    : m_typeId(typeId ? typeId : kBehaviorMoveToTypeId), m_pos(_mm_setzero_ps()), m_hAp(NULL),
      field_30(_mm_setzero_ps()), field_40(false), field_44(1.5f), field_48(0.0f), field_4c(1),
      field_90(0), field_94(-1), field_98(0), field_9c(1.0f), field_a0(0), field_b0(_mm_setzero_ps()),
      field_c0(false)
{
}

// @func 0x0010bd30 sym=_ZN14BehaviorMoveTo11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorMoveTo::$TypeFactory).
void* BehaviorMoveTo::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x140);
    new (pMem) BehaviorMoveTo(pParams);
    return pMem;
}

// @func 0x0010bd70 sym=_ZN14BehaviorMoveToC2Ej
// Constructor for a derived behaviour (the only caller is BehaviorShootMoving's constructor
// 0x111080): its own type id, default parameters.
BehaviorMoveTo::BehaviorMoveTo(U32 typeId)
    : Behavior(typeId), m_params(kBehaviorMoveToTypeId), field_114((I32)0xc0000000),
      m_startPosPs(_mm_setzero_ps()), field_134(0), field_138(false), field_139(true)
{
}

// @func 0x0010be60 sym=_ZN14BehaviorMoveToC2EPKv
BehaviorMoveTo::BehaviorMoveTo(const void* pRawParams)
    : Behavior(kBehaviorMoveToTypeId), m_params(kBehaviorMoveToTypeId), field_114((I32)0xc0000000),
      m_startPosPs(_mm_setzero_ps()), field_134(0), field_138(false), field_139(true)
{
    m_params = *BehaviorPunRequired<Params>(pRawParams, m_typeId);
}

// @func 0x0010c070
// Start [N assert function name].
void BehaviorMoveTo::vf_50(Unk_Npc* pNpc)
{
    Behavior::vf_50(pNpc);
    m_startPosPs = m_params.field_40 ? m_params.field_30 : Unk_NpcPosPs(pNpc);
    RECON_ASSERT(IsFinite3(m_startPosPs.m), "IsFinite(m_startPosPs)", BEHAVIOR_MOVE_TO_FILE, "Start", 0x4c);
    field_110 = sub_010c1d0(pNpc);
    field_130 = false;
    sub_010c520(pNpc, m_params.m_lookAim.Get());
    field_131 = false;
    if (m_params.field_90 != 0) {
        sub_00c0b60(Unk_NpcAsCharacter(pNpc), m_params.field_90, 1);
        field_131 = true;
    }
    field_134 = Unk_NpcFrame(pNpc);
    field_139 = true;
    field_138 = m_params.field_a0 > 0;
    if (!field_138)
        sub_010c590(pNpc);
}

// @func 0x0010c1d0
// Move mode for the current distances: field_4c when neither distance is set; 0 inside field_44
// of the target; else 0 or 1 from the distance to the start position (field_48), the NPC's
// +0x668 and the slack against field_44 (constants 1 and 2 in function-local statics).
I32 BehaviorMoveTo::sub_010c1d0(Unk_Npc* pNpc)
{
    if (m_params.field_44 <= 0.0f && m_params.field_48 <= 0.0f)
        return m_params.field_4c;
    Unk_Vec4 pos = Unk_NpcPosPs(pNpc);
    Unk_Vec4 target = sub_010c6f0(pNpc);
    __m128 d = _mm_sub_ps(pos.m, target.m);
    __m128 slackTarget = _mm_sub_ps(UnkV_SafeSqrt(UnkV_Dot3(d, d)), _mm_set1_ps(m_params.field_44));
    if (_mm_movemask_ps(slackTarget) != 0)
        return 0;
    __m128 s = _mm_sub_ps(pos.m, m_startPosPs.m);
    __m128 slackStart = _mm_sub_ps(_mm_set1_ps(m_params.field_48), UnkV_SafeSqrt(UnkV_Dot3(s, s)));
    if (_mm_movemask_ps(slackStart) == 0) {
        U32 v = Unk_NpcField668(pNpc);
        static const Unk_Vec4 kOne(_mm_set1_ps(1.0f));
        if (v == 0 || UnkV_AllTrue(_mm_cmplt_ps(kOne.m, slackStart)))
            return 0;
    }
    U32 v = Unk_NpcField668(pNpc);
    static const Unk_Vec4 kTwo(_mm_set1_ps(2.0f));
    if (v == 1 || UnkV_AllTrue(_mm_cmplt_ps(kTwo.m, slackTarget)))
        return 1;
    return 0;
}

// @func 0x0010c520
// Set the look/aim mode (priority 2) unless it is the 0x1bfdf56c kind (slot +0x28); no callers
// (inlined in Start).
void BehaviorMoveTo::sub_010c520(Unk_Npc* pNpc, Unk_LookAimMode* pMode)
{
    typedef U32 (*FnKind)(Unk_LookAimMode*);
    bool set;
    if (Unk_VirtualSlot<FnKind>(pMode, 0x28)(pMode) == 0x1bfdf56c) {
        set = false;
    } else {
        sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", pMode, 2, -1.0f);
        set = true;
    }
    field_130 = set;
}

// @func 0x0010c590
// Issue the move order: optional face position, the field_94 setting, then a move to the action
// pack or to m_pos with (field_9c, mode, 0, field_98, ..., field_94).
void BehaviorMoveTo::sub_010c590(Unk_Npc* pNpc)
{
    if (m_params.field_c0)
        sub_086a680(Unk_NpcNavChar(pNpc), m_params.field_b0);
    if (m_params.field_94 != -1)
        sub_08721b0(Unk_NpcAsCharacter(pNpc), m_params.field_94, 1);
    else
        sub_0872260(Unk_NpcAsCharacter(pNpc), 1);
    Unk_NavMoveParams params;
    params.m_00 = m_params.field_9c;
    params.m_04 = field_110;
    params.m_08 = 0;
    params.m_0c = m_params.field_98;
    params.m_10 = 0;
    for (int i = 0; i < 5; i++)
        params.m_18[i] = 0;
    // INFERRED: game-ai.h declares +0x18 as five bytes; this TU stores a dword there.
    *(I32*)params.m_18 = m_params.field_94;
    if (const Unk_ActionPack* pAp = (const Unk_ActionPack*)sub_0898540(&m_params.m_hAp))
        MoveToActionPack(Unk_NpcAsCharacter(pNpc), pAp, &params);
    else
        sub_0869710(Unk_NpcAsCharacter(pNpc), &m_params.m_pos, &params);
    field_139 = false;
    field_114 = Unk_NpcFrame(pNpc);
}

// @func 0x0010c670
// Stop: undo the field_94 setting, sub_00c0b60 and the look/aim mode.
void BehaviorMoveTo::vf_58(Unk_Npc* pNpc)
{
    Behavior::vf_58(pNpc);
    if (m_params.field_94 != -1)
        sub_0872260(Unk_NpcAsCharacter(pNpc), 1);
    if (field_131) {
        sub_00c0bf0(Unk_NpcAsCharacter(pNpc), 1);
        field_131 = false;
    }
    if (field_130) {
        sub_00c0d00(Unk_NpcAsCharacter(pNpc), "", 0, "", 2);
        field_130 = false;
    }
}

// @func 0x0010c6f0
// Target in the NPC's parent space: the action pack's point (offset: the nav control's +0x24,
// splatted) when the handle resolves, else m_pos.  Callers 0x258030, 0x25adc0, 0x25b3d0.
Unk_Vec4 BehaviorMoveTo::sub_010c6f0(Unk_Npc* pNpc)
{
    if (const Unk_ActionPack* pAp = (const Unk_ActionPack*)sub_0898540(&m_params.m_hAp)) {
        Unk_Vec4 offset(_mm_set1_ps(sub_08693c0(Unk_NpcNavChar(pNpc))->field_24));
        BoundFrame frame(pAp->m_frame);
        frame.m_loc.m_pos = sub_0878740(pAp, offset);
        Unk_Vec4 posWs = frame.GetLocatorWs().m_pos;
        const Locator* pPs = Unk_NpcLocatable(pNpc)->m_boundFrame.GetParentSpace();
        return Unk_Vec4(UnkQ_InvRotate(pPs->m_rot.m, _mm_sub_ps(posWs.m, pPs->m_pos.m)));
    }
    return m_params.m_pos;
}

// @func 0x0010c820
// Update (see the file header).
void BehaviorMoveTo::vf_60(Unk_Npc* pNpc)
{
    if (field_138) {
        if (Unk_NpcFrame(pNpc) < field_134 + m_params.field_a0)
            return;
        sub_010c590(pNpc);
        field_138 = false;
    }
    switch (sub_086b7c0(Unk_NpcAsCharacter(pNpc))) {
    case 0:
    case 2: {
        Unk_ProcessFrames frames = sub_086b8b0(Unk_NpcAsCharacter(pNpc));
        if (frames.m_value > 300) {
            sub_010dd90(0x3e82d92d);
            return;
        }
        I32 mode = sub_010c1d0(pNpc);
        if (mode != field_110) {
            field_110 = mode;
            field_139 = true;
        } else if (!field_139) {
            return;
        }
        if (Unk_NpcFrame(pNpc) - field_114 > 60)
            sub_010c590(pNpc);
        break;
    }
    case 3:
        if (field_139)
            sub_010c590(pNpc);
        else
            sub_010dae0();
        break;
    case 4:
        sub_010dd90(0xb840f19e);
        break;
    }
}

// @func 0x0010c950
// Still waiting for the start delay.  No callers.
bool BehaviorMoveTo::sub_010c950(Unk_Npc* pNpc) const
{
    if (field_138)
        return Unk_NpcFrame(pNpc) < field_134 + m_params.field_a0;
    return false;
}

// @func 0x0010c980
// The target action pack (NULL without one).  No callers.
void* BehaviorMoveTo::sub_010c980()
{
    return sub_0898540(&m_params.m_hAp);
}

// @func 0x0010c990
// Set the start delay (frames), counted from now.  No callers.
void BehaviorMoveTo::sub_010c990(Unk_Npc* pNpc, const I32* pDelay)
{
    m_params.field_a0 = *pDelay;
    field_134 = Unk_NpcFrame(pNpc);
    if (*pDelay > 0) {
        field_138 = true;
        field_139 = true;
    }
}

// @func 0x0010c9c0
// Retarget to a point (mode 3 keeps the mode).  The move mode is computed before the target
// changes (original order).
void BehaviorMoveTo::sub_010c9c0(Unk_Npc* pNpc, const Unk_Vec4* pPos, I32 mode)
{
    if (mode != 3)
        m_params.field_4c = mode;
    field_110 = sub_010c1d0(pNpc);
    m_params.m_pos = *pPos;
    m_params.m_hAp = Unk_ApHandle(NULL);
    field_139 = true;
}

// @func 0x0010ca20
// Retarget to an action pack (its slot +0x88 point); no callers.
void BehaviorMoveTo::sub_010ca20(Unk_Npc* pNpc, const Unk_ActionPack* pAp, I32 mode)
{
    if (mode != 3)
        m_params.field_4c = mode;
    field_110 = sub_010c1d0(pNpc);
    m_params.m_pos = pAp->vf_88();
    m_params.m_hAp = Unk_ApHandle(pAp);
    field_139 = true;
}

// @func 0x0010ca90
void BehaviorMoveTo::sub_010ca90(float f)
{
    m_params.field_44 = MaxF(0.0f, f);
    m_params.field_48 = MaxF(0.0f, m_params.field_48);
    field_139 = true;
}

// @func 0x0010cac0
void BehaviorMoveTo::sub_010cac0(float f)
{
    m_params.field_48 = MaxF(0.0f, f);
    m_params.field_44 = MaxF(0.0f, m_params.field_44);
    field_139 = true;
}

// @func 0x0010caf0
void BehaviorMoveTo::sub_010caf0(I32 mode)
{
    m_params.field_4c = mode;
    m_params.field_44 = -1.0f;
    m_params.field_48 = -1.0f;
    field_139 = true;
}

// @func 0x0010cb20
// Caller 0x241a80.
void BehaviorMoveTo::sub_010cb20(I32 v)
{
    if (m_params.field_94 != v) {
        m_params.field_94 = v;
        field_139 = true;
    }
}

// @func 0x0010cb40
// Event 0x60a4aeb2: its first parameter (32 bits) to sub_010cb20.
void BehaviorMoveTo::vf_30(Unk_BehaviorRunner* pRunner, void* pEventRaw)
{
    Unk_Event* pEvent = (Unk_Event*)pEventRaw;
    if (pEvent->m_message == 0x60a4aeb2) {
        const Unk_BoxedValue* pValue = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        sub_010cb20((I32)pValue->m_value);
    }
}

// @func 0x0010cb80
// No callers.
bool BehaviorMoveTo::sub_010cb80(Unk_Npc* pNpc, Unk_Vec4* pOut) const
{
    if (m_params.field_c0) {
        *pOut = m_params.field_b0;
        return true;
    }
    return false;
}

// @func 0x0010cba0
// Callers 0x241a80, 0x274850.
void BehaviorMoveTo::sub_010cba0(Unk_Npc* pNpc, const Unk_Vec4* pPos)
{
    Unk_Vec4 pos = *pPos;
    if (m_params.field_c0) {
        __m128 d = _mm_sub_ps(pos.m, m_params.field_b0.m);
        if (!(_mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(d, d))) > kMinMove * kMinMove))   // Q14: swapped-pair add order
            return;
    }
    m_params.field_b0 = pos;
    m_params.field_c0 = true;
    field_139 = true;
}

// @func 0x0010cbf0
void BehaviorMoveTo::sub_010cbf0()
{
    m_params.field_c0 = false;
}

// @func 0x0010cc00 sym=_ZN14BehaviorMoveToD2Ev
// @func 0x0010cc40 sym=_ZN14BehaviorMoveToD0Ev
BehaviorMoveTo::~BehaviorMoveTo()
{
}

// @func 0x0010cc80
// Slot +0x80: take a new parameter block (no type check).  Also in BehaviorShootMoving's vtable.
void BehaviorMoveTo::vf_80(const Params* pParams)
{
    // Q14: Preserve the look/aim assignment and the surrounding parameter field order.
    auto* dest = reinterpret_cast<U8*>(&m_params);
    const auto* src = reinterpret_cast<const U8*>(pParams);
    m_params.m_typeId = pParams->m_typeId;
    m_params.m_pos = pParams->m_pos;
    m_params.m_hAp = pParams->m_hAp;
    m_params.field_30 = pParams->field_30;
    __builtin_memcpy(dest + 0x40, src + 0x40, 0x10);
    m_params.m_lookAim = pParams->m_lookAim;
    m_params.field_90 = pParams->field_90;
    m_params.field_9c = pParams->field_9c;
    __builtin_memcpy(dest + 0x94, src + 0x94, sizeof(U64));
    m_params.field_a0 = pParams->field_a0;
    m_params.field_b0 = pParams->field_b0;
    __builtin_memcpy(dest + 0xc0, src + 0xc0, 2);
}

// 0x1576910: a dword zeroed by the static initialiser, not otherwise used here (UNRESOLVED).
struct Unk_1576910 { U32 m_value; Unk_1576910() : m_value(0) {} };
static Unk_1576910 g_1576910 __attribute__((used));

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorMoveTo", true);
    sub_0beb8e0(&g_1576958, (void*)"BehaviorMoveTo", id, (Unk_TypeCreateFn)BehaviorMoveTo::TypeFactory, 0x140,
                StringToStringId("Behavior", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1576958, g_1520448);
}

// @func 0x0010cd30 sym=_GLOBAL__sub_I_behavior_move_to.cpp
// Static initialiser: g_1576910 and the BehaviorMoveTo type record (parent "Behavior").
static struct Unk_Init128 { Unk_Init128() { RegisterTypes(); } } s_init128;
