// Reconstruction of TU 1264 (0xacb3f0..0xaccb36, 6 functions) by render-44.
// No source-path string: the TU has no strings besides the two per-TU helper copies.  It sits
// between TU 1263 (path unknown) and TU 1266 (ndlib/render/draw-control.cpp); tu_modules.csv labels
// it ndlib/render by neighbour interpolation, so the file lives in src/unsorted/.
//
// Camera motion blur: the blur amount from the camera's move and turn (sub_0acb5d0), two constant
// vectors (sub_0acb780), the pixel-shader pass called by MotionBlurJob (sub_0acb840) and the
// compute-shader pass called by 0xb8c520 (sub_0acc220).  Both passes inline the two helpers.
// "Motion blur" comes from the caller's job name MotionBlurJob [N]; every other name is a
// placeholder.
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/camera.h"         // g_181a770
#include "unk/render.h"
#include "unk/ndlib-fx.h"       // g_1a75f30, g_181db24, sub_0abdd50, sub_0b309c0

// @func 0x00acb3f0 sym=_ZL11sub_0acb3f0PcmPKcz
// @func 0x00acb4b0 sym=_ZL11sub_0acb4b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0acb3f0, sub_0acb4b0)

static inline float Unk_Lane0(__m128 v)
{
    return _mm_cvtss_f32(v);
}

// @func 0x00acb5d0
// [V] dist = |pCam->m_230 - pPrev(+0x350)| (0 when m_1e8 is set); angle = |acos(dot(pCam->m_220,
// pPrev(+0x360)))|.  Each is mapped to [0, 1] over its range (m_158..m_15c, m_160..m_164 degrees);
// the sum is clamped to [0, 1] and scaled by m_180.  Reciprocals are rcpps + one Newton step.
float sub_0acb5d0(const Unk_MotionBlurParams* p, const Unk_RenderCamera* pCam, const uint8_t* pPrev)
{
    __m128 dist = _mm_setzero_ps();
    if (p->m_1e8 == 0)
    {
        __m128 pos = _mm_blend_ps(_mm_loadu_ps(pCam->m_230.m), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
        __m128 d = _mm_sub_ps(pos, _mm_loadu_ps((const float*)(pPrev + 0x350)));
        dist = UnkV_SafeSqrt(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(d, d))));
    }
    __m128 dir = _mm_blend_ps(_mm_setzero_ps(), _mm_loadu_ps(pCam->m_220.m), 7);
    float c = Unk_Lane0(UnkV_HSum3(_mm_mul_ps(dir, _mm_loadu_ps((const float*)(pPrev + 0x360)))));
    float angle = fabsf(acosf(c));

    float a0 = p->m_160 / 180.0f * 3.1415925f;
    float a1 = p->m_164 / 180.0f * 3.1415925f;
    __m128 v = _mm_sub_ps(_mm_insert_ps(dist, _mm_set_ss(angle), 0x10), _mm_setr_ps(p->m_158, a0, 0.0f, 0.0f));
    float invD = Unk_Lane0(UnkV_RecipNR(_mm_set1_ps(p->m_15c - p->m_158)));
    float invA = Unk_Lane0(UnkV_RecipNR(_mm_set1_ps(a1 - a0)));
    __m128 t = _mm_mul_ps(v, _mm_setr_ps(invD, invA, 0.0f, 0.0f));
    t = _mm_min_ps(_mm_max_ps(t, _mm_setzero_ps()), _mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f));
    float s = Unk_Lane0(t) + Unk_Lane0(_mm_movehdup_ps(t));
    s = Unk_Lane0(_mm_min_ss(_mm_max_ss(_mm_set_ss(s), _mm_setzero_ps()), _mm_set_ss(1.0f)));
    return s * p->m_180;
}

