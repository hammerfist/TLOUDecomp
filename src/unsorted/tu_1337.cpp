// Reconstruction of TU 1337 (0xb8b340..0xb8f20c, 8 functions): post-processing passes over
// colour target 28 and a compute chain run on the async-compute queue.
// Reconstruction by render-59: 7 of 8 functions.
//
// Path UNRESOLVED.  The TU has no strings besides those of the per-TU helper pair.  It sits
// between ndlib/render/post/post-shading-win.cpp (TU 1336) and TU 1338 (no path), before
// ndlib/render/post/post-shape-win.cpp (TU 1339); db/curated/tu_modules.csv gives
// ndlib/render/post (neighbour interpolation, medium).  The file name stays tu_1337.cpp
// (src/unsorted/AGENTS.md).
//
// What the code does [V]:
//   * sub_0b8b520 / sub_0b8b920: full-screen passes (techniques 0x7d / 0x7e by the byte
//     g_181a770 +0x7d2, and technique 0) that read colour target 28 and write the back-buffer
//     surfaces of the render-target manager (m_7a08[frame % 3]), with the surfaces of target set 85
//     bound first.  sub_0b8b520 also fills a 0x20-byte pixel constant block: 1 / display width,
//     1 / display height (g_179f820 +0x08 / +0x0c) and four dwords of g_181a770 (+0x1bc,
//     +0x1c0, +0x1c4, +0x7f0).
//   * sub_0b8b730: compute version of sub_0b8b520 on the graphics queue (shader render globals
//     +0x4f8 / +0x500, the same constants, output UAV m_7a10[frame % 3], 8 x 8 groups).
//   * sub_0b8ba60: compute pass with an 0x44-byte SRT (target 28, m_7a30[frame % 3], g_181a770
//     +0x7f0), shader render globals +0x4d8.
//   * sub_0b8bbd0 (caller AppendAsyncComputeJobs): a chain of ten compute dispatches on the
//     async-compute queue over colour targets 61, 122, 123, 124 and 147 at half the size of
//     colour target 4, with labels waited on between the stages.  The settings at job +0xe0 go
//     through sub_0b87310 (post-shading-win.cpp); the camera at job +0xd8 gives the projection
//     terms +0xa8 / +0xb8.  The tile sizes are 2 * g_181a770 +0x110 and 4 * g_181a770 +0x114;
//     several stages use 48-pixel rows (1 / 48) and 64-wide groups ((n + 63) / 64).
//     What the passes compute is UNRESOLVED (no strings).
//
// Every sub_0b2c400 call passes r9 = "" (0x1182962), which the five-argument prototype of
// sub_0b2c400 does not cover (the callee never reads r9); UNRESOLVED, as in tu_1301.cpp /
// tu_1304.cpp.
//
// NOT reconstructed (released): 0xb8c520 (11500 bytes, over the 8 KB limit of this pass).
//
// The first two functions are the per-TU ndlib helper pair (src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"          // Unk_AllocContext
#include "unk/render.h"
#include "unk/ndlib-fx.h"         // g_17a1290, g_1a75f30, g_1a79368, sub_0b309c0, sub_0b436b0, sub_0b90ea0
#include "unk/ndlib-io.h"         // g_179f820
#include "unk/level.h"            // g_181a770, sub_0c81270
#include "unk/corelib-memory.h"   // sub_0c81190
#include "unk/gnmx.h"             // sub_0e08d30, sub_0dfccf0

// @func 0x00b8b340 sym=_ZL11sub_0b8b340PcmPKcz
// @func 0x00b8b400 sym=_ZL11sub_0b8b400PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b8b340, sub_0b8b400)

static inline Unk_RenderTargetMgr* Tu1337_Rt()
{
    return (Unk_RenderTargetMgr*)g_17a1290;
}

// Surfaces of target set 85 to slots 0..n-1 (g_17a1290 +0x62e0 / +0x62e8); the count is re-read
// after every call [V 0xb8b5af].
static inline void Tu1337_BindSet85(Unk_GfxContext* pCtx)
{
    Unk_RenderTargetMgr* rt = Tu1337_Rt();
    for (uint32_t i = 0; i < rt->m_sets[85].m_count; i++) {
        Unk_RtColorTarget* t = rt->m_sets[85].m_targets[i];
        if (t)
            sub_0b309c0(pCtx, t->m_surfaces, i, 0);
    }
}

