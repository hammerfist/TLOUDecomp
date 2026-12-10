// Reconstruction of shared/src/ndlib/render/lighting/light-rendering-win.cpp (TU 1303,
// 0xb12420..0xb1d0f2, 23 functions; the small helpers are reconstructed here) by render-1.
// Path from the TU's unique __FILE__ string (asserts in DeferredRuntimeLightRendering).
//
// Deferred runtime lights: screen-space light culling, light-type dispatch and the angle-range
// helpers used to bound spot lights.  Most helpers here have no callers (dead code kept by the
// compiler).  The angle-range functions keep an interval [min, max] of angles and treat a gap
// of more than pi as a wrap-around (they shift one end by 2 pi).
//
// Not reconstructed (claims released): 0xb12a70, 0xb12f10, 0xb134f0, 0xb13740, 0xb13ef0,
// 0xb159a0, 0xb16090, 0xb17160 and the 22.7 KB DeferredRuntimeLightRendering body 0xb17810.
// Also released: 0xb12850 (angle range of a closed polygon of angles, the vector form of
// 0xb17710 per edge; leaves its outputs uninitialised when the count is 0) and 0xb129d0.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/render.h"
#include "unk/ndlib-fx.h"   // g_1a75f30, sub_0b436b0, sub_0b437d0, sub_0b90ea0

// @func 0x00b12420 sym=_ZL11sub_0b12420PcmPKcz
// @func 0x00b124e0 sym=_ZL11sub_0b124e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b12420, sub_0b124e0)

// @func 0x00b12600
// Clears a 32-bit word; no references.  INFERRED: the one-time setup flag of 0xb12620.
void sub_0b12600(int32_t* p)
{
    *p = 0;
}

// @func 0x00b12610
// As 0xb12600 (a separate copy; no references).
void sub_0b12610(int32_t* p)
{
    *p = 0;
}

// @func 0x00b12620
// One-time GPU state set-up guarded by *pDone: depth-stencil, rasterizer and blend states from
// the render-state block, samplers (0xa869f0), render-target set 0x39 and a full-screen quad
// pass 0xa4.  No references.
void sub_0b12620(int32_t* pDone, Unk_GfxContext* pCtx)
{
    if (*pDone != 0)
        return;
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0a869f0(pCtx);
    sub_0abd6e0(g_17a1290, pCtx, 0x39, NULL, NULL, NULL);
    sub_0b90ea0(g_1a79368, pCtx, 0xa4, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    *pDone = 1;
}

// @func 0x00b126e0
// Pointer at g_17a1290 + 0x8a0 (render-target table).  No references.
void* sub_0b126e0(void)
{
    return *(void**)(g_17a1290 + 0x8a0);
}

// @func 0x00b126f0
// True when the sign bits of p[3], p[7], v.x and v.y are all set (SIMD mask values tested
// lane by lane).  No references.  INFERRED: p is two vectors.
bool sub_0b126f0(const float* p, const Unk_Vec4& v)
{
    if (!_mm_movemask_ps(_mm_broadcast_ss(&p[3])))
        return false;
    if (!_mm_movemask_ps(_mm_broadcast_ss(&p[7])))
        return false;
    __m128 m = v.m;
    if (!_mm_movemask_ps(_mm_permute_ps(m, 0x00)))
        return false;
    return _mm_movemask_ps(_mm_permute_ps(m, 0x55)) != 0;
}

// @func 0x00b12740
// Angle about the plane normal: acos(plane . normalize(b x a)), replaced by 2 pi - angle when
// a is behind the plane (plane . a + plane.w negative).  Splatted.  No references.
Unk_Vec4 sub_0b12740(Unk_Vec4 a, Unk_Vec4 b, Unk_Vec4 plane)
{
    __m128 va = a.m;
    __m128 vb = b.m;
    __m128 c = _mm_sub_ps(_mm_mul_ps(vb, _mm_permute_ps(va, 9)), _mm_mul_ps(_mm_permute_ps(vb, 9), va));
    c = _mm_blend_ps(c, _mm_setzero_ps(), 8);
    c = _mm_permute_ps(c, 0xc9);
    __m128 len2 = UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(c, c)));
    __m128 n = _mm_blend_ps(_mm_mul_ps(c, UnkV_RsqrtNR(len2)), _mm_setzero_ps(), 8);
    __m128 p = plane.m;
    __m128 angle = _mm_set1_ps(acosf(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(p, n)))));
    __m128 side = _mm_add_ps(UnkV_Splat3(p), UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(p, va))));
    if (_mm_movemask_ps(side))
        angle = _mm_sub_ps(_mm_set1_ps(6.2831855f), angle);
    return Unk_Vec4(angle);
}

