// shared/src/ndlib/render/post/post-shading-win.cpp (TU 1336, 0xb850d0..0xb8b332, 34 functions).
// Reconstruction by o55-rnd-6.  Path from the TU's source path (tus.source_path).
//
// Unk_PostBuffer (unk/render.h): a GPU resource wrapper used by the post-processing code and
// by post-geometry.cpp.  It holds a texture or buffer, the shader view and UAV created on it
// and an optional heap slot; the create functions pack a resource descriptor, create the
// resource through the ndgi device (TU 1313 / 1314, not reconstructed) and return the size of
// the first resource present.
//
// Reconstructed: the helper pair, the buffer class functions (0xb852b0..0xb858d0), 0xb86e70,
// 0xb86e90, 0xb86fa0, 0xb87220, 0xb8a3d0.
// Left out (see the report): the other post-processing passes in 0xb858e0..0xb8aa00.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"   // Unk_AllocContext
#include "unk/render.h"    // Unk_PostBuffer, ndgi resource calls, g_178c798, g_179fb98
#include "unk/ndlib-fx.h"  // g_1a75f30, g_17a1290, g_1a79368, sub_0b436b0, sub_0b437d0, sub_0abd6e0
#include "unk/ndlib-io.h"  // g_179f820

// @func 0x00b850d0 sym=_ZL11sub_0b850d0PcmPKcz
// @func 0x00b85190 sym=_ZL11sub_0b85190PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b850d0, sub_0b85190)

// @func 0x00b852b0
// Init: clear the handles; with `withSlot` allocate the heap slot (NULL).  The second argument
// is never read [V].
void sub_0b852b0(Unk_PostBuffer* p, uint32_t unused, bool withSlot)
{
    (void)unused;
    p->m_00 = NULL;
    p->m_08 = NULL;
    p->m_10 = NULL;
    p->m_18 = NULL;
    p->m_20 = NULL;
    if (withSlot)
        p->m_28 = new void*(NULL);
    else
        p->m_28 = NULL;
}

// @func 0x00b85300
// Size of the texture, else of the buffer, else of the +0x08 object, else 0 [I role].
uint32_t sub_0b85300(Unk_PostBuffer* p)
{
    if (p->m_00)
        return sub_0b3df60(&p->m_00);
    if (p->m_10)
        return *sub_0b43550(&p->m_10);
    if (p->m_08)
        return sub_0b3fe30(&p->m_08);
    return 0;
}

// @func 0x00b85340
// INFERRED: upload pData into the texture (caller movie-rendering.cpp).
void sub_0b85340(Unk_PostBuffer* p, void* pData)
{
    if (p->m_00)
        sub_0b3f960(&p->m_00, pData);
}

// Release every resource; the heap slot is released and freed.  Inline in 0xb85350 and
// out of line as 0xb854f0 [V 0xb8537a..0xb853cf].
static inline void PostBuffer_Release(Unk_PostBuffer* p)
{
    sub_0b3fbf0(&p->m_00);
    sub_0b40420(&p->m_08);
    sub_0b41620(&p->m_18);
    sub_0b421e0(&p->m_20);
    sub_0b43570(&p->m_10);
    if (p->m_28) {
        sub_0b43570(p->m_28);
        delete p->m_28;
        p->m_28 = NULL;
    }
}

// @func 0x00b85350
// Create a texture: release what is held, pack the descriptor, create the texture, a shader
// view unless type is 3 and a UAV when `uav` is set or type is 0.  Types 7 and 8 return 0,
// the others the size.  Descriptor bit roles are UNRESOLVED; the packing is as in the image.
uint32_t sub_0b85350(Unk_PostBuffer* p, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t width,
                     uint32_t height, uint32_t mips, uint32_t type, uint8_t uav, uint8_t flag)
{
    PostBuffer_Release(p);

    const bool bUav = type == 0 || uav;
    uint64_t bind = bUav ? 0x88 : 0x08;
    if (type == 3)
        bind = 0;
    uint64_t desc[2];
    desc[0] = (uint16_t)width | (uint64_t)(height << 16) | 0x10100000000ull | ((uint64_t)mips << 48);
    desc[1] = ((uint64_t)flag << 62) | (uint32_t)(type << 16) | (bind << 32) | 1;
    Unk_AllocContext ctx;
    ctx.field_00 = pCtx->field_00;
    sub_0b3fae0(&p->m_00, pDevice, &ctx, desc, NULL, NULL);
    if (type != 3)
        sub_0b40af0(&p->m_18, pDevice, p->m_00, mips, 0);
    if (bUav)
        sub_0b419a0(&p->m_20, pDevice, p->m_00, mips);
    if (type - 7 < 2)
        return 0;
    return sub_0b85300(p);
}

