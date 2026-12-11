// Reconstruction of TU 1304 (0xb1d100..0xb1e8c0, 9 functions, all here) by render-43.
// No source-path string (no strings besides those of the per-TU helpers); it sits between
// ndlib/render/lighting/light-rendering-win.cpp (TU 1303) and
// ndlib/render/lighting/ambient-probe-cache-mgr.cpp (TU 1305), so it is an ndlib/render/lighting
// TU of unknown name.
//
// The TU owns g_1959d60 (class name UNRESOLVED, layout file-local below): a 4 x 4 x 12-slice
// texture of random rotated and scaled 2D sample offsets with its view (built once by
// sub_0b1d2e0 from a seeded RNG at +0x18), and a 0x80-byte constant allocator (+0x10).  Its pass
// is called from RenderSsao (sub_0b1dd40, graphics queue) and AppendAsyncComputeJobs
// (sub_0b1e4e0, async compute): sub_0b1d960 fills the constants (camera projection, view
// settings) and a resource table (depth, normals, noise, the output UAV of colour target 125);
// the pass is either quads 0x6f..0x73 over sets 0xb / 0xc or three compute shaders (render
// globals +0x4a8, +0x4b0, +0x4b8), the last two being a two-step filter through colour target
// 155 when frame option +0x42e is set.  The callers name the effect (RenderSsao); the role of
// each step is otherwise UNRESOLVED.
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"         // UnkV_RecipNR
#include "unk/ndlib-util.h"       // Unk_RandomMother, sub_0c6f780 / sub_0c6f940 / sub_0c6fbd0
#include "unk/level.h"            // sub_0c81270
#include "unk/render.h"
#include "unk/ndlib-fx.h"         // g_17a1290, g_1a75f30, g_1a79368, sub_0b436b0

// @func 0x00b1d100 sym=_ZL11sub_0b1d100PcmPKcz
// @func 0x00b1d1c0 sym=_ZL11sub_0b1d1c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b1d100, sub_0b1d1c0)

// The object g_1959d60 (declared uint8_t[] in unk/render.h; only this TU touches the layout).
struct Unk_1959d60   // file-local
{
    void*   m_texture;   // +0x00 sample-offset texture (sub_0b3fe40)
    void*   m_view;      // +0x08 its view (sub_0b41010, format argument 0x10)
    void*   m_10;        // +0x10 constant allocator, 0x80 bytes
    uint8_t m_rng[0x14]; // +0x18 Unk_RandomMother (5 words, tu_1490.cpp)  INFERRED: size
};

// Storage; the static initialiser clears +0x00..+0x17 and seeds the RNG.  INFERRED: storage form.
__attribute__((aligned(16))) uint8_t g_1959d60[0x30];

static inline Unk_1959d60* Tu1304_Obj(uint8_t* p)
{
    return (Unk_1959d60*)p;
}

static inline Unk_RenderTargetMgr* Tu1304_Rt()
{
    return (Unk_RenderTargetMgr*)g_17a1290;
}

static inline float Tu1304_Recip(float v)
{
    return _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(v)));
}

