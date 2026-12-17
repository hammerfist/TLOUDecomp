// shared/src/ndlib/render/particle/particle-eval.cpp (TU 1332, 0xb7af30..0xb7f595, 16 functions).
// Path from the TU's source_path (unique-cpp-path-string in the database).  Reconstruction by render-4
// (helper pair, 0xb7b750, 0xb7b7d0), render-27 (8 more) and render-45 (the last 4; 16 of 16).
//
// Particle curve and parameter evaluation.  A float operand below 2^63 is a constant;
// [2^63, 2^64) names a keyed curve and >= 2^64 a spline (index = v / limit - 0.5; the
// limits g_1a75a70 / g_1a75a74 are stored by the static initialiser 0xb7f580, whose
// source expression is UNRESOLVED; the assert text 'spawnRate < rampIdx' in
// particle-preupdate.cpp names the 2^63 limit).  Keyed curves (16-byte keys) are searched
// four keys at a time and interpolated lane-wise (step, linear, square, inverse square,
// cosine); splines are records of four cubic segments.  Constants read from .rodata:
// -0.5 (0x1180594/98), 1.0 vectors, type masks 2 / 3, pi and 0.5 (0x1180670..0x118069c),
// the operand switch table 0x1180920 (kinds 1..7) and the script table 0x11809b0 (24 ops).
//
// render-27: 0xb7b110, 0xb7b480, 0xb7b4e0, 0xb7b840, 0xb7ba70, 0xb7bd50 (operand value),
// 0xb7e9f0 (scalar field script) and 0xb7f580.
// render-45: 0xb7be10 and 0xb7c580 (stateless child spawn of a field node, m_mode 0 /
// non-zero: random point in a shape, random velocity terms, frames from the parent
// locator and the node state), 0xb7d9b0 RunParticleScript (the four-lane form of
// 0xb7e9f0) and 0xb7eec0 (child locator from two selected axes, sub_0c6e230).
// Constants read from .rodata: unit and sign vectors 0x1180700..0x1180a10, the selector
// tables 0x1180a18 / 0x1180a4c, the box-face masks 0x1180a80, the script table
// 0x1180950, the shape table 0x118093c; 0xb7c580 keeps six face normals in a guarded
// function-local static (0x1a75a80).  Not reconstructed: none.
// INFERRED throughout: Unk_PartDef and Unk_PartSystemDef are views of one object (the
// same pointer reaches both the curve tables +0xa8 and the layout +0xe0), so the code
// casts between them.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/particle-ngen.h"
#include "unk/render.h"
#include "unk/simd-vec.h"

// @func 0x00b7af30 sym=_ZL11sub_0b7af30PcmPKcz
// @func 0x00b7aff0 sym=_ZL11sub_0b7aff0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b7af30, sub_0b7aff0)

// Curve range limits, written by the static initialiser sub_0b7f580: a value below
// g_1a75a70 (2^63) is a constant, one in [2^63, 2^64) names a keyed curve and one at or
// above g_1a75a74 (2^64) a spline.  Read with rip-relative loads (internal).
static float g_1a75a70;
static float g_1a75a74;
// Last value returned by sub_0b7bd50 (operand kind 7 returns it again).
static float g_1a75a78;

// Lane 0 of the result is the lane of v whose mask lane is set (the masks used here
// have at most one set lane; with none, lane 1 is taken).  Inline in the image after
// every curve evaluation: vpshufd 0x4e / vpermilpd 1 / vpermilps 0xe9.
static inline __m128 UnkP_SelectLane(__m128 v, __m128 mask)
{
    __m128 hiMask = _mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(mask), 0x4e));
    __m128 hi = _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1));
    v = _mm_or_ps(_mm_and_ps(hi, hiMask), _mm_andnot_ps(hiMask, v));
    __m128 m = _mm_or_ps(hiMask, mask);
    __m128 shifted = _mm_permute_ps(v, 0xe9);
    return _mm_or_ps(_mm_andnot_ps(m, shifted), _mm_and_ps(v, m));
}

// Mask of the lanes with lo <= x < hi.
static inline __m128 UnkP_InRange(__m128 x, __m128 lo, __m128 hi)
{
    return _mm_andnot_ps(_mm_cmplt_ps(x, lo), _mm_cmplt_ps(x, hi));
}

// The two time inputs of an evaluation context: +0x00 (splines) and +0x08 (keyed
// curves).  INFERRED: Unk_PartEvalCtx declares only +0x18.
static inline float UnkP_CtxTime(const Unk_PartEvalCtx* pCtx, size_t offset)
{
    return *(const float*)((const char*)pCtx + offset);
}

// @func 0x00b7b110
// Spline value at t (taken modulo the end time of the last record): finds the group of
// four records that holds t, evaluates the cubic of every record (lane of the segment
// that holds t), then picks the record.  0 when no group holds t.
float sub_0b7b110(const Unk_PartSplineEntry* pEntry, const Unk_PartSplineRec* pRecs, float t)
{
    const uint32_t count = pEntry->m_count;
    const uint32_t first = pEntry->m_first;
    const __m128 period = _mm_set1_ps(pRecs[first + count - 1].m_end[3]);
    t = fmodf(t, _mm_cvtss_f32(period));
    __m128 result = _mm_setzero_ps();
    for (uint64_t i = 0; i < count; i += 4) {
        const Unk_PartSplineRec* r = &pRecs[first + i];
        const float p = _mm_cvtss_f32(period);
        const float s1 = i + 1 < count ? r[1].m_start[0] : p;
        const float s2 = i + 2 < count ? r[2].m_start[0] : p;
        const float s3 = i + 3 < count ? r[3].m_start[0] : p;
        const float e1 = i + 1 < count ? r[1].m_end[3] : p;
        const float e2 = i + 2 < count ? r[2].m_end[3] : p;
        const float e3 = i + 3 < count ? r[3].m_end[3] : p;
        if (!(t >= r[0].m_start[0] && e3 > t))
            continue;

        const __m128 tv = _mm_set1_ps(t);
        const __m128 starts = _mm_setr_ps(r[0].m_start[0], s1, s2, s3);
        const __m128 ends = _mm_setr_ps(r[0].m_end[3], e1, e2, e3);
        float vals[4];
        // The four records are read even past the last one (their lanes are masked out).
        for (int j = 0; j < 4; ++j) {
            const Unk_PartSplineRec& rec = r[j];
            const __m128 start = _mm_loadu_ps(rec.m_start);
            const __m128 d = _mm_sub_ps(tv, start);
            __m128 poly = _mm_add_ps(_mm_mul_ps(d, _mm_loadu_ps(rec.m_c3)), _mm_loadu_ps(rec.m_c2));
            poly = _mm_add_ps(_mm_mul_ps(d, poly), _mm_loadu_ps(rec.m_c1));
            poly = _mm_add_ps(_mm_mul_ps(d, poly), _mm_loadu_ps(rec.m_c0));
            vals[j] = _mm_cvtss_f32(UnkP_SelectLane(poly, UnkP_InRange(tv, start, _mm_loadu_ps(rec.m_end))));
        }
        result = UnkP_SelectLane(_mm_setr_ps(vals[0], vals[1], vals[2], vals[3]),
                                 UnkP_InRange(tv, starts, ends));
        break;
    }
    return _mm_cvtss_f32(result);
}

// @func 0x00b7b480
// End time of the spline named by v (v >= 2^64), splatted; 0 for smaller values.
// The caller (0x8c442d) passes the definition's field_60 and uses lane 0.
__m128 sub_0b7b480(const Unk_PartSystemDef* pDef, float v)
{
    if (v < g_1a75a74)
        return _mm_setzero_ps();
    const Unk_PartCurveTables* pTables = UnkP_CurveTables(pDef);
    const Unk_PartSplineEntry* pEntry = &pTables->m_pSplines[(uint32_t)(v / g_1a75a74 + -0.5f)];
    return _mm_set1_ps(pTables->m_pSplineRecs[(uint64_t)pEntry->m_first + pEntry->m_count - 1].m_end[3]);
}

// Keyed curve: type 4 (cosine) has its own evaluator.  INFERRED inline helper (the
// test is in the callers, 0xb7b534 and 0xb7bdb3).
static inline float UnkP_EvalCurve(const Unk_PartCurveEntry* pEntry, const Unk_PartCurveKey* pKeys,
                                   const float* pParams, float t)
{
    if ((pEntry->m_hdr & 0xe000) == 0x8000)
        return sub_0b7ba70(pEntry, pKeys, pParams, t);
    return sub_0b7b840(pEntry, pKeys, pParams, t);
}

