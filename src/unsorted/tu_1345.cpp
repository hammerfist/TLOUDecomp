// TU 1345 (0xb9a6c0..0xb9f6e7, 22 functions; 22 here).  No source-path string is attributed to
// this TU (its only own string is the debug print 'Cascaded Dist: ...' in 0xb9b190).
// Reconstruction by render-48.
//
// The TU drives the sun shadow cascades of g_1a7b050 (render-mgr.cpp's RenderSunlightShadow
// reads the same fields).  sub_0b9b630 fits one orthographic camera around the light direction
// for the whole view (render-camera.cpp's sub_0aac1a0), refits it per cascade
// (shadow-frustum.cpp's sub_0b99860) and fills the shader constants of the cascades.
//
// The rest of the TU: one-time set-up and static initialiser of g_1a7b050 (0xb9a8a0, 0xb9f6a0),
// the cascade split distances (0xb9ab20, 0xb9b190) and their render-settings blend (0xb9ac70),
// the sun-scatter and sky constant blocks (0xb9da00, 0xb9d0c0), the shadow pass and its
// screen-space resolve (0xb9f2a0, 0xb9f0a0) and the cascade outline draw (0xb9f550).
// Evidence: [V] from the image, [I] for roles.  Agent: render-48.
//
// render-53 added the last two: 0xb9c340 (the resolve constants: cascade data copied from
// Unk_SunShadowConsts, each cascade's texture matrix inverted with sub_0cd0c90) and 0xb9df20 (the
// compute-shader resolve that sub_0b9f2a0 selects with g_181a770 +0x20c); 22 of 22 functions.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"
#include "unk/ndlib-fx.h"   // g_17a1290
#include "unk/msg.h"        // sub_0c84640
#include "unk/level.h"      // sub_0c81270
#include "unk/corelib-memory.h"   // operator new (size, context, align)
#include "unk/camera.h"          // g_172db10 (render-53)

// @func 0x00b9a6c0 sym=_ZL11sub_0b9a6c0PcmPKcz
// @func 0x00b9a780 sym=_ZL11sub_0b9a780PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b9a6c0, sub_0b9a780)

// The sun shadow object g_1a7b050 as this TU uses it (fields [V] at the offsets given; roles [I];
// the full size is UNRESOLVED: render-mgr.cpp also reads +0x460 and +0x530).
struct Unk_SunShadow
{
    uint8_t             m_00;        // +0x000 set when settings +0xf0 / +0x46c changed this frame
    uint8_t             m_01;        // +0x001 light direction inside the view frustum
    uint8_t             pad_02[0xe];
    Unk_Vec4f           m_10;        // +0x010 light direction (w 0)
    Unk_Vec4f           m_20;        // +0x020 previous up axis (sub_0aac1a0's pPrevUp)
    Unk_RenderCamera*   m_30[8];     // +0x030 cascade cameras
    void*               m_70[8];     // +0x070 passed to sub_0b99860, which never reads it
    uint32_t            m_b0;        // +0x0b0 number of cascades
    float               m_b4[9];     // +0x0b4 split distances (m_b0 + 1 used)
    uint8_t             pad_d8[8];
    Unk_ShadowSnapCache m_e0[8];     // +0x0e0 per-cascade box caches
    uint8_t             pad_460[0x80];
    Unk_Vec4f*          m_4e0;       // +0x4e0 8 corners per cascade
    uint8_t             pad_4e8[8];
    Unk_Mat44           m_4f0;       // +0x4f0 world to clip of the whole-view light camera
};

// Shader constants filled by sub_0b9b630 (the caller's stack buffer, later handed to
// sub_0abb3e0 [V 0xa8fa58]).  Fields [V]; roles [I].
struct Unk_SunShadowConsts
{
    float     m_00[8];       // +0x000 cascade far distance (clamped to settings +0xf0)
    float     m_20[8][4];    // +0x020 per cascade: 1 / projection z scale, view depth - half of it
    float     m_a0[8][4];    // +0x0a0 per cascade: half |x / y scale|, x / y scale relative to cascade 0
    Unk_Vec4f m_120[8][3];   // +0x120 per cascade: world to shadow-map columns (u, v, depth)
    Unk_Vec4f m_2a0;         // +0x2a0 depth range and bias terms
    uint32_t  m_2b0;         // +0x2b0 settings +0x40c
    uint32_t  m_2b4;         // +0x2b4 g_181a770 +0x20c
};

// .data of this TU [V 0xb9bb14, 0xb9c271..0xb9c2b5]: a 40.0 distance cap, then the settings
// +0xf0 / +0x46c values seen last frame (-1 initially).  File statics: INFERRED.  The cap has
// external linkage: the image reads it through a GOT load (lea after relaxation) and never folds
// it [V 0xb9aa70, 0xb9bb14], while the two others are addressed directly.
float g_153b9e0 = 40.0f;
static float s_153b9e4 = -1.0f;
static float s_153b9e8 = -1.0f;

// Same-TU functions used before their definitions (address order).
void  sub_0b9f0a0(uint8_t* p, Unk_GfxContext* pCtx, void* a, const void* pUnused, Unk_RenderViewCtx* pView,
                  uint8_t* pFrame);

// Splits m_b4[1..count] = f * m_b4[i] / m_b4[count] (the image peels i = 1 as (f + f) / m_b4[count]
// for a 2.0 seed) [V 0xb9b257..0xb9b29b, 0xb9b458..0xb9b48b, 0xb9b50b..0xb9b561].
static inline void Ss_ScaleSplits(Unk_SunShadow* p, uint32_t count, float f)
{
    for (uint32_t i = 1; i <= count; ++i)
        p->m_b4[i] = f * p->m_b4[i] / p->m_b4[count];
}

// Unused split slots repeat the last split [V 0xb9b594..0xb9b5c3, 0xb9b48f..0xb9b4e5].
static inline void Ss_FillSplits(Unk_SunShadow* p, uint32_t count)
{
    for (uint32_t i = count + 1; i <= 8; ++i)
        p->m_b4[i] = p->m_b4[p->m_b0];
}

// @func 0x00b9a8a0
// One-time set-up of the sun-shadow object (caller GameInitInternal with &g_1a7b050 [V 0xd1c7]):
// per cascade a render camera (0x290 bytes, allocation context 0x36, constructor inlined) unless
// already present, a 0x480-byte point buffer (+0x460, context 0xf) wrapped in a dynamic stream
// (+0x4a0: format 0x32, 0x90 elements of 8 bytes) and a reset snap cache; then 0x400 bytes of
// cascade corners (+0x4e0, context 0x36) unless present, and a zero previous up axis [V].
// ORIGINAL BUG (kept): the point buffers are allocated again on every call without a NULL test,
// unlike the cameras and the corners [V 0xb9a959]; there is only one caller.
void sub_0b9a8a0(uint8_t* pShadow)
{
    Unk_SunShadow* p = (Unk_SunShadow*)pShadow;
    for (uint32_t i = 0; i < 8; ++i) {
        if (p->m_30[i] == NULL) {
            Unk_AllocContext ctx;
            ctx.field_00 = 0x36;
            p->m_30[i] = new (&ctx, 16) Unk_RenderCamera();
        }
        Unk_AllocContext ctxPts;
        ctxPts.field_00 = 0xf;
        void* pPoints = sub_0c812c0(0x480, &ctxPts, 16);
        *(void**)(pShadow + 0x460 + i * 8) = pPoints;
        Unk_AllocContext ctxBuf;
        ctxBuf.field_00 = 0x32;
        sub_0b492c0((void**)(pShadow + 0x4a0 + i * 8), NULL, &ctxBuf, pPoints, 0x90, 8, 7, 0, 0);
        Unk_ShadowSnapCache* c = &p->m_e0[i];
        c->m_54 = -1.0e10f;
        c->m_58 = -1.0e10f;
        UnkR_Store(c->m_10, _mm_set1_ps(-1.0e10f));
        c->m_5c = 0;
        c->m_60 = 0;
        UnkR_Store(c->m_20, _mm_set1_ps(1.0e10f));
        UnkR_Store(c->m_30, _mm_set1_ps(-1.0e10f));
    }
    if (p->m_4e0 == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x36;
        p->m_4e0 = (Unk_Vec4f*)sub_0c812c0(0x400, &ctx, 16);
    }
    UnkR_Store(p->m_20, _mm_setzero_ps());
}

// @func 0x00b9aa70
// The 40.0 cap of this TU's data, lowered to settings +0xf0 (no caller found; the same minimum is
// inlined in sub_0b9b630).  rdi is not read [V].
float sub_0b9aa70(uint8_t* pShadow, const Unk_1a88070* pSettings)
{
    (void)pShadow;
    const float f = *(const float*)((const uint8_t*)pSettings + 0xf0);
    return (g_153b9e0 < f) ? g_153b9e0 : f;
}

// @func 0x00b9aa90
// Shadow distance: settings +0xf0 (caller BeginFrame).  rdi is not read [V].
float sub_0b9aa90(uint8_t* p, const Unk_1a88070* pSettings)
{
    (void)p;
    return *(const float*)((const uint8_t*)pSettings + 0xf0);
}

// @func 0x00b9aaa0
// Near / far of the shadowed range of a view (caller 0xa666a0): near = max(0.5 x camera near,
// 0.01), far = min(settings +0xf0, settings +0x1038, camera far), at least near + 0.01; the image
// stores *pFar after each step [V].  rdi is not read.
void sub_0b9aaa0(uint8_t* pShadow, float* pNear, float* pFar, const Unk_RenderViewCtx* pView)
{
    (void)pShadow;
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    const uint8_t* pSet = (const uint8_t*)pView->m_10;
    const float n = pCam->m_248 * 0.5f;
    *pNear = (n > 0.01f) ? n : 0.01f;
    const float f0 = *(const float*)(pSet + 0xf0);
    const float f1038 = *(const float*)(pSet + 0x1038);
    *pFar = (f0 < f1038) ? f0 : f1038;
    *pFar = (*pFar < pCam->m_24c) ? *pFar : pCam->m_24c;
    const float minFar = 0.01f + *pNear;
    *pFar = (*pFar > minFar) ? *pFar : minFar;
}

