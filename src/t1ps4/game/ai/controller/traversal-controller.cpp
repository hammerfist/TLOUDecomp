// t1ps4/src/game/ai/controller/traversal-controller.cpp (TU 182, 0x15cde0..0x1631a3, 54 functions).
// Reconstruction by o55-gctl-5 (partial: the small functions; the rest of the TU is not
// reconstructed yet).  Path from the assert strings of the TU (__FILE__ passed with
// 'SelectBestVarTapAnims' at 0x15dda2).
//
// The NPC traversal controller (Unk_TraversalController in unk/ai-controller.h, vtable
// vt_1492680, 39 slots; the jump / vault part is traversal-controller-jump-vault.cpp, TU 194).
// Its state: two anim actions (+0x20, +0xc0), the selected variable traversal anims
// (m_pVarTapAnims +0x288) with the exit index (+0x280), the run state m_state (+0x250) and the
// flag word +0x290.
//
// Names: none added; every function keeps its placeholder.  Roles in comments are INFERRED
// unless marked [V].
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"
#include "unk/anim-layer.h"       // AnimAction, Unk_AnimActionEx, sub_09f99e0, sub_09f2960, sub_09dbeb0
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_Rotate
#include "unk/game-ai.h"          // sub_00c6f50, Unk_TapAnimSetEntry
#include "unk/gamelib-script.h"   // sub_07dcc00
#include "unk/nav.h"              // TraversalActionPack, sub_08990d0
#include "unk/process.h"
#include "unk/simd-vec.h"

// x clamped to [0, 1] (NaN gives 0); the same expression as in TU 194. [V 0x162950..0x162981]
static inline float Unk_Limit01(float x)
{
    return (x <= 1.0f) ? ((0.0f <= x) ? x : 0.0f) : 1.0f;
}

// Flag bits 3..11 of the traversal pack (+0x1a4) tested as one group; the same group as
// npc-action-pack-util.cpp (TU 108) tests. [V 0x161e04..0x161e2e]
static inline bool Unk_TapHasBits3To11(const TraversalActionPack* pTap)
{
    return pTap->m_bit3 || pTap->m_bit4 || pTap->m_bit5 || pTap->m_bit6 || pTap->m_bit7 ||
           pTap->m_bit8 || pTap->m_bit9 || pTap->m_bit10 || pTap->m_bit11;
}

// @func 0x0015cf50
// Slot +0x20: reset both actions and the traversal state (state 0, no anims selected, flag 6
// set, bits 2..5 and 8..10 cleared, identity pack locator).
void Unk_TraversalController::CtrlVf20()
{
    m_actionC0.Reset();
    m_action20.Reset();
    m_state = 0;
    field_264 = 0.0f;
    field_270 = _mm_setzero_ps();
    m_pVarTapAnims = NULL;
    m_flags2 = 0;
    m_flags3 = 0;
    m_flags4 = 0;
    m_flags5 = 0;
    m_flags6 = 1;
    m_flags8 = 0;
    m_flags9 = 0;
    m_flags10 = 0;
    field_228 = 0.5f;
    field_22c = 0.0f;
    field_230 = 0.0f;
    field_234 = 0.0f;
    field_238 = 1;
    field_240 = _mm_setzero_ps();
    m_apLoc = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    field_2c0 = (I32)0xc0000000;
    field_2c8 = -1;
}

// @func 0x0015d250
// None of the flag bits 2..5 is set.  No callers.
bool Unk_TraversalController::sub_015d250() const
{
    return !m_flags2 && !m_flags3 && !m_flags4 && !m_flags5;
}

// @func 0x0015d260
// Request state 0xfa5eb96e on the +0xc0 action (blend -1), then clear flag 10 and the mesh
// handle.  No callers.
void Unk_TraversalController::sub_015d260()
{
    Unk_NavCharacter* pChar = GetCharacter();
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    m_actionC0.Request(pAc, 0xfa5eb96e, 0, NULL, -1.0f);
    m_actionC0.sub_09c9120();
    m_flags10 = 0;
    // One 8-byte store in the image [V 0x15d2aa]: the original id is probably one 64-bit
    // value; Unk_NavId's three members give three stores here.
    m_hMesh220.m_id.m_index = 0;
    m_hMesh220.m_id.m_unique = 0;
    m_hMesh220.m_id.m_iPoly = 0;
}

