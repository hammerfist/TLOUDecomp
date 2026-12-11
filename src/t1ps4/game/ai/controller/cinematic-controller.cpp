// t1ps4/src/game/ai/controller/cinematic-controller.cpp (TU 192, 0x18ae30..0x18d985, 30 functions;
// 23 reconstructed here).  Reconstruction by o55-gctl-2.  Path from the assert strings of
// UpdateStatus (0x18d6e0) and Enter (0x18c3b0).
//
// The NPC cinematic controller (class Unk_CinematicController in unk/ai-controller.h, name
// INFERRED from the file name; vtable vt_1493c70, 38 slots, 0x1b0 bytes).  It plays the
// animations of a cinematic action pack (Unk_ActionPack::kCinematicActionPack) through its action
// (+0x20): four pairs of state names, chosen by whether the pack's DC record needs an apReference
// channel (sub_008fec0 field_08 == 0), and notifies the character (m_notify) once the phase
// reaches field_19c.
//
// Not reconstructed (claims released, see the report): slots +0x90 (0x18b320, 939 bytes), +0x98
// (0x18b6f0, 2307 bytes), +0xa0 (0x18c000), +0xa8 (0x18c3b0 'Enter', 1972 bytes), +0xb0
// (0x18cd30, 1309 bytes), +0xd0 (0x18c1f0: its stack record from sub_0866fb0 has no known size)
// and +0xf8 (0x18d440).
#include <stddef.h>
#include <stdint.h>

#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include "unk/ai-controller.h"
#include "unk/anim-layer.h"       // Unk_AnimActionEx, Unk_AnimSimplePlayParams, g_1156a40
#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/common-audio.h"     // g_1565d90, sub_0016fc0
#include "unk/facts.h"            // FactDictionary, FactEntry, sub_0007480
#include "unk/game-ai.h"          // sub_008fec0, sub_00900f0, sub_00901d0, sub_0090330, sub_0107320
#include "unk/game-object.h"
#include "unk/gamelib-script.h"   // sub_07dcc00
#include "unk/nav.h"              // Unk_ActionPack
#include "unk/process.h"
#include "unk/sfx-process.h"      // g_16207d0
#include "unk/simd-vec.h"

#define CINEMATIC_CONTROLLER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/cinematic-controller.cpp"

// NavCharacter slot +0x850: the action pack in use [I] (NULL without one). [V 0x18d269]
static inline const Unk_ActionPack* Unk_NavCharVf850(Unk_NavCharacter* p)
{
    typedef const Unk_ActionPack* (*Fn)(Unk_NavCharacter*);
    return ((Fn)(*(void***)p)[0x850 / 8])(p);
}

// The pack's DC record for the character has field_08 == 0 (its animations need an
// apReference channel [I]).  Inlined into the four state-name helpers.
static inline bool Unk_CinematicNeedsApRef(Unk_NavCharacter* pChar)
{
    bool result = false;
    if (pChar) {
        if (const Unk_ActionPack* pAp = Unk_NavCharVf850(pChar)) {
            if (const Unk_CapAnimDef* pDef = sub_008fec0(pAp, (Character*)(void*)pChar))
                result = pDef->field_08 == 0;
        }
    }
    return result;
}

// Fact of a dictionary set through map-array Set (same idiom as player-pickup.cpp).
static inline void Unk_SetFactU32(FactDictionary* pDict, StringId32 key, U32 value)
{
    Unk_BoxedValue v;
    *(U32*)&v.m_value = value;
    v.m_type = 3;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}

// @func 0x0018ae30
// Constructor (emitted, no callers: the factory inlines it).  m_notify.m_instanceId is stored
// twice here (0x18aed9, 0x18aeeb, the global reloaded in between), once in the factory.
Unk_CinematicController::Unk_CinematicController()
{
    m_notify.m_instanceId = g_1156a40;
    field_1a0 = false;
    field_1a1 = false;
    field_1a2 = false;
    field_198 = 1;
    field_19c = -1.0f;
}

// @func 0x0018af50
// Slot +0x20: reset the action and the state fields.
void Unk_CinematicController::CtrlVf20()
{
    m_action20.Reset();
    field_1a0 = false;
    field_1a1 = false;
    field_1a2 = false;
    field_198 = 1;
    field_19c = -1.0f;
}

// @func 0x0018af90
// Send dialog event `id` (dialog manager g_1565d90) with the facts 0xb01c028e = the character's
// user id (+0xa8) and 0x7dbc3381 = value.  `this` is not read (callers leave rdi unset).
void Unk_CinematicController::sub_018af90(U32 id, Process* pChar, U32 value) const
{
    FactEntry entries[16];
    FactDictionary facts;
    facts.m_entries = entries;
    facts.m_capacity = 16;
    facts.m_count = 0;
    Unk_SetFactU32(&facts, 0xb01c028e, pChar->field_a8);
    Unk_SetFactU32(&facts, 0x7dbc3381, value);
    sub_0016fc0(g_1565d90, id, &facts, &g_16207d0, NULL);
}