// @func 0x00b7b4e0
// Value of v: v itself below 2^63, else the keyed curve or spline it names, evaluated
// at the context's time.
float sub_0b7b4e0(Unk_PartEvalCtx* pCtx, float v)
{
    if (v < g_1a75a70)
        return v;
    if (v < g_1a75a74) {
        const Unk_PartCurveTables* pTables = UnkP_CurveTables(pCtx->m_pDef);
        const uint32_t index = (uint32_t)(v / g_1a75a70 + -0.5f);
        return UnkP_EvalCurve(&pTables->m_pCurves[index], pTables->m_pKeys, NULL, UnkP_CtxTime(pCtx, 8));
    }
    const Unk_PartCurveTables* pTables = UnkP_CurveTables(pCtx->m_pDef);
    const uint32_t index = (uint32_t)(v / g_1a75a74 + -0.5f);
    return sub_0b7b110(&pTables->m_pSplines[index], pTables->m_pSplineRecs, UnkP_CtxTime(pCtx, 0));
}

// @func 0x00b7b750
// Evaluates x, y and z of v with sub_0b7b4e0; w = 0.
Unk_Vec4 sub_0b7b750(Unk_Vec4 v, Unk_PartEvalCtx* pCtx)
{
    const float x = sub_0b7b4e0(pCtx, _mm_cvtss_f32(v.m));
    const float y = sub_0b7b4e0(pCtx, _mm_cvtss_f32(UnkV_Splat1(v.m)));
    const float z = sub_0b7b4e0(pCtx, _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v.m), 1))));
    return Unk_Vec4(_mm_set_ps(0.0f, z, y, x));
}

// @func 0x00b7b7d0
// Evaluates x, y and z of v and returns the rotation for those Euler angles (order 0).  No
// callers; same argument registers as 0xb7b750.
Unk_Vec4 sub_0b7b7d0(Unk_Vec4 v, Unk_PartEvalCtx* pCtx)
{
    const float x = sub_0b7b4e0(pCtx, _mm_cvtss_f32(v.m));
    const float y = sub_0b7b4e0(pCtx, _mm_cvtss_f32(UnkV_Splat1(v.m)));
    const float z = sub_0b7b4e0(pCtx, _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v.m), 1))));
    return sub_0cd1360(x, y, z, 0);
}

// Keys k0..k3 of a group, lane by lane: the curve value at t.  Interpolation by type:
// 0 step (v0), 2 u*u, 3 1 - (1 - u)^2, anything else u.  Inline in 0xb7b4e0 and
// 0xb7b840.
static inline float UnkP_CurveInterp(const Unk_PartCurveKey* k0, const Unk_PartCurveKey* k1,
                                     const Unk_PartCurveKey* k2, const Unk_PartCurveKey* k3, uint32_t type,
                                     float t)
{
    const __m128 v0 = _mm_setr_ps(k0->m_v0, k1->m_v0, k2->m_v0, k3->m_v0);
    const __m128 v1 = _mm_setr_ps(k0->m_v1, k1->m_v1, k2->m_v1, k3->m_v1);
    const __m128 t0 = _mm_setr_ps(k0->m_t0, k1->m_t0, k2->m_t0, k3->m_t0);
    const __m128 t1 = _mm_setr_ps(k0->m_t1, k1->m_t1, k2->m_t1, k3->m_t1);
    const __m128i typeV = _mm_set1_epi32((int)type);
    const __m128 is2 = _mm_castsi128_ps(_mm_cmpeq_epi32(typeV, _mm_set1_epi32(2)));
    const __m128 is0 = _mm_castsi128_ps(_mm_cmpeq_epi32(typeV, _mm_setzero_si128()));
    const __m128 is3 = _mm_castsi128_ps(_mm_cmpeq_epi32(typeV, _mm_set1_epi32(3)));
    const __m128 one = _mm_set1_ps(1.0f);
    const __m128 u = _mm_div_ps(_mm_sub_ps(_mm_set1_ps(t), t0), _mm_sub_ps(t1, t0));
    const __m128 inv = _mm_sub_ps(one, u);
    __m128 f = _mm_or_ps(_mm_and_ps(_mm_mul_ps(u, u), is2), _mm_andnot_ps(_mm_or_ps(is2, is0), u));
    f = _mm_or_ps(_mm_and_ps(_mm_sub_ps(one, _mm_mul_ps(inv, inv)), is3), _mm_andnot_ps(is3, f));
    const __m128 value = _mm_add_ps(v0, _mm_mul_ps(_mm_sub_ps(v1, v0), f));
    return _mm_cvtss_f32(UnkP_SelectLane(value, UnkP_InRange(u, _mm_setzero_ps(), one)));
}

// @func 0x00b7b840
// Keyed curve at t (or at fmod(parameter, 1) when the entry names a parameter):
// searches the keys four at a time; past the last key, the last key's m_v1.
float sub_0b7b840(const Unk_PartCurveEntry* pEntry, const Unk_PartCurveKey* pKeys, const float* pParams, float t)
{
    const uint32_t hdr = pEntry->m_hdr;
    const uint32_t first = hdr & 0x1fff;
    if (pParams != NULL && pEntry->m_param != 0xff)
        t = fmodf(pParams[4 + pEntry->m_param], 1.0f);
    const uint32_t count = pEntry->m_count;
    const Unk_PartCurveKey* pLast = &pKeys[first + count - 1];
    for (uint64_t i = 0; i < count; i += 4) {
        const Unk_PartCurveKey* k0 = &pKeys[first + i];
        const Unk_PartCurveKey* k3 = i + 3 < count ? &pKeys[first + i + 3] : pLast;
        if (t >= k0->m_t0 && k3->m_t1 > t) {
            const Unk_PartCurveKey* k1 = ((uint32_t)i | 1) < count ? &pKeys[first + (uint32_t)i + 1] : pLast;
            const Unk_PartCurveKey* k2 = ((uint32_t)i | 2) < count ? &pKeys[first + (uint32_t)i + 2] : pLast;
            return UnkP_CurveInterp(k0, k1, k2, k3, hdr >> 13, t);
        }
    }
    return pLast->m_v1;
}

// @func 0x00b7ba70
// Keyed curve with cosine interpolation (type 4): f = (cos((u + 1) * pi) + 1) / 2.
// Same key search and parameter rule as sub_0b7b840.
float sub_0b7ba70(const Unk_PartCurveEntry* pEntry, const Unk_PartCurveKey* pKeys, const float* pParams, float t)
{
    const uint32_t first = pEntry->m_hdr & 0x1fff;
    if (pParams != NULL && pEntry->m_param != 0xff)
        t = fmodf(pParams[4 + pEntry->m_param], 1.0f);
    const uint32_t count = pEntry->m_count;
    const Unk_PartCurveKey* pLast = &pKeys[first + count - 1];
    for (uint64_t i = 0; i < count; i += 4) {
        const Unk_PartCurveKey* k0 = &pKeys[first + i];
        const Unk_PartCurveKey* k3 = i + 3 < count ? &pKeys[first + i + 3] : pLast;
        if (!(t >= k0->m_t0 && k3->m_t1 > t))
            continue;
        const Unk_PartCurveKey* k1 = ((uint32_t)i | 1) < count ? &pKeys[first + (uint32_t)i + 1] : pLast;
        const Unk_PartCurveKey* k2 = ((uint32_t)i | 2) < count ? &pKeys[first + (uint32_t)i + 2] : pLast;
        const __m128 v0 = _mm_setr_ps(k0->m_v0, k1->m_v0, k2->m_v0, k3->m_v0);
        const __m128 v1 = _mm_setr_ps(k0->m_v1, k1->m_v1, k2->m_v1, k3->m_v1);
        const __m128 t0 = _mm_setr_ps(k0->m_t0, k1->m_t0, k2->m_t0, k3->m_t0);
        const __m128 t1 = _mm_setr_ps(k0->m_t1, k1->m_t1, k2->m_t1, k3->m_t1);
        const __m128 one = _mm_set1_ps(1.0f);
        const __m128 u = _mm_div_ps(_mm_sub_ps(_mm_set1_ps(t), t0), _mm_sub_ps(t1, t0));
        float a[4];
        _mm_storeu_ps(a, _mm_mul_ps(_mm_add_ps(u, one), _mm_set1_ps(3.14159274f)));
        // The image computes the sine of every lane first and never uses it (a
        // sine-and-cosine helper, INFERRED); only the cosines are used.
        float s[4], c[4];
        for (int j = 0; j < 4; ++j)
            s[j] = _FSin(a[j], 0);
        for (int j = 0; j < 4; ++j)
            c[j] = _FSin(a[j], 1);
        (void)s;
        const __m128 f = _mm_mul_ps(_mm_add_ps(_mm_setr_ps(c[0], c[1], c[2], c[3]), one), _mm_set1_ps(0.5f));
        const __m128 value = _mm_add_ps(v0, _mm_mul_ps(_mm_sub_ps(v1, v0), f));
        return _mm_cvtss_f32(UnkP_SelectLane(value, UnkP_InRange(u, _mm_setzero_ps(), one)));
    }
    return pLast->m_v1;
}

