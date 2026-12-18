// TU 1412 (0xc0ec40..0xc0fc6a, 12 functions; all 12 here).  No source-path string is attributed to
// this TU (only the shared assert helper format and debug prints of rain settings: 'Rain Dir',
// 'directionPeriod', ... in 0xc0ef80).  Reconstruction by render-48.
//
// sub_0c0f680 builds the orthographic camera of the rain occlusion view (INFERRED from its use
// of rain-mgr.cpp's state test): sub_0aac1a0 (render-camera.cpp) fits the camera around a light
// direction, sub_0b99860 (shadow-frustum.cpp) refits it to the render-target size, and
// sub_0aa8850 updates its matrices.
//
// The rest of the TU is rain state: a looping B-spline curve (sub_0c0ee40, control points in this
// TU's .data, not reproduced), the per-view rain wind of sub_0c0ef80, and the intensity accessors
// with their script override (+0x5450.. of g_1a94480).  Evidence: [V] from the image; roles [I].
//
// Not reconstructed: none.  Data not reproduced: g_153cff0 (curve control points).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"
#include "unk/ndlib-fx.h"     // g_17a1290
#include "unk/ndlib-util.h"   // sub_09b1f00
#include "unk/msg.h"           // sub_0c84640
#include "unk/ndphys.h"        // g_1a999a0
#include "unk/startup.h"       // g_177f750

// @func 0x00c0ec40 sym=_ZL11sub_0c0ec40PcmPKcz
// @func 0x00c0ed00 sym=_ZL11sub_0c0ed00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c0ec40, sub_0c0ed00)

// @func 0x00c0ee20
// Fractional part of x through an unsigned 32-bit truncation (callers in TU 1428 / 1429 [V]).
float sub_0c0ee20(float x)
{
    return x - (float)(uint32_t)x;
}

// Control points of the rain-direction curve: 3 * 33 + 1 points of three floats in this TU's .data
// [V 0xc0ee9a].  The values stay in the image (game data); the count is INFERRED from the index
// arithmetic (segment i = n % 33 uses points 3i .. 3i + 3).
extern const float g_153cff0[];

// @func 0x00c0ee40
// Point of a looping curve at parameter t: segment (uint32_t)t % 33 with uniform cubic B-spline
// weights of the fractional part, applied to that segment's four control points; w = 0 (callers
// AddGameRuntimeLights; inlined in sub_0c0ef80 and sub_0c0f960) [V].
Unk_Vec4 sub_0c0ee40(float t)
{
    const uint32_t n = (uint32_t)t;
    const float f = t - (float)n;
    const uint32_t i = n % 33;
    const float f2 = f * f;
    const float f3 = f * f2;
    const float w0 = f2 * 3.0f - f3 - f * 3.0f + 1.0f;
    const float w1 = f3 * 3.0f + f2 * -6.0f + 4.0f;
    const float w2 = (f + (f2 - f3)) * 3.0f + 1.0f;
    const float w3 = f3;
    const float* p0 = &g_153cff0[(3 * i) * 3];
    const float* p1 = &g_153cff0[(3 * i + 1) * 3];
    const float* p2 = &g_153cff0[(3 * i + 2) * 3];
    const float* p3 = &g_153cff0[(3 * i + 3) * 3];
    float r[3];
    for (uint32_t k = 0; k < 3; ++k)
        r[k] = (w0 * p0[k] + w1 * p1[k] + w2 * p2[k] + w3 * p3[k]) * 0.16666667f;
    return Unk_Vec4(_mm_setr_ps(r[0], r[1], r[2], 0.0f));
}

// xyz normalised with the image's rsqrt + one Newton step; w = 0.
static inline __m128 Rn_Normalize3(__m128 v)
{
    __m128 n = _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(v, v)))));
    return _mm_blend_ps(n, _mm_setzero_ps(), 8);
}

// Rain velocity of a curve sample: wind = vel + (s - dir * dot(dir, s)) * scale, s = 0.01 x sample.
static inline __m128 Rn_Wind(__m128 sample, __m128 dir, __m128 vel, float scale)
{
    __m128 s = _mm_mul_ps(sample, _mm_set1_ps(0.01f));
    s = _mm_sub_ps(s, _mm_mul_ps(dir, UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(dir, s)))));
    return _mm_blend_ps(_mm_add_ps(vel, _mm_mul_ps(s, _mm_set1_ps(scale))), _mm_setzero_ps(), 8);
}