// @func 0x0018b1a0
// Fill *pOut with the character's movement description (as corner-controller.cpp 0x195970, with
// 45 / 30 for the last two floats).  Nothing without pOut or a character.
void Unk_CinematicController::sub_018b1a0(Unk_NavCharMoveRecord* pOut)
{
    Unk_NavCharacter* pChar = GetCharacter();
    Unk_NavCharMoveRecord rec;
    if (!pOut || !pChar)
        return;
    rec.m_frame = Unk_NavCharLocatable(pChar)->m_boundFrame;
    rec.field_e0 = sub_0867170(pChar);
    rec.field_b0 = Unk_NavCharSkeletonId(pChar);
    const Unk_NavCharA78* pA78 = Unk_NavCharVfA78(pChar);
    rec.field_88[0] = 3.0f;
    rec.field_88[1] = pA78->field_14;
    rec.field_88[2] = pA78->field_18;
    rec.field_88[3] = 45.0f;
    rec.field_88[4] = 30.0f;
    rec.field_a0 = sub_07dcc00(Unk_NavCharProcess(pChar));
    rec.field_a8 = sub_08693c0(pChar);
    rec.field_80 = sub_08671d0(pChar);
    rec.field_c0 = Unk_NavCharVf660(pChar);
    *pOut = rec;
}

// @func 0x0018b6d0
// The animation list of the pack's DC record for pNpc, or NULL.  Caller 0xc7100 (npc.cpp).
const Unk_CapAnimList* sub_018b6d0(const Unk_ActionPack* pAp, Character* pNpc)
{
    const Unk_CapAnimRecord* pRec = sub_00900f0(pAp, pNpc);
    const Unk_CapAnimList* pList = NULL;
    if (pRec)
        pList = pRec->m_pList;
    return pList;
}

// @func 0x0018c1e0
// Empty.  UNRESOLVED: no callers or table references; membership and parameters unknown.
void sub_018c1e0()
{
}

// @func 0x0018c320
// Make the frame's rotation yaw-only: keep its y and w, normalised over (y, w); unchanged when
// that length is ~0.  Nothing for NULL.  No callers (inlined into 0x18c3b0).
void Unk_CinematicController::sub_018c320(BoundFrame* pFrame)
{
    if (!pFrame)
        return;
    __m128 rot = pFrame->m_loc.m_rot.m;
    __m128 yaw = _mm_blend_ps(_mm_setzero_ps(), rot, 0xa);
    pFrame->m_loc.m_rot = UnkV_NormalizeOr(yaw, UnkV_Dot4(yaw, yaw), rot);
}

// @func 0x0018cb70
// Slot +0x110: play pAnim's animation on the simple layer 0xa0e45840 (fade 1.0 in 1.0 s), then
// sub_0090330 on the pack.  Nothing without pAnim or when the animation does not exist.
void Unk_CinematicController::vf_110(Unk_ActionPack* pAp, const Unk_CapAnimSimple* pAnim)
{
    if (!pAnim)
        return;
    void* pAc = sub_07dcc00(Unk_NavCharProcess(GetCharacter()));
    Unk_AnimSimpleLayer* pLayer = sub_09f9d20(pAc, 0xa0e45840);
    if (!sub_09f99e0(pAc, pAnim->m_animId))
        return;
    Unk_AnimSimplePlayParams params;
    params.m_89 = 1;
    sub_09e1050(pLayer, pAnim->m_animId, &params);
    sub_09f5120((AnimLayer*)pLayer, 1, 1.0f, 1.0f);
    sub_0090330(pAp);
}

// @func 0x0018cc60
// Slot +0x118: the state layer's current state is one of the controller's ten state names.
bool Unk_CinematicController::vf_118() const
{
    Unk_NavCharacter* pChar = GetCharacter();
    if (!pChar)
        return false;
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    if (!pAc)
        return false;
    Unk_AnimStateLayer* pLayer = sub_09fad80(pAc);
    if (!pLayer)
        return false;
    switch ((I32)sub_09cd890(pLayer)) {   // signed compares (0x18cca2)
    case (I32)0xaa0ac736:
    case (I32)0xb2bc6987:
    case (I32)0xffdf456a:
    case (I32)0xeb97db53:
    case (I32)0xa64640df:
    case (I32)0xb20edee6:
    case (I32)0x340b0148:
    case (I32)0x20439f71:
    case (I32)0x67c2ad5e:
    case (I32)0x704939f2:
        return true;
    default:
        return false;
    }
}

// @func 0x0018cd10
// Slot +0x120: field_1a0.
bool Unk_CinematicController::vf_120() const
{
    return field_1a0;
}

// @func 0x0018cd20
// Slot +0x128: field_1a1.
bool Unk_CinematicController::vf_128() const
{
    return field_1a1;
}