// @func 0x00b7bd50
// Value of an operand: 1 constant, 2 parameter, 3 keyed curve at t1, 4 spline at t0,
// 5 t0, 6 t1, 7 the previous result; any other kind 0.  The result is kept for kind 7.
float sub_0b7bd50(const Unk_PartSystemDef* pDef, const Unk_PartEvalOperand* pOp, const float* pParams, float t0,
                  float t1)
{
    float r = 0.0f;
    const float value = pOp->m_value;
    const uint32_t index = (uint32_t)value;
    const Unk_PartCurveTables* pTables = UnkP_CurveTables(pDef);
    switch (pOp->m_kind) {
    case 1:
        r = value;
        break;
    case 2:
        r = (pParams + 4)[index];   // index zero-extended, then displacement 0x10 [V 0xb7bd8a]
        break;
    case 3:
        r = UnkP_EvalCurve(&pTables->m_pCurves[pOp->m_base + index], pTables->m_pKeys, pParams, t1);
        break;
    case 4:
        r = sub_0b7b110(&pTables->m_pSplines[index], pTables->m_pSplineRecs, t0);
        break;
    case 5:
        r = t0;
        break;
    case 6:
        r = t1;
        break;
    case 7:
        r = g_1a75a78;
        break;
    }
    g_1a75a78 = r;
    return r;
}

// render-45: definition fields read by 0xb7d9b0 / 0xb7eec0 that Unk_PartDef pads.  [V] offsets;
// roles INFERRED.
static inline uint8_t UnkP_DefOrientSpace(const Unk_PartDef* p)   // +0x4c 1 parent space, 2 world (0xb7eeee)
{
    return *((const uint8_t*)p + 0x4c);
}
static inline uint16_t UnkP_DefOrientFlags(const Unk_PartDef* p)  // +0x5a bits 0 / 1: vectors from operands (0xb7f102)
{
    return *(const uint16_t*)((const char*)p + 0x5a);
}
static inline const Unk_PartEvalOperand* UnkP_DefOperands(const Unk_PartDef* p)   // +0xd8 (0xb7f07d)
{
    return *(const Unk_PartEvalOperand* const*)((const char*)p + 0xd8);
}

// Rows (x, y, z axes, w = 0) of the rotation matrix of quaternion q = (x, y, z, w).
// Inline in 0xb7be10 (0xb7beea, 0xb7c05d) and twice in 0xb7eec0 (0xb7ef99, 0xb7f095).
static inline void UnkP_QuatRows(__m128 q, __m128* pRows)
{
    const __m128 q2 = _mm_add_ps(q, q);
    const __m128 yzx = _mm_permute_ps(q, 0x09);
    const __m128 zxy = _mm_permute_ps(q, 0x12);
    const __m128 sq = _mm_mul_ps(q, q2);
    const __m128 w2 = _mm_permute_ps(q2, 0xff);
    // diag: 1 - 2yy - 2zz, 1 - 2zz - 2xx, 1 - 2xx - 2yy
    const __m128 diag = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 0x09)), _mm_permute_ps(sq, 0x12));
    // minus: 2xy - 2wz, 2yz - 2wx, 2zx - 2wy; plus: 2zx + 2wy, 2xy + 2wz, 2yz + 2wx
    const __m128 minus = _mm_blend_ps(_mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w2)), _mm_setzero_ps(), 8);
    const __m128 plus = _mm_blend_ps(_mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w2)), _mm_setzero_ps(), 8);
    const __m128 d = _mm_blend_ps(diag, _mm_setzero_ps(), 8);
    pRows[0] = _mm_blend_ps(_mm_blend_ps(d, plus, 2), minus, 4);    // (d0, plus1, minus2)
    pRows[1] = _mm_blend_ps(_mm_blend_ps(minus, d, 2), plus, 4);    // (minus0, d1, plus2)
    pRows[2] = _mm_blend_ps(_mm_blend_ps(plus, minus, 2), d, 4);    // (plus0, minus1, d2)
}

// Affine product A * B of row matrices (row 3 the translation): rows 0..2 use the x, y, z
// of A's rows (w ignored), row 3 adds B's translation.  Inline in 0xb7be10.
static inline void UnkP_AffineMul(const __m128* A, const __m128* B, __m128* pOut)
{
    for (int i = 0; i < 4; ++i) {
        const __m128 r = _mm_add_ps(_mm_mul_ps(B[2], UnkV_Splat2(A[i])),
                                    _mm_add_ps(_mm_mul_ps(B[0], UnkV_Splat0(A[i])), _mm_mul_ps(B[1], UnkV_Splat1(A[i]))));
        pOut[i] = i == 3 ? _mm_add_ps(B[3], r) : r;
    }
}

// x, y, z of v through the 3x3 part of the rows M (w of v ignored).
static inline __m128 UnkP_Xform3(__m128 v, const __m128* M)
{
    return _mm_add_ps(_mm_mul_ps(M[2], UnkV_Splat2(v)),
                      _mm_add_ps(_mm_mul_ps(M[0], UnkV_Splat0(v)), _mm_mul_ps(M[1], UnkV_Splat1(v))));
}

// Random seed of a particle (+0x06; BuildStateless 0xc5f80a stores it).  [V]
static inline uint16_t* UnkP_PartSeed(Unk_Particle* p)
{
    return (uint16_t*)((char*)p + 6);
}
// Field node bytes +0x10 / +0x11 (inside Unk_PartFieldNode::pad_10).  [V] 0xb7c1e5, 0xb7c51f
static inline uint8_t UnkP_NodeByte(const Unk_PartFieldNode* p, size_t offset)
{
    return *((const uint8_t*)p + offset);
}

// Next value of the 16-bit linear congruential seed (as in sub_0b7e9f0) and the
// random number [0, 1) of the current one.
static inline float UnkP_Rand(uint16_t* pSeed)
{
    const float r = (float)*pSeed * (1.0f / 65536.0f);
    *pSeed = (uint16_t)(*pSeed * 0x6255 + 0x3619);
    return r;
}

