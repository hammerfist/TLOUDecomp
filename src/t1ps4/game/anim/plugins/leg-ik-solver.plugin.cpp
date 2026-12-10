// t1ps4/src/game/anim/plugins/leg-ik-solver.plugin.cpp (TU 327, 0x280b10..0x2839a5, 20 functions;
// 9 reconstructed here).
// Path: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/anim/plugins/
// leg-ik-solver.plugin.cpp' (AdjustRootPositionFromLegs, 0x2816e0).
// Reconstruction by o55-ganim-1 (partial).
//
// Leg IK solver anim plugin.  The entry sub_0283790 (called by TU 328's plugin function) builds a
// solver object on the stack over the plugin data (parameters at +0x120, output at +0x370), the
// joint chain and the object transform, and runs its solve slot: vt_149b7e0 for parameter kinds 2
// and 3, vt_149b808 for kind 1.  The vt_149b808 solve brings the two world points of the
// parameters into object space and runs the two-leg solve sub_0281450.
//
// NOT reconstructed (large SIMD/trig solver code, left for a later pass; claims released):
//   0x280b30 (2323 B, per-leg solve: asinf / acosf / _FSin), 0x2816e0 (1805 B,
//   AdjustRootPositionFromLegs [N assert function]), 0x281e30 (210 B), 0x281f10 (128 B),
//   0x281f90 (1072 B), 0x2823c0 (324 B, damped-spring step), 0x282510 (369 B), 0x282690 (1007 B),
//   0x282a80 (1995 B, vt_149b7e0 solve), 0x283250 (982 B).
// Class names UNRESOLVED (no type records); roles INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/anim-layer.h"   // Unk_JointChainBase
#include "unk/bound-frame.h"  // UnkQ_InvRotate
#include "unk/game-anim.h"    // Unk_LegIkPluginData, Unk_LegIkSolverParams, sub_0283790
#include "unk/simd-vec.h"     // Unk_Vec4, Unk_Mat44, sub_0cd1060

// Solver base: 0x28 bytes, vtable of 3 slots (D1, D0, solve).  [V 0x2837be..0x2837e4]
class Unk_LegIkSolver
{
public:
    virtual ~Unk_LegIkSolver() {}
    virtual void Solve() = 0;   // slot 2

    void  sub_0280b10(Unk_JointChainBase* pChain, const Unk_Mat44* pXform, Unk_LegIkPluginData* pData);
    void  sub_0281450(const Unk_Vec4& left, const Unk_Vec4& right);   // not reconstructed
    float sub_0281df0(float def) const;
    void  sub_0281e10(float* pMin, float* pMax) const;

    const Unk_LegIkSolverParams* m_pParams;   // +0x08 [V] plugin data +0x120
    U8*                          m_pOut;      // +0x10 [V] plugin data +0x370
    Unk_JointChainBase*          m_pChain;    // +0x18 [V 0x28148b] joint chain
    const Unk_Mat44*             m_pXform;    // +0x20 [V 0x28365d] object transform (rows 0..2 rotation,
                                              //        row 3 position) [I]
};

// Solver for parameter kinds 2 and 3: vt_149b7e0 (0x283980, 0x283990, 0x282a80).
class Unk_LegIkSolver_149b7e0 : public Unk_LegIkSolver
{
public:
    Unk_LegIkSolver_149b7e0(Unk_JointChainBase* pChain, const Unk_Mat44* pXform, Unk_LegIkPluginData* pData)
    {
        sub_0280b10(pChain, pXform, pData);
    }
    virtual ~Unk_LegIkSolver_149b7e0();
    virtual void Solve();   // 0x282a80, not reconstructed
};

// Solver for parameter kind 1: vt_149b808 (0x283970, 0x2839a0, 0x283630).
class Unk_LegIkSolver_149b808 : public Unk_LegIkSolver
{
public:
    Unk_LegIkSolver_149b808(Unk_JointChainBase* pChain, const Unk_Mat44* pXform, Unk_LegIkPluginData* pData)
    {
        sub_0280b10(pChain, pXform, pData);
    }
    virtual ~Unk_LegIkSolver_149b808();
    virtual void Solve();   // 0x283630
};

