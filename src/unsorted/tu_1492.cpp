// Partial reconstruction of TU 1492 (0xc70180..0xc722a6, 19 functions).
// No source-path string is attributed to this TU; file name UNRESOLVED.
//
// What it is: a C++ port of the Ashima Arts / Stefan Gustavson "webgl-noise"
// simplex-noise GLSL code (MIT licence; github.com/ashima/webgl-noise), on the
// engine's vector types.  library-match evidence: the exact constant set
//   1/289 (0x3b62c4a7) and 289  mod289(x)        = x - floor(x * (1/289)) * 289
//   34, 1                       permute(x)       = mod289(((x*34)+1)*x)
//   1.79284291400159, 0.85373472095314   taylorInvSqrt(r) = 1.79284291400159 - 0.85373472095314*r
//   7, 1.5, ones=(1,1,1,-1)     grad4(j, ip)
// plus the simplex skew constants in the large functions.  The GLSL function
// names are used in comments only; the C++ names of the port are UNRESOLVED.
//
// Overloads exist for a 2-float struct, a 3-float struct (returned in xmm0:xmm1),
// a splatted scalar held in a vector, and a 4-lane vector.  The scalar-type helpers
// use floorf (vroundss/vroundps imm 9), the vector helpers an SSE4.1 floor
// intrinsic (vroundps imm 1); both give identical results.
//
// The four noise kernels (reconstructed later by recon-mem):
//   0xc70590 snoise(vec2) on the 2-float struct     (972 bytes)
//   0xc70960 snoise(vec2) on a vector               (831 bytes)
//   0xc70ca0 snoise(vec3), argument in xmm0:xmm1    (1906 bytes)
//   0xc71420 snoise(vec4)                           (3256 bytes)

#include <math.h>
#include "unk/simd-vec.h"

struct Unk_Float2 { float x, y; };      // returned in xmm0
struct Unk_Float3 { float x, y, z; };   // returned in xmm0 (x,y) and xmm1 (z)

static const float kInv289 = 1.0f / 289.0f;

Unk_Vec4 sub_0c71420(const Unk_Vec4 &v);   // 4D simplex noise (defined below)

static inline float Mod289(float x) { return x - floorf(x * kInv289) * 289.0f; }

static inline __m128 Mod289V(__m128 x)
{
    return _mm_sub_ps(x, _mm_mul_ps(_mm_floor_ps(_mm_mul_ps(x, _mm_set1_ps(kInv289))),
                                    _mm_set1_ps(289.0f)));
}

// Splatted-scalar variant: only lane 0 is floored, then broadcast.
static inline __m128 Mod289S(__m128 x)
{
    float f = floorf(_mm_cvtss_f32(x) * kInv289);
    return _mm_sub_ps(x, _mm_mul_ps(_mm_set1_ps(f), _mm_set1_ps(289.0f)));
}

// @func 0x00c70180
// mod289 on a splatted scalar (lane 0 decides).
Unk_Vec4 sub_0c70180(const Unk_Vec4 &x)
{
    return Unk_Vec4(Mod289S(x.m));
}

// @func 0x00c701b0
// mod289 on two floats.
Unk_Float2 sub_0c701b0(const Unk_Float2 &x)
{
    Unk_Float2 r;
    r.x = Mod289(x.x);
    r.y = Mod289(x.y);
    return r;
}

// @func 0x00c701d0
// mod289 on three floats.
Unk_Float3 sub_0c701d0(const Unk_Float3 &x)
{
    Unk_Float3 r;
    r.x = Mod289(x.x);
    r.y = Mod289(x.y);
    r.z = Mod289(x.z);
    return r;
}

// @func 0x00c70210
// mod289 on a vector.
Unk_Vec4 sub_0c70210(const Unk_Vec4 &x)
{
    return Unk_Vec4(Mod289V(x.m));
}

// @func 0x00c70240
// permute on a splatted scalar: mod289(((x*34)+1)*x).
Unk_Vec4 sub_0c70240(const Unk_Vec4 &x)
{
    __m128 t = _mm_add_ps(_mm_mul_ps(x.m, _mm_set1_ps(34.0f)), _mm_set1_ps(1.0f));
    return Unk_Vec4(Mod289S(_mm_mul_ps(x.m, t)));
}

// @func 0x00c70280
// permute on three floats.
Unk_Float3 sub_0c70280(const Unk_Float3 &x)
{
    Unk_Float3 r;
    r.x = Mod289((x.x * 34.0f + 1.0f) * x.x);
    r.y = Mod289((x.y * 34.0f + 1.0f) * x.y);
    r.z = Mod289((x.z * 34.0f + 1.0f) * x.z);
    return r;
}

// @func 0x00c702f0
// permute on a vector.
Unk_Vec4 sub_0c702f0(const Unk_Vec4 &x)
{
    __m128 t = _mm_add_ps(_mm_mul_ps(x.m, _mm_set1_ps(34.0f)), _mm_set1_ps(1.0f));
    return Unk_Vec4(Mod289V(_mm_mul_ps(x.m, t)));
}