// @func 0x00c0ef80
// Per-view rain state (callers 0xc13e20 / 0xc14120, rain-mgr TU 1417: pView = a 0x38-byte view
// entry, pOut = a 0x1660-byte block).  Settings = *(frame +0xe0); state = sub_0c140b0(pRain).
// With settings +0xe6c ('Use light') the state direction is the normalised light direction
// (+0x20..+0x28); otherwise it comes from the rain direction (+0xeb4..+0xebc) and speed (+0xec0)
// plus the curve sub_0c0ee40 (inlined) sampled at time x period (+0xec4) and one time step
// (g_1a999a0 +0x5ec) earlier, scaled by +0xec8; the change goes to pOut +0x1600, the velocities
// to +0x15e0 / +0x15f0, and the view position, -forward and -right to +0x100..+0x123.  The state
// distance is (float)+0xe88 x +0xeb0 + 2 x +0xeac either way.  The values are printed while
// pRain +0x255b is set [V].  Roles [I].
void sub_0c0ef80(uint8_t* pRain, const Unk_RenderViewCtx* pView, uint8_t* pOut)
{
    const uint8_t* s = *(const uint8_t* const*)(sub_09b1f00() + 0xe0);
    uint8_t* pState = sub_0c140b0(pRain);
#define RN_F(off) (*(const float*)(s + (off)))
    const float dist = (float)*(const int32_t*)(s + 0xe88) * RN_F(0xeb0) + (RN_F(0xeac) + RN_F(0xeac));
    if (*(const int32_t*)(s + 0xe6c) != 0) {
        UnkR_Store(*(Unk_Vec4f*)(pState + 0x10), Rn_Normalize3(_mm_setr_ps(RN_F(0x20), RN_F(0x24), RN_F(0x28), 0.0f)));
        *(float*)pState = dist;
        return;
    }
    if (pRain[0x255b]) {
        MsgSetThreadChannel(2);
        sub_0c84640("Rain Dir               %5.3f %5.3f %5.3f\n", (double)RN_F(0xeb4), (double)RN_F(0xeb8),
                    (double)RN_F(0xebc));
        MsgSetThreadChannel(2);
        sub_0c84640("Speed:            %5.3f\n", (double)RN_F(0xec0));
        MsgSetThreadChannel(2);
        sub_0c84640("directionPeriod   %5.3f\n", (double)RN_F(0xec4));
        MsgSetThreadChannel(2);
        sub_0c84640("directionScale    %5.3f\n", (double)RN_F(0xec8));
        MsgSetThreadChannel(2);
        sub_0c84640("Use light:       %d\n", *(const int32_t*)(s + 0xe6c));
    }
    const __m128 dir = Rn_Normalize3(_mm_setr_ps(RN_F(0xeb4), RN_F(0xeb8), RN_F(0xebc), 0.0f));
    const __m128 vel = _mm_mul_ps(_mm_set1_ps(RN_F(0xec0)), dir);
    const float t = sub_0c19650(g_1a999a0);
    const float period = RN_F(0xec4);
    const float scale = RN_F(0xec8);
    const __m128 a = sub_0c0ee40(t * period).m;
    const __m128 b = sub_0c0ee40((t - *(const float*)(g_1a999a0 + 0x5ec)) * period).m;
    UnkR_Store(*(Unk_Vec4f*)(pOut + 0x1600), _mm_mul_ps(_mm_sub_ps(a, b), _mm_set1_ps(period * scale * 5.0f)));
    const __m128 windA = Rn_Wind(a, dir, vel, scale);
    UnkR_Store(*(Unk_Vec4f*)(pOut + 0x15e0), windA);
    *(float*)(pOut + 0x1610) = dist;
    UnkR_Store(*(Unk_Vec4f*)(pState + 0x10), windA);
    *(float*)pState = dist;
    UnkR_Store(*(Unk_Vec4f*)(pOut + 0x15f0), _mm_sub_ps(windA, Rn_Wind(b, dir, vel, scale)));
#undef RN_F
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    float* o = (float*)(pOut + 0x100);
    for (uint32_t k = 0; k < 3; ++k) {
        o[k] = pCam->m_230.m[k];
        o[3 + k] = -pCam->m_220.m[k];
        o[6 + k] = -pCam->m_200.m[k];
    }
}

// @func 0x00c0f5f0
// Copies the vector at +0x2530 out while the flag +0x2520 is set; returns the flag (no caller
// found) [V].  Roles [I].
bool sub_0c0f5f0(const uint8_t* pRain, Unk_Vec4f* pOut)
{
    if (!pRain[0x2520])
        return false;
    *pOut = *(const Unk_Vec4f*)(pRain + 0x2530);
    return true;
}

