// Reconstruction of TU 1301 (0xb0f5d0..0xb10e3d, 20 functions, all here) by render-43.
// No source-path string (no strings at all besides those of the per-TU helpers); it sits between
// ndlib/render/interface/animated-texture-streamer.cpp (TU 1300) and
// ndlib/render/lighting/ssr.cpp (TU 1302), so it is an ndlib/render TU of unknown name.
//
// The TU owns g_1959c20 (at least 0x90 bytes; class name UNRESOLVED, layout file-local below):
// five vertex/pixel constant allocators (+0x00..+0x20, sizes 0x40, 0x10, 0x80, 0x100, 0x20,
// created by sub_0b0f7b0), two UAV / view pairs on small buffers (+0x28..+0x40, recreated by
// sub_0b0fa00) and four half-texel offsets of colour target 4 (+0x50..+0x80).  Its functions
// are passes called from render-mgr.cpp's render jobs over colour targets 4..22, depth target 1
// and sets 0x30..0x36: a four-quad downsample (sub_0b0ff40), a light-space pass (sub_0b10060),
// a luminance-weight compute pass (sub_0b10320, weights 0.2989 / 0.587 / 0.114), a compute
// pass built from the camera projection (sub_0b104b0 / sub_0b10760, graphics and async-compute
// versions), a full-screen quad (sub_0b10a10) and a compute pass over target 4 at quarter
// resolution (sub_0b10b40).  What the passes compute is UNRESOLVED (no strings).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"         // UnkV_RecipNR
#include "unk/startup.h"
#include "unk/ndlib-util.h"       // sub_09b1f00
#include "unk/render.h"
#include "unk/ndlib-fx.h"         // g_17a1290, g_1a75f30, g_1a79368, g_181db24, sub_0a62c60, sub_0b436b0
#include "unk/level.h"            // sub_0c81270
#include "unk/gnmx.h"             // sub_0e08d30

// @func 0x00b0f5d0 sym=_ZL11sub_0b0f5d0PcmPKcz
// @func 0x00b0f690 sym=_ZL11sub_0b0f690PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b0f5d0, sub_0b0f690)

// The object g_1959c20 (declared uint8_t[] in unk/render.h; only this TU touches the layout).
struct Unk_1959c20   // file-local
{
    void*     m_00;      // +0x00 constant allocator, 0x40 bytes (camera)
    void*     m_08;      // +0x08 constant allocator, 0x10 bytes (luminance weights)
    void*     m_10;      // +0x10 constant allocator, 0x80 bytes
    void*     m_18;      // +0x18 constant allocator, 0x100 bytes (offsets)
    void*     m_20;      // +0x20 constant allocator, 0x20 bytes (position)
    void*     m_28;      // +0x28 UAV of a 0x30 x 0x100 buffer
    void*     m_30;      // +0x30 UAV of a 0x10 x 1 buffer
    void*     m_38;      // +0x38 view of the m_28 buffer
    void*     m_40;      // +0x40 view of the m_30 buffer
    uint8_t   pad_48[8];
    Unk_Vec4f m_50;      // +0x50 (-x, -y, 0, 0)
    Unk_Vec4f m_60;      // +0x60 ( x, -y, 0, 0)
    Unk_Vec4f m_70;      // +0x70 (-x,  y, 0, 0)
    Unk_Vec4f m_80;      // +0x80 ( x,  y, 0, 0); x, y = 1 / size of colour target 4
};

// Storage; the static initialiser clears +0x00..+0x47.  INFERRED: storage form and size.
__attribute__((aligned(16))) uint8_t g_1959c20[sizeof(Unk_1959c20)];

static inline Unk_1959c20* Tu1301_Obj(uint8_t* p)
{
    return (Unk_1959c20*)p;
}

static inline Unk_RenderTargetMgr* Tu1301_Rt()
{
    return (Unk_RenderTargetMgr*)g_17a1290;
}

// Reciprocal with one Newton step (vrcpps idiom, unk/simd-vec.h).
static inline float Tu1301_Recip(float v)
{
    return _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(v)));
}

// Camera matrices read as floats: m_000 (M) rows at +0x00, projection m_080 (P) at +0x80.
static inline float Tu1301_M(const Unk_RenderCamera* pCam, int r, int c)
{
    return ((const float*)pCam)[r * 4 + c];
}
static inline float Tu1301_P(const Unk_RenderCamera* pCam, int r, int c)
{
    return ((const float*)pCam)[32 + r * 4 + c];
}