// @func 0x00b9ab20
// Three split distances ending at farDist (no caller found; the same logic is inlined in
// sub_0b9b190): settings +0x3a8 / +0x3ac (settings +0x39c set) clamped to be non-decreasing and at
// most farDist, else the 2 / 4 / 9 series scaled so that split count - 1 lands on farDist.  The
// tail from count - 1 (0 when count < 2) is filled with farDist [V].
// ORIGINAL BUG (kept): without settings +0x39c and count > 3 the scaling loop reads and writes
// past the three floats (the image does the same [V 0xb9ab80]); the tail is then left alone.
void sub_0b9ab20(float* pOut, const Unk_1a88070* pSettings, int32_t count, float farDist)
{
    const uint8_t* pSet = (const uint8_t*)pSettings;
    if (*(const int32_t*)(pSet + 0x39c) != 0) {
        float a, b;
        if ((uint32_t)count <= 1) {
            pOut[0] = farDist;
            a = farDist;
            b = farDist;
        } else {
            a = *(const float*)(pSet + 0x3a8);
            pOut[0] = a;
            b = ((uint32_t)count < 3) ? farDist : *(const float*)(pSet + 0x3ac);
        }
        b = (b < farDist) ? b : farDist;
        pOut[2] = farDist;
        a = (a < b) ? a : b;
        pOut[1] = b;
        pOut[0] = a;
    } else {
        pOut[0] = 2.0f;
        pOut[1] = 4.0f;
        pOut[2] = 9.0f;
        if (count != 0) {
            const uint32_t last = (uint32_t)count - 1;
            for (uint32_t i = 0; i <= last; ++i)
                pOut[i] = farDist * pOut[i] / pOut[last];
        }
    }
    int32_t start = 0;
    if (count >= 2) {
        if (count > 3)
            return;
        start = count - 1;
    }
    for (int32_t i = start; i < 3; ++i)
        pOut[i] = farDist;
}

// @func 0x00b9ac70
// Shadow part of the render-settings blend (tail call of sub_0be2550, render-settings.cpp, with
// &g_1a7b050 as pShadow, which is not read [V 0xbe3b10]).  Only with g_1524a70 +0xd8 set and all
// three blocks present: pOut +0xf0 = lerp(pA, pB, t) of the cascade distance (0 for a block with
// no cascades), and the cascade count (at most 3), +0x348 / +0x34c (0.99999 / -0.001 when the
// block's +0x38c is set) and +0x3b8..+0x3c0 come from the block with the larger distance (pB on
// a tie); its splits are expanded with sub_0b9ab20 (inlined in the image) into +0x3a8..+0x3b0,
// +0x39c is set, +0x38c cleared and +0x3b4 set to -10000 (the "no max override" value that
// sub_0b9b190 tests) [V].  Roles [I].
void sub_0b9ac70(uint8_t* pShadow, Unk_1a88070* pOut, const Unk_1a88070* pA, const Unk_1a88070* pB, float t)
{
    (void)pShadow;
    if (pB == NULL || pA == NULL || pOut == NULL || !((const uint8_t*)&g_1524a70)[0xd8])
        return;
    uint8_t* o = (uint8_t*)pOut;
    const uint8_t* a = (const uint8_t*)pA;
    const uint8_t* b = (const uint8_t*)pB;
    const int32_t rawA = *(const int32_t*)(a + 0x390);
    const int32_t rawB = *(const int32_t*)(b + 0x390);
    const int32_t nA = (rawA < 4) ? rawA : 3;
    const int32_t nB = (rawB < 4) ? rawB : 3;
    const float fA = (nA > 0) ? *(const float*)(a + 0xf0) : 0.0f;
    const float fB = (nB > 0) ? *(const float*)(b + 0xf0) : 0.0f;
    float a348 = 0.99999f, a34c = -0.001f;
    if (*(const int32_t*)(a + 0x38c) == 0) {
        a348 = *(const float*)(a + 0x348);
        a34c = *(const float*)(a + 0x34c);
    }
    float b348 = 0.99999f, b34c = -0.001f;
    if (*(const int32_t*)(b + 0x38c) == 0) {
        b348 = *(const float*)(b + 0x348);
        b34c = *(const float*)(b + 0x34c);
    }
    *(int32_t*)(o + 0x38c) = 0;
    *(int32_t*)(o + 0x39c) = 1;
    *(float*)(o + 0xf0) = (1.0f - t) * fA + fB * t;
    float splits[3];
    const uint8_t* src;
    if (fA > fB) {
        sub_0b9ab20(splits, pA, nA, fA);
        *(int32_t*)(o + 0x390) = nA;
        *(float*)(o + 0x348) = a348;
        *(float*)(o + 0x34c) = a34c;
        src = a;
    } else {
        sub_0b9ab20(splits, pB, nB, fB);
        *(int32_t*)(o + 0x390) = nB;
        *(float*)(o + 0x348) = b348;
        *(float*)(o + 0x34c) = b34c;
        src = b;
    }
    *(uint32_t*)(o + 0x3b8) = *(const uint32_t*)(src + 0x3b8);
    *(uint32_t*)(o + 0x3bc) = *(const uint32_t*)(src + 0x3bc);
    *(uint32_t*)(o + 0x3c0) = *(const uint32_t*)(src + 0x3c0);
    *(float*)(o + 0x3a8) = splits[0];
    *(float*)(o + 0x3ac) = splits[1];
    *(float*)(o + 0x3b0) = splits[2];
    *(float*)(o + 0x3b4) = -10000.0f;
}

// @func 0x00b9b190
// Cascade count (m_b0) and split distances (m_b4[0..8]) for this frame (caller sub_0b9b630).
// near = max(0.5 x camera near, 0.01).  With g_1524a70 +0xd8 set (INFERRED: a fixed-split mode):
// frame +0x170 == 2 gives 6 cascades on the 2 / 4 / 8 / 16 / 32 / 64 series (none when settings
// +0x390 <= 0); otherwise min(settings +0x390, 3) cascades from settings +0x3a8.. (+0x39c set) or
// the 2 / 4 / 9 series, the last split forced to settings +0xf0 unless +0x3b4 is -10000; then the
// splits are printed while g_1526120 +0x6a is set.  Otherwise: at most 3 cascades up to
// far = max(min(settings +0xf0, settings +0x1038, camera far), near + 0.01), from settings
// +0x3a8.. (+0x39c set; equal or decreasing splits dropped) or the 2 / 4 / 9 / 16 / 36 / 64 / 121
// / 256 series.  Unused slots repeat the last split.
// ORIGINAL BUG (kept): with settings +0x39c the splits are clamped to [near, far] into a local
// array of which only element 0 is used [V 0xb9b370..0xb9b397].
void sub_0b9b190(uint8_t* pShadow, const Unk_RenderViewCtx* pView, uint8_t* pFrame)
{
    Unk_SunShadow* p = (Unk_SunShadow*)pShadow;
    sub_0abb180(pView);   // result unused [V 0xb9b1ab]
    const uint8_t* pSet = (const uint8_t*)pView->m_10;
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    const float nearA = pCam->m_248 * 0.5f;
    const float nearD = (nearA > 0.01f) ? nearA : 0.01f;

    if (((const uint8_t*)&g_1524a70)[0xd8]) {
        const float f = *(const float*)(pSet + 0xf0);
        p->m_b4[0] = nearD;
        const int32_t n = *(const int32_t*)(pSet + 0x390);
        uint32_t count;
        if (*(const int32_t*)(pFrame + 0x170) == 2) {
            count = (n > 0) ? 6 : 0;
            p->m_b0 = count;
            static const float kSeries6[6] = { 2.0f, 4.0f, 8.0f, 16.0f, 32.0f, 64.0f };
            for (uint32_t i = 0; i < 6; ++i)
                p->m_b4[1 + i] = kSeries6[i];
            if (n > 0)
                Ss_ScaleSplits(p, count, f);
        } else {
            count = (n < 4) ? (uint32_t)n : 3;
            p->m_b0 = count;
            if (*(const int32_t*)(pSet + 0x39c) != 0) {
                p->m_b4[1] = *(const float*)(pSet + 0x3a8);
                p->m_b4[2] = *(const float*)(pSet + 0x3ac);
                p->m_b4[3] = *(const float*)(pSet + 0x3b0);
            } else {
                p->m_b4[1] = 2.0f;
                p->m_b4[2] = 4.0f;
                p->m_b4[3] = 9.0f;
                if (count)
                    Ss_ScaleSplits(p, count, f);
            }
            if (*(const float*)(pSet + 0x3b4) != -10000.0f)
                p->m_b4[count] = f;
        }
        Ss_FillSplits(p, count);
        if (count && g_1526120[0x6a]) {
            MsgSetThreadChannel(2);
            sub_0c84640("Cascaded Dist: %f, %f, %f, max %f\n", (double)p->m_b4[1], (double)p->m_b4[2],
                        (double)p->m_b4[3], (double)f);
        }
        return;
    }

    const float f0 = *(const float*)(pSet + 0xf0);
    const float f1038 = *(const float*)(pSet + 0x1038);
    float farD = (f0 < f1038) ? f0 : f1038;
    farD = (farD < pCam->m_24c) ? farD : pCam->m_24c;
    const int32_t n = *(const int32_t*)(pSet + 0x390);
    const uint32_t c = (uint32_t)((n < 5) ? n : 4);
    uint32_t count = (c < 3) ? c : 3;
    p->m_b0 = count;
    if (count == 0)
        return;
    const float minFar = nearD + 0.01f;
    p->m_b4[0] = nearD;
    if (!(farD > minFar))
        farD = minFar;
    if (*(const int32_t*)(pSet + 0x39c) != 0 && count <= 4) {
        p->m_b4[1] = *(const float*)(pSet + 0x3a8);
        p->m_b4[2] = *(const float*)(pSet + 0x3ac);
        p->m_b4[3] = *(const float*)(pSet + 0x3b0);
        p->m_b4[4] = *(const float*)(pSet + 0x3b4);
        p->m_b4[count] = farD;
        float clamped[5];   // see ORIGINAL BUG above
        for (uint32_t i = 0; i <= count; ++i) {
            float v = (p->m_b4[i] < farD) ? p->m_b4[i] : farD;
            clamped[i] = (v > nearD) ? v : nearD;
        }
        p->m_b4[0] = clamped[0];
        uint32_t j = 0;
        for (uint32_t i = 1; i <= count; ++i) {
            if (p->m_b4[i] > p->m_b4[i - 1])
                p->m_b4[++j] = p->m_b4[i];
        }
        p->m_b0 = j;
        if (j == 0)
            return;
        count = j;
    } else {
        static const float kSeries8[8] = { 2.0f, 4.0f, 9.0f, 16.0f, 36.0f, 64.0f, 121.0f, 256.0f };
        for (uint32_t i = 0; i < 8; ++i)
            p->m_b4[1 + i] = kSeries8[i];
        Ss_ScaleSplits(p, count, farD);
    }
    Ss_FillSplits(p, count);
}

static inline float Ss_Lane0Recip(float x)
{
    return _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(x)));
}