// @func 0x00c0f610
// Stores a vector at +0x2530 and sets the flag +0x2520 (pair of sub_0c0f5f0; no caller found) [V].
void sub_0c0f610(uint8_t* pRain, const Unk_Vec4f* pVec)
{
    pRain[0x2520] = 1;
    *(Unk_Vec4f*)(pRain + 0x2530) = *pVec;
}

// @func 0x00c0f630
// Rain light direction and distance of this frame: from the frame record at +0x188 of
// sub_09b1f00() (+0x10 vector, +0x00 float), else (0, -1, 0, 0) and 50.0 (caller
// RenderRainOccludersShadowMap) [V].  p and unused are never read.
void sub_0c0f630(uint8_t* p, uint32_t unused, Unk_Vec4f* pOut, float* pOutF)
{
    (void)p;
    (void)unused;
    const uint8_t* pRec = *(const uint8_t* const*)(sub_09b1f00() + 0x188);
    __m128 v;
    if (pRec) {
        v = _mm_loadu_ps((const float*)(pRec + 0x10));
        // The distance is copied as raw bits (mov eax / mov [rbx], eax) [V 0xc0f653].
        memcpy(pOutF, pRec, sizeof(float));
    } else {
        v = _mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f);
        *pOutF = 50.0f;
    }
    UnkR_Store(*pOut, v);
}

// @func 0x00c0f680
// pRain (g_1a94480) is only handed to sub_0c144b0 (rain-mgr.cpp, "rain active" [I]).  The light
// direction and the far distance come from pSettings (+0x8b0 non-zero: far +0x8b4, direction
// +0x8b8..+0x8c0, else far 1.0) and, while it rains, from the per-frame record at +0x188 of
// sub_09b1f00() (far +0x00, direction +0x10; when absent (0, -1, 0) and 50.0).  Callers 0xa3a030,
// 0xa8ecb0, 0xa95470 [V]; they call it only when sub_0a87b20 (rain active or +0x8b0 set) is true.
// ORIGINAL BUG (kept): with neither source the direction is an uninitialised local (the image
// reads whatever xmm0 holds [V 0xc0f6d0]); the callers' guard makes that path unreachable.
// Roles [I]; the type of pSettings is UNRESOLVED.
void sub_0c0f680(void* pRain, void* pOutCam, void* pSrc, const void* pSettingsArg)
{
    const uint8_t* pRainMgr = (const uint8_t*)pRain;
    Unk_RenderCamera* pOut = (Unk_RenderCamera*)pOutCam;
    const Unk_RenderCamera* pSrcCam = (const Unk_RenderCamera*)pSrc;
    const uint8_t* pSettings = (const uint8_t*)pSettingsArg;
    __m128 dir;   // see ORIGINAL BUG above
    float farDist = 1.0f;
    if (pSettings && *(const float*)(pSettings + 0x8b0) != 0.0f) {
        const float* d = (const float*)(pSettings + 0x8b8);
        dir = _mm_setr_ps(d[0], d[1], d[2], 0.0f);
        farDist = *(const float*)(pSettings + 0x8b4);
    }
    if (sub_0c144b0(pRainMgr)) {
        const uint8_t* pRec = *(const uint8_t* const*)(sub_09b1f00() + 0x188);
        if (pRec) {
            dir = _mm_loadu_ps((const float*)(pRec + 0x10));
            farDist = *(const float*)pRec;
        } else {
            dir = _mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f);
            farDist = 50.0f;
        }
    }

    Unk_Vec4f lightDir;
    UnkR_Store(lightDir, _mm_mul_ps(dir, UnkV_RsqrtNR(UnkV_Dot3(dir, dir))));
    Unk_Mat44 light, invLight;
    Unk_Vec4f depthCol, depthInv;
    float halfDepth;
    sub_0aac1a0(pOut, &lightDir, pSrcCam, false, &halfDepth, &light, 0.01f, farDist, 1.0f, &invLight,
                &depthCol, &depthInv, NULL, NULL, NULL, false);

    // INFERRED: the two matrices are passed by value in the source (copied to temporaries).
    Unk_Mat44 lightCopy = light;
    Unk_Mat44 viewCopy = invLight;
    uint32_t width = *(const uint16_t*)(g_17a1290 + 0x46be);
    uint32_t height = *(const uint16_t*)(g_17a1290 + 0x46c0);
    if (width == 0)
        width = 1;
    if (height == 0)
        height = 1;
    Unk_Vec4f corners[8];
    void* pUnused = NULL;
    sub_0b99860(pOut, pSrcCam, width, height, false, false, 0.01f, farDist, 1.0f, 0.0f, &lightCopy,
                &viewCopy, &depthCol, corners, &pUnused, NULL, NULL);
    sub_0aa8850(pOut);
}