// @func 0x0015d2c0
// Slot +0x60: busy while the character has a pack (sub_0868880) and either vf_f8 holds, one of
// the actions is running (m_1c == 1), or variable anims are selected with a non-zero state.
bool Unk_TraversalController::CtrlVf60() const
{
    if (!sub_0868880(GetCharacter()))
        return false;
    if (vf_f8())
        return true;
    if (m_actionC0.m_1c == 1)
        return true;
    if (m_action20.m_1c == 1)
        return true;
    if (!m_pVarTapAnims)
        return false;
    return m_state != 0;
}

// @func 0x0015d330
// Variable traversal anims are selected.  No callers.
bool Unk_TraversalController::sub_015d330() const
{
    return m_pVarTapAnims != NULL;
}

// @func 0x0015d8e0
// Empty.  No callers.  UNRESOLVED: parameters and class membership.
void Unk_TraversalController::sub_015d8e0()
{
}

// @func 0x0015dfc0
// Slot +0x80: flag mask for the character's pack: 1 without a traversal pack, 8 when the pack's
// bit 2 is set, 0x80000 when vf_100 accepts the pack's kind byte (+0x1a0), else 1.
U32 Unk_TraversalController::CtrlVf80()
{
    const TraversalActionPack* pAp = (const TraversalActionPack*)sub_0868880(GetCharacter());
    if (!pAp)
        return 1;
    if (pAp->m_type != Unk_ActionPack::kTraversalActionPack)
        return 1;
    if (pAp->m_bit2)
        return 8;
    return vf_100(pAp->field_1a0) ? 0x80000 : 1;
}

// @func 0x0015f3a0
// Play state 0x8aba861d on the +0xc0 action (no ap reference, blend 0 / 0.4 / 0.4, finish
// condition 2), then sub_09c9120.  No callers.
void Unk_TraversalController::sub_015f3a0()
{
    void* pAc = sub_07dcc00(Unk_NavCharProcess(GetCharacter()));
    m_actionC0.sub_09c80f0(pAc, 0x8aba861d, NULL, false, false, 0.0f, 0.4f, 0.4f, 2, 2, 0);
    m_actionC0.sub_09c9120();
}

// @func 0x0015ff80
// Slot +0xd8: empty.
void Unk_TraversalController::vf_d8()
{
}

// @func 0x0015ff90
// Slot +0xf8: flag 6 is clear.
bool Unk_TraversalController::vf_f8() const
{
    return !m_flags6;
}

// @func 0x0015ffa0
// Slot +0x120: offset for this frame [I]: zero without a pack; in state 3 (after sub_018eed0)
// field_270 scaled by blend curve 3 at the phase of the current anim state instance; in state 9
// field_270 * dt / field_264 (refined reciprocal).
Unk_Vec4 Unk_TraversalController::vf_120()
{
    Unk_Vec4 result = _mm_setzero_ps();
    Unk_NavCharacter* pChar = GetCharacter();
    TraversalActionPack* pAp = (TraversalActionPack*)sub_0868880(pChar);
    if (pAp) {
        switch (m_state) {
        case 3: {
            sub_018eed0(pAp);
            void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
            const float phase = sub_09fbd50(sub_09fad80(pAc))->sub_09e2e50();
            result = _mm_mul_ps(_mm_set1_ps(sub_09dbeb0(3, phase)), field_270.m);
            break;
        }
        case 9: {
            const float dt = GetProcessDeltaTime();
            result = _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(dt), field_270.m),
                                UnkV_RecipNR(_mm_set1_ps(field_264)));
            break;
        }
        }
    }
    return result;
}

// @func 0x00160090
// Slot +0x100: kind 1 or 2.
bool Unk_TraversalController::vf_100(U32 kind) const
{
    return kind == 1 || kind == 2;
}