// (1 / P00, 1 / P11, P22, P32).
static inline void Tu1301_ProjParams(float* pOut, const Unk_RenderCamera* pCam)
{
    pOut[0] = Tu1301_Recip(Tu1301_P(pCam, 0, 0));
    pOut[1] = Tu1301_Recip(Tu1301_P(pCam, 1, 1));
    pOut[2] = Tu1301_P(pCam, 2, 2);
    pOut[3] = Tu1301_P(pCam, 3, 2);
}

// Columns 0..2 of M (12 floats).
static inline void Tu1301_Columns(float* pOut, const Unk_RenderCamera* pCam)
{
    for (int c = 0; c < 3; c++)
        for (int r = 0; r < 4; r++)
            pOut[c * 4 + r] = Tu1301_M(pCam, r, c);
}

// The four (+-x, +-y) offsets of colour target 4 (k / size, k for a zero size).
static inline void Tu1301_SetOffsets(Unk_1959c20* o, float k)
{
    const Unk_RtColorTarget& t = Tu1301_Rt()->m_colors[4];
    float x = k;
    float y = k;
    if (t.m_width)
        x = k / (float)t.m_width;
    if (t.m_height)
        y = k / (float)t.m_height;
    Unk_Vec4f a = { { -x, -y, 0.0f, 0.0f } };
    Unk_Vec4f b = { { x, -y, 0.0f, 0.0f } };
    Unk_Vec4f c = { { -x, y, 0.0f, 0.0f } };
    Unk_Vec4f d = { { x, y, 0.0f, 0.0f } };
    o->m_50 = a;
    o->m_60 = b;
    o->m_70 = c;
    o->m_80 = d;
}

// @func 0x00b0f7b0
// Creates the five constant allocators (memory type 0xf, alignment argument 7) and the offsets.
// Caller sub_0a86c60.
void sub_0b0f7b0(uint8_t* p, Unk_GfxDevice* pDevice)
{
    Unk_1959c20* o = Tu1301_Obj(p);
    uint32_t type;
    type = 0xf;
    o->m_00 = sub_0b49490(pDevice, &type, 0x40, 7, NULL);
    type = 0xf;
    o->m_08 = sub_0b49490(pDevice, &type, 0x10, 7, NULL);
    type = 0xf;
    o->m_10 = sub_0b49490(pDevice, &type, 0x80, 7, NULL);
    type = 0xf;
    o->m_18 = sub_0b49490(pDevice, &type, 0x100, 7, NULL);
    type = 0xf;
    o->m_20 = sub_0b49490(pDevice, &type, 0x20, 7, NULL);
    Tu1301_SetOffsets(o, 1.0f);
}

// @func 0x00b0f940
// Recomputes the offsets (caller BeginFrame).
void sub_0b0f940(uint8_t* p)
{
    Tu1301_SetOffsets(Tu1301_Obj(p), 1.0f);
}

// @func 0x00b0fa00
// Releases and recreates the two buffers with their UAV and view (memory context 0x11; sizes
// (0x30, 0x100) and (0x10, 1)); the device argument is NULL.  Caller sub_0ad4210.
void sub_0b0fa00(uint8_t* p)
{
    Unk_1959c20* o = Tu1301_Obj(p);
    sub_0b421e0(&o->m_28);
    sub_0b41620(&o->m_38);
    sub_0b421e0(&o->m_30);
    sub_0b41620(&o->m_40);

    void* pBuf = NULL;
    Unk_AllocContext ctx;
    *(uint32_t*)&ctx = 0x11;
    sub_0b496e0(&pBuf, NULL, &ctx, 0x30, 0x100, 0, NULL);
    sub_0b423c0(&o->m_28, NULL, pBuf, 0);
    sub_0b43a10(&o->m_38, NULL, pBuf, 0);

    void* pBuf2 = NULL;
    Unk_AllocContext ctx2;
    *(uint32_t*)&ctx2 = 0x11;
    sub_0b496e0(&pBuf2, NULL, &ctx2, 0x10, 1, 0, NULL);
    sub_0b423c0(&o->m_30, NULL, pBuf2, 0);
    sub_0b43a10(&o->m_40, NULL, pBuf2, 0);
}