// @func 0x00b854f0
// Release every resource; the heap slot is released and freed.
void sub_0b854f0(Unk_PostBuffer* p)
{
    PostBuffer_Release(p);
}

// @func 0x00b85550
// Create the +0x08 object from a packed descriptor (fields a, b, c of 16 bits and 1 << 48;
// d and type in the second word), a shader view unless type is 3 and a UAV when type is 0.
uint32_t sub_0b85550(Unk_PostBuffer* p, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint16_t a,
                     uint32_t b, uint32_t c, uint32_t d, uint32_t type)
{
    uint64_t bind = type == 0 ? 0x88 : 0x08;
    if (type == 3)
        bind = 0;
    uint64_t desc[2];
    desc[0] = ((a | (uint64_t)(b << 16) | ((uint64_t)c << 32)) & 0xffffffffffffull) | 0x1000000000000ull;
    desc[1] = (uint16_t)d | ((uint64_t)(uint16_t)type << 16) | (bind << 32);
    Unk_AllocContext ctx;
    ctx.field_00 = pCtx->field_00;
    sub_0b402d0(&p->m_08, pDevice, &ctx, desc, NULL);
    if (type != 3)
        sub_0b410f0(&p->m_18, pDevice, p->m_08, d, 0);
    if (type == 0)
        sub_0b41e70(&p->m_20, pDevice, p->m_08, d);
    return sub_0b85300(p);
}

// @func 0x00b85680
// Create a buffer of `size` bytes from pData, its view, a UAV when flags bit 7 is set and the
// heap slot's object when there is one; returns the size.
uint32_t sub_0b85680(Unk_PostBuffer* p, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t size,
                     uint32_t a, uint32_t flags, uint8_t b, const void* pData)
{
    Unk_AllocContext ctx;
    ctx.field_00 = pCtx->field_00;
    sub_0b497f0(&p->m_10, pDevice, &ctx, size, a, flags, b, pData);
    sub_0b43a10(&p->m_18, pDevice, p->m_10, 0);
    if (flags & 0x80)
        sub_0b423c0(&p->m_20, pDevice, p->m_10, 0);
    if (p->m_28) {
        Unk_AllocContext slotCtx;
        slotCtx.field_00 = pCtx->field_00;
        sub_0b49900(p->m_28, pDevice, &slotCtx, p->m_10);
    }
    return sub_0b85300(p);
}

// @func 0x00b85760
// As 0xb85680 through sub_0b496e0; the UAV is always created, with uavArg.
uint32_t sub_0b85760(Unk_PostBuffer* p, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t a,
                     uint32_t b, uint8_t uavArg, const void* pData)
{
    Unk_AllocContext ctx;
    ctx.field_00 = pCtx->field_00;
    sub_0b496e0(&p->m_10, pDevice, &ctx, a, b, 0, pData);
    sub_0b43a10(&p->m_18, pDevice, p->m_10, 0);
    sub_0b423c0(&p->m_20, pDevice, p->m_10, uavArg);
    if (p->m_28) {
        Unk_AllocContext slotCtx;
        slotCtx.field_00 = pCtx->field_00;
        sub_0b49900(p->m_28, pDevice, &slotCtx, p->m_10);
    }
    return sub_0b85300(p);
}

// @func 0x00b85830
// Release every resource; the heap slot's object is released and the slot cleared, not freed.
void sub_0b85830(Unk_PostBuffer* p)
{
    sub_0b3fbf0(&p->m_00);
    sub_0b40420(&p->m_08);
    sub_0b41620(&p->m_18);
    sub_0b421e0(&p->m_20);
    sub_0b43570(&p->m_10);
    if (p->m_28) {
        sub_0b43570(p->m_28);
        *p->m_28 = NULL;
    }
}

// @func 0x00b85890
// With a heap slot and a buffer: sub_0b2ffa0(ctx, slot object, buffer); returns the slot.
void** sub_0b85890(Unk_PostBuffer* p, Unk_GfxContext* pCtx)
{
    if (!p->m_28)
        return NULL;
    if (!p->m_10)
        return NULL;
    sub_0b2ffa0(pCtx, *p->m_28, p->m_10);
    return p->m_28;
}

