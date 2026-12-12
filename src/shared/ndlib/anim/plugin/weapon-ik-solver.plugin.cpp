// shared/src/ndlib/anim/plugin/weapon-ik-solver.plugin.cpp (TU 1150, 0xa231b0..0xa24969, 5 functions).
// Reconstruction by o55-ndanim-22.  Path from the assert file string of SolveWeaponIk and
// SolveArmIk; both names come from the same asserts [string-evidence], as do the local names
// finalLocator / finalLocOs.
//
// SolveWeaponIk: takes the two joints (a, b) of each hand from the solver data, expresses the
// other hand's joint a relative to its joint b, carries that relative transform onto the
// active hand's joint b, re-normalises the rotation rows and hands the resulting locator, with
// a weight that fades out as the two b joints move apart (0.2 .. 0.35), to the arm solver
// sub_0a23390.  SolveArmIk runs the arm solver for both arms towards two given locators.
//
// Not reconstructed: sub_0a23390 (0xa23390, 3348 bytes, the two-bone arm solver: asinf, _FSin,
// joint-chain setters).  It is declared below with the prototype its two callers show.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"        // RECON_ASSERT
#include "unk/simd-vec.h"      // Unk_Mat44, sub_0cd1060, UnkV_* helpers
#include "unk/bound-frame.h"   // Locator
#include "unk/anim-layer.h"    // Unk_JointChainBase, sub_0a176b0

typedef uint8_t  U8;
typedef uint32_t U32;
typedef int16_t  I16;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/plugin/weapon-ik-solver.plugin.cpp";

// Joints of one arm, 8 bytes.  [V 0xa240d8, 0xa240f2, 0xa247ba]
struct Unk_WeaponIkArm
{
    U8  pad_00[4];   // +0x00 read by sub_0a23390 only (UNRESOLVED)
    I16 m_joint0;    // +0x04 skeleton joint (sign-extended)
    I16 m_joint1;    // +0x06 skeleton joint
};

// Solver data.  File-local overlay: only this TU reads the fields (the caller sub_0a1e730, TU
// 1140, passes the pointer through).  Offsets [V] in SolveWeaponIk / SolveArmIk.
struct Unk_WeaponIkData
{
    U8              pad_000[0xa0];
    float           m_maxWeight;     // +0xa0 [V 0xa24736] upper bound of the weapon IK weight
    U8              m_hand;          // +0xa4 [V 0xa240c8] 0 / 1: the hand that is moved
    U8              pad_a5;
    Unk_WeaponIkArm m_hands[2];      // +0xa6 [V]
    U8              pad_b6[0xa];
    float           m_armWeight;     // +0xc0 [V 0xa24837] SolveArmIk weight
    U8              pad_c4[0xc];
    Locator         m_armTargets[2]; // +0xd0 [V 0xa24801, 0xa248bc] object-space targets
    Unk_WeaponIkArm m_arms[2];       // +0x110 [V 0xa2489b, 0xa24946]
};

// Target of the arm solver, built on the stack by both callers (0x28 bytes).  The 16 bytes at
// +0x10 are never written by either caller.
struct Unk_ArmIkTarget
{
    __m128 m_pos;      // +0x00 [V] translation of the final locator
    __m128 m_10;       // +0x10 not written [V]
    float  m_weight;   // +0x20 [V]
    bool   m_flag;     // +0x24 [V] SolveWeaponIk false, SolveArmIk true (role UNRESOLVED)
};

// Same TU, not reconstructed.  Returns a value in eax that both callers ignore (type INFERRED).
bool sub_0a23390(const Unk_ArmIkTarget* pTarget, const Unk_WeaponIkArm* pArm, Unk_JointChainBase* pChain,
                 const Locator* pFinalLoc);   // 0xa23390

// Lanes x, y, z finite (w ignored).
static inline bool IsFinite3(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(_mm_permute_ps(v, 0xa4), inf), inf)) == 0;
}