// @func 0x00b0fb00
// Constant (0.2989, 0.587, 0.114, a) in allocator m_08; returns its GPU address.  No direct
// callers.
void* sub_0b0fb00(uint8_t* p, Unk_GfxContext* pCtx, float a)
{
    Unk_1959c20* o = Tu1301_Obj(p);
    void* pGpu = NULL;
    float* pCb = (float*)sub_0b436b0(&o->m_08, 0x10, &pGpu);
    pCb[0] = 0.2989f;
    pCb[1] = 0.587f;
    pCb[2] = 0.114f;
    pCb[3] = a;
    sub_0b437d0(&o->m_08, pCtx, pCb, 0x10);
    return pGpu;
}

// @func 0x00b0fb80
// Constant ((camera position xyz, pB +0x1d0), (pB +0x150, ...)) in allocator m_20; floats
// +0x14..+0x1f are not written [V 0xb0fbfb].  No direct callers (inlined in sub_0b10b40).
void* sub_0b0fb80(uint8_t* p, Unk_GfxContext* pCtx, const Unk_RenderCamera* pCam, const uint8_t* pB)
{
    Unk_1959c20* o = Tu1301_Obj(p);
    void* pGpu = NULL;
    float* pCb = (float*)sub_0b436b0(&o->m_20, 0x20, &pGpu);
    pCb[0] = pCam->m_230.m[0];
    pCb[1] = pCam->m_230.m[1];
    pCb[2] = pCam->m_230.m[2];
    pCb[3] = *(const float*)(pB + 0x1d0);
    pCb[4] = *(const float*)(pB + 0x150);
    sub_0b437d0(&o->m_20, pCtx, pCb, 0x20);
    return pGpu;
}

// @func 0x00b0fc20
// Constant (2, -2, -1, 1) then columns 0..2 of the camera matrix with rows 0 / 1 divided by
// P00 / P11, in allocator m_00.  No direct callers (inlined in sub_0b10060).
void* sub_0b0fc20(uint8_t* p, Unk_GfxContext* pCtx, const Unk_RenderCamera* pCam)
{
    Unk_1959c20* o = Tu1301_Obj(p);
    void* pGpu = NULL;
    float* pCb = (float*)sub_0b436b0(&o->m_00, 0x40, &pGpu);
    pCb[0] = 2.0f;
    pCb[1] = -2.0f;
    pCb[2] = -1.0f;
    pCb[3] = 1.0f;
    float a = Tu1301_Recip(Tu1301_P(pCam, 0, 0));
    float b = Tu1301_Recip(Tu1301_P(pCam, 1, 1));
    for (int c = 0; c < 3; c++)
    {
        pCb[4 + c * 4 + 0] = Tu1301_M(pCam, 0, c) * a;
        pCb[4 + c * 4 + 1] = Tu1301_M(pCam, 1, c) * b;
        pCb[4 + c * 4 + 2] = Tu1301_M(pCam, 2, c);
        pCb[4 + c * 4 + 3] = Tu1301_M(pCam, 3, c);
    }
    sub_0b437d0(&o->m_00, pCtx, pCb, 0x40);
    return pGpu;
}

// @func 0x00b0fd70
// Constant (the four offsets, projection parameters, columns 0..2 of M) in allocator m_10.
// No direct callers.
void* sub_0b0fd70(uint8_t* p, Unk_GfxContext* pCtx, const Unk_RenderCamera* pCam)
{
    Unk_1959c20* o = Tu1301_Obj(p);
    void* pGpu = NULL;
    float* pCb = (float*)sub_0b436b0(&o->m_10, 0x80, &pGpu);
    memcpy(pCb, &o->m_50, 0x40);
    Tu1301_ProjParams(pCb + 0x10, pCam);
    Tu1301_Columns(pCb + 0x14, pCam);
    sub_0b437d0(&o->m_10, pCtx, pCb, 0x80);
    return pGpu;
}

// @func 0x00b0fed0
// The four offsets in allocator m_18 (0x100 bytes allocated and committed, 0x40 written).
// No direct callers (inlined in sub_0b10a10).
void* sub_0b0fed0(uint8_t* p, Unk_GfxContext* pCtx)
{
    Unk_1959c20* o = Tu1301_Obj(p);
    void* pGpu = NULL;
    float* pCb = (float*)sub_0b436b0(&o->m_18, 0x100, &pGpu);
    memcpy(pCb, &o->m_50, 0x40);
    sub_0b437d0(&o->m_18, pCtx, pCb, 0x100);
    return pGpu;
}

