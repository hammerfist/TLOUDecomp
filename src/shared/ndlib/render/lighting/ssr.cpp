// shared/src/ndlib/render/lighting/ssr.cpp (TU 1302, 0xb10e40..0xb1241e, 7 functions;
// 5 reconstructed here).  Reconstruction by o55-rnd-3.  Path from the assert strings of
// UpdateConstBuffer (unique-cpp-path-string).
//
// Screen-space reflections: shader / constant-buffer set-up of the SSR object g_1959cb0
// (sub_0b11020, six vertex/pixel shader pairs looked up by name id), its release
// (sub_0b11770) and the 'Screen Space Reflections' debug menu over the tuning values in
// g_1a88070 (sub_0b11180).
//
// Not reconstructed in this batch (claims released): UpdateConstBuffer (0xb11780, 1800 bytes)
// and sub_0b11e90 (1422 bytes).  Both need the render-target block g_17a1290 and the ndgi
// constant-allocator / pixel-shader binding declarations, which live in unk/ndlib-fx.h; that
// header declares g_179fb98 incompatibly with unk/render.h, so they cannot be used together.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"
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

// @func 0x00b11020
// pDevice is passed by the caller (0xa86de3) and never read.  Memory type 0xf, 0x140 bytes,
// 2, no initial data.  Every pass uses vertex shader 0x566b0a3.
void sub_0b11020(Unk_Ssr* pSsr, void* pDevice)
{
    uint32_t memType = 0xf;
    pSsr->m_cb = sub_0b49490(sub_0b3a610(), &memType, 0x140, 2, NULL);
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