// @func 0x00acb780
// [V] out0 = (amount, 1 / (m_16c - m_168), -m_168 / (m_16c - m_168), 0).
// out1 = (s1, s2, -m_174 * s1, -m_178 * s2), s1 = 1 / (m_170 - m_174) and s2 = 1 / (m_17c - m_178),
// each 0.01 when its two values are equal.
void sub_0acb780(Unk_Vec4f* pOut0, Unk_Vec4f* pOut1, float amount, const Unk_MotionBlurParams* p)
{
    float r = p->m_16c - p->m_168;
    pOut0->m[0] = amount;
    pOut0->m[1] = 1.0f / r;
    pOut0->m[2] = -p->m_168 / r;
    pOut0->m[3] = 0.0f;

    float s1 = 0.01f;
    if (p->m_170 != p->m_174)
        s1 = 1.0f / (p->m_170 - p->m_174);
    float s2 = 0.01f;
    if (p->m_17c != p->m_178)
        s2 = 1.0f / (p->m_17c - p->m_178);
    pOut1->m[0] = s1;
    pOut1->m[1] = s2;
    pOut1->m[2] = -(p->m_174 * s1);
    pOut1->m[3] = -(p->m_178 * s2);
}

static inline const Unk_MotionBlurParams* Unk_BlurParams(const Unk_RenderViewCtx* pView)
{
    return (const Unk_MotionBlurParams*)((const uint8_t*)pView->m_10 + 0xbe0);
}

static inline void* Unk_RtPtr(uint32_t off)
{
    return *(void* const*)(g_17a1290 + off);
}

// Row i of a * b, summed as ((x*b0 + y*b1) + z*b2) + w*b3 [V 0xacba0f..0xacbe57].
static inline __m128 Unk_MulRow(__m128 r, __m128 b0, __m128 b1, __m128 b2, __m128 b3)
{
    __m128 xy = _mm_add_ps(_mm_mul_ps(b0, UnkV_Splat0(r)), _mm_mul_ps(UnkV_Splat1(r), b1));
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat3(r), b3), _mm_add_ps(_mm_mul_ps(UnkV_Splat2(r), b2), xy));
}

