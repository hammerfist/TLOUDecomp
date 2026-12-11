// Reconstruction of shared/src/ndlib/render/lighting/light-rendering-win.cpp (TU 1303,
// 0xb12420..0xb1d0f2, 23 functions; 22 reconstructed here) by render-1; 0xb13ef0 by render-46.
// Path from the TU's unique __FILE__ string (asserts in DeferredRuntimeLightRendering).
//
// Deferred runtime lights: screen-space light culling, light-type dispatch and the angle-range
// helpers used to bound spot lights.  Most helpers here have no callers (dead code kept by the
// compiler).  The angle-range functions keep an interval [min, max] of angles and treat a gap
// of more than pi as a wrap-around (they shift one end by 2 pi).
//
// render-46 added 0xb13ef0 (6.8 KB, one deferred light: shadow and per-type constants, the
// stencil and lighting draws, the spot debug print; asserts 'ScreenSpaceLightsCulling').
// Not reconstructed: the 22.7 KB DeferredRuntimeLightRendering body 0xb17810.
// render-49 survey of 0xb17810 (released; 4142 instructions, 276 blocks, 171 calls, frame 0x960):
//   Args: rdi gfx context; rsi object whose sub_0abb420() is the light set L and whose +0x10 has
//   gate bytes +0x215 and float +0x2dc; rcx saved, unused in the paths read; r9 record with a count
//   +0xb0; stack arg [rbp+0x10] record with +0xe8 (debug light-index filters +0x1e8 / +0x1f0,
//   0xffffffff = all), +0x170, +0x8c.  rdx and r8 are not read.  Early out unless
//   g_181a770 +0x217, g_1526120 +0x54 == 0 and the +0x215 byte.  0x480 bytes of 32-entry stack
//   tables are zeroed.
//   b17a10..b1b559: three passes p = 0..2 (p 0: sub_0b30860; p 2: sub_0abd6e0(g_17a1290, ctx, 0..)
//     and, after the pass, sub_0b309c0 for each g_17a1290 +0x4858 entry; p 1: sub_0b30870 after).
//     Loop A b17b00..b1959a over L +0x420[i] (count L +0x00; skip light +0x78 <= 0; at most 32):
//       pass 0 path b17baf..b1900f: light position +0x20 / direction +0xf0 through the 4x4 at
//       sub_0abb180() +0x40, spot cone from _FSin / acosf (+0x58, +0x74), the angle-range logic of
//       0xb17660 / 0xb176b0 inlined (loop b182d0..b184be), sub_0aaa4a0, constants via
//       sub_0b436b0 / sub_0b437d0 into g_1a75f30, draw b19108..b19577; other passes from b1900f.
//     Loop B b19690..b1b4c8 over L +0x428[i] (count L +0x78c; only when g_181a770 +0x21b is clear
//       and r9 +0xb0 != 0): angle range inlined again (b195fb..b19689, loops b19ea0 / b1a0c0),
//       sub_0cd0c90 loop b1aa70..b1ad52, draw b1af4b..b1b48a.
//   b1b55f..b1d0e3: composite (g_181a770 +0x21b set, +0x2dc > 0, r9 +0xb0 != 0): loops
//     b1b8f0..b1ba18 and b1c180..b1c461; guarded local static 0x1959d50 (frame of g_179fe00
//     +0x1488) adding +0x310 to g_1526298; full-screen passes sub_0b90ea0(g_1a79368, ctx, 0x2a /
//     0x2b / 0x29 / 0); a loop over target sets 0x4e..0x51 (table stride 0x58) with 1 / (size x k)
//     texel constants; sub_0abdd50(g_17a1290, ctx, 0x74) when g_181db24 +0x3e.
//   Blocking: the size (one @func, so all or nothing), about 40 stack slots live across phases, and
//   undeclared record types (L's +0x420 / +0x428 / +0x78c, the stack argument, the r9 record).
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/render.h"
#include "unk/ndlib-fx.h"   // g_1a75f30, sub_0b436b0, sub_0b437d0, sub_0b90ea0
#include "unk/assert.h"     // RECON_ASSERTF (render-46)
#include "unk/startup.h"    // g_1524a70, sub_0c84610
#include "unk/msg.h"        // sub_0c84640 PrintToActiveMsgOutput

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
    sub_0abd6e0(g_17a1290, pCtx, 0x39, 0, 0, false);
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

// Interval of one edge of 0xb12850: [lo, hi], or [max - 2 pi, min] when the two angles are more
// than pi apart.  Only lane x is used; the original computes all four lanes [V 0xb128b2].
static inline void Lrw_EdgeRange(float a, float b, float* pLo, float* pHi)
{
    if (3.1415927f > fabsf(b - a)) {
        *pLo = LRW_MIN(a, b);
        *pHi = LRW_MAX(a, b);
    } else {
        *pLo = LRW_MAX(a, b) + -6.2831855f;
        *pHi = LRW_MIN(a, b);
    }
}

// @func 0x00b12850
// Angle range of a closed polygon of 'count' angles (lane x of each vector): the union of its
// edge ranges, wrapping by 2 pi when the union would span more than pi.  Both results are
// broadcast to all lanes.  No references.
// Original bug, kept: with count == 0 the outputs are never set and whatever xmm3 / xmm4 hold is
// stored [V 0xb12856 -> 0xb129b3]; here the locals are left uninitialised the same way.
void sub_0b12850(uint32_t count, const __m128* pAngles, __m128* pMin, __m128* pMax)
{
    float mn;
    float mx;
    if (count != 0) {
        Lrw_EdgeRange(_mm_cvtss_f32(pAngles[0]), _mm_cvtss_f32(pAngles[count - 1 == 0 ? 0 : 1]), &mn, &mx);
        for (uint32_t i = 1; i < count; i++) {
            float lo;
            float hi;
            Lrw_EdgeRange(_mm_cvtss_f32(pAngles[i]), _mm_cvtss_f32(pAngles[(i + 1) % count]), &lo, &hi);
            float newMax = LRW_MAX(mx, hi);
            float newMin = LRW_MIN(mn, lo);
            if (!(3.1415927f > newMax - newMin)) {
                if (mx > hi) {
                    newMin = LRW_MIN(mn + -6.2831855f, lo);
                    newMax = LRW_MAX(mx + -6.2831855f, hi);
                } else {
                    newMin = LRW_MIN(mn, lo + -6.2831855f);
                    newMax = LRW_MAX(mx, hi + -6.2831855f);
                }
            }
            mx = newMax;
            mn = newMin;
        }
    }
    *pMin = _mm_set1_ps(mn);
    *pMax = _mm_set1_ps(mx);
}

// @func 0x00b129d0
// Light falloff constants for a distance d: one polynomial coefficient picked by 'mode'
// (1: c1, 2: c2, 3: c3, each divided by 'div'; anything else: none) is written as
// (c, b, 1 / (1 - r), -r / (1 - r)) with r = 1 / (1 + d (c + d (b + d a))), where a / b / c are
// the cubic / quadratic / linear terms; the cubic term is also stored to *pCubic.  Mode 0 returns
// (0, 0, 0, 1) and leaves *pCubic alone.  No references; roles INFERRED.
// The 16-byte result is returned through rdi [V 0xb12a5f]; written here as an out pointer.
__m128* sub_0b129d0(__m128* pOut, float* pCubic, uint32_t mode, float d, float div, float c1, float c2, float c3)
{
    float a = 0.0f;   // cubic
    float b = 0.0f;   // quadratic
    float c = 0.0f;   // linear
    switch (mode) {
    case 0:
        *pOut = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        return pOut;
    case 1:
        c = c1 / div;
        break;
    case 2:
        b = c2 / div;
        break;
    case 3:
        a = c3 / div;
        break;
    default:
        break;
    }
    *pCubic = a;
    const float r = 1.0f / ((c + (b + a * d) * d) * d + 1.0f);
    const float k = 1.0f / (1.0f - r);
    *pOut = _mm_setr_ps(c, b, k, -(r * k));
    return pOut;
}

// Render-target set for the shadow maps of kind-1 lights: by the larger of the view's setting
// (+0x784) and the frame's (+0x868); signed compares as in the image [V 0xb12ff7..0xb1301e].
static inline uint32_t Lrw_Kind1TargetSet(const uint8_t* pObj, const uint8_t* pFrame)
{
    uint32_t a = *(const uint32_t*)(pObj + 0x784);
    const uint32_t b = *(const uint32_t*)(pFrame + 0x868);
    if (a < b)
        a = b;
    const int32_t v = (int32_t)a;
    if (v < 2)
        return 0x3d;
    if (v == 2)
        return 0x3e;
    if (v < 5)
        return 0x3f;
    return 0x40 | (v > 8 ? 1u : 0u);
}

// Render-target set for kind-2 lights (6 slices each): by the view's setting at +0x788.
static inline uint32_t Lrw_Kind2TargetSet(const uint8_t* pObj)
{
    return *(const uint32_t*)(pObj + 0x788) < 3 ? 0x42 : 0x43;
}

static inline Unk_RtDepthTarget* Lrw_TargetSet(uint32_t set)
{
    return *(Unk_RtDepthTarget**)(g_17a1290 + 0x4898 + set * 0x50);
}

// Reciprocal as the original computes it: vrcpps and one Newton step [V 0xb135b1..0xb135c5].
static inline float Lrw_Recip(float x)
{
    const float r0 = _mm_cvtss_f32(_mm_rcp_ps(_mm_set1_ps(x)));
    return r0 + r0 * (0.0f - (x * r0 + -1.0f));
}