// Row matrix of a joint locator (pos at p[0], rotation at p[1]): rows 0-2 from the quaternion,
// row 3 (pos, 1).  Same sequence as feature-db.cpp's Unk_LocatorToMat44.
static inline Unk_Mat44 LocToMat44(const Unk_Vec4* p)
{
    __m128 q = p[1].m;
    __m128 q2 = _mm_add_ps(q, q);
    __m128 yzx = _mm_permute_ps(q, 9), zxy = _mm_permute_ps(q, 0x12);
    __m128 sq = _mm_mul_ps(q, q2);
    __m128 w2 = UnkV_Splat3(q2);
    __m128 diag = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12));
    __m128 a = _mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w2));
    __m128 b = _mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w2));
    __m128 zero = _mm_setzero_ps();
    diag = _mm_blend_ps(diag, zero, 8);
    a = _mm_blend_ps(a, zero, 8);
    b = _mm_blend_ps(b, zero, 8);
    Unk_Mat44 m;
    m.row[0].m = _mm_blend_ps(_mm_blend_ps(b, diag, 1), a, 4);
    m.row[1].m = _mm_blend_ps(_mm_blend_ps(diag, a, 1), b, 4);
    m.row[2].m = _mm_blend_ps(_mm_blend_ps(a, b, 1), diag, 4);
    m.row[3].m = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), p[0].m, 7);
    return m;
}

// a x b through yzx shuffles.
static inline __m128 Cross(__m128 a, __m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(b, _mm_permute_ps(a, 9))), 9);
}

// Inverse of an affine row matrix: transposed cofactors over det = r2 . (r0 x r1), translation
// -t through them, w column (0, 0, 0, 1).  Same sequence as render-camera.cpp's RC_AffineInverse.
static inline Unk_Mat44 AffineInverse(const Unk_Mat44& m)
{
    __m128 a = m.row[0].m, b = m.row[1].m, c = m.row[2].m, t = m.row[3].m;
    __m128 zero = _mm_setzero_ps();
    __m128 n0 = Cross(b, c);
    __m128 n1 = Cross(c, a);
    __m128 n2 = Cross(a, b);
    __m128 negT = _mm_sub_ps(zero, t);
    __m128 rdet = _mm_blend_ps(UnkV_RecipNR(UnkV_Dot3(c, n2)), zero, 8);
    __m128 lo = _mm_unpacklo_ps(n0, n1);
    __m128 hi = _mm_unpackhi_ps(n0, n1);
    __m128 r0 = _mm_shuffle_ps(lo, n2, 0x04);
    __m128 r1 = _mm_shuffle_ps(lo, n2, 0x1e);
    __m128 r2 = _mm_shuffle_ps(hi, n2, 0x24);
    __m128 tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(negT), r0), _mm_mul_ps(UnkV_Splat1(negT), r1));
    tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(negT), r2), tr);
    Unk_Mat44 out;
    out.row[0].m = _mm_mul_ps(r0, rdet);
    out.row[1].m = _mm_mul_ps(r1, rdet);
    out.row[2].m = _mm_mul_ps(r2, rdet);
    out.row[3].m = _mm_add_ps(_mm_mul_ps(tr, rdet), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    return out;
}

// v.x r0 + v.y r1 + v.z r2.
static inline __m128 MulDir(__m128 v, const Unk_Mat44& m)
{
    __m128 s = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), m.row[0].m), _mm_mul_ps(UnkV_Splat1(v), m.row[1].m));
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), m.row[2].m), s);
}

// Affine product a * b: rows 0-2 as directions, row 3 as a point.
static inline Unk_Mat44 MulAffine(const Unk_Mat44& a, const Unk_Mat44& b)
{
    Unk_Mat44 r;
    r.row[0].m = MulDir(a.row[0].m, b);
    r.row[1].m = MulDir(a.row[1].m, b);
    r.row[2].m = MulDir(a.row[2].m, b);
    r.row[3].m = _mm_add_ps(b.row[3].m, MulDir(a.row[3].m, b));
    return r;
}