// @func 0x00b9b630
// Sun shadow cascades for one frame (caller render-mgr.cpp 0xa8ecb0 with p = &g_1a7b050 and
// pFrame = sub_09b1f00()) [V].  Steps:
//   1. m_10 = the light direction; m_01 = whether it lies inside the view frustum (its view-space
//      x / z and y / z within the projection's 1 / scale).
//   2. One orthographic camera around the direction that covers the whole view up to the last
//      split (sub_0aac1a0, depth smoothed, m_01 choosing the up reference); its matrices and depth
//      column are frozen in statics while frame +0xe8 -> +0x152 is set.  m_4f0 = its world to clip.
//   3. Per cascade i < m_b0: unless a hi-res capture pass is running (g_181a770 +0x490), the
//      cascade camera is refitted by sub_0b99860 (from 0 when the direction is outside the frustum
//      and the split is beyond the 40.0 cap, the far split raised to the cap, target size by frame
//      +0x170); the constants of the cascade come from its camera.  Cascades >= m_b0 copy the last.
//   4. Depth range constants, change detection of settings +0xf0 / +0x46c (m_00), and the
//      override of cascade 0's +0x20 / +0xa0 rows when g_181a770 +0x20c is clear or +0x20f set.
// ORIGINAL BUG (kept): for cascades >= m_b0 the view depth (dots[i]) is never written, so
// m_20[i][1] is computed from an uninitialised value [V: no store to rbp-0x390 + i*4 on that path].
void sub_0b9b630(uint8_t* pShadow, uint8_t* pConstsBuf, const Unk_Vec4f* pDir,
                 const Unk_RenderViewCtx* pView, uint8_t* pFrame)
{
    Unk_SunShadow* p = (Unk_SunShadow*)pShadow;
    Unk_SunShadowConsts* pC = (Unk_SunShadowConsts*)pConstsBuf;
    const __m128 zero = _mm_setzero_ps();

    UnkR_Store(p->m_10, _mm_blend_ps(zero, UnkR_Load(*pDir), 7));
    const Unk_RenderCamera* pViewCam = sub_0abb180(pView);
    const uint8_t* pSet = (const uint8_t*)pView->m_10;
    sub_0b9b190(pShadow, pView, pFrame);

    // 1. Is the light direction inside the view frustum?
    const __m128 dir = UnkR_Load(p->m_10);
    const float sx = pViewCam->m_080.row[0].m[0];
    const float sy = pViewCam->m_080.row[1].m[1];
    __m128 v = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(dir), pViewCam->m_040.row[0].m),
                          _mm_mul_ps(UnkV_Splat1(dir), pViewCam->m_040.row[1].m));
    v = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(dir), pViewCam->m_040.row[2].m), v);
    v = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(dir), pViewCam->m_040.row[3].m), v);
    v = _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3(v, v)));
    p->m_01 = 0;
    bool inside = false;
    float vv[4];
    _mm_storeu_ps(vv, v);
    if (vv[2] != 0.0f) {
        const __m128 v3 = _mm_blend_ps(v, zero, 8);
        float t[4];
        _mm_storeu_ps(t, _mm_mul_ps(v3, UnkV_RecipNR(UnkV_Splat2(v3))));
        if (fabsf(Ss_Lane0Recip(sx)) > fabsf(t[0]) && fabsf(Ss_Lane0Recip(sy)) > fabsf(t[1])) {
            inside = true;
            p->m_01 = 1;
        }
    }

    // 2. Whole-view light camera.
    Unk_RenderCamera lightCam;
    Unk_Vec4f lightDir = p->m_10;
    Unk_Mat44 light, invLight;
    Unk_Vec4f depthCol, depthInv;
    float halfDepth;
    sub_0aac1a0(&lightCam, &lightDir, pViewCam, true, &halfDepth, &light, 0.01f, p->m_b4[p->m_b0], 1.0f,
                &invLight, &depthCol, &depthInv, NULL, NULL, &p->m_20, inside);
    static Unk_Mat44 s_light;       // 0x1a7b590, guard 0x1a7b5d0
    static Unk_Mat44 s_invLight;    // 0x1a7b5e0, guard 0x1a7b620
    static Unk_Vec4 s_depthCol;     // 0x1a7b630, guard 0x1a7b640
    const uint8_t* pFrameSet = *(uint8_t* const*)(pFrame + 0xe8);
    if (pFrameSet[0x152]) {
        light = s_light;
        invLight = s_invLight;
        UnkR_Store(depthCol, s_depthCol.m);
    } else {
        s_light = light;
        s_invLight = invLight;
        s_depthCol = Unk_Vec4(UnkR_Load(depthCol));
    }
    p->m_4f0 = lightCam.m_0c0;

    // 3. Cascades.
    float dots[8];
    for (uint32_t i = 0; i < 8; ++i) {
        const uint32_t count = p->m_b0;
        if (i >= count) {
            const uint32_t j = count ? count - 1 : 0;
            pC->m_120[i][0] = pC->m_120[j][0];
            pC->m_120[i][1] = pC->m_120[j][1];
            pC->m_120[i][2] = pC->m_120[j][2];
            pC->m_00[i] = pC->m_00[j];
            for (uint32_t k = 0; k < 4; ++k)
                pC->m_a0[i][k] = pC->m_a0[j][k];
            pC->m_20[i][0] = pC->m_20[j][0];
            continue;
        }
        const float cap = (g_153b9e0 < *(const float*)(pSet + 0xf0)) ? g_153b9e0 : *(const float*)(pSet + 0xf0);
        const bool beyond = p->m_01 ? (p->m_b4[i] > cap) : false;
        const float nearD = (i != 0) ? p->m_b4[i] : 0.0f;
        const float farD = p->m_b4[i + 1];
        const int32_t passes = *(const int32_t*)(g_181a770 + 0x490);
        if (passes <= 0 || !((uint32_t)passes < (uint32_t)sub_0aebcd0((const Unk_RenderOptions*)g_181a770))) {
            float farArg = farD;
            if (beyond) {
                const float c2 = (g_153b9e0 < *(const float*)(pSet + 0xf0)) ? g_153b9e0 : *(const float*)(pSet + 0xf0);
                farArg = (farD > c2) ? farD : c2;
            }
            const float a = *(const float*)(g_1a85e50 + 0x45c);
            const float b = *(const float*)(g_1a85e50 + 0x294);
            const float zPad = (a > b) ? a : b;
            const int32_t mode = *(const int32_t*)(pFrame + 0x170);
            uint32_t width, height;
            if (mode == 2) {
                width = 0x1000;
                height = 0x800;
            } else {
                width = (mode == 1) ? *(const uint32_t*)(g_17a1290 + 0x7a44) : 0xa00;
                height = (mode == 1) ? *(const uint32_t*)(g_17a1290 + 0x7a48) : 0x500;
            }
            // INFERRED: the two matrices are passed by value in the source (copied to temporaries).
            Unk_Mat44 lightCopy = light;
            Unk_Mat44 viewCopy = invLight;
            sub_0b99860(p->m_30[i], pViewCam, width, height, pFrameSet[0x152] != 0, false,
                        beyond ? 0.0f : nearD, farArg, 1.1f, zPad, &lightCopy, &viewCopy,
                        pFrameSet[0x21b] ? NULL : &depthCol, p->m_4e0 + i * 8, &p->m_70[i], &p->m_e0[i], NULL);
        }

        const Unk_RenderCamera* pCam = p->m_30[i];
        dots[i] = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(
            _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), UnkR_Load(pCam->m_230), 7), UnkR_Load(*pDir))));
        // World to shadow-map columns of the cascade's world-to-clip matrix (u = 0.5 x + 0.5 w,
        // v = -0.5 y + 0.5 w, depth z) [V 0xb9be75..0xb9bf44].
        float m[4][4];
        for (uint32_t r = 0; r < 4; ++r)
            _mm_storeu_ps(m[r], pCam->m_0c0.row[r].m);
        const __m128 halfW = _mm_setr_ps(0.0f, 0.0f, 0.0f, 0.5f);
        UnkR_Store(pC->m_120[i][0], _mm_add_ps(_mm_mul_ps(_mm_setr_ps(m[0][0], m[1][0], m[2][0], m[3][0]),
                                                          _mm_set1_ps(0.5f)), halfW));
        UnkR_Store(pC->m_120[i][1], _mm_add_ps(_mm_mul_ps(_mm_setr_ps(m[0][1], m[1][1], m[2][1], m[3][1]),
                                                          _mm_set1_ps(-0.5f)), halfW));
        UnkR_Store(pC->m_120[i][2], _mm_setr_ps(m[0][2], m[1][2], m[2][2], m[3][2]));
        const float splitFar = p->m_b4[i + 1];
        const float setFar = *(const float*)(pSet + 0xf0);
        pC->m_00[i] = (splitFar < setFar) ? splitFar : setFar;

        // Projection scales of the cascade (m_080 row 0 x, row 1 y, row 2 z).
        const float px = pCam->m_080.row[0].m[0];
        const float py = pCam->m_080.row[1].m[1];
        if (i != 0) {
            pC->m_a0[i][2] = px * Ss_Lane0Recip(pC->m_a0[0][2]);
            pC->m_a0[i][3] = py * Ss_Lane0Recip(pC->m_a0[0][3]);
        } else {
            pC->m_a0[0][2] = px;
            pC->m_a0[0][3] = py;
        }
        pC->m_a0[i][0] = fabsf(px) * 0.5f;
        pC->m_a0[i][1] = fabsf(py) * 0.5f;
        pC->m_20[i][0] = Ss_Lane0Recip(pCam->m_080.row[2].m[2]);
    }
    pC->m_a0[0][2] = 1.0f;
    pC->m_a0[0][3] = 1.0f;

    // 4. Depth range constants.
    const float s464 = *(const float*)(pSet + 0x464);
    const float lo = *(const float*)(pSet + 0x458);
    const float hi = *(const float*)(pSet + 0x45c);
    const float s474 = *(const float*)(pSet + 0x474);
    float texel = (s464 < s474) ? s464 : s474;
    const int32_t mode = *(const int32_t*)(pFrame + 0x170);
    float size;
    if (mode == 2)
        size = 4096.0f;
    else if (mode == 1)
        size = (float)(uint64_t)*(const uint32_t*)(g_17a1290 + 0x7a44);
    else
        size = 2560.0f;
    texel = texel / size;
    float bias = 0.0f;
    if (s464 != 0.0f)
        bias = texel * (*(const float*)(pSet + 0x460) / s464);
    const float range = hi - lo;
    UnkR_Store(pC->m_2a0, _mm_setr_ps(1.0f / range, -lo / range, texel - bias, bias));
    for (uint32_t i = 0; i < 8; ++i)
        pC->m_20[i][1] = dots[i] - 0.5f * pC->m_20[i][0];
    pC->m_2b0 = *(const uint32_t*)(pSet + 0x40c);
    pC->m_2b4 = g_181a770[0x20c];

    // Change detection of settings +0xf0 / +0x46c.
    p->m_00 = 0;
    const float curF0 = *(const float*)(pSet + 0xf0);
    const uint8_t* pSet2 = (const uint8_t*)pView->m_10;   // reloaded [V 0xb9c283]
    if (s_153b9e4 != curF0 || s_153b9e8 != *(const float*)(pSet2 + 0x46c))
        p->m_00 = 1;
    s_153b9e4 = curF0;
    s_153b9e8 = *(const float*)(pSet2 + 0x46c);

    if (!g_181a770[0x20c] || g_181a770[0x20f]) {
        float x, y;
        if (*(const int32_t*)(pSet + 0x38c) != 0) {
            x = 0.99999f;
            y = -0.001f;
        } else {
            x = *(const float*)(pSet + 0x348);
            y = *(const float*)(pSet + 0x34c);
        }
        _mm_storeu_ps(pC->m_20[0], _mm_setr_ps(x, y, 0.0f, 0.0f));
        _mm_storeu_ps(pC->m_a0[0], _mm_setr_ps(0.0005859375f, 0.000347222231f, 1.0f, 1.0f));
    }
}