// @func 0x00acb840
// [V] Runs only when g_181a770[0x16d] is set and no debug render mode is selected.  Clears and
// binds the target at g_17a1290 +0x5608, draws pass 0x1c / 0x1d (pFrame +0xe8 -> +0x7d0) with the
// two textures at +0x46f0, fills a 0x140-byte pixel constant buffer (slot 2), draws pass 0xa7 with
// the texture at +0x3f10, then hands over to sub_0ab33a0.  Arguments d, e, f, h are only forwarded.
void sub_0acb840(Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, Unk_RenderViewCtx* pView, void* a,
                 void* b, void* c, void* d, void* e, void* f, void* g, void* h, uint8_t* pBg,
                 const void* pFrame)
{
    (void)e;
    (void)f;
    if (!g_181a770[0x16d] || *(const int32_t*)(g_1526120 + 0x54) != 0)
        return;

    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    const uint8_t* pPrev = pView->m_08;
    void* tex[3] = { NULL, NULL, NULL };

    void* const* ppTarget = *(void* const* const*)(*(const uint8_t* const*)(g_17a1290 + 0x5608) + 0x10);
    sub_0b30fa0(pCtx, ppTarget, 1, 0, 1, 1.0f);
    sub_0abd6e0(g_17a1290, pCtx, 0x2b, 0, 0, false);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[1], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    tex[0] = Unk_RtPtr(0x46f0);
    tex[1] = Unk_RtPtr(0x46f8);
    SetPsTextures(pCtx, 0, 2, tex);
    const uint8_t* pFrameSub = *(const uint8_t* const*)((const uint8_t*)pFrame + 0xe8);
    sub_0b90ea0(g_1a79368, pCtx, pFrameSub[0x7d0] ? 0x1d : 0x1c, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    ppTarget = *(void* const* const*)(*(const uint8_t* const*)(g_17a1290 + 0x5608) + 0x10);
    sub_0b30a70(pCtx, ppTarget, 0, 1, false);

    // R = camera matrix (pCam +0x00) * previous matrix (pPrev +0x310).
    const float* cm = (const float*)pCam;
    __m128 p0 = _mm_loadu_ps((const float*)(pPrev + 0x310));
    __m128 p1 = _mm_loadu_ps((const float*)(pPrev + 0x320));
    __m128 p2 = _mm_loadu_ps((const float*)(pPrev + 0x330));
    __m128 p3 = _mm_loadu_ps((const float*)(pPrev + 0x340));
    __m128 r0 = Unk_MulRow(_mm_loadu_ps(cm + 0), p0, p1, p2, p3);
    __m128 r1 = Unk_MulRow(_mm_loadu_ps(cm + 4), p0, p1, p2, p3);
    __m128 r2 = Unk_MulRow(_mm_loadu_ps(cm + 8), p0, p1, p2, p3);
    __m128 r3 = Unk_MulRow(_mm_loadu_ps(cm + 12), p0, p1, p2, p3);
    float projX = cm[0x80 / 4];   // projection m_080 row 0 x
    float projY = cm[0x94 / 4];   // projection m_080 row 1 y
    float invX = Unk_Lane0(UnkV_RecipNR(_mm_set1_ps(projX)));
    float invY = Unk_Lane0(UnkV_RecipNR(_mm_set1_ps(projY)));

    const Unk_MotionBlurParams* pParams = Unk_BlurParams(pView);
    float amount = sub_0acb5d0(pParams, pCam, pPrev);
    Unk_Vec4f v0, v1;
    sub_0acb780(&v0, &v1, amount, pParams);

    void* pGpu = NULL;
    void* pAlloc = *(void* const*)(g_1a75f30 + 0x6a8);
    float* cb = (float*)sub_0b436b0(&pAlloc, 0x140, &pGpu);
    _mm_storeu_ps(cb + 0x00, _mm_setr_ps(invX + invX, invY * -2.0f, -invX, invY));
    _mm_storeu_ps(cb + 0x04, _mm_setr_ps(projX, projY, 0.0f, 0.0f));
    _mm_storeu_ps(cb + 0x08, _mm_setr_ps(cm[0xa8 / 4], cm[0xb8 / 4], 0.0f, 0.0f));
    // Columns 0, 1 and 3 of R [V 0xacbf89..0xacbfc8].
    _mm_storeu_ps(cb + 0x0c, _mm_setr_ps(Unk_Lane0(r0), Unk_Lane0(r1), Unk_Lane0(r2), Unk_Lane0(r3)));
    _mm_storeu_ps(cb + 0x10, _mm_setr_ps(Unk_Lane0(UnkV_Splat1(r0)), Unk_Lane0(UnkV_Splat1(r1)),
                                         Unk_Lane0(UnkV_Splat1(r2)), Unk_Lane0(UnkV_Splat1(r3))));
    _mm_storeu_ps(cb + 0x14, _mm_setr_ps(Unk_Lane0(UnkV_Splat3(r0)), Unk_Lane0(UnkV_Splat3(r1)),
                                         Unk_Lane0(UnkV_Splat3(r2)), Unk_Lane0(UnkV_Splat3(r3))));
    _mm_storeu_ps(cb + 0x18, _mm_loadu_ps(v1.m));
    _mm_storeu_ps(cb + 0x1c, _mm_loadu_ps(v0.m));
    _mm_storeu_ps(cb + 0x20, _mm_setr_ps(960.0f, 540.0f, 1.0f / 960.0f, 1.0f / 1080.0f));
    // Entry count (the u64 at pFrame +0x860), as raw bits in lane 0.  The count and both arrays
    // come from pFrame (r14 reloaded from [rbp+0x40] at 0xacbe1f), not from pView->m_10.
    const uint8_t* pFr = (const uint8_t*)pFrame;
    uint32_t* cbCount = (uint32_t*)(cb + 0x24);
    cbCount[0] = *(const uint32_t*)(pFr + 0x860);
    cbCount[1] = 0;
    cbCount[2] = 0;
    cbCount[3] = 0;
    uint64_t count = *(const uint64_t*)(pFr + 0x860);
    for (uint64_t i = 0; i < count; i++)
    {
        _mm_storeu_ps(cb + 0x28 + i * 4, _mm_loadu_ps((const float*)(pFr + 0x930 + i * 0x10)));
        _mm_storeu_ps(cb + 0x3c + i * 4, _mm_loadu_ps((const float*)(pFr + 0x980 + i * 0x10)));
    }
    sub_0b437d0(&pAlloc, pCtx, cb, 0x140);
    SetPsConstantBuffers(pCtx, 2, 1, &pGpu);

    sub_0abd6e0(g_17a1290, pCtx, 0x29, 0, 0, false);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    tex[0] = Unk_RtPtr(0x3f10);
    SetPsTextures(pCtx, 0, 1, tex);
    void* samplers[2] = { g_179fb98.m_000[2], g_179fb98.m_000[0] };
    SetPsSamplers(pCtx, 0, 2, samplers);
    sub_0b90ea0(g_1a79368, pCtx, 0xa7, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    sub_0abd6e0(g_17a1290, pCtx, 0x2a, 0, 0, false);

    const uint8_t* pA = (const uint8_t*)a;
    sub_0ab33a0(g_179faf8, pCtx, pCtx2, 9, 0xe, *(const Unk_RenderCamera* const*)(pA + 0x28),
                *(void* const*)(pA + 0x30), *(void* const*)(pA + 0x48), h, pBg, (void*)pFrame, b, c, d,
                g, *(void* const*)(pA + 0x08), 0, NULL, NULL, NULL, 0);
}

// @func 0x00acc220
// [V] Compute-shader pass: a 0x70-byte constant buffer (compute slot 1), then one to three 8x8
// dispatches over the g_17a1290 +0x3ab6 x +0x3ab8 target (the middle one only when the blur amount
// is above 0), and sub_0abdd50 pass 0xab when g_181db24[0x31] is set.
void sub_0acc220(Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, const uint8_t* pFrame)
{
    bool flag = pFrame[0x16e] != 0;
    const uint8_t* pPrm = (const uint8_t*)pView->m_10;
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    float e04 = *(const float*)(pPrm + 0xe04);
    const uint8_t* pPrev = pView->m_08;
    float dcc = *(const float*)(pPrm + 0xdcc);
    float e0c = *(const float*)(pPrm + 0xe0c);
    float e08 = *(const float*)(pPrm + 0xe08);

    float x = *(const float*)(g_181a770 + 0x33c);
    float y = *(const float*)(g_181a770 + 0x340);
    float scale, bias;
    if (x > y)
    {
        scale = 1.0f / (x - y);
        bias = -(y * scale);
    }
    else
    {
        scale = 1.0f;
        bias = 0.0f;
    }

    const Unk_MotionBlurParams* pParams = Unk_BlurParams(pView);
    float amount = sub_0acb5d0(pParams, pCam, pPrev);
    Unk_Vec4f v0, v1;
    sub_0acb780(&v0, &v1, amount, pParams);   // only v1 is used here

    uint16_t div0 = *(const uint16_t*)(g_17a1290 + 0x1a6);
    uint32_t w = *(const uint16_t*)(g_17a1290 + 0x3ab6);
    uint32_t h = *(const uint16_t*)(g_17a1290 + 0x3ab8);
    uint16_t div1 = *(const uint16_t*)(g_17a1290 + 0x1a8);
    if (w == 0)
        w = 1;
    if (h == 0)
        h = 1;
    float invFar = 1.0f / pCam->m_24c;
    float invNear = 1.0f / pCam->m_248;

    void* pGpu = NULL;
    void* pAlloc = *(void* const*)(g_1a75f30 + 0x530);
    float* cb = (float*)sub_0b436b0(&pAlloc, 0x70, &pGpu);
    _mm_storeu_ps(cb + 0x00, _mm_setr_ps(invFar - invNear, invNear, 0.0f, 0.0f));
    float fw = (float)(int32_t)w;
    float fh = (float)(int32_t)h;
    _mm_storeu_ps(cb + 0x04, _mm_setr_ps(fw, fh, 1.0f / fw, 1.0f / fh));
    const uint8_t* pFrameSub = *(const uint8_t* const*)(pFrame + 0xe8);
    _mm_storeu_ps(cb + 0x08, _mm_setr_ps(*(const float*)(pFrameSub + 0x188), 0.0f, 0.0f, 0.0f));
    cb[0x0c] = dcc * dcc;
    cb[0x0d] = -(e04 * e04);
    cb[0x0e] = 1.0f / g_1526048;
    cb[0x0f] = *(const float*)(pPrm + 0xd90) * 1.5f;
    cb[0x10] = e0c * e0c;
    cb[0x11] = -(e08 * e08);
    cb[0x12] = scale;
    cb[0x13] = bias;
    if (flag && g_181a770[0x412])
    {
        _mm_storeu_ps(cb + 0x14, _mm_setr_ps(-100.0f, 100.0f, 1.0f, -2.0f));
    }
    else
    {
        cb[0x14] = v1.m[0];
        cb[0x15] = v1.m[1];
        cb[0x16] = v1.m[2];
        cb[0x17] = v1.m[3];
    }
    float inv0 = 1.0f;
    if (div0 != 0)
        inv0 = 1.0f / (float)div0;
    float inv1 = 1.0f;
    if (div1 != 0)
        inv1 = 1.0f / (float)div1;
    _mm_storeu_ps(cb + 0x18, _mm_setr_ps(inv0, inv1, 1920.0f, 1080.0f));
    void* pAlloc2 = *(void* const*)(g_1a75f30 + 0x530);
    sub_0b437d0(&pAlloc2, pCtx, cb, 0x70);

    for (uint32_t i = 0; i < *(const uint32_t*)(g_17a1290 + 0x5570); i++)
    {
        const uint8_t* pSurf = *(const uint8_t* const*)(g_17a1290 + 0x5578 + (uint64_t)i * 8);
        if (pSurf)
            sub_0b309c0(pCtx, *(void* const*)(pSurf + 0x20), i, 0);
    }
    sub_0b30860(pCtx);
    sub_0a86a40(pCtx);

    void* cbs[1] = { pGpu };
    void* nulls[3] = { NULL, NULL, NULL };
    void* srv[3] = { NULL, NULL, NULL };
    void* uav;
    void* pLabel;
    sub_0b31df0(pCtx, 1, 1, cbs);
    uav = Unk_RtPtr(0x3aa0);
    sub_0b32230(pCtx, 0, 1, &uav);
    srv[0] = Unk_RtPtr(0x3f18);
    srv[1] = Unk_RtPtr(0x3918);
    srv[2] = Unk_RtPtr(0xcc0);
    sub_0b32210(pCtx, 0, 3, srv);
    sub_0b327b0(pCtx, *(void* const*)(g_1a75f30 + 0x488));
    uint32_t gx = (w + 7) >> 3;
    uint32_t gy = (h + 7) >> 3;
    pLabel = NULL;
    sub_0b30340(pCtx, gx, gy, 1, &pLabel);
    sub_0b2ecb0(pCtx, pLabel, 1);

    if (amount > 0.0f)
    {
        uav = Unk_RtPtr(0x3b50);
        sub_0b32230(pCtx, 0, 1, &uav);
        srv[0] = Unk_RtPtr(0x3918);
        srv[1] = Unk_RtPtr(0x3a78);
        sub_0b32210(pCtx, 1, 2, srv);
        sub_0b327b0(pCtx, *(void* const*)(g_1a75f30 + 0x498));
        pLabel = NULL;
        sub_0b30340(pCtx, gx, gy, 1, &pLabel);
        sub_0b2ecb0(pCtx, pLabel, 1);
    }

    bool blurred = amount > 0.0f;
    uav = Unk_RtPtr(0x3af8);
    sub_0b32230(pCtx, 0, 1, &uav);
    srv[0] = Unk_RtPtr(0x3b28);
    srv[1] = Unk_RtPtr(0x38c0);
    srv[2] = Unk_RtPtr(0x3a78);
    sub_0b32210(pCtx, 0, 3, srv);
    sub_0b327b0(pCtx, *(void* const*)(g_1a75f30 + 0x490 + (blurred ? 0x10 : 0)));
    pLabel = NULL;
    sub_0b30340(pCtx, gx, gy, 1, &pLabel);
    sub_0b2ecb0(pCtx, pLabel, 1);
    sub_0b32210(pCtx, 0, 3, nulls);
    sub_0b30870(pCtx);

    if (g_181db24[0x31])
        sub_0abdd50(g_17a1290, pCtx, 0xab, 0, 0);
}
