// shared/src/ndlib/render/lighting/ssr.cpp (TU 1302, 0xb10e40..0xb1241e, 7 functions;
// 5 reconstructed here).  Reconstruction by o55-rnd-3.  Path from the assert strings of
// UpdateConstBuffer (unique-cpp-path-string).
//
// Screen-space reflections: shader / constant-buffer set-up of the SSR object g_1959cb0
// (sub_0b11020, six vertex/pixel shader pairs looked up by name id), its release
// (sub_0b11770) and the 'Screen Space Reflections' debug menu over the tuning values in
// g_1a88070 (sub_0b11180).
//
// UpdateConstBuffer (0xb11780: the 0x140-byte constant block, with ten asserts that the SSR
// render targets have the buffer dimensions) and sub_0b11e90 (0xb11e90: the SSR passes over the
// render-target sets 0x47..0x4a and 7) were added by o55-rnd-4 once unk/ndlib-fx.h and
// unk/render.h could be included together.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/render.h"
#include "unk/ndlib-fx.h"   // render-target sets of g_17a1290, ndgi binding calls
#include "unk/camera.h"     // g_181a770
#include "unk/startup.h"    // sub_0b3a610
#include "unk/level.h"      // debug menu

// @func 0x00b10e40 sym=_ZL11sub_0b10e40PcmPKcz
// @func 0x00b10f00 sym=_ZL11sub_0b10f00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b10e40, sub_0b10f00)

static inline void SetSsrPass(Unk_SsrPass* pPass, void** pVs, void** pPs)
{
    pPass->m_vs = pVs;
    pPass->m_ps = pPs;
    pPass->m_10 = NULL;
}

// File-local: the memory-type argument of sub_0b49490 sits in an 8-byte stack slot (rbp-0x20 in
// sub_0b11020), so it is an 8-byte object whose first dword is the type.
// UNRESOLVED: the type of that object and its second dword (never touched here).
struct Ssr_MemTypeSlot
{
    uint32_t m_type;
    uint32_t m_unk04;
};

// @func 0x00b11020
// pDevice is passed by the caller (0xa86de3) and never read.  Memory type 0xf, 0x140 bytes,
// 2, no initial data.  Every pass uses vertex shader 0x566b0a3.
void sub_0b11020(Unk_Ssr* pSsr, void* pDevice)
{
    void* pGfxDevice = sub_0b3a610();
    Ssr_MemTypeSlot memType;
    memType.m_type = 0xf;
    pSsr->m_cb = sub_0b49490(pGfxDevice, &memType.m_type, 0x140, 2, NULL);
    SetSsrPass(&pSsr->m_pass[0], sub_0a9a3c0(g_178c798, 0x566b0a3), sub_0a9a520(g_178c798, 0xe0b00f05));
    SetSsrPass(&pSsr->m_pass[1], sub_0a9a3c0(g_178c798, 0x566b0a3), sub_0a9a520(g_178c798, 0xdb6b8f66));
    SetSsrPass(&pSsr->m_pass[2], sub_0a9a3c0(g_178c798, 0x566b0a3), sub_0a9a520(g_178c798, 0x607c9f58));
    SetSsrPass(&pSsr->m_pass[3], sub_0a9a3c0(g_178c798, 0x566b0a3), sub_0a9a520(g_178c798, 0xf6421f2e));
    SetSsrPass(&pSsr->m_pass[4], sub_0a9a3c0(g_178c798, 0x566b0a3), sub_0a9a520(g_178c798, 0x76042041));
    SetSsrPass(&pSsr->m_pass[5], sub_0a9a3c0(g_178c798, 0x566b0a3), sub_0a9a520(g_178c798, 0x72c53df6));
}

static inline void AddFloatItem(Unk_DMenu* pMenu, const char* name, float* pValue, float lo, float hi,
                                float step, float bigStep)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xc8);
    Unk_DMenuFloatPair range = {lo, hi};
    Unk_DMenuFloatPair steps = {step, bigStep};
    sub_0a2ba30(it, name, pValue, &range, &steps);
    sub_0a2dcc0(pMenu, it);
}