// @func 0x00b7be10
// Spawns a stateless child particle of a field node with m_mode 0 (BuildStateless
// 0xc5f86a; sub_0c45020 forwards to it): a random direction (azimuth 2*pi*r; elevation
// pi/2 - pi/2 * field_54 * r when node byte +0x10 is 1, else uniform in [-pi/2, pi/2))
// rotated from +y onto the state's field_30, at a random distance in
// [field_58, field_5c), placed by the node frame N = (rotation of the Euler angles
// field_10, translation field_00) * the parent locator (scaled by the instance's
// +0x70 scale when its m_flags bit 3 is set), then by the matrix pMat.  The velocity is
// the direction through N's rotation, normalised, times field_50 + field_4c * (r - 0.5),
// through pMat's rotation.  The lifespan field gets -1 (node byte +0x11 == 0),
// field_44 (1) or field_44 + field_48 * r.  Always returns true.
// Parameter types (the shared declaration keeps void*): a particle, the field node,
// its state (sub_0c58b20), the evaluation context, a locator and a row matrix (BuildStateless
// register use).  Random numbers come from the particle's seed, which is written back.
bool sub_0b7be10(void* a, void* b, void* c, void* d, void* e, void* f)
{
    Unk_Particle* pPart = (Unk_Particle*)a;
    const Unk_PartFieldNode* pNode = (const Unk_PartFieldNode*)b;
    const Unk_PartFieldState* pState = (const Unk_PartFieldState*)c;
    const Unk_PartEvalCtxView* pCtx = (const Unk_PartEvalCtxView*)d;
    const Locator* pLoc = (const Locator*)e;
    const float* pMat = (const float*)f;
    uint16_t seed = *UnkP_PartSeed(pPart);
    const Unk_Vec4 euler = sub_0cd1360(pState->field_10[0], pState->field_10[1], pState->field_10[2], 0);

    // Parent frame M: the locator's rotation and position (w = 1), pre-scaled.
    __m128 M[4];
    UnkP_QuatRows(pLoc->m_rot.m, M);
    M[3] = _mm_blend_ps(pLoc->m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    if ((pCtx->m_pInst->m_flags & 8) != 0) {
        const float* pScale = UnkP_InstScale(pCtx->m_pInst);
        const __m128 s = _mm_setr_ps(pScale[0], pScale[1], pScale[2], 1.0f);
        const __m128 zero = _mm_setzero_ps();
        const __m128 D[4] = {_mm_blend_ps(zero, s, 1), _mm_blend_ps(zero, s, 2), _mm_blend_ps(zero, s, 4),
                             _mm_blend_ps(zero, s, 8)};
        __m128 R[4];
        UnkP_AffineMul(D, M, R);
        for (int i = 0; i < 4; ++i)
            M[i] = R[i];
    }
    // Node frame N = (Euler rotation, field_00) * M.
    __m128 E[4];
    UnkP_QuatRows(euler.m, E);
    E[3] = _mm_loadu_ps(pState->field_00);
    __m128 N[4];
    UnkP_AffineMul(E, M, N);

    const float r0 = UnkP_Rand(&seed);
    const float speed = pState->field_4c * r0 + pState->field_50 + pState->field_4c * -0.5f;
    const float azimuth = UnkP_Rand(&seed) * 6.28318548f;
    const float r2 = UnkP_Rand(&seed);
    float elevation;
    if (UnkP_NodeByte(pNode, 0x10) == 1)
        elevation = 1.57079637f - r2 * pState->field_54 * 1.57079637f;
    else
        elevation = r2 * 3.14159274f + -1.57079637f;
    const float sinA = _FSin(azimuth, 0);
    const float cosA = _FSin(azimuth, 1);
    const float sinE = _FSin(elevation, 0);
    const float cosE = _FSin(elevation, 1);
    // (w = the y lane)
    const __m128 v = _mm_setr_ps(cosE * cosA, sinE, cosE * sinA, sinE);

    // Rotate v by the shortest arc from +y to field_30: v + 2 (w c + q x c), c = q x v.
    const Unk_Vec4 q = sub_0cd1ad0(Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)),
                                   Unk_Vec4(_mm_setr_ps(pState->field_30[0], pState->field_30[1], pState->field_30[2], 0.0f)));
    const __m128 c0 = _mm_sub_ps(_mm_mul_ps(q.m, _mm_permute_ps(v, 0x09)), _mm_mul_ps(v, _mm_permute_ps(q.m, 0x09)));
    const __m128 cr = _mm_permute_ps(c0, 0x09);
    const __m128 c1 = _mm_sub_ps(_mm_mul_ps(q.m, _mm_permute_ps(cr, 0x09)), _mm_permute_ps(_mm_mul_ps(q.m, c0), 0x09));
    const __m128 t = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q.m), cr), _mm_permute_ps(c1, 0x09));
    const __m128 dir = _mm_add_ps(v, _mm_add_ps(t, t));

    const float dist = pState->field_58 + (pState->field_5c - pState->field_58) * UnkP_Rand(&seed);
    const __m128 offset = _mm_mul_ps(_mm_set1_ps(dist), dir);
    const __m128 dirN = UnkP_Xform3(_mm_blend_ps(dir, _mm_setzero_ps(), 8), N);
    const __m128 vel = _mm_mul_ps(_mm_set1_ps(speed), UnkV_NormalizeOr(dirN, UnkV_Dot3(dirN, dirN), _mm_setzero_ps()));

    const __m128 F[4] = {_mm_loadu_ps(pMat), _mm_loadu_ps(pMat + 4), _mm_loadu_ps(pMat + 8), _mm_loadu_ps(pMat + 12)};
    const __m128 pos = _mm_add_ps(UnkP_Xform3(offset, N), N[3]);
    _mm_storeu_ps(pPart->m_data, _mm_add_ps(UnkP_Xform3(pos, F), F[3]));
    _mm_storeu_ps(pPart->m_data + 4, UnkP_Xform3(_mm_blend_ps(vel, _mm_setzero_ps(), 8), F));

    // INFERRED: the definition is a Unk_PartDef (its +0xe0 layout pointer).
    const Unk_PartDef* pDef = (const Unk_PartDef*)pCtx->m_pDef;
    float* pLife = UnkP_Field(pPart, pDef->m_pLayout->m_lifespan);
    if (pLife != NULL) {
        const uint8_t lifeMode = UnkP_NodeByte(pNode, 0x11);
        if (lifeMode == 0)
            *pLife = -1.0f;
        else if (lifeMode == 1)
            *pLife = pState->field_44;
        else
            *pLife = pState->field_44 + UnkP_Rand(&seed) * pState->field_48;
    }
    *UnkP_PartSeed(pPart) = seed;
    return true;
}

// 0x1180a80: per face of the unit box, the axes a surface point keeps (sub_0b7c580).
static const float kUnkP_BoxFaceMask[6][4] = {
    {0.0f, 1.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 1.0f, 0.0f},
    {1.0f, 0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.0f, 0.0f},
};

// Random speed base + spread * (r - 0.5), in the two forms the image uses.
static inline float UnkP_RandAdd(uint16_t* pSeed, float base, float spread)
{
    const float r = UnkP_Rand(pSeed);
    return base + (spread * r + spread * -0.5f);
}
static inline float UnkP_RandSub(uint16_t* pSeed, float base, float spread)
{
    const float r = UnkP_Rand(pSeed);
    return base + (spread * r - spread * 0.5f);
}