// @func 0x00b12a70
// Per-light constant block (0xd0 bytes, allocator g_1a75f30 +0x6a0), bound as pixel-shader
// constant buffer 2.  Camera part as in 0xb134f0 (projection scale / offset terms, row 2 / row 3
// z of the projection, first three columns of the matrix at +0x00), then light data by the
// 3-bit kind at bits 4..6 of +0x60 (roles INFERRED: 1 spot, 2 point):
//   +0x50 the light's first 16 bytes;
//   kind 1: columns 0, 1 and 3 of the matrix at *(+0xc8); (+0x80, +0x84, +0x54, f / (f - n));
//           (byte +0x62, k * a, k * b, 1) with n = +0xc0, f = +0xc4, k = -(f - n) / (f n) and
//           a / b from +0x88 / +0x8c, or from the view settings +0x340 / +0x344 when +0x88 is 0;
//           (1 / f - 1 / n, 1 / n, 0, 0);
//   kind 2: (+0x80, +0x84, +0x54, 0); (byte +0x62, +0xb0, +0xb4, 1);
//   any non-zero kind: +0xc0 from the scale +0x0c, +0x94 / +0x98 / +0x9c / +0xa0 and 'flag'; the
//   'bits' argument goes raw into its w lane when 'flag' is false.
// Rows a kind does not write keep whatever the allocator returned.  No references; roles INFERRED.
void sub_0b12a70(Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView, const uint8_t* pLight,
                 uint32_t bits, bool flag)
{
    const uint8_t* settings = (const uint8_t*)pView->m_10;
    const float* cam = (const float*)sub_0abb180(pView);
    const float r00 = Lrw_Recip(cam[0x80 / 4]);
    const float r11 = Lrw_Recip(cam[0x94 / 4]);
    const float o0 = cam[0xa0 / 4] * r00;
    const float o1 = cam[0xa4 / 4] * r11;
    void* pGpu = NULL;
    void* alloc = *(void**)(g_1a75f30 + 0x6a0);
    float* cb = (float*)sub_0b436b0(&alloc, 0xd0, &pGpu);
    _mm_storeu_ps(cb + 0x14, _mm_loadu_ps((const float*)pLight));
    cb[4] = cam[0xa8 / 4];
    cb[5] = cam[0xb8 / 4];
    cb[6] = 0.0f;
    cb[7] = 0.0f;
    cb[0] = r00 + r00;
    cb[1] = r11 * -2.0f;
    cb[2] = -r00 - o0;
    cb[3] = r11 - o1;
    for (int col = 0; col < 3; col++)
        for (int row = 0; row < 4; row++)
            cb[8 + col * 4 + row] = cam[row * 4 + col];

    const float* f = (const float*)pLight;
    const float scale = f[0x0c / 4];
    const float s94 = scale * f[0x94 / 4];
    const float s98 = scale * f[0x98 / 4];
    const float f9c = f[0x9c / 4];
    const float fa0 = f[0xa0 / 4];
    const uint32_t kind = (*(const uint32_t*)(pLight + 0x60) >> 4) & 7;
    const float index = (float)(int32_t)pLight[0x62];
    if (kind == 2) {
        cb[0x28] = index;
        cb[0x29] = f[0xb0 / 4];
        cb[0x2a] = f[0xb4 / 4];
        cb[0x2b] = 1.0f;
        cb[0x24] = f[0x80 / 4];
        cb[0x25] = f[0x84 / 4];
        cb[0x26] = f[0x54 / 4];
        cb[0x27] = 0.0f;
    } else if (kind == 1) {
        const float fFar = f[0xc4 / 4];
        const float fNear = f[0xc0 / 4];
        const float a88 = f[0x88 / 4];
        const float range = fFar - fNear;
        const float zScale = fFar / range;
        const float k = -range / (fFar * fNear);
        float a;
        const float* pB;
        if (a88 == 0.0f) {
            a = *(const float*)(settings + 0x340);
            pB = (const float*)(settings + 0x344);
        } else {
            a = a88;
            pB = f + 0x8c / 4;
        }
        cb[0x28] = index;
        cb[0x29] = k * a;
        cb[0x2a] = k * *pB;
        cb[0x2b] = 1.0f;
        const float* m = *(const float* const*)(pLight + 0xc8);
        for (int row = 0; row < 4; row++) {
            cb[0x18 + row] = m[row * 4 + 0];
            cb[0x1c + row] = m[row * 4 + 1];
            cb[0x20 + row] = m[row * 4 + 3];
        }
        const float invNear = 1.0f / fNear;
        cb[0x24] = f[0x80 / 4];
        cb[0x25] = f[0x84 / 4];
        cb[0x26] = f[0x54 / 4];
        cb[0x27] = zScale;
        cb[0x2c] = 1.0f / fFar - invNear;
        cb[0x2d] = invNear;
        cb[0x2e] = 0.0f;
        cb[0x2f] = 0.0f;
    }
    const uint32_t kind2 = (*(const uint16_t*)(pLight + 0x60) >> 4) & 7;
    if (kind2 != 0) {
        if (flag) {
            const float d = s98 - s94;
            const float q = f9c / fa0;
            cb[0x30] = 1.0f / d;
            cb[0x31] = -s94 / d;
            cb[0x32] = 1.0f - q;
            cb[0x33] = q;
        } else {
            const uint32_t n = *(const uint32_t*)(g_17a1290 + 0x7a4c);
            const float div = kind2 == 1 ? (float)(uint64_t)n : 512.0f;
            cb[0x30] = fa0 / div;
            cb[0x31] = 0.0f;
            cb[0x32] = 0.0f;
            ((uint32_t*)cb)[0x33] = bits;
        }
    }
    void* alloc2 = *(void**)(g_1a75f30 + 0x6a0);
    sub_0b437d0(&alloc2, pCtx, cb, 0xd0);
    void* pBuf = pGpu;
    SetPsConstantBuffers(pCtx, 2, 1, &pBuf);
}

// @func 0x00b12f10
// Shadow-map preparation (caller DoLightCullingAndLocalShadowResolve).  Counts the lights of
// sub_0abb420's list (+0x00 count, +0x420 pointer table) by the 3-bit kind at bits 4..6 of
// +0x60: kind 1 lights get one slice each, kind 2 lights six (roles INFERRED: spot / point).
// With g_181a770 +0x42c set, each slice is bound (0xabd6e0) and cleared (0xabcb20), then every
// used surface range is passed to 0xb30a70; otherwise each slice is bound and a full-screen quad
// (g_1a79368, technique 0x67) is drawn with the states g_179fb98 m_1a0[3] / m_108[3] / m_130[7].
// Either way it ends with 0xb311e0(pCtx, 0).  Nothing happens when no light has kind 1 or 2.
void sub_0b12f10(Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, const void* pFrame)
{
    const uint8_t* obj = (const uint8_t*)sub_0abb420(pView);
    const uint8_t* frame = (const uint8_t*)pFrame;
    const uint32_t count = *(const uint32_t*)obj;
    if (count == 0)
        return;
    const uint8_t* const* table = *(const uint8_t* const* const*)(obj + 0x420);
    uint32_t nKind1 = 0;
    uint32_t nKind2 = 0;
    uint32_t n = 0;
    for (uint32_t i = 0; i != count; i++) {
        const uint32_t kind = (*(const uint16_t*)(table[(int32_t)i] + 0x60) >> 4) & 7;
        if (kind == 2) {
            nKind2++;
            n++;
        } else if (kind == 1) {
            nKind1++;
            n++;
        }
    }
    if (n == 0)
        return;
    if (g_181a770[0x42c] != 0) {
        for (uint32_t i = 0; i != nKind1; i++) {
            const uint32_t set = Lrw_Kind1TargetSet(obj, frame);
            sub_0abd6e0(g_17a1290, pCtx, set, i, 0, false);
            sub_0abcb20(Lrw_TargetSet(set), pCtx, i, 0);
        }
        const uint32_t nSlices2 = nKind2 * 6;
        for (uint32_t i = 0; i != nSlices2; i++) {
            const uint32_t set = Lrw_Kind2TargetSet(obj);
            sub_0abd6e0(g_17a1290, pCtx, set, i, 0, false);
            sub_0abcb20(Lrw_TargetSet(set), pCtx, i, 0);
        }
        if (nKind1 != 0)
            sub_0b30a70(pCtx, Lrw_TargetSet(Lrw_Kind1TargetSet(obj, frame))->m_surfaces, 0, nKind1, false);
        if (nKind2 != 0)
            sub_0b30a70(pCtx, Lrw_TargetSet(Lrw_Kind2TargetSet(obj))->m_surfaces, 0, nSlices2, false);
    } else {
        sub_0b311e0(pCtx, 0);
        sub_0b4b920(pCtx, g_179fb98.m_1a0[3], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[3]);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        for (uint32_t i = 0; i != nKind1; i++) {
            sub_0abd6e0(g_17a1290, pCtx, Lrw_Kind1TargetSet(obj, frame), i, 0, false);
            sub_0b91110(g_1a79368, pCtx, 0x67, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
        }
        const uint32_t nSlices2 = nKind2 * 6;
        for (uint32_t i = 0; i != nSlices2; i++) {
            sub_0abd6e0(g_17a1290, pCtx, Lrw_Kind2TargetSet(obj), i, 0, false);
            sub_0b91110(g_1a79368, pCtx, 0x67, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
        }
    }
    sub_0b311e0(pCtx, 0);
}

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

// @func 0x00b134f0
// Fills a 0x70-byte constant block (allocator g_1a75f30 +0x578) for the camera of pView and sends
// it to pCtx; returns its GPU address.  Rows: (w, h, 1 / w, 1 / h) of the render size
// (g_17a1290 +0x1a6 / +0x1a8, 1.0 when zero); (position xyz, pView->m_10 +0x150); (projection
// row 2 z, row 3 z, 0, 0); projection-derived scale / offset terms (2 / p00, -2 / p11,
// -1 / p00 - p20 / p00, 1 / p11 - p21 / p11); then the first three columns of the matrix at +0x00.
// No references; roles INFERRED.
// The constant 0x1174e70 blended into the position's w lane is overwritten [V 0xb13634..0xb13651].
void* sub_0b134f0(Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView)
{
    const float* cam = (const float*)sub_0abb180(pView);
    const float p00 = cam[0x80 / 4];
    const float p11 = cam[0x94 / 4];
    const float p20 = cam[0xa0 / 4];
    const float p21 = cam[0xa4 / 4];
    void* pGpu = NULL;
    const uint16_t w = *(const uint16_t*)(g_17a1290 + 0x1a6);
    const uint16_t h = *(const uint16_t*)(g_17a1290 + 0x1a8);
    void* alloc = *(void**)(g_1a75f30 + 0x578);
    float* cb = (float*)sub_0b436b0(&alloc, 0x70, &pGpu);
    const float fw = w ? (float)(int32_t)w : 1.0f;
    const float r00 = Lrw_Recip(p00);
    const float r11 = Lrw_Recip(p11);
    const float fh = h ? (float)(int32_t)h : 1.0f;
    cb[0] = fw;
    cb[1] = fh;
    cb[2] = 1.0f / fw;
    cb[3] = 1.0f / fh;
    const Unk_1a88070* settings = pView->m_10;
    cb[4] = cam[0x230 / 4];
    cb[5] = cam[0x234 / 4];
    cb[6] = cam[0x238 / 4];
    cb[7] = *(const float*)((const uint8_t*)settings + 0x150);
    cb[8] = cam[0xa8 / 4];
    cb[9] = cam[0xb8 / 4];
    cb[10] = 0.0f;
    cb[11] = 0.0f;
    cb[12] = r00 + r00;
    cb[13] = r11 * -2.0f;
    cb[14] = -r00 - p20 * r00;
    cb[15] = r11 - p21 * r11;
    for (int col = 0; col < 3; col++)
        for (int row = 0; row < 4; row++)
            cb[16 + col * 4 + row] = cam[row * 4 + col];
    sub_0b437d0(&alloc, pCtx, cb, 0x70);
    return pGpu;
}

// (a * b.yzx - a.yzx * b).yzx with w cleared: the cross product as the image computes it.
static inline __m128 Lrw_Cross(__m128 a, __m128 b)
{
    const __m128 t = _mm_sub_ps(_mm_mul_ps(a, _mm_shuffle_ps(b, b, 0xc9)), _mm_mul_ps(_mm_shuffle_ps(a, a, 0xc9), b));
    const __m128 tw0 = _mm_blend_ps(t, _mm_setzero_ps(), 8);
    return _mm_shuffle_ps(tw0, tw0, 0xc9);
}

// v / |v| over all four lanes with vrsqrtps and one Newton step; w cleared afterwards.
static inline __m128 Lrw_Normalize(__m128 v)
{
    const __m128 sq = _mm_mul_ps(v, v);
    __m128 sum = _mm_add_ps(sq, _mm_shuffle_ps(sq, sq, 0x39));
    sum = _mm_add_ps(_mm_shuffle_ps(sq, sq, 0x4e), sum);
    sum = _mm_shuffle_ps(sum, sum, 0);
    const __m128 r = _mm_rsqrt_ps(sum);
    const __m128 e = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(_mm_mul_ps(sum, _mm_mul_ps(r, r)), _mm_set1_ps(-1.0f)));
    const __m128 n = _mm_mul_ps(v, _mm_add_ps(r, _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)), e)));
    return _mm_blend_ps(n, _mm_setzero_ps(), 8);
}