// @func 0x00c70330
// taylorInvSqrt on a vector: 1.79284291400159 - 0.85373472095314 * r.
Unk_Vec4 sub_0c70330(const Unk_Vec4 &r)
{
    return Unk_Vec4(_mm_sub_ps(_mm_set1_ps(1.79284291400159f),
                               _mm_mul_ps(r.m, _mm_set1_ps(0.85373472095314f))));
}

// @func 0x00c70350
// Byte-identical twin of sub_0c70330 apart from constant addresses; INFERRED to be
// the splatted-scalar overload of taylorInvSqrt.
Unk_Vec4 sub_0c70350(const Unk_Vec4 &r)
{
    return Unk_Vec4(_mm_sub_ps(_mm_set1_ps(1.79284291400159f),
                               _mm_mul_ps(r.m, _mm_set1_ps(0.85373472095314f))));
}

// 1.0f where every lane of (splat(a_i) < b) is true, else 0.0f.
static inline float LaneLess(__m128 ai, __m128 b)
{
    return UnkV_AllTrue(_mm_cmplt_ps(ai, b)) ? 1.0f : 0.0f;
}

// @func 0x00c70370
// GLSL vec4(lessThan(a, b)) with b a splatted scalar: lane i is 1.0 when a_i < b.
// Each lane is a full four-lane comparison reduced with movmsk == 0xf (the engine's
// scalar-vs-vector comparison).
Unk_Vec4 sub_0c70370(const Unk_Vec4 &a, const Unk_Vec4 &b)
{
    float x = LaneLess(UnkV_Splat0(a.m), b.m);
    float y = LaneLess(UnkV_Splat1(a.m), b.m);
    float z = LaneLess(UnkV_Splat2(a.m), b.m);
    float w = LaneLess(UnkV_Splat3(a.m), b.m);
    return Unk_Vec4(_mm_setr_ps(x, y, z, w));
}

// @func 0x00c70410
// x - trunc(x) per lane.  The function switches MXCSR rounding to "down" around a
// cvttps2dq/cvtdq2ps pair and restores it; cvtt truncates regardless of MXCSR, so
// the result is x - trunc(x), not x - floor(x) (differs for negative inputs).
// INFERRED: an intended floor/fract helper.  Inputs beyond int32 range give
// 0x80000000 from the conversion, as in the original.
Unk_Vec4 sub_0c70410(const Unk_Vec4 &x)
{
    unsigned int saved = _mm_getcsr() & 0x6000;
    _mm_setcsr((_mm_getcsr() & 0xffff9fff) | 0x2000);
    __m128 r = _mm_sub_ps(x.m, _mm_cvtepi32_ps(_mm_cvttps_epi32(x.m)));
    _mm_setcsr((_mm_getcsr() & 0xffff9fff) | saved);
    return Unk_Vec4(r);
}

// @func 0x00c70470
// grad4(j, ip) of the 4D simplex noise:
//   p.xyz = floor(fract(j*ip.xyz) * 7) * ip.z - 1;  p.w = 1.5 - dot(abs(p.xyz), 1)
//   s = lessThan(p, 0);  p += (s*2 - 1) * s.w
// Unlike the GLSL, the last line is applied to all four lanes (p.w gains +1 when
// p.w < 0), and lane w of the first line is computed with an added -0.0.
Unk_Vec4 sub_0c70470(const Unk_Vec4 &j, const Unk_Vec4 &ip)
{
    __m128 t = _mm_mul_ps(ip.m, j.m);
    t = _mm_sub_ps(t, _mm_floor_ps(t));                                   // fract
    t = _mm_floor_ps(_mm_mul_ps(t, _mm_set1_ps(7.0f)));
    __m128 p = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(ip.m), t), _mm_setr_ps(-1.0f, -1.0f, -1.0f, -0.0f));
    __m128 d = UnkV_HSum3(_mm_mul_ps(UnkV_Abs(p), _mm_setr_ps(1.0f, 1.0f, 1.0f, -1.0f)));
    __m128 pw = _mm_sub_ps(_mm_set1_ps(1.5f), UnkV_Splat0(d));
    __m128 zero = _mm_setzero_ps();
    float sx = LaneLess(UnkV_Splat0(p), zero);
    float sy = LaneLess(UnkV_Splat1(p), zero);
    float sz = LaneLess(UnkV_Splat2(p), zero);
    float sw = LaneLess(UnkV_Splat3(pw), zero);
    p = _mm_blend_ps(p, pw, 8);
    __m128 s = _mm_setr_ps(sx, sy, sz, sw);
    __m128 k = _mm_add_ps(_mm_add_ps(s, s), _mm_set1_ps(-1.0f));
    return Unk_Vec4(_mm_add_ps(p, _mm_mul_ps(UnkV_Splat3(s), k)));
}

// ---------------------------------------------------------------------------
// Simplex-noise kernels (reconstructed by recon-mem).  Shared local helpers:

static inline float LaneF(__m128 v, int i)
{
    float f[4];
    _mm_storeu_ps(f, v);
    return f[i];
}