// @func 0x00b1d2e0
// Builds the sample-offset texture.  Twelve base offsets: six angles a = k * pi / 6, each with
// a random length 1 - r, at a and a + pi.  Then 16 sets (4 x 4) of the twelve, each set rotated
// by a random angle 2 pi r and scaled by a random 1 + 4 (1 - r).  Texture: memory type 0xd,
// descriptor (4, 4, 12, 1, 0x10, 1, 8, 0), data pitches 0x20 / 0x80 (a 4 x 4 x 12 texture of
// 8-byte texels [I]).  Then the view and the 0x80-byte constant allocator.  Caller sub_0a86c60.
void sub_0b1d2e0(uint8_t* p, Unk_GfxDevice* pDevice)
{
    Unk_1959d60* o = Tu1304_Obj(p);
    Unk_RandomMother* rng = (Unk_RandomMother*)o->m_rng;
    sub_0c6f940(rng, 1);

    float base[12][2];
    float a = 0.0f;
    for (int k = 0; k < 6; k++)
    {
        float len = 1.0f - sub_0c6f780(rng);
        base[2 * k][0] = cosf(a) * len;
        base[2 * k][1] = sinf(a) * len;
        float b = a + 3.14159274f;
        base[2 * k + 1][0] = cosf(b) * len;
        base[2 * k + 1][1] = sinf(b) * len;
        a += 0.523598790f;
    }

    float data[4][4][12][2];   // 0x600 bytes [V rbp-0x690]
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            float scale = (1.0f - sub_0c6f780(rng)) * 4.0f + 1.0f;
            float ang = sub_0c6f780(rng) * 6.28318548f;
            for (int k = 0; k < 12; k++)
            {
                float x = base[k][0];
                float y = base[k][1];
                float c = cosf(ang);   // both recomputed for every offset [V 0xb1d4c1, 0xb1d4fc]
                float s = sinf(ang);
                data[i][j][k][0] = scale * (c * x - y * s);
                data[i][j][k][1] = scale * (s * x + y * c);
            }
        }
    }

    uint32_t texType = 0xd;
    uint64_t desc[2] = { 0x0001000c00040004ull, 0x0000000800010010ull };
    struct { void* m_data; uint32_t m_pitch; uint32_t m_slicePitch; } init = { data, 0x20, 0x80 };
    o->m_texture = sub_0b3fe40(pDevice, &texType, desc, &init);
    o->m_view = sub_0b41010(pDevice, o->m_texture, 0x10);
    uint32_t cbType = 0xf;
    o->m_10 = sub_0b49490(pDevice, &cbType, 0x80, 4, NULL);
}

// The 0xd0-byte resource table of the pass (allocated with sub_0c81270, context 0x33).
struct Tu1304_Srt   // file-local
{
    Unk_TSharp32 m_00;   // +0x00 depth target 1, view 0
    Unk_TSharp32 m_20;   // +0x20 depth target 23 when sub_0b28670() (frame option +0x7d9), else m_00
    Unk_TSharp32 m_40;   // +0x40 colour target 6
    Unk_TSharp32 m_60;   // +0x60 the sample-offset texture
    Unk_TSharp32 m_80;   // +0x80 UAV of colour target 125
    Unk_TSharp32 m_a0;   // +0xa0 UAV of colour target 155 (set by the compute filter)
    Unk_SSharp   m_c0;   // +0xc0 sampler g_179fb98 +0x10 (m_000[2])
};

// Second-step table (0x60 bytes): m_00 and m_40 of the main table and one more texture.
struct Tu1304_Srt2   // file-local
{
    Unk_TSharp32 m_00;
    Unk_TSharp32 m_20;
    Unk_TSharp32 m_40;
};