// Binds the colour surfaces of render-target set 'set' (count re-read after each call).
static inline void Tu1301_BindSetSurfaces(Unk_GfxContext* pCtx, uint32_t set)
{
    Unk_RtSet& s = Tu1301_Rt()->m_sets[set];
    for (uint32_t i = 0; i < s.m_count; i++)
    {
        Unk_RtColorTarget* t = s.m_targets[i];
        if (t)
            sub_0b309c0(pCtx, t->m_surfaces, i, 0);
    }
}

// @func 0x00b0ff40
// Four quads: set 0x30 + i over colour targets 8 + 2i and 9 + 2i, quad 2 (4 for the last).
// rdi is never read.  Caller FinalizeReflectiveShadowMap.
void sub_0b0ff40(uint8_t* p, Unk_GfxContext* pCtx)
{
    Unk_RenderTargetMgr* rt = Tu1301_Rt();
    for (uint64_t i = 0; i < 4; i++)
    {
        sub_0abd6e0(g_17a1290, pCtx, (uint32_t)(0x30 + i), 0, 0, 0);
        void* tex[2] = { rt->m_colors[8 + 2 * i].m_view, rt->m_colors[9 + 2 * i].m_view };
        SetPsTextures(pCtx, 0, 2, tex);
        sub_0b90ea0(g_1a79368, pCtx, i == 3 ? 4 : 2, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
        Tu1301_BindSetSurfaces(pCtx, (uint32_t)(0x30 + i));
    }
}

// @func 0x00b10060
// Set 0x34: a local camera from the light (sub_0a62c60 with frame parameters +0xe0, then
// sub_0aa8850), its constant (sub_0b0fc20, inlined) in PS slot 0, colour target 17, quad 0xa.
// pView is never read.  Caller FinalizeReflectiveShadowMap.
void sub_0b10060(uint8_t* p, Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, const void* pLight)
{
    Unk_RenderTargetMgr* rt = Tu1301_Rt();
    sub_0abd6e0(g_17a1290, pCtx, 0x34, 0, 0, 0);
    Unk_RenderCamera cam;
    sub_0a62c60((const Unk_RuntimeLight*)pLight,
                *(const Unk_LocalShadowInfo* const*)(sub_09b1f00() + 0xe0), &cam);
    sub_0aa8850(&cam);
    void* pGpu = sub_0b0fc20(p, pCtx, &cam);
    void* tex[1] = { rt->m_colors[17].m_view };
    void* cb[1] = { pGpu };
    SetPsConstantBuffers(pCtx, 0, 1, cb);
    SetPsTextures(pCtx, 0, 1, tex);
    sub_0b90ea0(g_1a79368, pCtx, 0xa, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    Tu1301_BindSetSurfaces(pCtx, 0x34);
}

// @func 0x00b10320
// Compute pass (shader render globals +0x420, 1 x 1 x 1 groups, g_180cb98 +0x18): constant
// (0.2989, 0.587, 0.114, 0) from allocator m_08 (the sub_0b0fb00 pattern), UAVs m_28 / m_30,
// colour targets 16..18; unbinds afterwards.  The float argument is never read [V].
// Caller FinalizeReflectiveShadowMap.
void sub_0b10320(uint8_t* p, Unk_GfxContext* pCtx, float unused)
{
    Unk_1959c20* o = Tu1301_Obj(p);
    Unk_RenderTargetMgr* rt = Tu1301_Rt();
    void* pGpu = NULL;
    float* pCb = (float*)sub_0b436b0(&o->m_08, 0x10, &pGpu);
    pCb[0] = 0.2989f;
    pCb[1] = 0.587f;
    pCb[2] = 0.114f;
    pCb[3] = 0.0f;
    sub_0b437d0(&o->m_08, pCtx, pCb, 0x10);
    sub_0b30860(pCtx);
    void* uavs[2] = { o->m_28, o->m_30 };
    sub_0b32230(pCtx, 0, 2, uavs);
    void* cb[1] = { pGpu };
    sub_0b31df0(pCtx, 0, 1, cb);
    void* tex[3] = { rt->m_colors[16].m_view, rt->m_colors[17].m_view, rt->m_colors[18].m_view };
    sub_0b32210(pCtx, 0, 3, tex);
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x420));
    sub_0b30400(pCtx, 1, 1, 1, (uint8_t*)g_180cb98 + 0x18);
    void* none3[3] = { NULL, NULL, NULL };
    sub_0b32210(pCtx, 0, 3, none3);
    void* none2[2] = { NULL, NULL };
    sub_0b32230(pCtx, 0, 2, none2);
    sub_0b30870(pCtx);
}