// minss / maxss semantics (second operand when the comparison is false or NaN).
static inline float MinF(float a, float b) { return a < b ? a : b; }
static inline float MaxF(float a, float b) { return a > b ? a : b; }
// fabsf (compat/math.h does not declare it); andps with 0x7fffffff in the image.
static inline float AbsF(float x) { return __builtin_fabsf(x); }

static inline float PermuteF(float x) { return Mod289((x * 34.0f + 1.0f) * x); }

// Four-lane dot product as a float: (m0 + m1) + (m2 + m3).
static inline float Dot4F(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_Dot4(a, b)); }

// @func 0x00c70590
// snoise(vec2) on the 2-float struct, written with scalar floats; the result is
// splatted into the returned vector.  Follows the GLSL operation for operation:
//   i = floor(v + dot(v, C.yy));  x0 = v - i + dot(i, C.xx);
//   i1 = x0.x > x0.y ? (1,0) : (0,1);  x12 = x0.xyxy + C.xxzz;  x12.xy -= i1;
//   p = permute(permute(i.y + (0, i1.y, 1)) + i.x + (0, i1.x, 1));
//   m = max(0.5 - (|x0|^2, |x12.xy|^2, |x12.zw|^2), 0)^4;
//   x = 2 fract(p C.w) - 1;  h = |x| - 0.5;  a0 = x - floor(x + 0.5);
//   m *= taylorInvSqrt(a0^2 + h^2);  return 130 dot(m, g).
Unk_Vec4 sub_0c70590(const Unk_Float2 &v)
{
    const float Cx = 0.211324865405187f;   // (3 - sqrt(3)) / 6
    const float Cy = 0.366025403784439f;   // (sqrt(3) - 1) / 2
    const float Cz = -0.577350269189626f;  // -1 + 2 * Cx
    const float Cw = 0.024390243902439f;   // 1 / 41

    float s = v.x * Cy + v.y * Cy;
    float ix = floorf(v.x + s);
    float iy = floorf(v.y + s);
    float t = ix * Cx + iy * Cx;
    float x0x = v.x - ix + t;
    float x0y = v.y - iy + t;

    bool xMajor = x0x > x0y;
    float i1x = xMajor ? 1.0f : 0.0f;
    float i1y = xMajor ? 0.0f : 1.0f;
    float x12x = x0x + Cx - i1x;
    float x12y = x0y + Cx - i1y;
    float x12z = x0x + Cz;
    float x12w = x0y + Cz;

    ix = Mod289(ix);
    iy = Mod289(iy);
    float p0 = PermuteF(ix + PermuteF(iy + 0.0f) + 0.0f);
    float p1 = PermuteF(ix + PermuteF(iy + i1y) + i1x);
    float p2 = PermuteF(ix + PermuteF(iy + 1.0f) + 1.0f);

    float m0 = MaxF(0.5f - (x0x * x0x + x0y * x0y), 0.0f);
    float m1 = MaxF(0.5f - (x12x * x12x + x12y * x12y), 0.0f);
    float m2 = MaxF(0.5f - (x12z * x12z + x12w * x12w), 0.0f);
    m0 = m0 * m0; m0 = m0 * m0;
    m1 = m1 * m1; m1 = m1 * m1;
    m2 = m2 * m2; m2 = m2 * m2;

    float f0 = p0 * Cw, f1 = p1 * Cw, f2 = p2 * Cw;
    float x0_ = 2.0f * (f0 - floorf(f0)) - 1.0f;
    float x1_ = 2.0f * (f1 - floorf(f1)) - 1.0f;
    float x2_ = 2.0f * (f2 - floorf(f2)) - 1.0f;
    float h0 = AbsF(x0_) - 0.5f, h1 = AbsF(x1_) - 0.5f, h2 = AbsF(x2_) - 0.5f;
    float a0 = x0_ - floorf(x0_ + 0.5f);
    float a1 = x1_ - floorf(x1_ + 0.5f);
    float a2 = x2_ - floorf(x2_ + 0.5f);

    m0 *= 1.79284291400159f - 0.85373472095314f * (a0 * a0 + h0 * h0);
    m1 *= 1.79284291400159f - 0.85373472095314f * (a1 * a1 + h1 * h1);
    m2 *= 1.79284291400159f - 0.85373472095314f * (a2 * a2 + h2 * h2);

    float g0 = a0 * x0x + h0 * x0y;
    float g1 = a1 * x12x + h1 * x12y;
    float g2 = a2 * x12z + h2 * x12w;
    float n = 130.0f * (m0 * g0 + m1 * g1 + m2 * g2);
    return Unk_Vec4(_mm_set1_ps(n));
}

