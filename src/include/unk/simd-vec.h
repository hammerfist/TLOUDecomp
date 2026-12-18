// Provisional SIMD vector helpers shared by the reconstructed corelib math TUs.
// NOT an original header: the original vector library (class names, header
// names) is UNRESOLVED.  Owner: recon-f.  Other agents may append; keep edits small.
//
// Why these helpers exist: the game's math code is a VEX/SSE vector library that
// was inlined everywhere.  The same instruction sequences recur in every TU and
// are reproduced here operation for operation, so that results are bit-identical
// on the same CPU:
//
//   Dot3(a,b)      vmulps; vpermilps 0x39; vaddps; vpermilpd 1; vaddps; vpermilps 0
//                  (lane 0 = m2 + (m0 + m1): the w lane never enters the sum)
//   RecipNR(d)     vrcpps r; r + r*(0 - (d*r + -1))        one Newton-Raphson step
//   RsqrtNR(x)     vrsqrtps r; r + (r*0.5)*(0 - (r*r*x + -1))
//   SafeLength(x)  x * RsqrtNR(x), masked to 0 when x < FLT_MIN (0x00800000)
//
// FLOAT CAVEAT: vrcpps / vrsqrtps are approximations whose exact bits differ between
// CPU vendors (AMD Jaguar vs Intel).  Code using them is bit-exact only when run on
// the same micro-architecture as the original; elsewhere results differ in the last
// few ulps (after the Newton step, typically <= 2 ulp).
#ifndef UNK_SIMD_VEC_H
#define UNK_SIMD_VEC_H

#include <x86intrin.h>

// 16-byte SIMD vector.  The user-provided copy constructor makes the type
// non-trivial for the SysV ABI, which reproduces what the image shows: such vectors
// are passed by hidden reference and returned through a hidden sret pointer
// (callee ends with `mov rax, rdi`).  The original class name is UNRESOLVED.
struct Unk_Vec4 {
    __m128 m;
    Unk_Vec4() {}
    Unk_Vec4(__m128 v) : m(v) {}
    Unk_Vec4(const Unk_Vec4 &o) : m(o.m) {}
    Unk_Vec4 &operator=(const Unk_Vec4 &o) { m = o.m; return *this; }
};

static inline __m128 UnkV_Splat0(__m128 v) { return _mm_permute_ps(v, 0x00); }
static inline __m128 UnkV_Splat1(__m128 v) { return _mm_permute_ps(v, 0x55); }
static inline __m128 UnkV_Splat2(__m128 v) { return _mm_permute_ps(v, 0xaa); }
static inline __m128 UnkV_Splat3(__m128 v) { return _mm_permute_ps(v, 0xff); }

// x+y+z of a product vector, result in lane 0 (lane 0 = m2 + (m0 + m1); w ignored).
static inline __m128 UnkV_HSum3(__m128 m)
{
    __m128 t = _mm_add_ps(m, _mm_permute_ps(m, 0x39));
    return _mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(m), 1)), t);
}
// Three-component dot product (w ignored) splatted to all lanes.
static inline __m128 UnkV_Dot3(__m128 a, __m128 b)
{
    return UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(a, b)));
}
// Q14: the same sum with the high-pair swap written as a float permute. Some
// original functions add it as `vaddps x, t, swapped` instead (one commuted
// vaddps after vpermilpd); use this form only where the disassembly shows that
// operand order [V 0x2de230].
static inline __m128 UnkV_HSum3P(__m128 m)
{
    __m128 t = _mm_add_ps(m, _mm_permute_ps(m, 0x39));
    return _mm_add_ps(_mm_permute_ps(m, 0x4e), t);
}
static inline __m128 UnkV_Dot3P(__m128 a, __m128 b)
{
    return UnkV_Splat0(UnkV_HSum3P(_mm_mul_ps(a, b)));
}

static inline __m128 UnkV_RecipNR(__m128 d)
{
    __m128 r = _mm_rcp_ps(d);
    __m128 t = _mm_add_ps(_mm_mul_ps(d, r), _mm_set1_ps(-1.0f));
    t = _mm_sub_ps(_mm_setzero_ps(), t);
    return _mm_add_ps(r, _mm_mul_ps(r, t));
}

static inline __m128 UnkV_RsqrtNR(__m128 x)
{
    __m128 r = _mm_rsqrt_ps(x);
    __m128 t = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(r, r), x), _mm_set1_ps(-1.0f));
    t = _mm_sub_ps(_mm_setzero_ps(), t);
    return _mm_add_ps(r, _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)), t));
}

// sqrt(x) computed as x * rsqrt(x), forced to 0 when x < FLT_MIN.
static inline __m128 UnkV_SafeSqrt(__m128 x)
{
    __m128 len = _mm_mul_ps(x, UnkV_RsqrtNR(x));
    return _mm_and_ps(len, _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), x));
}

static inline __m128 UnkV_Abs(__m128 v)
{
    return _mm_and_ps(v, _mm_castsi128_ps(_mm_set1_epi32(0x7fffffff)));
}

static inline __m128 UnkV_Select(__m128 mask, __m128 ifTrue, __m128 ifFalse)
{
    return _mm_or_ps(_mm_and_ps(mask, ifTrue), _mm_andnot_ps(mask, ifFalse));
}

static inline bool UnkV_AllTrue(__m128 mask) { return _mm_movemask_ps(mask) == 0xf; }

// Four-component dot product splatted: t = m + rot(m); lane 0 = (m0+m1) + (m2+m3).
// (Differs from Dot3 only in that vpermilpd is applied to t rather than to m.)
static inline __m128 UnkV_Dot4(__m128 a, __m128 b)
{
    __m128 m = _mm_mul_ps(a, b);
    __m128 t = _mm_add_ps(m, _mm_permute_ps(m, 0x39));
    return UnkV_Splat0(_mm_add_ps(t, _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(t), 1))));
}

