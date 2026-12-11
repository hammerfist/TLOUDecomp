// render-target-mgr.cpp
// Original path: shared/src/ndlib/render/render-target-mgr.cpp (TU 1253)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/
//   render-target-mgr.cpp' in the CreateTexture asserts; the profiling names
//   'BindRenderTarget %s [%d]', 'BindRenderTargetArray %s [%d]', 'BindRenderTargetWithRwBuffers %s [%d]'.
// Address range 0x0abbf80 - 0x0ac06ea, 46 functions; all reconstructed here.
// Reconstructed by render-1 and render-30.
//
// The render-target manager g_17a1290 ('g_renderTargetMgr' [N], Unk_RenderTargetMgr in
// unk/render.h): 182 colour targets (0x58 bytes), 26 depth targets (0x60 bytes) and 159 target
// sets (up to 8 colour targets and one depth target).  Each target keeps per slice/mip arrays of
// views, surfaces and UAVs indexed slice * numMips + mip (or mip alone for a "whole array"
// target).  Binding a set (sub_0abd6e0 and variants) sets the surfaces and a full-target
// viewport.  The small passes below bind set 0x7d and draw a full-screen quad.
//
// Added by render-30: sub_0abe250, sub_0abe480, sub_0abe6f0, sub_0abe910 (depth-target compute
// passes, graphics and compute context variants), sub_0abf090 (fixed-size frame targets and
// sizes m_7a44..m_7a58), sub_0abf690 (the set table) and sub_0ac0590 (static initialiser).

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // PushAllocator, PopAllocator
#include "unk/corelib-memory.h"   // operator new[] (context), sub_0c7cfe0, sub_0c7e290, sub_0c81070
#include "unk/level.h"            // g_181a770
#include "unk/ndlib-io.h"         // g_179f820
#include "unk/particle-ngen.h"    // sub_0007af0
#include "unk/render.h"
#include "unk/ndlib-fx.h"         // g_17a1290, g_1a75f30, g_1a79368, sub_0b90ea0, sub_0b309c0, sub_0b436b0, sub_0b437d0
#include "unk/gnmx.h"             // sub_0e08d30, sub_0de1c30 (render-30)

#define RTM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/render-target-mgr.cpp"

static const int32_t kNumBufferTypes = 2;   // 'kNumBufferTypes' [N]

static_assert(sizeof(Unk_RtColorTarget) == 0x58, "Unk_RtColorTarget size");
static_assert(sizeof(Unk_RtDepthTarget) == 0x60, "Unk_RtDepthTarget size");
static_assert(sizeof(Unk_RtSet) == 0x50, "Unk_RtSet size");
static_assert(offsetof(Unk_RenderTargetMgr, m_depths) == 0x3e90, "m_depths");
static_assert(offsetof(Unk_RenderTargetMgr, m_sets) == 0x4850, "m_sets");
static_assert(offsetof(Unk_RenderTargetMgr, m_7a00) == 0x7a00, "m_7a00");
static_assert(offsetof(Unk_RenderTargetMgr, m_7a5c) == 0x7a5c, "m_7a5c");

static inline Unk_RenderTargetMgr* Rtm_Mgr()
{
    return (Unk_RenderTargetMgr*)g_17a1290;
}

// Allocation context for a target's arrays: 0x34 for texture kind 5, else 0x2e.
static inline uint32_t Rtm_ArrayContext(void* const* ppTex)
{
    return (sub_0b3fa80(ppTex)->m_08 & 0xffff0000) == 0x50000 ? 0x34 : 0x2e;
}

static inline uint32_t Rtm_ColorIndex(const Unk_RtColorTarget* t, uint32_t slice, uint32_t mip)
{
    return (t->m_wholeArray ? 0 : t->m_numMips * slice) + mip;
}

static inline uint32_t Rtm_DepthIndex(const Unk_RtDepthTarget* t, uint32_t slice, uint32_t mip)
{
    return (t->m_wholeArray ? 0 : t->m_numMips * slice) + mip;
}

// Viewport of a bound set at a mip: the depth target's size, else the first colour target's.
static inline void Rtm_SetViewport(Unk_GfxContext* pCtx, const Unk_RtSet* s, uint32_t mip)
{
    float w;
    uint32_t h;
    if (const Unk_RtDepthTarget* d = s->m_depth) {
        const uint32_t dw = (uint32_t)d->m_width >> mip;
        w = dw ? (float)(uint16_t)dw : 1.0f;
        h = d->m_height;
    } else {
        const Unk_RtColorTarget* c = s->m_targets[0];
        const uint32_t cw = (uint32_t)c->m_width >> mip;
        w = cw ? (float)(uint16_t)cw : 1.0f;
        h = c->m_height;
    }
    h >>= mip;
    sub_0b30060(pCtx, 0.0f, 0.0f, w, (float)(uint16_t)(h ? h : 1), 0.0f, 1.0f);
}

// Release an array allocated with a context (the NDI delete sequence of the original).
static inline void Rtm_FreeArray(void**& arr, Unk_AllocContext ctx)
{
    if (arr) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext c = ctx;
        sub_0c7e290(&c);
        if (arr)
            sub_0c81070(arr);
        arr = NULL;
    }
}

// The full-screen state shared by the small passes below.
static inline void Rtm_SetFullscreenState(Unk_GfxContext* pCtx)
{
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
}


// @func 0x00abbf80 sym=_ZL11sub_0abbf80PcmPKcz
// @func 0x00abc040 sym=_ZL11sub_0abc040PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0abbf80, sub_0abc040)

// ---------------------------------------------------------------------------
// Colour targets
// ---------------------------------------------------------------------------

// @func 0x00abc160
// Create the view and the per slice/mip views.
void sub_0abc160(Unk_RtColorTarget* t, Unk_GfxDevice* pDevice, uint32_t a)
{
    const Unk_AllocContext ctx = { Rtm_ArrayContext(&t->m_texture) };
    t->m_view = NULL;
    if (!t->m_views) {
        t->m_views = new (&ctx) void*[(uint64_t)t->m_numMips * t->m_numSlices]();
        t->m_viewsCtx = ctx;
    }
    sub_0b40af0(&t->m_view, pDevice, t->m_texture, a, 0);
    for (int32_t slice = 0; slice < t->m_numSlices; ++slice)
        for (int32_t mip = 0; mip < t->m_numMips; ++mip)
            sub_0b40c20(&t->m_views[t->m_numMips * slice + mip], pDevice, t->m_texture, a, slice, mip, 0);
}

// @func 0x00abc2a0
// Create the UAV and the per slice/mip UAVs.
void sub_0abc2a0(Unk_RtColorTarget* t, Unk_GfxDevice* pDevice, uint32_t a)
{
    const Unk_AllocContext ctx = { Rtm_ArrayContext(&t->m_texture) };
    t->m_uav = NULL;
    if (!t->m_uavs) {
        t->m_uavs = new (&ctx) void*[(uint64_t)t->m_numMips * t->m_numSlices]();
        t->m_uavsCtx = ctx;
    }
    sub_0b419a0(&t->m_uav, pDevice, t->m_texture, a);
    for (int32_t slice = 0; slice < t->m_numSlices; ++slice)
        for (int32_t mip = 0; mip < t->m_numMips; ++mip)
            sub_0b41a50(&t->m_uavs[t->m_numMips * slice + mip], pDevice, t->m_texture, a, slice, mip);
}

// @func 0x00abc3e0
// Set the slice/mip counts (0 means 1) and allocate the surface array.
void sub_0abc3e0(Unk_RtColorTarget* t, const Unk_AllocContext* pCtx, uint32_t numSlices, uint32_t numMips)
{
    t->m_numSlices = numSlices ? (uint16_t)numSlices : 1;
    t->m_numMips = numMips ? (uint16_t)numMips : 1;
    if (!t->m_surfaces) {
        t->m_surfaces = new (pCtx) void*[(uint64_t)t->m_numMips * t->m_numSlices]();
        t->m_surfacesCtx = *pCtx;
    }
}

// @func 0x00abc470
// Release the texture, surfaces, views and UAVs (the arrays stay).
void sub_0abc470(Unk_RtColorTarget* t)
{
    t->m_created = false;
    sub_0b3fbf0(&t->m_texture);
    if (t->m_surfaces) {
        for (uint32_t i = 0; i < (uint32_t)t->m_numSlices * t->m_numMips; ++i) {
            sub_0b42bb0(&t->m_surfaces[i]);
            t->m_surfaces[i] = NULL;
        }
    }
    sub_0b41620(&t->m_view);
    if (t->m_views) {
        for (uint32_t i = 0; i < (uint32_t)t->m_numSlices * t->m_numMips; ++i) {
            sub_0b41620(&t->m_views[i]);
            t->m_views[i] = NULL;
        }
    }
    sub_0b421e0(&t->m_uav);
    if (t->m_uavs) {
        for (uint32_t i = 0; i < (uint32_t)t->m_numSlices * t->m_numMips; ++i) {
            sub_0b421e0(&t->m_uavs[i]);
            t->m_uavs[i] = NULL;
        }
    }
}

