// Reconstruction of TU 1272 (0xadd2d0..0xadd948, 4 functions) by render-44.
// No source-path string: the TU has no strings besides the two per-TU helper copies.  It sits
// between TU 1271 and TU 1273 (ndlib/render/frustum-corners.cpp); tu_modules.csv labels it
// ndlib/render by neighbour interpolation, so the file lives in src/unsorted/.
//
// One pass of RenderStandardPass (0xa8dbb0) on the object g_180cba8 (never read): with the
// material at pFrame +0x810 it draws into target set 0x37, then two full-screen passes (8 and 9,
// sets 0x38 / 0x37); without it the set's target is cleared to white.  Names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/camera.h"     // g_181a770
#include "unk/render.h"
#include "unk/ndlib-fx.h"   // ClearRenderSurface, sub_0abeb80, sub_0a65ea0, sub_0abdd50, g_181db24

// @func 0x00add2d0 sym=_ZL11sub_0add2d0PcmPKcz
// @func 0x00add390 sym=_ZL11sub_0add390PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0add2d0, sub_0add390)

// @func 0x00add4b0
// [V] Bare `ret` (device-init slot of g_180cba8).
void sub_0add4b0(uint8_t* p, Unk_GfxDevice* pDevice)
{
    (void)p;
    (void)pDevice;
}

static inline void* Unk_Rt(uint32_t off)
{
    return *(void* const*)(g_17a1290 + off);
}

static inline void Unk_BindSurfaceList(Unk_GfxContext* pCtx, uint32_t off)
{
    for (uint32_t i = 0; i < *(const uint32_t*)(g_17a1290 + off); i++)
    {
        const uint8_t* pSurf = *(const uint8_t* const*)(g_17a1290 + off + 8 + (uint64_t)i * 8);
        if (pSurf)
            sub_0b309c0(pCtx, *(void* const*)(pSurf + 0x20), i, 0);
    }
}

// Constant-buffer view as sub_0b6af60 reads it; the dword at +0x10 is copied too [V 0xadd58c].
static inline void Unk_CopyCbView(Unk_NgenCbView* pDst, const uint8_t* pSrc)
{
    *(uint32_t*)pDst->pad_10 = *(const uint32_t*)(pSrc + 0x10);
    pDst->m_pEntries = *(const Unk_CBufferEntry* const*)(pSrc + 8);
}

// @func 0x00add4c0
// [V] p is not read.  a is the texture table of the pass (+0x288 = g_17a1290 +0x690), c an
// optional constant-buffer view for slot 0.
void sub_0add4c0(uint8_t* p, Unk_GfxContext* pCtx, const uint8_t* pFrame, const Unk_RenderViewCtx* pView,
                 void* a, void* b, void* c)
{
    (void)p;
    Unk_NgenMatParam* pPass = *(Unk_NgenMatParam* const*)(pFrame + 0x810);
    if (pPass == NULL)
    {
        Unk_Vec4f white = { { 1.0f, 1.0f, 1.0f, 1.0f } };
        ClearRenderSurface(pCtx, Unk_Rt(0x808), &white, g_181a770[0x74c], 0);
        sub_0abeb80(g_17a1290, pCtx, 0x37, 0, 0, 1);
    }
    else
    {
        const uint8_t* pFrameSub = *(const uint8_t* const*)(pFrame + 0xe8);
        if (!pFrameSub[0x7d1])
        {
            if (!((const uint8_t*)pView->m_10)[0x1c0] || !sub_0a65ea0(sub_0abb420(pView)))
                sub_0b10480(g_1959c20, pCtx, b);
        }
        ((void**)a)[0x288 / 8] = Unk_Rt(0x690);
        sub_0abd6e0(g_17a1290, pCtx, 0x37, 0, 0, false);
        const uint8_t* pMat = *(const uint8_t* const*)(pFrame + 0x818);
        sub_0b6bea0((void*)pMat, pCtx, true);

        Unk_NgenCbView views[8];
        sub_0b63b20((Unk_CBufferBindList*)views);
        uint32_t n = 0;
        if (c)
        {
            Unk_CopyCbView(&views[0], (const uint8_t*)c);
            n = *(const uint32_t*)c;
        }
        views[0].m_count = n;
        pMat = *(const uint8_t* const*)(pFrame + 0x818);
        *(uint32_t*)views[2].pad_10 = *(const uint32_t*)(pMat + 0x30);
        views[2].m_pEntries = *(const Unk_CBufferEntry* const*)(pMat + 0x28);
        views[2].m_count = *(const uint32_t*)(pMat + 0x20);
        sub_0b6af60(*(Unk_NgenMatParam* const*)(pFrame + 0x810), pCtx, views, (void* const*)a, NULL, NULL,
                    NULL, NULL, NULL, NULL, NULL, NULL);
        sub_0b90c10((Unk_PostShape*)g_1a79368, pCtx);
        Unk_BindSurfaceList(pCtx, 0x5980);

        sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[0]);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        sub_0a869f0(pCtx);
        uint16_t div0 = *(const uint16_t*)(g_17a1290 + 0x1a6);
        uint16_t div1 = *(const uint16_t*)(g_17a1290 + 0x1a8);
        void* pGpu = NULL;
        void* pAlloc = *(void* const*)(g_1a75f30 + 0x6f0);
        float* cb = (float*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
        float sx = 4.0f;
        if (div0 != 0)
            sx = 4.0f / (float)div0;
        float sy = 4.0f;
        if (div1 != 0)
            sy = 4.0f / (float)div1;
        cb[0] = sx;
        cb[1] = sy;
        cb[2] = 0.0f;
        cb[3] = 0.0f;
        void* pAlloc2 = *(void* const*)(g_1a75f30 + 0x6f0);
        sub_0b437d0(&pAlloc2, pCtx, cb, 0x10);
        void* cbs[1] = { pGpu };
        SetVsConstantBuffers(pCtx, 1, 1, cbs);

        sub_0abd6e0(g_17a1290, pCtx, 0x38, 0, 0, false);
        void* tex[1] = { Unk_Rt(0x7f0) };
        SetPsTextures(pCtx, 0, 1, tex);
        sub_0b90ea0(g_1a79368, pCtx, 8, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
        Unk_BindSurfaceList(pCtx, 0x59d0);

        sub_0abd6e0(g_17a1290, pCtx, 0x37, 0, 0, false);
        void* tex2[1] = { Unk_Rt(0x848) };
        SetPsTextures(pCtx, 0, 1, tex2);
        sub_0b90ea0(g_1a79368, pCtx, 9, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    }
    if (g_181db24[0xb])
        sub_0abdd50(g_17a1290, pCtx, 0x17, 0, 0);
}
