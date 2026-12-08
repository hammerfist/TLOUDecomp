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
// NOT reconstructed here (status named, see notes in the database):
//   0xc70590 snoise(vec2) on the 2-float struct     (972 bytes)
//   0xc70960 snoise(vec2) on a vector               (831 bytes)
//   0xc70ca0 snoise(vec3), argument in xmm0:xmm1    (1906 bytes)
//   0xc71420 snoise(vec4)                           (3256 bytes)

#include <math.h>
#include "unk/simd-vec.h"

struct Unk_Float2 { float x, y; };      // returned in xmm0
struct Unk_Float3 { float x, y, z; };   // returned in xmm0 (x,y) and xmm1 (z)

static const float kInv289 = 1.0f / 289.0f;

Unk_Vec4 sub_0c71420(const Unk_Vec4 &v);   // 4D simplex noise (not yet reconstructed)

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