// @func 0x00abc590
// Release everything and free the arrays.
void sub_0abc590(Unk_RtColorTarget* t)
{
    sub_0abc470(t);
    Rtm_FreeArray(t->m_surfaces, t->m_surfacesCtx);
    Rtm_FreeArray(t->m_uavs, t->m_uavsCtx);
    Rtm_FreeArray(t->m_views, t->m_viewsCtx);
}

// @func 0x00abc660
void sub_0abc660(Unk_RtColorTarget* t)
{
    sub_0abc590(t);
    memset(t, 0, sizeof(*t));
}

// ---------------------------------------------------------------------------
// Depth targets
// ---------------------------------------------------------------------------

// @func 0x00abc690
// View of the depth (usage 0, also the per slice/mip views) or of the stencil (usage 1).
// Original behaviour kept: the slot is cleared before the usage is validated.
void CreateTexture(Unk_RtDepthTarget* t, Unk_GfxDevice* pDevice, int32_t bufferUsage, uint32_t a)
{
    RECON_ASSERT(bufferUsage < kNumBufferTypes, "bufferUsage < kNumBufferTypes", RTM_FILE, "CreateTexture", 0x77);
    const Unk_AllocContext ctx = { Rtm_ArrayContext(&t->m_texture) };
    t->m_views[(uint32_t)bufferUsage] = NULL;
    if (bufferUsage == 1) {
        sub_0b40af0(&t->m_views[1], pDevice, t->m_stencil, a, 1);
    } else if (bufferUsage == 0) {
        sub_0b40af0(&t->m_views[0], pDevice, t->m_texture, a, 0);
        if (!t->m_depthViews) {
            t->m_depthViews = new (&ctx) void*[(uint64_t)t->m_numMips * t->m_numSlices]();
            t->m_depthViewsCtx = ctx;
        }
        for (int32_t slice = 0; slice < t->m_numSlices; ++slice)
            for (int32_t mip = 0; mip < t->m_numMips; ++mip)
                sub_0b40c20(&t->m_depthViews[t->m_numMips * slice + mip], pDevice, t->m_texture, a, slice, mip, 0);
    } else {
        RECON_ASSERTF(false, NULL, RTM_FILE, "CreateTexture", 0x94, "Invalid BufferUsage type %d!", bufferUsage);
    }
}

// @func 0x00abc8a0
void sub_0abc8a0(Unk_RtDepthTarget* t, Unk_GfxDevice* pDevice, uint32_t a)
{
    sub_0b3fa80(&t->m_texture);   // result unused in the original
    sub_0b419a0(&t->m_uav, pDevice, t->m_texture, a);
}

// @func 0x00abc8e0
void sub_0abc8e0(Unk_RtDepthTarget* t, const Unk_AllocContext* pCtx, uint32_t numSlices, uint32_t numMips)
{
    t->m_numSlices = numSlices ? (uint16_t)numSlices : 1;
    t->m_numMips = numMips ? (uint16_t)numMips : 1;
    if (!t->m_surfaces) {
        t->m_surfaces = new (pCtx) void*[(uint64_t)t->m_numMips * t->m_numSlices]();
        t->m_surfacesCtx = *pCtx;
    }
}

// @func 0x00abc970
// Release surfaces, views and the UAV; the textures too unless borrowed.
void sub_0abc970(Unk_RtDepthTarget* t, bool releaseTextures)
{
    t->m_created = false;
    if (releaseTextures && !t->m_aliased) {
        if (t->m_texture == t->m_stencil)
            t->m_stencil = NULL;
        sub_0b3fbf0(&t->m_texture);
        sub_0b3fbf0(&t->m_stencil);
    }
    if (t->m_surfaces) {
        for (uint32_t i = 0; i < (uint32_t)t->m_numSlices * t->m_numMips; ++i) {
            sub_0b43050(&t->m_surfaces[i]);
            t->m_surfaces[i] = NULL;
        }
    }
    sub_0b41620(&t->m_views[0]);
    sub_0b41620(&t->m_views[1]);
    if (t->m_depthViews) {
        for (uint32_t i = 0; i < (uint32_t)t->m_numSlices * t->m_numMips; ++i) {
            sub_0b41620(&t->m_depthViews[i]);
            t->m_depthViews[i] = NULL;
        }
    }
    sub_0b421e0(&t->m_uav);
}

// @func 0x00abca80
void sub_0abca80(Unk_RtDepthTarget* t)
{
    sub_0abc970(t, true);
    Rtm_FreeArray(t->m_surfaces, t->m_surfacesCtx);
    Rtm_FreeArray(t->m_depthViews, t->m_depthViewsCtx);
}

