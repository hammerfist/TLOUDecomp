// Reconstruction of TU 1232 (0xa98050..0xa98361, 4 functions) by render-44.
// No source-path string: the TU has no strings besides the two per-TU helper copies.  It sits
// between TU 1231 (ndlib/render/render-mgr.cpp) and TU 1233 (ndlib/render/ingame-shaders.cpp);
// tu_modules.csv labels it ndlib/render by neighbour interpolation, so the file lives in
// src/unsorted/.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/camera.h"     // g_181a770
#include "unk/render.h"
#include "unk/ndlib-fx.h"   // sub_0b90ea0

// @func 0x00a98050 sym=_ZL11sub_0a98050PcmPKcz
// @func 0x00a98110 sym=_ZL11sub_0a98110PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a98050, sub_0a98110)

// @func 0x00a98230
// [V] When g_181a770[0x1fc] is set: target set 0x7b, the texture at g_17a1290 +0x168 in slots 0
// and 1, samplers g_179fb98 m_000[2] / m_000[0], depth-stencil m_1a0[0], rasterizer m_108[0],
// blend m_130[7], full-screen pass 0x64, then sub_0abdcb0(.., 1, false).  p is not read.
void sub_0a98230(uint8_t* p, Unk_GfxContext* pCtx)
{
    (void)p;
    if (!g_181a770[0x1fc])
        return;

    sub_0abd6e0(g_17a1290, pCtx, 0x7b, 0, 0, false);
    void* samplers[2] = { NULL, NULL };
    void* tex[2] = { NULL, NULL };
    void* pTex = *(void* const*)(g_17a1290 + 0x168);
    tex[0] = pTex;
    tex[1] = pTex;
    samplers[0] = g_179fb98.m_000[2];
    samplers[1] = g_179fb98.m_000[0];
    SetPsTextures(pCtx, 0, 2, tex);
    SetPsSamplers(pCtx, 0, 2, samplers);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0b90ea0(g_1a79368, pCtx, 0x64, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    sub_0abdcb0((Unk_RenderTargetMgr*)g_17a1290, pCtx, 1, false);
}

// @func 0x00a98360
// [V] Bare `ret`; called with g_178c78c by 0xba3ce0, 0xba3e20 and 0xba3fb0.
void sub_0a98360(void* p)
{
    (void)p;
}