// @func 0x00c0f910
// Script override of the rain intensity values (caller $script::use-rain-intensity-values):
// sets +0x5480 and stores a..d at +0x5450.., the vector at +0x5470 and e..g at +0x5460.. [V].
// The order of the stores is the image's.  Roles [I].
void sub_0c0f910(uint8_t* pRain, const Unk_Vec4f* pVec, float a, float b, float c, float d, float e, float f,
                 float g)
{
    pRain[0x5480] = 1;
    float* p = (float*)(pRain + 0x5450);
    p[0] = a;
    p[1] = b;
    p[2] = c;
    p[3] = d;
    *(Unk_Vec4f*)(pRain + 0x5470) = *pVec;
    p[4] = e;
    p[5] = f;
    p[6] = g;
}

// @func 0x00c0f960
// Rain intensity of a screen (no caller found): the script override (+0x5480, values at
// +0x5450..) or, while g_1a85e50 +0xe60 is set and screen <= g_177f750 +0x88, the settings of
// g_1a85e50 (+0xe88 / +0xe94 as integers, +0xeac, +0xec0, +0xec4, +0xed0); else 0.  Base
// = s54 x scale x 0.1 plus scale x s60 x 0.5 x |curve(t x s64 x s58 x s54 x 0.1 / (3 x s5c + 0.1))|,
// with t from sub_0c19650(g_1a999a0) and the curve sub_0c0ee40 (inlined) [V].  Roles [I].
float sub_0c0f960(const uint8_t* pRain, uint32_t screen)
{
    const float t = sub_0c19650(g_1a999a0);
    float s54, s58;
    const float *pScale, *p60, *p5c, *p64;
    if (pRain[0x5480]) {
        s54 = *(const float*)(pRain + 0x5454);
        s58 = *(const float*)(pRain + 0x5458);
        pScale = (const float*)(pRain + 0x5450);
        p60 = (const float*)(pRain + 0x5460);
        p5c = (const float*)(pRain + 0x545c);
        p64 = (const float*)(pRain + 0x5464);
    } else {
        if (*(const uint32_t*)((const uint8_t*)&g_177f750 + 0x88) < screen)
            return 0.0f;
        if (*(const int32_t*)(g_1a85e50 + 0xe60) == 0)
            return 0.0f;
        s54 = (float)*(const int32_t*)(g_1a85e50 + 0xe88);
        s58 = (float)*(const int32_t*)(g_1a85e50 + 0xe94);
        pScale = (const float*)(g_1a85e50 + 0xed0);
        p60 = (const float*)(g_1a85e50 + 0xec0);
        p5c = (const float*)(g_1a85e50 + 0xeac);
        p64 = (const float*)(g_1a85e50 + 0xec4);
    }
    const float scale = *pScale;
    const float x = t * *p64 * (s58 * s54 * (1.0f / (3.0f * *p5c + 0.1f)) * 0.1f);
    const __m128 v = sub_0c0ee40(x).m;
    const float len = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(v, v)))));
    return s54 * (scale * 0.1f) + scale * *p60 * 0.5f * len;
}

// @func 0x00c0fbf0
// Rain amount clamped to [0, 1] (caller 0x711420 with screen 0, alt 1): the script override
// +0x5468 (+0x5480 set), else +0x5488 (alt) / +0x5484 while their flags +0x548d / +0x548c are set,
// else g_1a85e50 +0xf10 while +0xe60 is set and screen <= g_177f750 +0x88; else 0 (unclamped
// return of 0.0) [V].  Roles [I].
float sub_0c0fbf0(const uint8_t* pRain, uint32_t screen, bool alt)
{
    const float* p;
    if (pRain[0x5480])
        p = (const float*)(pRain + 0x5468);
    else if (alt && pRain[0x548d])
        p = (const float*)(pRain + 0x5488);
    else if (!alt && pRain[0x548c])
        p = (const float*)(pRain + 0x5484);
    else {
        if (*(const uint32_t*)((const uint8_t*)&g_177f750 + 0x88) < screen)
            return 0.0f;
        if (*(const int32_t*)(g_1a85e50 + 0xe60) == 0)
            return 0.0f;
        p = (const float*)(g_1a85e50 + 0xf10);
    }
    const float v = (*p > 0.0f) ? *p : 0.0f;
    return (v < 1.0f) ? v : 1.0f;
}