// @func 0x00abcb20
// Full-screen pass on one depth surface between sub_0b31230 / sub_0b312a0 (shader 0x66).
void sub_0abcb20(Unk_RtDepthTarget* t, Unk_GfxContext* pCtx, uint32_t slice, uint32_t mip)
{
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b31230(pCtx, &t->m_surfaces[Rtm_DepthIndex(t, slice, mip)]);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0b90ea0(g_1a79368, pCtx, 0x66, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    sub_0b312a0(pCtx, &t->m_surfaces[Rtm_DepthIndex(t, slice, mip)]);
}

// @func 0x00abcc10
void sub_0abcc10(Unk_RtDepthTarget* t)
{
    sub_0abca80(t);
    memset(t, 0, sizeof(*t));
}

// ---------------------------------------------------------------------------
// Creation
// ---------------------------------------------------------------------------

// Two descriptor words for sub_0b3fae0 [V 0xabcd98..0xabce52].
static inline void Rtm_PackDesc(uint64_t desc[2], uint32_t width, uint32_t height, uint32_t numMips,
                                uint32_t numSlices, uint32_t a20, uint32_t a30, uint32_t a38, uint32_t a40,
                                uint32_t type, uint32_t a50)
{
    const uint64_t mips = numMips ? (uint64_t)(numMips & 0xff) << 32 : 1ull << 32;
    const uint64_t slices = numSlices ? (uint64_t)(numSlices & 0xff) << 40 : 1ull << 40;
    desc[0] = (uint16_t)width | (uint32_t)(height << 16) | mips | slices | ((uint64_t)a20 << 48);
    desc[1] = ((uint64_t)(a40 & 0xffff) << 32) | (a30 & 0xff) | ((uint64_t)(a38 & 0xff) << 8) |
              (uint32_t)(type << 16) | ((uint64_t)a50 << 48);
}

// @func 0x00abcc40
// (Re)create colour target `index`: texture, then one surface per mip (whole array) or per
// slice and mip.  Returns sub_0b3df60 of the texture.
uint32_t sub_0abcc40(Unk_RenderTargetMgr* self, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t index,
                     uint32_t width, uint32_t height, uint32_t numMips, uint32_t numSlices, uint32_t a20,
                     uint32_t format, uint32_t a30, uint32_t a38, uint32_t a40, uint32_t type, uint32_t a50,
                     bool wholeArray)
{
    Unk_RtColorTarget* t = &self->m_colors[index];
    const Unk_AllocContext arrayCtx = { type == 5 ? 0x34u : 0x2eu };
    if (type == 5)
        sub_0abc660(t);
    sub_0abc590(t);
    t->m_created = true;
    t->m_numSlices = numSlices ? (uint16_t)numSlices : 1;
    t->m_numMips = numMips ? (uint16_t)numMips : 1;
    if (!t->m_surfaces) {
        t->m_surfaces = new (&arrayCtx) void*[(uint64_t)t->m_numMips * t->m_numSlices]();
        t->m_surfacesCtx = arrayCtx;
    }
    t->m_width = (uint16_t)width;
    t->m_height = (uint16_t)height;
    t->m_4c = (uint16_t)a30;
    t->m_4e = (uint16_t)a38;
    t->m_wholeArray = wholeArray;

    uint64_t desc[2];
    Rtm_PackDesc(desc, width, height, numMips, numSlices, a20, a30, a38, a40, type, a50);
    Unk_AllocContext texCtx = *pCtx;
    sub_0b3fae0(&t->m_texture, pDevice, &texCtx, desc, NULL, NULL);
    const uint32_t result = sub_0b3df60(&t->m_texture);

    if (wholeArray) {
        for (uint32_t mip = 0; mip < numMips; ++mip) {
            Unk_AllocContext c = *pCtx;
            sub_0b42b60(&t->m_surfaces[mip], pDevice, &c, t->m_texture, format, mip, 0, numSlices);
        }
    } else if (numSlices && numMips) {
        for (uint32_t slice = 0; slice < numSlices; ++slice) {
            for (uint32_t mip = 0; mip < numMips; ++mip) {
                Unk_AllocContext c = *pCtx;
                sub_0b42b60(&t->m_surfaces[Rtm_ColorIndex(t, slice, mip)], pDevice, &c, t->m_texture, format,
                            mip, slice, 1);
            }
        }
    }
    return result;
}

// @func 0x00abcfa0
// (Re)create depth target `index` (depth and stencil textures, then its surfaces).
uint32_t sub_0abcfa0(Unk_RenderTargetMgr* self, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t index,
                     uint32_t width, uint32_t height, uint32_t numMips, uint32_t numSlices, uint32_t a20,
                     uint32_t format, uint32_t a30, uint32_t a38, uint32_t a40, uint32_t type, uint32_t a50,
                     bool wholeArray)
{
    Unk_RtDepthTarget* t = &self->m_depths[index];
    const Unk_AllocContext arrayCtx = { type == 5 ? 0x34u : 0x2eu };
    if (type == 5)
        sub_0abcc10(t);
    sub_0abca80(t);
    t->m_created = true;
    t->m_numSlices = numSlices ? (uint16_t)numSlices : 1;
    t->m_numMips = numMips ? (uint16_t)numMips : 1;
    if (!t->m_surfaces) {
        t->m_surfaces = new (&arrayCtx) void*[(uint64_t)t->m_numMips * t->m_numSlices]();
        t->m_surfacesCtx = arrayCtx;
    }
    t->m_width = (uint16_t)width;
    t->m_height = (uint16_t)height;
    t->m_54 = (uint16_t)a30;
    t->m_56 = (uint16_t)a38;
    t->m_wholeArray = wholeArray;

    uint64_t desc[2];
    Rtm_PackDesc(desc, width, height, numMips, numSlices, a20, a30, a38, a40, type, a50);
    Unk_AllocContext texCtx = *pCtx;
    sub_0b3fae0(&t->m_texture, pDevice, &texCtx, desc, NULL, &t->m_stencil);
    const uint32_t result = sub_0b3df60(&t->m_texture);

    if (wholeArray) {
        for (uint32_t mip = 0; mip < numMips; ++mip) {
            Unk_AllocContext c = *pCtx;
            sub_0b42c70(&t->m_surfaces[mip], pDevice, &c, t->m_texture, &t->m_stencil, format, 0, mip, 0,
                        numSlices, NULL);
        }
    } else if (numSlices && numMips) {
        for (uint32_t slice = 0; slice < numSlices; ++slice) {
            for (uint32_t mip = 0; mip < numMips; ++mip) {
                Unk_AllocContext c = *pCtx;
                sub_0b42c70(&t->m_surfaces[Rtm_DepthIndex(t, slice, mip)], pDevice, &c, t->m_texture,
                            &t->m_stencil, format, 0, mip, slice, 1, NULL);
            }
        }
    }
    return result;
}

// @func 0x00abd350
// Make depth target dstIndex an alias of srcIndex: same textures (not owned), its own surfaces
// created from the source's.
void sub_0abd350(Unk_RenderTargetMgr* self, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx,
                 uint32_t dstIndex, uint32_t srcIndex, uint32_t format, uint32_t a6)
{
    Unk_RtDepthTarget* src = &self->m_depths[srcIndex];
    const Unk_AllocContext arrayCtx = { Rtm_ArrayContext(&src->m_texture) };
    Unk_RtDepthTarget* dst = &self->m_depths[dstIndex];
    if ((sub_0b3fa80(&src->m_texture)->m_08 & 0xffff0000) == 0x50000)
        sub_0abcc10(dst);
    sub_0abca80(dst);
    dst->m_created = true;
    dst->m_numSlices = src->m_numSlices ? src->m_numSlices : 1;
    dst->m_numMips = src->m_numMips ? src->m_numMips : 1;
    if (!dst->m_surfaces) {
        dst->m_surfaces = new (&arrayCtx) void*[(uint64_t)dst->m_numMips * dst->m_numSlices]();
        dst->m_surfacesCtx = arrayCtx;
    }
    dst->m_texture = src->m_texture;
    dst->m_stencil = src->m_stencil;
    dst->m_aliased = true;
    dst->m_width = sub_0b3fa80(&src->m_texture)->m_width;
    dst->m_height = sub_0b3fa80(&src->m_texture)->m_height;
    const uint8_t b8 = (uint8_t)sub_0b3fa80(&src->m_texture)->m_08;
    const uint64_t q8 = sub_0b3fa80(&src->m_texture)->m_08;
    dst->m_54 = b8;
    dst->m_56 = (uint8_t)(q8 >> 8);

    for (uint32_t slice = 0; slice < src->m_numSlices; ++slice) {
        for (uint32_t mip = 0; mip < src->m_numMips; ++mip) {
            void* const* pSrc = &src->m_surfaces[Rtm_DepthIndex(src, slice, mip)];
            Unk_AllocContext c = *pCtx;
            sub_0b42c70(&dst->m_surfaces[Rtm_DepthIndex(dst, slice, mip)], pDevice, &c, dst->m_texture,
                        &dst->m_stencil, format, a6, mip, slice, 1, pSrc);
        }
    }
}

// ---------------------------------------------------------------------------
// Binding
// ---------------------------------------------------------------------------

// @func 0x00abd6a0
// Unbind `count` render targets.
void sub_0abd6a0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t count)
{
    (void)self;
    void* nulls[8] = {};
    sub_0b2f840(pCtx, count, nulls, NULL, -1);
}

// @func 0x00abd6e0
// BindRenderTarget: bind set `set` at a slice and mip, with its viewport.  Without a depth
// target, useDefaultDepth binds m_7a20.
void sub_0abd6e0(uint8_t* pTargets, Unk_GfxContext* pCtx, uint32_t set, uint32_t slice, uint32_t mip,
                 bool useDefaultDepth)
{
    Unk_RenderTargetMgr* self = (Unk_RenderTargetMgr*)pTargets;
    char name[0x40];
    sub_0007af0(name, "BindRenderTarget %s [%d]", "", set);   // profiling name, unused

    const Unk_RtSet* s = &self->m_sets[set];
    const uint32_t count = s->m_count;
    bool singleArray = false;
    void* const* surfaces[8];
    if (count) {
        if (count == 1)
            singleArray = s->m_targets[0]->m_wholeArray;
        for (uint32_t i = 0; i < count; ++i) {
            const Unk_RtColorTarget* t = s->m_targets[i];
            surfaces[i] = t ? &t->m_surfaces[Rtm_ColorIndex(t, slice, mip)] : NULL;
        }
    }

    int32_t arraySlice;
    void* const* pDepth;
    if (const Unk_RtDepthTarget* d = s->m_depth) {
        arraySlice = -1;
        if (d->m_wholeArray)
            arraySlice = d->m_numSlices > slice ? (int32_t)slice : -1;
        if (singleArray)
            arraySlice = (int32_t)slice;
        pDepth = &d->m_surfaces[Rtm_DepthIndex(d, slice, mip)];
    } else {
        arraySlice = singleArray ? (int32_t)slice : -1;
        pDepth = useDefaultDepth ? self->m_7a20 : NULL;
    }
    sub_0b2f840(pCtx, count, count ? (void* const*)surfaces : NULL, pDepth, arraySlice);
    Rtm_SetViewport(pCtx, s, mip);
}

// @func 0x00abd910
const char* sub_0abd910(const Unk_RenderTargetMgr* self)
{
    (void)self;
    return "";
}

// @func 0x00abd920
// BindRenderTargetArray: every slice of every colour target of the set at one mip.
void sub_0abd920(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t set, uint32_t mip)
{
    char name[0x40];
    sub_0007af0(name, "BindRenderTargetArray %s [%d]", "", set);   // profiling name, unused

    const Unk_RtSet* s = &self->m_sets[set];
    const uint32_t count = s->m_count;
    uint32_t total = 0;
    void* const* surfaces[8];
    void* const* const* pSurfaces = NULL;
    if (count) {
        for (uint32_t i = 0; i < count; ++i) {
            const Unk_RtColorTarget* t = s->m_targets[i];
            const int32_t n = t->m_numSlices;
            for (int32_t j = 0; j < n; ++j)
                surfaces[total + j] = &t->m_surfaces[Rtm_ColorIndex(t, j, mip)];
            total += n;
        }
        pSurfaces = count ? surfaces : NULL;
    }
    const Unk_RtDepthTarget* d = s->m_depth;
    sub_0b2f840(pCtx, total, (void* const*)pSurfaces, d ? &d->m_surfaces[mip] : NULL, -1);
    Rtm_SetViewport(pCtx, s, mip);
}

// @func 0x00abdad0
// BindRenderTargetWithRwBuffers.
void sub_0abdad0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t set, uint32_t a, uint32_t b,
                 void* p6, void* p7, uint32_t slice, uint32_t mip)
{
    char name[0x40];
    sub_0007af0(name, "BindRenderTargetWithRwBuffers %s [%d]", "", set);   // profiling name, unused

    const Unk_RtSet* s = &self->m_sets[set];
    uint32_t count = 0;
    void* const* surfaces[8];
    if (const uint32_t n = s->m_count) {
        for (uint32_t i = 0; i < n; ++i) {
            const Unk_RtColorTarget* t = s->m_targets[i];
            surfaces[i] = &t->m_surfaces[Rtm_ColorIndex(t, slice, mip)];
        }
        count = n;
    }
    const Unk_RtDepthTarget* d = s->m_depth;
    sub_0b2fdf0(pCtx, count, count ? (void* const*)surfaces : NULL,
                d ? &d->m_surfaces[Rtm_DepthIndex(d, slice, mip)] : NULL, a, b, p6, p7);
    Rtm_SetViewport(pCtx, s, mip);
}