// The 0xa0-byte shader resource table of sub_0b104b0 / sub_0b10760 (allocated with
// sub_0c81270, context 0x32, alignment 0x10) [V 0xb104e5].
struct Tu1301_Srt   // file-local
{
    float        m_00[4];   // +0x00 projection parameters
    float        m_10[4];   // +0x10 (k / width, k / height, 0, 0) of colour target 19
    float        m_20[12];  // +0x20 columns 0..2 of M
    Unk_TSharp32 m_50;      // +0x50 depth target 1, view 0
    Unk_TSharp32 m_70;      // +0x70 colour target 19, adjusted by sub_0e08d30(0x6d)
    Unk_SSharp   m_90;      // +0x90 sampler g_179fb98 +0x10 (m_000[2])
};

// Fills the table; returns the dispatch size (target 19 in 8 x 8 groups; 1 for a zero size).
static inline Tu1301_Srt* Tu1301_BuildSrt(const Unk_RenderCamera* pCam, uint32_t* pX, uint32_t* pY)
{
    Unk_RenderTargetMgr* rt = Tu1301_Rt();
    uint32_t w = rt->m_colors[19].m_width;
    uint32_t h = rt->m_colors[19].m_height;
    if (!w)
        w = 1;
    if (!h)
        h = 1;
    Unk_AllocContext ctx;
    *(uint32_t*)&ctx = 0x32;
    Tu1301_Srt* pSrt = (Tu1301_Srt*)sub_0c81270(0xa0, &ctx, 0x10);
    Tu1301_ProjParams(pSrt->m_00, pCam);
    pSrt->m_10[0] = 1.0f / (float)w;
    pSrt->m_10[1] = 1.0f / (float)h;
    pSrt->m_10[2] = 0.0f;
    pSrt->m_10[3] = 0.0f;
    Tu1301_Columns(pSrt->m_20, pCam);
    pSrt->m_50 = sub_0b43be0((const uint64_t*)&rt->m_depths[1].m_views[0]);
    pSrt->m_70 = sub_0b43be0((const uint64_t*)&rt->m_colors[19].m_view);
    sub_0e08d30(&pSrt->m_70, 0x6d);
    pSrt->m_90 = GetSSharp(&g_179fb98.m_000[2]);
    *pX = (w + 7) >> 3;
    *pY = (h + 7) >> 3;
    return pSrt;
}

// @func 0x00b104b0
// Graphics-queue version: shader render globals +0x4e0, the table as user data (8 dwords).
// Caller sub_0b10480.
void sub_0b104b0(Unk_GfxContext* pCtx, const Unk_RenderCamera* pCam)
{
    uint32_t x, y;
    Tu1301_Srt* pSrt = Tu1301_BuildSrt(pCam, &x, &y);
    void* pLabel = NULL;
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x4e0));
    sub_0b31ad0(pCtx, (const void*)&pSrt, 8);
    sub_0b30340(pCtx, x, y, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
}

// @func 0x00b10480
// Callers FinalizeDepthOnlyPass and sub_0add4c0; a is the camera.
void sub_0b10480(uint8_t* p, Unk_GfxContext* pCtx, void* a)
{
    sub_0b30860(pCtx);
    sub_0b104b0(pCtx, (const Unk_RenderCamera*)a);
    sub_0b30870(pCtx);
}

// @func 0x00b10760
// Async-compute version of sub_0b104b0 (SetCsShader / SetCsSrt / sub_0b2c400).
// UNRESOLVED: the call to sub_0b2c400 also passes r9 = "" (0x1174619), which the declared
// five-argument prototype does not cover.
void sub_0b10760(void** ppCompute, const Unk_RenderCamera* pCam)
{
    uint32_t x, y;
    Tu1301_Srt* pSrt = Tu1301_BuildSrt(pCam, &x, &y);
    uint32_t* pLabel = NULL;
    SetCsShader(ppCompute, (void**)*(void**)(g_1a75f30 + 0x4e0));
    SetCsSrt(ppCompute, &pSrt, 8);
    sub_0b2c400(ppCompute, x, y, 1, &pLabel);
    sub_0b2c5f0(ppCompute, pLabel);
}

