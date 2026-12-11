// Reconstruction of TU 1163 (0x00a37d70 .. 0x00a383d0, 4 functions): noise-driven factor and
// offset helpers of the effects manager.  Reconstruction by render-42.
//
// Path UNRESOLVED.  The TU has no path string (its asserting helper is never called with one).
// It sits between ndlib/fx/fxmgr.cpp (TU 1162) and ndlib/fx/wetmask.cpp (TU 1164);
// db/curated/tu_modules.csv gives ndlib/fx (neighbour interpolation, medium).  Its only callers
// are in fxmgr.cpp (sub_0a37710, sub_0a37520, sub_0a378e0), so the file may be an fx helper .cpp
// or an inlined-out header of that directory; the file name stays tu_1163.cpp.
//
// What the code does [V]:
//   * sub_0a37f50 samples the corelib 4D noise (sub_0c720e0) at two points of the (x, z) plane
//     moved along a direction given by an angle in degrees, maps the sum to [0, 1], applies a
//     bias and power and returns the clamped result times a strength, splatted (or (1,1,1,1)
//     when the strength is not positive).
//   * sub_0a38190 uses that factor to pick a smoothstep amplitude per axis and returns a
//     noise-based offset vector (two calls to sub_0c721f0) combined with the x / y of a direction.
// Names: none from the image; every name is sub_ / Unk_ / m_fXX.
//
// Reconstructed: 4 of 4 (two of them are the per-TU ndlib helper pair).
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"   // Unk_Vec4, UnkV_RecipNR, UnkV_Splat*
#include "unk/ndlib-fx.h"   // sub_0c720e0, sub_0c721f0, sub_0a37f50, sub_0a38190 (render-42)

// @func 0x00a37d70 sym=_ZL11sub_0a37d70PcmPKcz
// @func 0x00a37e30 sym=_ZL11sub_0a37e30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a37d70, sub_0a37e30)

// Parameter block read by both functions (all floats).  Fields not read here are left as pads.
// Roles INFERRED from the arithmetic only.
struct Unk_1163Params {
    float m_f00;   // +0x00 angle in degrees (converted with pi / 180 in double) [V 0xa37f7c]
    float m_f04;   // +0x04 not read here
    float m_f08;   // +0x08 lerp start for the factor [V 0xa38221]
    float m_f0c;   // +0x0c lerp end [V 0xa381c8]
    float m_f10;   // +0x10 position scale, first noise [V 0xa382e1]
    float m_f14;   // +0x14 position scale, second noise [V 0xa38272]
    float m_f18;   // +0x18 amplitude x [V 0xa38210]
    float m_f1c;   // +0x1c amplitude y [V 0xa381ed]
    float m_f20;   // +0x20 noise 'b', first [V 0xa382db]
    float m_f24;   // +0x24 noise 'b', second [V 0xa38258]
    float m_f28;   // +0x28 scale of dir.z added to the position [V 0xa382b2]
    float m_f2c[3];// +0x2c .. +0x37 not read here
    float m_f38;   // +0x38 offset along cos(angle) per unit t [V 0xa38031]
    float m_f3c;   // +0x3c offset along -sin(angle) per unit t [V 0xa38027]
    float m_f40;   // +0x40 noise 'b', first [V 0xa38072]
    float m_f44;   // +0x44 noise 'b', second [V 0xa380ed]
    float m_f48;   // +0x48 position scale, first [V 0xa3807d]
    float m_f4c;   // +0x4c position scale, second [V 0xa380fb]
    float m_f50;   // +0x50 'a' = t * this, first [V 0xa38062]
    float m_f54;   // +0x54 'a' = t * this, second [V 0xa380da]
    float m_f58;   // +0x58 bias added before powf [V 0xa3814e]
    float m_f5c;   // +0x5c exponent [V 0xa38149]
    float m_f60;   // +0x60 output scale, first [V 0xa38088]
    float m_f64;   // +0x64 output scale, second [V 0xa38109]
    float m_f68;   // +0x68 strength; <= 0 returns (1,1,1,1) [V 0xa37fcb, 0xa3816e]
};