// x86 vminss / vmaxss operand order (the second operand wins ties and NaNs).
#define LRW_MIN(a, b) ((a) < (b) ? (a) : (b))
#define LRW_MAX(a, b) ((a) > (b) ? (a) : (b))

// @func 0x00b13360
// Sets the light-culling constants (0x40 bytes) in constant buffer slot 1: the given value, tile
// counts for 8x8, 64x64 and 64x32 tiles of the render size (g_17a1290 +0x1a6 / +0x1a8, at
// least 1), (2 / f244, 2 * f240 / f244) of render camera 0 and the size as floats.  No
// references.  Roles INFERRED.
void sub_0b13360(Unk_GfxContext* pCtx, uint32_t value)
{
    uint32_t w = *(const uint16_t*)(g_17a1290 + 0x1a6);
    uint32_t h = *(const uint16_t*)(g_17a1290 + 0x1a8);
    if (w == 0)
        w = 1;
    if (h == 0)
        h = 1;
    const uint8_t* pCam = (const uint8_t*)sub_0aa82a0(0);
    void* pGpu = NULL;
    void* alloc = *(void**)(g_1a75f30 + 0x618);
    uint32_t* cb = (uint32_t*)sub_0b436b0(&alloc, 0x40, &pGpu);
    cb[0] = value;
    cb[1] = ((h + 0x1f) >> 5) * ((w + 0x3f) >> 6);
    cb[2] = 0;
    cb[3] = 0;
    cb[4] = (w + 7) >> 3;
    cb[5] = (h + 7) >> 3;
    cb[6] = (w + 0x3f) >> 6;
    cb[7] = (h + 0x3f) >> 6;
    float q = 2.0f / *(const float*)(pCam + 0x244);
    _mm_storeu_ps((float*)(cb + 8), _mm_setr_ps(q, q * *(const float*)(pCam + 0x240), 0.0f, 0.0f));
    _mm_storeu_ps((float*)(cb + 12), _mm_setr_ps((float)(int32_t)w, (float)(int32_t)h, 0.0f, 0.0f));
    void* alloc2 = *(void**)(g_1a75f30 + 0x618);
    sub_0b437d0(&alloc2, pCtx, cb, 0x40);
    sub_0b31df0(pCtx, 1, 1, &pGpu);
}

// @func 0x00b17660
// Interval from two angles: [lo, hi], or [hi, lo + 2 pi] when they are more than pi apart.
void sub_0b17660(float* pMin, float* pMax, float a, float b)
{
    float lo = LRW_MIN(a, b);
    float hi = LRW_MAX(a, b);
    if (fabsf(hi - lo) > 3.1415927f) {
        *pMax = lo + 6.2831855f;
        *pMin = hi;
    } else {
        *pMax = hi;
        *pMin = lo;
    }
}

// @func 0x00b176b0
// Extends the interval by angle x, wrapping by 2 pi when the gap exceeds pi.
void sub_0b176b0(float* pMin, float* pMax, float x)
{
    float mx = *pMax;
    float mn = *pMin;
    if (x > mx) {
        if (x - mn > 3.1415927f)
            *pMin = LRW_MIN(mn, x + -6.2831855f);
        else
            *pMax = x;
    } else if (mn > x) {
        if (mx - x > 3.1415927f)
            *pMax = LRW_MAX(mx, x + 6.2831855f);
        else
            *pMin = x;
    }
}

// @func 0x00b17710
// Interval of 'count' angles: 0xb17660 on the first two, then 0xb176b0 on the rest (both
// inlined).  Reads two angles even when count < 2.
void sub_0b17710(float* pMin, float* pMax, uint32_t count, const float* pAngles)
{
    sub_0b17660(pMin, pMax, pAngles[0], pAngles[1]);
    for (uint32_t i = 2; i < count; i++)
        sub_0b176b0(pMin, pMax, pAngles[i]);
}