// @func 0x00b10750
// Caller AppendAsyncComputeJobs; rdi is never read.
void sub_0b10750(uint8_t* p, void** ppCompute, const Unk_RenderCamera* pCam)
{
    sub_0b10760(ppCompute, pCam);
}

// @func 0x00b10a10
// Set 0x36: colour target 6, the offsets (sub_0b0fed0, inlined) in PS slot 0, quad 0xc.
// Caller FinalizeGBufferPass.
void sub_0b10a10(uint8_t* p, Unk_GfxContext* pCtx)
{
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    Unk_RenderTargetMgr* rt = Tu1301_Rt();
    sub_0abd6e0(g_17a1290, pCtx, 0x36, 0, 0, 0);
    void* tex[1] = { rt->m_colors[6].m_view };
    SetPsTextures(pCtx, 0, 1, tex);
    void* cb[1] = { sub_0b0fed0(p, pCtx) };
    SetPsConstantBuffers(pCtx, 0, 1, cb);
    sub_0b90ea0(g_1a79368, pCtx, 0xc, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x00b10b40
// Compute pass over colour target 4 at quarter resolution in 8 x 8 groups (0 groups for a zero
// size): constant sub_0b0fb80 (inlined) in CS slot 0, UAVs of targets 21 / 22, views of targets
// 19 / 20 and m_38 / m_40, shader render globals +0x428, label g_180cb98 +0x20; sets 0x35 /
// 0x36 bound first.  Then g_181db24 +0x4a / +0x4b select sub_0abdd50(0x15 / 0x16) after a
// wait on the label.  a is the camera, b the frame block.  Caller FinalizeGBufferPass.
void sub_0b10b40(uint8_t* p, Unk_GfxContext* pCtx, void* a, const void* b)
{
    Unk_1959c20* o = Tu1301_Obj(p);
    Unk_RenderTargetMgr* rt = Tu1301_Rt();
    void* pGpu = sub_0b0fb80(p, pCtx, (const Unk_RenderCamera*)a, (const uint8_t*)b);
    sub_0b30860(pCtx);
    void* uavs[2] = { rt->m_colors[21].m_uav, rt->m_colors[22].m_uav };
    sub_0b32230(pCtx, 0, 2, uavs);
    void* cb[1] = { pGpu };
    sub_0b31df0(pCtx, 0, 1, cb);
    sub_0b30710(pCtx, (uint8_t*)g_180cb98 + 0x18);
    Tu1301_BindSetSurfaces(pCtx, 0x35);
    Tu1301_BindSetSurfaces(pCtx, 0x36);
    void* tex[4] = { rt->m_colors[19].m_view, rt->m_colors[20].m_view, o->m_38, o->m_40 };
    sub_0b32210(pCtx, 0, 4, tex);
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x428));
    uint32_t w = rt->m_colors[4].m_width;
    uint32_t h = rt->m_colors[4].m_height;
    uint32_t x = w ? ((w >> 2) + 7) >> 3 : w;
    uint32_t y = h ? ((h >> 2) + 7) >> 3 : h;
    sub_0b30400(pCtx, x, y, 1, (uint8_t*)g_180cb98 + 0x20);
    void* none4[4] = { NULL, NULL, NULL, NULL };
    sub_0b32210(pCtx, 0, 4, none4);
    void* none2[2] = { NULL, NULL };
    sub_0b32230(pCtx, 0, 2, none2);
    sub_0b30870(pCtx);
    if (g_181db24[0x4a])
    {
        sub_0b2ecb0(pCtx, (uint8_t*)g_180cb98 + 0x20, 1);
        sub_0abdd50(g_17a1290, pCtx, 0x15, 0, 0);
    }
    else if (g_181db24[0x4b])   // one 16-bit load, high byte tested as >= 0x100 [V 0xb10dd8]
    {
        sub_0b2ecb0(pCtx, (uint8_t*)g_180cb98 + 0x20, 1);
        sub_0abdd50(g_17a1290, pCtx, 0x16, 0, 0);
    }
}

// @func 0x00b10e20 sym=_GLOBAL__sub_I_tu_1301.cpp
// Static initialiser (init_array slot 0x1555480): clears g_1959c20 +0x00..+0x47.
static void InitTu1301()
{
    memset(g_1959c20, 0, 0x48);
}
static struct Tu1301_Init { Tu1301_Init() { InitTu1301(); } } s_initTu1301;