static inline void AddIntItem(Unk_DMenu* pMenu, const char* name, int32_t* pValue, int32_t lo, int32_t hi,
                              int32_t step, int32_t bigStep)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xc8);
    Unk_DMenuIntPair range = {lo, hi};
    Unk_DMenuIntPair steps = {step, bigStep};
    sub_0a2aed0(it, name, pValue, &range, &steps);
    sub_0a2dcc0(pMenu, it);
}

// @func 0x00b11180
// Builds the 'Screen Space Reflections' menu and appends it to pParent as a submenu item.
// rdi is never read.
void sub_0b11180(void* pUnused, Unk_DMenu* pParent)
{
    if (!pParent)
        return;

    Unk_DMenu* pMenu = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pMenu, "Screen Space Reflections", 0, 0);

    AddFloatItem(pMenu, "Screen Edge Fadeout",           &g_1a88070.m_29c, -1.0f,    1.0f,   0.01f, 0.1f);
    AddFloatItem(pMenu, "Depth Compare Threshold Scale", &g_1a88070.m_2a0, 0.0f,     500.0f, 1.0f,  10.0f);
    AddFloatItem(pMenu, "Max Reflected Roughness",       &g_1a88070.m_2a4, 0.0f,     1.0f,   0.01f, 0.05f);
    AddFloatItem(pMenu, "Roughness Fadeout Scale",       &g_1a88070.m_2a8, 0.0f,     50.0f,  0.1f,  1.0f);
    AddFloatItem(pMenu, "Direction Fadeout Scale",       &g_1a88070.m_2ac, 0.0f,     5.0f,   0.01f, 0.1f);
    AddFloatItem(pMenu, "Max Depth Difference",          &g_1a88070.m_2b0, 0.0f,     2.0f,   0.01f, 0.1f);
    AddFloatItem(pMenu, "Near Fade-in Start",            &g_1a88070.m_2b4, 0.0f,     5.0f,   0.01f, 0.1f);
    AddFloatItem(pMenu, "Near Fade-in Length",           &g_1a88070.m_2b8, 0.0001f,  5.0f,   0.01f, 0.1f);
    AddFloatItem(pMenu, "Far Fade-out Start",            &g_1a88070.m_2bc, 0.0f,     50.0f,  0.01f, 0.1f);
    AddFloatItem(pMenu, "Far Fade-out Length",           &g_1a88070.m_2c0, 0.0001f,  5.0f,   0.01f, 0.1f);
    AddFloatItem(pMenu, "Trace Start Step Size",         &g_1a88070.m_2c4, 0.05f,    5.0f,   0.01f, 0.1f);
    AddFloatItem(pMenu, "Trace Step Multiplier",         &g_1a88070.m_2c8, 1.0f,     3.0f,   0.01f, 0.1f);
    AddIntItem  (pMenu, "Max Steps",                     &g_1a88070.m_2cc, 2,        64,     1,     5);
    AddIntItem  (pMenu, "Num Binary Steps",              &g_1a88070.m_2d0, 1,        64,     1,     5);
    AddFloatItem(pMenu, "Roughness Blur Scale",          &g_1a88070.m_2d4, 0.0f,     1.0f,   0.01f, 0.1f);
    AddFloatItem(pMenu, "Roughness Blur Power",          &g_1a88070.m_2d8, 0.0f,     5.0f,   0.01f, 0.1f);

    Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(it, "Screen Space Reflections...", pMenu, NULL, 0);
    sub_0a2dcc0(pParent, it);
}

// @func 0x00b11770
void sub_0b11770(Unk_Ssr* pSsr)
{
    sub_0b43570(&pSsr->m_cb);
}