static inline __m128 Lrw_Lane(__m128 v, int lane)
{
    const float f[4] = { _mm_cvtss_f32(v), _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0x55)),
                         _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xaa)), _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xff)) };
    return _mm_set1_ps(f[lane]);
}

// @func 0x00b13740
// Shadow-cascade constants (0x310 bytes, allocator g_1a75f30 +0x5c0); returns the GPU address.
// d = the direction p6 +0x10 rotated by the camera matrix +0x40 (w 0).  A = normalised
// d x (0, 1, 0) or d x (1, 0, 0) (whichever d.y < d.x picks) when g_1a7b050 byte 1 is set,
// else d x (0, 0, 1); B = normalised A x d.  *pOutA = A, *pOutB = B and *pOutC = A again
// [V 0xb1393e, 0xb139e4: both store the same register].
// Block: four normalised planes from the camera's 1 / f244 and f240 / f244; d, A, B; at +0x70
// eight words copied from p6 +0xb8; then eight 0x50-byte cascade entries from the matrix at
// +0xc0 of cascade min(i, count - 1) (count p6 +0xb0, table p6 +0x30): P = camera matrix +0x00
// times that matrix, its columns 0 / 1 scaled to texture space, and three rows from inverse(P).
// No references; roles INFERRED.
void* sub_0b13740(Unk_GfxContext* pCtx, __m128* pOutA, __m128* pOutB, __m128* pOutC,
                  const Unk_RenderViewCtx* pView, void* p6)
{
    const uint8_t* sh = (const uint8_t*)p6;
    const uint8_t* cam = (const uint8_t*)sub_0abb180(pView);
    const __m128* camRot = (const __m128*)(cam + 0x40);
    const __m128 v = _mm_loadu_ps((const float*)(sh + 0x10));
    __m128 d = _mm_add_ps(_mm_mul_ps(Lrw_Lane(v, 2), _mm_loadu_ps((const float*)&camRot[2])),
                          _mm_add_ps(_mm_mul_ps(Lrw_Lane(v, 0), _mm_loadu_ps((const float*)&camRot[0])),
                                     _mm_mul_ps(Lrw_Lane(v, 1), _mm_loadu_ps((const float*)&camRot[1]))));
    d = _mm_add_ps(_mm_mul_ps(_mm_setzero_ps(), _mm_loadu_ps((const float*)&camRot[3])), d);
    __m128 a;
    if ((&g_1a7b050)[1] != 0) {
        if (_mm_cvtss_f32(_mm_shuffle_ps(d, d, 0x55)) < _mm_cvtss_f32(d))
            a = Lrw_Normalize(Lrw_Cross(d, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)));
        else
            a = Lrw_Normalize(Lrw_Cross(d, _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f)));
    } else {
        a = Lrw_Normalize(Lrw_Cross(d, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)));
    }
    _mm_storeu_ps((float*)pOutA, a);
    const __m128 b = Lrw_Normalize(Lrw_Cross(a, d));
    _mm_storeu_ps((float*)pOutB, b);
    _mm_storeu_ps((float*)pOutC, a);

    void* pGpu = NULL;
    void* alloc = *(void**)(g_1a75f30 + 0x5c0);
    float* cb = (float*)sub_0b436b0(&alloc, 0x310, &pGpu);
    const float f244 = *(const float*)(cam + 0x244);
    const float q = 1.0f / f244;
    _mm_storeu_ps(cb + 0x00, Lrw_Normalize(_mm_setr_ps(-1.0f, 0.0f, q, 0.0f)));
    _mm_storeu_ps(cb + 0x04, Lrw_Normalize(_mm_setr_ps(1.0f, 0.0f, q, 0.0f)));
    const float s = *(const float*)(cam + 0x240) / f244;
    _mm_storeu_ps(cb + 0x08, Lrw_Normalize(_mm_setr_ps(0.0f, -1.0f, s, 0.0f)));
    _mm_storeu_ps(cb + 0x0c, Lrw_Normalize(_mm_setr_ps(0.0f, 1.0f, s, 0.0f)));
    _mm_storeu_ps(cb + 0x10, d);
    _mm_storeu_ps(cb + 0x14, a);
    _mm_storeu_ps(cb + 0x18, b);

    const __m128* camM = (const __m128*)cam;
    float* e = cb + 0x24;
    for (uint64_t k = 0x1c; k != 0x24; k++, e += 0x14) {
        const uint64_t i = k - 0x1c;
        const uint32_t count = *(const uint32_t*)(sh + 0xb0);
        uint32_t idx;
        if (i < count) {
            idx = (uint32_t)i;
        } else {
            const int32_t last = (int32_t)(count - 1);
            idx = last < 0 ? 0 : (uint32_t)last;
        }
        const uint8_t* cascade = ((const uint8_t* const*)(sh + 0x30))[idx];
        const __m128* m = (const __m128*)(cascade + 0xc0);
        Unk_Mat44 p;
        for (int r = 0; r < 4; r++) {
            const __m128 c = _mm_loadu_ps((const float*)&camM[r]);
            __m128 t = _mm_add_ps(_mm_mul_ps(_mm_loadu_ps((const float*)&m[0]), Lrw_Lane(c, 0)),
                                  _mm_mul_ps(Lrw_Lane(c, 1), _mm_loadu_ps((const float*)&m[1])));
            t = _mm_add_ps(_mm_mul_ps(Lrw_Lane(c, 2), _mm_loadu_ps((const float*)&m[2])), t);
            p.row[r].m = _mm_add_ps(_mm_mul_ps(Lrw_Lane(c, 3), _mm_loadu_ps((const float*)&m[3])), t);
        }
        float pf[4][4];
        for (int r = 0; r < 4; r++)
            _mm_storeu_ps(pf[r], p.row[r].m);
        const __m128 half = _mm_setr_ps(0.0f, 0.0f, 0.0f, 0.5f);
        _mm_storeu_ps(e + 0x00, _mm_add_ps(_mm_mul_ps(_mm_setr_ps(pf[0][0], pf[1][0], pf[2][0], pf[3][0]),
                                                      _mm_set1_ps(0.5f)), half));
        _mm_storeu_ps(e + 0x04, _mm_add_ps(_mm_mul_ps(_mm_setr_ps(pf[0][1], pf[1][1], pf[2][1], pf[3][1]),
                                                      _mm_set1_ps(-0.5f)), half));
        const Unk_Mat44 inv = sub_0cd0c90(p);
        float in[4][4];
        for (int r = 0; r < 4; r++)
            _mm_storeu_ps(in[r], inv.row[r].m);
        for (int c = 0; c < 3; c++) {
            float* row = e + 0x08 + c * 4;
            row[0] = in[0][c] + in[0][c];
            row[1] = in[1][c] * -2.0f;
            row[2] = in[2][c];
            row[3] = ((0.0f - in[0][c]) + in[1][c]) + in[3][c];
        }
        ((uint32_t*)cb)[k] = *(const uint32_t*)(sh + 0x48 + k * 4);
    }
    sub_0b437d0(&alloc, pCtx, cb, 0x310);
    return pGpu;
}

// Field readers for 0xb13ef0 (the light record and the settings block are raw byte views here;
// their layouts are only partly known).
static inline float Lrw_Fld(const uint8_t* p, uint32_t off) { return *(const float*)(p + off); }
static inline __m128 Lrw_Vld(const uint8_t* p, uint32_t off) { return _mm_loadu_ps((const float*)(p + off)); }
static inline uint16_t Lrw_LightFlags(const uint8_t* pLight) { return *(const uint16_t*)(pLight + 0x60); }
static inline uint32_t Lrw_LightFlags2(const uint8_t* pLight) { return *(const uint32_t*)(pLight + 0x6c); }
static inline bool Lrw_1524a70_d8() { return ((const uint8_t*)&g_1524a70)[0xd8] != 0; }

// Column c of the 4x4 matrix whose rows are r[0..3].
static inline __m128 Lrw_Column(const __m128* r, int c)
{
    float m[4][4];
    for (int i = 0; i < 4; i++)
        _mm_storeu_ps(m[i], _mm_loadu_ps((const float*)&r[i]));
    return _mm_setr_ps(m[0][c], m[1][c], m[2][c], m[3][c]);
}