// @func 0x001600a0
// The pack's frame (sub_0891390) moved by the offset field_240 rotated into world space.
BoundFrame Unk_TraversalController::sub_01600a0(TraversalActionPack* pAp)
{
    BoundFrame frame = pAp->sub_0891390();
    const __m128 offset = UnkQ_Rotate(frame.GetLocatorWs().m_rot.m, field_240.m);
    const Unk_Vec4 posWs = _mm_add_ps(offset, frame.GetLocatorWs().m_pos.m);
    frame.sub_0a7c000(posWs);
    return frame;
}

// @func 0x00161db0
// Check the anim animId for the character: flag 2 when the anim is missing, flag 5 when it lacks
// channel 0xeb87513f, or lacks 0xcb6a9241 while the pack has any of the bits 3..11.  True when
// neither flag is set.
bool Unk_TraversalController::sub_0161db0(const TraversalActionPack* pAp, U32 animId)
{
    void* pAc = sub_07dcc00(Unk_NavCharProcess(GetCharacter()));
    const Unk_9f99e0_Entry* pAnim = sub_09f99e0(pAc, animId);
    if (!pAnim) {
        m_flags2 = 1;
    } else {
        const void* pChan0 = sub_09f2960(pAnim, 0xeb87513f);
        const void* pChan1 = sub_09f2960(pAnim, 0xcb6a9241);
        if (!pChan0) {
            m_flags5 = 1;
        } else {
            const bool needChan1 = Unk_TapHasBits3To11(pAp);   // computed first [V 0x161e04]
            if (!pChan1 && needChan1)
                m_flags5 = 1;
        }
    }
    return !m_flags2 && !m_flags5;
}

// @func 0x00162230
// Empty.  No callers.  UNRESOLVED: parameters and class membership.
void Unk_TraversalController::sub_0162230()
{
}

// @func 0x00162240
// Sum of field_30 over the entries of the pack's DC anim set that match the character.
// No callers.
I32 Unk_TraversalController::sub_0162240(const TraversalActionPack* pAp)
{
    I32 index = 0;
    I32 sum = 0;
    for (const Unk_TapAnimSetEntry* pEntry = sub_00c6f50(pAp, GetCharacter(), &index); pEntry;
         pEntry = sub_00c6f50(pAp, GetCharacter(), &index)) {
        sum += pEntry->field_30;
        index++;
    }
    return sum;
}

// @func 0x001622b0
// Empty.  No callers.  UNRESOLVED: parameters and class membership.
void Unk_TraversalController::sub_01622b0()
{
}

// @func 0x001622c0
// Empty.  Called from TU 194 with (pack, true).
void Unk_TraversalController::sub_01622c0(TraversalActionPack* pAp, bool b)
{
}

// @func 0x001622d0
// Mesh of the handle +0x220 (NULL when stale).
Unk_NavMesh* Unk_TraversalController::sub_01622d0()
{
    return sub_08990d0(&m_hMesh220);
}

// @func 0x00162950
// Slot +0x108: blend curve field_238 at field_22c clamped to [0, 1].
float Unk_TraversalController::vf_108() const
{
    return sub_09dbeb0(field_238, Unk_Limit01(field_22c));
}

// @func 0x00162990
// Slot +0x110: 1 when flag 1 is set, else 0.
float Unk_TraversalController::vf_110() const
{
    return m_flags1 ? 1.0f : 0.0f;
}

// @func 0x00163170 sym=_ZN23Unk_TraversalControllerD2Ev
// @func 0x00163180 sym=_ZN23Unk_TraversalControllerD0Ev
// Destructor: nothing of its own (D0 0x163180 frees the object).
Unk_TraversalController::~Unk_TraversalController()
{
}

// @func 0x00163190 sym=_ZN23Unk_TraversalController5vf_b0Ev
// @func 0x001631a0 sym=_ZNK23Unk_TraversalController6vf_118Ev
// (inline in Unk_TraversalController: vf_b0 is empty, vf_118 returns true; emitted here after
// the destructor, in vtable order)