static const char kSsrFile[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/lighting/ssr.cpp";

// SSR constant block, 0x140 bytes [V size 0xb117cf].  File-local: only this TU writes it.
// m_bufferDimensions [N assert text 'ssrConsts->m_bufferDimensions[0]'].
struct Unk_SsrConsts
{
    float    m_00[16];              // +0x000 transpose of camera m_080
    float    m_40[16];              // +0x040 transpose of camera m_000
    float    m_80[16];              // +0x080 transpose of camera m_040
    float    m_c0[4];               // +0x0c0 camera position, w = 1
    float    m_d0;                  // +0x0d0 2 / proj[0][0]
    float    m_d4;                  // +0x0d4 -2 / proj[1][1]
    float    m_d8;                  // +0x0d8 -(1 + proj[2][0]) / proj[0][0]
    float    m_dc;                  // +0x0dc (1 - proj[2][1]) / proj[1][1]
    float    m_e0;                  // +0x0e0 proj[3][2]
    float    m_e4;                  // +0x0e4 proj[2][2]
    float    m_e8;                  // +0x0e8 .. +0x124: settings +0x29c .. +0x2d8 in order
    float    m_ec;
    float    m_f0;
    float    m_f4;
    float    m_f8;
    float    m_fc;
    float    m_100;
    float    m_104;
    float    m_108;
    float    m_10c;
    float    m_110;
    float    m_114;
    int32_t  m_118;
    int32_t  m_11c;
    float    m_120;
    float    m_124;
    uint32_t m_bufferDimensions[2]; // +0x128 [N]
    float    m_130;                 // +0x130 settings +0x2ec
    float    m_134;                 // +0x134 settings +0x2f0
    uint8_t  pad_138[8];
};

// GetWidth(0) / GetHeight(0) of a render target as inlined here: the stored size, or 1 when it
// is 0 [V 0xb11b04 movzx; test; cmove].
static inline uint32_t SsrGetWidth(const Unk_RtTarget* pRt)  { return pRt->m_46 ? pRt->m_46 : 1; }
static inline uint32_t SsrGetHeight(const Unk_RtTarget* pRt) { return pRt->m_48 ? pRt->m_48 : 1; }

static inline void SsrStoreTransposed(float* pOut, const Unk_Mat44& m)
{
    const float* p = (const float*)&m;
    __m128 r0 = _mm_loadu_ps(p + 0);
    __m128 r1 = _mm_loadu_ps(p + 4);
    __m128 r2 = _mm_loadu_ps(p + 8);
    __m128 r3 = _mm_loadu_ps(p + 12);
    _MM_TRANSPOSE4_PS(r0, r1, r2, r3);
    _mm_storeu_ps(pOut + 0, r0);
    _mm_storeu_ps(pOut + 4, r1);
    _mm_storeu_ps(pOut + 8, r2);
    _mm_storeu_ps(pOut + 12, r3);
}

// @func 0x00b11780
// Name: UpdateConstBuffer [string-evidence: assert function name].  Caller 0xa93a79 passes
// g_1959cb0 (the Unk_Ssr), the graphics context and a view context.
void UpdateConstBuffer(Unk_Ssr* pSsr, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView)
{
    __m128 camPos = _mm_loadu_ps((const float*)&sub_0abb180(pView)->m_230);
    const float* pProj = (const float*)&sub_0abb180(pView)->m_080;
    const Unk_1a88070* pSettings = pView->m_10;
    float  i00  = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pProj[0])));
    float  i11  = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pProj[5])));
    __m128 row2 = _mm_loadu_ps(pProj + 8);
    float  t0   = _mm_cvtss_f32(row2) * i00;
    float  t1   = _mm_cvtss_f32(_mm_movehdup_ps(row2)) * i11;

    Unk_SsrConsts* ssrConsts = (Unk_SsrConsts*)sub_0b436b0(&pSsr->m_cb, 0x140, NULL);
    SsrStoreTransposed(ssrConsts->m_00, sub_0abb180(pView)->m_080);
    SsrStoreTransposed(ssrConsts->m_40, sub_0abb180(pView)->m_000);
    SsrStoreTransposed(ssrConsts->m_80, sub_0abb180(pView)->m_040);
    ssrConsts->m_c0[0] = _mm_cvtss_f32(camPos);
    ssrConsts->m_c0[1] = _mm_cvtss_f32(_mm_permute_ps(camPos, 0x55));
    ssrConsts->m_c0[2] = _mm_cvtss_f32(_mm_permute_ps(camPos, 0xaa));
    ssrConsts->m_c0[3] = 1.0f;
    ssrConsts->m_d0 = i00 + i00;
    ssrConsts->m_d4 = i11 * -2.0f;
    ssrConsts->m_d8 = -i00 - t0;
    ssrConsts->m_dc = i11 - t1;
    ssrConsts->m_e0 = pProj[14];
    ssrConsts->m_e4 = pProj[10];
    ssrConsts->m_e8  = pSettings->m_29c;
    ssrConsts->m_ec  = pSettings->m_2a0;
    ssrConsts->m_f0  = pSettings->m_2a4;
    ssrConsts->m_f4  = pSettings->m_2a8;
    ssrConsts->m_f8  = pSettings->m_2ac;
    ssrConsts->m_fc  = pSettings->m_2b0;
    ssrConsts->m_100 = pSettings->m_2b4;
    ssrConsts->m_104 = pSettings->m_2b8;
    ssrConsts->m_108 = pSettings->m_2bc;
    ssrConsts->m_10c = pSettings->m_2c0;
    ssrConsts->m_110 = pSettings->m_2c4;
    ssrConsts->m_114 = pSettings->m_2c8;
    ssrConsts->m_118 = pSettings->m_2cc;
    ssrConsts->m_11c = pSettings->m_2d0;
    ssrConsts->m_120 = pSettings->m_2d4;
    ssrConsts->m_124 = pSettings->m_2d8;
    ssrConsts->m_130 = pSettings->m_2ec;
    ssrConsts->m_134 = pSettings->m_2f0;
    const Unk_RtTarget* pRt = UnkR_TargetSet(71).m_targets[0];   // g_17a1290 + 0x5e88
    ssrConsts->m_bufferDimensions[0] = SsrGetWidth(pRt);
    ssrConsts->m_bufferDimensions[1] = SsrGetHeight(pRt);

    // kRtPrimaryNoDepth = set 6, kRtGBuffer = 46, kRtSsrTempBuffer0..2 = 72..74 [V offsets].
    RECON_ASSERT(SsrGetWidth(UnkR_TargetSet(6).m_targets[0]) == ssrConsts->m_bufferDimensions[0],
                 "g_renderTargetMgr.GetColorSurfaceByRenderTargetId(kRtPrimaryNoDepth)->GetWidth(0) == ssrConsts->m_bufferDimensions[0]",
                 kSsrFile, "UpdateConstBuffer", 0x69);
    RECON_ASSERT(SsrGetHeight(UnkR_TargetSet(6).m_targets[0]) == ssrConsts->m_bufferDimensions[1],
                 "g_renderTargetMgr.GetColorSurfaceByRenderTargetId(kRtPrimaryNoDepth)->GetHeight(0) == ssrConsts->m_bufferDimensions[1]",
                 kSsrFile, "UpdateConstBuffer", 0x6a);
    RECON_ASSERT(SsrGetWidth(UnkR_TargetSet(46).m_targets[0]) == ssrConsts->m_bufferDimensions[0],
                 "g_renderTargetMgr.GetColorSurfaceByRenderTargetId(kRtGBuffer)->GetWidth(0) == ssrConsts->m_bufferDimensions[0]",
                 kSsrFile, "UpdateConstBuffer", 0x6b);
    RECON_ASSERT(SsrGetHeight(UnkR_TargetSet(46).m_targets[0]) == ssrConsts->m_bufferDimensions[1],
                 "g_renderTargetMgr.GetColorSurfaceByRenderTargetId(kRtGBuffer)->GetHeight(0) == ssrConsts->m_bufferDimensions[1]",
                 kSsrFile, "UpdateConstBuffer", 0x6c);
    RECON_ASSERT(SsrGetWidth(UnkR_TargetSet(72).m_targets[0]) == ssrConsts->m_bufferDimensions[0],
                 "g_renderTargetMgr.GetColorSurfaceByRenderTargetId(kRtSsrTempBuffer0)->GetWidth(0) == ssrConsts->m_bufferDimensions[0]",
                 kSsrFile, "UpdateConstBuffer", 0x6d);
    RECON_ASSERT(SsrGetHeight(UnkR_TargetSet(72).m_targets[0]) == ssrConsts->m_bufferDimensions[1],
                 "g_renderTargetMgr.GetColorSurfaceByRenderTargetId(kRtSsrTempBuffer0)->GetHeight(0) == ssrConsts->m_bufferDimensions[1]",
                 kSsrFile, "UpdateConstBuffer", 0x6e);
    RECON_ASSERT(SsrGetWidth(UnkR_TargetSet(73).m_targets[0]) == ssrConsts->m_bufferDimensions[0],
                 "g_renderTargetMgr.GetColorSurfaceByRenderTargetId(kRtSsrTempBuffer1)->GetWidth(0) == ssrConsts->m_bufferDimensions[0]",
                 kSsrFile, "UpdateConstBuffer", 0x6f);
    RECON_ASSERT(SsrGetHeight(UnkR_TargetSet(73).m_targets[0]) == ssrConsts->m_bufferDimensions[1],
                 "g_renderTargetMgr.GetColorSurfaceByRenderTargetId(kRtSsrTempBuffer1)->GetHeight(0) == ssrConsts->m_bufferDimensions[1]",
                 kSsrFile, "UpdateConstBuffer", 0x70);
    RECON_ASSERT(SsrGetWidth(UnkR_TargetSet(74).m_targets[0]) == ssrConsts->m_bufferDimensions[0],
                 "g_renderTargetMgr.GetColorSurfaceByRenderTargetId(kRtSsrTempBuffer2)->GetWidth(0) == ssrConsts->m_bufferDimensions[0]",
                 kSsrFile, "UpdateConstBuffer", 0x71);
    RECON_ASSERT(SsrGetHeight(UnkR_TargetSet(74).m_targets[0]) == ssrConsts->m_bufferDimensions[1],
                 "g_renderTargetMgr.GetColorSurfaceByRenderTargetId(kRtSsrTempBuffer2)->GetHeight(0) == ssrConsts->m_bufferDimensions[1]",
                 kSsrFile, "UpdateConstBuffer", 0x72);
    sub_0b437d0(&pSsr->m_cb, pCtx, ssrConsts, 0x140);
}