// RecipNR(splat(d)) * row, with w replaced by wv.w (blend 8) [V 0xb14a97..0xb14b20].
static inline __m128 Lrw_ScaleRow(__m128 d, __m128 row, __m128 wv)
{
    return _mm_blend_ps(_mm_mul_ps(UnkV_RecipNR(d), row), wv, 8);
}

// @func 0x00b13ef0
// One deferred light (caller 0xb159a0; asserts name 'DeferredRuntimeLightRendering' and the
// message 'ScreenSpaceLightsCulling: ...').  pLight is a light record: +0x00 position (w: radius),
// +0x10 colour, +0x20 direction, +0x30 up (w used as a cone term), +0x40, +0x54..+0xc4 floats,
// +0x60 flags (bits 0-3 type: 0 point, 1 spot, 2 a third kind; bits 4-6 shadow mode; bits 7-9
// falloff preset; bit 10), +0x62 index, +0x6c flags (0x20: skip; 0x18; 0x40 cutscene, bits 10-13),
// +0xc8 shadow matrix, +0xd0 object whose +0x10 is a texture, +0x100..+0x140 vectors, +0x230 a
// colour, +0x248 the light's geometry item.  Roles INFERRED except the names in strings.
//  1. Shadow constants (pixel-shader constant buffer 3), when the light has a +0xd0 texture or
//     shadow mode 1: 0xa0 bytes from g_1a75f30 +0x588 (depth range from +0xc0 / +0xc4, the
//     transposed shadow matrix, fade terms; with g_1524a70 +0xd8 also a projection of the matrix
//     and, with a mode-1 texture, a depth bias whose |z| < 1e-5 picks a technique variant);
//     shadow mode 2 instead fills 0x30 bytes from +0x5a0 and binds g_17a1290 +0x3eb0 entry set2.
//  2. Per-type constants (constant buffer 2) and the technique index into the shader table at
//     *(g_1a75f30 +0x7d0) (0x18 bytes per entry).
//  3. A stencil pass (target set 0x26, entry +0xcd8, states m_108[4] / m_1a0[4] / m_130[13]) and
//     the lighting pass (target set 0xa, states m_108[2] / m_1a0[5] / m_130[3]) both draw the
//     light's item through 0xb93b70; textures 2..5 and sampler 5 are unbound afterwards.
//  4. Debug print of spot lights (type 1, or type 2 with a texture or +0x6c bit 3) when
//     g_181a770 +0x150 and +0x156 are set and the shadow mode is 0.
// Original bugs, kept: shadow mode 2 allocates 0x30 bytes but uploads 0xa0 [V 0xb13f8e,
// 0xb14297]; the point-light block's +0x2c and the spot block's +0x9c are written lane by lane
// and keep whatever the allocator held in their other lanes on some paths.  The shader table is
// indexed through NULL when it is not set up [V].
void sub_0b13ef0(Unk_GfxContext* pCtx, Unk_1a88070* pSettings, const uint8_t* pLight, uint32_t set,
                 uint32_t set2, const uint8_t* pFrame)
{
    const uint8_t* const L = pLight;
    const uint8_t* const S = (const uint8_t*)pSettings;
    if (Lrw_LightFlags2(L) & 0x20)
        return;
    const uint8_t* const pTexObj = *(const uint8_t* const*)(L + 0xd0);
    const bool hasTex = pTexObj != NULL && *(void* const*)(pTexObj + 0x10) != NULL;
    void* alloc;
    void* pGpu;
    float* p;
    uint32_t nearFlag = 0;

    if (hasTex || ((Lrw_LightFlags(L) >> 4) & 7) == 1) {
        pGpu = NULL;
        alloc = *(void**)(g_1a75f30 + 0x588);
        p = (float*)sub_0b436b0(&alloc, 0xa0, &pGpu);
        const float c0 = Lrw_Fld(L, 0xc0);
        const float c4 = Lrw_Fld(L, 0xc4);
        const float n = (float)*(const uint32_t*)(g_17a1290 + 0x7a4c);
        const float a = Lrw_Fld(L, 0x0c) * Lrw_Fld(L, 0x94);
        const float b = Lrw_Fld(L, 0x0c) * Lrw_Fld(L, 0x98);
        const float range = Lrw_Fld(L, 0x88) != 0.0f ? Lrw_Fld(L, 0x88) : Lrw_Fld(S, 0x340);
        const float lo = Lrw_Fld(L, 0x9c) / n;
        const float hi = Lrw_Fld(L, 0xa0) / n;
        _mm_storeu_ps(p + 0x00, _mm_setr_ps((float)L[0x62], c4 / (c4 - c0), -(c4 * c0) / (c4 - c0), range));
        const __m128* m = *(const __m128* const*)(L + 0xc8);
        if (m != NULL) {
            _mm_storeu_ps(p + 0x04, Lrw_Column(m, 0));
            _mm_storeu_ps(p + 0x08, Lrw_Column(m, 1));
            _mm_storeu_ps(p + 0x0c, Lrw_Column(m, 3));
        } else {
            RECON_ASSERTF(false, NULL,
                          "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/lighting/light-rendering-win.cpp",
                          "DeferredRuntimeLightRendering", 0x25e,
                          "ScreenSpaceLightsCulling: pCurLight->m_pShadowMatrix is NULL. Find out why.");
        }
        const float fade = Lrw_Fld(L, 0x88) != 0.0f ? Lrw_Fld(L, 0x8c) : Lrw_Fld(S, 0x344);
        _mm_storeu_ps(p + 0x14, _mm_setr_ps(Lrw_Fld(L, 0x80), Lrw_Fld(L, 0x84), Lrw_Fld(L, 0x54), fade));
        _mm_storeu_ps(p + 0x18, _mm_setr_ps(1.0f / c4 - 1.0f / c0, 1.0f / c0, 0.0f, 0.0f));
        _mm_storeu_ps(p + 0x1c, _mm_setr_ps(1.0f / (b - a), -a / (b - a), hi - lo, lo));

        void* shadowTex = NULL;
        if ((Lrw_LightFlags(L) & 0x70) == 0x10) {
            shadowTex = *(void**)(g_17a1290 + 0x3eb0 + set * 0x60);
            SetPsTextures(pCtx, 2, 1, &shadowTex);
        }
        uint32_t tiny = 0;
        if (Lrw_1524a70_d8()) {
            const uint16_t fl = Lrw_LightFlags(L);
            bool project;
            if ((fl & 0xf) == 1)
                project = (fl & 0x400) != 0 || Lrw_Fld(L, 0x74) > 1.0f || hasTex;
            else
                project = (fl & 0xf) == 2 && !hasTex;
            if (project) {
                const __m128* mm = *(const __m128* const*)(L + 0xc8);
                if (mm != NULL) {
                    const __m128 col0 = Lrw_Column(mm, 0);
                    const __m128 col1 = Lrw_Column(mm, 1);
                    const __m128 col2 = Lrw_Column(mm, 2);
                    const __m128 col3 = Lrw_Column(mm, 3);
                    const float* pNear = (const float*)(L + 0x88);
                    const float* pFar = (const float*)(L + 0x8c);
                    if (Lrw_Fld(L, 0x88) == 0.0f && Lrw_Fld(L, 0x8c) == 0.0f) {
                        pNear = (const float*)(S + 0x340);
                        pFar = (const float*)(S + 0x344);
                    }
                    const __m128 half = _mm_set1_ps(0.5f);
                    _mm_storeu_ps(p + 0x04, _mm_mul_ps(_mm_add_ps(col0, col3), half));
                    _mm_storeu_ps(p + 0x08, _mm_mul_ps(_mm_add_ps(col3, _mm_sub_ps(_mm_setzero_ps(), col1)), half));
                    _mm_storeu_ps(p + 0x0c, _mm_add_ps(_mm_mul_ps(col2, _mm_set1_ps(*pNear)),
                                                       _mm_mul_ps(col3, _mm_set1_ps(*pFar))));
                    _mm_storeu_ps(p + 0x10, col3);
                }
                if (shadowTex != NULL && mm != NULL) {
                    float scale = 1.0f;
                    if ((Lrw_LightFlags(L) & 0xf) == 2)
                        scale = Lrw_Fld(L, 0x58) * 0.5f * 4.0f;
                    float z = Lrw_Fld(L, 0x90);
                    if (z == 0.0f)
                        z = Lrw_Fld(S, 0x334) / scale;
                    _mm_storeu_ps(p + 0x20, _mm_setr_ps(0.02f, 0.02f, z, 0.1f));
                    tiny = 1e-05f > fabsf(z) ? 1u : 0u;
                }
            }
        }
        if (shadowTex != NULL && *(const void* const*)(L + 0xc8) != NULL) {
            const float k = -LRW_MAX(Lrw_Fld(L, 0x2c), 0.1f) / 0.1f;
            _mm_storeu_ps(p + 0x24, _mm_setr_ps(10.0f, k, Lrw_Fld(L, 0x54), Lrw_Fld(S, 0x150)));
        } else {
            _mm_storeu_ps(p + 0x24, _mm_setr_ps(0.0f, 0.0f, Lrw_Fld(L, 0x54), Lrw_Fld(S, 0x150)));
        }
        nearFlag = tiny;
        sub_0b437d0(&alloc, pCtx, p, 0xa0);
        SetPsConstantBuffers(pCtx, 3, 1, &pGpu);
    } else if (((Lrw_LightFlags(L) >> 4) & 7) == 2) {
        pGpu = NULL;
        alloc = *(void**)(g_1a75f30 + 0x5a0);
        p = (float*)sub_0b436b0(&alloc, 0x30, &pGpu);
        _mm_storeu_ps(p + 0x00, _mm_setr_ps((float)L[0x62], Lrw_Fld(L, 0xb0), Lrw_Fld(L, 0xb4), 0.0f));
        if (Lrw_1524a70_d8()) {
            const float* pNear = (const float*)(L + 0x88);
            if (Lrw_Fld(L, 0x88) == 0.0f && Lrw_Fld(L, 0x8c) == 0.0f)
                pNear = (const float*)(S + 0x340);
            p[3] = *pNear;
            const float k = -LRW_MAX(Lrw_Fld(L, 0x2c), 0.1f) / 0.1f;
            _mm_storeu_ps(p + 0x04, _mm_setr_ps(10.0f, k, Lrw_Fld(L, 0x54), Lrw_Fld(S, 0x150)));
        } else {
            _mm_storeu_ps(p + 0x04, _mm_setr_ps(Lrw_Fld(L, 0x80), Lrw_Fld(L, 0x84), Lrw_Fld(L, 0x54), 0.0f));
            _mm_storeu_ps(p + 0x08, _mm_setr_ps(0.01f, 0.01f, 0.05f, 0.01f));
        }
        sub_0b437d0(&alloc, pCtx, p, 0xa0);   // original bug: 0x30 bytes allocated
        SetPsConstantBuffers(pCtx, 3, 1, &pGpu);
        void* tex = *(void**)(g_17a1290 + 0x3eb0 + set2 * 0x60);
        SetPsTextures(pCtx, 2, 1, &tex);
    }

    uint32_t tech;
    const __m128 zero = _mm_setzero_ps();
    switch (Lrw_LightFlags(L) & 0xf) {
    case 0: {
        // Point light: 0x40 bytes from g_1a75f30 +0x598.
        pGpu = NULL;
        alloc = *(void**)(g_1a75f30 + 0x598);
        p = (float*)sub_0b436b0(&alloc, 0x40, &pGpu);
        _mm_storeu_ps(p + 0x00, _mm_blend_ps(zero, Lrw_Vld(L, 0x00), 7));
        const __m128 col = Lrw_Vld(L, 0x10);
        float c[4];
        _mm_storeu_ps(c, col);
        const float rx = powf(c[0], 2.2f);
        const float ry = powf(c[1], 2.2f);
        const float rz = powf(c[2], 2.2f);
        _mm_storeu_ps(p + 0x04, _mm_setr_ps(rx, ry, rz, c[3]));
        _mm_storeu_ps(p + 0x0c, Lrw_Vld(L, 0x230));
        const uint16_t fl = Lrw_LightFlags(L);
        if (fl & 0x70) {
            _mm_storeu_ps(p + 0x08, Lrw_Vld(L, 0x40));
        } else {
            const float s = Lrw_Fld(L, 0x0c);
            float k1 = 0.0f;
            float k2 = 0.0f;
            float k3 = 0.0f;
            const uint32_t preset = (fl >> 7) & 7;
            if (preset == 1)
                k1 = 5.0f;
            else if (preset == 2)
                k2 = 25.0f;
            else if (preset == 3)
                k3 = 125.0f;
            const float s2 = s * s;
            p[0x08] = k3 / (s * s2);
            p[0x09] = k1 / s;
            p[0x0a] = k2 / s2;
            p[0x0b] = k3 + (k2 + k1);
        }
        sub_0b437d0(&alloc, pCtx, p, 0x40);
        SetPsConstantBuffers(pCtx, 2, 1, &pGpu);
        if (hasTex) {
            void* tex = *(void* const*)(pTexObj + 0x10);
            SetPsTextures(pCtx, 3, 1, &tex);
        }
        const uint32_t mode = Lrw_LightFlags(L) & 0x70;
        const uint32_t projected = Lrw_1524a70_d8() ? 0x94 : 0x93;
        tech = mode == 0x20 ? projected : (hasTex ? 1u : 0u) * 3 + 0x92;
        break;
    }
    case 1: {
        // Spot light: 0xb0 bytes from g_1a75f30 +0x5a8.
        const uint32_t mode = Lrw_LightFlags(L) & 0x70;
        pGpu = NULL;
        alloc = *(void**)(g_1a75f30 + 0x5a8);
        p = (float*)sub_0b436b0(&alloc, 0xb0, &pGpu);
        tech = hasTex ? (0xa2 | (mode != 0x10 ? 1u : 0u)) : (0x96 | (mode == 0x10 ? 1u : 0u));
        const __m128 pos3 = _mm_blend_ps(zero, Lrw_Vld(L, 0x00), 7);
        _mm_storeu_ps(p + 0x00, pos3);
        const __m128 dir = Lrw_Vld(L, 0x20);
        const __m128 up = Lrw_Vld(L, 0x30);
        const __m128 side = _mm_blend_ps(UnkR_Normalize(UnkR_Cross(_mm_blend_ps(dir, zero, 8), up)), zero, 8);
        float sv[4], dv[4], uv[4];
        _mm_storeu_ps(sv, side);
        _mm_storeu_ps(dv, dir);
        _mm_storeu_ps(uv, up);
        _mm_storeu_ps(p + 0x14, _mm_setr_ps(sv[0], dv[0], uv[0], 0.0f));
        _mm_storeu_ps(p + 0x18, _mm_setr_ps(sv[1], dv[1], uv[1], 0.0f));
        _mm_storeu_ps(p + 0x1c, _mm_setr_ps(sv[2], dv[2], uv[2], 0.0f));

        float r11 = 0.0f;
        float r10 = 0.0f;
        float r7 = 0.0f;
        if (!(Lrw_LightFlags(L) & 0x400)) {
            const float e = Lrw_Fld(L, 0x74);
            const float w = uv[3];
            if (e > 1.0f) {
                const float inv = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(e + -1.0f)));
                const float h = e * (Lrw_Fld(L, 0x58) * 0.5f);
                r7 = w * inv;
                r11 = h / (w + r7);
                r10 = Lrw_Fld(L, 0x5c) * r11;
                if (Lrw_1524a70_d8()) {
                    const __m128 back = _mm_blend_ps(_mm_sub_ps(zero, Lrw_Vld(L, 0x20)), zero, 8);
                    _mm_storeu_ps(p + 0x00, _mm_add_ps(pos3, _mm_mul_ps(_mm_set1_ps(r7), back)));
                    const __m128 hk = _mm_set1_ps(h * Lrw_Fld(L, 0x5c));
                    _mm_storeu_ps(p + 0x14, Lrw_ScaleRow(hk, Lrw_Vld(L, 0x120), hk));
                    _mm_storeu_ps(p + 0x18, Lrw_ScaleRow(_mm_set1_ps(Lrw_Fld(L, 0x3c)), Lrw_Vld(L, 0x130),
                                                         _mm_set1_ps(r7)));
                    _mm_storeu_ps(p + 0x1c, Lrw_ScaleRow(_mm_set1_ps(h), Lrw_Vld(L, 0x140), _mm_set1_ps(h)));
                    const float t = Lrw_Fld(L, 0x70);
                    const float invT = t == 0.0f ? 10000.0f : 1.0f / t;
                    _mm_storeu_ps(p + 0x20, _mm_blend_ps(Lrw_Vld(L, 0x00), _mm_set1_ps(invT), 8));
                    const float cone = Lrw_Fld(L, 0x3c) + r7;
                    p[0x24] = cone;
                    p[0x25] = cone;
                    p[0x26] = cone;
                    const uint32_t ht = hasTex ? 1u : 0u;
                    tech = (Lrw_LightFlags(L) & 0x70) == 0x10 ? ht + 0x98 : (ht | 0x9a);
                }
            } else {
                const float sel = e == -1.0f ? w : 1.0f;
                const float h = sel * (Lrw_Fld(L, 0x58) * 0.5f);
                r7 = 0.01f;
                r11 = h / (w + 0.01f);
                r10 = Lrw_Fld(L, 0x5c) * r11;
                if (Lrw_1524a70_d8() && hasTex) {
                    const float t = Lrw_Fld(L, 0x70);
                    const float invT = t == 0.0f ? 10000.0f : 1.0f / t;
                    _mm_storeu_ps(p + 0x20, _mm_blend_ps(Lrw_Vld(L, 0x00), _mm_set1_ps(invT), 8));
                    const __m128 hk = _mm_set1_ps(Lrw_Fld(L, 0x5c) * h);
                    _mm_storeu_ps(p + 0x14, Lrw_ScaleRow(hk, Lrw_Vld(L, 0x120), hk));
                    _mm_storeu_ps(p + 0x18, Lrw_ScaleRow(_mm_set1_ps(Lrw_Fld(L, 0x3c)), Lrw_Vld(L, 0x130), zero));
                    _mm_storeu_ps(p + 0x1c, Lrw_ScaleRow(_mm_set1_ps(h), Lrw_Vld(L, 0x140), _mm_set1_ps(h)));
                    p[0x27] = Lrw_Fld(L, 0x3c);
                    tech = 0xa0 | ((Lrw_LightFlags(L) & 0x70) != 0x10 ? 1u : 0u);
                }
            }
        } else if (Lrw_1524a70_d8()) {
            const float h = Lrw_Fld(L, 0x58) * 0.5f;
            const float hk = h * Lrw_Fld(L, 0x5c);
            const float t = Lrw_Fld(L, 0x70);
            const float invT = t == 0.0f ? 10000.0f : 1.0f / (h * t);
            _mm_storeu_ps(p + 0x20, _mm_blend_ps(Lrw_Vld(L, 0x00), _mm_set1_ps(invT), 8));
            _mm_storeu_ps(p + 0x14, Lrw_ScaleRow(_mm_set1_ps(hk), Lrw_Vld(L, 0x120), _mm_set1_ps(hk)));
            _mm_storeu_ps(p + 0x18, _mm_mul_ps(UnkV_RecipNR(_mm_set1_ps(Lrw_Fld(L, 0x3c))), Lrw_Vld(L, 0x130)));
            _mm_storeu_ps(p + 0x1c, Lrw_ScaleRow(_mm_set1_ps(h), Lrw_Vld(L, 0x140), _mm_set1_ps(h)));
            const uint32_t m10 = (Lrw_LightFlags(L) & 0x70) != 0x10 ? 1u : 0u;
            tech = hasTex ? (m10 | 0x9e) : (m10 | 0x9c);
        }

        _mm_storeu_ps(p + 0x04, _mm_blend_ps(Lrw_Vld(L, 0x20),
                                             _mm_set1_ps((Lrw_LightFlags(L) & 0x400) ? 0.0f : 1.0f), 8));
        _mm_storeu_ps(p + 0x08, Lrw_Vld(L, 0x10));
        _mm_storeu_ps(p + 0x0c, Lrw_Vld(L, 0x40));
        if (hasTex) {
            const float b8 = Lrw_Fld(L, 0xb8);
            const float bc = Lrw_Fld(L, 0xbc);
            _mm_storeu_ps(p + 0x28, _mm_setr_ps(b8, bc, 0.0f, 0.0f));
            void* smp;
            if (b8 == 0.0f)
                smp = bc == 0.0f ? g_179fb98.m_000[3] : g_179fb98.m_000[7];
            else
                smp = bc == 0.0f ? g_179fb98.m_000[8] : g_179fb98.m_000[0];
            SetPsSamplers(pCtx, 1, 1, &smp);
        }
        const float t = Lrw_Fld(L, 0x70);
        if (t > 0.0f) {
            const float r = 1.0f / t;
            _mm_storeu_ps(p + 0x10, _mm_setr_ps(-r / r11, -r / r10, r, r7));
        } else {
            _mm_storeu_ps(p + 0x10, _mm_setr_ps(0.0f, 0.0f, 1.0f, r7));
        }
        sub_0b437d0(&alloc, pCtx, p, 0xb0);
        SetPsConstantBuffers(pCtx, 2, 1, &pGpu);
        void* tex = hasTex ? *(void* const*)(pTexObj + 0x10) : g_1a39230;
        SetPsTextures(pCtx, 3, 1, &tex);
        break;
    }
    case 2: {
        // 0x50 bytes from g_1a75f30 +0x580; with +0x6c bits 3 and 4 and a texture also a 0x20-byte
        // block (constant buffer 4) from the frame's +0xe8 values, sampler m_000[6] and texture
        // g_17a1290 +0x3f18.
        const bool hasTex2 = (Lrw_LightFlags2(L) & 0x18) == 0x18 && pTexObj != NULL &&
                             *(void* const*)(pTexObj + 0x10) != NULL;
        pGpu = NULL;
        alloc = *(void**)(g_1a75f30 + 0x580);
        p = (float*)sub_0b436b0(&alloc, 0x50, &pGpu);
        _mm_storeu_ps(p + 0x00, _mm_blend_ps(zero, Lrw_Vld(L, 0x00), 7));
        _mm_storeu_ps(p + 0x04, Lrw_Vld(L, 0x20));
        _mm_storeu_ps(p + 0x08, Lrw_Vld(L, 0x10));
        _mm_storeu_ps(p + 0x0c, Lrw_Vld(L, 0x40));
        _mm_storeu_ps(p + 0x10, _mm_setr_ps(Lrw_Fld(L, 0x104), Lrw_Fld(L, 0x100), 0.0f, 0.0f));
        sub_0b437d0(&alloc, pCtx, p, 0x50);
        SetPsConstantBuffers(pCtx, 2, 1, &pGpu);
        if (hasTex) {
            if (hasTex2) {
                float* q = (float*)sub_0b436b0(&alloc, 0x20, &pGpu);
                const uint8_t* fv = *(const uint8_t* const*)(pFrame + 0xe8);
                const float a = Lrw_Fld(fv, 0x720);
                const float b = Lrw_Fld(fv, 0x710);
                const float d = Lrw_Fld(fv, 0x714);
                _mm_storeu_ps(q + 0x00, _mm_setr_ps(a, Lrw_Fld(L, 0x40), 0.0f, 0.0f));
                _mm_storeu_ps(q + 0x04, _mm_setr_ps(a * b * d / (b - d), a * d / (d - b), Lrw_Fld(fv, 0x71c),
                                                    Lrw_Fld(fv, 0x718)));
                sub_0b437d0(&alloc, pCtx, q, 0x20);
                SetPsConstantBuffers(pCtx, 4, 1, &pGpu);
                void* smp = g_179fb98.m_000[6];
                SetPsSamplers(pCtx, 5, 1, &smp);
                void* t4 = *(void**)(g_17a1290 + 0x3f18);
                SetPsTextures(pCtx, 4, 1, &t4);
            }
            void* tex = *(void* const*)(pTexObj + 0x10);
            SetPsTextures(pCtx, 3, 1, &tex);
        }
        const uint32_t mode = Lrw_LightFlags(L) & 0x70;
        if (Lrw_1524a70_d8())
            tech = mode == 0x10 ? (nearFlag | 0x8c) : 0x8a;
        else
            tech = 0x8a | (mode == 0x10 ? 1u : 0u);
        if (hasTex)
            tech = (hasTex2 ? 0x90 : 0x8e) | (mode != 0x10 ? 1u : 0u);
        break;
    }
    default:
        RECON_ASSERTF(false, NULL,
                      "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/lighting/light-rendering-win.cpp",
                      "DeferredRuntimeLightRendering", 0x3f3, "Unhandled light type %d", Lrw_LightFlags(L) & 0xf);
        tech = 0;
        break;
    }

    void* t5 = *(void**)(g_17a1290 + 0x8a0);
    SetPsTextures(pCtx, 5, 1, &t5);
    sub_0abd6e0(g_17a1290, pCtx, 0x26, 0, 0, false);
    uint8_t* shaders = *(uint8_t**)(g_1a75f30 + 0x7d0);
    void* const* pair = (void* const*)(shaders ? shaders + 0xcd8 : NULL);
    sub_0b4b980(pCtx, g_179fb98.m_108[4]);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[4], 0x20);
    sub_0b4b840(pCtx, g_179fb98.m_130[13], NULL, NULL, 0xff);
    sub_0b4c540(pCtx, pair[0]);
    sub_0b4c580(pCtx, pair[1]);
    sub_0b93b70((Unk_PostGeometry*)g_1a793c0, pCtx, *(const Unk_PostGeoItem* const*)(L + 0x248));
    sub_0b30b20(pCtx, *(void* const* const*)(*(const uint8_t* const*)(g_17a1290 + 0x5478) + 0x10), 0, 1, false);
    sub_0abd6e0(g_17a1290, pCtx, 0xa, 0, 0, false);
    shaders = *(uint8_t**)(g_1a75f30 + 0x7d0);
    pair = (void* const*)(shaders ? shaders + (uint64_t)tech * 0x18 : NULL);
    sub_0b4b980(pCtx, g_179fb98.m_108[2]);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[5], 0x20);
    sub_0b4b840(pCtx, g_179fb98.m_130[3], NULL, NULL, 0xff);
    sub_0b4c540(pCtx, pair[0]);
    sub_0b4c580(pCtx, pair[1]);
    sub_0b93b70((Unk_PostGeometry*)g_1a793c0, pCtx, *(const Unk_PostGeoItem* const*)(L + 0x248));
    void* nullTex[4] = { NULL, NULL, NULL, NULL };
    SetPsTextures(pCtx, 2, 4, nullTex);
    void* nullSmp = NULL;
    SetPsSamplers(pCtx, 5, 1, &nullSmp);

    const uint16_t fl = Lrw_LightFlags(L);
    const uint32_t type = fl & 0xf;
    bool show;
    if (type == 2 && (hasTex || (Lrw_LightFlags2(L) & 8)))
        show = g_181a770[0x156] != 0 && g_181a770[0x150] != 0 && (fl & 0x70) == 0;
    else
        show = (fl & 0x70) == 0 && type == 1 && g_181a770[0x150] != 0 && g_181a770[0x156] != 0;
    if (!show)
        return;
    const __m128 pos = Lrw_Vld(L, 0x00);
    const uint8_t* cam = *(const uint8_t* const*)(pFrame + 0xd8);
    const __m128 d = _mm_sub_ps(pos, _mm_blend_ps(Lrw_Vld(cam, 0x230), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8));
    const uint32_t fl2 = Lrw_LightFlags2(L);
    float pv[4];
    _mm_storeu_ps(pv, pos);
    const float dist = _mm_cvtss_f32(_mm_sub_ps(UnkV_SafeSqrt(UnkV_Dot3(d, d)), UnkV_Splat3(pos)));
    sub_0c84610(2);
    if (!(fl2 & 0x40)) {
        sub_0c84640("spot[%d] (pos[%6.2f %6.2f %6.2f], radius[%6.2f], dist[%6.2f])\n", L[0x62], (double)pv[0],
                    (double)pv[1], (double)pv[2], (double)pv[3], (double)dist);
    } else {
        const uint32_t f = Lrw_LightFlags2(L);
        sub_0c84640("spot[%d] (pos[%6.2f %6.2f %6.2f], radius[%6.2f], dist[%6.2f], cutscene[%1d, %d])\n", L[0x62],
                    (double)pv[0], (double)pv[1], (double)pv[2], (double)pv[3], (double)dist, (f >> 6) & 1,
                    (f >> 10) & 0xf);
    }
}

