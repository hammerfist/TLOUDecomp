// Reconstruction of TU 1337 (0xb8b340..0xb8f20c, 8 functions): post-processing passes over
// colour target 28, a compute chain run on the async-compute queue, and the post-processing
// driver sub_0b8c520.
// Reconstruction by render-59 (7 functions) and render-83 (sub_0b8c520, from the partial notes of
// render-73): 8 of 8 functions.
//
// Path UNRESOLVED.  The TU has no path string (besides the helper pair, only the 'Gpu Avg Lum'
// format of sub_0b8c520).  It sits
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
//   * sub_0b8c520 (11500 bytes, caller sub_0a95470; render-83): the post-processing driver.
//     pFrame +0x870 == 0: a technique-0 copy of colour target 4 into set 0.  Otherwise, in order:
//     - settings +0xd94 > 0: a 0x3c-byte constant block (the sub_0849a00 point projected
//       through the camera, an edge fade, settings +0xd98..+0xdc0), a draw with post shader
//       record 182 into set 0x96, optional compute passes on colour target 176 (g_181a770
//       +0x1d4..+0x1d6), and a draw with record 183 into set 0;
//     - a compute pass on colour target 4 (g_15260e8 +0x10, game interface +0x2e85 clear);
//     - two luminance dispatches with the 'Gpu Avg Lum' print (g_181a770 +0x410), a third
//       dispatch whose second UAV count is ~0 from the second call on (function-local counter
//       g_1a78780), a 0x70-byte block from g_1538408 / g_1538410 and settings +0xbe0..+0xe50,
//       and a compute pass into colour target 76;
//     - a down-sample chain into the mips of set 0x53 (7 steps, or 3 by g_181a770 +0x214;
//       technique 0x69) and a combine pass (technique 0x6a, set 0x5a);
//     - technique 0x61 into set 0x54; with pFrame +0x821 a graphics-queue copy of the
//       sub_0b8bbd0 chain (skipped when pFrame +0xe8 -> +0x7d1 is set) and two separable
//       64-wide passes, otherwise one pass into the UAV of colour target 37;
//     - sub_0acc220 and the final technique 0x62 with 13 textures into set 0x54.
//     What the shaders compute is UNRESOLVED.
//
// The first two functions are the per-TU ndlib helper pair (src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"          // Unk_AllocContext
#include "unk/render.h"
#include "unk/ndlib-fx.h"         // g_17a1290, g_1a75f30, g_1a79368, sub_0b309c0, sub_0b436b0, sub_0b90ea0
#include "unk/ndlib-io.h"         // g_179f820
#include "unk/level.h"            // g_181a770, sub_0c81270
#include "unk/corelib-memory.h"   // sub_0c81190
#include "unk/gnmx.h"             // sub_0e08d30, sub_0dfccf0
#include "unk/msg.h"              // sub_0c84640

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
    Tu1337_Srt44* pSrt;   // Q14: declared first, its slot is above ctx [V 0xb8bae5]
    Unk_AllocContext ctx = { 0x45 };
    pSrt = (Tu1337_Srt44*)sub_0c81190(0x44, &ctx);
    // Q14: the handle copy is a temporary made inside the call: its slot lies below the result's
    // [V 0xb8bae9].
    pSrt->m_00 = sub_0b43be0(&(const uint64_t&)(uint64_t)rt->m_colors[28].m_view);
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

// ---------------------------------------------------------------------------
// 0xb8c520 (render-83).  Helpers and records used only by this function.
// ---------------------------------------------------------------------------

// .data globals read only by sub_0b8c520 (no other reference in the image) [V 0xb8d396,
// 0xb8d3a0].  Initial values from the image; roles UNRESOLVED (g_1538408 is also written as the
// first dword of the 0x70-byte constant block, g_1538410 enters the kernel-size term).
uint32_t g_1538408 = 3;
float    g_1538410 = 30.0f;

// Surfaces of target set `set` to slots 0..n-1 (entry `mip` of each target's surface list); the
// count is re-read after every call, as in Tu1337_BindSet85 [V 0xb8cbe9, 0xb8d972].
static inline void Tu1337_BindSet(Unk_GfxContext* pCtx, uint32_t set, uint64_t mip = 0)
{
    Unk_RenderTargetMgr* rt = Tu1337_Rt();
    for (uint32_t i = 0; i < rt->m_sets[set].m_count; i++) {
        Unk_RtColorTarget* t = rt->m_sets[set].m_targets[i];
        if (t)
            sub_0b309c0(pCtx, t->m_surfaces + mip, i, 0);
    }
}

// Record `index` of the post shader table at render globals +0x7d0, NULL when the table is not
// created (lea + test + cmove [V 0xb8caea, 0xb8cd75]).  INFERRED: an inline accessor.
static inline const Unk_PostShaderRecord* Tu1337_PostShader(uint32_t index)
{
    const Unk_PostShaderRecord* tbl = *(const Unk_PostShaderRecord* const*)(g_1a75f30 + 0x7d0);
    return tbl ? tbl + index : NULL;
}

// Buffer objects of the render globals (+0x6f8, +0x700, +0x708, +0x718): +0x18 bound as a
// view, +0x20 as a UAV [V 0xb8d0a6, 0xb8d1b0].  Roles INFERRED from the binding calls.
static inline void* Tu1337_BufView(uint32_t off)
{
    return *(void* const*)(*(const uint8_t* const*)(g_1a75f30 + off) + 0x18);
}
static inline void* Tu1337_BufUav(uint32_t off)
{
    return *(void* const*)(*(const uint8_t* const*)(g_1a75f30 + off) + 0x20);
}