// @func 0x00c70960
// snoise(vec2) on a vector argument (lanes x, y used), vectorised: a 2-vector is a
// register with lanes z, w = 0, and 3-vectors have w = 0.  Uses the inlined
// helpers mod289 (0xc70210), permute (0xc702f0) and the truncating fract of
// 0xc70410 (the MXCSR save/set/restore pair visible in the machine code).
// Differences from the GLSL, kept as found:
//   * x = 2 fract(p C.w) - (1, 0, 0, 0): only lane x has the -1 (the constant
//     in the image is (-1, -0, -0, -0)); INFERRED to be a vec3 built from a
//     scalar 1.0 that sets only x.  The scalar twin 0xc70590 subtracts 1 from all.
//   * fract truncates (0xc70410), so negative p * C.w would differ from floor-fract;
//     p is in [0, 289) here, so only the -0.0 / huge-value cases are affected.
Unk_Vec4 sub_0c70960(const Unk_Vec4 &in)
{
    const float Cx = 0.211324865405187f, Cy = 0.366025403784439f;
    const float Cz = -0.577350269189626f, Cw = 0.024390243902439f;
    const __m128 zero = _mm_setzero_ps();

    __m128 v = _mm_setr_ps(LaneF(in.m, 0), LaneF(in.m, 1), 0.0f, 0.0f);
    float s = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(v, _mm_setr_ps(Cy, Cy, 0.0f, 0.0f))));
    __m128 i = _mm_floor_ps(_mm_add_ps(v, _mm_setr_ps(s, s, 0.0f, 0.0f)));
    float t = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(i, _mm_setr_ps(Cx, Cx, 0.0f, 0.0f))));
    __m128 x0 = _mm_add_ps(_mm_sub_ps(v, i), _mm_setr_ps(t, t, 0.0f, 0.0f));

    // x0.x > x0.y as the engine's splat comparison (all four lanes must agree).
    __m128 i1 = UnkV_AllTrue(_mm_cmplt_ps(UnkV_Splat1(x0), UnkV_Splat0(x0)))
                    ? _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f)
                    : _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    __m128 x12 = _mm_add_ps(_mm_castpd_ps(_mm_movedup_pd(_mm_castps_pd(x0))),
                            _mm_setr_ps(Cx, Cx, Cz, Cz));
    x12 = _mm_sub_ps(x12, _mm_setr_ps(LaneF(i1, 0), LaneF(i1, 1), 0.0f, 0.0f));

    i = sub_0c70210(Unk_Vec4(i)).m;
    float ix = LaneF(i, 0), iy = LaneF(i, 1);
    float i1x = LaneF(i1, 0), i1y = LaneF(i1, 1);
    __m128 p = sub_0c702f0(Unk_Vec4(_mm_add_ps(_mm_setr_ps(iy, iy, iy, 0.0f),
                                               _mm_setr_ps(0.0f, i1y, 1.0f, 0.0f)))).m;
    p = _mm_add_ps(_mm_add_ps(_mm_setr_ps(ix, ix, ix, 0.0f), p), _mm_setr_ps(0.0f, i1x, 1.0f, 0.0f));
    p = sub_0c702f0(Unk_Vec4(p)).m;

    float x12x = LaneF(x12, 0), x12y = LaneF(x12, 1), x12z = LaneF(x12, 2), x12w = LaneF(x12, 3);
    __m128 x12xy = _mm_setr_ps(x12x, x12y, 0.0f, 0.0f);
    __m128 x12zw = _mm_setr_ps(x12z, x12w, 0.0f, 0.0f);
    __m128 half = _mm_set1_ps(0.5f);
    __m128 m = _mm_setr_ps(_mm_cvtss_f32(_mm_sub_ps(half, UnkV_Dot4(x0, x0))),
                           _mm_cvtss_f32(_mm_sub_ps(half, UnkV_Dot4(x12xy, x12xy))),
                           _mm_cvtss_f32(_mm_sub_ps(half, UnkV_Dot4(x12zw, x12zw))), 0.0f);
    m = _mm_max_ps(m, zero);
    m = _mm_mul_ps(m, m);
    m = _mm_mul_ps(m, m);

    __m128 f = sub_0c70410(Unk_Vec4(_mm_mul_ps(p, _mm_setr_ps(Cw, Cw, Cw, 0.0f)))).m;
    __m128 x = _mm_sub_ps(_mm_mul_ps(f, _mm_set1_ps(2.0f)), _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
    __m128 h = _mm_sub_ps(UnkV_Abs(x), _mm_setr_ps(0.5f, 0.5f, 0.5f, 0.0f));
    __m128 ox = _mm_floor_ps(_mm_add_ps(x, _mm_setr_ps(0.5f, 0.5f, 0.5f, 0.0f)));
    __m128 a0 = _mm_sub_ps(x, ox);
    __m128 r = _mm_mul_ps(_mm_add_ps(_mm_mul_ps(h, h), _mm_mul_ps(a0, a0)),
                          _mm_set1_ps(0.85373472095314f));
    m = _mm_mul_ps(m, _mm_sub_ps(_mm_setr_ps(1.79284291400159f, 1.79284291400159f,
                                             1.79284291400159f, 0.0f), r));

    __m128 x0a0 = _mm_mul_ps(x0, a0), x12a0 = _mm_mul_ps(x12, a0), x12h = _mm_mul_ps(x12, h);
    float gx = LaneF(x0, 1) * LaneF(h, 0) + LaneF(x0a0, 0);
    float gy = LaneF(x12h, 1) + x12x * LaneF(a0, 1);
    float gz = x12w * LaneF(h, 2) + LaneF(x12a0, 2);
    __m128 g = _mm_setr_ps(gx, gy, gz, 0.0f);
    return Unk_Vec4(_mm_mul_ps(UnkV_Dot4(m, g), _mm_set1_ps(130.0f)));
}