// @func 0x00abdcb0
// Bind this frame's back buffer (m_7a00, or m_7a08 when `alternate`) with a display-sized viewport.
void sub_0abdcb0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t unused, bool alternate)
{
    (void)unused;
    sub_0b30060(pCtx, 0.0f, 0.0f, (float)g_179f820.field_08, (float)g_179f820.field_0c, 0.0f, 1.0f);
    const uint32_t frame = sub_0b3a620();
    void** buffers = alternate ? self->m_7a08 : self->m_7a00;
    void* const* surface = &buffers[frame];
    sub_0b2f840(pCtx, 1, (void* const*)&surface, NULL, -1);
}

// ---------------------------------------------------------------------------
// Full-screen passes (bind set 0x7d, draw a quad)
// ---------------------------------------------------------------------------

// @func 0x00abdd50
// Copy colour target `index` (slice `slice` of an array, shader 0xd; else shader 6 or 0).
void sub_0abdd50(U8* pTargets, Unk_GfxContext* pCtx, U32 set, U32 a, U32 b)
{
    (void)pTargets;
    sub_0abd6e0(g_17a1290, pCtx, 0x7d, 0, 0, false);
    Rtm_SetFullscreenState(pCtx);
    sub_0a869f0(pCtx);
    const Unk_RtColorTarget* t = &Rtm_Mgr()->m_colors[set];
    void* tex = t->m_view;
    SetPsTextures(pCtx, 0, 1, &tex);
    const uint32_t numSlices = t->m_numSlices;
    if (numSlices >= 2) {
        void* alloc = *(void**)(g_1a75f30 + 0x568);
        void* pGpu = NULL;
        float* pCb = (float*)sub_0b436b0(&alloc, 0x10, &pGpu);
        pCb[0] = (float)(int32_t)a;
        pCb[1] = 0.0f;
        pCb[2] = 0.0f;
        pCb[3] = 0.0f;
        sub_0b437d0(&alloc, pCtx, pCb, 0x10);
        void* cb = pGpu;
        SetPsConstantBuffers(pCtx, 2, 1, &cb);
    }
    const uint32_t shader = (uint16_t)numSlices > 1 ? 0xd : ((uint8_t)b ? 6 : 0);
    sub_0b90ea0(g_1a79368, pCtx, shader, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    tex = NULL;
    SetPsTextures(pCtx, 0, 1, &tex);
}

// @func 0x00abdef0
// Draw depth target `depthIndex`'s view `bufferUsage` (shader 0x33).
void sub_0abdef0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t depthIndex, uint32_t bufferUsage)
{
    (void)self;
    sub_0abd6e0(g_17a1290, pCtx, 0x7d, 0, 0, false);
    Rtm_SetFullscreenState(pCtx);
    sub_0a869f0(pCtx);
    void* tex = Rtm_Mgr()->m_depths[depthIndex].m_views[bufferUsage];
    SetPsTextures(pCtx, 0, 1, &tex);
    sub_0b90ea0(g_1a79368, pCtx, 0x33, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    tex = NULL;
    SetPsTextures(pCtx, 0, 1, &tex);
}

// @func 0x00abe000
// Draw colour target `colorIndex` (shader 5).
void sub_0abe000(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t colorIndex)
{
    (void)self;
    sub_0abd6e0(g_17a1290, pCtx, 0x7d, 0, 0, false);
    Rtm_SetFullscreenState(pCtx);
    sub_0a869f0(pCtx);
    void* tex = Rtm_Mgr()->m_colors[colorIndex].m_view;
    SetPsTextures(pCtx, 0, 1, &tex);
    sub_0b90ea0(g_1a79368, pCtx, 5, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    tex = NULL;
    SetPsTextures(pCtx, 0, 1, &tex);
}

// @func 0x00abe100
void sub_0abe100(Unk_RenderTargetMgr* self)
{
    self->m_7a5c = 0;
}

// @func 0x00abe110
// Allocate the back-buffer surface arrays (context 0x2e).
void sub_0abe110(Unk_RenderTargetMgr* self)
{
    Unk_AllocContext ctx = { 0x2e };
    PushAllocator(&ctx, "", 0, "");
    self->m_7a00 = new void*[3]();
    self->m_7a08 = new void*[3]();
    self->m_7a10 = new void*[3]();
    self->m_7a18 = new void*[3]();
    self->m_7a20 = new void*(NULL);
    self->m_7a28 = new void*[3]();
    self->m_7a30 = new void*[3]();
    self->m_7a38 = new void*[3]();
    PopAllocator();
}

// @func 0x00abe240
void sub_0abe240(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    (void)self;
    sub_0abe250(pCtx, a, b);
}

// Descriptor of a depth target's view (`usage` 0 depth, 1 stencil), through a local copy of
// the view word [V 0xabe2ac..0xabe2b8].
static inline Unk_TSharp32 Rtm_DepthViewDesc(uint32_t depthIndex, uint32_t usage)
{
    const uint64_t view = (uint64_t)Rtm_Mgr()->m_depths[depthIndex].m_views[usage];
    return sub_0b43be0(&view);
}

// GPU address word +0x24 of a depth target's first surface (<< 8 by the callers) [V 0xabe422].
static inline uint32_t Rtm_DepthSurfaceWord24(uint32_t depthIndex)
{
    return *(const uint32_t*)((const uint8_t*)Rtm_Mgr()->m_depths[depthIndex].m_surfaces[0] + 0x24);
}

// @func 0x00abe250
// Compute pass (shader g_1a75f30 +0x4c0) over depth target `b` with depth target `a`'s depth
// and stencil views (descriptors 1 and 3 changed by sub_0e08d30(.., 0x6e)), 8x8 groups; then,
// when a's first surface has a +0x24 word, copies that block (sub_0de1c30 size / 4 dwords)
// from a to b [I roles].
void sub_0abe250(Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    Unk_AllocContext ctx = { 0x45 };
    Unk_TSharp32* pDescs = (Unk_TSharp32*)sub_0c81270(0x80, &ctx, 0x40);
    void* pUserData = pDescs;
    pDescs[0] = Rtm_DepthViewDesc(b, 0);
    pDescs[1] = Rtm_DepthViewDesc(a, 0);
    sub_0e08d30(&pDescs[1], 0x6e);
    pDescs[2] = Rtm_DepthViewDesc(b, 1);
    pDescs[3] = Rtm_DepthViewDesc(a, 1);
    sub_0e08d30(&pDescs[3], 0x6e);
    const uint32_t w = Rtm_Mgr()->m_depths[b].m_width;
    const uint32_t h = Rtm_Mgr()->m_depths[b].m_height;
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x4c0));
    sub_0b31ad0(pCtx, (const void*)&pUserData, 8);
    void* pLabel = NULL;
    sub_0b30340(pCtx, w ? (w + 7) >> 3 : 1, h ? (h + 7) >> 3 : 1, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
    const void* pSurfaceA = Rtm_Mgr()->m_depths[a].m_surfaces[0];
    const uint32_t wordA = *(const uint32_t*)((const uint8_t*)pSurfaceA + 0x24);
    if (wordA != 0) {
        const uint64_t addrB = (uint64_t)Rtm_DepthSurfaceWord24(b) << 8;
        sub_0b2ea30(pCtx, (uint64_t)wordA << 8, addrB, sub_0de1c30(pSurfaceA) >> 2, false);
    }
}

// @func 0x00abe470
void sub_0abe470(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    (void)self;
    sub_0abe480(pCtx, a, b);
}

// @func 0x00abe480
// sub_0abe250 on a compute context (the first argument is the compute context [V: SetCsShader
// 0xabe5db]).  sub_0b2c400 also receives r9 = "" (not part of its prototype).
void sub_0abe480(Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    void** ppCompute = (void**)pCtx;
    Unk_AllocContext ctx = { 0x45 };
    Unk_TSharp32* pDescs = (Unk_TSharp32*)sub_0c81270(0x80, &ctx, 0x40);
    void* pUserData = pDescs;
    pDescs[0] = Rtm_DepthViewDesc(b, 0);
    pDescs[1] = Rtm_DepthViewDesc(a, 0);
    sub_0e08d30(&pDescs[1], 0x6e);
    pDescs[2] = Rtm_DepthViewDesc(b, 1);
    pDescs[3] = Rtm_DepthViewDesc(a, 1);
    sub_0e08d30(&pDescs[3], 0x6e);
    const uint32_t w = Rtm_Mgr()->m_depths[b].m_width;
    const uint32_t h = Rtm_Mgr()->m_depths[b].m_height;
    SetCsShader(ppCompute, *(void***)(g_1a75f30 + 0x4c0));
    SetCsSrt(ppCompute, &pUserData, 8);
    uint32_t* pLabel = NULL;
    sub_0b2c400(ppCompute, w ? (w + 7) >> 3 : 1, h ? (h + 7) >> 3 : 1, 1, &pLabel);
    sub_0b2c5f0(ppCompute, pLabel);
    const void* pSurfaceA = Rtm_Mgr()->m_depths[a].m_surfaces[0];
    const uint32_t wordA = *(const uint32_t*)((const uint8_t*)pSurfaceA + 0x24);
    if (wordA != 0) {
        const uint64_t addrB = (uint64_t)Rtm_DepthSurfaceWord24(b) << 8;
        sub_0b2cb30(ppCompute, (uint64_t)wordA << 8, addrB, sub_0de1c30(pSurfaceA) >> 2, false);
    }
}

// @func 0x00abe6b0
void sub_0abe6b0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    (void)self;
    sub_0b30860(pCtx);
    sub_0abe6f0(pCtx, a, b, 0x9d);
    sub_0b30870(pCtx);
}