// @func 0x00b7c580
// Spawns a stateless child particle of a field node with m_mode != 0 (BuildStateless
// 0xc5f83a; sub_0c45050 forwards to it).  Same arguments as sub_0b7be10.  The start
// point p is random in a unit shape chosen by node byte +0x10 (0, 3, 4 box, 1 sphere of
// arc field_60, 2 cylinder of arc field_60; others the origin), on its surface when the
// definition's m_flags bit 2 is set.  The node frame K = scale field_20 * (Euler rotation
// field_10, translation field_00) is applied to the parent frame (KM; the parent locator
// scaled by the instance's +0x70 scale when its m_flags bit 3 is set).  Velocity terms,
// each only when its base is non-zero, with spread field_4c: field_64 a random
// direction, field_68 along field_30, field_6c away from the centre (normalised through
// KM), field_70 away from the axis, field_74 up, field_78 around the axis.  The
// velocity is rotated by the Euler rotation and the unscaled parent rotation, the
// position by KM, both then by pMat.  Lifespan and seed as in sub_0b7be10; returns true.
bool sub_0b7c580(void* a, void* b, void* c, void* d, void* e, void* f)
{
    Unk_Particle* pPart = (Unk_Particle*)a;
    const Unk_PartFieldNode* pNode = (const Unk_PartFieldNode*)b;
    const Unk_PartFieldState* pState = (const Unk_PartFieldState*)c;
    const Unk_PartEvalCtxView* pCtx = (const Unk_PartEvalCtxView*)d;
    const Locator* pLoc = (const Locator*)e;
    const float* pMat = (const float*)f;
    uint16_t seed = *UnkP_PartSeed(pPart);
    const float spread = pState->field_4c;
    const Unk_Vec4 euler = sub_0cd1360(pState->field_10[0], pState->field_10[1], pState->field_10[2], 0);

    // Parent frame: rotation rows R, translation (w = 1); M the same scaled.
    __m128 R[4];
    UnkP_QuatRows(pLoc->m_rot.m, R);
    R[3] = _mm_blend_ps(pLoc->m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    __m128 M[4];
    if ((pCtx->m_pInst->m_flags & 8) != 0) {
        const float* pScale = UnkP_InstScale(pCtx->m_pInst);
        const __m128 s = _mm_setr_ps(pScale[0], pScale[1], pScale[2], 1.0f);
        const __m128 zero = _mm_setzero_ps();
        const __m128 D[4] = {_mm_blend_ps(zero, s, 1), _mm_blend_ps(zero, s, 2), _mm_blend_ps(zero, s, 4),
                             _mm_blend_ps(zero, s, 8)};
        UnkP_AffineMul(D, R, M);
    } else {
        for (int i = 0; i < 4; ++i)
            M[i] = R[i];
    }
    // Node frame K = scale(field_20) * (Euler rows, (field_00, 1)).
    __m128 E[4];
    UnkP_QuatRows(euler.m, E);
    E[3] = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), _mm_loadu_ps(pState->field_00), 7);
    const __m128 sc = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), _mm_loadu_ps(pState->field_20), 7);
    const __m128 zero = _mm_setzero_ps();
    const __m128 S[4] = {_mm_blend_ps(zero, sc, 1), _mm_blend_ps(zero, sc, 2), _mm_blend_ps(zero, sc, 4),
                         _mm_blend_ps(zero, sc, 8)};
    __m128 K[4];
    UnkP_AffineMul(S, E, K);

    // Start point in the unit shape.
    const bool surface = (((const Unk_PartDef*)pCtx->m_pDef)->m_flags & 4) != 0;   // INFERRED type
    __m128 p = _mm_setzero_ps();
    switch (UnkP_NodeByte(pNode, 0x10)) {
    case 0:
    case 3:
    case 4: {
        // Unit box; on the surface: one of six faces (guarded static normals 0x1a75a80).
        static const Unk_Vec4 s_faceNormals[6] = {
            Unk_Vec4(_mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f)),  Unk_Vec4(_mm_setr_ps(-1.0f, 0.0f, 0.0f, 0.0f)),
            Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)),  Unk_Vec4(_mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f)),
            Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)),  Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f)),
        };
        const float x = UnkP_Rand(&seed);
        const float y = UnkP_Rand(&seed);
        const float z = UnkP_Rand(&seed);
        const float rf = UnkP_Rand(&seed);
        p = _mm_setr_ps(x + x + -1.0f, y + y + -1.0f, z + z + -1.0f, 0.0f);
        if (surface) {
            const uint32_t face = (uint32_t)(int64_t)floorf(rf * 6.0f);
            p = _mm_add_ps(_mm_mul_ps(p, _mm_loadu_ps(kUnkP_BoxFaceMask[face])), s_faceNormals[face].m);
        }
        break;
    }
    case 1: {
        // Sphere: azimuth r * field_60, elevation in [-pi/2, pi/2), radius 1 (surface) or r.
        const float azimuth = UnkP_Rand(&seed) * pState->field_60;
        const float elevation = UnkP_Rand(&seed) * 3.14159274f + -1.57079637f;
        const float r2 = UnkP_Rand(&seed);
        const float radius = surface ? 1.0f : r2;
        const float sinA = _FSin(azimuth, 0);
        const float cosA = _FSin(azimuth, 1);
        const float sinE = _FSin(elevation, 0);
        const float cosE = _FSin(elevation, 1);
        const float y = radius * sinE;
        p = _mm_setr_ps(radius * cosA * cosE, y, radius * sinA * cosE, y);   // (w = y)
        break;
    }
    case 2: {
        // Cylinder along y: angle r * field_60, radius 1 (surface) or r, height in [-1, 1).
        const float angle = UnkP_Rand(&seed) * pState->field_60;
        const float r1 = UnkP_Rand(&seed);
        const float radius = surface ? 1.0f : r1;
        const float r2 = UnkP_Rand(&seed);
        const float h = r2 + r2 + -1.0f;
        const float sinA = _FSin(angle, 0);
        const float cosA = _FSin(angle, 1);
        p = _mm_setr_ps(radius * cosA, h, radius * sinA, h);   // (w = h)
        break;
    }
    }

    // Velocity terms.
    __m128 vel = _mm_setzero_ps();
    if (pState->field_64 != 0.0f) {
        const float speed = UnkP_RandAdd(&seed, pState->field_64, spread);
        const float azimuth = UnkP_Rand(&seed) * 6.28318548f;
        const float elevation = UnkP_Rand(&seed) * 3.14159274f + -1.57079637f;
        const float sinA = _FSin(azimuth, 0);
        const float cosA = _FSin(azimuth, 1);
        const float sinE = _FSin(elevation, 0);
        const float cosE = _FSin(elevation, 1);
        vel = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(speed), _mm_setr_ps(cosE * cosA, sinE, cosE * sinA, sinE)), vel);
    }
    if (pState->field_68 != 0.0f) {
        const float speed = UnkP_RandAdd(&seed, pState->field_68, spread);
        vel = _mm_add_ps(vel, _mm_mul_ps(_mm_set1_ps(speed), _mm_loadu_ps(pState->field_30)));
    }
    // Radial term: computed here, applied after the transform (its length is lost to
    // the second normalisation; only the sign of the speed survives, squared).
    float radialSpeed = pState->field_6c;
    __m128 radial = _mm_setzero_ps();
    if (radialSpeed != 0.0f) {
        radialSpeed = UnkP_RandSub(&seed, pState->field_6c, spread);
        radial = _mm_mul_ps(_mm_set1_ps(radialSpeed), UnkV_NormalizeOr(p, UnkV_Dot3(p, p), _mm_setzero_ps()));
    }
    if (pState->field_70 != 0.0f) {
        const __m128 h = _mm_blend_ps(_mm_setzero_ps(), p, 0xd);
        const float speed = UnkP_RandSub(&seed, pState->field_70, spread);
        vel = _mm_add_ps(vel, _mm_mul_ps(_mm_set1_ps(speed), UnkV_NormalizeOr(h, UnkV_Dot3(h, h), _mm_setzero_ps())));
    }
    if (pState->field_74 != 0.0f) {
        const float speed = UnkP_RandAdd(&seed, pState->field_74, spread);
        vel = _mm_add_ps(vel, _mm_mul_ps(_mm_set1_ps(speed), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)));
    }
    if (pState->field_78 != 0.0f) {
        // Tangent cross(+y, p), (0, 0, 1) when p is on the axis.
        const float speed = UnkP_RandSub(&seed, pState->field_78, spread);
        const __m128 t0 = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(p, 0x09), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)),
                                     _mm_mul_ps(p, _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f)));
        const __m128 t = _mm_permute_ps(t0, 0x09);
        vel = _mm_add_ps(vel, _mm_mul_ps(_mm_set1_ps(speed),
                                         UnkV_NormalizeOr(t, UnkV_Dot3(t, t), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f))));
    }

    __m128 KM[4];
    UnkP_AffineMul(K, M, KM);
    __m128 ER[3];
    for (int i = 0; i < 3; ++i)
        ER[i] = UnkP_Xform3(E[i], R);

    const __m128 radialW = UnkP_Xform3(_mm_blend_ps(radial, _mm_setzero_ps(), 8), KM);
    const __m128 velL = _mm_add_ps(
        _mm_mul_ps(_mm_set1_ps(radialSpeed), UnkV_NormalizeOr(radialW, UnkV_Dot3(radialW, radialW), _mm_setzero_ps())),
        UnkP_Xform3(_mm_blend_ps(vel, _mm_setzero_ps(), 8), ER));
    const __m128 pos = _mm_add_ps(KM[3], UnkP_Xform3(p, KM));

    const __m128 F[4] = {_mm_loadu_ps(pMat), _mm_loadu_ps(pMat + 4), _mm_loadu_ps(pMat + 8), _mm_loadu_ps(pMat + 12)};
    _mm_storeu_ps(pPart->m_data, _mm_add_ps(UnkP_Xform3(pos, F), F[3]));
    _mm_storeu_ps(pPart->m_data + 4, UnkP_Xform3(_mm_blend_ps(velL, _mm_setzero_ps(), 8), F));

    const Unk_PartDef* pDef = (const Unk_PartDef*)pCtx->m_pDef;   // INFERRED (see sub_0b7be10)
    float* pLife = UnkP_Field(pPart, pDef->m_pLayout->m_lifespan);
    if (pLife != NULL) {
        const uint8_t lifeMode = UnkP_NodeByte(pNode, 0x11);
        if (lifeMode == 0)
            *pLife = -1.0f;
        else if (lifeMode == 1)
            *pLife = pState->field_44;
        else
            *pLife = pState->field_44 + UnkP_Rand(&seed) * pState->field_48;
    }
    *UnkP_PartSeed(pPart) = seed;
    return true;
}

// Trail data of a particle (Unk_PartDef::field_48 16-byte units after it, 0x40 bytes
// further when field_198 is 5), NULL when the definition's m_flags bit 20 is clear.
// INFERRED helper: RunParticleScript tests the flag, then the pointer (0xb7d9e4, 0xb7da60).
static inline const char* UnkP_TrailData(const Unk_PartDef* pDef, const Unk_Particle* pPart)
{
    if ((pDef->m_flags & 0x100000) == 0)
        return NULL;
    return (const char*)pPart + ((pDef->field_198 == 5 ? 4u : 0u) + pDef->field_48) * 16;
}