// v * rsqrt(n) when 1e-30 < n (n = squared length, splatted), else `fallback`.
static inline __m128 UnkV_NormalizeOr(__m128 v, __m128 n, __m128 fallback)
{
    return _mm_blendv_ps(fallback, _mm_mul_ps(v, UnkV_RsqrtNR(n)),
                         _mm_cmplt_ps(_mm_set1_ps(1e-30f), n));
}

// 4x4 float matrix as four row vectors; row 3 holds the translation.  INFERRED.
struct Unk_Mat44 {
    Unk_Vec4 row[4];
};

// TU 1584 (not reconstructed).  INFERRED role: rotation quaternion (x,y,z,w) from the
// upper 3x3 of a matrix; 64 callers.  Never writes rax, so it is modelled as a
// constructor-like initialiser of *self rather than an sret return.
void sub_0cd1060(Unk_Vec4 *self, const Unk_Mat44 &m);

// TU 1484: orthonormal basis (rows axis0, axis1, axis2, (0,0,0,1)) from two directions.
Unk_Mat44 sub_0c6de10(const Unk_Vec4 &a, const Unk_Vec4 &b, bool keepA);

// TU 1584 (not reconstructed).  INFERRED role: shortest-arc rotation quaternion
// taking direction `from` to direction `to` (cross product, asinf of the clamped
// sine, sin/cos of the half angle, normalised).  Result through sret.
Unk_Vec4 sub_0cd1ad0(const Unk_Vec4 &from, const Unk_Vec4 &to);

// TU 1485 (tu_1485.cpp, recon-f): rotation quaternion from a direction and an up vector
// (basis sub_0c6de10, then sub_0cd1060).  Declared here for camera-location.cpp (o55-ndmisc-1).
Unk_Vec4 sub_0c6e230(const Unk_Vec4 &a, const Unk_Vec4 &b, bool keepA);
// TU 1485 (tu_1485.cpp): quaternion validity check (same prototype as the definition).  Declared
// for leg-ik.cpp (o55-gik-1).
bool sub_0c6e5d0(const Unk_Vec4 &q);
// TU 1485 (tu_1485.cpp): yaw-only rotation quaternion facing the XZ projection of dir (same
// prototype as the definition).  Declared for behavior-throw-grenade.cpp (o55-gbeh-1).
Unk_Vec4 sub_0c6e0b0(const Unk_Vec4 &dir);

// TU 1584 (not reconstructed).  INFERRED role: quaternion slerp (acosf, _FSin), t splatted.
// Same declaration as nd-script-funcs.cpp's local one.
Unk_Vec4 sub_0cd19b0(const Unk_Vec4 &a, const Unk_Vec4 &b, const Unk_Vec4 &t);

// TU 1583 (not reconstructed).  INFERRED role: 4x4 matrix inverse (sret).  Declared for
// catmull-rom-manager.cpp (o55-gspl-1).
Unk_Mat44 sub_0cd0c90(const Unk_Mat44& m);
// TU 1499 (tu_1499.cpp): sphere / sphere overlap (centre xyz, radius w).  Same prototype as the
// definition; declared here for catmull-rom-manager.cpp (o55-gspl-1).
bool sub_0c743f0(const Unk_Vec4 &a, const Unk_Vec4 &b);

// TU 1499 (tu_1499.cpp): grow sphere *s to take in sphere o.  Same prototype as the definition;
// declared for region.cpp (o55-greg-1).
void sub_0c74340(Unk_Vec4 *s, const Unk_Vec4 &o);

// TU 1496 (tu_1496.cpp): next representable float towards +inf / -inf.  Same prototypes as the
// definitions; declared for fact-manager.cpp (o55-gcut-1).
float sub_0c73930(float x);
float sub_0c73a30(float x);

// TU 706 (no path, not reconstructed): |b - a|^2 < eps^2 in every lane (Dot3 splat compared with
// eps*eps).  Callers pass a splatted tolerance (0.01, 2.0, 5.0 in behavior-avoid.cpp).  Role [I]
// (appended by o55-gbeh-3).
bool sub_06e0110(const Unk_Vec4 &a, const Unk_Vec4 &b, const Unk_Vec4 &eps);

// TU 1491 (tu_1491.cpp): rotate v about axis by angleRad.  Same prototype as the definition;
// declared for buddy-look-aim.cpp (o55-gaic-2), whose callers pass the address of a splatted
// angle vector.
Unk_Vec4 sub_0c6ff60(const Unk_Vec4 &v, const Unk_Vec4 &axis, const float &angleRad);

// TU 1489 (tu_1489.cpp): {position, rotation} from a 4x4 matrix (definition takes the file's own
// Unk_PosRot, same layout as unk/ndlib-util.h's).  Declared for empty-magazine.cpp (o55-weap-1).
struct Unk_PosRot;
void sub_0c6f650(Unk_PosRot* pOut, const Unk_Mat44& m);

// TU 1584 0xcd17e0 (not reconstructed; atan2f / asinf): quaternion to three angles, order argument
// 0 at every call seen.  Same prototype as the local declaration in nd-script-funcs.cpp (render-72).
void sub_0cd17e0(const void *pQuat, float *pX, float *pY, float *pZ, int order);

// TU 1491 (tu_1491.cpp): signed angle in degrees from a to b about axis (same prototype as the
// definition).  Declared for throw-probe.cpp (opus-night).
float sub_0c6fd60(const Unk_Vec4 &a, const Unk_Vec4 &b, const Unk_Vec4 &axis);

#endif // UNK_SIMD_VEC_H