// Pixel-shader constant block built by sub_0b9c340 (0x530 bytes from the dynamic constant
// allocator at g_1a75f30 +0x510).  Fields [V 0xb9c3a3..0xb9d098]; roles [I].  File-local overlay:
// no other TU is known to touch it.
struct Unk_SunShadowPsConsts
{
    float     m_000[8];        // +0x000 min(cascade far distance, settings +0xf0)
    uint32_t  m_020[8];        // +0x020 settings +0x3b8 / +0x3bc / +0x3c0, then +0x3c0 or +0x3c4
    Unk_Vec4f m_040[8];        // +0x040 Unk_SunShadowConsts::m_20 copied
    Unk_Vec4f m_0c0[8];        // +0x0c0 Unk_SunShadowConsts::m_a0 copied
    Unk_Vec4f m_140[8][3];     // +0x140 per cascade: view-camera +0x180 matrix x cascade texture matrix
    Unk_Vec4f m_2c0[8][3];     // +0x2c0 per cascade: inverse texture matrix x view-camera +0x1c0 matrix
    Unk_Vec4f m_440;           // +0x440 (1, 0, 0.5, -0.8660254)
    Unk_Vec4f m_450;           // +0x450 (0.5, 0.8660254, 0, 0)
    Unk_Vec4f m_460;           // +0x460 (settings +0xf0, 0, 0, 0)
    Unk_Vec4f m_470;           // +0x470 g_181a770 +0x220, +0x224, +0x22c, +0x228
    Unk_Vec4f m_480;           // +0x480 depth range and bias terms
    Unk_Vec4f m_490;           // +0x490 settings +0x348 / +0x34c (or 0.99999 / -0.001), proj [2][2], [3][2]
    Unk_Vec4f m_4a0;           // +0x4a0 view projection reciprocals
    Unk_Vec4f m_4b0;           // +0x4b0 1 / w, 1 / h, w, h of colour target 4
    Unk_Vec4f m_4c0;           // +0x4c0 settings +0xe14, sub_0b87310 scale, +0xe1c / 1000, +0xe20
    Unk_Vec4f m_4d0;           // +0x4d0 sub_0b87310 pOut1
    Unk_Vec4f m_4e0;           // +0x4e0 sub_0b87310 pOut2
    Unk_Vec4f m_4f0;           // +0x4f0 sub_0b87310 pOut3
    Unk_Vec4f m_500;           // +0x500 sub_0b87310 pOut0
    Unk_Vec4f m_510;           // +0x510 sample offsets x settings +0x33c / width
    Unk_Vec4f m_520;           // +0x520
};

// Camera matrices at +0x180 and +0x1c0 (inside Unk_RenderCamera's pad_100; roles UNRESOLVED) [V].
static inline const Unk_Mat44& Ss_CamMat(const Unk_RenderCamera* pCam, uint32_t off)
{
    return *(const Unk_Mat44*)((const uint8_t*)pCam + off);
}

// a x b with rows of a as coefficients: row r = a[r].x b0 + a[r].y b1 + a[r].z b2 + a[r].w b3,
// summed in that order [V 0xb9cb5b..0xb9cc5e].
static inline Unk_Mat44 Ss_MatMul(const Unk_Mat44& a, const Unk_Mat44& b)
{
    Unk_Mat44 r;
    for (uint32_t i = 0; i < 4; ++i) {
        const __m128 v = a.row[i].m;
        __m128 t = _mm_add_ps(_mm_mul_ps(b.row[0].m, UnkV_Splat0(v)), _mm_mul_ps(UnkV_Splat1(v), b.row[1].m));
        t = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), b.row[2].m), t);
        r.row[i].m = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(v), b.row[3].m), t);
    }
    return r;
}

// @func 0x00b9c340
// Sun-shadow resolve constants (callers sub_0b9df20 and sub_0b9f0a0, flag 1): allocates
// Unk_SunShadowPsConsts, copies the cascade distances / rows of the caller's Unk_SunShadowConsts
// (pConsts, the block sub_0b9b630 filled), and per cascade builds the texture matrix of the
// cascade camera's +0x1c0 matrix (columns x * 0.5 + w / 2, y * -0.5 + w / 2, z, (0, 0, 0, 1)),
// inverts it with sub_0cd0c90 and combines it with the view camera's +0x180 / +0x1c0 matrices.
// The constants of the view projection, settings and sub_0b87310 follow; the block is committed
// with sub_0b437d0 and its GPU address returned [V].  When flag is clear the projection
// reciprocals of the m_140 rows are divided by colour target 4's size.  Roles [I].
void* sub_0b9c340(Unk_GfxContext* pCtx, const Unk_RenderCamera* pCam, Unk_RenderCamera** ppCascades,
                  void* pConsts, Unk_1a88070* pSettings, uint8_t* pFrame, bool flag)
{
    const Unk_SunShadowConsts* a = (const Unk_SunShadowConsts*)pConsts;
    const uint8_t* pSet = (const uint8_t*)pSettings;
    Unk_RenderTargetMgr* pMgr = (Unk_RenderTargetMgr*)g_17a1290;
    void* pAlloc = *(void**)(g_1a75f30 + 0x510);
    void* pGpu = NULL;
    Unk_SunShadowPsConsts* c = (Unk_SunShadowPsConsts*)sub_0b436b0(&pAlloc, sizeof(Unk_SunShadowPsConsts), &pGpu);

    const float rx = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pCam->m_080.row[0].m[0])));
    const float ry = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pCam->m_080.row[1].m[1])));
    uint32_t w = pMgr->m_colors[4].m_width;
    if (w == 0)
        w = 1;
    uint32_t h = pMgr->m_colors[4].m_height;
    if (h == 0)
        h = 1;
    __m128 scale = _mm_setr_ps(rx, ry, 1.0f, 1.0f);
    if (!flag)
        scale = _mm_mul_ps(_mm_setr_ps(1.0f / (float)w, 1.0f / (float)h, 1.0f, 1.0f), scale);

    const float p20 = pCam->m_080.row[2].m[0];
    const float p21 = pCam->m_080.row[2].m[1];
    float x348, y34c;
    if (*(const int32_t*)(pSet + 0x38c) != 0) {
        x348 = 0.99999f;
        y34c = -0.001f;
    } else {
        x348 = *(const float*)(pSet + 0x348);
        y34c = *(const float*)(pSet + 0x34c);
    }
    const float f0 = *(const float*)(pSet + 0xf0);
    UnkR_Store(c->m_460, _mm_setr_ps(f0, 0.0f, 0.0f, 0.0f));
    UnkR_Store(c->m_490, _mm_setr_ps(x348, y34c, pCam->m_080.row[2].m[2], pCam->m_080.row[3].m[2]));
    UnkR_Store(c->m_4a0, _mm_setr_ps(rx + rx, ry * -2.0f, -rx - p20 * rx, ry - p21 * ry));
    // 1 / w is computed in double, 1 / h in float [V 0xb9c55d..0xb9c572].
    UnkR_Store(c->m_4b0, _mm_setr_ps((float)(1.0 / (double)w), 1.0f / (float)h, (float)w, (float)h));
    UnkR_Store(c->m_470, _mm_setr_ps(*(const float*)(g_181a770 + 0x220), *(const float*)(g_181a770 + 0x224),
                                     *(const float*)(g_181a770 + 0x22c), *(const float*)(g_181a770 + 0x228)));
    for (uint32_t i = 0; i < 8; ++i) {
        c->m_000[i] = (a->m_00[i] < f0) ? a->m_00[i] : f0;
        UnkR_Store(c->m_040[i], _mm_loadu_ps(a->m_20[i]));
        UnkR_Store(c->m_0c0[i], _mm_loadu_ps(a->m_a0[i]));
    }

    // Shadow-map size by frame +0x170 (as in sub_0b9b630).
    const int32_t mode = *(const int32_t*)(pFrame + 0x170);
    const float lo = *(const float*)(pSet + 0x458);
    const float hi = *(const float*)(pSet + 0x45c);
    const float s460 = *(const float*)(pSet + 0x460);
    float width, height;
    if (mode == 2) {
        width = 4096.0f;
        height = 2048.0f;
    } else {
        width = (mode == 1) ? (float)pMgr->m_7a44 : 2560.0f;
        height = (mode == 1) ? (float)pMgr->m_7a48 : 1280.0f;
    }
    const float bias = s460 / width;
    const float range = hi - lo;
    const __m128 depth = _mm_setr_ps(1.0f / range, -lo / range, *(const float*)(pSet + 0x464) / width - bias, bias);
    UnkR_Store(c->m_480, _mm_mul_ps(depth, _mm_setr_ps(1.0f, 1.0f, width / 250.0f, height / 250.0f)));
    UnkR_Store(c->m_440, _mm_setr_ps(1.0f, 0.0f, 0.5f, -0.866025388f));
    UnkR_Store(c->m_450, _mm_setr_ps(0.5f, 0.866025388f, 0.0f, 0.0f));
    const float s33c = *(const float*)(pSet + 0x33c);
    const float off = ((0.11f < s33c) ? s33c : 0.0f) / width;
    UnkR_Store(c->m_510, _mm_mul_ps(_mm_set1_ps(off), _mm_setr_ps(0.75f, 0.25f, 0.25f, -0.75f)));
    UnkR_Store(c->m_520, _mm_mul_ps(_mm_set1_ps(off), _mm_setr_ps(-0.25f, 0.75f, -0.75f, -0.25f)));

    const float kx = p20 * rx;
    const float ky = p21 * ry;
    for (uint32_t i = 0; i < 8; ++i) {
        // Texture matrix of the cascade: columns x * 0.5 + w / 2, y * -0.5 + w / 2, z, and
        // (0, 0, 0, 1) of the cascade camera's +0x1c0 matrix [V 0xb9c9a3..0xb9cb1a].
        const Unk_Mat44& R = Ss_CamMat(ppCascades[i], 0x1c0);
        float r[4][4];
        for (uint32_t k = 0; k < 4; ++k)
            _mm_storeu_ps(r[k], R.row[k].m);
        const __m128 c0 = _mm_add_ps(_mm_mul_ps(_mm_setr_ps(r[0][0], r[1][0], r[2][0], r[3][0]), _mm_set1_ps(0.5f)),
                                     _mm_setr_ps(0.0f, 0.0f, 0.0f, 0.5f));
        const __m128 c1 = _mm_add_ps(_mm_mul_ps(_mm_setr_ps(r[0][1], r[1][1], r[2][1], r[3][1]), _mm_set1_ps(-0.5f)),
                                     _mm_setr_ps(0.0f, 0.0f, 0.0f, 0.5f));
        float m0[4], m1[4];
        _mm_storeu_ps(m0, c0);
        _mm_storeu_ps(m1, c1);
        Unk_Mat44 tex;
        for (uint32_t k = 0; k < 4; ++k)
            tex.row[k].m = _mm_setr_ps(m0[k], m1[k], r[k][2], (k == 3) ? 1.0f : 0.0f);
        const Unk_Mat44 inv = sub_0cd0c90(tex);
        const Unk_Mat44 n = Ss_MatMul(inv, Ss_CamMat(pCam, 0x1c0));
        const Unk_Mat44 q = Ss_MatMul(Ss_CamMat(pCam, 0x180), tex);

        float qf[4][4];
        for (uint32_t k = 0; k < 4; ++k)
            _mm_storeu_ps(qf[k], q.row[k].m);
        for (uint32_t j = 0; j < 3; ++j) {
            float v[4];
            _mm_storeu_ps(v, _mm_mul_ps(scale, _mm_setr_ps(qf[0][j], qf[1][j], qf[2][j], qf[3][j])));
            UnkR_Store(c->m_140[i][j], _mm_setr_ps(v[0] + v[0], v[1] * -2.0f,
                                                   v[2] + v[1] - v[0] - qf[0][j] * kx - qf[1][j] * ky, v[3]));
        }
        float nf[4][4];
        for (uint32_t k = 0; k < 4; ++k)
            _mm_storeu_ps(nf[k], n.row[k].m);
        const __m128 n0 = _mm_setr_ps(nf[0][0], nf[1][0], nf[2][0], nf[3][0]);
        const __m128 n1 = _mm_setr_ps(nf[0][1], nf[1][1], nf[2][1], nf[3][1]);
        const __m128 n2 = _mm_setr_ps(nf[0][2], nf[1][2], nf[2][2], nf[3][2]);
        const __m128 n2h = _mm_mul_ps(n2, _mm_set1_ps(0.5f));
        UnkR_Store(c->m_2c0[i][0], _mm_add_ps(n2h, _mm_mul_ps(n0, _mm_set1_ps(0.5f))));
        UnkR_Store(c->m_2c0[i][1], _mm_add_ps(n2h, _mm_mul_ps(n1, _mm_set1_ps(-0.5f))));
        UnkR_Store(c->m_2c0[i][2], n2);
    }

    // Settings words are re-read for every store (the block may alias the settings) [V 0xb9cf3f].
    c->m_020[0] = *(const uint32_t*)(pSet + 0x3b8);
    c->m_020[1] = *(const uint32_t*)(pSet + 0x3bc);
    c->m_020[2] = *(const uint32_t*)(pSet + 0x3c0);
    if (((const uint8_t*)&g_1524a70)[0xd8]) {
        for (uint32_t i = 3; i < 8; ++i)
            c->m_020[i] = *(const uint32_t*)(pSet + 0x3c0);
    } else {
        for (uint32_t i = 3; i < 8; ++i)
            c->m_020[i] = *(const uint32_t*)(pSet + 0x3c4);
    }
    const bool useScale = (((const uint8_t*)g_172db10)[0x2d0] != 0) ? (g_181a770[0x173] != 0)
                                                                     : (g_181a770[0x171] != 0);
    float scaleOut = 0.0f;
    sub_0b87310(g_1a75f30, c->m_500.m, c->m_4d0.m, c->m_4e0.m, c->m_4f0.m, &scaleOut, pSet);
    UnkR_Store(c->m_4c0, _mm_setr_ps(*(const float*)(pSet + 0xe14), useScale ? scaleOut : 0.0f,
                                     *(const float*)(pSet + 0xe1c) / 1000.0f,
                                     g_181a770[0x210] ? 0.0f : *(const float*)(pSet + 0xe20)));
    sub_0b437d0(&pAlloc, pCtx, c, sizeof(Unk_SunShadowPsConsts));
    return pGpu;
}