// @func 0x00280b10 sym=_ZN15Unk_LegIkSolver11sub_0280b10EP18Unk_JointChainBasePK9Unk_Mat44P19Unk_LegIkPluginData
// INFERRED: bind the solver to the plugin data, chain and transform (inlined into the constructors).
void Unk_LegIkSolver::sub_0280b10(Unk_JointChainBase* pChain, const Unk_Mat44* pXform, Unk_LegIkPluginData* pData)
{
    m_pParams = &pData->m_params;
    m_pOut = pData->m_out;
    m_pChain = pChain;
    m_pXform = pXform;
}

// @func 0x00281df0 sym=_ZNK15Unk_LegIkSolver11sub_0281df0Ef
// INFERRED: m_118 for kind 3 when m_114 is set, else the argument (xmm0 returned untouched).
float Unk_LegIkSolver::sub_0281df0(float def) const
{
    if (m_pParams->m_kind == 3 && m_pParams->m_114)
        return m_pParams->m_118;
    return def;
}

// @func 0x00281e10 sym=_ZNK15Unk_LegIkSolver11sub_0281e10EPfS0_
// INFERRED: limits (-100, 100) for kind 3; unchanged otherwise.
void Unk_LegIkSolver::sub_0281e10(float* pMin, float* pMax) const
{
    if (m_pParams->m_kind == 3) {
        *pMin = -100.0f;
        *pMax = 100.0f;
    }
}

// Locator of a transform: rotation quaternion of rows 0..2 (w cleared; sub_0cd1060) and the
// position row 3 (w = 1).  [V 0x28365d..0x2836ad]
static inline Locator Unk_XformToLocator(const Unk_Mat44& xform)
{
    __m128i zero = _mm_setzero_si128();
    Unk_Mat44 m;
    m.row[0].m = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(xform.row[0].m), 0x3f));
    m.row[1].m = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(xform.row[1].m), 0x3f));
    m.row[2].m = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(xform.row[2].m), 0x3f));
    m.row[3].m = _mm_blend_ps(xform.row[3].m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    Unk_Vec4 rot;
    sub_0cd1060(&rot, m);
    return Locator(m.row[3].m, rot.m);
}

// @func 0x00283630 sym=_ZN23Unk_LegIkSolver_149b8085SolveEv
// INFERRED: with both parameter flags set, the two world points in object space, then the
// two-leg solve.
void Unk_LegIkSolver_149b808::Solve()
{
    if (m_pParams && (m_pParams->m_10 & 1) && (m_pParams->m_40 & 1)) {
        Locator loc = Unk_XformToLocator(*m_pXform);
        Unk_Vec4 left(UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(m_pParams->m_e0.m, loc.m_pos.m)));
        Unk_Vec4 right(UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(m_pParams->m_f0.m, loc.m_pos.m)));
        sub_0281450(left, right);
    }
}

// @func 0x00283790
// INFERRED: solver entry (both solve slots inlined or called directly).
void sub_0283790(Unk_JointChainBase* pChain, const Unk_Mat44* pXform, Unk_LegIkPluginData* pData,
                 void* pUnused)
{
    (void)pUnused;
    if (pData->m_flags & 8) {
        U8 kind = pData->m_params.m_kind;
        if ((U32)(kind - 2) < 2) {
            Unk_LegIkSolver_149b7e0 solver(pChain, pXform, pData);
            solver.Solve();
        } else if (kind == 1) {
            Unk_LegIkSolver_149b808 solver(pChain, pXform, pData);
            solver.Solve();
        }
    }
}

// @func 0x00283970 sym=_ZN23Unk_LegIkSolver_149b808D2Ev
// @func 0x002839a0 sym=_ZN23Unk_LegIkSolver_149b808D0Ev
Unk_LegIkSolver_149b808::~Unk_LegIkSolver_149b808()
{
}

// @func 0x00283980 sym=_ZN23Unk_LegIkSolver_149b7e0D2Ev
// @func 0x00283990 sym=_ZN23Unk_LegIkSolver_149b7e0D0Ev
Unk_LegIkSolver_149b7e0::~Unk_LegIkSolver_149b7e0()
{
}
