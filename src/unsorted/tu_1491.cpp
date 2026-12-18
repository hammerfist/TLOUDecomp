// Reconstruction of TU 1491 (0xc6fcd0..0xc7017e, 4 functions).
// No source-path string is attributed to this TU; file name UNRESOLVED.
//
// What it is: four out-of-line vector-math helpers on the engine's 16-byte SIMD
// vector type (unit-length test, signed angle about an axis, axis-angle rotation,
// length clamp).  All names UNRESOLVED; descriptions are INFERRED from behaviour.
//
// The arithmetic is written operation for operation after the machine code (see
// unk/simd-vec.h for the shared idioms); results are bit-identical only on a CPU
// with the same vrsqrtps approximation (AMD Jaguar).

#include <math.h>
#include "unk/simd-vec.h"

// v with each lane negated where the mask lane is set (sign-bit xor).
static inline __m128 FlipXYZ(__m128 v)
{
    // 0x11983f0: {-0.0f, -0.0f, -0.0f, 0.0f}
    return _mm_xor_ps(v, _mm_set_ps(0.0f, -0.0f, -0.0f, -0.0f));
}

// Quaternion product a * b in the form the image uses (b broken into splatted
// components).  The "+ 0" after the w term is in the machine code (it turns a -0
// result into +0) and is kept.  INFERRED: an inlined Quat::operator*.
static inline __m128 QuatMul(__m128 a, __m128 bx, __m128 by, __m128 bz, __m128 bw)
{
    __m128 na = _mm_sub_ps(_mm_setzero_ps(), a);
    __m128 tx = _mm_shuffle_ps(a, na, 0x1b);                                  // ( aw,  az, -ay, -ax)
    __m128 ty = _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(na, a, 9)), 1)); // (-az, aw, ax, -ay)
    __m128 tz = _mm_permute_ps(_mm_blend_ps(na, a, 0xa), 0xb1);              // ( ay, -ax,  aw, -az)
    __m128 r = _mm_add_ps(_mm_mul_ps(a, bw), _mm_setzero_ps());
    r = _mm_add_ps(r, _mm_mul_ps(bx, tx));
    r = _mm_add_ps(_mm_mul_ps(by, ty), r);
    r = _mm_add_ps(_mm_mul_ps(bz, tz), r);
    return r;
}

// @func 0x00c6fcd0
// True when the xyz length of v is within 0.001 of 1.
bool sub_0c6fcd0(const Unk_Vec4 &v)
{
    // Q14: the dot product adds the swapped pair second (vaddps x, t, swapped).
    __m128 len = UnkV_SafeSqrt(UnkV_Dot3P(v.m, v.m));
    float d = _mm_cvtss_f32(len) + -1.0f;
    return 0.001f > __builtin_fabsf(d);
}

// @func 0x00c6fd60
// Signed angle in degrees from 'a' to 'b' about 'axis'.  The axis and both vectors
// are normalised (no zero-length guard), a and b are projected onto the plane
// normal to the axis (the projections are not re-normalised), the angle is
// acos(clamp(dot, -1, 1)) and the sign is that of dot(cross(pa, pb), axis)
// (+1 for >= 0, -1 for < 0, 0 for NaN).
float sub_0c6fd60(const Unk_Vec4 &a, const Unk_Vec4 &b, const Unk_Vec4 &axis)
{
    __m128 n = _mm_mul_ps(axis.m, UnkV_RsqrtNR(UnkV_Dot3(axis.m, axis.m)));
    __m128 an = _mm_mul_ps(a.m, UnkV_RsqrtNR(UnkV_Dot3(a.m, a.m)));
    __m128 pa = _mm_sub_ps(an, _mm_mul_ps(n, UnkV_Dot3(n, an)));
    __m128 bn = _mm_mul_ps(b.m, UnkV_RsqrtNR(UnkV_Dot3(b.m, b.m)));
    __m128 pb = _mm_sub_ps(bn, _mm_mul_ps(n, UnkV_Dot3(n, bn)));

    float d = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(pa, pb)));
    d = d > -1.0f ? d : -1.0f;   // vmaxss (NaN -> -1)
    d = d < 1.0f ? d : 1.0f;     // vminss
    float angle = acosf(d);

    __m128 c = _mm_sub_ps(_mm_mul_ps(pa, _mm_permute_ps(pb, 9)),
                          _mm_mul_ps(_mm_permute_ps(pa, 9), pb));
    c = _mm_permute_ps(c, 9);                                   // cross(pa, pb)
    float s = _mm_cvtss_f32(UnkV_Dot3(c, n));
    float sign = 0.0f <= s ? 1.0f : (s < 0.0f ? -1.0f : 0.0f);
    return angle * sign * 57.29578f;
}

// @func 0x00c6ff60
// Rotates v by 'angleRad' radians about 'axis' (axis w ignored): builds the
// quaternion (axis*sin(h), cos(h)) with h = angle/2, normalises it over all four
// lanes, and returns q * (v.xyz, 0) * conj(q).  The w lane of the result is
// stored as computed (~0).  Whether angle is in radians is INFERRED from sinf use.
Unk_Vec4 sub_0c6ff60(const Unk_Vec4 &v, const Unk_Vec4 &axis, const float &angleRad)
{
    __m128 ax = _mm_blend_ps(_mm_setzero_ps(), axis.m, 7);
    float h = angleRad * 0.5f;
    __m128 xyz = _mm_mul_ps(_mm_set1_ps(sinf(h)), ax);
    __m128 q = _mm_blend_ps(_mm_set1_ps(cosf(h)), xyz, 7);

    // four-lane normalisation: (x*x + y*y) + (z*z + w*w)
    __m128 sq = _mm_mul_ps(q, q);
    __m128 t = _mm_add_ps(sq, _mm_permute_ps(sq, 0x39));
    t = _mm_add_ps(t, _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(t), 1)));
    q = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Splat0(t)));

    __m128 p = QuatMul(q, UnkV_Splat0(v.m), UnkV_Splat1(v.m), UnkV_Splat2(v.m),
                       _mm_setzero_ps());
    __m128 c = FlipXYZ(q);
    return Unk_Vec4(QuatMul(p, UnkV_Splat0(c), UnkV_Splat1(c), UnkV_Splat2(c),
                            UnkV_Splat3(c)));
}

// @func 0x00c700f0
// Returns v rescaled so that its xyz length is clamped to [*minLen, *maxLen]
// (per lane; the bounds are full vectors, normally splats).  A vector whose
// squared length is <= 1e-30 yields 0.
Unk_Vec4 sub_0c700f0(const Unk_Vec4 &v, const Unk_Vec4 &minLen, const Unk_Vec4 &maxLen)
{
    __m128 d = UnkV_Dot3(v.m, v.m);
    __m128 y = UnkV_RsqrtNR(d);
    __m128 len = _mm_and_ps(_mm_mul_ps(d, y), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), d));
    __m128 dir = _mm_blendv_ps(_mm_setzero_ps(), _mm_mul_ps(v.m, y),
                               _mm_cmplt_ps(_mm_set1_ps(0x1.4484cp-100f), d));
    len = _mm_min_ps(_mm_max_ps(len, minLen.m), maxLen.m);
    return Unk_Vec4(_mm_mul_ps(dir, len));
}