// Value of the four particles' curve 'pCurve' at u (one lane per particle, each its own
// parameter source); cosine curves (type 4) use sub_0b7ba70.  Inline in RunParticleScript.
static inline __m128 UnkP_EvalCurve4(const Unk_PartCurveEntry* pCurve, const Unk_PartCurveKey* pKeys,
                                     Unk_Particle* const* ppParts, __m128 u)
{
    float u4[4], r[4];
    _mm_storeu_ps(u4, u);
    for (int i = 0; i < 4; ++i)
        r[i] = UnkP_EvalCurve(pCurve, pKeys, (const float*)ppParts[i], u4[i]);
    return _mm_setr_ps(r[0], r[1], r[2], r[3]);
}

// (u clamped to [0, 1] with masks, as ops 14 and 15 of RunParticleScript.)
static inline __m128 UnkP_Clamp01(__m128 u)
{
    const __m128 one = _mm_set1_ps(1.0f);
    u = _mm_and_ps(u, _mm_cmplt_ps(_mm_setzero_ps(), u));
    const __m128 over = _mm_cmplt_ps(one, u);
    return _mm_or_ps(_mm_andnot_ps(over, u), _mm_and_ps(over, one));
}

// @func 0x00b7d9b0
// RunParticleScript [N] (__FUNCTION__ of the 'lifespanOffset >= 0' assert): the four-lane
// form of the field script sub_0b7e9f0, one lane per particle of ppParts.  Callers:
// BuildStateless (0xc5f902) and particle-update.cpp sub_0c4e950 (0xc4f168), with the
// code Unk_PartSystemDef::field_c8 + (word +0xa2) and the count at word +0xa6.
// Registers R[16] are vectors; sources are the particles' fields (op 0), the
// definition's float table (+0xd0) and the instance data (ops 10, 11), and constants
// (op 12): [0] the instance age, [1] arg7 (both / 300, splatted), [2] the particles' ages
// / 300, [3] 1 where the particle's m_flags bit 3 is set, [4] the word +6 of each
// particle's trail data (0 without), [5] 1, [6] [7] 0 and [8..10] the particles' x, y, z
// through the definition's space (+0x4c: 1 parent, 2 world locator, else identity).
// Op 1 stores a lane only where writeMask is non-zero.  Compare ops give masks (op 23)
// and op 22 selects bitwise.  The random seeds (particle word +6) are advanced
// locally and never written back.
// INFERRED: parameter order of writeMask (xmm0) among the integer arguments; frame is
// r9d and arg7 the stack word (both callers load them as one 64-bit field).
void RunParticleScript(Unk_Particle* const* ppParts, const uint32_t* pCode, uint32_t count, const Unk_PartDef* pDef,
                       Unk_ParticleInst* pInst, uint32_t frame, __m128i writeMask, uint32_t arg7)
{
    __m128i seeds = _mm_setr_epi32(*UnkP_PartSeed(ppParts[0]), *UnkP_PartSeed(ppParts[1]),
                                   *UnkP_PartSeed(ppParts[2]), *UnkP_PartSeed(ppParts[3]));
    __m128 trail = _mm_setzero_ps();
    const char* pTrail0 = UnkP_TrailData(pDef, ppParts[0]);
    if (pTrail0 != NULL) {
        trail = _mm_setr_ps((float)*(const uint16_t*)(pTrail0 + 6),
                            (float)*(const uint16_t*)(UnkP_TrailData(pDef, ppParts[1]) + 6),
                            (float)*(const uint16_t*)(UnkP_TrailData(pDef, ppParts[2]) + 6),
                            (float)*(const uint16_t*)(UnkP_TrailData(pDef, ppParts[3]) + 6));
    }
    const __m128i partFlags = _mm_setr_epi32(ppParts[0]->m_flags, ppParts[1]->m_flags, ppParts[2]->m_flags,
                                             ppParts[3]->m_flags);

    // Space rows S (row 3 the translation, w = 1).
    __m128 S[4];
    const uint8_t space = UnkP_DefOrientSpace(pDef);
    if (space == 1 || space == 2) {
        Locator loc;
        if (space == 1) {
            const Locator* pLoc =
                (pInst->m_flags & 0x800) != 0 ? UnkP_InstParentLoc(pInst) : pInst->m_frame.GetParentSpace();
            loc = *pLoc;
        } else if ((pInst->m_flags & 0x800) != 0) {
            loc = pInst->m_loc;
        } else {
            loc = pInst->m_frame.GetLocatorWs();
        }
        UnkP_QuatRows(loc.m_rot.m, S);
        S[3] = _mm_blend_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    } else {
        S[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        S[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        S[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        S[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    }
    __m128 P[4];
    for (int i = 0; i < 4; ++i)
        P[i] = _mm_add_ps(S[3], UnkP_Xform3(_mm_loadu_ps(ppParts[i]->m_data), S));

    const float* pSources[2];
    pSources[0] = *(const float* const*)((const char*)pDef + 0xd0);   // [V] +0xd0 float table
    pSources[1] = pInst->m_data;
    __m128 consts[11];
    consts[0] = _mm_set1_ps((float)(frame - UnkP_InstStartFrame(pInst)) / 300.0f);
    consts[1] = _mm_set1_ps((float)arg7 / 300.0f);
    const __m128 ages = _mm_setr_ps((float)(frame - ppParts[0]->m_birth) / 300.0f,
                                    (float)(frame - ppParts[1]->m_birth) / 300.0f,
                                    (float)(frame - ppParts[2]->m_birth) / 300.0f,
                                    (float)(frame - ppParts[3]->m_birth) / 300.0f);
    consts[2] = ages;
    const __m128i bit3 = _mm_set1_epi32(8);
    consts[3] = _mm_and_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(_mm_and_si128(partFlags, bit3), bit3)), _mm_set1_ps(1.0f));
    consts[4] = trail;
    consts[5] = _mm_set1_ps(1.0f);
    consts[6] = _mm_setzero_ps();
    consts[7] = _mm_setzero_ps();
    _MM_TRANSPOSE4_PS(P[0], P[1], P[2], P[3]);
    consts[8] = P[0];
    consts[9] = P[1];
    consts[10] = P[2];
    // UNRESOLVED: op 12 with a >= 11 reads past consts (pSources follows it in the frame).

    const int64_t lifespanOffset = (int32_t)pDef->m_pLayout->m_lifespan;
    RECON_ASSERT(lifespanOffset >= 0, "lifespanOffset >= 0",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/particle-eval.cpp",
                 "RunParticleScript", 0x364);
    if (count == 0)
        return;

    int store[4];
    _mm_storeu_si128((__m128i*)store, writeMask);
    const Unk_PartCurveTables* pTables = UnkP_CurveTables((const Unk_PartSystemDef*)pDef);   // INFERRED same object
    __m128 R[16];
    __m128 cmp[6];
    for (; count != 0; --count, ++pCode) {
        const uint8_t* pInsn = (const uint8_t*)pCode;
        const uint32_t d = pInsn[1];
        const uint32_t a = pInsn[2];
        const uint32_t c = pInsn[3] & 0xf;
        const uint32_t b = pInsn[3] >> 4;
        Unk_Particle* const p0 = ppParts[0];
        Unk_Particle* const p1 = ppParts[1];
        Unk_Particle* const p2 = ppParts[2];
        Unk_Particle* const p3 = ppParts[3];
        switch (pInsn[0]) {
        case 0:
            R[d] = _mm_setr_ps(p0->m_data[a], p1->m_data[a], p2->m_data[a], p3->m_data[a]);
            break;
        case 1: {
            float v[4];
            _mm_storeu_ps(v, R[a]);
            if (store[0] != 0)
                p0->m_data[d] = v[0];
            if (store[1] != 0)
                p1->m_data[d] = v[1];
            if (store[2] != 0)
                p2->m_data[d] = v[2];
            if (store[3] != 0)
                p3->m_data[d] = v[3];
            break;
        }
        case 2: {
            // Curve a + b at each particle's age over its lifespan.
            const __m128 life = _mm_setr_ps(p0->m_data[lifespanOffset], p1->m_data[lifespanOffset],
                                            p2->m_data[lifespanOffset], p3->m_data[lifespanOffset]);
            R[d] = UnkP_EvalCurve4(&pTables->m_pCurves[b + a], pTables->m_pKeys, ppParts, _mm_div_ps(ages, life));
            break;
        }
        case 3:
            break;
        case 4:
            R[d] = R[a];
            break;
        case 5:
            R[d] = _mm_add_ps(R[a], R[b]);
            break;
        case 6:
            R[d] = _mm_sub_ps(R[a], R[b]);
            break;
        case 7:
            R[d] = _mm_mul_ps(R[a], R[b]);
            break;
        case 8:
            R[d] = _mm_div_ps(R[a], R[b]);
            break;
        case 9: {
            // fmod by truncation; 0 where the fraction is >= 1 (out-of-range conversions).
            const __m128 q = _mm_div_ps(R[a], R[b]);
            const __m128 frac = _mm_sub_ps(q, _mm_cvtepi32_ps(_mm_cvttps_epi32(q)));
            R[d] = _mm_andnot_ps(_mm_cmple_ps(_mm_set1_ps(1.0f), frac), _mm_mul_ps(R[b], frac));
            break;
        }
        case 10:
            R[d] = _mm_set1_ps(pSources[0][a]);
            break;
        case 11:
            R[d] = _mm_set1_ps(pSources[b][a]);
            break;
        case 12:
            R[d] = consts[a];
            break;
        case 13: {
            // Random value between R[a] and R[b]; 16-bit linear congruential seeds per lane.
            const __m128 r = _mm_div_ps(_mm_cvtepi32_ps(seeds), _mm_set1_ps(65536.0f));
            seeds = _mm_add_epi32(_mm_mullo_epi32(seeds, _mm_set1_epi32(0x6255)), _mm_set1_epi32(0x3619));
            seeds = _mm_blend_epi16(seeds, _mm_setzero_si128(), 0xaa);
            R[d] = _mm_add_ps(R[a], _mm_mul_ps(r, _mm_sub_ps(R[b], R[a])));
            break;
        }
        case 14: {
            // Smoothstep of R[c] between R[a] and R[b].
            const __m128 u = UnkP_Clamp01(_mm_div_ps(_mm_sub_ps(R[c], R[a]), _mm_sub_ps(R[b], R[a])));
            R[d] = _mm_mul_ps(u, _mm_mul_ps(u, _mm_sub_ps(_mm_set1_ps(3.0f), _mm_add_ps(u, u))));
            break;
        }
        case 15:
            R[d] = UnkP_Clamp01(_mm_div_ps(_mm_sub_ps(R[c], R[a]), _mm_sub_ps(R[b], R[a])));
            break;
        case 16: {
            // R[c] clamped to [R[a], R[b]].
            const __m128 lo = UnkV_Select(_mm_cmplt_ps(R[a], R[c]), R[c], R[a]);
            R[d] = UnkV_Select(_mm_cmplt_ps(R[b], lo), R[b], lo);
            break;
        }
        case 17: {
            // Length of (R[a], R[b], R[c]) per lane.
            const __m128 n = _mm_add_ps(_mm_mul_ps(R[c], R[c]), _mm_add_ps(_mm_mul_ps(R[a], R[a]), _mm_mul_ps(R[b], R[b])));
            R[d] = UnkV_SafeSqrt(n);
            break;
        }
        case 18:
            // Sign.  The result is stored before R[a] is compared with 0, so with d == a
            // the zero case is lost (original behaviour).
            R[d] = UnkV_Select(_mm_cmplt_ps(_mm_setzero_ps(), R[a]), _mm_set1_ps(1.0f), _mm_set1_ps(-1.0f));
            R[d] = _mm_andnot_ps(_mm_cmpeq_ps(_mm_setzero_ps(), R[a]), R[d]);
            break;
        case 19:
        case 20: {
            // Sine (19) or cosine (20) per lane.  Both compute the sines and the cosines
            // of all lanes (a sine-and-cosine helper, INFERRED) and keep one set.
            float x[4], s[4], co[4];
            _mm_storeu_ps(x, R[a]);
            for (int i = 0; i < 4; ++i)
                s[i] = _FSin(x[i], 0);
            if (pInsn[0] == 19)
                R[d] = _mm_setr_ps(s[0], s[1], s[2], s[3]);
            for (int i = 0; i < 4; ++i)
                co[i] = _FSin(x[i], 1);
            if (pInsn[0] == 20)
                R[d] = _mm_setr_ps(co[0], co[1], co[2], co[3]);
            break;
        }
        case 21:
            R[d] = UnkV_Abs(R[a]);
            break;
        case 22:
            // Bitwise select: R[a] ? R[b] : R[c].
            R[d] = _mm_or_ps(_mm_and_ps(R[a], R[b]), _mm_andnot_ps(R[a], R[c]));
            break;
        case 23: {
            const __m128 x = R[b];
            const __m128 y = R[c];
            cmp[0] = _mm_cmplt_ps(x, y);
            cmp[1] = _mm_cmplt_ps(y, x);
            cmp[2] = _mm_cmple_ps(x, y);
            cmp[3] = _mm_cmple_ps(y, x);
            cmp[4] = _mm_cmpeq_ps(x, y);
            cmp[5] = _mm_xor_ps(cmp[4], _mm_castsi128_ps(_mm_set1_epi32(-1)));
            R[d] = cmp[a];
            break;
        }
        }
    }
}

// @func 0x00b7e9f0
// Scalar field script: 'count' 4-byte instructions {op, d, a, (b << 4) | c} over 16
// float registers R.  Sources: the state (as a float array), the definition's float
// table (+0xd0), the instance data and a constant set; ops 23 compare into a set of
// six results.  Unknown ops do nothing.
void sub_0b7e9f0(Unk_PartFieldState* pState, const uint32_t* pEntries, Unk_PartEvalCtx* pCtx, uint32_t count)
{
    float* pOut = (float*)pState;
    // INFERRED offsets (Unk_PartEvalCtx / Unk_PartSystemDef declare neither): +0x10
    // the instance, +0x20 the random seed, definition +0xd0 a float table.
    uint16_t seed = *(const uint16_t*)((const char*)pCtx + 0x20);
    const float* pTable = *(float* const*)((const char*)pCtx->m_pDef + 0xd0);
    const float* pSources[2];
    pSources[0] = pTable;
    pSources[1] = (*(Unk_ParticleInst* const*)((const char*)pCtx + 0x10))->m_data;
    // Constants: the two context times, 1 and zeros.  UNRESOLVED: [2]..[4] are never
    // written (an op 12 that names them reads stack garbage).
    float consts[11];
    consts[0] = UnkP_CtxTime(pCtx, 0);
    consts[1] = UnkP_CtxTime(pCtx, 4);
    consts[5] = 1.0f;
    consts[6] = 0.0f;
    consts[7] = 0.0f;
    consts[8] = 0.0f;
    consts[9] = 0.0f;
    consts[10] = 0.0f;
    float cmp[6];
    float R[16];

    for (; count != 0; --count, ++pEntries) {
        const uint8_t* pInsn = (const uint8_t*)pEntries;
        const uint32_t d = pInsn[1];
        const uint32_t a = pInsn[2];
        const uint32_t c = pInsn[3] & 0xf;
        const uint32_t b = pInsn[3] >> 4;
        switch (pInsn[0]) {
        case 0:
            R[d] = pOut[a];
            break;
        case 1:
            pOut[d] = R[a];
            break;
        case 2:
            break;
        case 3: {
            const Unk_PartCurveTables* pTables = UnkP_CurveTables(pCtx->m_pDef);
            R[d] = sub_0b7b110(&pTables->m_pSplines[a], pTables->m_pSplineRecs, UnkP_CtxTime(pCtx, 0));
            break;
        }
        case 4:
            R[d] = R[a];
            break;
        case 5:
            R[d] = R[a] + R[b];
            break;
        case 6:
            R[d] = R[a] - R[b];
            break;
        case 7:
            R[d] = R[a] * R[b];
            break;
        case 8:
            R[d] = R[a] / R[b];
            break;
        case 9:
            R[d] = fmodf(R[a], R[b]);
            break;
        case 10:
            R[d] = pTable[a];
            break;
        case 11:
            R[d] = pSources[b][a];
            break;
        case 12:
            R[d] = consts[a];
            break;
        case 13: {
            // Random value between R[a] and R[b] (16-bit linear congruential seed).
            const float r = (float)seed * (1.0f / 65536.0f);
            seed = (uint16_t)(seed * 0x6255 + 0x3619);
            R[d] = R[a] + r * (R[b] - R[a]);
            break;
        }
        case 14: {
            // Smoothstep of R[c] between R[a] and R[b].
            __m128 u = _mm_set1_ps((R[c] - R[a]) / (R[b] - R[a]));
            u = _mm_max_ps(_mm_min_ps(u, _mm_set1_ps(1.0f)), _mm_setzero_ps());
            const float x = _mm_cvtss_f32(u);
            R[d] = x * x * (x * -2.0f + 3.0f);
            break;
        }
        case 15: {
            __m128 u = _mm_set1_ps((R[c] - R[a]) / (R[b] - R[a]));
            u = _mm_max_ps(_mm_min_ps(u, _mm_set1_ps(1.0f)), _mm_setzero_ps());
            R[d] = _mm_cvtss_f32(u);
            break;
        }
        case 16:
            // R[c] clamped to [R[a], R[b]].
            R[d] = _mm_cvtss_f32(_mm_max_ps(_mm_min_ps(_mm_set1_ps(R[c]), _mm_set1_ps(R[b])), _mm_set1_ps(R[a])));
            break;
        case 17: {
            // Length of (R[a], R[b], R[c]).
            const __m128 v = _mm_setr_ps(R[a], R[b], R[c], 0.0f);
            R[d] = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v)));
            break;
        }
        case 18:
            R[d] = (float)((int)(R[a] > 0.0f) - (int)(0.0f > R[a]));
            break;
        case 19:
            R[d] = _FSin(R[a], 0);
            break;
        case 20:
            R[d] = _FSin(R[a], 1);
            break;
        case 21:
            R[d] = fabsf(R[a]);
            break;
        case 22:
            R[d] = R[R[a] == 0.0f ? c : b];
            break;
        case 23: {
            const float x = R[b];
            const float y = R[c];
            cmp[0] = x < y ? 1.0f : 0.0f;
            cmp[1] = y < x ? 1.0f : 0.0f;
            cmp[2] = x <= y ? 1.0f : 0.0f;
            cmp[3] = y <= x ? 1.0f : 0.0f;
            cmp[4] = x == y ? 1.0f : 0.0f;
            cmp[5] = x != y ? 1.0f : 0.0f;
            R[d] = cmp[a];
            break;
        }
        }
    }
}