// @func 0x00b159a0
// Light pass of RenderDeferLights over sub_0abb420's lights (count +0x00, table +0x420).  When
// the view settings byte +0x1c0 is set and 0xa65ea0 accepts the object, target set 0xa is bound,
// the depth / stencil states are set, textures g_17a1290 +0x740 / +0x798 are drawn with a
// full-screen quad (technique 3) and the +0x4b70 surfaces are passed to 0xb309c0; otherwise those
// surfaces are cleared to zero.  Then: the 0xb134f0 camera block (inlined there) as pixel-shader
// constant buffer 1; textures +0x3f10 / +0x218; samplers g_179fb98 m_000[4], [3], [5]; 0xb13ef0
// for each light, or only light *(pFrame +0xe8) +0x1e8 when that is not -1, with target sets
// picked as in 0xb12f10 (7 / 0x11 / 0x12 / 0x13 / 0x14 and 0xa / 0xb); the states again; target
// set 0xa through 0xabeb80; then, by the two bytes g_181db24 +0x3c / +0x3d, the surfaces again
// and sets 0xad / 0xae through 0xabdd50.  Ends by unbinding pixel-shader textures 0 and 1.
// 'unused' (rdx) is never read [V].  Roles INFERRED.
void sub_0b159a0(Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, void* unused, const void* pFrame)
{
    (void)unused;
    const uint8_t* frame = (const uint8_t*)pFrame;
    Unk_1a88070* settings = pView->m_10;
    const uint8_t* obj = (const uint8_t*)sub_0abb420(pView);
    const uint32_t count = *(const uint32_t*)obj;
    if (count == 0)
        return;
    if (((const uint8_t*)settings)[0x1c0] != 0 && sub_0a65ea0(sub_0abb420(pView))) {
        sub_0abd6e0(g_17a1290, pCtx, 0xa, 0, 0, false);
        sub_0a869f0(pCtx);
        sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[0]);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        void* tex[2] = { *(void**)(g_17a1290 + 0x740), *(void**)(g_17a1290 + 0x798) };
        SetPsTextures(pCtx, 0, 2, tex);
        sub_0b90ea0(g_1a79368, pCtx, 3, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
        uint32_t n = *(const uint32_t*)(g_17a1290 + 0x4b70);
        for (uint32_t i = 0; i < n; i++) {
            const uint8_t* pTarget = ((const uint8_t* const*)(g_17a1290 + 0x4b78))[i];
            if (pTarget) {
                sub_0b309c0(pCtx, *(void* const*)(pTarget + 0x20), i, 0);
                n = *(const uint32_t*)(g_17a1290 + 0x4b70);
            }
        }
    } else {
        float clear[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        if (*(const uint32_t*)(g_17a1290 + 0x4b70) != 0) {
            const uint32_t a = (*(const uint8_t* const*)(frame + 0xe8))[0x74c];
            for (uint32_t i = 0; i < *(const uint32_t*)(g_17a1290 + 0x4b70); i++) {
                const uint8_t* pTarget = ((const uint8_t* const*)(g_17a1290 + 0x4b78))[i];
                ClearRenderSurface(pCtx, *(void* const*)(pTarget + 0x20), clear, a, i);
            }
        }
    }
    sub_0abb180(pView);
    void* pCamBlock = sub_0b134f0(pCtx, pView);
    SetPsConstantBuffers(pCtx, 1, 1, &pCamBlock);
    void* tex2[2] = { *(void**)(g_17a1290 + 0x3f10), *(void**)(g_17a1290 + 0x218) };
    SetPsTextures(pCtx, 0, 2, tex2);
    void* samplers[3] = { g_179fb98.m_000[4], g_179fb98.m_000[3], g_179fb98.m_000[5] };
    SetPsSamplers(pCtx, 0, 3, samplers);
    void* nullTextures[3] = { NULL, NULL, NULL };
    sub_0abb180(pView);
    for (uint64_t i = 0; (uint32_t)i != count; i++) {
        const uint32_t only = *(const uint32_t*)(*(const uint8_t* const*)(frame + 0xe8) + 0x1e8);
        if (only != 0xffffffffu && i != only)
            continue;
        const uint8_t* pLight = NULL;
        if (*(const uint32_t*)obj > i) {
            const uint8_t* const* table = *(const uint8_t* const* const*)(obj + 0x420);
            if (table)
                pLight = table[i];
        }
        uint32_t v = *(const uint32_t*)(obj + 0x784);
        const uint32_t vf = *(const uint32_t*)(frame + 0x868);
        if (v < vf)
            v = vf;
        uint32_t set;
        if ((int32_t)v < 2)
            set = 7;
        else if (v == 2)
            set = 0x11;
        else if ((int32_t)v < 5)
            set = 0x12;
        else
            set = 0x13 + ((int32_t)v > 8 ? 1u : 0u);
        const uint32_t set2 = *(const uint32_t*)(obj + 0x788) < 3 ? 0xa : 0xb;
        sub_0b13ef0(pCtx, settings, pLight, set, set2, frame);
    }
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0abeb80(g_17a1290, pCtx, 0xa, 0, 0, 0);
    const uint8_t lo = g_181db24[0x3c];
    const uint8_t hi = g_181db24[0x3d];
    if ((lo | hi) != 0) {
        uint32_t n = *(const uint32_t*)(g_17a1290 + 0x4b70);
        for (uint32_t i = 0; i < n; i++) {
            const uint8_t* pTarget = ((const uint8_t* const*)(g_17a1290 + 0x4b78))[i];
            if (pTarget) {
                sub_0b309c0(pCtx, *(void* const*)(pTarget + 0x20), i, 0);
                n = *(const uint32_t*)(g_17a1290 + 0x4b70);
            }
        }
    }
    if (g_181db24[0x3c] != 0)
        sub_0abdd50(g_17a1290, pCtx, 0xad, 0, 0);
    if (g_181db24[0x3d] != 0)
        sub_0abdd50(g_17a1290, pCtx, 0xae, 0, 0);
    SetPsTextures(pCtx, 0, 2, nullTextures);
}

// (v.zwxy) + (v + v.yzwx): the horizontal sum the image uses; lane x holds the full sum.
static inline __m128 Lrw_HAdd(__m128 v)
{
    return _mm_add_ps(_mm_shuffle_ps(v, v, 0x4e), _mm_add_ps(v, _mm_shuffle_ps(v, v, 0x39)));
}

// Angle around axis pA (xyz, plane w) of point p seen from the light direction l:
// acos(A . normalise(l x p)), taken as 2 pi - angle when A . p + A.w is negative [V 0xb161e1..].
static inline __m128 Lrw_AngleAround(__m128 l, __m128 p, __m128 axis)
{
    const __m128 n = Lrw_Normalize(Lrw_Cross(l, p));
    __m128 ang = _mm_set1_ps(acosf(_mm_cvtss_f32(Lrw_HAdd(_mm_mul_ps(axis, n)))));
    const __m128 side = _mm_add_ps(_mm_shuffle_ps(Lrw_HAdd(_mm_mul_ps(axis, p)), Lrw_HAdd(_mm_mul_ps(axis, p)), 0),
                                   _mm_shuffle_ps(axis, axis, 0xff));
    if (_mm_movemask_ps(side) != 0)
        ang = _mm_sub_ps(_mm_set1_ps(6.2831855f), ang);
    return ang;
}

// Plane (n.xyz, -n . p) with n's w cleared first.
static inline __m128 Lrw_Plane(__m128 n, __m128 p)
{
    const __m128 n3 = _mm_blend_ps(n, _mm_setzero_ps(), 8);
    const __m128 d = Lrw_HAdd(_mm_mul_ps(n3, p));
    return _mm_blend_ps(n3, _mm_sub_ps(_mm_setzero_ps(), _mm_shuffle_ps(d, d, 0)), 8);
}

// @func 0x00b16090
// Constants and draw for one light of 0xb17160 (roles INFERRED: a spot light seen through the
// view).  The angular range, around the axis *pA, of the near (10) / far (100) corners of the
// view frustum and of the light's four frustum points (+0x1a0..+0x1d0) is found with 0xb12850's
// closed-polygon rule; when the view lies behind all four side planes the view range alone is
// used, and with p8 byte 1 set the range is [-pi, pi].  Block 1 (0x50 bytes, allocator
// g_1a75f30 +0x5b8): 0x400, (byte-1 flag, 0, hi - lo, lo), two light planes and the plane terms
// V; its GPU address is never used [V: the slot is reset at 0xb16e87].  Target set 0 is bound,
// states g_179fb98 m_108[4] / m_1a0[2] / m_130[3], the shader pair at *(g_1a75f30 +0x7d0) +0xf90
// (read through NULL when that is NULL), a shadow texture of g_17a1290 +0x3eb0 (entry 6 for
// pFrame +0x170 == 2, 4 for 1, else 5) at slot 1.  Block 2 (0x230 bytes, allocator +0x5b0, constant
// buffer 2): the light direction, *pB, *pC, the three planes, V, the colour (+0x78 times +0x230),
// (1 / (hi - lo), -lo / (hi - lo), 0, 0.5), eight words of p8 +0xb8 and eight cascade entries as
// in 0xb13740 (three rows each).  Then 0xb93b70 draws the light's item +0x250.
// Original bug, kept: the cascade index is count - 1 with no clamp, so a count of 0 reads entry
// 0xffffffff [V 0xb16f73..0xb16f90] (0xb13740 clamps it to 0).
void sub_0b16090(Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView, const uint8_t* pFrame,
                 const uint8_t* pLight, const __m128* pA, const __m128* pB, const __m128* pC, void* p8)
{
    const uint8_t* sh = (const uint8_t*)p8;
    const uint32_t frameKind = *(const uint32_t*)(pFrame + 0x170);
    const Unk_RenderCamera* camObj = sub_0abb180(pView);
    const uint8_t* cam = (const uint8_t*)camObj;
    Unk_Vec4f origin = { { 0.0f, 0.0f, 0.0f, 0.0f } };
    Unk_Vec4f corners[8];
    sub_0aaa4a0(camObj, corners, &origin, 10.0f, 100.0f);
    const __m128* camRot = (const __m128*)(cam + 0x40);
    const __m128 axis = _mm_loadu_ps((const float*)pA);
    const __m128 l = _mm_loadu_ps((const float*)(pLight + 0x220));
    __m128 angles[4];
    for (int i = 0; i < 4; i++) {
        const __m128 c = _mm_loadu_ps(corners[i].m);
        __m128 t = _mm_add_ps(_mm_mul_ps(Lrw_Lane(c, 0), _mm_loadu_ps((const float*)&camRot[0])),
                              _mm_mul_ps(Lrw_Lane(c, 1), _mm_loadu_ps((const float*)&camRot[1])));
        t = _mm_add_ps(_mm_mul_ps(Lrw_Lane(c, 2), _mm_loadu_ps((const float*)&camRot[2])), t);
        t = _mm_add_ps(_mm_mul_ps(Lrw_Lane(c, 3), _mm_loadu_ps((const float*)&camRot[3])), t);
        angles[i] = Lrw_AngleAround(l, t, axis);
    }
    __m128 vMin;
    __m128 vMax;
    sub_0b12850(4, angles, &vMin, &vMax);

    const __m128 p0 = _mm_loadu_ps((const float*)(pLight + 0x1a0));
    const __m128 p1 = _mm_loadu_ps((const float*)(pLight + 0x1b0));
    const __m128 p2 = _mm_loadu_ps((const float*)(pLight + 0x1c0));
    const __m128 p3 = _mm_loadu_ps((const float*)(pLight + 0x1d0));
    const __m128 n0 = Lrw_Normalize(Lrw_Cross(_mm_sub_ps(p1, p0), _mm_sub_ps(p2, p0)));
    const __m128 n1 = Lrw_Normalize(Lrw_Cross(l, _mm_sub_ps(p1, p0)));
    const __m128 n2 = Lrw_Normalize(Lrw_Cross(l, _mm_sub_ps(p2, p1)));
    const __m128 pl0 = Lrw_Plane(n0, p0);
    const __m128 pl1 = Lrw_Plane(n1, p0);
    const __m128 pl2 = Lrw_Plane(n2, p1);
    const __m128 s12 = Lrw_HAdd(_mm_mul_ps(pl1, p2));
    const __m128 s11 = Lrw_HAdd(_mm_mul_ps(pl2, p3));
    const __m128 range = _mm_set1_ps(*(const float*)(pLight + 0x240));
    const __m128 d0 = Lrw_HAdd(_mm_mul_ps(pl0, _mm_add_ps(p0, _mm_mul_ps(l, range))));
    const __m128 dl = Lrw_HAdd(_mm_mul_ps(l, pl0));
    const __m128 x = _mm_mul_ps(range, _mm_shuffle_ps(dl, dl, 0));
    const __m128 r0 = _mm_rcp_ps(x);
    const __m128 inv = _mm_add_ps(r0, _mm_mul_ps(r0, _mm_sub_ps(_mm_setzero_ps(),
                                                               _mm_add_ps(_mm_mul_ps(r0, x), _mm_set1_ps(-1.0f)))));
    float lo = _mm_cvtss_f32(vMin);
    float hi = _mm_cvtss_f32(vMax);
    const bool behind = _mm_movemask_ps(_mm_shuffle_ps(pl1, pl1, 0xff)) != 0 &&
                        _mm_movemask_ps(_mm_shuffle_ps(pl2, pl2, 0xff)) != 0 &&
                        _mm_movemask_ps(_mm_shuffle_ps(s12, s12, 0)) != 0 &&
                        _mm_movemask_ps(_mm_shuffle_ps(s11, s11, 0)) != 0;
    if (!behind) {
        const __m128 pts[4] = { p0, p1, p2, p3 };
        __m128 angles2[4];
        for (int i = 0; i < 4; i++)
            angles2[i] = Lrw_AngleAround(l, pts[i], axis);
        __m128 vMin2;
        __m128 vMax2;
        sub_0b12850(4, angles2, &vMin2, &vMax2);
        float lo2 = _mm_cvtss_f32(vMin2);
        float hi2 = _mm_cvtss_f32(vMax2);
        if (hi < lo2) {
            hi2 = hi2 + -6.2831855f;
            lo2 = lo2 + -6.2831855f;
        }
        const float mn = lo;
        lo = mn < lo2 ? lo2 : mn;
        hi = hi2 < hi ? hi2 : hi;
    }
    const float v[4] = { _mm_cvtss_f32(s12), _mm_cvtss_f32(s11), _mm_cvtss_f32(d0),
                         -_mm_cvtss_f32(_mm_shuffle_ps(inv, inv, 0xff)) };
    const bool fullCircle = sh[1] != 0;
    if (fullCircle) {
        hi = 3.1415927f;
        lo = -3.1415927f;
    }
    const float span = hi - lo;
    const float invSpan = 1.0f / span;
    const float negLo = 0.0f - lo;

    void* pGpu = NULL;
    void* alloc = *(void**)(g_1a75f30 + 0x5b8);
    float* cb1 = (float*)sub_0b436b0(&alloc, 0x50, &pGpu);
    ((uint32_t*)cb1)[0] = 0x400;
    cb1[4] = fullCircle ? 1.0f : 0.0f;
    cb1[5] = 0.0f;
    cb1[6] = span;
    cb1[7] = lo;
    _mm_storeu_ps(cb1 + 0x08, pl1);
    _mm_storeu_ps(cb1 + 0x0c, pl2);
    _mm_storeu_ps(cb1 + 0x10, _mm_loadu_ps(v));
    sub_0b437d0(&alloc, pCtx, cb1, 0x50);

    sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, false);
    sub_0b4b980(pCtx, g_179fb98.m_108[4]);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[2], 0);
    sub_0b4b840(pCtx, g_179fb98.m_130[3], NULL, NULL, 0xff);
    uint8_t* shaderBase = *(uint8_t**)(g_1a75f30 + 0x7d0);
    void* const* shaders = (void* const*)(shaderBase ? shaderBase + 0xf90 : NULL);
    sub_0b4c540(pCtx, shaders[0]);
    sub_0b4c580(pCtx, shaders[1]);
    const uint64_t texIndex = frameKind == 2 ? 6 : (4 | (frameKind != 1 ? 1u : 0u));
    void* textures[2] = { *(void**)(g_17a1290 + 0x3eb0 + texIndex * 0x60), NULL };
    SetPsTextures(pCtx, 1, 1, textures);

    pGpu = NULL;
    alloc = *(void**)(g_1a75f30 + 0x5b0);
    float* cb2 = (float*)sub_0b436b0(&alloc, 0x230, &pGpu);
    _mm_storeu_ps(cb2 + 0x00, l);
    _mm_storeu_ps(cb2 + 0x04, _mm_loadu_ps((const float*)pB));
    _mm_storeu_ps(cb2 + 0x08, _mm_loadu_ps((const float*)pC));
    _mm_storeu_ps(cb2 + 0x0c, pl0);
    _mm_storeu_ps(cb2 + 0x10, pl1);
    _mm_storeu_ps(cb2 + 0x14, pl2);
    _mm_storeu_ps(cb2 + 0x18, _mm_loadu_ps(v));
    _mm_storeu_ps(cb2 + 0x1c, _mm_mul_ps(_mm_set1_ps(*(const float*)(pLight + 0x78)),
                                         _mm_loadu_ps((const float*)(pLight + 0x230))));
    cb2[0x20] = invSpan;
    cb2[0x21] = invSpan * negLo;
    cb2[0x22] = 0.0f;
    cb2[0x23] = 0.5f;
    const __m128* camM = (const __m128*)cam;
    float* e = cb2 + 0x2c;
    for (uint64_t k = 0x24; k != 0x2c; k++, e += 0x0c) {
        const uint32_t count = *(const uint32_t*)(sh + 0xb0);
        uint32_t idx = (uint32_t)(k - 0x24);
        if (k - 0x24 >= count)
            idx = count - 1;
        const uint8_t* cascade = ((const uint8_t* const*)(sh + 0x30))[idx];
        const __m128* m = (const __m128*)(cascade + 0xc0);
        float pf[4][4];
        for (int r = 0; r < 4; r++) {
            const __m128 c = _mm_loadu_ps((const float*)&camM[r]);
            __m128 t = _mm_add_ps(_mm_mul_ps(_mm_loadu_ps((const float*)&m[0]), Lrw_Lane(c, 0)),
                                  _mm_mul_ps(Lrw_Lane(c, 1), _mm_loadu_ps((const float*)&m[1])));
            t = _mm_add_ps(_mm_mul_ps(Lrw_Lane(c, 2), _mm_loadu_ps((const float*)&m[2])), t);
            t = _mm_add_ps(_mm_mul_ps(Lrw_Lane(c, 3), _mm_loadu_ps((const float*)&m[3])), t);
            _mm_storeu_ps(pf[r], t);
        }
        const __m128 half = _mm_setr_ps(0.0f, 0.0f, 0.0f, 0.5f);
        _mm_storeu_ps(e + 0x00, _mm_add_ps(_mm_mul_ps(_mm_setr_ps(pf[0][0], pf[1][0], pf[2][0], pf[3][0]),
                                                      _mm_set1_ps(0.5f)), half));
        _mm_storeu_ps(e + 0x04, _mm_add_ps(_mm_mul_ps(_mm_setr_ps(pf[0][1], pf[1][1], pf[2][1], pf[3][1]),
                                                      _mm_set1_ps(-0.5f)), half));
        _mm_storeu_ps(e + 0x08, _mm_setr_ps(pf[0][2], pf[1][2], pf[2][2], pf[3][2]));
        ((uint32_t*)cb2)[k] = *(const uint32_t*)(sh + 0x28 + k * 4);
    }
    sub_0b437d0(&alloc, pCtx, cb2, 0x230);
    void* pBuf = pGpu;
    SetPsConstantBuffers(pCtx, 2, 1, &pBuf);
    sub_0b93b70((Unk_PostGeometry*)g_1a793c0, pCtx, *(const Unk_PostGeoItem* const*)(pLight + 0x250));
}

