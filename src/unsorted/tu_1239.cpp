// Reconstruction of TU 1239 (0xaa70b0..0xaa80b4, 3 functions, all here) by render-43.
// No source-path string (the TU's only strings are those of the per-TU assert helper); it sits
// between TU 1238 (path unknown) and ndlib/render/render-camera.cpp (TU 1240), so it is an
// ndlib/render TU of unknown name.  The first two functions are the per-TU helper copies.
//
// sub_0aa7290 (caller sub_0a8ecb0, render-mgr.cpp) is one render pass gated by render option
// byte +0x6ea and by mode 0 of g_1526120 (+0x54).  Two parts, each drawing the instance list with
// sub_0ab33a0 (pass/kind (5, 10) then (4, 10)) into targets bound by sub_0abdad0 and resolving
// them with a full-screen quad (0x5a, or 0x5b when g_179f820 +0x60 <= 1) into set 3:
//   A (only when option byte +0x215 is clear): also clears set 3 first and then runs two
//     ping-pong rounds of quads 8 / 9 between sets 4 and 3 over colour targets 106 / 107, with
//     a texel-size constant scaled by 1.88 (by 1.88 * tiles during a hi-res capture pass);
//     sub_0abdd50(set 0x6a) when g_181db24 +0x0a.
//   B (always): the same draw without the clear and the blur; then, when g_181db24 +0x12, binds
//     set 0 and calls sub_0abdd50(set 4).
// What the pass renders is UNRESOLVED (no strings); the two blur rounds and the w*h constant are
// all that the code shows.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"
#include "unk/ndlib-fx.h"         // g_17a1290, g_1a75f30, g_1a79368, g_181db24, sub_0abdd50, sub_0b436b0
#include "unk/ndlib-gui.h"        // sub_0b63030
#include "unk/ndlib-io.h"         // Unk_179f820 g_179f820

// @func 0x00aa70b0 sym=_ZL11sub_0aa70b0PcmPKcz
// @func 0x00aa7170 sym=_ZL11sub_0aa7170PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aa70b0, sub_0aa7170)

// Second texture of the pairs bound by sub_0aa7290: render globals +0x7a8 when g_179da98 is set,
// otherwise +0x7a0 (each a pointer to a texture block; +0x20 / +0x18 read) [V 0xaa73a1].
static inline void** Tu1239_Global(uint32_t off)
{
    return *(void***)(g_1a75f30 + off);
}

// Particle-draw arguments of sub_0b63030 (0x38 bytes cleared first) [V 0xaa744e].
struct Tu1239_DrawArgs   // file-local
{
    void*    m_00;
    void*    m_08[4];
    uint64_t m_28;
    uint8_t  pad_30[8];
};

// Binds the colour surfaces of render-target set 'set' (count re-read after each call).
static inline void Tu1239_BindSetSurfaces(Unk_GfxContext* pCtx, uint32_t set)
{
    Unk_RtSet& s = ((Unk_RenderTargetMgr*)g_17a1290)->m_sets[set];
    for (uint32_t i = 0; i < s.m_count; i++)
    {
        Unk_RtColorTarget* t = s.m_targets[i];
        if (t)
            sub_0b309c0(pCtx, t->m_surfaces, i, 0);
    }
}

// The draw shared by both parts: buffer (render globals +0x798)->+0x20 prepared with (-1, -1),
// targets {+0x798 +0x20, +0x7a0 / +0x7a8 +0x20} bound to set 0 with sub_0abdad0, the
// particle-draw constants, then sub_0ab33a0(pass, kind 10).
static inline void Tu1239_Draw(Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, const uint8_t* sv,
                               Unk_CBufferPool* pPool0, uint8_t* pPools, Unk_CBufferPool* pPool6, void* s0,
                               void* s1, void* s2, void* s3, void* s4, void* s5, uint8_t* s6, uint32_t pass)
{
    int64_t mask[2] = { -1, -1 };
    sub_0b31050(pCtx, Tu1239_Global(0x798)[4], mask);
    struct { uint64_t m_00; uint32_t m_08; } clr = { 0, 0 };
    void* tex[2];
    tex[0] = Tu1239_Global(0x798)[4];
    if (g_179da98[0])
        tex[1] = Tu1239_Global(0x7a8)[4];
    else
        tex[1] = Tu1239_Global(0x7a0)[4];
    sub_0abdad0((Unk_RenderTargetMgr*)g_17a1290, pCtx, 0, 2, 2, tex, &clr, 0, 0);

    Tu1239_DrawArgs args;
    memset(&args, 0, 0x38);
    args.m_00 = *(void* const*)(sv + 0x30);
    args.m_08[0] = s0;
    args.m_08[1] = s1;
    args.m_08[2] = s2;
    args.m_08[3] = tex;
    args.m_28 = 0;
    sub_0b63030(pPools, pCtx, &args, NULL, true);
    sub_0ab33a0(g_179faf8, pCtx, pCtx2, pass, 0xa, *(const Unk_RenderCamera* const*)(sv + 0x28),
                *(void* const*)(sv + 0x30), *(void* const*)(sv + 0x48), (Unk_FgInstanceList*)s4, s5, s6, pPool0,
                pPools, pPool6, s3, *(void* const*)(sv + 0x08), 0, NULL, NULL, NULL, 0);
}