// @func 0x00b1d960
// Fills the constants (8 vectors) and the resource table.  pView +0x10 is a settings block read
// at +0x270..+0x290 (field names UNRESOLVED).  pNoise is the sample-offset view.
// Callers sub_0b1dd40 and sub_0b1e4e0.
void sub_0b1d960(uint8_t* pTable, float* pCb, Unk_RenderViewCtx* pView, const uint8_t* pFrame, void* pNoise)
{
    Unk_RenderTargetMgr* rt = Tu1304_Rt();
    Tu1304_Srt* pSrt = (Tu1304_Srt*)pTable;
    float w = rt->m_colors[4].m_width ? (float)rt->m_colors[4].m_width : 1.0f;
    float h = rt->m_colors[4].m_height ? (float)rt->m_colors[4].m_height : 1.0f;
    uint32_t w2 = rt->m_colors[125].m_width;
    uint32_t h2 = rt->m_colors[125].m_height;
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    const float* m = (const float*)pCam;
    const uint8_t* s = (const uint8_t*)pView->m_10;

    pCb[0] = Tu1304_Recip(m[32]);   // 1 / P00
    pCb[1] = Tu1304_Recip(m[37]);   // 1 / P11
    pCb[2] = m[42];                 // P22
    pCb[3] = m[46];                 // P32
    for (int c = 0; c < 3; c++)     // columns 0..2 of camera matrix m_000
        for (int r = 0; r < 4; r++)
            pCb[4 + c * 4 + r] = m[r * 4 + c];
    pCb[16] = w2 ? 1.0f / (float)w2 : 1.0f;
    pCb[17] = h2 ? 1.0f / (float)h2 : 1.0f;
    pCb[18] = 0.0f;
    pCb[19] = 0.0f;
    float s274 = *(const float*)(s + 0x274);
    float s278 = *(const float*)(s + 0x278);
    pCb[20] = s274;
    pCb[21] = 1.0f / s274;
    pCb[22] = s278 / w;
    pCb[23] = s278 / h;
    pCb[24] = *(const float*)(s + 0x270);
    pCb[25] = 0.0833333358f;        // 1 / 12
    pCb[26] = *(const float*)(s + 0x288);
    pCb[27] = 0.0f;
    pCb[28] = w;
    pCb[29] = h;
    pCb[30] = *(const float*)(s + 0x28c);
    pCb[31] = cosf(*(const float*)(s + 0x290) * 0.0174532924f);   // degrees

    bool alt = false;
    if ((*(const uint8_t* const*)(pFrame + 0xe8))[0x7d9])
        alt = sub_0b28670();
    pSrt->m_00 = sub_0b43be0((const uint64_t*)&rt->m_depths[1].m_views[0]);
    if (alt)
        pSrt->m_20 = sub_0b43be0((const uint64_t*)&rt->m_depths[23].m_views[0]);
    else
        pSrt->m_20 = pSrt->m_00;
    pSrt->m_40 = sub_0b43be0((const uint64_t*)&rt->m_colors[6].m_view);
    pSrt->m_60 = sub_0b43be0((const uint64_t*)&pNoise);
    pSrt->m_80 = sub_0b43e10((const uint64_t*)&rt->m_colors[125].m_uav);
    pSrt->m_c0 = GetSSharp(&g_179fb98.m_000[2]);
}

// A second-step table: the main table's m_00 and m_40 and the view of colour target 'target'.
static inline Tu1304_Srt2* Tu1304_Table2(const Tu1304_Srt* pSrt, uint32_t target)
{
    Unk_AllocContext ctx;
    *(uint32_t*)&ctx = 0x33;
    Tu1304_Srt2* t = (Tu1304_Srt2*)sub_0c81270(0x60, &ctx, 0x10);
    t->m_00 = pSrt->m_00;
    t->m_20 = pSrt->m_40;
    t->m_40 = sub_0b43be0((const uint64_t*)&Tu1304_Rt()->m_colors[target].m_view);
    return t;
}

// Compute dispatch size: colour target 125 in 8 x 8 groups (1 for a zero size).
static inline void Tu1304_Groups(uint32_t* pX, uint32_t* pY)
{
    uint32_t w = Tu1304_Rt()->m_colors[125].m_width;
    uint32_t h = Tu1304_Rt()->m_colors[125].m_height;
    *pX = w ? (w + 7) >> 3 : 1;
    *pY = h ? (h + 7) >> 3 : 1;
}

// @func 0x00b1e1e0
// Graphics-queue compute version: shader +0x4a8 with user data {table, constants, sampler,
// UAV 125}; with frame option +0x42e also shaders +0x4b0 (target 125 -> UAV 155) and +0x4b8
// (target 155 -> UAV 125).  Each dispatch is followed by a wait on its label.
void sub_0b1e1e0(Unk_GfxContext* pCtx, uint8_t* pTable, float* pCb, const uint8_t* pFrame)
{
    Tu1304_Srt* pSrt = (Tu1304_Srt*)pTable;
    void* pLabel = NULL;
    void* ud[4] = { pSrt, pCb, &pSrt->m_c0, &pSrt->m_80 };
    uint32_t x, y;
    Tu1304_Groups(&x, &y);
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x4a8));
    sub_0b31ad0(pCtx, (const void*)ud, 0x20);
    sub_0b30340(pCtx, x, y, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
    if (!(*(const uint8_t* const*)(pFrame + 0xe8))[0x42e])
        return;

    pSrt->m_a0 = sub_0b43e10((const uint64_t*)&Tu1304_Rt()->m_colors[155].m_uav);
    void* ud2[4] = { Tu1304_Table2(pSrt, 125), pCb, &pSrt->m_c0, &pSrt->m_a0 };
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x4b0));
    sub_0b31ad0(pCtx, (const void*)ud2, 0x20);
    sub_0b30340(pCtx, x, y, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);

    void* ud3[4] = { Tu1304_Table2(pSrt, 155), pCb, &pSrt->m_c0, &pSrt->m_80 };
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x4b8));
    sub_0b31ad0(pCtx, (const void*)ud3, 0x20);
    sub_0b30340(pCtx, x, y, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
}