static inline __m128 Normalize3(__m128 v)
{
    return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3(v, v)));
}

static inline float Lerp(float a, float b, float t)
{
    return a * (1.0f - t) + b * t;
}

// @func 0x00a231b0 sym=_ZL11sub_0a231b0PcmPKcz
// @func 0x00a23270 sym=_ZL11sub_0a23270PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a231b0, sub_0a23270)

// @func 0x00a240b0
void SolveWeaponIk(Unk_JointChainBase* pChain, const void* pUnused, const Unk_WeaponIkData* pData)
{
    const U32 hand = pData->m_hand;
    const U32 other = hand ^ 1;

    const Unk_Mat44 otherJoint0 = LocToMat44(sub_0a176b0(pChain, pData->m_hands[other].m_joint0));
    const Unk_Mat44 otherJoint1 = LocToMat44(sub_0a176b0(pChain, pData->m_hands[other].m_joint1));
    // The result of this lookup is not used [V 0xa2424b].
    sub_0a176b0(pChain, pData->m_hands[hand].m_joint0);
    const Unk_Mat44 handJoint1 = LocToMat44(sub_0a176b0(pChain, pData->m_hands[hand].m_joint1));

    // The other hand's joint 0 relative to its joint 1, applied to this hand's joint 1.
    Unk_Mat44 m = MulAffine(MulAffine(otherJoint0, AffineInverse(otherJoint1)), handJoint1);
    const __m128 zero = _mm_setzero_ps();
    m.row[0].m = _mm_blend_ps(Normalize3(m.row[0].m), zero, 8);
    m.row[1].m = _mm_blend_ps(Normalize3(m.row[1].m), zero, 8);
    m.row[2].m = _mm_blend_ps(Normalize3(m.row[2].m), zero, 8);
    m.row[3].m = _mm_blend_ps(m.row[3].m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    Unk_Vec4 rot;
    sub_0cd1060(&rot, m);
    const Locator finalLocator(m.row[3].m, rot.m);

    // Weight: 1 up to 0.2 between the two joints 1, fading to 0 at 0.35, at most m_maxWeight.
    const __m128 d = _mm_sub_ps(handJoint1.row[3].m, otherJoint1.row[3].m);
    const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    float t = (dist + -0.2f) / 0.15f;
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    float weight = Lerp(1.0f, 0.0f, t);
    weight = weight < pData->m_maxWeight ? weight : pData->m_maxWeight;

    Unk_ArmIkTarget target;
    target.m_pos = finalLocator.m_pos.m;
    target.m_weight = weight;
    target.m_flag = false;
    RECON_ASSERT(IsFinite3(finalLocator.m_pos.m), "IsFinite(finalLocator.GetTranslation())", s_file,
                 "SolveWeaponIk", 0xba);
    if (weight > 0.0f)
        sub_0a23390(&target, &pData->m_hands[other], pChain, &finalLocator);
}

// @func 0x00a247f0
// SolveArmIk [string-evidence: assert function name at 0xa24864].
void SolveArmIk(Unk_JointChainBase* pChain, const void* pUnused, const Unk_WeaponIkData* pData)
{
    for (int i = 0; i < 2; ++i) {
        const Locator finalLocOs = pData->m_armTargets[i];
        Unk_ArmIkTarget target;
        target.m_pos = finalLocOs.m_pos.m;
        target.m_weight = pData->m_armWeight;
        target.m_flag = true;
        RECON_ASSERT(IsFinite3(finalLocOs.m_pos.m), "IsFinite(finalLocOs.GetTranslation())", s_file,
                     "SolveArmIk", 0xd0);
        if (pData->m_armWeight > 0.0f)
            sub_0a23390(&target, &pData->m_arms[i], pChain, &finalLocOs);
    }
}