// Unbinds every target of a render-target set from its slot (inlined four times) [V 0xb120ca].
static inline void SsrUnbindTargetSet(Unk_GfxContext* pCtx, uint32_t set)
{
    Unk_RtTargetSet& s = UnkR_TargetSet(set);
    for (uint32_t i = 0; i < s.m_count; i++) {
        if (s.m_targets[i])
            sub_0b309c0(pCtx, s.m_targets[i]->m_20, i, 0);
    }
}

// @func 0x00b11e90
// The SSR passes (caller 0xa93a84, after UpdateConstBuffer): clear set 0x47 and trace with
// pass 0, then passes 3, 4 and 5 over sets 0x48 .. 0x4a, the resolve with pass 1 into set 7.
// Set numbers, texture sources and render states are the values in the code; roles [I].
void sub_0b11e90(Unk_Ssr* pSsr, Unk_GfxContext* pCtx)
{
    void* nullTextures[9] = {};
    float blendFactor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    void* sampler = g_179fb98.m_000[0];
    SetPsSamplers(pCtx, 0, 1, &sampler);
    SetPsConstantBuffers(pCtx, 0, 1, &pSsr->m_cb);
    sub_0b4b980(pCtx, g_179fb98.m_108[3]);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], blendFactor, 0, 0xff);

    void* textures[9];
    textures[0] = UnkR_TargetSet(0).m_targets[8]->m_20;
    textures[1] = UnkR_TargetSet(0).m_targets[0]->m_08;
    textures[2] = UnkR_TargetSet(46).m_targets[1]->m_08;
    sub_0abd6e0(g_17a1290, pCtx, 0x47, NULL, NULL, NULL);
    SetPsTextures(pCtx, 0, 3, textures);
    float clearColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    if (UnkR_TargetSet(71).m_count) {
        uint8_t clearFlag = g_181a770[0x74c];
        for (uint32_t i = 0; i < UnkR_TargetSet(71).m_count; i++)
            ClearRenderSurface(pCtx, UnkR_TargetSet(71).m_targets[i]->m_20, clearColor, clearFlag, i);
    }
    sub_0b90ca0(g_1a79368, pCtx, &pSsr->m_pass[0], 0, 0);
    sub_0abeb80(g_17a1290, pCtx, 0x47, 0, 0, 1);

    textures[0] = UnkR_TargetSet(46).m_targets[1]->m_08;
    textures[1] = UnkR_TargetSet(0).m_targets[8]->m_20;
    sub_0abd6e0(g_17a1290, pCtx, 0x48, NULL, NULL, NULL);
    SetPsTextures(pCtx, 0, 2, textures);
    sub_0b90ca0(g_1a79368, pCtx, &pSsr->m_pass[3], 0, 0);
    SsrUnbindTargetSet(pCtx, 71);
    SsrUnbindTargetSet(pCtx, 72);

    textures[0] = UnkR_TargetSet(71).m_targets[0]->m_08;
    textures[1] = UnkR_TargetSet(72).m_targets[0]->m_08;
    sub_0abd6e0(g_17a1290, pCtx, 0x49, NULL, NULL, NULL);
    SetPsTextures(pCtx, 0, 2, textures);
    sub_0b90ca0(g_1a79368, pCtx, &pSsr->m_pass[4], 0, 0);
    SsrUnbindTargetSet(pCtx, 73);

    textures[0] = UnkR_TargetSet(73).m_targets[0]->m_08;
    textures[1] = UnkR_TargetSet(72).m_targets[0]->m_08;
    sub_0abd6e0(g_17a1290, pCtx, 0x4a, NULL, NULL, NULL);
    SetPsTextures(pCtx, 0, 2, textures);
    sub_0b90ca0(g_1a79368, pCtx, &pSsr->m_pass[5], 0, 0);
    SsrUnbindTargetSet(pCtx, 74);

    textures[0] = UnkR_TargetSet(71).m_targets[0]->m_08;
    textures[1] = UnkR_TargetSet(74).m_targets[0]->m_08;
    textures[2] = UnkR_TargetSet(70).m_targets[0]->m_08;
    textures[3] = UnkR_TargetSet(46).m_targets[0]->m_08;
    textures[4] = UnkR_TargetSet(46).m_targets[1]->m_08;
    textures[5] = UnkR_TargetSet(46).m_targets[2]->m_08;
    textures[6] = UnkR_TargetSet(0).m_targets[8]->m_20;
    textures[7] = *(void**)(g_1961b80 + 8);
    textures[8] = UnkR_TargetSet(12).m_targets[0]->m_08;
    sub_0abd6e0(g_17a1290, pCtx, 7, NULL, NULL, NULL);
    SetPsTextures(pCtx, 0, 9, textures);
    sub_0b4b840(pCtx, g_179fb98.m_130[3], blendFactor, 0, 0xff);
    sub_0b90ca0(g_1a79368, pCtx, &pSsr->m_pass[1], 0, 0);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], blendFactor, 0, 0xff);
    SetPsTextures(pCtx, 0, 9, nullTextures);
    if (g_181db24[0xf])
        sub_0abdd50(g_17a1290, pCtx, 0x46, 0, 0);
}