// @func 0x00c70ca0
// snoise(vec3); the 3-float struct is passed by value (xmm0 = x,y; xmm1 = z) and
// the splatted result returned through sret.  Scalar code except the permute chain
// (vector helpers 0xc702f0, floor imm 1).  Deviations from the GLSL, all dictated
// by the machine code and kept as found:
//   * g = (x0.x <= x0.y, x0.y <= x0.z, x0.z <= x0.x): the GLSL step(x0.yzx, x0.xyz)
//     with the comparison reversed.
//   * i1 = min(g, 1 - g), i2 = max(g, 1 - g) per lane (no .zxy swizzle on l), so
//     i1 is always (0,0,0) and i2 (1,1,1) for ordered inputs.  INFERRED: a lost
//     swizzle in the port; the compiler could not fold it.
//   * sh = -(h < 0) instead of -step(h, 0) = -(h <= 0).
//   * a1 = b1.xzyw + (s0.x, s1.z, s1.y, s1.w) * sh.zzww: lane x takes s0.x, not
//     s1.x (INFERRED typo in a hand-built swizzle).
Unk_Vec4 sub_0c70ca0(Unk_Float3 v)
{
    const float Cx = 1.0f / 6.0f, Cy = 1.0f / 3.0f;

    float s = v.x * Cy + v.y * Cy + v.z * Cy;
    float ix = floorf(v.x + s), iy = floorf(v.y + s), iz = floorf(v.z + s);
    float t = ix * Cx + iy * Cx + iz * Cx;
    float X = v.x - ix + t, Y = v.y - iy + t, Z = v.z - iz + t;

    float gx = (X <= Y) ? 1.0f : 0.0f;
    float gy = (Y <= Z) ? 1.0f : 0.0f;
    float gz = (Z <= X) ? 1.0f : 0.0f;
    float lx = 1.0f - gx, ly = 1.0f - gy, lz = 1.0f - gz;
    float i1x = MinF(gx, lx), i1y = MinF(gy, ly), i1z = MinF(gz, lz);
    float i2x = MaxF(gx, lx), i2y = MaxF(gy, ly), i2z = MaxF(gz, lz);

    float x1x = X - i1x + Cx, x1y = Y - i1y + Cx, x1z = Z - i1z + Cx;
    float x2x = X - i2x + Cy, x2y = Y - i2y + Cy, x2z = Z - i2z + Cy;
    float x3x = X - 0.5f, x3y = Y - 0.5f, x3z = Z - 0.5f;

    ix = Mod289(ix);
    iy = Mod289(iy);
    iz = Mod289(iz);
    __m128 p = sub_0c702f0(Unk_Vec4(_mm_add_ps(_mm_set1_ps(iz),
                                               _mm_setr_ps(0.0f, i1z, i2z, 1.0f)))).m;
    p = _mm_add_ps(_mm_setr_ps(0.0f, i1y, i2y, 1.0f), _mm_add_ps(_mm_set1_ps(iy), p));
    p = sub_0c702f0(Unk_Vec4(p)).m;
    p = _mm_add_ps(_mm_setr_ps(0.0f, i1x, i2x, 1.0f), _mm_add_ps(_mm_set1_ps(ix), p));
    p = sub_0c702f0(Unk_Vec4(p)).m;

    // ns = (2/7, 0.5/7 - 1, 1/7)
    const __m128 nsz = _mm_set1_ps(0.142857142857f);
    __m128 j = _mm_sub_ps(p, _mm_mul_ps(_mm_floor_ps(_mm_mul_ps(_mm_mul_ps(p, nsz), nsz)),
                                        _mm_set1_ps(49.0f)));
    __m128 x_ = _mm_floor_ps(_mm_mul_ps(j, nsz));
    __m128 y_ = _mm_floor_ps(_mm_sub_ps(j, _mm_mul_ps(x_, _mm_set1_ps(7.0f))));
    __m128 x = _mm_add_ps(_mm_mul_ps(x_, _mm_set1_ps(2.0f / 7.0f)), _mm_set1_ps(0.5f / 7.0f - 1.0f));
    __m128 y = _mm_add_ps(_mm_mul_ps(y_, _mm_set1_ps(2.0f / 7.0f)), _mm_set1_ps(0.5f / 7.0f - 1.0f));
    __m128 h = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), UnkV_Abs(x)), UnkV_Abs(y));

    __m128 b0 = _mm_setr_ps(LaneF(x, 0), LaneF(x, 1), LaneF(y, 0), LaneF(y, 1));
    __m128 b1 = _mm_setr_ps(LaneF(x, 2), LaneF(x, 3), LaneF(y, 2), LaneF(y, 3));
    __m128 s0 = _mm_add_ps(_mm_mul_ps(_mm_floor_ps(b0), _mm_set1_ps(2.0f)), _mm_set1_ps(1.0f));
    __m128 s1 = _mm_add_ps(_mm_mul_ps(_mm_floor_ps(b1), _mm_set1_ps(2.0f)), _mm_set1_ps(1.0f));
    const __m128 zero = _mm_setzero_ps();
    __m128 sh = _mm_sub_ps(zero, _mm_setr_ps(LaneLess(UnkV_Splat0(h), zero),
                                             LaneLess(UnkV_Splat1(h), zero),
                                             LaneLess(UnkV_Splat2(h), zero),
                                             LaneLess(UnkV_Splat3(h), zero)));
    __m128 a0 = _mm_add_ps(_mm_permute_ps(b0, 0xd8),
                           _mm_mul_ps(_mm_permute_ps(s0, 0xd8), _mm_unpacklo_ps(sh, sh)));
    __m128 s1q = _mm_setr_ps(LaneF(s0, 0), LaneF(s1, 2), LaneF(s1, 1), LaneF(s1, 3));
    __m128 a1 = _mm_add_ps(_mm_permute_ps(b1, 0xd8), _mm_mul_ps(s1q, _mm_unpackhi_ps(sh, sh)));

    float p0x = LaneF(a0, 0), p0y = LaneF(a0, 1), p0z = LaneF(h, 0);
    float p1x = LaneF(a0, 2), p1y = LaneF(a0, 3), p1z = LaneF(h, 1);
    float p2x = LaneF(a1, 0), p2y = LaneF(a1, 1), p2z = LaneF(h, 2);
    float p3x = LaneF(a1, 2), p3y = LaneF(a1, 3), p3z = LaneF(h, 3);
    __m128 nd = _mm_setr_ps(p0x * p0x + p0y * p0y + p0z * p0z,
                            p1x * p1x + p1y * p1y + p1z * p1z,
                            p2x * p2x + p2y * p2y + p2z * p2z,
                            p3x * p3x + p3y * p3y + p3z * p3z);
    __m128 norm = _mm_sub_ps(_mm_set1_ps(1.79284291400159f),
                             _mm_mul_ps(nd, _mm_set1_ps(0.85373472095314f)));
    float n0 = LaneF(norm, 0), n1 = LaneF(norm, 1), n2 = LaneF(norm, 2), n3 = LaneF(norm, 3);
    p0x *= n0; p0y *= n0; p0z *= n0;
    p1x *= n1; p1y *= n1; p1z *= n1;
    p2x *= n2; p2y *= n2; p2z *= n2;
    p3x *= n3; p3y *= n3; p3z *= n3;

    __m128 m = _mm_sub_ps(_mm_set1_ps(0.6f),
                          _mm_setr_ps(X * X + Y * Y + Z * Z,
                                      x1x * x1x + x1y * x1y + x1z * x1z,
                                      x2x * x2x + x2y * x2y + x2z * x2z,
                                      x3x * x3x + x3y * x3y + x3z * x3z));
    m = _mm_max_ps(m, zero);
    m = _mm_mul_ps(m, m);
    __m128 d = _mm_setr_ps(p0x * X + p0y * Y + p0z * Z,
                           p1x * x1x + p1y * x1y + p1z * x1z,
                           p2x * x2x + p2y * x2y + p2z * x2z,
                           p3x * x3x + p3y * x3y + p3z * x3z);
    return Unk_Vec4(_mm_mul_ps(UnkV_Dot4(_mm_mul_ps(m, m), d), _mm_set1_ps(42.0f)));
}

