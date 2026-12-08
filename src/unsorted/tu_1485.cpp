// TU 1485 (0xc6e0b0..0xc6ecce, 11 functions): quaternion routines.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (inferred from the code): quaternions stored as (x, y, z, w) in one
// 16-byte vector.  The TU holds a yaw-only rotation from a direction, rotation from
// a basis, log / exp / pow, a unit-length test, angle-limited rotate-towards (radians
// and degrees), angle clamping, a Catmull-Rom blend and a quaternion -> Euler
// conversion.  Every multiply follows the Hamilton product a*b (verified lane by
// lane on 0xc6e660).  Class and function names are UNRESOLVED.
// Constant pool 0x1197dc0..0x1198028.
//
// FLOAT CAVEATS: vrsqrtps is vendor-specific (unk/simd-vec.h); sinf/cosf go through
// libc _FSin, atan2f/asinf through libc, so results also depend on that library.

#include <math.h>

#include "unk/simd-vec.h"

// Hamilton product a*b in the exact operation order of the image:
//   (((a*b.w + 0) + b.x*P) + b.y*Q) + b.z*R  with P, Q, R signed shuffles of a.
static inline __m128 QuatMul(__m128 a, __m128 b)
{
    __m128 zero = _mm_setzero_ps();
    __m128 na = _mm_sub_ps(zero, a);
    __m128 P = _mm_shuffle_ps(a, na, 0x1b);                                   // ( w,  z, -y, -x)
    __m128 Q = _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(na, a, 9)), 1)); // (-z,  w,  x, -y)
    __m128 R = _mm_permute_ps(_mm_blend_ps(na, a, 0xa), 0xb1);              // ( y, -x,  w, -z)
    __m128 r = _mm_add_ps(_mm_mul_ps(a, UnkV_Splat3(b)), zero);
    r = _mm_add_ps(r, _mm_mul_ps(UnkV_Splat0(b), P));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat1(b), Q), r);
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat2(b), R), r);
}

static inline __m128 Conjugate(__m128 q)
{
    return _mm_xor_ps(q, _mm_castsi128_ps(_mm_set_epi32(0, (int)0x80000000, (int)0x80000000,
                                                         (int)0x80000000)));
}

// @func 0x00c6e0b0
// Yaw-only rotation (about +Y) taking +Z to the XZ projection of `dir`.  dir is reduced
// to (x, 0, z, 0) and normalised (zero when near zero).  When the projected z >= -0.707
// the result is normalize((0, x, 0, z + 1)), the half-angle construction of the arc
// from +Z.  Otherwise (dir close to -Z) it builds the arc from +X,
// normalize((0, -z, 0, x + 1)), and composes it with a 90-degree turn about Y
// (q * (0, k, 0, k), k = 0.70710677).  Both normalisations use the 4-lane dot product
// without a zero guard.  INFERRED purpose.
Unk_Vec4 sub_0c6e0b0(const Unk_Vec4 &dir)
{
    __m128 zero = _mm_setzero_ps();
    __m128 h = _mm_blend_ps(zero, dir.m, 5);
    h = UnkV_NormalizeOr(h, UnkV_Dot3(h, h), zero);
    __m128 z = UnkV_Splat2(h);
    float hz = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(h), 1)));
    if (hz >= -0.707f) {
        __m128 t = _mm_castpd_ps(_mm_blend_pd(_mm_castps_pd(_mm_add_ps(z, _mm_set1_ps(1.0f))),
                                              _mm_castps_pd(h), 1));
        t = _mm_unpackhi_ps(zero, _mm_permute_ps(t, 0xc4)); // (0, x, 0, z + 1)
        return Unk_Vec4(_mm_mul_ps(t, UnkV_RsqrtNR(UnkV_Dot4(t, t))));
    }
    __m128 t = _mm_add_ps(UnkV_Splat0(h), _mm_set1_ps(1.0f));
    t = _mm_unpackhi_ps(zero, _mm_unpackhi_ps(_mm_sub_ps(zero, z), t)); // (0, -z, 0, x + 1)
    t = _mm_mul_ps(t, UnkV_RsqrtNR(UnkV_Dot4(t, t)));
    const __m128 k = _mm_set1_ps(0.707106769f);
    __m128 y = _mm_mul_ps(UnkV_Splat1(t), k);
    __m128 w = _mm_mul_ps(UnkV_Splat3(t), k);
    __m128 s = _mm_unpackhi_ps(_mm_add_ps(y, w), _mm_sub_ps(w, y));
    return Unk_Vec4(_mm_unpackhi_ps(zero, s)); // (0, y*k + w*k, 0, w*k - y*k)
}