// Pixel constant (width, height, width * height) of g_179f820 in 16 bytes of the allocator at
// render globals +0x538 (the fourth word is not written [V 0xaa763d..0xaa7646]); returns the
// GPU address.
static inline void* Tu1239_ScreenConstant(Unk_GfxContext* pCtx, uint32_t w, uint32_t h)
{
    void* pGpu = NULL;
    void* pAlloc = *(void**)(g_1a75f30 + 0x538);
    uint32_t* pCb = (uint32_t*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
    pCb[0] = w;
    pCb[1] = h;
    pCb[2] = w * h;
    void* pCommit = *(void**)(g_1a75f30 + 0x538);
    sub_0b437d0(&pCommit, pCtx, pCb, 0x10);
    return pGpu;
}

// The resolve into set 3: pixel constant in PS slot 1, textures {+0x798, +0x7a0}->+0x18, quad
// 0x5a (0x5b when g_179f820 +0x60 <= 1).
static inline void Tu1239_Resolve(Unk_GfxContext* pCtx, void* pGpu, void** tex)
{
    void* cb[1] = { pGpu };
    SetPsConstantBuffers(pCtx, 1, 1, cb);
    SetPsTextures(pCtx, 0, 2, tex);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[2], NULL, NULL, 0xff);
    uint32_t quad = g_179f820.field_60 > 1 ? 0x5a : 0x5b;
    sub_0b90ea0(g_1a79368, pCtx, quad, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// One blur step: set 'set', colour target 'target' in slot 0, quad 'shape'.
static inline void Tu1239_Quad(Unk_GfxContext* pCtx, uint32_t set, uint32_t target, uint32_t shape)
{
    Unk_RenderTargetMgr* rt = (Unk_RenderTargetMgr*)g_17a1290;
    sub_0abd6e0(g_17a1290, pCtx, set, 0, 0, 0);
    void* tex[1] = { rt->m_colors[target].m_view };
    SetPsTextures(pCtx, 0, 1, tex);
    sub_0b90ea0(g_1a79368, pCtx, shape, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x00aa7290
// Caller sub_0a8ecb0 (render-mgr.cpp).  Parts A and B: see the file header.
void sub_0aa7290(Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, Unk_SceneView* pSceneView, Unk_CBufferPool* pPool0,
                 uint8_t* pPools, Unk_CBufferPool* pPool6, void* s0, void* s1, void* s2, void* s3, void* s4,
                 void* s5, uint8_t* s6)
{
    const Unk_RenderOptions* opts = (const Unk_RenderOptions*)g_181a770;
    if (!g_181a770[0x6ea])
        return;
    if (*(const int32_t*)(g_1526120 + 0x54) != 0)
        return;
    Unk_RenderTargetMgr* rt = (Unk_RenderTargetMgr*)g_17a1290;
    const uint8_t* sv = (const uint8_t*)pSceneView;
    void* zeros[0x14];
    memset(zeros, 0, sizeof(zeros));

    if (!g_181a770[0x215])
    {
        // Part A.
        Tu1239_Draw(pCtx, pCtx2, sv, pPool0, pPools, pPool6, s0, s1, s2, s3, s4, s5, s6, 5);
        SetPsTextures(pCtx, 0, 0x14, zeros);
        sub_0abd6a0(rt, pCtx, 3);
        sub_0a869f0(pCtx);
        sub_0a86a40(pCtx);
        uint32_t w = g_179f820.field_08;   // kept for the blur constant [V 0xaa75dd]
        uint32_t h = g_179f820.field_0c;
        void* tex[2] = { Tu1239_Global(0x798)[3], Tu1239_Global(0x7a0)[3] };
        void* pGpu = Tu1239_ScreenConstant(pCtx, w, h);

        Unk_Vec4f zero = { { 0.0f, 0.0f, 0.0f, 0.0f } };
        if (rt->m_sets[3].m_count)
        {
            uint8_t a = (*(const uint8_t* const*)(s6 + 0xe8))[0x74c];
            for (uint32_t i = 0; i < rt->m_sets[3].m_count; i++)
                ClearRenderSurface(pCtx, rt->m_sets[3].m_targets[i]->m_surfaces, &zero, a, i);   // no NULL test [V 0xaa76bf]
        }
        sub_0abd6e0(g_17a1290, pCtx, 3, 0, 0, 0);
        Tu1239_Resolve(pCtx, pGpu, tex);
        Tu1239_BindSetSurfaces(pCtx, 3);
        SetPsTextures(pCtx, 0, 2, zeros);

        // Blur scale: 1.88, times the tiles per side (+0x48c, unsigned) while a hi-res capture
        // pass (+0x490, in 1..passes-1) runs with option byte +0x471.
        float scale = 1.88f;
        if (g_181a770[0x471])
        {
            int32_t idx = opts->m_subPixelIdx;
            if (idx > 0 && (uint32_t)idx < (uint32_t)sub_0aebcd0(opts))
                scale = (float)(uint32_t)opts->field_48c * 1.88f;
        }
        void* pTexelGpu = NULL;
        void* pAlloc = *(void**)(g_1a75f30 + 0x6f0);
        float* pCb = (float*)sub_0b436b0(&pAlloc, 0x10, &pTexelGpu);
        pCb[0] = scale / (float)w;
        pCb[1] = scale / (float)h;
        pCb[2] = 0.0f;
        pCb[3] = 0.0f;
        void* pCommit = *(void**)(g_1a75f30 + 0x6f0);
        sub_0b437d0(&pCommit, pCtx, pCb, 0x10);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        void* vcb[1] = { pTexelGpu };
        SetVsConstantBuffers(pCtx, 1, 1, vcb);

        Tu1239_Quad(pCtx, 4, 106, 8);
        Tu1239_BindSetSurfaces(pCtx, 4);
        SetPsTextures(pCtx, 0, 1, zeros);
        Tu1239_Quad(pCtx, 3, 107, 9);
        Tu1239_BindSetSurfaces(pCtx, 3);
        SetPsTextures(pCtx, 0, 1, zeros);
        Tu1239_Quad(pCtx, 4, 106, 8);
        Tu1239_BindSetSurfaces(pCtx, 4);
        SetPsTextures(pCtx, 0, 1, zeros);
        Tu1239_Quad(pCtx, 3, 107, 9);
        SetPsTextures(pCtx, 0, 1, zeros);
        if (g_181db24[0x0a])
            sub_0abdd50(g_17a1290, pCtx, 0x6a, 0, 0);
    }

    // Part B.
    Tu1239_Draw(pCtx, pCtx2, sv, pPool0, pPools, pPool6, s0, s1, s2, s3, s4, s5, s6, 4);
    SetPsTextures(pCtx, 0, 0x14, zeros);
    sub_0b30880(pCtx);
    sub_0abd6a0(rt, pCtx, 3);
    sub_0a869f0(pCtx);
    sub_0a86a40(pCtx);
    void* tex[2] = { Tu1239_Global(0x798)[3], Tu1239_Global(0x7a0)[3] };
    void* pGpu = Tu1239_ScreenConstant(pCtx, g_179f820.field_08, g_179f820.field_0c);
    sub_0abd6e0(g_17a1290, pCtx, 3, 0, 0, 0);
    Tu1239_Resolve(pCtx, pGpu, tex);
    SetPsTextures(pCtx, 0, 2, zeros);
    if (g_181db24[0x12])
    {
        Tu1239_BindSetSurfaces(pCtx, 0);
        sub_0abdd50(g_17a1290, pCtx, 4, 0, 0);
    }
}