// @func 0x00c71420
// snoise(vec4).  Vector code built from the helpers of this TU, all inlined in the
// image: mod289 (0xc70210), permute on a splatted scalar (0xc70240) for j0,
// permute on a vector (0xc702f0) for j1, grad4 (0xc70470) five times with
// ip = (1/294, 1/49, 1/7, 0), taylorInvSqrt (0xc70330 for the vector,
// 0xc70350 for the splatted p4 term).  Deviations from the GLSL, kept as found:
//   * isX = (x0.y < x0.x, x0.z < x0.x, x0.w < x0.x), isYZ = (x0.z < x0.y,
//     x0.w < x0.y, x0.w < x0.z): strict comparisons (GLSL step is >=), each as
//     the engine's splat comparison.
//   * `i0.zw += 1 - isYZ.xy` and `i0.w += 1 - isYZ.z` are evaluated as
//     (i0 + 1) - isYZ (left to right).
Unk_Vec4 sub_0c71420(const Unk_Vec4 &v)
{
    const float F4 = 0.309016994374947451f;   // (sqrt(5) - 1) / 4
    const float Cx = 0.138196601125011f, Cy = 0.276393202250021f;
    const float Cz = 0.414589803375032f, Cw = -0.447213595499958f;
    const __m128 one = _mm_set1_ps(1.0f), zero = _mm_setzero_ps();

    __m128 i = _mm_floor_ps(_mm_add_ps(v.m, UnkV_Dot4(v.m, _mm_set1_ps(F4))));
    __m128 x0 = _mm_add_ps(_mm_sub_ps(v.m, i), UnkV_Dot4(i, _mm_set1_ps(Cx)));

    __m128 sx = UnkV_Splat0(x0), sy = UnkV_Splat1(x0), sz = UnkV_Splat2(x0), sw = UnkV_Splat3(x0);
    float isXx = LaneLess(sy, sx), isXy = LaneLess(sz, sx), isXz = LaneLess(sw, sx);
    float isYZx = LaneLess(sz, sy), isYZy = LaneLess(sw, sy), isYZz = LaneLess(sw, sz);

    float i0x = isXx + isXy + isXz;
    float i0y = 1.0f - isXx;
    float i0z = 1.0f - isXy;
    float i0w = 1.0f - isXz;
    i0y = i0y + isYZx + isYZy;
    i0z = i0z + 1.0f - isYZx;
    i0w = i0w + 1.0f - isYZy;
    i0z = i0z + isYZz;
    i0w = i0w + 1.0f - isYZz;
    __m128 i0 = _mm_setr_ps(i0x, i0y, i0z, i0w);

    __m128 i3 = _mm_max_ps(_mm_min_ps(i0, one), zero);
    __m128 i2 = _mm_max_ps(_mm_min_ps(_mm_sub_ps(i0, one), one), zero);
    __m128 i1 = _mm_max_ps(_mm_min_ps(_mm_sub_ps(i0, _mm_set1_ps(2.0f)), one), zero);
    __m128 x1 = _mm_add_ps(_mm_sub_ps(x0, i1), _mm_set1_ps(Cx));
    __m128 x2 = _mm_add_ps(_mm_sub_ps(x0, i2), _mm_set1_ps(Cy));
    __m128 x3 = _mm_add_ps(_mm_sub_ps(x0, i3), _mm_set1_ps(Cz));
    __m128 x4 = _mm_add_ps(x0, _mm_set1_ps(Cw));

    i = sub_0c70210(Unk_Vec4(i)).m;
    __m128 j0 = sub_0c70240(Unk_Vec4(UnkV_Splat3(i))).m;
    j0 = sub_0c70240(Unk_Vec4(_mm_add_ps(UnkV_Splat2(i), j0))).m;
    j0 = sub_0c70240(Unk_Vec4(_mm_add_ps(UnkV_Splat1(i), j0))).m;
    j0 = sub_0c70240(Unk_Vec4(_mm_add_ps(UnkV_Splat0(i), j0))).m;

    __m128 j1 = _mm_add_ps(_mm_setr_ps(LaneF(i1, 3), LaneF(i2, 3), LaneF(i3, 3), 1.0f),
                           UnkV_Splat3(i));
    j1 = sub_0c702f0(Unk_Vec4(j1)).m;
    j1 = _mm_add_ps(_mm_setr_ps(LaneF(i1, 2), LaneF(i2, 2), LaneF(i3, 2), 1.0f),
                    _mm_add_ps(UnkV_Splat2(i), j1));
    j1 = sub_0c702f0(Unk_Vec4(j1)).m;
    j1 = _mm_add_ps(_mm_setr_ps(LaneF(i1, 1), LaneF(i2, 1), LaneF(i3, 1), 1.0f),
                    _mm_add_ps(UnkV_Splat1(i), j1));
    j1 = sub_0c702f0(Unk_Vec4(j1)).m;
    j1 = _mm_add_ps(_mm_setr_ps(LaneF(i1, 0), LaneF(i2, 0), LaneF(i3, 0), 1.0f),
                    _mm_add_ps(UnkV_Splat0(i), j1));
    j1 = sub_0c702f0(Unk_Vec4(j1)).m;

    const Unk_Vec4 ip(_mm_setr_ps(1.0f / 294.0f, 1.0f / 49.0f, 1.0f / 7.0f, 0.0f));
    __m128 p0 = sub_0c70470(Unk_Vec4(j0), ip).m;
    __m128 p1 = sub_0c70470(Unk_Vec4(UnkV_Splat0(j1)), ip).m;
    __m128 p2 = sub_0c70470(Unk_Vec4(UnkV_Splat1(j1)), ip).m;
    __m128 p3 = sub_0c70470(Unk_Vec4(UnkV_Splat2(j1)), ip).m;
    __m128 p4 = sub_0c70470(Unk_Vec4(UnkV_Splat3(j1)), ip).m;

    __m128 norm = sub_0c70330(Unk_Vec4(_mm_setr_ps(Dot4F(p0, p0), Dot4F(p1, p1),
                                                   Dot4F(p2, p2), Dot4F(p3, p3)))).m;
    p0 = _mm_mul_ps(p0, UnkV_Splat0(norm));
    p1 = _mm_mul_ps(p1, UnkV_Splat1(norm));
    p2 = _mm_mul_ps(p2, UnkV_Splat2(norm));
    p3 = _mm_mul_ps(p3, UnkV_Splat3(norm));
    p4 = _mm_mul_ps(p4, sub_0c70350(Unk_Vec4(UnkV_Dot4(p4, p4))).m);

    const __m128 k06 = _mm_set1_ps(0.6f);
    __m128 m0 = _mm_max_ps(_mm_sub_ps(k06, _mm_setr_ps(Dot4F(x0, x0), Dot4F(x1, x1),
                                                       Dot4F(x2, x2), 0.0f)), zero);
    __m128 m1 = _mm_max_ps(_mm_sub_ps(k06, _mm_setr_ps(Dot4F(x3, x3), Dot4F(x4, x4),
                                                       0.0f, 0.0f)), zero);
    m0 = _mm_mul_ps(m0, m0);
    m1 = _mm_mul_ps(m1, m1);
    __m128 d0 = _mm_setr_ps(Dot4F(p0, x0), Dot4F(p1, x1), Dot4F(p2, x2), 0.0f);
    __m128 d1 = _mm_setr_ps(Dot4F(p3, x3), Dot4F(p4, x4), 0.0f, 0.0f);
    __m128 n = _mm_add_ps(UnkV_Dot4(_mm_mul_ps(m0, m0), d0), UnkV_Dot4(_mm_mul_ps(m1, m1), d1));
    return Unk_Vec4(_mm_mul_ps(n, _mm_set1_ps(49.0f)));
}