// Size of mip `mip` of a 16-bit extent, at least 1 [V 0xb8d7cd..0xb8d7dc].
static inline uint16_t Tu1337_MipSize(uint16_t v, uint32_t mip)
{
    const uint16_t s = (uint16_t)(v >> mip);
    return s != 0 ? s : 1;
}

// Descriptor through sub_0b43e10 (a UAV handle) via a local copy of the handle [V 0xb8e0d9].
static inline Unk_TSharp32 Tu1337_TSharpE10(void* h)
{
    return sub_0b43e10((const uint64_t*)&h);
}

// The texture of pView->m_08 +0x2f8 bound in slot 4 of the two final passes: the object's
// +0x18 when settings +0xb30 > 0.5, g_181a770 +0x6e1 is clear and settings +0xb40 is set,
// otherwise its +0x30 [V 0xb8de8f..0xb8df05, 0xb8efff..0xb8f053].
static inline void* Tu1337_Slot4Texture(const Unk_RenderViewCtx* pView, const uint8_t* pS)
{
    const uint8_t* obj = *(const uint8_t* const*)(pView->m_08 + 0x2f8);
    if (*(const float*)(pS + 0xb30) > 0.5f && g_181a770[0x6e1] == 0 && pS[0xb40] != 0)
        return *(void* const*)(obj + 0x18);
    return *(void* const*)(obj + 0x30);
}

// SRTs of the graphics-queue passes of sub_0b8c520 (sub_0c81270(size, {0x32}, 0x10)).
// File-local overlays; the 0xa0 / 0x50 / 0x80 / 0x60 chain reuses the records of sub_0b8bbd0.
struct Tu1337_Srt40   // 0x40 bytes [V 0xb8e0a9]
{
    Unk_TSharp32 m_00;       // +0x00 colour target 37 UAV (sub_0b43e10, sub_0e08d30 0x6d)
    Unk_TSharp32 m_20;       // +0x20 colour target 27
};
struct Tu1337_Srt80T  // 0x80 bytes [V 0xb8eb13, 0xb8ec8b]
{
    Unk_TSharp32 m_00;       // +0x00 colour target 38 / 37 (sub_0e08d30 0x6d)
    Unk_TSharp32 m_20;       // +0x20 colour target 27 / 38
    Unk_TSharp32 m_40;       // +0x40 colour target 61
    Unk_TSharp32 m_60;       // +0x60 colour target 123
};