// Constant block written by sub_0b9da00 (0xf0 bytes, PS slot 2).  Fields [V]; roles [I]: the
// (1 - g)^2, 1 + g^2, -2g triple of m_40 is the Henyey-Greenstein phase-function form, so the block
// is INFERRED to drive sun light scattering in the shadowed volume.
struct Unk_SunScatterConsts
{
    Unk_Vec4f m_00;       // +0x00 (camera position + (0, g_181a770 +0x260, 0)) / d, |.|^2 - k^2
    Unk_Vec4f m_10;       // +0x10 normalised light direction of g_1a7b050, d
    Unk_Vec4f m_20;       // +0x20 settings +0x6a0..+0x6a8 x settings +0x6ac / 20
    Unk_Vec4f m_30;       // +0x30 settings +0x6b0..+0x6b8
    Unk_Vec4f m_40;       // +0x40 (1 - g)^2, 1 + g^2, -2g; g = settings +0x6e0
    Unk_Vec4f m_50;       // +0x50 a = settings +0x6c8..+0x6d0
    Unk_Vec4f m_60;       // +0x60 b = settings +0x6d4..+0x6dc
    Unk_Vec4f m_70;       // +0x70 1 / (a + b)
    Unk_Vec4f m_80;       // +0x80 -(a + b) / g_181a770 +0x264
    Unk_Vec4f m_90;       // +0x90 settings +0x17c..+0x184
    uint32_t  m_a0;       // +0xa0 settings byte +0x170
    uint8_t   pad_a4[0xc];
    Unk_Vec4f m_b0;       // +0xb0 projection [2][2], [3][2]
    Unk_Vec4f m_c0[3];    // +0xc0 per column j: m_000[0][j] / proj[0][0], m_000[1][j] / proj[1][1], m_000[2][j], m_000[3][j]
};

// Random point sets of sub_0b9d0c0, filled once (this TU's .bss; flag g_1a7b850) [V 0xb9d6ed].
static Unk_Vec4f s_1a7b650[16];   // (x in [-250, -240), y in [2.5, 5.5), z in [38, 48), w in [4, 10))
static Unk_Vec4f s_1a7b750[16];   // (three values in [0, 1), 1)
static bool      s_1a7b850;

// Direction from an azimuth and an elevation in degrees: (cos a cos e, sin e, sin a cos e, 0).
// The image evaluates cos e, cos a, sin e, sin a in that order (_FSin) [V 0xb9d27c..0xb9d2c3].
static inline __m128 Sk_Direction(float azimuthDeg, float elevationDeg)
{
    const float a = 0.017453292f * azimuthDeg;
    const float e = 0.017453292f * elevationDeg;
    const float ce = cosf(e);
    const float cacE = cosf(a) * ce;
    const float se = sinf(e);
    const float saE = sinf(a) * ce;
    return _mm_setr_ps(cacE, se, saE, 0.0f);
}

// (s x col.xyz, 1 / (scale x (pi - rad(angleDeg)))) with the image's rcp + Newton step.
static inline __m128 Sk_ColorFalloff(const uint8_t* pSet, uint32_t colOff, uint32_t scaleOff,
                                     uint32_t falloffOff, uint32_t angleOff)
{
    const float s = *(const float*)(pSet + scaleOff);
    const float* col = (const float*)(pSet + colOff);
    const __m128 d = _mm_mul_ps(_mm_set1_ps(*(const float*)(pSet + falloffOff)),
                                _mm_sub_ps(_mm_set1_ps(3.14159274f),
                                           _mm_mul_ps(_mm_set1_ps(*(const float*)(pSet + angleOff)),
                                                      _mm_set1_ps(0.017453292f))));
    return _mm_setr_ps(s * col[0], s * col[1], s * col[2], _mm_cvtss_f32(UnkV_RecipNR(d)));
}