// @func 0x00b17160
// Deferred light pass over the lights of sub_0abb420's object (count +0x78c, table +0x428).
// Clears the g_17a1290 +0x4b70 surfaces (table +0x4b78, entry +0x20) to zero with the byte at
// *(pFrame +0xe8) +0x74c; binds the 0xb134f0 camera block (inlined there) as pixel-shader constant
// buffer 1; computes three vectors with 0xb13740; binds texture g_17a1290 +0x3f70 and the
// samplers g_179fb98 m_000[4], [3], [5]; then calls 0xb16090 for each light, or only for light
// *(pFrame +0xe8) +0x1f0 when that is not -1, with fresh copies of the three vectors; finally
// unbinds pixel-shader textures 0 and 1.  'unused' (rdx) is never read [V]; the two extra
// sub_0abb180 calls have unused results.  No references; roles INFERRED.
void sub_0b17160(Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView, void* unused, void* p4,
                 const uint8_t* pFrame)
{
    (void)unused;
    float clear[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    const uint32_t nSurfaces = *(const uint32_t*)(g_17a1290 + 0x4b70);
    if (nSurfaces != 0) {
        const uint32_t a = (*(const uint8_t* const*)(pFrame + 0xe8))[0x74c];
        for (uint32_t i = 0; i < *(const uint32_t*)(g_17a1290 + 0x4b70); i++) {
            const uint8_t* pTarget = ((const uint8_t* const*)(g_17a1290 + 0x4b78))[i];
            ClearRenderSurface(pCtx, *(void* const*)(pTarget + 0x20), clear, a, i);
        }
    }
    sub_0abb180(pView);
    const uint8_t* obj = (const uint8_t*)sub_0abb420(pView);
    void* pCamBlock = sub_0b134f0(pCtx, pView);
    SetPsConstantBuffers(pCtx, 1, 1, &pCamBlock);
    __m128 va;
    __m128 vb;
    __m128 vc;
    sub_0b13740(pCtx, &va, &vb, &vc, pView, p4);
    void* textures[2] = { *(void**)(g_17a1290 + 0x3f70), NULL };
    SetPsTextures(pCtx, 0, 1, textures);
    void* samplers[3] = { g_179fb98.m_000[4], g_179fb98.m_000[3], g_179fb98.m_000[5] };
    SetPsSamplers(pCtx, 0, 3, samplers);
    void* nullTextures[3] = { NULL, NULL, NULL };
    sub_0abb180(pView);
    const uint32_t count = *(const uint32_t*)(obj + 0x78c);
    for (uint64_t i = 0; (uint32_t)i != count; i++) {
        const uint32_t only = *(const uint32_t*)(*(const uint8_t* const*)(pFrame + 0xe8) + 0x1f0);
        if (only != 0xffffffffu && i != only)
            continue;
        const uint8_t* pLight = (*(const uint8_t* const* const*)(obj + 0x428))[i];
        __m128 ca = va;
        __m128 cbv = vb;
        __m128 cc = vc;
        sub_0b16090(pCtx, pView, pFrame, pLight, &ca, &cbv, &cc, p4);
    }
    SetPsTextures(pCtx, 0, 2, nullTextures);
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