// @func 0x0018d250
// State name 0xaa0ac736 when the pack's DC record for the character has field_08 == 0, else
// 0xb2bc6987.  No callers (inlined).
U32 Unk_CinematicController::sub_018d250()
{
    return Unk_CinematicNeedsApRef(GetCharacter()) ? 0xaa0ac736 : 0xb2bc6987;
}

// @func 0x0018d2a0
// As sub_018d250 with 0xffdf456a / 0xeb97db53.  No callers (inlined).
U32 Unk_CinematicController::sub_018d2a0()
{
    return Unk_CinematicNeedsApRef(GetCharacter()) ? 0xffdf456a : 0xeb97db53;
}

// @func 0x0018d2f0
// Slot +0x100: with a pack, run the weighted animation of its record on the character
// (sub_0107320), then fade the action to state sub_018d3f0 (0.4 s).
void Unk_CinematicController::vf_100()
{
    Unk_NavCharacter* pChar = GetCharacter();
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    const Unk_ActionPack* pAp = Unk_NavCharVf850(pChar);
    if (!pAp)
        return;
    const Unk_CapWeightedAnim* pAnim = sub_00901d0(pAp, (Character*)(void*)pChar);
    if (!pAnim)
        return;
    sub_0107320(Unk_NavCharProcess(pChar), pAnim->m_animId, 0, 0, false);
    m_action20.sub_09c9120();
    m_action20.sub_09c80f0(pAc, sub_018d3f0(), NULL, false, false, 0.0f, 0.4f, 0.4f, 2, 2, 0);
}

// @func 0x0018d3f0
// As sub_018d250 with 0xa64640df / 0xb20edee6.  No callers (inlined into vf_100).
U32 Unk_CinematicController::sub_018d3f0()
{
    return Unk_CinematicNeedsApRef(GetCharacter()) ? 0xa64640df : 0xb20edee6;
}

// @func 0x0018d630
// As sub_018d250 with 0x340b0148 / 0x20439f71.  No callers (inlined into 0x18d440).
U32 Unk_CinematicController::sub_018d630()
{
    return Unk_CinematicNeedsApRef(GetCharacter()) ? 0x340b0148 : 0x20439f71;
}

// @func 0x0018d680
// Slot +0x108: the action does not run, and its transition destination is absent or at
// phase >= 1.
bool Unk_CinematicController::vf_108()
{
    bool result = false;
    if (m_action20.m_1c != 1) {
        Unk_NavCharacter* pChar = GetCharacter();
        void* pAc = NULL;
        if (pChar)
            pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
        const Unk_AnimStateInstance* pInst = m_action20.GetTransitionDestInstance((const void*)pAc);
        result = true;
        if (pInst && !(pInst->sub_09e2e50() >= 1.0f))
            result = false;
    }
    return result;
}

// @func 0x0018d6e0
// Name: UpdateStatus [string-evidence: assert function name].  Update the action; when it does
// not run, clear field_1a0 / field_1a1; when it runs past field_19c (>= 0), notify the character
// (only while m_notify holds an instance) and reset the action.
void Unk_CinematicController::UpdateStatus()
{
    Unk_NavCharacter* pNavChar = GetCharacter();
    RECON_ASSERT(pNavChar, "pNavChar", CINEMATIC_CONTROLLER_FILE, "UpdateStatus", 0x345);
    void* pAnimControl = sub_07dcc00(Unk_NavCharProcess(pNavChar));
    RECON_ASSERT(pAnimControl, "pAnimControl", CINEMATIC_CONTROLLER_FILE, "UpdateStatus", 0x347);
    m_action20.Update(pAnimControl);
    if (field_1a0 || field_1a1) {
        if (m_action20.m_1c != 1) {
            field_1a0 = false;
            field_1a1 = false;
            return;
        }
    } else if (m_action20.m_1c != 1) {
        return;
    }
    if (field_19c >= 0.0f && m_action20.GetAnimPhase(pAnimControl) >= field_19c) {
        if (g_1156a40 != m_notify.m_instanceId) {
            sub_0874e10(&m_notify, m_action20.m_instanceId);
            sub_0872a20(pNavChar, &m_notify, "", 0, "");
        }
        m_action20.Reset();
    }
}

// @func 0x0018d830
// Slot +0x60: the action runs (m_1c == 1).
bool Unk_CinematicController::CtrlVf60() const
{
    return m_action20.m_1c == 1;
}

// @func 0x0018d840
// Slot +0xd8: empty.
void Unk_CinematicController::vf_d8()
{
}

// @func 0x0018d850
// Factory: a new controller (0x1b0 bytes).  Callers 0x9f2b0, 0x12fb20, 0x133b70.
Unk_CinematicController* sub_018d850()
{
    return new Unk_CinematicController;
}

// @func 0x0018d980 sym=_ZN23Unk_CinematicControllerD0Ev
// @func 0x0018d970 sym=_ZN23Unk_CinematicControllerD2Ev
// Destructor: nothing of its own (D0 0x18d980 frees the object).
Unk_CinematicController::~Unk_CinematicController()
{
}