// @func 0x00b9d0c0
// Sky / atmosphere shader constants [I] (0x320 bytes from the dynamic constant allocator at
// g_1a75f30 +0x520, bound to PS slot 1).  No caller found.  The block holds two
// sun-like directions with colours and falloffs (settings +0x480..+0x510 and +0x7e0..+0x870), a
// height-fog term from the camera height, 16 random points transformed by the camera's m_040
// (+0xc0) with 16 random colours (+0x1c0), the camera position, the projection reciprocals and
// the columns of the camera's m_000 (+0x2c0..+0x31f) [V].  Roles [I].
// ORIGINAL BUG (kept): the y lane of +0xa0 multiplies -settings +0x7f0 by the x lane that the
// constant memory held before this call (the image loads [block +0xa0] before writing it
// [V 0xb9d8b1]); the matching lane of +0x10 divides by k instead.  UNRESOLVED whether the source
// read a member before assigning it.
void sub_0b9d0c0(Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView)
{
    void* pAlloc = *(void**)(g_1a75f30 + 0x520);
    uint8_t* c = (uint8_t*)sub_0b436b0(&pAlloc, 0x320, NULL);
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    const uint8_t* pSet = (const uint8_t*)pView->m_10;
#define SK_F(off) (*(const float*)(pSet + (off)))
#define SK_V(off) (*(Unk_Vec4f*)(c + (off)))
    const float* P = (const float*)&pCam->m_080;
    const float* M = (const float*)&pCam->m_000;
    const float sx = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(P[0])));
    const float sy = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(P[5])));
    UnkR_Store(SK_V(0x2c0), _mm_blend_ps(UnkR_Load(pCam->m_230), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8));
    UnkR_Store(SK_V(0x2e0), _mm_setr_ps(P[10], P[14], 0.0f, 0.0f));
    UnkR_Store(SK_V(0x2d0), _mm_setr_ps(sx + sx, sy * -2.0f, -sx, sy));
    for (uint32_t j = 0; j < 3; ++j)
        UnkR_Store(SK_V(0x2f0 + j * 0x10), _mm_setr_ps(M[j], M[4 + j], M[8 + j], M[12 + j]));

    UnkR_Store(SK_V(0x00), Sk_Direction(SK_F(0x504), SK_F(0x508)));
    const float k = SK_F(0x494) / 1.2011224f;
    UnkR_Store(SK_V(0x10), _mm_setr_ps(1.0f / k, -SK_F(0x490) / k, -1.0f / SK_F(0x49c),
                                       SK_F(0x498) / SK_F(0x49c) + 1.0f));
    const float fogScale = -1.0f / SK_F(0x4c8);
    const float fogBias = SK_F(0x4c4) / SK_F(0x4c8) + 1.0f;
    const float rad4fc = SK_F(0x4fc) * 0.017453292f;
    UnkR_Store(SK_V(0x20), _mm_setr_ps(SK_F(0x4cc), rad4fc, fogScale, fogBias));
    const float s50c = SK_F(0x50c);
    UnkR_Store(SK_V(0x30), _mm_setr_ps(s50c * SK_F(0x480), s50c * SK_F(0x484), s50c * SK_F(0x488), SK_F(0x4a8)));
    const float h = (SK_F(0x48c) == 1.0f) ? SK_F(0x4a0) : 0.0f;
    const float hm = h * SK_F(0x4e8);
    const float m = (hm < 1.0f) ? hm : 1.0f;
    UnkR_Store(SK_V(0x50), _mm_setr_ps(h, 1.0f - h, m, 1.0f - m));
    float fog = pCam->m_230.m[1] * fogScale + fogBias;
    fog = (fog > 0.0f) ? fog : 0.0f;
    float v = 1.0f - (expf(-(fog * fog)) * m + (1.0f - m));
    v = (v > 0.0f) ? v : 0.0f;
    v = (v < 1.0f) ? v : 1.0f;
    UnkR_Store(SK_V(0x40), _mm_setr_ps(v, 0.0f, 0.0f, 0.0f));
    UnkR_Store(SK_V(0x60), Sk_ColorFalloff(pSet, 0x4f0, 0x510, 0x500, 0x4fc));
    const float s86c = SK_F(0x86c);
    UnkR_Store(SK_V(0x70), _mm_setr_ps(s86c * SK_F(0x7e0), s86c * SK_F(0x7e4), s86c * SK_F(0x7e8), SK_F(0x7ec)));
    UnkR_Store(SK_V(0x80), Sk_Direction(SK_F(0x864), SK_F(0x868)));
    UnkR_Store(SK_V(0xb0), Sk_ColorFalloff(pSet, 0x850, 0x870, 0x860, 0x85c));

    if (!s_1a7b850) {
        for (uint32_t i = 0; i < 16; ++i) {
            const float a = sub_0c6f700() * 10.0f + -250.0f;
            const float b = sub_0c6f700() * 3.0f + 2.5f;
            const float cz = sub_0c6f700() * 10.0f + 38.0f;
            const float d = sub_0c6f700() * 6.0f + 4.0f;
            UnkR_Store(s_1a7b650[i], _mm_setr_ps(a, b, cz, d));
            const float e = sub_0c6f700();
            const float f = sub_0c6f700();
            const float g = sub_0c6f700();
            UnkR_Store(s_1a7b750[i], _mm_setr_ps(e, f, g, 1.0f));
        }
        s_1a7b850 = true;
    }
    for (uint32_t i = 0; i < 16; ++i) {
        const __m128 p = UnkR_Load(s_1a7b650[i]);
        const __m128 t = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), pCam->m_040.row[2].m),
                                               _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), pCam->m_040.row[0].m),
                                                          _mm_mul_ps(UnkV_Splat1(p), pCam->m_040.row[1].m))),
                                    pCam->m_040.row[3].m);
        UnkR_Store(SK_V(0xc0 + i * 0x10), _mm_blend_ps(t, p, 8));
        SK_V(0x1c0 + i * 0x10) = s_1a7b750[i];
    }

    const float k2 = SK_F(0x7f4) / 1.2011224f;
    const float staleX = SK_V(0xa0).m[0];   // see ORIGINAL BUG above
    UnkR_Store(SK_V(0xa0), _mm_setr_ps(1.0f / k2, staleX * -SK_F(0x7f0), -1.0f / SK_F(0x7fc),
                                       SK_F(0x7f8) / SK_F(0x7fc) + 1.0f));
    float x90, y90;
    if (1.0f > SK_F(0x7ec) || *(const int32_t*)(g_181a770 + 0x348) != 0) {
        x90 = 0.0f;
        y90 = 1.0f;
    } else {
        x90 = SK_F(0x800);
        y90 = 1.0f - SK_F(0x800);
    }
    UnkR_Store(SK_V(0x90), _mm_setr_ps(x90, y90, 0.0f, SK_F(0x85c) * 0.017453292f));
#undef SK_V
#undef SK_F
    sub_0b437d0(&pAlloc, pCtx, c, 0x320);
    void* pBuf = pAlloc;
    SetPsConstantBuffers(pCtx, 1, 1, &pBuf);
}

// @func 0x00b9da00
// Fills Unk_SunScatterConsts from the view camera, its settings and g_181a770 +0x25c..+0x264
// (d = +0x25c - +0x260, k = +0x25c / d) in a 0xf0-byte block of the dynamic constant allocator at
// g_1a75f30 +0x548 and binds it to PS slot 2 (caller 0xa8ecb0) [V].  The reciprocals are the
// image's rcp + one Newton step (lane 0 only for the projection terms) [V 0xb9da83].
void sub_0b9da00(Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView)
{
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    const uint8_t* pSet = (const uint8_t*)pView->m_10;
    void* pAlloc = *(void**)(g_1a75f30 + 0x548);
    Unk_SunScatterConsts* c = (Unk_SunScatterConsts*)sub_0b436b0(&pAlloc, sizeof(Unk_SunScatterConsts), NULL);
#define SS_F(off) (*(const float*)(pSet + (off)))
    const float* P = (const float*)&pCam->m_080;   // projection, rows of 4
    const float* M = (const float*)&pCam->m_000;
    const float sx = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(P[0])));
    const float sy = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(P[5])));
    UnkR_Store(c->m_b0, _mm_setr_ps(P[10], P[14], 0.0f, 0.0f));
    for (uint32_t j = 0; j < 3; ++j)
        UnkR_Store(c->m_c0[j], _mm_setr_ps(M[j] * sx, M[4 + j] * sy, M[8 + j], M[12 + j]));

    const float o25c = *(const float*)(g_181a770 + 0x25c);
    const float o260 = *(const float*)(g_181a770 + 0x260);
    const float scale = SS_F(0x6ac) / 20.0f;
    const float d = o25c - o260;
    const float k = o25c / d;
    const float g = SS_F(0x6e0);
    __m128 pos = _mm_blend_ps(UnkR_Load(pCam->m_230), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    __m128 q = _mm_mul_ps(_mm_add_ps(pos, _mm_setr_ps(0.0f, o260, 0.0f, 0.0f)), UnkV_RecipNR(_mm_set1_ps(d)));
    __m128 q2 = _mm_sub_ps(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(q, q))), _mm_set1_ps(k * k));
    UnkR_Store(c->m_00, _mm_blend_ps(q, q2, 8));
    UnkR_Store(c->m_40, _mm_setr_ps((1.0f - g) * (1.0f - g), g * g + 1.0f, g * -2.0f, 0.0f));
    UnkR_Store(c->m_50, _mm_setr_ps(SS_F(0x6c8), SS_F(0x6cc), SS_F(0x6d0), 0.0f));
    UnkR_Store(c->m_60, _mm_setr_ps(SS_F(0x6d4), SS_F(0x6d8), SS_F(0x6dc), 0.0f));
    const float sumX = SS_F(0x6c8) + SS_F(0x6d4);
    const float sumY = SS_F(0x6cc) + SS_F(0x6d8);
    const float sumZ = SS_F(0x6d0) + SS_F(0x6dc);
    UnkR_Store(c->m_70, _mm_setr_ps(1.0f / sumX, 1.0f / sumY, 1.0f / sumZ, 0.0f));
    const float o264 = *(const float*)(g_181a770 + 0x264);
    UnkR_Store(c->m_80, _mm_setr_ps(-sumX / o264, -sumY / o264, -sumZ / o264, 0.0f));
    UnkR_Store(c->m_30, _mm_setr_ps(SS_F(0x6b0), SS_F(0x6b4), SS_F(0x6b8), 0.0f));
    UnkR_Store(c->m_20, _mm_setr_ps(scale * SS_F(0x6a0), scale * SS_F(0x6a4), scale * SS_F(0x6a8), 0.0f));
    const Unk_SunShadow* pShadow = (const Unk_SunShadow*)&g_1a7b050;
    __m128 dir = UnkR_Load(pShadow->m_10);
    __m128 n = _mm_mul_ps(dir, UnkV_RsqrtNR(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(dir, dir)))));
    UnkR_Store(c->m_10, _mm_blend_ps(n, _mm_set1_ps(d), 8));
    UnkR_Store(c->m_90, _mm_setr_ps(SS_F(0x17c), SS_F(0x180), SS_F(0x184), 0.0f));
    c->m_a0 = *(pSet + 0x170);
#undef SS_F
    sub_0b437d0(&pAlloc, pCtx, c, sizeof(Unk_SunScatterConsts));
    void* pBuf = pAlloc;
    SetPsConstantBuffers(pCtx, 2, 1, &pBuf);
}

// @func 0x00b9dec0
// World-to-clip matrix (m_0c0) of cascade camera `cascade`.  No caller found.
const Unk_Mat44* sub_0b9dec0(uint8_t* pShadow, uint32_t cascade)
{
    return &((Unk_SunShadow*)pShadow)->m_30[cascade]->m_0c0;
}

// @func 0x00b9ded0
// Visibility bits of the shadow object (+0x530) in mode 1 with zeroed probe parameters, flag
// g_1526120 +0x71 (caller BeginFrame).  pSettings is not read [V].
void sub_0b9ded0(uint8_t* p, Unk_1a88070* pSettings)
{
    (void)pSettings;
    Unk_VisProbeParams params;
    memset(&params, 0, sizeof(params));
    // INFERRED: byte +0x71 of the options block is a bool ("Freeze visibility" menu item); it is
    // passed on unconverted (movzx only, no compare) [V 0xb9defc].
    ((Unk_VisBitsSet*)(p + 0x530))->CreateVisBits(1, &params, *(const bool*)&g_1526120[0x71]);
}

// @func 0x00b9df10
// Empty; no caller or reference found.  Signature UNRESOLVED.
void sub_0b9df10(void)
{
}

// Binds the colour surfaces of render-target set `set` (count re-read after each call) [V 0xb9e3f3].
static inline void Ss_BindSetSurfaces(Unk_GfxContext* pCtx, uint32_t set, uint32_t a)
{
    Unk_RtSet& s = ((Unk_RenderTargetMgr*)g_17a1290)->m_sets[set];
    for (uint32_t i = 0; i < s.m_count; i++) {
        Unk_RtColorTarget* t = s.m_targets[i];
        if (t)
            sub_0b309c0(pCtx, t->m_surfaces, i, a);
    }
}

