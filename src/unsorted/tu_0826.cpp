// TU 826 (path unknown), 0x7f1820..0x7f19e5, 11 functions.  Reconstruction by o55-glp-2.
// No source-path or assert string; sits between TU 825 and TU 827 (both leg IK solvers), and its
// vtable vt_14e38e0 is the one the controller constructor stores at +0xe0 (0x7eefd5); module
// gamelib (leg IK), the exact path stays unknown.
//
// Unk_14e38e0 (unk/leg-ik.h), a leg IK solver derived from Unk_14e3990 (TU 827).  Its root
// adjustment records five heights (both ankles, both goals, the root) before the base
// adjustment runs; the controller hands them out through its slot 30 (0x7f05f0 -> 0x7f18b0), and
// sub_07f1860 (called from t1ps4 code) turns them into a clamped root offset range.  Slot 15
// returns an override value set through controller slot 29 (0x7f05e0 -> 0x7f1850).
//
// Also here: ILegIk's inline slot 8 (0x7f19d0, first emitted in this TU because TU 825 overrides
// it; INFERRED inline in the original header) and the implicit destructor pair and inline slot 9
// of Unk_14e38e0.
#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/anim-layer.h"     // sub_0a17480
#include "unk/leg-ik.h"

// @func 0x007f1820
void Unk_14e38e0::vf_20()
{
    ILegIk::vf_20();
    m_44 = false;
    m_40 = 0.0f;
    m_45 = false;
}

// @func 0x007f1850
void Unk_14e38e0::sub_07f1850(float value)
{
    m_40 = value;
    m_44 = true;
}

// @func 0x007f1860
// From the recorded heights: m_0 = (top + (root - top)) - root (a Lerp(top, root, 1) as
// compiled), m_4 = top + 0.1 - root, m_8 = the smaller goal-minus-ankle drop clamped to
// [m_4, m_0], where top is the higher goal.  Roles INFERRED.
Unk_LegIkRange sub_07f1860(const Unk_LegIkHeights& h)
{
    const float dl = h.m_08 - h.m_00;
    const float dr = h.m_0c - h.m_04;
    const float drop = dr < dl ? dr : dl;
    const float top = h.m_08 > h.m_0c ? h.m_08 : h.m_0c;
    const float root = h.m_10;
    Unk_LegIkRange r;
    // Q14: m_4 before m_0; the image computes top + 0.1 before root - top.
    r.m_4 = (top + 0.1f) - root;
    r.m_0 = (top + (root - top)) - root;
    const float v = drop > r.m_4 ? drop : r.m_4;
    r.m_8 = v < r.m_0 ? v : r.m_0;
    return r;
}

// @func 0x007f18b0
// pCharacter (the controller's m_pCharacter, 0x7f05f6) is not read.
Unk_LegIkHeightsResult Unk_14e38e0::sub_07f18b0(Character* pCharacter)
{
    const bool valid = m_45;    // read before the result is initialised, as compiled [I]
    Unk_LegIkHeightsResult r;
    if (valid) {
        r.m_heights.m_00 = m_heights.m_00;
        r.m_heights.m_04 = m_heights.m_04;
        r.m_heights.m_08 = m_heights.m_08;
        r.m_heights.m_0c = m_heights.m_0c;
        r.m_heights.m_10 = m_heights.m_10;
        r.m_valid = true;
    }
    return r;
}

// @func 0x007f18f0
float Unk_14e38e0::vf_78(float def)
{
    return m_44 ? m_40 : def;
}

// @func 0x007f1900
void Unk_14e38e0::vf_80(float* pLo, float* pHi)
{
    *pLo = -100.0f;
    *pHi = 100.0f;
}

// @func 0x007f1910
void Unk_14e38e0::AdjustRootPositionFromLegs(void* pObject, Unk_LegIkState* pState,
                                             const Unk_Vec4& leftLeg, const Unk_Vec4& rightLeg)
{
    m_45 = true;
    m_heights.m_08 = leftLeg.m[1];
    m_heights.m_0c = rightLeg.m[1];
    m_heights.m_10 = sub_0a17480(m_pLeft, m_pLeft->m_joints[0])->m[1];
    m_heights.m_00 = sub_0a17480(m_pLeft, m_pLeft->m_joints[3])->m[1];
    m_heights.m_04 = sub_0a17480(m_pRight, m_pRight->m_joints[3])->m[1];
    ILegIk::AdjustRootPositionFromLegs(pObject, pState, leftLeg, rightLeg);
}

// Implicit destructor pair of Unk_14e38e0.
// @func 0x007f19b0 sym=_ZN11Unk_14e38e0D1Ev
// @func 0x007f19c0 sym=_ZN11Unk_14e38e0D0Ev

// @func 0x007f19d0
float ILegIk::vf_40()
{
    return -0.4f;
}

// Unk_14e38e0::vf_48 (slot 9) is inline in unk/leg-ik.h and emitted here with the vtable.
// @func 0x007f19e0 sym=_ZN11Unk_14e38e05vf_48EP20Unk_LegIkScaleSource