// The three wrappers below scale 'pos' IN PLACE by 'posScale', form a time-like
// value t = (*b * *a).w, sample 4D noise at swizzles of (pos, t, 0) and scale the
// noise lane w by 'outScale'.  Parameter roles INFERRED.

// @func 0x00c720e0
// One channel: noise4(pos.x, pos.y, t, 0) * outScale.
Unk_Vec4 sub_0c720e0(Unk_Vec4 &pos, const Unk_Vec4 &a, const Unk_Vec4 &b,
                     const Unk_Vec4 &posScale, const Unk_Vec4 &outScale)
{
    __m128 tv = _mm_mul_ps(b.m, a.m);
    __m128 p = _mm_mul_ps(pos.m, posScale.m);
    pos.m = p;
    float t = _mm_cvtss_f32(UnkV_Splat3(tv));
    Unk_Vec4 in(_mm_setr_ps(_mm_cvtss_f32(p), _mm_cvtss_f32(UnkV_Splat1(p)), t, 0.0f));
    Unk_Vec4 n = sub_0c71420(in);
    return Unk_Vec4(_mm_mul_ps(outScale.m, n.m));
}

// @func 0x00c72150
// Two channels: (noise4(x, y, t, 0).w, noise4(y, x, t, 0).w, 0, 0) * outScale.
Unk_Vec4 sub_0c72150(Unk_Vec4 &pos, const Unk_Vec4 &a, const Unk_Vec4 &b,
                     const Unk_Vec4 &posScale, const Unk_Vec4 &outScale)
{
    __m128 p = _mm_mul_ps(pos.m, posScale.m);
    __m128 tv = _mm_mul_ps(b.m, a.m);
    pos.m = p;
    float px = _mm_cvtss_f32(p), py = _mm_cvtss_f32(UnkV_Splat1(p));
    float t = _mm_cvtss_f32(UnkV_Splat3(tv));
    Unk_Vec4 in1(_mm_setr_ps(px, py, t, 0.0f));
    Unk_Vec4 in2(_mm_setr_ps(py, px, t, 0.0f));
    Unk_Vec4 n1 = sub_0c71420(in1);
    Unk_Vec4 n2 = sub_0c71420(in2);
    __m128 r = _mm_setr_ps(_mm_cvtss_f32(UnkV_Splat3(n1.m)), _mm_cvtss_f32(UnkV_Splat3(n2.m)),
                           0.0f, 0.0f);
    return Unk_Vec4(_mm_mul_ps(r, outScale.m));
}