// @func 0x00c6e230
// Rotation quaternion of the basis built by sub_0c6de10 (matrix -> quaternion by
// sub_0cd1060).
Unk_Vec4 sub_0c6e230(const Unk_Vec4 &a, const Unk_Vec4 &b, bool keepA)
{
    Unk_Mat44 m = sub_0c6de10(a, b, keepA);
    Unk_Vec4 q;
    sub_0cd1060(&q, m);
    return q;
}

static inline __m128 QuatLog(__m128 q, float eps, float fallback)
{
    __m128 s = UnkV_SafeSqrt(UnkV_Dot3(q, q));
    float k = fallback;
    if (_mm_cvtss_f32(UnkV_Abs(s)) > eps)
        k = atan2f(_mm_cvtss_f32(s), _mm_cvtss_f32(UnkV_Splat3(q))) / _mm_cvtss_f32(s);
    return _mm_mul_ps(q, _mm_set1_ps(k));
}

static inline __m128 QuatExp(__m128 v, float fallback)
{
    __m128 s = UnkV_SafeSqrt(UnkV_Dot3(v, v));
    float angle = _mm_cvtss_f32(s);
    float k = fallback;
    if (angle != 0.0f)
        k = sinf(angle) / angle;
    __m128 xyz = _mm_mul_ps(v, _mm_set1_ps(k));
    return _mm_blend_ps(_mm_set1_ps(cosf(angle)), xyz, 7);
}

// @func 0x00c6e270
// Quaternion logarithm: q.xyz scaled by atan2(|q.xyz|, q.w) / |q.xyz| (scale 1 when
// |q.xyz| <= 1e-8).  The w lane is scaled too (verified), so w of the result is
// w * scale rather than 0.
Unk_Vec4 sub_0c6e270(const Unk_Vec4 &q)
{
    return Unk_Vec4(QuatLog(q.m, 9.99999994e-09f, 1.0f));
}

// @func 0x00c6e340
// Quaternion exponential of a rotation vector v: (v * sin|v| / |v|, cos|v|), with
// scale 1 when |v| == 0.
Unk_Vec4 sub_0c6e340(const Unk_Vec4 &v)
{
    return Unk_Vec4(QuatExp(v.m, 1.0f));
}

// @func 0x00c6e430
// Quaternion power: exp(log(q) * t), t given per lane.
Unk_Vec4 sub_0c6e430(const Unk_Vec4 &q, const Unk_Vec4 &t)
{
    __m128 l = QuatLog(q.m, 9.99999994e-09f, 1.0f);
    return Unk_Vec4(QuatExp(_mm_mul_ps(l, t.m), 1.0f));
}

// @func 0x00c6e5d0
// True when the four-component length of q differs from 1 by less than 0.001.
bool sub_0c6e5d0(const Unk_Vec4 &q)
{
    __m128 len = UnkV_SafeSqrt(UnkV_Dot4(q.m, q.m));
    float d = _mm_cvtss_f32(UnkV_Abs(_mm_add_ss(len, _mm_set_ss(-1.0f))));
    return 0.001f > d;
}

// Shared body of 0xc6e660 / 0xc6e910: rotate `from` towards `to` by at most
// `maxAngle` radians (clamped to pi).
static inline __m128 RotateTowards(__m128 from, __m128 to, float maxAngle)
{
    __m128 zero = _mm_setzero_ps();
    __m128 d = QuatMul(Conjugate(from), to);
    if (0.0f > _mm_cvtss_f32(UnkV_Splat3(d)))
        d = _mm_sub_ps(zero, d);
    float a = 3.14159274f < maxAngle ? 3.14159274f : maxAngle;
    float c = cosf(a * 0.5f);
    if (!(c > _mm_cvtss_f32(UnkV_Splat3(d))))
        return to;
    float k = (1.0f - c * c) / _mm_cvtss_f32(UnkV_Dot3(d, d));
    __m128 kv = _mm_set1_ps(k);
    __m128 axis = _mm_mul_ps(d, UnkV_Splat0(UnkV_SafeSqrt(kv)));
    // INFERRED: the limited delta is (axis * sin(a/2), cos(a/2)), applied as from * delta.
    __m128 delta = _mm_blend_ps(axis, _mm_set1_ps(c), 8);
    return QuatMul(from, delta);
}