// Constant block of sub_0abe6f0 / sub_0abe910 (0x60 bytes, alignment 0x40) [V 0xabe72e..0xabe859].
struct Rtm_DepthPassConsts
{
    float        m_invSize[4];  // +0x00 (1 / width, 1 / height, 0, 0)
    Unk_TSharp32 m_10;          // +0x10 depth view of target b
    Unk_TSharp32 m_30;          // +0x30 depth view of target a (changed by sub_0e08d30)
    Unk_SSharp   m_50;          // +0x50 sampler g_179fb98.m_000[2]
};

static inline Rtm_DepthPassConsts* Rtm_DepthPassSetup(uint32_t a, uint32_t b, uint32_t* pW, uint32_t* pH)
{
    Unk_AllocContext ctx = { 0x45 };
    Rtm_DepthPassConsts* p = (Rtm_DepthPassConsts*)sub_0c81270(0x60, &ctx, 0x40);
    uint32_t w = Rtm_Mgr()->m_depths[a].m_width;
    uint32_t h = Rtm_Mgr()->m_depths[a].m_height;
    if (w == 0)
        w = 1;
    if (h == 0)
        h = 1;
    p->m_10 = Rtm_DepthViewDesc(b, 0);
    p->m_30 = Rtm_DepthViewDesc(a, 0);
    sub_0e08d30(&p->m_30, 0x6e);
    void* sampler = g_179fb98.m_000[2];
    p->m_50 = GetSSharp(&sampler);
    p->m_invSize[0] = 1.0f / (float)(int32_t)w;
    p->m_invSize[1] = 1.0f / (float)(int32_t)h;
    p->m_invSize[2] = 0.0f;
    p->m_invSize[3] = 0.0f;
    *pW = w;
    *pH = h;
    return p;
}

// @func 0x00abe6f0
// Compute pass `shader` (index into g_1a75f30) over depth target `a` (size of a, 8x8 groups)
// reading b's and a's depth views and sampler 2; then sub_0b310b0 on a's first surface.
void sub_0abe6f0(Unk_GfxContext* pCtx, uint32_t a, uint32_t b, uint32_t shader)
{
    uint32_t w;
    uint32_t h;
    void* pUserData = Rtm_DepthPassSetup(a, b, &w, &h);
    sub_0b327b0(pCtx, ((void**)g_1a75f30)[shader]);
    sub_0b31ad0(pCtx, (const void*)&pUserData, 8);
    void* pLabel = NULL;
    sub_0b30340(pCtx, (w + 7) >> 3, (h + 7) >> 3, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
    sub_0b310b0(pCtx, (const uint32_t*)Rtm_Mgr()->m_depths[a].m_surfaces[0]);
}

// @func 0x00abe8f0
void sub_0abe8f0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    (void)self;
    sub_0abe910(pCtx, a, b, 0x9d);
}

// @func 0x00abe910
// sub_0abe6f0 on a compute context (r9 = "" passed to sub_0b2c400 as well); ends with
// sub_0b2cca0 on a's first surface.
void sub_0abe910(Unk_GfxContext* pCtx, uint32_t a, uint32_t b, uint32_t shader)
{
    void** ppCompute = (void**)pCtx;
    uint32_t w;
    uint32_t h;
    void* pUserData = Rtm_DepthPassSetup(a, b, &w, &h);
    SetCsShader(ppCompute, ((void***)g_1a75f30)[shader]);
    SetCsSrt(ppCompute, &pUserData, 8);
    uint32_t* pLabel = NULL;
    sub_0b2c400(ppCompute, (w + 7) >> 3, (h + 7) >> 3, 1, &pLabel);
    sub_0b2c5f0(ppCompute, pLabel);
    sub_0b2cca0(ppCompute, Rtm_Mgr()->m_depths[a].m_surfaces[0]);
}

// @func 0x00abeb20
void sub_0abeb20(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    (void)self;
    sub_0b30860(pCtx);
    sub_0abe6f0(pCtx, a, b, 0x9e);
    sub_0b30870(pCtx);
}

// @func 0x00abeb60
void sub_0abeb60(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    (void)self;
    sub_0abe910(pCtx, a, b, 0x9e);
}