// @func 0x00c721f0
// Three channels: noise4 at (x,y,t,0), (y,x,t,0), (z,x,t,0); lanes w gathered.
Unk_Vec4 sub_0c721f0(Unk_Vec4 &pos, const Unk_Vec4 &a, const Unk_Vec4 &b,
                     const Unk_Vec4 &posScale, const Unk_Vec4 &outScale)
{
    __m128 p = _mm_mul_ps(pos.m, posScale.m);
    __m128 tv = _mm_mul_ps(b.m, a.m);
    pos.m = p;
    float px = _mm_cvtss_f32(p), py = _mm_cvtss_f32(UnkV_Splat1(p));
    float pz = _mm_cvtss_f32(UnkV_Splat2(p));
    float t = _mm_cvtss_f32(UnkV_Splat3(tv));
    Unk_Vec4 in1(_mm_setr_ps(px, py, t, 0.0f));
    Unk_Vec4 in2(_mm_setr_ps(py, px, t, 0.0f));
    Unk_Vec4 in3(_mm_setr_ps(pz, px, t, 0.0f));
    Unk_Vec4 n1 = sub_0c71420(in1);
    Unk_Vec4 n2 = sub_0c71420(in2);
    Unk_Vec4 n3 = sub_0c71420(in3);
    __m128 r = _mm_setr_ps(_mm_cvtss_f32(UnkV_Splat3(n1.m)), _mm_cvtss_f32(UnkV_Splat3(n2.m)),
                           _mm_cvtss_f32(UnkV_Splat3(n3.m)), 0.0f);
    return Unk_Vec4(_mm_mul_ps(r, outScale.m));
}