// @func 0x00b858d0
// An empty function (a lone `ret`); no callers.  UNRESOLVED: its parameters (none are read).
void sub_0b858d0()
{
}

// @func 0x00b86e70
// No callers in the image (a registered callback [I]).
bool sub_0b86e70()
{
    sub_0a9a820(g_178c798);
    return true;
}

// @func 0x00b86e90
// INFERRED: create the post-shading resources (0xb858e0), then the texel-offset constants
// (0xb86fa0, inlined here).
bool sub_0b86e90(uint8_t* pRender, Unk_GfxDevice* pDevice, uint32_t width, uint32_t height)
{
    const bool result = sub_0b858e0(pRender, pDevice, width, height);
    sub_0b86fa0(pRender, pDevice, width, height);
    return result;
}

// @func 0x00b86fa0
// Constant buffer (+0x6e8, memory context 0xf) of four texel offsets (+-1/w, +-1/h) for the
// size at g_17a1290 +0x1a6 / +0x1a8 (1 where a size is 0).  width and height are never read [V].
void sub_0b86fa0(uint8_t* pRender, Unk_GfxDevice* pDevice, uint32_t width, uint32_t height)
{
    (void)width;
    (void)height;
    const uint16_t w = *(const uint16_t*)(g_17a1290 + 0x1a6);
    const uint16_t h = *(const uint16_t*)(g_17a1290 + 0x1a8);
    const float dx = w ? 1.0f / (float)w : 1.0f;
    const float dy = h ? 1.0f / (float)h : 1.0f;
    const Unk_Vec4f offsets[4] = {
        { { -dx, -dy, 0.0f, 0.0f } },
        { {  dx, -dy, 0.0f, 0.0f } },
        { { -dx,  dy, 0.0f, 0.0f } },
        { {  dx,  dy, 0.0f, 0.0f } },
    };
    sub_0b43570((void**)(pRender + 0x6e8));
    uint32_t memType = 0xf;
    *(void**)(pRender + 0x6e8) = sub_0b49490(pDevice, &memType, sizeof(offsets), 1, offsets);
}

// @func 0x00b87220
// Pixel constants slot 2 (16 bytes): (1/v[+0x24c] - 1/v[+0x248], 1/v[+0x248], 1/n, n) with
// n = g_179f820 +0x60 (1/n is 1 when n is 0).  pRender is never read [V]; pView's type is
// UNRESOLVED.
void sub_0b87220(uint8_t* pRender, Unk_GfxContext* pCtx, const void* pView)
{
    (void)pRender;
    const float b = 1.0f / *(const float*)((const uint8_t*)pView + 0x24c);
    const float a = 1.0f / *(const float*)((const uint8_t*)pView + 0x248);
    void* pAlloc = *(void**)(g_1a75f30 + 0x560);
    void* pGpu = NULL;
    float* const pConst = (float*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
    pConst[0] = b - a;
    pConst[1] = a;
    const uint32_t n = g_179f820.field_60;
    pConst[2] = n ? 1.0f / (float)n : 1.0f;
    *(uint32_t*)&pConst[3] = n;
    void* pAlloc2 = *(void**)(g_1a75f30 + 0x560);
    sub_0b437d0(&pAlloc2, pCtx, pConst, 0x10);
    SetPsConstantBuffers(pCtx, 2, 1, &pGpu);
}

// @func 0x00b8a3d0
// A full-screen pass (technique 0x87, target set 0x98) run when the view's +0x4a8 value is
// above 1e-4: render states, constants from 0xb89680, textures g_17a1290 +0x3f10 and +0x7f8.
void sub_0b8a3d0(uint8_t* pRender, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView)
{
    if (pView->m_10->m_4a8 > 1e-4f) {
        sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[0]);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        sub_0abd6e0(g_17a1290, pCtx, 0x98, NULL, NULL, NULL);
        void* pCb = sub_0b89680(pRender, pCtx, pView);
        SetPsConstantBuffers(pCtx, 0, 1, &pCb);
        void* textures[2] = { *(void**)(g_17a1290 + 0x3f10), *(void**)(pRender + 0x7f8) };
        SetPsTextures(pCtx, 0, 2, textures);
        sub_0b90ea0(g_1a79368, pCtx, 0x87, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    }
}
