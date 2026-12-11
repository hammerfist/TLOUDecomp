// Reconstruction of TU 1241 (0xaae110..0xaae4f4, 16 functions): the per-screen post blocks and
// their post-process LUT objects, a viewport helper and empty window-aspect hooks.
// Reconstruction by render-45.
//
// Path UNRESOLVED: no path string (only the per-TU helper pair's assert format).
// db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation, medium).  The file name
// stays tu_1241.cpp (src/unsorted/AGENTS.md).
//
// Render evidence [V]:
//   * render-mgr.cpp calls sub_0aae360, which creates the identity LUTs of the three Unk_PostLut
//     objects (post-lut.cpp) at 0x179f510.
//   * GameFramePreRenderUpdate passes sub_0aae490()'s block to sub_0aae4a0, which forwards it to
//     the LUT update sub_0b209c0.
//   * nd-hud.cpp tail-calls the empty hooks sub_0aae320 / 330 / 340, and common-drawscript.cpp
//     calls sub_0aae310.
//
// Data: g_179e7f0 is three 0x460-byte blocks.  Their only field touched here is +0x2f8, a pointer
// to the block's Unk_PostLut, set by sub_0aae360 [V 0xaae38b, 0xaae39e, 0xaae3b1].  The three
// LUT objects follow at 0x179f510 (0x40 bytes each, up to g_179f5d0).
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/startup.h"   // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/render.h"    // Unk_PostLut, sub_0b1f970, sub_0b209c0, sub_0aae3xx declarations
#include "unk/nd-tu-statics.h"

uint8_t     g_179e7f0[3 * 0x460];   // 0x179e7f0 per-screen post blocks [V size from the layout]
Unk_PostLut g_179f510[3];           // 0x179f510

static inline Unk_PostLut*& PostBlock_Lut(uint8_t* pBlock)
{
    return *(Unk_PostLut**)(pBlock + 0x2f8);
}

// @func 0x00aae110 sym=_ZL11sub_0aae110PcmPKcz
// @func 0x00aae1d0 sym=_ZL11sub_0aae1d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aae110, sub_0aae1d0)

// @func 0x00aae2f0
// Empty; no callers [V].
void sub_0aae2f0()
{
}

// @func 0x00aae300
// Empty; no callers [V].
void sub_0aae300()
{
}

// @func 0x00aae310
// Empty.  It is called by common-drawscript.cpp, including BuildHudContext, with g_177f750 +0x20
// in rdi [V 0xdf95].
void sub_0aae310(void* p)
{
}

// @func 0x00aae320
// Empty window-aspect hook (nd-hud.cpp SetDisplayWindowAspect) [V].
void sub_0aae320(void* p, __m128 v, float f)
{
}

// @func 0x00aae330
// Empty window-aspect hook (nd-hud.cpp SetDisplayWindowAspect) [V].
void sub_0aae330(void* p, bool a, uint32_t b, uint32_t c, float f)
{
}

// @func 0x00aae340
// Empty window-aspect hook (nd-hud.cpp SetBlankWindowAspect) [V].
void sub_0aae340(void* p, bool a, uint32_t b, uint32_t c)
{
}

// @func 0x00aae350
// Empty; no callers [V].
void sub_0aae350()
{
}

// @func 0x00aae360
// Called by render-mgr.cpp.  In allocator context 5, links each post block to its LUT object and
// builds the LUT's identity view [V].
void sub_0aae360(void)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 5;
    PushAllocator(&ctx, "", 0, "");
    PostBlock_Lut(g_179e7f0 + 0 * 0x460) = &g_179f510[0];
    sub_0b1f970(&g_179f510[0]);
    PostBlock_Lut(g_179e7f0 + 1 * 0x460) = &g_179f510[1];
    sub_0b1f970(&g_179f510[1]);
    PostBlock_Lut(g_179e7f0 + 2 * 0x460) = &g_179f510[2];
    sub_0b1f970(&g_179f510[2]);
    PopAllocator();
}

// @func 0x00aae3d0
// Rebuilds the identity LUT of one post block.  No callers [V].
void sub_0aae3d0(uint8_t* pBlock)
{
    sub_0b1f970(PostBlock_Lut(pBlock));
}

// @func 0x00aae3e0
// Viewport transform from integer extents; no callers.  All the arithmetic below is [V];
// the argument names are not (roles UNRESOLVED).
//   span = b - a;  q = span / c;  off = (span - q * c) / 2  (half the remainder);
//   x0 = off / w;  x1 = (off + d) / w;  y0 = q / h;  y1 = (e + q) / h;
//   result = ((x1 - x0) / 2, (x0 + x1) / 2, (y0 - y1) / 2, (y0 + y1) / 2).
Unk_Vec4 sub_0aae3e0(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t w, uint32_t h)
{
    uint32_t span = b - a;
    uint32_t q = span / c;
    uint32_t off = (span - c * q) >> 1;
    uint32_t y1i = e + q;
    float x0 = (float)off / (float)w;
    float x1 = (float)(off + d) / (float)w;
    float y0 = (float)q / (float)h;
    float y1 = (float)y1i / (float)h;
    return Unk_Vec4(_mm_setr_ps((x1 - x0) * 0.5f, (x0 + x1) * 0.5f, (y0 - y1) * 0.5f, (y0 + y1) * 0.5f));
}

// @func 0x00aae480
// Empty; no callers [V].
void sub_0aae480()
{
}

// @func 0x00aae490
// Returns the first post block.  The callers pass 0 in edi, which is never read [V 0x5a0a, 0xa87269].
uint8_t* sub_0aae490(void)
{
    return g_179e7f0;
}

// @func 0x00aae4a0
// Updates the block's LUT from the render settings (GameFramePreRenderUpdate passes 0x1a85e50) [V].
void sub_0aae4a0(uint8_t* pBlock, const void* pSettings)
{
    sub_0b209c0(PostBlock_Lut(pBlock), pSettings);
}

// @func 0x00aae4b0 sym=_GLOBAL__sub_I_tu_1241.cpp
// Static initialiser [V].  It clears every field of the three LUT objects except m_blend and
// m_14; this is probably an inlined constructor, applied to each object.
// UNMAPPED in our build: modern clang folds these all-zero stores into .bss, so no initialiser
// function is emitted (as noted in tu_1262.cpp and tu_1351.cpp).
static struct Unk_Init1241
{
    Unk_Init1241()
    {
        for (int i = 0; i < 3; ++i) {
            g_179f510[i].m_lutA = NULL;
            g_179f510[i].m_lutB = NULL;
            g_179f510[i].m_current = NULL;
            g_179f510[i].m_blendedView = NULL;
            g_179f510[i].m_blendedUav = NULL;
            g_179f510[i].m_defaultView = NULL;
            g_179f510[i].m_cbAlloc = NULL;
        }
    }
} s_init1241;
