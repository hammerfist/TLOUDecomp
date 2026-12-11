// TU 825 (path unknown), 0x7f11a0..0x7f1813, 12 functions.  Reconstruction by o55-glp-2.
// No source-path or assert string; sits between character-leg-ik-controller.cpp (TU 824) and
// TU 826, and its vtable vt_14e3830 is the one the controller constructor stores at +0x10
// (0x7eefb4); module gamelib (leg IK), the exact path stays unknown.
//
// Unk_14e3830 (unk/leg-ik.h), a leg IK solver derived from Unk_14e3990 (TU 827).  It records
// both ankles in the character's frame once (m_40 / m_50); every frame it either replays the
// recorded results (m_60 / m_70, once m_81 is set) or, when the raycaster has ground hits for
// both feet, solves both feet with 0x7f1ce0 against a flat up plane, records the results in the
// character's frame and passes them to DoLegIk.
//
// The TU also holds the out-of-line copies of ILegIk's empty slots 6, 7, 15, 16, 17 that every
// ILegIk vtable points to (inline in the original header, emitted here first; INFERRED), and
// the implicit destructor pair and inline slot 8 of Unk_14e3830.
#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/bound-frame.h"    // Locator, BoundFrame::GetLocatorWs, UnkQ_Rotate / UnkQ_InvRotate
#include "unk/game-object.h"    // Character (m_boundFrame +0xd0)
#include "unk/anim-layer.h"     // sub_0a17480
#include "unk/leg-ik.h"

// @func 0x007f11a0
// Base ILegIk slot 4 (m_blend = 0), then both recorded flags cleared (one 16-bit store).
void Unk_14e3830::vf_20()
{
    ILegIk::vf_20();
    m_80 = false;
    m_81 = false;
}

// @func 0x007f11c0
float Unk_14e3830::vf_48(Unk_LegIkScaleSource* pSource)
{
    return m_blend;
}

// @func 0x007f11d0
// pArg is the controller (raycaster +0xf10, sub_07ef750 / sub_07ef760).  `flag` is not read.
void Unk_14e3830::vf_28(U8* pCharacter, void* pArg, bool flag)
{
    Character* pChar = (Character*)pCharacter;
    Unk_14e36d0* pCtrl = (Unk_14e36d0*)pArg;
    const Locator loc = pChar->m_boundFrame.GetLocatorWs();
    const __m128 pos = loc.m_pos.m;
    const __m128 rot = loc.m_rot.m;

    if (!m_80) {
        m_40 = Unk_Vec4(UnkQ_InvRotate(rot, _mm_sub_ps(sub_0a17480(m_pLeft, m_pLeft->m_joints[3])->m, pos)));
        m_50 = Unk_Vec4(UnkQ_InvRotate(rot, _mm_sub_ps(sub_0a17480(m_pRight, m_pRight->m_joints[3])->m, pos)));
        if (g_16e3271) {
            m_40.m[1] += g_16e3274[0];
            m_50.m[1] += g_16e3274[1];
        }
        m_80 = true;
    }
    const __m128 localL = m_40.m;
    const __m128 localR = m_50.m;

    Unk_LegRaycaster* pRaycaster = (Unk_LegRaycaster*)pCtrl->m_raycaster;
    const U8 hit0 = sub_07bb780(pRaycaster, 0, -1.0f)[0];
    const U8* pHit1 = sub_07bb780(pRaycaster, 1, -1.0f);

    Unk_Vec4 resL;
    Unk_Vec4 resR;
    if (m_81) {
        resL = Unk_Vec4(_mm_add_ps(pos, UnkQ_Rotate(rot, m_60.m)));
        resR = Unk_Vec4(_mm_add_ps(pos, UnkQ_Rotate(rot, m_70.m)));
    } else {
        if (!hit0 || !pHit1[0])
            return;
        const Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        const Unk_Vec4 footL(_mm_add_ps(pos, UnkQ_Rotate(rot, localL)));
        const Unk_Vec4 footR(_mm_add_ps(pos, UnkQ_Rotate(rot, localR)));
        const float y = loc.m_pos.m[1];
        resL = sub_07f1ce0(pChar, pCtrl, up, 0, y, footL, &m_1c, 1);
        resR = sub_07f1ce0(pChar, pCtrl, up, 1, y, footR, &m_1d, 1);
        pCtrl->sub_07ef750(m_1c);
        pCtrl->sub_07ef760(m_1d);
        m_60 = Unk_Vec4(UnkQ_InvRotate(rot, _mm_sub_ps(resL.m, pos)));
        m_70 = Unk_Vec4(UnkQ_InvRotate(rot, _mm_sub_ps(resR.m, pos)));
        m_81 = true;
    }
    // The original passes copies (by-value parameters in the original signature [I]).
    DoLegIk(pCharacter, (Unk_LegIkState*)pCtrl, Unk_Vec4(resL), Unk_Vec4(resR));
}

// @func 0x007f1790
void Unk_14e3830::vf_58()
{
    m_80 = false;
    m_81 = false;
}

// Implicit destructor pair of Unk_14e3830 (ILegIk's destructor is inline and empty).
// @func 0x007f17a0 sym=_ZN11Unk_14e3830D2Ev
// @func 0x007f17b0 sym=_ZN11Unk_14e3830D0Ev

// @func 0x007f17c0
void ILegIk::vf_30()
{
}

// @func 0x007f17d0
void ILegIk::vf_38()
{
}

// Unk_14e3830::vf_40 (slot 8) is inline in unk/leg-ik.h and emitted here with the vtable.
// @func 0x007f17e0 sym=_ZN11Unk_14e38305vf_40Ev

// @func 0x007f17f0
float ILegIk::vf_78(float def)
{
    return def;
}

// @func 0x007f1800
void ILegIk::vf_80(float* pLo, float* pHi)
{
}

// @func 0x007f1810
bool ILegIk::vf_88()
{
    return false;
}