// @func 0x00c6e660
// Rotates `from` towards `to` by at most maxAngle radians (shortest arc); returns `to`
// itself when it is already within that angle.
// INFERRED: original name unknown (rotate-towards / limited slerp).
Unk_Vec4 sub_0c6e660(const Unk_Vec4 &from, const Unk_Vec4 &to, float maxAngle)
{
    return Unk_Vec4(RotateTowards(from.m, to.m, maxAngle));
}

// @func 0x00c6e830
// Clamps the rotation angle of q to maxAngle (lane 0 of the vector argument, limited
// to pi): when cos(maxAngle/2) > q.w the result is (q.xyz scaled to sin, cos(max/2)),
// otherwise q unchanged.
Unk_Vec4 sub_0c6e830(const Unk_Vec4 &q, const Unk_Vec4 &maxAngle)
{
    __m128 a = _mm_min_ps(_mm_set1_ps(3.14159274f), maxAngle.m);
    float c = cosf(_mm_cvtss_f32(a) * 0.5f);
    __m128 v = q.m;
    if (!(c > _mm_cvtss_f32(UnkV_Splat3(v))))
        return Unk_Vec4(v);
    float k = (1.0f - c * c) / _mm_cvtss_f32(UnkV_Dot3(v, v));
    __m128 s = UnkV_Splat0(UnkV_SafeSqrt(_mm_set1_ps(k)));
    return Unk_Vec4(_mm_blend_ps(_mm_mul_ps(v, s), _mm_set1_ps(c), 8));
}

// @func 0x00c6e910
// sub_0c6e660 with the limit given in degrees ((2 * deg) * pi / 360).
Unk_Vec4 sub_0c6e910(const Unk_Vec4 &from, const Unk_Vec4 &to, float maxDegrees)
{
    return Unk_Vec4(RotateTowards(from.m, to.m, 2.0f * maxDegrees * 3.14159274f / 360.0f));
}

// @func 0x00c6eaf0
// Catmull-Rom blend of four vectors at t:
//   w0 = (t^2 - t^3/2) - t/2,   w1 = (1.5 t^3 - 2.5 t^2) + 1,
//   w2 = t/2 + (2 t^2 - 1.5 t^3),  w3 = t^3/2 - t^2/2;
//   result = ((w0 p0 + w1 p1) + w2 p2) + w3 p3.
Unk_Vec4 sub_0c6eaf0(const Unk_Vec4 &p0, const Unk_Vec4 &p1, const Unk_Vec4 &p2,
                     const Unk_Vec4 &p3, float t)
{
    float t2 = t * t;
    float t3 = t2 * t;
    float h3 = t3 * 0.5f;
    float w0 = (t2 - h3) - t * 0.5f;
    float w3 = h3 - t2 * 0.5f;
    float w1 = (t3 * 1.5f + t2 * -2.5f) + 1.0f;
    float w2 = t * 0.5f + ((t2 + t2) - t3 * 1.5f);
    __m128 r = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(w0), p0.m), _mm_mul_ps(_mm_set1_ps(w1), p1.m));
    r = _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(w2), p2.m));
    return Unk_Vec4(_mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(w3), p3.m)));
}

// @func 0x00c6eb80
// Quaternion -> Euler angles written into out.x/y/z (out.w is preserved):
//   y = atan2(2zx + 2wy, 2w^2 + 2z^2 - 1)
//   x = asin(-clamp(2zy - 2wx, -1, 1))   (negated again if cos(x) < 0, which asin's
//                                         range makes unreachable)
//   z = atan2(2xy + 2wz, 2w^2 + 2y^2 - 1)
// rax is not set on return, so the output is modelled as an out-parameter.
void sub_0c6eb80(Unk_Vec4 *out, const Unk_Vec4 &q)
{
    const float *f = (const float *)&q.m;
    float x = f[0], y = f[1], z = f[2], w = f[3];
    float ww2 = w * w + w * w;
    float zx2 = z * x + z * x;
    float wy2 = w * y + w * y;
    float s = (z * y + z * y) - (w * x + w * x);
    s = s > -1.0f ? s : -1.0f;
    s = s < 1.0f ? s : 1.0f;
    float rollY = (x * y + x * y) + (w * z + w * z);
    float rollX = (ww2 + (y * y + y * y)) + -1.0f;
    float yaw = atan2f(zx2 + wy2, (ww2 + (z * z + z * z)) + -1.0f);
    float pitch = asinf(-s);
    float roll = atan2f(rollY, rollX);
    if (0.0f > cosf(pitch))
        pitch = -pitch;
    float *o = (float *)&out->m;
    o[0] = pitch;
    o[1] = yaw;
    o[2] = roll;
}