// Binds the colour surfaces of render-target set 'set' (count re-read after each call).
static inline void Tu1304_BindSetSurfaces(Unk_GfxContext* pCtx, uint32_t set)
{
    Unk_RtSet& s = Tu1304_Rt()->m_sets[set];
    for (uint32_t i = 0; i < s.m_count; i++)
    {
        Unk_RtColorTarget* t = s.m_targets[i];
        if (t)
            sub_0b309c0(pCtx, t->m_surfaces, i, 0);
    }
}

// @func 0x00b1dd40
// With frame option +0x7d1: clears the word at g_180cb98 +0x58 and hands it to sub_0b311a0
// (pass skipped).  Otherwise fills the constants (allocator m_10) and the table, then either
// the compute version sub_0b1e1e0 (frame option +0x42d) or quads:
// 0x6f into set 0xc, and with option +0x42e two filter quads (0x70 / 0x72 into set 0xb over
// target 125, 0x71 / 0x73 into set 0xc over target 155; option +0x42f picks the first of each
// pair).  The user data holds the CPU address of the constants [V 0xb1dee0].  Caller RenderSsao.
void sub_0b1dd40(uint8_t* p, Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, const void* pFrame)
{
    Unk_1959d60* o = Tu1304_Obj(p);
    const uint8_t* f = (const uint8_t*)pFrame;
    if ((*(const uint8_t* const*)(f + 0xe8))[0x7d1])
    {
        *(uint32_t*)((uint8_t*)g_180cb98 + 0x58) = 0;
        sub_0b311a0(pCtx, (uint8_t*)g_180cb98 + 0x58, 1);
        return;
    }
    void* pGpu = NULL;
    float* pCb = (float*)sub_0b436b0(&o->m_10, 0x80, &pGpu);
    Unk_AllocContext ctx;
    *(uint32_t*)&ctx = 0x33;
    Tu1304_Srt* pSrt = (Tu1304_Srt*)sub_0c81270(0xd0, &ctx, 0x10);
    sub_0b1d960((uint8_t*)pSrt, pCb, pView, f, o->m_view);
    sub_0b437d0(&o->m_10, pCtx, pCb, 0x80);

    if ((*(const uint8_t* const*)(f + 0xe8))[0x42d])
    {
        sub_0b30860(pCtx);
        sub_0b1e1e0(pCtx, (uint8_t*)pSrt, pCb, f);
        sub_0b30870(pCtx);
        return;
    }

    sub_0abd6e0(g_17a1290, pCtx, 0xc, 0, 0, 0);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    void* ud[3] = { pSrt, pCb, &pSrt->m_c0 };
    sub_0b31a90(pCtx, ud, 0x18);
    sub_0b90ea0(g_1a79368, pCtx, 0x6f, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    if (!(*(const uint8_t* const*)(f + 0xe8))[0x42e])
        return;

    Tu1304_BindSetSurfaces(pCtx, 0xc);
    sub_0abd6e0(g_17a1290, pCtx, 0xb, 0, 0, 0);
    void* ud2[3] = { Tu1304_Table2(pSrt, 125), pCb, &pSrt->m_c0 };
    sub_0b31a90(pCtx, ud2, 0x18);
    uint32_t quad = (*(const uint8_t* const*)(f + 0xe8))[0x42f] ? 0x70 : 0x72;
    sub_0b90ea0(g_1a79368, pCtx, quad, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);

    Tu1304_BindSetSurfaces(pCtx, 0xb);
    sub_0abd6e0(g_17a1290, pCtx, 0xc, 0, 0, 0);
    void* ud3[3] = { Tu1304_Table2(pSrt, 155), pCb, &pSrt->m_c0 };
    sub_0b31a90(pCtx, ud3, 0x18);
    quad = (*(const uint8_t* const*)(f + 0xe8))[0x42f] ? 0x71 : 0x73;
    sub_0b90ea0(g_1a79368, pCtx, quad, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x00b1e590
// Async-compute copy of sub_0b1e1e0 (SetCsShader / SetCsSrt / sub_0b2c400).
// UNRESOLVED: each sub_0b2c400 call also passes r9 = 0x1175499 (not covered by the declared
// five-argument prototype).
void sub_0b1e590(void** ppCompute, uint8_t* pTable, float* pCb, const uint8_t* pFrame)
{
    Tu1304_Srt* pSrt = (Tu1304_Srt*)pTable;
    uint32_t* pLabel = NULL;
    void* ud[4] = { pSrt, pCb, &pSrt->m_c0, &pSrt->m_80 };
    uint32_t x, y;
    Tu1304_Groups(&x, &y);
    SetCsShader(ppCompute, *(void***)(g_1a75f30 + 0x4a8));
    SetCsSrt(ppCompute, ud, 0x20);
    sub_0b2c400(ppCompute, x, y, 1, &pLabel);
    sub_0b2c5f0(ppCompute, pLabel);
    if (!(*(const uint8_t* const*)(pFrame + 0xe8))[0x42e])
        return;

    pSrt->m_a0 = sub_0b43e10((const uint64_t*)&Tu1304_Rt()->m_colors[155].m_uav);
    void* ud2[4] = { Tu1304_Table2(pSrt, 125), pCb, &pSrt->m_c0, &pSrt->m_a0 };
    SetCsShader(ppCompute, *(void***)(g_1a75f30 + 0x4b0));
    SetCsSrt(ppCompute, ud2, 0x20);
    sub_0b2c400(ppCompute, x, y, 1, &pLabel);
    sub_0b2c5f0(ppCompute, pLabel);

    void* ud3[4] = { Tu1304_Table2(pSrt, 155), pCb, &pSrt->m_c0, &pSrt->m_80 };
    SetCsShader(ppCompute, *(void***)(g_1a75f30 + 0x4b8));
    SetCsSrt(ppCompute, ud3, 0x20);
    sub_0b2c400(ppCompute, x, y, 1, &pLabel);
    sub_0b2c5f0(ppCompute, pLabel);
}

// @func 0x00b1e4e0
// Async-compute entry: constants committed with sub_0b437f0, then sub_0b1e590.
// Caller AppendAsyncComputeJobs.
void sub_0b1e4e0(uint8_t* p, void** ppCompute, Unk_RenderViewCtx* pView, const void* pFrame)
{
    Unk_1959d60* o = Tu1304_Obj(p);
    void* pGpu = NULL;
    float* pCb = (float*)sub_0b436b0(&o->m_10, 0x80, &pGpu);
    Unk_AllocContext ctx;
    *(uint32_t*)&ctx = 0x33;
    uint8_t* pSrt = (uint8_t*)sub_0c81270(0xd0, &ctx, 0x10);
    sub_0b1d960(pSrt, pCb, pView, (const uint8_t*)pFrame, o->m_view);
    sub_0b437f0(&o->m_10, ppCompute, (uint64_t)pCb, 0x80);
    sub_0b1e590(ppCompute, pSrt, pCb, (const uint8_t*)pFrame);
}

// @func 0x00b1e8a0 sym=_GLOBAL__sub_I_tu_1304.cpp
// Static initialiser: clears +0x00..+0x17 and default-seeds the RNG.
static void InitTu1304()
{
    memset(g_1959d60, 0, 0x18);
    sub_0c6fbd0((Unk_RandomMother*)(g_1959d60 + 0x18));
}
static struct Tu1304_Init { Tu1304_Init() { InitTu1304(); } } s_initTu1304;