// @func 0x00abeb80
// With the option byte g_181a770[0x74c]: run the 0x66 pass on every colour target of set `set`
// whose texture descriptor has bit 63 set, between sub_0b31160 / sub_0b31190; then, with
// `flag`, sub_0b309c0 on each of those surfaces.
void sub_0abeb80(U8* pTargets, Unk_GfxContext* pCtx, U32 set, U32 a, U32 b, U32 c)
{
    Unk_RenderTargetMgr* self = (Unk_RenderTargetMgr*)pTargets;
    const uint32_t slice = a;
    const uint32_t mip = b;
    if (!g_181a770[0x74c])
        return;
    const Unk_RtSet* s = &self->m_sets[set];
    if (!s->m_count)
        return;
    sub_0abd6e0(g_17a1290, pCtx, set, 0, 0, false);
    sub_0b31160(pCtx);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    for (uint32_t i = 0; i < s->m_count; ++i) {
        Unk_RtColorTarget* t = s->m_targets[i];
        if (t && (int64_t)sub_0b3fa80(&t->m_texture)->m_08 < 0) {
            void* const* surface = &t->m_surfaces[Rtm_ColorIndex(t, slice, mip)];
            sub_0b2f840(pCtx, 1, (void* const*)&surface, NULL, -1);
            sub_0b90ea0(g_1a79368, pCtx, 0x66, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
        }
    }
    sub_0b31190(pCtx);
    if ((uint8_t)c && s->m_count) {
        for (uint32_t i = 0; i < s->m_count; ++i) {
            Unk_RtColorTarget* t = s->m_targets[i];
            if (t && (int64_t)sub_0b3fa80(&t->m_texture)->m_08 < 0)
                sub_0b309c0(pCtx, &t->m_surfaces[Rtm_ColorIndex(t, slice, mip)], i, 0);
        }
    }
}

// @func 0x00abed80
// The 0x66 pass on one colour surface, with its own viewport, between sub_0b313d0 / sub_0b31470.
void sub_0abed80(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t colorIndex, uint32_t slice, uint32_t mip)
{
    const Unk_RtColorTarget* t = &self->m_colors[colorIndex];
    void* const* surface = &t->m_surfaces[Rtm_ColorIndex(t, slice, mip)];
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b313d0(pCtx);
    sub_0b2f840(pCtx, 1, (void* const*)&surface, NULL, -1);
    const uint32_t w = (uint32_t)t->m_width >> mip;
    const uint32_t h = (uint32_t)t->m_height >> mip;
    sub_0b30060(pCtx, 0.0f, 0.0f, w ? (float)(uint16_t)w : 1.0f, h ? (float)(uint16_t)h : 1.0f, 0.0f, 1.0f);
    sub_0b90ea0(g_1a79368, pCtx, 0x66, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    sub_0b31470(pCtx);
    sub_0b309c0(pCtx, (void*)surface, 0, 1);
}

// @func 0x00abeed0
// Shutdown: every target, then the two back-buffer arrays.  Original behaviour kept: only
// element 0 of each array is released, and the arrays (from new[]) go to scalar delete.
void sub_0abeed0(Unk_RenderTargetMgr* self)
{
    for (int i = 0; i < 182; ++i)
        sub_0abc590(&self->m_colors[i]);
    for (int i = 0; i < 26; ++i)
        sub_0abca80(&self->m_depths[i]);
    if (self->m_7a00) {
        sub_0b42bb0(self->m_7a00);
        delete self->m_7a00;
        self->m_7a00 = NULL;
    }
    if (self->m_7a08) {
        sub_0b42bb0(self->m_7a08);
        delete self->m_7a08;
        self->m_7a08 = NULL;
    }
}

// @func 0x00ac0580
uint32_t sub_0ac0580(const Unk_RenderTargetMgr* self)
{
    (void)self;
    return *(const uint32_t*)(g_181a770 + 0x7d4);
}

// One colour target of the frame set-up: 1 mip, 1 slice, format a20 = format, a30 1, a40 0x28,
// type 0, context 0x11 [V 0xabf180..0xabf1ee].
static inline uint32_t Rtm_CreateFrameTarget(Unk_RenderTargetMgr* self, Unk_GfxDevice* pDevice, uint32_t index,
                                             uint32_t w, uint32_t h, uint32_t format)
{
    Unk_AllocContext ctx = { 0x11 };
    return sub_0abcc40(self, pDevice, &ctx, index, w, h, 1, 1, format, format, 1, 0, 0x28, 0, 0, false);
}

// @func 0x00abf090
// Frame target set-up: size parameters m_7a44..m_7a54 from the options (g_181a770[0x471] and
// the byte g_1524a70 +0xd8), a call through slot +0x18 of the allocator of context 0x11, the
// fixed-size colour targets 0x4f..0x70 (sub_0abcc40 results summed into m_7a58; views created
// with sub_0abc160 for most), then sub_0b86770 (the caller also loads rsi = device and
// edx / ecx = g_179f820 +0x08 / +0x0c, which the callee never reads), sub_0ad4210 and the set
// table (sub_0abf690).  Always returns true.
bool sub_0abf090(Unk_RenderTargetMgr* self, Unk_GfxDevice* pDevice)
{
    const bool big = g_181a770[0x471] != 0;
    uint32_t a = big ? 0x800 : 0x700;
    uint32_t b = big ? 0x1000 : 0xc00;
    if (!((const uint8_t*)&g_1524a70)[0xd8]) {
        a = big ? 0xc00 : 0x800;
        b = a;
    }
    self->m_7a48 = a;
    self->m_7a44 = b;
    self->m_7a4c = g_181a770[0x471] ? 0x800 : 0x400;
    self->m_7a50 = 0x10;
    self->m_7a54 = 8;

    Unk_AllocContext ctx = { 0x11 };
    Unk_Allocator* pAlloc = sub_0c7d170(&ctx);
    ((void (*)(Unk_Allocator*))pAlloc->vtbl->slot_00[3])(pAlloc);   // slot +0x18, role UNRESOLVED
    self->m_7a58 = 0;

    for (uint32_t i = 0; i < 8; ++i) {
        self->m_7a58 += Rtm_CreateFrameTarget(self, pDevice, 0x4f + i, 0x40, 0x40, 0x1c);
        sub_0abc160(&self->m_colors[0x4f + i], pDevice, 0x1c);
    }
    self->m_7a58 += Rtm_CreateFrameTarget(self, pDevice, 0x60, 0x100, 0x100, 0x1c);
    sub_0abc160(&self->m_colors[0x60], pDevice, 0x1c);
    for (uint32_t i = 0; i < 8; ++i) {
        self->m_7a58 += Rtm_CreateFrameTarget(self, pDevice, 0x61 + i, 0x80, 0x80, 0x1c);
        sub_0abc160(&self->m_colors[0x61 + i], pDevice, 0x1c);
    }
    for (uint32_t i = 0; i < 8; ++i) {
        const uint32_t size = i < 3 ? 0x200 : 0x100;
        self->m_7a58 += Rtm_CreateFrameTarget(self, pDevice, 0x57 + i, size, size, 0x1c);
        sub_0abc160(&self->m_colors[0x57 + i], pDevice, 0x1c);
    }
    self->m_7a58 += Rtm_CreateFrameTarget(self, pDevice, 0x70, 1, 1, 0x29);
    sub_0abc160(&self->m_colors[0x70], pDevice, 0x29);
    self->m_7a58 += Rtm_CreateFrameTarget(self, pDevice, 0x69, 0x400, 0x2000, 0xa);
    sub_0abc160(&self->m_colors[0x69], pDevice, 0xa);
    self->m_7a58 += Rtm_CreateFrameTarget(self, pDevice, 0x6e, 0x200, 0x200, 0xa);
    self->m_7a58 += Rtm_CreateFrameTarget(self, pDevice, 0x6f, 0x200, 0x200, 0x1d);
    sub_0b86770(g_1a75f30);
    sub_0ad4210(self, pDevice, true);
    sub_0abf690(self, 8, 8, 8);
    return true;
}

// @func 0x00abf690
// Fill the render-target set table (sets 0x00..0x9e: number of colour targets, colour targets,
// depth target).  Leaf, straight-line stores apart from three choices: set 2's depth target
// by g_181a770[0x7d0], set 0x2e by g_181a770[0x219] (three targets 5, 6, 7 or two, 6 and 7)
// and the a / b / c single-target sets 0x5d.., 0x65.., 0x6f.. (signed counts [V jle]).
// Store order follows the original [V 0xabf6b1..0xac056a].
void sub_0abf690(Unk_RenderTargetMgr* self, int32_t a, int32_t b, int32_t c)
{
    self->m_sets[0x0].m_count = 1;
    self->m_sets[0x0].m_targets[0] = &self->m_colors[0x4];
    self->m_sets[0x0].m_depth = &self->m_depths[0x1];
    self->m_sets[0x2].m_count = 8;
    self->m_sets[0x2].m_targets[3] = NULL;
    self->m_sets[0x2].m_targets[4] = NULL;
    self->m_sets[0x2].m_targets[5] = NULL;
    self->m_sets[0x2].m_targets[6] = NULL;
    self->m_sets[0x2].m_targets[0] = NULL;
    self->m_sets[0x2].m_targets[1] = NULL;
    self->m_sets[0x2].m_targets[2] = NULL;
    self->m_sets[0x2].m_targets[7] = &self->m_colors[0xb5];
    self->m_sets[0x2].m_depth = &self->m_depths[g_181a770[0x7d0] ^ 1];
    self->m_sets[0x5].m_count = 1;
    self->m_sets[0x5].m_targets[0] = &self->m_colors[0xa1];
    self->m_sets[0xa].m_count = 2;
    self->m_sets[0xa].m_targets[0] = &self->m_colors[0xad];
    self->m_sets[0xa].m_targets[1] = &self->m_colors[0xae];
    self->m_sets[0xa].m_depth = &self->m_depths[0x1];
    self->m_sets[0x6].m_count = 1;
    self->m_sets[0x6].m_targets[0] = &self->m_colors[0x4];
    self->m_sets[0x97].m_count = 1;
    self->m_sets[0x97].m_targets[0] = &self->m_colors[0xa2];
    self->m_sets[0x98].m_count = 1;
    self->m_sets[0x98].m_targets[0] = &self->m_colors[0xa3];
    self->m_sets[0xb].m_count = 1;
    self->m_sets[0xb].m_targets[0] = &self->m_colors[0x9c];
    self->m_sets[0xc].m_count = 1;
    self->m_sets[0xc].m_targets[0] = &self->m_colors[0x7d];
    self->m_sets[0xd].m_count = 1;
    self->m_sets[0xd].m_targets[0] = &self->m_colors[0x28];
    self->m_sets[0xe].m_count = 1;
    self->m_sets[0xe].m_targets[0] = &self->m_colors[0x29];
    self->m_sets[0xf].m_count = 2;
    self->m_sets[0xf].m_targets[0] = &self->m_colors[0x2a];
    self->m_sets[0xf].m_targets[1] = &self->m_colors[0x2b];
    self->m_sets[0x10].m_count = 2;
    self->m_sets[0x10].m_targets[0] = &self->m_colors[0x31];
    self->m_sets[0x10].m_targets[1] = &self->m_colors[0x32];
    self->m_sets[0x11].m_count = 1;
    self->m_sets[0x11].m_targets[0] = &self->m_colors[0x2c];
    self->m_sets[0x12].m_count = 1;
    self->m_sets[0x12].m_targets[0] = &self->m_colors[0x2d];
    self->m_sets[0x13].m_count = 1;
    self->m_sets[0x13].m_targets[0] = &self->m_colors[0x33];
    self->m_sets[0x14].m_count = 1;
    self->m_sets[0x14].m_targets[0] = &self->m_colors[0x34];
    self->m_sets[0x15].m_count = 1;
    self->m_sets[0x15].m_targets[0] = &self->m_colors[0x2e];
    self->m_sets[0x16].m_count = 1;
    self->m_sets[0x16].m_targets[0] = &self->m_colors[0x2f];
    self->m_sets[0x17].m_count = 1;
    self->m_sets[0x17].m_targets[0] = &self->m_colors[0x30];
    self->m_sets[0x1e].m_count = 1;
    self->m_sets[0x1e].m_targets[0] = &self->m_colors[0x35];
    self->m_sets[0x1f].m_count = 1;
    self->m_sets[0x1f].m_targets[0] = &self->m_colors[0x36];
    self->m_sets[0x20].m_count = 1;
    self->m_sets[0x20].m_targets[0] = &self->m_colors[0x37];
    self->m_sets[0x21].m_count = 1;
    self->m_sets[0x21].m_targets[0] = &self->m_colors[0x38];
    self->m_sets[0x22].m_count = 1;
    self->m_sets[0x22].m_targets[0] = &self->m_colors[0x39];
    self->m_sets[0x23].m_count = 1;
    self->m_sets[0x23].m_targets[0] = &self->m_colors[0x3a];
    self->m_sets[0x24].m_count = 1;
    self->m_sets[0x24].m_targets[0] = &self->m_colors[0x9d];
    self->m_sets[0x25].m_count = 1;
    self->m_sets[0x25].m_targets[0] = &self->m_colors[0xa0];
    self->m_sets[0x7].m_count = 1;
    self->m_sets[0x7].m_targets[0] = &self->m_colors[0x4];
    self->m_sets[0x7].m_depth = &self->m_depths[0x3];
    if (g_181a770[0x219]) {
        self->m_sets[0x2e].m_count = 3;
        self->m_sets[0x2e].m_targets[2] = &self->m_colors[0x7];
        self->m_sets[0x2e].m_targets[0] = &self->m_colors[0x5];
        self->m_sets[0x2e].m_targets[1] = &self->m_colors[0x6];
    } else {
        self->m_sets[0x2e].m_count = 2;
        self->m_sets[0x2e].m_targets[0] = &self->m_colors[0x6];
        self->m_sets[0x2e].m_targets[1] = &self->m_colors[0x7];
    }
    self->m_sets[0x2e].m_depth = &self->m_depths[0x1];
    self->m_sets[0x2f].m_count = 2;
    self->m_sets[0x2f].m_targets[0] = &self->m_colors[0x8];
    self->m_sets[0x2f].m_targets[1] = &self->m_colors[0x9];
    self->m_sets[0x2f].m_depth = &self->m_depths[0x8];
    self->m_sets[0x30].m_count = 2;
    self->m_sets[0x30].m_targets[0] = &self->m_colors[0xa];
    self->m_sets[0x30].m_targets[1] = &self->m_colors[0xb];
    self->m_sets[0x31].m_count = 2;
    self->m_sets[0x31].m_targets[0] = &self->m_colors[0xc];
    self->m_sets[0x31].m_targets[1] = &self->m_colors[0xd];
    self->m_sets[0x32].m_count = 2;
    self->m_sets[0x32].m_targets[0] = &self->m_colors[0xe];
    self->m_sets[0x32].m_targets[1] = &self->m_colors[0xf];
    self->m_sets[0x33].m_count = 2;
    self->m_sets[0x33].m_targets[0] = &self->m_colors[0x10];
    self->m_sets[0x33].m_targets[1] = &self->m_colors[0x11];
    self->m_sets[0x34].m_count = 1;
    self->m_sets[0x34].m_targets[0] = &self->m_colors[0x12];
    self->m_sets[0x35].m_count = 1;
    self->m_sets[0x35].m_targets[0] = &self->m_colors[0x13];
    self->m_sets[0x36].m_count = 1;
    self->m_sets[0x36].m_targets[0] = &self->m_colors[0x14];
    self->m_sets[0x37].m_count = 1;
    self->m_sets[0x37].m_targets[0] = &self->m_colors[0x17];
    self->m_sets[0x38].m_count = 1;
    self->m_sets[0x38].m_targets[0] = &self->m_colors[0x18];
    self->m_sets[0x39].m_count = 1;
    self->m_sets[0x39].m_targets[0] = &self->m_colors[0x19];
    self->m_sets[0x26].m_count = 0;
    self->m_sets[0x26].m_depth = &self->m_depths[0x1];
    self->m_sets[0x27].m_count = 0;
    self->m_sets[0x27].m_depth = &self->m_depths[0x17];
    self->m_sets[0x28].m_count = 0;
    self->m_sets[0x28].m_depth = &self->m_depths[0x18];
    self->m_sets[0x29].m_count = 2;
    self->m_sets[0x29].m_targets[0] = &self->m_colors[0xa5];
    self->m_sets[0x29].m_targets[1] = &self->m_colors[0xa6];
    self->m_sets[0x29].m_depth = &self->m_depths[0x10];
    self->m_sets[0x2a].m_count = 1;
    self->m_sets[0x2a].m_targets[0] = &self->m_colors[0xa5];
    self->m_sets[0x2a].m_depth = &self->m_depths[0x10];
    self->m_sets[0x2b].m_count = 0;
    self->m_sets[0x2b].m_depth = &self->m_depths[0x10];
    self->m_sets[0x8].m_count = 0;
    self->m_sets[0x8].m_depth = &self->m_depths[0x2];
    self->m_sets[0x9].m_count = 1;
    self->m_sets[0x9].m_targets[0] = &self->m_colors[0x4];
    self->m_sets[0x9].m_depth = &self->m_depths[0x2];
    self->m_sets[0x44].m_count = 1;
    self->m_sets[0x44].m_targets[0] = &self->m_colors[0x40];
    self->m_sets[0x45].m_count = 1;
    self->m_sets[0x45].m_targets[0] = &self->m_colors[0x3f];
    self->m_sets[0x4b].m_count = 1;
    self->m_sets[0x4b].m_targets[0] = &self->m_colors[0x41];
    self->m_sets[0x46].m_count = 1;
    self->m_sets[0x46].m_targets[0] = &self->m_colors[0x42];
    self->m_sets[0x47].m_count = 1;
    self->m_sets[0x47].m_targets[0] = &self->m_colors[0x43];
    self->m_sets[0x48].m_count = 1;
    self->m_sets[0x48].m_targets[0] = &self->m_colors[0x44];
    self->m_sets[0x49].m_count = 1;
    self->m_sets[0x49].m_targets[0] = &self->m_colors[0x45];
    self->m_sets[0x4a].m_count = 1;
    self->m_sets[0x4a].m_targets[0] = &self->m_colors[0x46];
    self->m_sets[0x4c].m_count = 1;
    self->m_sets[0x4c].m_targets[0] = &self->m_colors[0x47];
    self->m_sets[0x4d].m_count = 1;
    self->m_sets[0x4d].m_targets[0] = &self->m_colors[0x1f];
    self->m_sets[0x4e].m_count = 1;
    self->m_sets[0x4e].m_targets[0] = &self->m_colors[0x20];
    self->m_sets[0x4f].m_count = 1;
    self->m_sets[0x4f].m_targets[0] = &self->m_colors[0x21];
    self->m_sets[0x50].m_count = 1;
    self->m_sets[0x50].m_targets[0] = &self->m_colors[0x22];
    self->m_sets[0x51].m_count = 1;
    self->m_sets[0x51].m_targets[0] = &self->m_colors[0x23];
    self->m_sets[0x53].m_count = 1;
    self->m_sets[0x53].m_targets[0] = &self->m_colors[0x4a];
    self->m_sets[0x54].m_count = 1;
    self->m_sets[0x54].m_targets[0] = &self->m_colors[0x1b];
    self->m_sets[0x57].m_count = 1;
    self->m_sets[0x57].m_targets[0] = &self->m_colors[0x1d];
    self->m_sets[0x58].m_count = 1;
    self->m_sets[0x58].m_targets[0] = &self->m_colors[0x1e];
    self->m_sets[0x55].m_count = 1;
    self->m_sets[0x55].m_targets[0] = &self->m_colors[0x1c];
    self->m_sets[0x56].m_count = 1;
    self->m_sets[0x56].m_targets[0] = &self->m_colors[0x1c];
    self->m_sets[0x56].m_depth = &self->m_depths[0x19];
    self->m_sets[0x52].m_count = 1;
    self->m_sets[0x52].m_targets[0] = &self->m_colors[0x4b];
    self->m_sets[0x52].m_depth = &self->m_depths[0xe];
    self->m_sets[0x59].m_count = 1;
    self->m_sets[0x59].m_targets[0] = &self->m_colors[0x4c];
    self->m_sets[0x5a].m_count = 1;
    self->m_sets[0x5a].m_targets[0] = &self->m_colors[0x4d];
    for (int32_t i = 0; i < a; ++i) {
        self->m_sets[0x5d + i].m_count = 1;
        self->m_sets[0x5d + i].m_targets[0] = &self->m_colors[0x4f + i];
    }
    for (int32_t i = 0; i < b; ++i) {
        self->m_sets[0x65 + i].m_count = 1;
        self->m_sets[0x65 + i].m_targets[0] = &self->m_colors[0x57 + i];
    }
    self->m_sets[0x6d].m_count = 1;
    self->m_sets[0x6d].m_targets[0] = &self->m_colors[0x5f];
    self->m_sets[0x6e].m_count = 1;
    self->m_sets[0x6e].m_targets[0] = &self->m_colors[0x60];
    for (int32_t i = 0; i < c; ++i) {
        self->m_sets[0x6f + i].m_count = 1;
        self->m_sets[0x6f + i].m_targets[0] = &self->m_colors[0x61 + i];
    }
    self->m_sets[0x79].m_count = 1;
    self->m_sets[0x79].m_targets[0] = &self->m_colors[0x6c];
    self->m_sets[0x79].m_depth = &self->m_depths[0xd];
    self->m_sets[0x7a].m_count = 2;
    self->m_sets[0x7a].m_targets[0] = &self->m_colors[0xa4];
    self->m_sets[0x7a].m_targets[1] = &self->m_colors[0x6d];
    self->m_sets[0x77].m_count = 1;
    self->m_sets[0x77].m_targets[0] = &self->m_colors[0x69];
    self->m_sets[0x43].m_count = 0;
    self->m_sets[0x43].m_depth = &self->m_depths[0xb];
    self->m_sets[0x42].m_count = 0;
    self->m_sets[0x42].m_depth = &self->m_depths[0xa];
    self->m_sets[0x5c].m_count = 1;
    self->m_sets[0x5c].m_targets[0] = &self->m_colors[0x4e];
    self->m_sets[0x5c].m_depth = &self->m_depths[0xc];
    self->m_sets[0x3].m_count = 1;
    self->m_sets[0x3].m_targets[0] = &self->m_colors[0x6a];
    self->m_sets[0x4].m_count = 1;
    self->m_sets[0x4].m_targets[0] = &self->m_colors[0x6b];
    self->m_sets[0x3d].m_count = 0;
    self->m_sets[0x3d].m_depth = &self->m_depths[0x7];
    self->m_sets[0x3e].m_count = 0;
    self->m_sets[0x3e].m_depth = &self->m_depths[0x11];
    self->m_sets[0x3f].m_count = 0;
    self->m_sets[0x3f].m_depth = &self->m_depths[0x12];
    self->m_sets[0x40].m_count = 0;
    self->m_sets[0x40].m_depth = &self->m_depths[0x13];
    self->m_sets[0x41].m_count = 0;
    self->m_sets[0x41].m_depth = &self->m_depths[0x14];
    self->m_sets[0x18].m_count = 1;
    self->m_sets[0x18].m_targets[0] = &self->m_colors[0x8d];
    self->m_sets[0x2c].m_count = 1;
    self->m_sets[0x2c].m_targets[0] = &self->m_colors[0x9e];
    self->m_sets[0x2d].m_count = 1;
    self->m_sets[0x2d].m_targets[0] = &self->m_colors[0x9f];
    self->m_sets[0x19].m_count = 1;
    self->m_sets[0x19].m_targets[0] = &self->m_colors[0x8e];
    self->m_sets[0x1a].m_count = 1;
    self->m_sets[0x1a].m_targets[0] = &self->m_colors[0x8f];
    self->m_sets[0x1b].m_count = 1;
    self->m_sets[0x1b].m_targets[0] = &self->m_colors[0x90];
    self->m_sets[0x1c].m_count = 1;
    self->m_sets[0x1c].m_targets[0] = &self->m_colors[0x91];
    self->m_sets[0x1d].m_count = 1;
    self->m_sets[0x1d].m_targets[0] = &self->m_colors[0x92];
    self->m_sets[0x3a].m_count = 0;
    self->m_sets[0x3a].m_depth = &self->m_depths[0x4];
    self->m_sets[0x3b].m_count = 0;
    self->m_sets[0x3b].m_depth = &self->m_depths[0x5];
    self->m_sets[0x3c].m_count = 0;
    self->m_sets[0x3c].m_depth = &self->m_depths[0x6];
    self->m_sets[0x95].m_count = 1;
    self->m_sets[0x95].m_targets[0] = &self->m_colors[0x1a];
    self->m_sets[0x95].m_depth = &self->m_depths[0x1];
    self->m_sets[0x7b].m_count = 2;
    self->m_sets[0x7b].m_targets[0] = &self->m_colors[0x6e];
    self->m_sets[0x7b].m_targets[1] = &self->m_colors[0x6f];
    self->m_sets[0x7c].m_count = 1;
    self->m_sets[0x7c].m_targets[0] = &self->m_colors[0x70];
    self->m_sets[0x7d].m_count = 1;
    self->m_sets[0x7d].m_targets[0] = &self->m_colors[0x79];
    self->m_sets[0x96].m_count = 1;
    self->m_sets[0x96].m_targets[0] = &self->m_colors[0xb0];
    self->m_sets[0x7e].m_count = 1;
    self->m_sets[0x7e].m_targets[0] = &self->m_colors[0x80];
    self->m_sets[0x7e].m_depth = &self->m_depths[0x1];
    self->m_sets[0x7f].m_count = 1;
    self->m_sets[0x7f].m_targets[0] = &self->m_colors[0x80];
    self->m_sets[0x7f].m_depth = &self->m_depths[0xf];
    self->m_sets[0x80].m_count = 1;
    self->m_sets[0x80].m_targets[0] = &self->m_colors[0x81];
    self->m_sets[0x81].m_count = 1;
    self->m_sets[0x81].m_targets[0] = &self->m_colors[0x82];
    self->m_sets[0x82].m_count = 1;
    self->m_sets[0x82].m_targets[0] = &self->m_colors[0x83];
    self->m_sets[0x83].m_count = 1;
    self->m_sets[0x83].m_targets[0] = &self->m_colors[0x84];
    self->m_sets[0x84].m_count = 1;
    self->m_sets[0x84].m_targets[0] = &self->m_colors[0x85];
    self->m_sets[0x85].m_count = 1;
    self->m_sets[0x85].m_targets[0] = &self->m_colors[0x86];
    self->m_sets[0x86].m_count = 1;
    self->m_sets[0x86].m_targets[0] = &self->m_colors[0x87];
    self->m_sets[0x87].m_count = 1;
    self->m_sets[0x87].m_targets[0] = &self->m_colors[0x88];
    self->m_sets[0x88].m_count = 1;
    self->m_sets[0x88].m_targets[0] = &self->m_colors[0x89];
    self->m_sets[0x89].m_count = 1;
    self->m_sets[0x89].m_targets[0] = &self->m_colors[0x8a];
    self->m_sets[0x8a].m_count = 1;
    self->m_sets[0x8a].m_targets[0] = &self->m_colors[0x8b];
    self->m_sets[0x8b].m_count = 1;
    self->m_sets[0x8b].m_targets[0] = &self->m_colors[0x8c];
    self->m_sets[0x8c].m_count = 1;
    self->m_sets[0x8c].m_targets[0] = &self->m_colors[0x93];
    self->m_sets[0x8d].m_count = 1;
    self->m_sets[0x8d].m_targets[0] = &self->m_colors[0x94];
    self->m_sets[0x8e].m_count = 1;
    self->m_sets[0x8e].m_targets[0] = &self->m_colors[0x95];
    self->m_sets[0x8f].m_count = 1;
    self->m_sets[0x8f].m_targets[0] = &self->m_colors[0x96];
    self->m_sets[0x8f].m_depth = &self->m_depths[0x1];
    self->m_sets[0x90].m_count = 1;
    self->m_sets[0x90].m_targets[0] = &self->m_colors[0x97];
    self->m_sets[0x91].m_count = 1;
    self->m_sets[0x91].m_targets[0] = &self->m_colors[0x98];
    self->m_sets[0x92].m_count = 1;
    self->m_sets[0x92].m_targets[0] = &self->m_colors[0x99];
    self->m_sets[0x93].m_count = 1;
    self->m_sets[0x93].m_targets[0] = &self->m_colors[0x9a];
    self->m_sets[0x94].m_count = 1;
    self->m_sets[0x94].m_targets[0] = &self->m_colors[0x9b];
    self->m_sets[0x99].m_count = 1;
    self->m_sets[0x99].m_targets[0] = &self->m_colors[0xb1];
    self->m_sets[0x9a].m_count = 1;
    self->m_sets[0x9a].m_targets[0] = &self->m_colors[0xb2];
    self->m_sets[0x9b].m_count = 1;
    self->m_sets[0x9b].m_targets[0] = &self->m_colors[0xb3];
    self->m_sets[0x9c].m_count = 1;
    self->m_sets[0x9c].m_targets[0] = &self->m_colors[0xb4];
    self->m_sets[0x9d].m_count = 0;
    self->m_sets[0x9d].m_depth = &self->m_depths[0x15];
    self->m_sets[0x9e].m_count = 0;
    self->m_sets[0x9e].m_depth = &self->m_depths[0x16];
}

// @func 0x00ac0590
// Static initialiser of g_17a1290 (no callers; init-table slot 0x15553f0).  Every target gets
// the members its inline constructor sets, then sub_0abc590 / sub_0abca80 and a full clear
// (sub_0abc660's pattern, inlined); every set is cleared; then +0x7a60.  The end of the set
// loop is taken from the .data.rel.ro pointer to g_17a1290 (0x1512ae8) [V 0xac069a].
void sub_0ac0590()
{
    Unk_RenderTargetMgr* self = Rtm_Mgr();
    for (int i = 0; i < 182; ++i) {
        Unk_RtColorTarget* t = &self->m_colors[i];
        t->m_viewsCtx.field_00 = 0;
        t->m_surfacesCtx.field_00 = 0;
        t->m_uav = NULL;
        t->m_uavsCtx.field_00 = 0;
        t->m_texture = NULL;
        t->m_view = NULL;
        sub_0abc590(t);
        memset(t, 0, sizeof(*t));
    }
    for (int i = 0; i < 26; ++i) {
        Unk_RtDepthTarget* t = &self->m_depths[i];
        t->m_surfacesCtx.field_00 = 0;
        t->m_views[0] = NULL;
        t->m_views[1] = NULL;
        t->m_depthViewsCtx.field_00 = 0;
        t->m_uav = NULL;
        t->m_texture = NULL;
        t->m_stencil = NULL;
        sub_0abca80(t);
        memset(t, 0, sizeof(*t));
    }
    for (int i = 0; i < 159; ++i) {
        Unk_RtSet* s = &self->m_sets[i];
        s->m_count = 0;
        for (int j = 0; j < 8; ++j)
            s->m_targets[j] = NULL;
        s->m_depth = NULL;
    }
    self->m_7a60 = 0;
}