// @func 0x00b9df20
// Sun-shadow resolve with compute passes (caller sub_0b9f2a0 when only g_181a770 +0x20c of
// +0x20c..+0x20f is set).  g_181a770 +0x238 (INFERRED: half resolution) selects the colour targets
// one index higher, sets 0xe / 0x10 / 0x4c / 0x19 / 0x1b / 0x1d instead of 0xd / 0xf / 0x4b /
// 0x18 / 0x1a / 0x1c, the depth views of depth targets 1 / 2 instead of their texture views and
// half the size of depth target 1.  Steps [V]:
//   1. constants from sub_0b9c340 in PS slot 2; full-screen techniques 0x4a, 0x4b, 0x4c on three
//      sets; then 0x44 on the set bound with RW buffers (three colour UAVs).
//   2. a 0x20-byte compute constant block (size, rounded counts, 0x40, 1 / 128) and two groups of
//      three dispatches (compute shaders g_1a75f30 +0xa0 / +0xa8 / +0x98, then +0xb0 / +0xb8 / +0xc0)
//      over ceil(height / 64) rows and ceil(width / 64) columns, each followed by waits on the
//      labels the dispatches returned (sub_0b30710).
//   3. techniques 0x47 and 0x48 that combine the results; with +0x238 an upsample (0x49) into set
//      0x4b with a 0x20-byte constant block of the projection's z terms; the textures are unbound.
// pUnused (rcx) is never read.  Roles [I].
void sub_0b9df20(uint8_t* p, Unk_GfxContext* pCtx, void* a, const void* pUnused, Unk_RenderViewCtx* pView,
                 uint8_t* pFrame)
{
    (void)pUnused;
    Unk_RenderTargetMgr* pMgr = (Unk_RenderTargetMgr*)g_17a1290;
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    Unk_1a88070* pSettings = pView->m_10;
    const int32_t mode = *(const int32_t*)(pFrame + 0x170);
    void* textures[6] = { NULL, NULL, NULL, NULL, NULL, NULL };
    void* zeros[8] = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    const uint16_t dw = pMgr->m_depths[1].m_width;
    const float fullW = dw ? (float)dw : 1.0f;
    const uint16_t dh = pMgr->m_depths[1].m_height;
    const float fullH = dh ? (float)dh : 1.0f;
    const bool half = g_181a770[0x238] != 0;

    float sizeW, sizeH;
    uint32_t setRw, setA, setB, setC, setD, setE;
    void *depth1, *depth2;
    void *uav0, *uav1, *uav2, *uav3, *uav4, *uav5;
    void *view0, *view1, *view2, *view3, *view4, *view5, *view6, *view7, *view8;
    if (half) {
        sizeW = fullW * 0.5f;
        sizeH = fullH * 0.5f;
        setRw = 0xe;
        setA = 0x10;
        setB = 0x4c;
        setC = 0x19;
        setD = 0x1b;
        setE = 0x1d;
        depth1 = pMgr->m_depths[1].m_depthViews[1];
        depth2 = pMgr->m_depths[2].m_depthViews[1];
        uav0 = pMgr->m_colors[55].m_uav;
        uav1 = pMgr->m_colors[56].m_uav;
        uav2 = pMgr->m_colors[45].m_uav;
        uav3 = pMgr->m_colors[62].m_uav;
        uav4 = pMgr->m_colors[60].m_uav;
        uav5 = pMgr->m_colors[58].m_uav;
        view0 = pMgr->m_colors[55].m_view;
        view1 = pMgr->m_colors[49].m_view;
        view2 = pMgr->m_colors[50].m_view;
        view3 = pMgr->m_colors[45].m_view;
        view4 = pMgr->m_colors[56].m_view;
        view5 = pMgr->m_colors[146].m_view;
        view6 = pMgr->m_colors[144].m_view;
        view7 = pMgr->m_colors[142].m_view;
        view8 = pMgr->m_colors[58].m_view;
    } else {
        sizeW = fullW;
        sizeH = fullH;
        setRw = 0xd;
        setA = 0xf;
        setB = 0x4b;
        setC = 0x18;
        setD = 0x1a;
        setE = 0x1c;
        depth1 = pMgr->m_depths[1].m_views[0];
        depth2 = pMgr->m_depths[2].m_views[0];
        uav0 = pMgr->m_colors[53].m_uav;
        uav1 = pMgr->m_colors[54].m_uav;
        uav2 = pMgr->m_colors[44].m_uav;
        uav3 = pMgr->m_colors[61].m_uav;
        uav4 = pMgr->m_colors[59].m_uav;
        uav5 = pMgr->m_colors[57].m_uav;
        view0 = pMgr->m_colors[53].m_view;
        view1 = pMgr->m_colors[42].m_view;
        view2 = pMgr->m_colors[43].m_view;
        view3 = pMgr->m_colors[44].m_view;
        view4 = pMgr->m_colors[54].m_view;
        view5 = pMgr->m_colors[145].m_view;
        view6 = pMgr->m_colors[143].m_view;
        view7 = pMgr->m_colors[141].m_view;
        view8 = pMgr->m_colors[57].m_view;
    }

    void* pConsts = sub_0b9c340(pCtx, pCam, (Unk_RenderCamera**)(p + 0x30), a, pSettings, pFrame, true);
    void* uavZeros[4] = { NULL, NULL, NULL, NULL };
    void* uavs[4] = { NULL, NULL, NULL, NULL };
    void* cb = pConsts;
    SetPsConstantBuffers(pCtx, 2, 1, &cb);

    // 1. Full-screen passes.
    sub_0abd6e0(g_17a1290, pCtx, setD, 0, 0, false);
    textures[0] = depth1;
    SetPsTextures(pCtx, 0, 1, textures);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0b90ea0(g_1a79368, pCtx, 0x4a, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    SetPsTextures(pCtx, 0, 1, zeros);
    Ss_BindSetSurfaces(pCtx, setD, 0);

    sub_0abd6e0(g_17a1290, pCtx, setE, 0, 0, false);
    textures[0] = view6;
    SetPsTextures(pCtx, 0, 1, textures);
    sub_0b90ea0(g_1a79368, pCtx, 0x4b, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    SetPsTextures(pCtx, 0, 1, zeros);
    Ss_BindSetSurfaces(pCtx, setE, 0);

    sub_0abd6e0(g_17a1290, pCtx, setC, 0, 0, false);
    textures[0] = view6;
    textures[1] = view5;
    SetPsTextures(pCtx, 0, 2, textures);
    sub_0b90ea0(g_1a79368, pCtx, 0x4c, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    SetPsTextures(pCtx, 0, 2, zeros);
    Ss_BindSetSurfaces(pCtx, setC, 0);

    const uint32_t sx = (uint32_t)sizeW;
    const uint32_t sy = (uint32_t)sizeH;
    if (g_181db24[9])
        sub_0abdd50(g_17a1290, pCtx, 0x8d, 0, 0);
    void* rw[3] = { uav1, uav3, uav2 };
    struct { uint64_t m_00; uint32_t m_08; } rwExtra = { 0, 0 };   // INFERRED: as tu_1239.cpp's sub_0abdad0 call
    sub_0abdad0(pMgr, pCtx, setRw, 1, 3, rw, &rwExtra, 0, 0);
    const uint32_t k = (mode == 2) ? 6 : (4 | (uint32_t)(mode != 1));
    textures[0] = depth1;
    textures[1] = pMgr->m_depths[k].m_views[0];
    textures[2] = depth2;
    SetPsTextures(pCtx, 0, 3, textures);
    SetPsTextures(pCtx, 3, 1, zeros);
    sub_0b4b840(pCtx, g_179fb98.m_130[13], NULL, NULL, 0xff);
    sub_0b90ea0(g_1a79368, pCtx, 0x44, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    SetPsTextures(pCtx, 0, 3, zeros);
    Ss_BindSetSurfaces(pCtx, setRw, 0);
    sub_0abd6a0(pMgr, pCtx, 4);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);

    // 2. Compute passes.  g_181a770 +0x110 / +0x114: dispatch counts.
    const uint32_t cx = *(const uint32_t*)(g_181a770 + 0x110);
    const uint32_t cy = *(const uint32_t*)(g_181a770 + 0x114);
    const float rx = ((float)sx + -128.0f + (float)cx + -1.0f) / (float)cx;
    const float ry = ((float)sy + -128.0f + (float)cy + -1.0f) / (float)cy;
    void* pGpu = NULL;
    void* pAlloc = *(void**)(g_1a75f30 + 0x608);
    uint32_t* pCs = (uint32_t*)sub_0b436b0(&pAlloc, 0x20, &pGpu);
    pCs[0] = sx;
    pCs[1] = sy;
    pCs[2] = (uint32_t)rx;
    pCs[3] = (uint32_t)ry;
    pCs[4] = 0x40;
    pCs[5] = 0x3c000000u;   // 1.0f / 128 as a bit pattern (INFERRED float)
    void* pAlloc2 = *(void**)(g_1a75f30 + 0x608);
    sub_0b437d0(&pAlloc2, pCtx, pCs, 0x20);
    g_181a770[0x34f] = 1;
    sub_0b30860(pCtx);
    void* csCb = pGpu;
    sub_0b31df0(pCtx, 0, 1, &csCb);

    uavs[0] = uav0;
    sub_0b32230(pCtx, 0, 1, uavs);
    textures[0] = view4;
    sub_0b32210(pCtx, 0, 1, textures);
    const uint32_t rows = (uint32_t)((fullH + 63.0f) / 64.0f);
    void* label0;
    void* label1;
    void* label2;
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0xa0));
    label0 = NULL;
    sub_0b30340(pCtx, 1, rows, 1, &label0);
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0xa8));
    label1 = NULL;
    sub_0b30340(pCtx, 1, rows, 1, &label1);
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x98));
    label2 = NULL;
    sub_0b30340(pCtx, *(const uint32_t*)(g_181a770 + 0x110), rows, 1, &label2);
    sub_0b30710(pCtx, label0);
    sub_0b30710(pCtx, label1);
    sub_0b30710(pCtx, label2);
    sub_0b32210(pCtx, 0, 1, zeros);
    sub_0b32230(pCtx, 0, 1, uavZeros);

    uavs[0] = uav5;
    uavs[1] = uav4;
    sub_0b32230(pCtx, 0, 2, uavs);
    textures[0] = view0;
    sub_0b32210(pCtx, 0, 1, textures);
    const uint32_t cols = (uint32_t)((fullW + 63.0f) / 64.0f);
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0xb0));
    label0 = NULL;
    sub_0b30340(pCtx, cols, *(const uint32_t*)(g_181a770 + 0x114), 1, &label0);
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0xb8));
    label1 = NULL;
    sub_0b30340(pCtx, cols, 1, 1, &label1);
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0xc0));
    label2 = NULL;
    sub_0b30340(pCtx, cols, 1, 1, &label2);
    sub_0b30710(pCtx, label0);
    sub_0b30710(pCtx, label1);
    sub_0b30710(pCtx, label2);
    sub_0b32210(pCtx, 0, 1, zeros);
    sub_0b32230(pCtx, 0, 2, uavZeros);
    sub_0b30870(pCtx);

    // 3. Combine.
    cb = pConsts;
    SetPsConstantBuffers(pCtx, 2, 1, &cb);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0abd6e0(g_17a1290, pCtx, setA, 0, 0, false);
    textures[0] = depth1;
    textures[1] = pMgr->m_depths[k].m_views[0];   // reloaded [V 0xb9ed39]
    textures[2] = view8;
    textures[3] = view3;
    textures[4] = view7;
    SetPsTextures(pCtx, 0, 5, textures);
    sub_0b90ea0(g_1a79368, pCtx, 0x47, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    Ss_BindSetSurfaces(pCtx, setA, 1);

    sub_0b4b840(pCtx, g_179fb98.m_130[8], NULL, NULL, 0xff);
    sub_0abd6e0(g_17a1290, pCtx, setB, 0, 0, false);
    textures[0] = view1;
    SetPsTextures(pCtx, 1, 1, textures);
    textures[0] = view2;
    textures[1] = view7;
    SetPsTextures(pCtx, 4, 2, textures);
    sub_0b90ea0(g_1a79368, pCtx, 0x48, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    Ss_BindSetSurfaces(pCtx, setB, 1);

    if (half) {
        void* pAlloc3 = *(void**)(g_1a75f30 + 0x570);
        float* pUp = (float*)sub_0b436b0(&pAlloc3, 0x20, NULL);
        UnkR_Store(*(Unk_Vec4f*)pUp, _mm_setr_ps(0.0f, 0.0f, pCam->m_080.row[2].m[2], pCam->m_080.row[3].m[2]));
        UnkR_Store(*(Unk_Vec4f*)(pUp + 4), _mm_setr_ps(10.0f, 0.0f, 0.0f, 0.0f));
        sub_0b437d0(&pAlloc3, pCtx, pUp, 0x20);
        void* upCb = pAlloc3;
        SetPsConstantBuffers(pCtx, 2, 1, &upCb);
        sub_0abd6e0(g_17a1290, pCtx, 0x4b, 0, 0, false);
        textures[0] = pMgr->m_depths[1].m_views[0];
        textures[1] = pMgr->m_colors[71].m_view;
        SetPsTextures(pCtx, 0, 2, textures);
        sub_0b90ea0(g_1a79368, pCtx, 0x49, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    }
    if (g_181db24[8])
        sub_0abdd50(g_17a1290, pCtx, 0x41, 0, 0);
    SetPsTextures(pCtx, 0, 6, zeros);
}

// Shadow-resolve target set by frame +0x170: 0x3c for 2, 0x3a for 1, else 0x3b [V 0xb9f2b1].
static inline uint32_t Ss_ShadowSet(const uint8_t* pFrame)
{
    const int32_t mode = *(const int32_t*)(pFrame + 0x170);
    return (mode == 2) ? 0x3c : (0x3a | (uint32_t)(mode != 1));
}

// @func 0x00b9f0a0
// Screen-space sun-shadow resolve (caller sub_0b9f2a0 when g_181a770 +0x20c does not select
// sub_0b9df20): shader constants from sub_0b9c340 in PS slot 2, target set 0x4b, PS textures
// 0..2 = depth views of depth targets 1, 4 / 5 / 6 (by frame +0x170) and 2, then a full-screen
// quad with technique 0x41, or 0x42 / 0x43 (settings +0x33c above 0.11) while g_181a770 +0x20d is
// set; an extra pass on set 0x41 while g_181db24 +8 is set; the textures are unbound after [V].
// The 0x28-byte zero block and the slot-3 unbind are as in the image.  Roles [I].
void sub_0b9f0a0(uint8_t* p, Unk_GfxContext* pCtx, void* a, const void* pUnused, Unk_RenderViewCtx* pView,
                 uint8_t* pFrame)
{
    (void)pUnused;
    Unk_RenderTargetMgr* pMgr = (Unk_RenderTargetMgr*)g_17a1290;
    void* textures[4] = { NULL, NULL, NULL, NULL };
    void* zeros[5] = { NULL, NULL, NULL, NULL, NULL };
    const int32_t mode = *(const int32_t*)(pFrame + 0x170);
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    Unk_1a88070* pSettings = pView->m_10;
    void* pConsts = sub_0b9c340(pCtx, pCam, (Unk_RenderCamera**)(p + 0x30), a, pSettings, pFrame, 1);
    SetPsConstantBuffers(pCtx, 2, 1, &pConsts);
    sub_0abd6e0(g_17a1290, pCtx, 0x4b, 0, 0, false);
    const uint32_t k = (mode == 2) ? 6 : (4 | (uint32_t)(mode != 1));
    textures[0] = pMgr->m_depths[1].m_views[0];
    textures[1] = pMgr->m_depths[k].m_views[0];
    textures[2] = pMgr->m_depths[2].m_views[0];
    SetPsTextures(pCtx, 0, 3, textures);
    SetPsTextures(pCtx, 3, 1, zeros);
    uint32_t technique = 0x41;
    if (g_181a770[0x20d])
        technique = 0x42 | (uint32_t)(*(const float*)((const uint8_t*)pSettings + 0x33c) > 0.11f);
    sub_0b90ea0(g_1a79368, pCtx, technique, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    sub_0abd6a0(pMgr, pCtx, 1);
    if (g_181db24[8])
        sub_0abdd50(g_17a1290, pCtx, 0x41, 0, 0);
    SetPsTextures(pCtx, 0, 3, zeros);
}

// @func 0x00b9f2a0
// Sun-shadow pass (caller 0xa8a7c0 with &g_1a7b050): per cascade either binds slice i of target
// set 0x3a / 0x3b / 0x3c (Ss_ShadowSet) and clears its depth with sub_0abcb20 (g_181a770 +0x42c
// set), or draws technique 0x67 into it with the depth / rasterizer / blend states at g_179fb98
// +0x1b8, +0x120, +0x168; then binds that set's depth surfaces (m_b0 slices), samplers 4 / 3 / 5
// and the default states, and resolves with sub_0b9df20 when only g_181a770 +0x20c is set, else
// with sub_0b9f0a0 [V].  pUnused (rcx) is never read.  Roles [I].
void sub_0b9f2a0(uint8_t* p, Unk_GfxContext* pCtx, void* a, const Unk_Mat44* pUnused, Unk_RenderViewCtx* pView,
                 uint8_t* pFrame)
{
    Unk_SunShadow* s = (Unk_SunShadow*)p;
    Unk_RenderTargetMgr* pMgr = (Unk_RenderTargetMgr*)g_17a1290;
    const uint32_t set = Ss_ShadowSet(pFrame);
    if (g_181a770[0x42c]) {
        for (uint32_t i = 0; i < s->m_b0; ++i) {
            sub_0abd6e0(g_17a1290, pCtx, set, i, 0, false);
            sub_0abcb20(pMgr->m_sets[set].m_depth, pCtx, i, 0);
        }
    } else {
        sub_0b311e0(pCtx, 0);
        sub_0b4b920(pCtx, g_179fb98.m_1a0[3], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[3]);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        for (uint32_t i = 0; i < s->m_b0; ++i) {
            sub_0abd6e0(g_17a1290, pCtx, set, i, 0, false);
            sub_0b91110(g_1a79368, pCtx, 0x67, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
        }
    }
    sub_0b30a70(pCtx, pMgr->m_sets[set].m_depth->m_surfaces, 0, s->m_b0, false);
    sub_0b311e0(pCtx, 0);
    void* samplers[4] = { g_179fb98.m_000[4], g_179fb98.m_000[3], g_179fb98.m_000[5], NULL };
    SetPsSamplers(pCtx, 0, 3, samplers);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    if (g_181a770[0x20c] && !g_181a770[0x20d] && !g_181a770[0x20e] && !g_181a770[0x20f])
        sub_0b9df20(p, pCtx, a, pUnused, pView, pFrame);
    else
        sub_0b9f0a0(p, pCtx, a, pUnused, pView, pFrame);
}

// @func 0x00b9f540
// Empty (caller 0xa95470) [V].
void sub_0b9f540(uint8_t* p, Unk_GfxContext* pCtx)
{
    (void)p;
    (void)pCtx;
}

// @func 0x00b9f550
// Draws the outline polygon of cascade `cascade` (count points of 8 bytes, built at +0x460 by
// CreateOutlinePolygon in render-mgr.cpp): copies the points into the cascade's dynamic stream
// (+0x4a0), binds it with vertex layout g_179fb98.m_1d0[1] and stride 8, primitive type 5, the
// g_179fb98 rasterizer / blend / depth states at +0x1a8, +0x108, +0x168, the shader record at
// g_1a75f30 +0x7d0 entry +0xa8, and draws count vertices (caller RenderSunlightShadow) [V].
// Roles [I].
void sub_0b9f550(uint8_t* p, Unk_GfxContext* pCtx, uint32_t cascade, uint32_t count)
{
    if (count == 0)
        return;
    const uint32_t size = count * 8;
    void* pGpu = NULL;
    void** pStream = (void**)(p + 0x4a0 + (uint64_t)cascade * 8);
    void* pDst = sub_0b436b0(pStream, size, &pGpu);
    memcpy(pDst, *(void**)(p + 0x460 + (uint64_t)cascade * 8), size);
    sub_0b437d0(pStream, pCtx, pDst, size);
    sub_0b2f490(pCtx, g_179fb98.m_1d0[1], 0, pGpu, 8, 0, 0, 0xffffffffu);
    sub_0b32920(pCtx, 0);
    sub_0b2f710(pCtx, 5);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[1], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    uint8_t* pShaders = *(uint8_t**)(g_1a75f30 + 0x7d0);
    void* const* pPair = (void* const*)(pShaders ? pShaders + 0xa8 : NULL);
    sub_0b4c540(pCtx, pPair[0]);
    sub_0b4c580(pCtx, pPair[1]);
    sub_0b302f0(pCtx, count, 0);
}

// @func 0x00b9f6a0
// Static initialiser of the TU (.init_array entry 0x1555520): the inlined constructor of
// g_1a7b050, which zeroes the cascade count, the cascade camera pointers (+0x30..+0x6f), +0x4a0..
// +0x4df, the corner pointer +0x4e0 and +0x530..+0x53f [V].  The object is declared as a byte in
// unk/render.h and its definition (size, type) is UNRESOLVED, so the constructor is written as a
// function on it.
void sub_0b9f6a0(void)
{
    Unk_SunShadow* p = (Unk_SunShadow*)&g_1a7b050;
    p->m_b0 = 0;
    memset((uint8_t*)p + 0x530, 0, 0x10);
    memset(p->m_30, 0, sizeof(p->m_30));
    memset(p->pad_460 + 0x40, 0, 0x40);
    p->m_4e0 = NULL;
}