// 0x1180a10: sign of a picked axis.
static const float kUnkP_AxisSign[2] = {1.0f, -1.0f};

// Axis picked by a selector byte of Unk_PartDef +0x1b8 / +0x1ba (jump tables 0x1180a18
// and 0x1180a4c, identical): 3..5 the rows of S, 6..8 the rows of P, 9..11 the unit x,
// y, z vectors, 12 v (w = its y), 13 / 14 the operand vectors, 15 w; any other value
// S row 2.  Inline twice in 0xb7eec0.
static inline __m128 UnkP_PickAxis(uint32_t sel, const __m128* S, const __m128* P, __m128 v, __m128 v1, __m128 v2,
                                   __m128 w)
{
    switch (sel) {
    case 3:
        return S[0];
    case 4:
        return S[1];
    case 6:
        return P[0];
    case 7:
        return P[1];
    case 8:
        return P[2];
    case 9:
        return _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    case 10:
        return _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    case 11:
        return _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    case 12:
        return _mm_permute_ps(v, 0x64);
    case 13:
        return v1;
    case 14:
        return v2;
    case 15:
        return w;
    default:
        return S[2];
    }
}

// @func 0x00b7eec0
// Locator for a particle: position 'pos' and the rotation sub_0c6e230 builds from two
// axes picked by the definition's selectors (Unk_PartDef::field_1b8 the direction,
// field_1ba the up vector; field_1b9 / field_1bb bit 1 negate them, field_1b9 bit 0 is
// keepA).  The axes come from S, the rotation of the definition's space (+0x4c: 1 the
// parent space, 2 the instance's world locator, else identity), P, the parent-space
// rotation, the arguments v and w, and two vectors S * (a, b, c) whose a, b, c are
// operands 14.. of the definition's operand table, evaluated at the particle's age
// (t0, seconds at 300 frames per second INFERRED) and its age over its lifespan (t1).
// Called three times by sub_08c8630 (gamelib particle.cpp); the three vectors are
// passed by value (copies, by invisible reference).
Locator sub_0b7eec0(const Unk_PartDef* pDef, Unk_ParticleInst* pInst, const Unk_Particle* pPart, Unk_Vec4 pos,
                    Unk_Vec4 v, Unk_Vec4 w)
{
    __m128 S[3];
    const uint8_t space = UnkP_DefOrientSpace(pDef);
    if (space == 1) {
        const Locator* pLoc =
            (pInst->m_flags & 0x800) != 0 ? UnkP_InstParentLoc(pInst) : pInst->m_frame.GetParentSpace();
        UnkP_QuatRows(pLoc->m_rot.m, S);
    } else if (space == 2) {
        Locator loc;
        if ((pInst->m_flags & 0x800) != 0)
            loc = pInst->m_loc;
        else
            loc = pInst->m_frame.GetLocatorWs();
        UnkP_QuatRows(loc.m_rot.m, S);
    } else {
        S[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        S[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        S[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    }

    __m128 P[3];
    const Locator* pParent =
        (pInst->m_flags & 0x800) != 0 ? UnkP_InstParentLoc(pInst) : pInst->m_frame.GetParentSpace();
    UnkP_QuatRows(pParent->m_rot.m, P);

    // The lifespan field is read even when no operand is evaluated.
    const uint32_t age = (uint32_t)UnkP_InstFrameWord(pInst) - pPart->m_birth;
    const float t0 = (float)age / 300.0f;
    const float t1 = t0 / ((const float*)pPart->m_data)[pDef->m_pLayout->m_lifespan];
    const Unk_PartEvalOperand* pOps = UnkP_DefOperands(pDef);
    // INFERRED: sub_0b7bd50's definition is this object (it reads the curve tables at +0xa8).
    const Unk_PartSystemDef* pEvalDef = (const Unk_PartSystemDef*)pDef;
    const float* pParams = (const float*)pPart;

    // The two operand vectors are (x, y, z, y); defaults (0, 0, 1, 0) and (0, 1, 0, 1).
    uint32_t op = 14;
    __m128 v1 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    __m128 v2 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f);
    if ((UnkP_DefOrientFlags(pDef) & 1) != 0) {
        const float a = sub_0b7bd50(pEvalDef, &pOps[14], pParams, t0, t1);
        const float b = sub_0b7bd50(pEvalDef, &pOps[15], pParams, t0, t1);
        const float c = sub_0b7bd50(pEvalDef, &pOps[16], pParams, t0, t1);
        const __m128 r = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(c), S[2]),
                                    _mm_add_ps(_mm_mul_ps(S[0], _mm_set1_ps(a)), _mm_mul_ps(_mm_set1_ps(b), S[1])));
        v1 = _mm_permute_ps(r, 0x64);
        op = 17;
    }
    if ((UnkP_DefOrientFlags(pDef) & 2) != 0) {
        const float a = sub_0b7bd50(pEvalDef, &pOps[op], pParams, t0, t1);
        const float b = sub_0b7bd50(pEvalDef, &pOps[op + 1], pParams, t0, t1);
        const float c = sub_0b7bd50(pEvalDef, &pOps[op + 2], pParams, t0, t1);
        const __m128 r = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(c), S[2]),
                                    _mm_add_ps(_mm_mul_ps(S[0], _mm_set1_ps(a)), _mm_mul_ps(_mm_set1_ps(b), S[1])));
        v2 = _mm_permute_ps(r, 0x64);
    }

    const __m128 dir = _mm_mul_ps(UnkP_PickAxis(pDef->field_1b8, S, P, v.m, v1, v2, w.m),
                                  _mm_set1_ps(kUnkP_AxisSign[(pDef->field_1b9 >> 1) & 1]));
    const __m128 up = _mm_mul_ps(UnkP_PickAxis(pDef->field_1ba, S, P, v.m, v1, v2, w.m),
                                 _mm_set1_ps(kUnkP_AxisSign[(pDef->field_1bb >> 1) & 1]));
    const Unk_Vec4 rot = sub_0c6e230(Unk_Vec4(dir), Unk_Vec4(up), (pDef->field_1b9 & 1) != 0);
    return Locator(pos.m, rot.m);
}

// @func 0x00b7f580
// Static initialiser of the TU: the curve range limits 2^63 and 2^64.  INFERRED form:
// the original initialiser expression is UNRESOLVED (plain constant initialisers fold
// to data; the image stores the values at run time).
void sub_0b7f580(void)
{
    g_1a75a70 = 9223372036854775808.0f;
    g_1a75a74 = 18446744073709551616.0f;
}