// The 0x20-byte constant block of sub_0b8b520 / sub_0b8b730.  Dwords 2..5 are copied as raw
// 32-bit values (their type is UNRESOLVED).
static inline void Tu1337_FillConstants(float* cb, uint32_t w, uint32_t h)
{
    uint32_t* u = (uint32_t*)cb;
    cb[0] = 1.0f / (float)w;
    cb[1] = 1.0f / (float)h;
    u[2] = *(const uint32_t*)(g_181a770 + 0x1bc);
    const uint64_t pair = *(const uint64_t*)(g_181a770 + 0x1c0);   // one 8-byte load [V 0xb8b667]
    u[3] = (uint32_t)pair;
    u[4] = (uint32_t)(pair >> 32);
    u[5] = *(const uint32_t*)(g_181a770 + 0x7f0);
}

// The constant allocator of render globals +0x6b0 is passed through a local copy of the pointer
// (one copy per call) [V 0xb8b610, 0xb8b689].
static inline void* Tu1337_Alloc()
{
    return *(void* const*)(g_1a75f30 + 0x6b0);
}

// @func 0x00b8b520
// Caller sub_000e150 (table).
void sub_0b8b520(Unk_GfxContext* pCtx)
{
    Unk_RenderTargetMgr* rt = Tu1337_Rt();
    sub_0a869f0(pCtx);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    Tu1337_BindSet85(pCtx);
    sub_0abdcb0(rt, pCtx, 0, true);
    void* tex[1] = { rt->m_colors[28].m_view };
    SetPsTextures(pCtx, 0, 1, tex);

    void* pGpu = NULL;
    void* alloc = Tu1337_Alloc();
    float* cb = (float*)sub_0b436b0(&alloc, 0x20, &pGpu);
    Tu1337_FillConstants(cb, g_179f820.field_08, g_179f820.field_0c);
    void* alloc2 = Tu1337_Alloc();
    sub_0b437d0(&alloc2, pCtx, cb, 0x20);
    void* cbs[1] = { pGpu };
    SetPsConstantBuffers(pCtx, 0, 1, cbs);

    const uint32_t technique = g_181a770[0x7d2] != 0 ? 0x7e : 0x7d;
    sub_0b90ea0(g_1a79368, pCtx, technique, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    sub_0b309c0(pCtx, &rt->m_7a08[sub_0b3a620()], 0, 0);
    sub_0abdcb0(rt, pCtx, 1, false);
}

// @func 0x00b8b730
// Compute version of sub_0b8b520 (graphics queue).  Caller sub_000e150 (table).
void sub_0b8b730(Unk_GfxContext* pCtx)
{
    Unk_RenderTargetMgr* rt = Tu1337_Rt();
    sub_0a86a40(pCtx);
    Tu1337_BindSet85(pCtx);
    void* views[1] = { rt->m_colors[28].m_view };
    sub_0b32210(pCtx, 0, 1, views);
    void* uavs[1] = { rt->m_7a10[sub_0b3a620()] };
    sub_0b32230(pCtx, 0, 1, uavs);

    void* pGpu = NULL;
    void* alloc = Tu1337_Alloc();
    float* cb = (float*)sub_0b436b0(&alloc, 0x20, &pGpu);
    const uint32_t w = g_179f820.field_08;
    const uint32_t h = g_179f820.field_0c;
    Tu1337_FillConstants(cb, w, h);
    void* alloc2 = Tu1337_Alloc();
    sub_0b437d0(&alloc2, pCtx, cb, 0x20);
    void* cbs[1] = { pGpu };
    sub_0b31df0(pCtx, 0, 1, cbs);

    const uint32_t shader = g_181a770[0x7d2] != 0 ? 0xa0 : 0x9f;   // render globals +0x500 / +0x4f8
    sub_0b327b0(pCtx, ((void* const*)g_1a75f30)[shader]);
    void* pLabel = NULL;
    sub_0b30340(pCtx, (w + 7) >> 3, (h + 7) >> 3, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
    sub_0abdcb0(rt, pCtx, 1, false);
}

// @func 0x00b8b920
// As sub_0b8b520 with technique 0 and no constants.  Caller sub_000e150 (table).
void sub_0b8b920(Unk_GfxContext* pCtx)
{
    Unk_RenderTargetMgr* rt = Tu1337_Rt();
    sub_0a869f0(pCtx);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    Tu1337_BindSet85(pCtx);
    sub_0abdcb0(rt, pCtx, 0, true);
    void* tex[1] = { rt->m_colors[28].m_view };
    SetPsTextures(pCtx, 0, 1, tex);
    sub_0b90ea0(g_1a79368, pCtx, 0, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    sub_0b309c0(pCtx, &rt->m_7a08[sub_0b3a620()], 0, 0);
    sub_0abdcb0(rt, pCtx, 1, false);
}

// SRT of sub_0b8ba60, 0x44 bytes [V 0xb8bac1].  File-local overlay.
struct Tu1337_Srt44
{
    Unk_TSharp32 m_00;   // +0x00 colour target 28
    Unk_TSharp32 m_20;   // +0x20 m_7a30[frame % 3], then sub_0b43ed0(.., 0x6d)
    uint32_t     m_40;   // +0x40 g_181a770 +0x7f0
};

// @func 0x00b8ba60
// Caller sub_000e150 (table).
void sub_0b8ba60(Unk_GfxContext* pCtx)
{
    Unk_RenderTargetMgr* rt = Tu1337_Rt();
    Tu1337_BindSet85(pCtx);
    Unk_AllocContext ctx = { 0x45 };
    Tu1337_Srt44* pSrt = (Tu1337_Srt44*)sub_0c81190(0x44, &ctx);
    void* view = rt->m_colors[28].m_view;
    pSrt->m_00 = sub_0b43be0((const uint64_t*)&view);
    pSrt->m_20 = sub_0b43be0((const uint64_t*)&rt->m_7a30[sub_0b3a620()]);
    sub_0b43ed0(&pSrt->m_20, 0x6d);
    pSrt->m_40 = *(const uint32_t*)(g_181a770 + 0x7f0);
    sub_0b327b0(pCtx, *(void* const*)(g_1a75f30 + 0x4d8));
    sub_0b31ad0(pCtx, &pSrt, 8);
    void* pLabel = NULL;
    sub_0b30340(pCtx, (g_179f820.field_08 + 7) >> 3, (g_179f820.field_0c + 7) >> 3, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
    sub_0dfccf0((Unk_GnmxGfxContext*)pCtx, 0x38, 0, 1);
}

// SRTs of sub_0b8bbd0 (allocated with sub_0c81270(size, {0x32}, 0x10)).  File-local overlays.
struct Tu1337_SrtA0   // 0xa0 bytes
{
    Unk_TSharp32 m_00;       // +0x00 colour target 61 (sub_0e08d30 0x6d)
    Unk_TSharp32 m_20;       // +0x20 colour target 123 (sub_0e08d30 0x6d)
    Unk_TSharp32 m_40;       // +0x40 depth target 2, view 0
    Unk_TSharp32 m_60;       // +0x60 colour target 147, or g_1a39230 when job +0x174 is clear
    float        m_80[2];    // +0x80 sub_0b87310 pOut1 x, y
    float        m_88[2];    // +0x88 sub_0b87310 pOut2 x, y
    float        m_90[2];    // +0x90 sub_0b87310 pOut3 x, y
    float        m_98;       // +0x98 camera +0xa8
    float        m_9c;       // +0x9c camera +0xb8
};
struct Tu1337_Srt50   // 0x50 bytes
{
    Unk_TSharp32 m_00;       // +0x00 colour target 124 (sub_0e08d30 0x6d)
    Unk_TSharp32 m_20;       // +0x20 colour target 123
    int32_t      m_40;       // +0x40 half width
    int32_t      m_44;       // +0x44 half height
    int32_t      m_48;       // +0x48 0x18
    int32_t      m_4c;       // +0x4c horizontal tile count
};
struct Tu1337_Srt80   // 0x80 bytes
{
    Unk_TSharp32 m_00;       // +0x00 colour target 122 (sub_0e08d30 0x6d)
    Unk_TSharp32 m_20;       // +0x20 colour target 123
    Unk_TSharp32 m_40;       // +0x40 colour target 124
    int32_t      m_60;       // +0x60 half width
    int32_t      m_64;       // +0x64 half height
    int32_t      m_68;       // +0x68 0x18
    int32_t      m_6c;       // +0x6c horizontal tile count
    float        m_70;       // +0x70 1 / 48 (0x3caaaaab)
};
struct Tu1337_Srt60   // 0x60 bytes
{
    Unk_TSharp32 m_00;       // +0x00 colour target 123 (sub_0e08d30 0x6d)
    Unk_TSharp32 m_20;       // +0x20 colour target 122
    int32_t      m_40;       // +0x40 half width
    int32_t      m_44;       // +0x44 half height
    int32_t      m_48;       // +0x48 0x18
    int32_t      m_4c;       // +0x4c vertical tile count
    float        m_50;       // +0x50 1 / 48
};

// Descriptor of a texture handle through a local copy of the handle [V 0xb8bd66].
static inline Unk_TSharp32 Tu1337_TSharp(void* h)
{
    return sub_0b43be0((const uint64_t*)&h);
}

static inline void* Tu1337_Shader(uint32_t off)
{
    return *(void* const*)(g_1a75f30 + off);
}

// @func 0x00b8bbd0
// Caller AppendAsyncComputeJobs.  pJob: +0xd8 camera, +0xe0 settings, +0x174 flag [V].
void sub_0b8bbd0(void** ppCompute, const uint8_t* pJob)
{
    Unk_RenderTargetMgr* rt = Tu1337_Rt();
    const uint8_t* pSettings = *(const uint8_t* const*)(pJob + 0xe0);
    const uint8_t* pCam = *(const uint8_t* const*)(pJob + 0xd8);
    const uint32_t w = rt->m_colors[4].m_width != 0 ? rt->m_colors[4].m_width : 1;
    const uint32_t h = rt->m_colors[4].m_height != 0 ? rt->m_colors[4].m_height : 1;
    float out0[4], out1[4], out2[4], out3[4];
    float scale = 0.0f;
    sub_0b87310(g_1a75f30, out0, out1, out2, out3, &scale, pSettings);   // out0, scale unused

    const float halfW = (float)(int32_t)(w >> 1);
    const float halfH = (float)(int32_t)(h >> 1);
    const uint64_t tiles = *(const uint64_t*)(g_181a770 + 0x110);   // one 8-byte load [V 0xb8bcc3]
    const float tileW = (float)((uint32_t)tiles * 2);
    const float tileH = (float)((uint32_t)(tiles >> 32) * 4);
    const float tilesW = (halfW + -48.0f + tileW + -1.0f) / tileW;
    const float tilesH = (halfH + -48.0f + tileH + -1.0f) / tileH;
    const uint32_t rowsH = (uint32_t)((halfH + 63.0f) * 0.015625f);

    // Stage 1: SRT 0xa0, shader +0x480, (w / 8) x (h / 8) groups.
    Unk_AllocContext ctxA = { 0x32 };
    Tu1337_SrtA0* pA = (Tu1337_SrtA0*)sub_0c81270(0xa0, &ctxA, 0x10);
    pA->m_00 = Tu1337_TSharp(rt->m_colors[61].m_view);
    pA->m_20 = Tu1337_TSharp(rt->m_colors[123].m_view);
    sub_0e08d30(&pA->m_00, 0x6d);
    sub_0e08d30(&pA->m_20, 0x6d);
    pA->m_40 = Tu1337_TSharp(rt->m_depths[2].m_views[0]);
    pA->m_60 = Tu1337_TSharp(pJob[0x174] != 0 ? rt->m_colors[147].m_view : g_1a39230);
    pA->m_80[0] = out1[0];
    pA->m_80[1] = out1[1];
    pA->m_88[0] = out2[0];
    pA->m_88[1] = out2[1];
    pA->m_90[0] = out3[0];
    pA->m_90[1] = out3[1];
    pA->m_98 = *(const float*)(pCam + 0xa8);
    pA->m_9c = *(const float*)(pCam + 0xb8);
    SetCsShader(ppCompute, (void**)Tu1337_Shader(0x480));
    SetCsSrt(ppCompute, &pA, 8);
    uint32_t* label0 = NULL;
    sub_0b2c400(ppCompute, (w + 7) >> 3, (h + 7) >> 3, 1, &label0);
    sub_0b2c610(ppCompute, label0, 1);

    // Stage 2: SRT 0x50, shaders +0xc8, +0xd0 (1 x halfH) and +0xd8 (tileW x halfH).
    uint32_t* labelA = NULL;
    uint32_t* labelB = NULL;
    uint32_t* labelC = NULL;
    Unk_AllocContext ctxB = { 0x32 };
    Tu1337_Srt50* pB = (Tu1337_Srt50*)sub_0c81270(0x50, &ctxB, 0x10);
    pB->m_00 = Tu1337_TSharp(rt->m_colors[124].m_view);
    sub_0e08d30(&pB->m_00, 0x6d);
    pB->m_20 = Tu1337_TSharp(rt->m_colors[123].m_view);
    const int32_t iHalfW = (int32_t)halfW;
    const int32_t iHalfH = (int32_t)halfH;
    const int32_t iTilesW = (int32_t)tilesW;
    pB->m_40 = iHalfW;
    pB->m_44 = iHalfH;
    pB->m_48 = 0x18;
    pB->m_4c = iTilesW;
    SetCsSrt(ppCompute, &pB, 8);
    SetCsShader(ppCompute, (void**)Tu1337_Shader(0xc8));
    const uint32_t uHalfH = (uint32_t)halfH;
    sub_0b2c400(ppCompute, 1, uHalfH, 1, &labelA);
    SetCsShader(ppCompute, (void**)Tu1337_Shader(0xd0));
    sub_0b2c400(ppCompute, 1, uHalfH, 1, &labelB);
    SetCsShader(ppCompute, (void**)Tu1337_Shader(0xd8));
    const uint32_t uTileW = (uint32_t)tileW;
    sub_0b2c400(ppCompute, uTileW, uHalfH, 1, &labelC);

    // Stage 3: SRT 0x80, shaders +0xe0, +0xe8 (1 x rows) and +0xf0 (tileW x rows), each after
    // the matching stage-2 label.
    Unk_AllocContext ctxC = { 0x32 };
    Tu1337_Srt80* pC = (Tu1337_Srt80*)sub_0c81270(0x80, &ctxC, 0x10);
    pC->m_00 = Tu1337_TSharp(rt->m_colors[122].m_view);
    sub_0e08d30(&pC->m_00, 0x6d);
    pC->m_20 = Tu1337_TSharp(rt->m_colors[123].m_view);
    pC->m_40 = Tu1337_TSharp(rt->m_colors[124].m_view);
    pC->m_60 = iHalfW;
    pC->m_64 = iHalfH;
    pC->m_68 = 0x18;
    pC->m_6c = iTilesW;
    pC->m_70 = 1.0f / 48.0f;
    SetCsSrt(ppCompute, &pC, 8);
    sub_0b2c610(ppCompute, labelA, 1);
    SetCsShader(ppCompute, (void**)Tu1337_Shader(0xe0));
    uint32_t* labelD = NULL;
    sub_0b2c400(ppCompute, 1, rowsH, 1, &labelD);
    sub_0b2c610(ppCompute, labelB, 1);
    SetCsShader(ppCompute, (void**)Tu1337_Shader(0xe8));
    uint32_t* labelE = NULL;
    sub_0b2c400(ppCompute, 1, rowsH, 1, &labelE);
    sub_0b2c610(ppCompute, labelC, 1);
    SetCsShader(ppCompute, (void**)Tu1337_Shader(0xf0));
    uint32_t* labelF = NULL;
    sub_0b2c400(ppCompute, uTileW, rowsH, 1, &labelF);
    sub_0b2c610(ppCompute, labelD, 1);
    sub_0b2c610(ppCompute, labelE, 1);
    sub_0b2c610(ppCompute, labelF, 1);

    // Stage 4: SRT 0x60, shaders +0x108 (cols x tileH), +0xf8 and +0x100 (cols x 1).
    Unk_AllocContext ctxD = { 0x32 };
    Tu1337_Srt60* pD = (Tu1337_Srt60*)sub_0c81270(0x60, &ctxD, 0x10);
    pD->m_00 = Tu1337_TSharp(rt->m_colors[123].m_view);
    sub_0e08d30(&pD->m_00, 0x6d);
    pD->m_20 = Tu1337_TSharp(rt->m_colors[122].m_view);
    pD->m_40 = iHalfW;
    pD->m_44 = iHalfH;
    pD->m_48 = 0x18;
    pD->m_4c = (int32_t)tilesH;
    pD->m_50 = 1.0f / 48.0f;
    SetCsSrt(ppCompute, &pD, 8);
    const uint32_t colsW = (uint32_t)((halfW + 63.0f) * 0.015625f);
    SetCsShader(ppCompute, (void**)Tu1337_Shader(0x108));
    uint32_t* labelG = NULL;
    sub_0b2c400(ppCompute, colsW, (uint32_t)tileH, 1, &labelG);
    SetCsShader(ppCompute, (void**)Tu1337_Shader(0xf8));
    uint32_t* labelH = NULL;
    sub_0b2c400(ppCompute, colsW, 1, 1, &labelH);
    SetCsShader(ppCompute, (void**)Tu1337_Shader(0x100));
    uint32_t* labelI = NULL;
    sub_0b2c400(ppCompute, colsW, 1, 1, &labelI);
    sub_0b2c610(ppCompute, labelG, 1);
    sub_0b2c610(ppCompute, labelH, 1);
    sub_0b2c610(ppCompute, labelI, 1);
}
