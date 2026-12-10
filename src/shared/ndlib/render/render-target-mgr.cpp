// render-target-mgr.cpp
// Original path: shared/src/ndlib/render/render-target-mgr.cpp (TU 1253)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/
//   render-target-mgr.cpp' in the CreateTexture asserts; the profiling names
//   'BindRenderTarget %s [%d]', 'BindRenderTargetArray %s [%d]', 'BindRenderTargetWithRwBuffers %s [%d]'.
// Address range 0x0abbf80 - 0x0ac06ea, 46 functions; 39 reconstructed here.
// Reconstructed by render-1.
//
// The render-target manager g_17a1290 ('g_renderTargetMgr' [N], Unk_RenderTargetMgr in
// unk/render.h): 182 colour targets (0x58 bytes), 26 depth targets (0x60 bytes) and 159 target
// sets (up to 8 colour targets and one depth target).  Each target keeps per slice/mip arrays of
// views, surfaces and UAVs indexed slice * numMips + mip (or mip alone for a "whole array"
// target).  Binding a set (sub_0abd6e0 and variants) sets the surfaces and a full-target
// viewport.  The small passes below bind set 0x7d and draw a full-screen quad.
//
// Not reconstructed (released): sub_0abe250, sub_0abe480, sub_0abe6f0, sub_0abe910 (compute
// passes that build Gnm resource descriptors directly), sub_0abf090 and sub_0abf690 (target
// creation for the frame, 1.5 KB and 3.8 KB) and sub_0ac0590.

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

// @func 0x00abe470
void sub_0abe470(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    (void)self;
    sub_0abe480(pCtx, a, b);
}

// @func 0x00abe6b0
void sub_0abe6b0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    (void)self;
    sub_0b30860(pCtx);
    sub_0abe6f0(pCtx, a, b, 0x9d);
    sub_0b30870(pCtx);
}

// @func 0x00abe8f0
void sub_0abe8f0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    (void)self;
    sub_0abe910(pCtx, a, b, 0x9d);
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