// @func 0x00b8c520
// Post-processing driver (caller sub_0a95470 in render-mgr.cpp).  pWin is not read.  pFrame:
// +0x870 post flags (0: plain copy), +0x821 / +0x174 bytes, +0xd8 camera, +0xe0 settings,
// +0xe8 object (+0x7d1 byte) [V].  What the shaders compute is UNRESOLVED (no strings besides
// the luminance print); the outline is in the file header.
void sub_0b8c520(Unk_WindowContext* pWin, Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView,
                 const uint8_t* pFrame)
{
    (void)pWin;
    Unk_RenderTargetMgr* rt = Tu1337_Rt();
    const uint8_t* pSettings = (const uint8_t*)pView->m_10;
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    sub_0a869f0(pCtx);
    sub_0a86a40(pCtx);
    const uint32_t flags = *(const uint32_t*)(pFrame + 0x870);
    void* textures[16] = {};    // [V 0xb8c5dc: 0x80 bytes cleared]
    void* nullUavs[2] = {};
    void* nullViews[16] = {};
    void* pConsts = UpdatePostProcessingCsConst(g_1a75f30, pCtx, pSettings, pCam);
    void* pPostCb = sub_0b87790(g_1a75f30, pCtx, pSettings, pCam, flags);

    if (flags == 0) {
        // Plain copy of colour target 4 into the surfaces of set 0 [V 0xb8c6de].
        sub_0abdcb0(rt, pCtx, 1, false);
        Tu1337_BindSet(pCtx, 0);
        textures[0] = rt->m_colors[4].m_view;
        sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[0]);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        SetPsTextures(pCtx, 0, 1, textures);
        sub_0b90ea0(g_1a79368, pCtx, 0, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
        return;
    }

    const uint16_t height4 = rt->m_colors[4].m_height;   // read before the call [V 0xb8c636]
    sub_0b2f840(pCtx, 0, NULL, NULL, -1);

    // ---- Section A: pass when settings +0xd94 > 0 [V 0xb8c66c..0xb8ce81] ----
    if (*(const float*)(pSettings + 0xd94) > 0.0f) {
        void* pGpu = NULL;
        const uint8_t* pS = (const uint8_t*)pView->m_10;     // reloaded [V 0xb8c680]
        const Unk_RenderCamera* pCamA = sub_0abb180(pView);  // second call [V 0xb8c684]
        void* alloc = *(void* const*)(g_1a75f30 + 0x6c8);    // one copy for both calls [V 0xb8c832, 0xb8ca5e]
        if (((const uint8_t*)g_1524a70.field_00)[0x2e7d] != 0) {
            g_181a770[0x1d4] = 1;
            *(float*)(g_181a770 + 0x1cc) = 256.0f;
        }
        const float sizeRaw = g_181a770[0x1d4] != 0 ? *(const float*)(g_181a770 + 0x1cc)
                                                   : *(const float*)(g_181a770 + 0x1c8);
        const float size = (float)(uint32_t)sizeRaw;
        const Unk_Vec4 v = sub_0849a00(g_1520728, pCamA, pS);

        // v (x, y, z, 1) through the matrix at camera +0xc0, then divided by w.
        const __m128 p = _mm_add_ps(
            _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v.m), pCamA->m_0c0.row[2].m),
                       _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v.m), pCamA->m_0c0.row[0].m),
                                  _mm_mul_ps(UnkV_Splat1(v.m), pCamA->m_0c0.row[1].m))),
            pCamA->m_0c0.row[3].m);
        const __m128 row2 = pCamA->m_080.row[2].m;   // camera +0xa0
        const __m128 row3 = pCamA->m_080.row[3].m;   // camera +0xb0
        const float pz = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(p), 1)));
        const float edge = 1.0f - *(const float*)(pS + 0xdc0);
        const float s98 = *(const float*)(pS + 0xd98);
        const float sac = *(const float*)(pS + 0xdac);
        const float sa8 = *(const float*)(pS + 0xda8);
        const float minAc = sac < sa8 ? sac : sa8;

        float* cb = (float*)sub_0b436b0(&alloc, 0x3c, &pGpu);
        uint32_t* u = (uint32_t*)cb;
        const __m128 ndc = _mm_mul_ps(p, UnkV_RecipNR(UnkV_Splat3(p)));
        const float m = _mm_cvtss_f32(_mm_max_ps(UnkV_Abs(UnkV_Splat0(ndc)), UnkV_Abs(UnkV_Splat1(ndc))));
        const __m128 uv = _mm_add_ps(_mm_mul_ps(ndc, _mm_setr_ps(0.5f, -0.5f, 0.0f, 0.0f)),
                                     _mm_setr_ps(0.5f, 0.5f, 0.0f, 0.0f));
        float d = (m - edge) / (1.0f - edge);
        d = d > 0.0f ? d : 0.0f;
        d = d < 1.0f ? d : 1.0f;
        const float fade = (1.0f - d) + d * 0.0f;   // lerp(1, 0, d) [V 0xb8c98a..0xb8c992]
        cb[0] = fade * *(const float*)(pS + 0xdb4);
        cb[1] = fade * *(const float*)(pS + 0xdb8);
        cb[2] = fade * *(const float*)(pS + 0xdbc);
        cb[4] = _mm_cvtss_f32(uv);
        cb[5] = _mm_cvtss_f32(UnkV_Splat1(uv));
        u[6] = *(const uint32_t*)(pS + 0xd9c);    // raw dword copies (types UNRESOLVED)
        u[7] = *(const uint32_t*)(pS + 0xda0);
        cb[8] = minAc;
        cb[9] = sac;
        u[3] = *(const uint32_t*)(pS + 0xdb0);
        const uint32_t n = (uint32_t)size;
        u[10] = n;
        cb[11] = 1.0f / (float)n;
        cb[12] = pz >= 0.0f ? (*(const float*)(pS + 0xd94) > 0.0f ? 1.0f : 0.0f) : 0.0f;
        const float inv98 = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(s98)));
        cb[13] = _mm_cvtss_f32(UnkV_Splat2(row2)) + _mm_cvtss_f32(UnkV_Splat2(row3)) * inv98;
        cb[14] = pCamA->m_240;
        sub_0b437d0(&alloc, pCtx, cb, 0x3c);

        // Full-screen draw with shader record 182 into target set 0x96.
        const Unk_PostShaderRecord* rec = Tu1337_PostShader(182);
        void* tex = rt->m_depths[22].m_views[0];
        void* sampler = g_179fb98.m_000[2];
        sub_0abd6e0(g_17a1290, pCtx, 0x96, 0, 0, false);
        SetPsConstantBuffers(pCtx, 0, 1, &pGpu);
        SetPsTextures(pCtx, 0, 1, &tex);
        SetPsSamplers(pCtx, 0, 1, &sampler);
        sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[0]);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        sub_0b2f710(pCtx, 5);
        sub_0b32920(pCtx, 0);
        sub_0b4c540(pCtx, rec->m_vs);
        sub_0b4c580(pCtx, rec->m_ps);
        sub_0b302f0(pCtx, 3, 0);
        Tu1337_BindSet(pCtx, 150);

        // Optional compute passes on the UAV of colour target 176.
        if (g_181a770[0x1d4] == 0) {
            void* uav = rt->m_colors[176].m_uav;
            sub_0b30860(pCtx);
            sub_0b327b0(pCtx, *(void* const*)(g_1a75f30 + 0x430));
            if (g_181a770[0x1d5] != 0) {
                sub_0b32230(pCtx, 0, 1, &uav);
                void* pLabel = NULL;
                sub_0b30340(pCtx, 0x100, 1, 1, &pLabel);
                sub_0b30710(pCtx, pLabel);
            }
            if (g_181a770[0x1d6] != 0) {
                sub_0b327b0(pCtx, *(void* const*)(g_1a75f30 + 0x438));
                sub_0b32230(pCtx, 0, 1, &uav);
                void* pLabel = NULL;
                sub_0b30340(pCtx, 0x5a, 1, 1, &pLabel);
                sub_0b30710(pCtx, pLabel);
            }
            sub_0b30870(pCtx);
        }

        // Second draw with shader record 183 from colour target 176 into set 0.
        const Unk_PostShaderRecord* rec2 = Tu1337_PostShader(183);
        void* tex2 = rt->m_colors[176].m_view;
        void* sampler2 = g_179fb98.m_000[3];
        sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, false);
        SetPsConstantBuffers(pCtx, 0, 1, &pGpu);
        SetPsTextures(pCtx, 0, 1, &tex2);
        SetPsSamplers(pCtx, 1, 1, &sampler2);
        sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[0]);
        sub_0b4b840(pCtx, g_179fb98.m_130[4], NULL, NULL, 0xff);
        sub_0b2f710(pCtx, 5);
        sub_0b32920(pCtx, 0);
        sub_0b4c540(pCtx, rec2->m_vs);
        sub_0b4c580(pCtx, rec2->m_ps);
        sub_0b302f0(pCtx, 3, 0);
        if (g_181db24[0x41] != 0)
            sub_0abdd50(g_17a1290, pCtx, 0xb0, 0, 0);
    }

    Tu1337_BindSet(pCtx, 0);

    // ---- Compute pass from colour target 4 with the post constants [V 0xb8ced1..0xb8cffe] ----
    if (g_15260e8[0x10] != 0 && ((const uint8_t*)g_1524a70.field_00)[0x2e85] == 0) {
        sub_0b30860(pCtx);
        void* uav = Tu1337_BufUav(0x708);
        void* cbs[1] = { pConsts };
        sub_0b32230(pCtx, 0, 1, &uav);
        sub_0b31df0(pCtx, 0, 1, cbs);
        void* view = rt->m_colors[4].m_view;
        sub_0b32210(pCtx, 0, 1, &view);
        sub_0b327b0(pCtx, *(void* const*)(g_1a75f30 + 0x150));
        void* pLabel = NULL;
        sub_0b30340(pCtx, 1, 1, 1, &pLabel);
        sub_0b30710(pCtx, pLabel);
        sub_0b32230(pCtx, 0, 1, nullUavs);
        sub_0b32210(pCtx, 0, 1, nullViews);
        sub_0b30870(pCtx);
    }

    // UNRESOLVED: rdx = pSettings is passed, but sub_0b88800 takes two arguments and does not
    // read rdx [V 0xb8d00d]; the result is not used.
    sub_0b88800(g_1a75f30, pCtx);
    void* pLumLabel = NULL;   // waited on after the down-sample chain [V 0xb8d023, 0xb8dde2]
    sub_0b30860(pCtx);
    void* cbs0[1] = { pConsts };
    sub_0b31df0(pCtx, 0, 1, cbs0);

    // ---- Section B: luminance (two dispatches) and the debug print [V 0xb8d053..0xb8d28a] ----
    if (g_181a770[0xfa] == 0 || g_181a770[0x213] != 0) {
        // (height or 1) / 2; the compiler folds the "or 1" into a test [V 0xb8d0f3].
        const uint32_t h = height4 != 0 ? height4 : 1;
        void* uav = Tu1337_BufUav(0x6f8);
        sub_0b32230(pCtx, 0, 1, &uav);
        void* view = rt->m_colors[4].m_view;
        sub_0b32210(pCtx, 0, 1, &view);
        sub_0b327b0(pCtx, *(void* const*)(g_1a75f30 + 0x58));
        void* pLabel = NULL;
        sub_0b30340(pCtx, 1, h >> 1, 1, &pLabel);
        sub_0b30710(pCtx, pLabel);
        sub_0b32230(pCtx, 0, 1, nullUavs);
        sub_0b32210(pCtx, 0, 1, nullViews);

        void* uav2 = Tu1337_BufUav(0x700);
        sub_0b32230(pCtx, 0, 1, &uav2);
        void* view2 = Tu1337_BufView(0x6f8);
        sub_0b32210(pCtx, 0, 1, &view2);
        sub_0b327b0(pCtx, *(void* const*)(g_1a75f30 + 0x60));
        void* pLabel2 = NULL;
        sub_0b30340(pCtx, 1, 1, 1, &pLabel2);
        sub_0b30710(pCtx, pLabel2);
        sub_0b32230(pCtx, 0, 1, nullUavs);
        sub_0b32210(pCtx, 0, 1, nullViews);

        if (g_181a770[0x410] != 0) {
            const float* lum = (const float*)sub_0b43d40(
                (const uint64_t*)(*(const uint8_t* const*)(g_1a75f30 + 0x700) + 0x20));
            if (lum) {
                sub_0c84610(2);
                sub_0c84640("Gpu Avg Lum: %0.6f ToneMapping Factor: %0.6f, last frame lum : %0.6f, lum value : %0.6f\n",
                            (double)lum[2], (double)lum[0], (double)lum[1], (double)lum[3]);
            }
        }
    }

    // ---- Section C: luminance buffers, then the down-sample chain [V 0xb8d299..0xb8dda1] ----
    {
        // Function-local counter: its only references are here [V 0xb8d2ef, 0xb8d305].  The
        // second count is ~0 from the second frame on.
        static uint32_t g_1a78780;
        void* uavs[2] = { Tu1337_BufUav(0x700), Tu1337_BufUav(0x718) };
        uint32_t counts[2];
        counts[0] = 0xffffffffu;
        counts[1] = g_1a78780 != 0 ? 0xffffffffu : 0u;
        sub_0b322f0(pCtx, 0, 2, uavs, counts);
        g_1a78780++;
        sub_0b327b0(pCtx, *(void* const*)(g_1a75f30 + 0x148));
        sub_0b30340(pCtx, 1, 1, 1, &pLumLabel);
        sub_0b32230(pCtx, 0, 2, nullUavs);
        sub_0b30870(pCtx);
    }
    void* nullViews3[3] = {};
    void* nullUavs3[3] = {};
    sub_0abd6a0(rt, pCtx, 2);

    // 0x70-byte constant block (allocator +0x620); words 2 and 3 are not written [V 0xb8d396].
    {
        void* pGpu = NULL;
        const float k = g_1538410 / 3.0f;
        const float r = sqrtf(k * k * 12.0f / (float)g_1538408 + 1.0f);
        const float half = r * 0.5f;
        const float b = half + 0.5f;
        const float frac = b - (float)(int32_t)b;
        const float invR = 1.0f / r;
        void* alloc = *(void* const*)(g_1a75f30 + 0x620);
        float* cb = (float*)sub_0b436b0(&alloc, 0x70, &pGpu);
        uint32_t* u = (uint32_t*)cb;
        u[0] = g_1538408;   // reloaded [V 0xb8d461]
        u[1] = 0x2000;
        cb[4] = half;
        cb[5] = frac;
        cb[6] = 1.0f - frac;
        cb[7] = invR;
        cb[8] = 480.0f;
        cb[9] = 270.0f;
        cb[10] = 1.0f / 480.0f;
        cb[11] = 1.0f / 270.0f;
        cb[12] = 0.22f * *(const float*)(pSettings + 0xbe0);
        cb[13] = *(const float*)(pSettings + 0xbe4);
        cb[14] = *(const float*)(pSettings + 0xbe8);
        cb[15] = *(const float*)(pSettings + 0xbec);
        cb[16] = 0.22f * *(const float*)(pSettings + 0xbf0);
        cb[17] = *(const float*)(pSettings + 0xbf4);
        cb[18] = *(const float*)(pSettings + 0xbf8);
        cb[19] = *(const float*)(pSettings + 0xbfc);
        cb[20] = *(const float*)(pSettings + 0xc90);
        cb[21] = 10.0f;
        cb[22] = *(const float*)(pSettings + 0xe4c);
        cb[23] = *(const float*)(pSettings + 0xe50);
        cb[24] = 0.0f;
        cb[25] = 0.0f;
        cb[26] = 0.0f;
        cb[27] = 0.0f;
        void* alloc2 = *(void* const*)(g_1a75f30 + 0x620);
        sub_0b437d0(&alloc2, pCtx, cb, 0x70);

        sub_0b30860(pCtx);
        sub_0a86a40(pCtx);
        void* cbs[1] = { pGpu };
        sub_0b31df0(pCtx, 0, 1, cbs);
    }
    {
        // Compute pass (shader +0x1a8 or +0x1a0 by g_181a770 +0x214), 0x1e x 0x44 groups, into
        // the UAV of colour target 76 [V 0xb8d593..0xb8d6cd].
        void* uav = rt->m_colors[76].m_uav;
        uint32_t counts[2] = { 0, 0 };
        sub_0b322f0(pCtx, 0, 1, &uav, counts);
        void* views[3] = { rt->m_colors[4].m_view, rt->m_depths[2].m_views[0], Tu1337_BufView(0x700) };
        sub_0b32210(pCtx, 0, 3, views);
        sub_0b327b0(pCtx, ((void* const*)g_1a75f30)[g_181a770[0x214] != 0 ? 0x35 : 0x34]);
        void* pLabel = NULL;
        sub_0b30340(pCtx, 0x1e, 0x44, 1, &pLabel);
        sub_0b30710(pCtx, pLabel);
        sub_0b32210(pCtx, 1, 1, nullViews3);
        sub_0b32230(pCtx, 0, 3, nullUavs3);
        sub_0b32210(pCtx, 0, 3, nullViews3);
        sub_0b30870(pCtx);
    }
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);

    // Down-sample chain into the mips of target set 0x53 (technique 0x69): 7 steps, or 3 when
    // g_181a770 +0x214 is set.  The source is colour target 76 for step 0 and colour target 74
    // after that; the texel step is scale[i] / (size of colour target 74 at mip i - 1).
    float scales[7] = { 1.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f };   // [V 0x1182970]
    int64_t numSteps = 7;
    if (g_181a770[0x214] != 0) {
        scales[0] = 3.0f;
        scales[1] = 3.0f;
        scales[2] = 3.0f;
        numSteps = 3;
    }
    for (int64_t i = 0; i < numSteps; i++) {
        sub_0abd6e0(g_17a1290, pCtx, 0x53, 0, (uint32_t)i, false);
        const int32_t prevMip = (int32_t)i - 1;
        void* src;
        uint16_t w, h;
        if (i != 0) {
            src = rt->m_colors[74].m_view;
            w = Tu1337_MipSize(rt->m_colors[74].m_width, (uint32_t)prevMip);
            h = Tu1337_MipSize(rt->m_colors[74].m_height, (uint32_t)prevMip);
        } else {
            src = rt->m_colors[76].m_view;
            w = Tu1337_MipSize(rt->m_colors[74].m_width, 0);
            h = Tu1337_MipSize(rt->m_colors[74].m_height, 0);
        }
        const float fw = (float)w;
        const float fh = (float)h;
        void* pGpu = NULL;
        void* alloc = *(void* const*)(g_1a75f30 + 0x688);
        float* cb = (float*)sub_0b436b0(&alloc, 0x10, &pGpu);
        const float s = scales[i];
        cb[0] = s / fw;
        cb[1] = s / fh;
        cb[2] = (float)prevMip;
        cb[3] = 0.0f;
        void* alloc2 = *(void* const*)(g_1a75f30 + 0x688);
        sub_0b437d0(&alloc2, pCtx, cb, 0x10);
        void* cbs[1] = { pGpu };
        SetVsConstantBuffers(pCtx, 2, 1, cbs);
        SetPsConstantBuffers(pCtx, 2, 1, cbs);
        SetPsTextures(pCtx, 0, 1, &src);
        sub_0b90ea0(g_1a79368, pCtx, 0x69, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
        Tu1337_BindSet(pCtx, 83, (uint64_t)i);
        SetPsTextures(pCtx, 0, 1, nullViews3);
    }

    // Combine pass (technique 0x6a) into set 0x5a, skipped when g_181a770 +0x214 is set: seven
    // rows (width, height, settings +0xe2c + 4k, 0) for the mips 0..6 of colour target 74.
    if (g_181a770[0x214] == 0) {
        void* pGpu = NULL;
        void* alloc = *(void* const*)(g_1a75f30 + 0x690);
        float* cb = (float*)sub_0b436b0(&alloc, 0x70, &pGpu);
        for (uint32_t k = 0; k < 7; k++) {   // unrolled in the image [V 0xb8da2e..0xb8dc6b]
            cb[k * 4 + 0] = (float)Tu1337_MipSize(rt->m_colors[74].m_width, k);
            cb[k * 4 + 1] = (float)Tu1337_MipSize(rt->m_colors[74].m_height, k);
            cb[k * 4 + 2] = *(const float*)(pSettings + 0xe2c + k * 4);
            cb[k * 4 + 3] = 0.0f;
        }
        void* alloc2 = *(void* const*)(g_1a75f30 + 0x690);
        sub_0b437d0(&alloc2, pCtx, cb, 0x70);
        void* cbs[1] = { pGpu };
        SetPsConstantBuffers(pCtx, 2, 1, cbs);
        sub_0abd6e0(g_17a1290, pCtx, 0x5a, 0, 0, false);
        void* src = rt->m_colors[74].m_view;
        SetPsTextures(pCtx, 0, 1, &src);
        sub_0b90ea0(g_1a79368, pCtx, 0x6a, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
        SetPsTextures(pCtx, 0, 1, nullViews3);
        if (g_181db24[0x1a] != 0) {
            Tu1337_BindSet(pCtx, 90);
            sub_0abdd50(g_17a1290, pCtx, 0x4d, 0, 0);
        }
    }

    // ---- Full-screen pass 0x61 into set 0x54 [V 0xb8dda6..0xb8e01b] ----
    sub_0abd6e0(g_17a1290, pCtx, 0x54, 0, 0, false);
    sub_0b2ecb0(pCtx, (uint8_t*)g_180cb98 + 0x10, 1);
    if (pLumLabel)
        sub_0b30710(pCtx, pLumLabel);
    Tu1337_BindSet(pCtx, 83);
    textures[0] = rt->m_colors[4].m_view;
    textures[1] = Tu1337_BufView(0x700);
    textures[2] = rt->m_colors[74].m_view;
    textures[3] = rt->m_depths[2].m_views[0];
    textures[4] = Tu1337_Slot4Texture(pView, pSettings);
    SetPsTextures(pCtx, 0, 5, textures);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    void* postCbs[1] = { pPostCb };
    SetPsConstantBuffers(pCtx, 0, 1, postCbs);
    sub_0b90ea0(g_1a79368, pCtx, 0x61, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    SetPsTextures(pCtx, 0, 3, nullViews);
    Tu1337_BindSet(pCtx, 84);

    const uint32_t w4 = rt->m_colors[4].m_width != 0 ? rt->m_colors[4].m_width : 1;
    const uint32_t h4 = rt->m_colors[4].m_height != 0 ? rt->m_colors[4].m_height : 1;
    if (pFrame[0x821] != 0) {
        sub_0b30860(pCtx);
        if ((*(const uint8_t* const*)(pFrame + 0xe8))[0x7d1] != 0) {
            sub_0b2ecb0(pCtx, (uint8_t*)g_180cb98 + 0x50, 1);
        } else {
            // ---- Graphics-queue copy of the sub_0b8bbd0 chain (waits through sub_0b2ecb0
            // instead of sub_0b2c610) [V 0xb8e1a5..0xb8eae9] ----
            const uint32_t h = rt->m_colors[4].m_height != 0 ? rt->m_colors[4].m_height : 1;   // reloaded
            const uint32_t w = rt->m_colors[4].m_width != 0 ? rt->m_colors[4].m_width : 1;
            const uint8_t* pJobSettings = *(const uint8_t* const*)(pFrame + 0xe0);
            const uint8_t* pJobCam = *(const uint8_t* const*)(pFrame + 0xd8);
            float out0[4], out1[4], out2[4], out3[4];
            float scale = 0.0f;
            sub_0b87310(g_1a75f30, out0, out1, out2, out3, &scale, pJobSettings);   // out0, scale unused

            const float halfH = (float)(int32_t)(h >> 1);
            const float halfW = (float)(int32_t)(w >> 1);
            const uint64_t tiles = *(const uint64_t*)(g_181a770 + 0x110);   // one 8-byte load [V 0xb8e298]
            const float tileW = (float)((uint32_t)tiles * 2);
            const float tileH = (float)((uint32_t)(tiles >> 32) * 4);
            const float tilesH = (halfH + -48.0f + tileH + -1.0f) / tileH;
            const float tilesW = (halfW + -48.0f + tileW + -1.0f) / tileW;
            const uint32_t rowsH = (uint32_t)((halfH + 63.0f) * 0.015625f);

            // Stage 1: SRT 0xa0, shader +0x480, (w / 8) x (h / 8) groups.
            Unk_AllocContext ctxA = { 0x32 };
            Tu1337_SrtA0* pA = (Tu1337_SrtA0*)sub_0c81270(0xa0, &ctxA, 0x10);
            pA->m_00 = Tu1337_TSharp(rt->m_colors[61].m_view);
            pA->m_20 = Tu1337_TSharp(rt->m_colors[123].m_view);
            sub_0e08d30(&pA->m_00, 0x6d);
            sub_0e08d30(&pA->m_20, 0x6d);
            pA->m_40 = Tu1337_TSharp(rt->m_depths[2].m_views[0]);
            pA->m_60 = Tu1337_TSharp(pFrame[0x174] != 0 ? rt->m_colors[147].m_view : g_1a39230);
            pA->m_80[0] = out1[0];
            pA->m_80[1] = out1[1];
            pA->m_88[0] = out2[0];
            pA->m_88[1] = out2[1];
            pA->m_90[0] = out3[0];
            pA->m_90[1] = out3[1];
            pA->m_98 = *(const float*)(pJobCam + 0xa8);
            pA->m_9c = *(const float*)(pJobCam + 0xb8);
            sub_0b327b0(pCtx, Tu1337_Shader(0x480));
            sub_0b31ad0(pCtx, &pA, 8);
            void* label0 = NULL;
            sub_0b30340(pCtx, (w + 7) >> 3, (h + 7) >> 3, 1, &label0);
            sub_0b2ecb0(pCtx, label0, 1);

            // Stage 2: SRT 0x50, shaders +0xc8, +0xd0 (1 x halfH) and +0xd8 (tileW x halfH).
            void* labelA = NULL;
            void* labelB = NULL;
            void* labelC = NULL;
            Unk_AllocContext ctxB = { 0x32 };
            Tu1337_Srt50* pB = (Tu1337_Srt50*)sub_0c81270(0x50, &ctxB, 0x10);
            pB->m_00 = Tu1337_TSharp(rt->m_colors[124].m_view);
            sub_0e08d30(&pB->m_00, 0x6d);
            pB->m_20 = Tu1337_TSharp(rt->m_colors[123].m_view);
            const int32_t iTilesW = (int32_t)tilesW;
            const int32_t iHalfW = (int32_t)halfW;
            const int32_t iHalfH = (int32_t)halfH;
            pB->m_40 = iHalfW;
            pB->m_44 = iHalfH;
            pB->m_48 = 0x18;
            pB->m_4c = iTilesW;
            sub_0b31ad0(pCtx, &pB, 8);
            sub_0b327b0(pCtx, Tu1337_Shader(0xc8));
            const uint32_t uHalfH = (uint32_t)halfH;
            sub_0b30340(pCtx, 1, uHalfH, 1, &labelA);
            sub_0b327b0(pCtx, Tu1337_Shader(0xd0));
            sub_0b30340(pCtx, 1, uHalfH, 1, &labelB);
            sub_0b327b0(pCtx, Tu1337_Shader(0xd8));
            const uint32_t uTileW = (uint32_t)tileW;
            sub_0b30340(pCtx, uTileW, uHalfH, 1, &labelC);

            // Stage 3: SRT 0x80, shaders +0xe0, +0xe8 (1 x rows) and +0xf0 (tileW x rows), each
            // after the matching stage-2 label.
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
            sub_0b31ad0(pCtx, &pC, 8);
            sub_0b2ecb0(pCtx, labelA, 1);
            sub_0b327b0(pCtx, Tu1337_Shader(0xe0));
            void* labelD = NULL;
            sub_0b30340(pCtx, 1, rowsH, 1, &labelD);
            sub_0b2ecb0(pCtx, labelB, 1);
            sub_0b327b0(pCtx, Tu1337_Shader(0xe8));
            void* labelE = NULL;
            sub_0b30340(pCtx, 1, rowsH, 1, &labelE);
            sub_0b2ecb0(pCtx, labelC, 1);
            sub_0b327b0(pCtx, Tu1337_Shader(0xf0));
            void* labelF = NULL;
            sub_0b30340(pCtx, uTileW, rowsH, 1, &labelF);
            sub_0b2ecb0(pCtx, labelD, 1);
            sub_0b2ecb0(pCtx, labelE, 1);
            sub_0b2ecb0(pCtx, labelF, 1);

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
            sub_0b31ad0(pCtx, &pD, 8);
            const uint32_t colsW = (uint32_t)((halfW + 63.0f) * 0.015625f);
            sub_0b327b0(pCtx, Tu1337_Shader(0x108));
            void* labelG = NULL;
            sub_0b30340(pCtx, colsW, (uint32_t)tileH, 1, &labelG);
            sub_0b327b0(pCtx, Tu1337_Shader(0xf8));
            void* labelH = NULL;
            sub_0b30340(pCtx, colsW, 1, 1, &labelH);
            sub_0b327b0(pCtx, Tu1337_Shader(0x100));
            void* labelI = NULL;
            sub_0b30340(pCtx, colsW, 1, 1, &labelI);
            sub_0b2ecb0(pCtx, labelG, 1);
            sub_0b2ecb0(pCtx, labelH, 1);
            sub_0b2ecb0(pCtx, labelI, 1);
        }

        // Two separable passes (shader +0x458: (w4 / 64) x h4 groups, then +0x460:
        // w4 x (h4 / 64)) over colour targets 38 / 37, 27 / 38, 61 and 123 [V 0xb8eaee..0xb8eddb].
        Unk_AllocContext ctxE = { 0x32 };
        Tu1337_Srt80T* pE = (Tu1337_Srt80T*)sub_0c81270(0x80, &ctxE, 0x10);
        pE->m_00 = Tu1337_TSharp(rt->m_colors[38].m_view);
        sub_0e08d30(&pE->m_00, 0x6d);
        pE->m_20 = Tu1337_TSharp(rt->m_colors[27].m_view);
        pE->m_40 = Tu1337_TSharp(rt->m_colors[61].m_view);
        pE->m_60 = Tu1337_TSharp(rt->m_colors[123].m_view);
        sub_0b31ad0(pCtx, &pE, 8);
        sub_0b327b0(pCtx, Tu1337_Shader(0x458));
        void* labelE1 = NULL;
        sub_0b30340(pCtx, (w4 + 0x3f) >> 6, h4, 1, &labelE1);
        sub_0b2ecb0(pCtx, labelE1, 1);

        Unk_AllocContext ctxF = { 0x32 };
        Tu1337_Srt80T* pF = (Tu1337_Srt80T*)sub_0c81270(0x80, &ctxF, 0x10);
        pF->m_00 = Tu1337_TSharp(rt->m_colors[37].m_view);
        sub_0e08d30(&pF->m_00, 0x6d);
        pF->m_20 = Tu1337_TSharp(rt->m_colors[38].m_view);
        pF->m_40 = Tu1337_TSharp(rt->m_colors[61].m_view);
        pF->m_60 = Tu1337_TSharp(rt->m_colors[123].m_view);
        sub_0b31ad0(pCtx, &pF, 8);
        sub_0b327b0(pCtx, Tu1337_Shader(0x460));
        void* labelF1 = NULL;
        sub_0b30340(pCtx, w4, (h4 + 0x3f) >> 6, 1, &labelF1);
        sub_0b2ecb0(pCtx, labelF1, 1);
    } else {
        // One pass: shader +0x468 into the UAV of colour target 37 from colour target 27,
        // (w4 / 64) x h4 groups [V 0xb8e08c..0xb8e19b].
        Unk_AllocContext ctx40 = { 0x32 };
        Tu1337_Srt40* pSrt = (Tu1337_Srt40*)sub_0c81270(0x40, &ctx40, 0x10);
        pSrt->m_00 = Tu1337_TSharpE10(rt->m_colors[37].m_uav);
        sub_0e08d30(&pSrt->m_00, 0x6d);
        pSrt->m_20 = Tu1337_TSharp(rt->m_colors[27].m_view);
        sub_0b31ad0(pCtx, &pSrt, 8);
        sub_0b327b0(pCtx, Tu1337_Shader(0x468));
        void* pLabel = NULL;
        sub_0b30340(pCtx, (w4 + 0x3f) >> 6, h4, 1, &pLabel);
        sub_0b2ecb0(pCtx, pLabel, 1);
    }
    sub_0b30870(pCtx);
    sub_0acc220(pCtx, pView, pFrame);

    // ---- Final full-screen pass 0x62 into set 0x54 with 13 textures [V 0xb8ee03..0xb8f1fb] ----
    sub_0abd6e0(g_17a1290, pCtx, 0x54, 0, 0, false);
    Tu1337_BindSet(pCtx, 141);
    Tu1337_BindSet(pCtx, 142);
    Tu1337_BindSet(pCtx, 137);
    Tu1337_BindSet(pCtx, 138);
    Tu1337_BindSet(pCtx, 139);
    Tu1337_BindSet(pCtx, 82);
    textures[0] = rt->m_colors[37].m_view;
    textures[1] = Tu1337_BufView(0x700);
    textures[2] = rt->m_colors[74].m_view;
    textures[3] = rt->m_depths[2].m_views[0];
    textures[4] = Tu1337_Slot4Texture(pView, pSettings);
    textures[5] = *(void* const*)(g_1a75f30 + 0x7e0);
    textures[6] = rt->m_colors[171].m_view;
    textures[7] = rt->m_colors[148].m_view;
    textures[8] = rt->m_colors[149].m_view;
    textures[9] = rt->m_colors[138].m_view;
    textures[10] = rt->m_colors[139].m_view;
    textures[11] = rt->m_colors[140].m_view;
    textures[12] = rt->m_colors[75].m_view;
    SetPsTextures(pCtx, 0, 0xd, textures);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    void* postCbs2[1] = { pPostCb };
    SetPsConstantBuffers(pCtx, 0, 1, postCbs2);
    // One 16-bit load of g_179f820 +0x04: "low byte != 0" and "> 0xff" (INFERRED: two flag
    // bytes +0x04 / +0x05 read together) [V 0xb8f18c..0xb8f19e].
    const uint16_t dispFlags = *(const uint16_t*)((const uint8_t*)&g_179f820 + 4);
    sub_0b90ea0(g_1a79368, pCtx, 0x62, (uint8_t)dispFlags != 0, dispFlags > 0xff,
                1.0f, 1.0f, 0.0f, 0.0f);
    SetPsTextures(pCtx, 0, 0xd, nullViews);
    Tu1337_BindSet(pCtx, 84);
}