// @func 0x00a37f50
// [V] rdi = sret, rsi = pPos, rdx = pParams, xmm0 = t.  Constants: pi, 180.0 (0x115efa8),
// (1,1,1,1) (0x115efc0), sign mask (0x115efd0), 0.5 (0x115efe0), 0 (0x115eff0).
Unk_Vec4 sub_0a37f50(const Unk_Vec4* pPos, const Unk_1163Params* pParams, float t)
{
    const __m128 one  = _mm_set1_ps(1.0f);
    const __m128 zero = _mm_setzero_ps();
    float angle = (float)(pParams->m_f00 * 3.14159265358979 / 180.0);
    float c = cosf(angle);   // _FSin(angle, 1), called first
    float s = sinf(angle);   // _FSin(angle, 0)

    Unk_Vec4 result(one);
    if (pParams->m_f68 > 0.0f) {
        __m128 pos = pPos->m;
        // (pos.x, pos.z, 0, 0): vinsertps 0x2b + blend + unpckhps [V 0xa3801b..0xa3802d]
        __m128 base = _mm_setr_ps(_mm_cvtss_f32(pos), _mm_cvtss_f32(UnkV_Splat2(pos)), 0.0f, 0.0f);
        __m128 tv = _mm_set1_ps(t);
        Unk_Vec4 posA(_mm_add_ps(base, _mm_mul_ps(tv, _mm_mul_ps(_mm_set1_ps(c),
                                                                 _mm_set1_ps(pParams->m_f38)))));
        Unk_Vec4 posB(_mm_add_ps(base, _mm_mul_ps(tv, _mm_mul_ps(_mm_set1_ps(-s),
                                                                 _mm_set1_ps(pParams->m_f3c)))));

        Unk_Vec4 a1(_mm_set1_ps(t * pParams->m_f50));
        Unk_Vec4 b1(_mm_set1_ps(pParams->m_f40));
        Unk_Vec4 s1(_mm_set1_ps(pParams->m_f48));
        Unk_Vec4 o1(_mm_set1_ps(pParams->m_f60));
        Unk_Vec4 n1 = sub_0c720e0(posA, a1, b1, s1, o1);

        Unk_Vec4 a2(_mm_set1_ps(t * pParams->m_f54));
        Unk_Vec4 b2(_mm_set1_ps(pParams->m_f44));
        Unk_Vec4 s2(_mm_set1_ps(pParams->m_f4c));
        Unk_Vec4 o2(_mm_set1_ps(pParams->m_f64));
        Unk_Vec4 n2 = sub_0c720e0(posB, a2, b2, s2, o2);

        const __m128 half = _mm_set1_ps(0.5f);
        __m128 v = _mm_add_ps(_mm_mul_ps(_mm_add_ps(n1.m, n2.m), half), half);
        v = _mm_max_ps(_mm_min_ps(v, one), zero);
        float f = powf(_mm_cvtss_f32(v) + pParams->m_f58, pParams->m_f5c);
        __m128 r = _mm_max_ps(_mm_min_ps(_mm_set1_ps(f), one), zero);
        result.m = _mm_mul_ps(_mm_set1_ps(pParams->m_f68), r);
    }
    return result;
}

// @func 0x00a38190
// [V] rdi = sret, rsi = pPos, rdx = pDir, rcx = pParams, xmm0 = t.  Constants:
// (0.5, 0.75, 1, 0) (0x115f000, reciprocal by rcpps + one Newton step), -1 (0x115f010),
// 1 (0x115f020), -2 (0x115f030), 3 (0x115f040), (0, 0, 0, 1) (0x115f050).
Unk_Vec4 sub_0a38190(const Unk_Vec4* pPos, const Unk_Vec4* pDir, const Unk_1163Params* pParams,
                     float t)
{
    const __m128 one  = _mm_set1_ps(1.0f);
    const __m128 zero = _mm_setzero_ps();
    Unk_Vec4 w = sub_0a37f50(pPos, pParams, t);
    __m128 dir = pDir->m;

    // Factor lerped between +0x08 and +0x0c, divided per lane by (0.5, 0.75, 1, 0), clamped and
    // smoothstepped.  Lane 3 divides by zero; it is never used.
    __m128 lo = _mm_set1_ps(pParams->m_f08);
    __m128 x = _mm_add_ps(lo, _mm_mul_ps(_mm_sub_ps(_mm_set1_ps(pParams->m_f0c), lo), w.m));
    x = _mm_mul_ps(x, UnkV_RecipNR(_mm_setr_ps(0.5f, 0.75f, 1.0f, 0.0f)));
    x = _mm_max_ps(_mm_min_ps(x, one), zero);
    __m128 sm = _mm_mul_ps(_mm_mul_ps(x, x),
                           _mm_add_ps(_mm_mul_ps(x, _mm_set1_ps(-2.0f)), _mm_set1_ps(3.0f)));
    // (f18, f1c, 0, 0) * smoothstep, plus a zero vector (the image keeps the add) [V 0xa382b8]
    __m128 amp = _mm_add_ps(_mm_mul_ps(_mm_setr_ps(pParams->m_f18, pParams->m_f1c, 0.0f, 0.0f),
                                       sm), zero);

    // Sample point: (pos.xyz, 1) + dir.z * f28.
    __m128 p = _mm_add_ps(_mm_blend_ps(pPos->m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8),
                          _mm_mul_ps(UnkV_Splat2(dir), _mm_set1_ps(pParams->m_f28)));
    __m128 tv = _mm_set1_ps(t);

    Unk_Vec4 p1(p);   // copies: the noise call scales its position in place
    Unk_Vec4 a1(tv);
    Unk_Vec4 b1(_mm_set1_ps(pParams->m_f20));
    Unk_Vec4 s1(_mm_set1_ps(pParams->m_f10));
    Unk_Vec4 o1(UnkV_Splat0(amp));
    Unk_Vec4 n1 = sub_0c721f0(p1, a1, b1, s1, o1);

    Unk_Vec4 p2(p);
    Unk_Vec4 a2(tv);
    Unk_Vec4 b2(_mm_set1_ps(pParams->m_f24));
    Unk_Vec4 s2(_mm_set1_ps(pParams->m_f14));
    Unk_Vec4 o2(UnkV_Splat1(amp));
    Unk_Vec4 n2 = sub_0c721f0(p2, a2, b2, s2, o2);

    return Unk_Vec4(_mm_add_ps(_mm_mul_ps(UnkV_Splat0(dir), n1.m),
                               _mm_mul_ps(UnkV_Splat1(dir), n2.m)));
}
