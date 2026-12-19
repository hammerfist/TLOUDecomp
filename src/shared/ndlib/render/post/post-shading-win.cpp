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
// render-26 added: 0xb86770 (buffer slots), 0xb86960 (shader/texture load), 0xb870b0,
// 0xb87310, 0xb88330, UpdatePostProcessingCsConst (0xb88550), 0xb88800, 0xb89680, 0xb89a50,
// 0xb8a140, 0xb8a4f0, 0xb8a7b0 (constant-buffer builders and passes).
// render-46 added: 0xb858e0 (create the constant buffers and post buffers), 0xb87790 (0x180-byte
// constant block of the post pass), 0xb889a0 (release of the +0x508.. slots).  33 of 34
// functions are reconstructed.
// render-58 added 0xb8aa00 (the TU's static initialiser, .ctors slot 0x1555500): it clears
// parts of g_1a75f30 and fills the shader name tables g_1a767c0 / g_1a76ce0 from rodata
// (0x1181440..0x11824c0).  The table data is not reproduced (AGENTS.md rule 2): the body copies
// from the extern rodata symbols g_1181440 / g_1181940 (unk/render.h), INFERRED form.  All 34
// functions are now in this file.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"   // Unk_AllocContext
#include "unk/render.h"    // Unk_PostBuffer, ndgi resource calls, g_178c798, g_179fb98
#include "unk/ndlib-fx.h"  // g_1a75f30, g_17a1290, g_1a79368, sub_0b436b0, sub_0b437d0, sub_0abd6e0
#include "unk/ndlib-io.h"  // g_179f820, g_1743038, g_1820740, sub_037d320
#include "unk/corelib-memory.h"   // sub_0c811e0
#include "unk/camera.h"          // g_172db10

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
                     uint32_t b, uint32_t uavArg, const void* pData)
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

// ---- render-26 helpers (inline code repeated in the image) ----

// Float / word at a byte offset of an object whose type is UNRESOLVED.
static inline float PostShading_F(const void* p, uint32_t offset)
{
    return *(const float*)((const uint8_t*)p + offset);
}
static inline uint32_t PostShading_U32(const void* p, uint32_t offset)
{
    return *(const uint32_t*)((const uint8_t*)p + offset);
}

// 1 / x as vrcpps plus one Newton step (constant -1), the form every caller uses [V 0xb8a545].
static inline float PostShading_Rcp(float x)
{
    return _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(x)));
}

// First four vectors written by 0xb89680, 0xb89a50 and 0xb8a4f0: (1 / m_080[0][0],
// 1 / m_080[1][1], m_080[2][2], m_080[3][2]), then columns 0, 1 and 2 of m_000
// [V 0xb8a52a..0xb8a611].
static inline void PostShading_WriteCamera(float* pOut, const Unk_RenderCamera* pCam)
{
    const float* const m = (const float*)pCam;
    pOut[0] = PostShading_Rcp(m[0x80 / 4]);
    pOut[1] = PostShading_Rcp(m[0x94 / 4]);
    pOut[2] = m[0xa8 / 4];
    pOut[3] = m[0xb8 / 4];
    // Gather a complete column before storing it. Subsequent columns
    // are read after the preceding store, including on overlap.
    for (uint32_t col = 0; col < 3; ++col) {
        const __m128 values = _mm_setr_ps(m[col], m[4 + col], m[8 + col], m[12 + col]);
        _mm_storeu_ps(pOut + 4 + col * 4, values);
    }
}

// Allocate the Unk_PostBuffer of a slot when it is empty (all six words cleared) [V 0xb86779].
static inline void PostShading_EnsureBuffer(uint8_t* pRender, uint32_t offset)
{
    if (*(Unk_PostBuffer**)(pRender + offset) == NULL) {
        Unk_PostBuffer* const p = new Unk_PostBuffer;
        p->m_28 = NULL;
        *(Unk_PostBuffer**)(pRender + offset) = p;
    }
}

// Constant buffer of `size` bytes x `count` (memory context 0xf, no initial data) stored in a
// slot of g_1a75f30 [V 0xb858fa..0xb8591d, repeated 61 times].
static inline void PostShading_CreateCb(uint8_t* pRender, Unk_GfxDevice* pDevice, uint32_t offset,
                                        uint32_t size, uint16_t count)
{
    uint32_t memType = 0xf;
    *(void**)(pRender + offset) = sub_0b49490(pDevice, &memType, size, count, NULL);
}

// A new Unk_PostBuffer with all six words cleared (the heap-slot-less form of 0xb86770)
// [V 0xb8658f..0xb865bb].
static inline Unk_PostBuffer* PostShading_NewBuffer()
{
    Unk_PostBuffer* const p = new Unk_PostBuffer;
    p->m_28 = NULL;
    return p;
}

// A new Unk_PostBuffer with a heap slot: sub_0b852b0(p, -, true) inline [V 0xb863ce..0xb86417].
static inline Unk_PostBuffer* PostShading_NewBufferWithSlot()
{
    Unk_PostBuffer* const p = new Unk_PostBuffer;
    p->m_28 = new void*(NULL);
    return p;
}

// @func 0x00b858e0
// Create the post-shading resources (caller 0xb86e90): 61 constant buffers in the image's
// order, then, under allocator context 0x36, eight Unk_PostBuffer objects whose sizes are
// summed into +0x880.  The first three buffers are filled from a 0x4000-byte zeroed block
// (memory context 0x34) that is never freed here [V].  Returns whether the +0x508 and +0x510
// buffers exist.  width and height are never read [V abi].  Roles of the slots and of the
// buffer parameters UNRESOLVED.
bool sub_0b858e0(uint8_t* pRender, Unk_GfxDevice* pDevice, uint32_t width, uint32_t height)
{
    (void)width;
    (void)height;
    PostShading_CreateCb(pRender, pDevice, 0x508, 0x60, 7);
    PostShading_CreateCb(pRender, pDevice, 0x510, 0x530, 7);
    PostShading_CreateCb(pRender, pDevice, 0x518, 0x30, 2);
    PostShading_CreateCb(pRender, pDevice, 0x538, 0x10, 7);
    PostShading_CreateCb(pRender, pDevice, 0x540, 0x10, 7);
    PostShading_CreateCb(pRender, pDevice, 0x520, 0x320, 2);
    PostShading_CreateCb(pRender, pDevice, 0x528, 0x80, 7);
    PostShading_CreateCb(pRender, pDevice, 0x530, 0x70, 7);
    PostShading_CreateCb(pRender, pDevice, 0x548, 0xf0, 2);
    PostShading_CreateCb(pRender, pDevice, 0x550, 0x10, 7);
    PostShading_CreateCb(pRender, pDevice, 0x558, 0x10, 2);
    PostShading_CreateCb(pRender, pDevice, 0x570, 0x20, 2);
    PostShading_CreateCb(pRender, pDevice, 0x560, 0x10, 7);
    PostShading_CreateCb(pRender, pDevice, 0x568, 0x10, 7);
    PostShading_CreateCb(pRender, pDevice, 0x6b0, 0x20, 7);
    PostShading_CreateCb(pRender, pDevice, 0x580, 0x50, 7);
    PostShading_CreateCb(pRender, pDevice, 0x588, 0xa0, 7);
    PostShading_CreateCb(pRender, pDevice, 0x590, 0x20, 7);
    PostShading_CreateCb(pRender, pDevice, 0x598, 0x40, 7);
    PostShading_CreateCb(pRender, pDevice, 0x5a0, 0x30, 7);
    PostShading_CreateCb(pRender, pDevice, 0x5a8, 0xb0, 7);
    PostShading_CreateCb(pRender, pDevice, 0x578, 0x70, 7);
    PostShading_CreateCb(pRender, pDevice, 0x5b0, 0x230, 7);
    PostShading_CreateCb(pRender, pDevice, 0x5b8, 0x50, 7);
    PostShading_CreateCb(pRender, pDevice, 0x5c0, 0x310, 7);
    PostShading_CreateCb(pRender, pDevice, 0x5c8, 0x40, 7);
    PostShading_CreateCb(pRender, pDevice, 0x5d0, 0x10, 7);
    PostShading_CreateCb(pRender, pDevice, 0x5d8, 0x20, 7);
    PostShading_CreateCb(pRender, pDevice, 0x5e0, 0x70, 2);
    PostShading_CreateCb(pRender, pDevice, 0x5e8, 0x180, 7);
    PostShading_CreateCb(pRender, pDevice, 0x5f0, 0x80, 7);
    PostShading_CreateCb(pRender, pDevice, 0x6d0, 0x110, 7);
    PostShading_CreateCb(pRender, pDevice, 0x6d8, 0xb0, 7);
    PostShading_CreateCb(pRender, pDevice, 0x6e0, 0xe0, 7);
    PostShading_CreateCb(pRender, pDevice, 0x5f8, 0x60, 7);
    PostShading_CreateCb(pRender, pDevice, 0x600, 0x40, 7);
    PostShading_CreateCb(pRender, pDevice, 0x608, 0x20, 7);
    PostShading_CreateCb(pRender, pDevice, 0x610, 0xa0, 2);
    PostShading_CreateCb(pRender, pDevice, 0x618, 0x40, 7);
    PostShading_CreateCb(pRender, pDevice, 0x620, 0x70, 7);
    PostShading_CreateCb(pRender, pDevice, 0x628, 0x20, 2);
    PostShading_CreateCb(pRender, pDevice, 0x630, 0xe0, 2);
    PostShading_CreateCb(pRender, pDevice, 0x638, 0x100, 7);
    PostShading_CreateCb(pRender, pDevice, 0x640, 0x480, 7);
    PostShading_CreateCb(pRender, pDevice, 0x648, 0xd0, 7);
    PostShading_CreateCb(pRender, pDevice, 0x668, 0x50, 2);
    PostShading_CreateCb(pRender, pDevice, 0x670, 0x50, 2);
    PostShading_CreateCb(pRender, pDevice, 0x678, 0x60, 2);
    PostShading_CreateCb(pRender, pDevice, 0x650, 0x10, 7);
    PostShading_CreateCb(pRender, pDevice, 0x658, 0x20, 2);
    PostShading_CreateCb(pRender, pDevice, 0x660, 0x10, 7);
    PostShading_CreateCb(pRender, pDevice, 0x680, 0x10, 2);
    PostShading_CreateCb(pRender, pDevice, 0x688, 0x10, 7);
    PostShading_CreateCb(pRender, pDevice, 0x690, 0x70, 7);
    PostShading_CreateCb(pRender, pDevice, 0x698, 0x40, 7);
    PostShading_CreateCb(pRender, pDevice, 0x6a0, 0xd0, 7);
    PostShading_CreateCb(pRender, pDevice, 0x6a8, 0x140, 7);
    PostShading_CreateCb(pRender, pDevice, 0x6b8, 0x60, 7);
    PostShading_CreateCb(pRender, pDevice, 0x6c0, 0x80, 7);
    PostShading_CreateCb(pRender, pDevice, 0x6c8, 0x3c, 7);
    PostShading_CreateCb(pRender, pDevice, 0x6f0, 0x10, 7);

    Unk_AllocContext zeroCtx;
    zeroCtx.field_00 = 0x34;
    void* const pZero = sub_0c811e0(0x4000, &zeroCtx);
    memset(pZero, 0, 0x4000);
    uint32_t& total = *(uint32_t*)(pRender + 0x880);
    total = 0;
    Unk_AllocContext pushCtx;
    pushCtx.field_00 = 0x36;
    PushAllocator(&pushCtx, "", 0, "");

    Unk_AllocContext ctx;
    ctx.field_00 = 0xd;
    Unk_PostBuffer* p = PostShading_NewBufferWithSlot();
    *(Unk_PostBuffer**)(pRender + 0x700) = p;
    total += sub_0b85680(p, pDevice, &ctx, 0x10, 0, 0x88, 0, pZero);

    p = PostShading_NewBufferWithSlot();
    *(Unk_PostBuffer**)(pRender + 0x708) = p;
    ctx.field_00 = 0xd;
    total += sub_0b85680(p, pDevice, &ctx, 0x10, 0, 0x88, 0, pZero);

    p = PostShading_NewBufferWithSlot();
    *(Unk_PostBuffer**)(pRender + 0x710) = p;
    ctx.field_00 = 0xd;
    total += sub_0b85680(p, pDevice, &ctx, 0x4000, 0, 0x88, 0, pZero);

    p = PostShading_NewBuffer();
    *(Unk_PostBuffer**)(pRender + 0x718) = p;
    ctx.field_00 = 0xd;
    total += sub_0b85760(p, pDevice, &ctx, 4, 0x80, 1, NULL);

    p = PostShading_NewBuffer();
    *(Unk_PostBuffer**)(pRender + 0x770) = p;
    ctx.field_00 = 0xd;
    total += sub_0b85680(p, pDevice, &ctx, 0x8000, 2, 8, 0, NULL);

    p = PostShading_NewBuffer();
    *(Unk_PostBuffer**)(pRender + 0x780) = p;
    ctx.field_00 = 0xd;
    total += sub_0b85350(p, pDevice, &ctx, 0x10, 0x400, 2, 2, 1, 0);

    p = PostShading_NewBuffer();
    *(Unk_PostBuffer**)(pRender + 0x778) = p;
    ctx.field_00 = 0xd;
    total += sub_0b85350(p, pDevice, &ctx, 0x100, 0x400, 0x2a, 0, 0, 0);

    p = PostShading_NewBuffer();
    *(Unk_PostBuffer**)(pRender + 0x788) = p;
    ctx.field_00 = 0xd;
    total += sub_0b85350(p, pDevice, &ctx, 1, 1, 0x29, 3, 0, 0);

    *(void**)(pRender + 0x7d8) = NULL;
    bool result = false;
    if (*(void**)(pRender + 0x508) != NULL)
        result = *(void**)(pRender + 0x510) != NULL;
    PopAllocator();
    return result;
}

// @func 0x00b86770
// Allocate the buffer objects of twelve slots that are still empty (caller 0xabf090).
void sub_0b86770(uint8_t* pRender)
{
    PostShading_EnsureBuffer(pRender, 0x798);
    PostShading_EnsureBuffer(pRender, 0x7a0);
    PostShading_EnsureBuffer(pRender, 0x790);
    PostShading_EnsureBuffer(pRender, 0x758);
    PostShading_EnsureBuffer(pRender, 0x760);
    PostShading_EnsureBuffer(pRender, 0x768);
    PostShading_EnsureBuffer(pRender, 0x7b0);
    PostShading_EnsureBuffer(pRender, 0x7b8);
    PostShading_EnsureBuffer(pRender, 0x7c0);
    PostShading_EnsureBuffer(pRender, 0x7c8);
    PostShading_EnsureBuffer(pRender, 0x6f8);
    PostShading_EnsureBuffer(pRender, 0x720);
}

// Texture path under the two data roots of the game interface object (+0x918 and +0xd18; the
// first is tried only when its byte +0x2e20 is set) [V 0xb86a86..0xb86b70].
static inline Unk_LoadedTexture* PostShading_LoadDebugTexture(Unk_GfxDevice* pDevice, const char* fmt,
                                                              bool tryFirst, const char* root0,
                                                              const char* root1)
{
    char path0[0x400];
    char path1[0x400];
    sub_037d320(path0, fmt, root0);
    sub_037d320(path1, fmt, root1);
    if (tryFirst && g_1743038.sub_0a48010(path0)) {
        Unk_LoadedTexture* const t = LoadDebugTexture(g_1820740, pDevice, path0, false, 0);
        if (t)
            return t;
    }
    if (!g_1743038.sub_0a48010(path1))
        return NULL;
    return LoadDebugTexture(g_1820740, pDevice, path1, false, 0);
}

static inline Unk_LoadedTexture* PostShading_LoadTexture(Unk_GfxDevice* pDevice, const char* fmt, bool tryFirst,
                                                         const char* root0, const char* root1)
{
    char path0[0x400];
    char path1[0x400];
    sub_037d320(path0, fmt, root0);
    sub_037d320(path1, fmt, root1);
    if (tryFirst && g_1743038.sub_0a48010(path0)) {
        const uint32_t memType = 0xe;
        Unk_LoadedTexture* const t = sub_0b00920(g_1820740, pDevice, &memType, path0, true);
        if (t)
            return t;
    }
    if (!g_1743038.sub_0a48010(path1))
        return NULL;
    const uint32_t memType = 0xe;
    return sub_0b00920(g_1820740, pDevice, &memType, path1, true);
}

// @func 0x00b86960
// Shader and texture loading (caller PostShaderLoading 0xdb10 with g_1a75f30): the shader
// record table at +0x7d0 (0x1158 bytes, memory context 0x36, cleared) is created once; 0xa1
// compute shaders go to the slots named by g_1a767c0 and 0xb8 (vs, ps, gs) triples to the
// records named by g_1a76ce0; then the four post textures and the six shaders passed to
// sub_0b2e6b0..sub_0b2e700.  Always returns true.
bool sub_0b86960(uint8_t* pRender, Unk_GfxDevice* pDevice)
{
    if (*(void**)(pRender + 0x7d0) == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x36;
        void* const p = sub_0c811e0(0x1158, &ctx);
        memset(p, 0, 0x1158);
        *(void**)(pRender + 0x7d0) = p;
    }
    for (uint32_t i = 0; i < 0xa1; ++i) {
        void** const pShader = sub_0a9a680(g_178c798, g_1a767c0[i].m_nameId);
        ((void***)pRender)[g_1a767c0[i].m_slot] = pShader;
    }
    for (uint32_t i = 0; i < 0xb8; ++i) {
        const Unk_PostShaderName& e = g_1a76ce0[i];
        Unk_PostShaderRecord* const pRecords = *(Unk_PostShaderRecord**)(pRender + 0x7d0);
        const uint32_t slot = e.m_slot;
        void** const pVs = sub_0a9a3c0(g_178c798, e.m_vs);
        void** const pPs = sub_0a9a520(g_178c798, e.m_ps);
        void** const pGs = sub_0a9a5d0(g_178c798, e.m_gs);
        pRecords[slot].m_vs = pVs;
        pRecords[slot].m_ps = pPs;
        pRecords[slot].m_gs = pGs;
    }

    const uint8_t* const pIface = (const uint8_t*)g_1524a70.field_00;
    const bool tryFirst = pIface[0x2e20] != 0;
    const char* const root0 = (const char*)(pIface + 0x918);
    const char* const root1 = (const char*)(pIface + 0xd18);
    Unk_LoadedTexture* t = PostShading_LoadDebugTexture(pDevice, "%s/data/post/film-grain-1.tga", tryFirst,
                                                        root0, root1);
    *(void**)(pRender + 0x7e0) = t ? t->m_view : NULL;
    *(Unk_LoadedTexture**)(pRender + 0x7e8) =
        PostShading_LoadTexture(pDevice, "%s/data/post/flashlight-gobo-polar.dds", tryFirst, root0, root1);
    *(Unk_LoadedTexture**)(pRender + 0x7f0) =
        PostShading_LoadTexture(pDevice, "%s/data/post/flashlight-alpha-color.dds", tryFirst, root0, root1);
    t = PostShading_LoadTexture(pDevice, "%s/data/post/textured-fog-alpha.dds", tryFirst, root0, root1);
    *(void**)(pRender + 0x7f8) = t ? t->m_view : NULL;

    sub_0b2e6b0(*(void**)(pRender + 0x2e0));
    sub_0b2e6c0(*(void**)(pRender + 0x2e8));
    sub_0b2e6d0(*(void**)(pRender + 0x2c8));
    sub_0b2e6e0(*(void**)(pRender + 0x2d0));
    sub_0b2e6f0(*(void**)(pRender + 0x2d8));
    sub_0b2e700(*(void**)(pRender + 0x2f0));
    return true;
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

// @func 0x00b870b0
// Per axis i: lo = p[+0xc10 + 4i] + p[+0xc30 + 4i], hi = p[+0xc20 + 4i] + p[+0xc40 + 4i],
// range = p[+0xc50 + 4i]; scale = range / (lo - hi) (0 when lo == hi), bias = -(range * (hi *
// scale)); then scale *= p[+0xc70 + 4i] and bias += p[+0xc7c + 4i].  Each scale and bias is
// stored before it is read back (the outputs may alias) [V].  pParams' type is UNRESOLVED.
void sub_0b870b0(float* pScale, float* pBias, const uint8_t* pParams)
{
    const float lo0 = PostShading_F(pParams, 0xc10) + PostShading_F(pParams, 0xc30);
    const float lo1 = PostShading_F(pParams, 0xc14) + PostShading_F(pParams, 0xc34);
    const float lo2 = PostShading_F(pParams, 0xc18) + PostShading_F(pParams, 0xc38);
    const float hi0 = PostShading_F(pParams, 0xc20) + PostShading_F(pParams, 0xc40);
    const float hi1 = PostShading_F(pParams, 0xc24) + PostShading_F(pParams, 0xc44);
    const float hi2 = PostShading_F(pParams, 0xc28) + PostShading_F(pParams, 0xc48);
    const float r0 = PostShading_F(pParams, 0xc50);
    const float r1 = PostShading_F(pParams, 0xc54);
    const float r2 = PostShading_F(pParams, 0xc58);

    pScale[0] = lo0 != hi0 ? r0 / (lo0 - hi0) : 0.0f;
    pScale[1] = lo1 != hi1 ? r1 / (lo1 - hi1) : 0.0f;
    pScale[2] = lo2 != hi2 ? r2 / (lo2 - hi2) : 0.0f;
    pBias[0] = -(r0 * (hi0 * pScale[0]));
    pBias[1] = -(r1 * (hi1 * pScale[1]));
    pBias[2] = -(r2 * (hi2 * pScale[2]));
    pScale[0] = PostShading_F(pParams, 0xc70) * pScale[0];
    pScale[1] = PostShading_F(pParams, 0xc74) * pScale[1];
    pScale[2] = PostShading_F(pParams, 0xc78) * pScale[2];
    pBias[0] = PostShading_F(pParams, 0xc7c) + pBias[0];
    pBias[1] = PostShading_F(pParams, 0xc80) + pBias[1];
    pBias[2] = PostShading_F(pParams, 0xc84) + pBias[2];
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
    void* pGpu = NULL;
    void* pAlloc = *(void**)(g_1a75f30 + 0x560);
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

// @func 0x00b87310
// Depth-of-field style terms from the settings (three callers in TU 1337/1338): with t =
// s+0xc98 every pair of settings is blended as (1 - t) * a + t * b.  Writes *pScale (display
// width over s+0xe18 / 1000), pOut0 and three vectors; when g_181a770 bytes +0x210 and +0x211
// are both set the three vectors are rewritten in a second form whose terms are zeroed unless
// the flag (g_181a770 +0x171 and not s+0xe10, or g_181a770 +0x173 when g_172db10 byte +0x2d0 is
// set) holds.  The first argument is never read.  Roles of the terms UNRESOLVED [V].
void sub_0b87310(const void* pUnused, float* pOut0, float* pOut1, float* pOut2, float* pOut3, float* pScale,
                 const uint8_t* pSettings)
{
    (void)pUnused;
    const uint8_t* const s = pSettings;
    const float width = (float)g_179f820.field_08;
    const float scale = width / (PostShading_F(s, 0xe18) / 1000.0f);
    *pScale = scale;
    pOut0[0] = PostShading_F(s, 0xe24);
    pOut0[1] = PostShading_F(s, 0xe28);
    pOut0[2] = scale * (PostShading_F(s, 0xe58) / 1000.0f);
    pOut0[3] = scale * (PostShading_F(s, 0xe5c) / 1000.0f);

    const float t = PostShading_F(s, 0xc98);
    const float u = 1.0f - t;
    const float a = t * PostShading_F(s, 0xd00) + u * PostShading_F(s, 0xcc8);
    const float k = a * (g_181a770[0x210] != 0 ? 3.5f : 1.0f);
    const float b0 = u * PostShading_F(s, 0xce0) + t * PostShading_F(s, 0xd04);
    const float b1 = u * PostShading_F(s, 0xce4) + t * PostShading_F(s, 0xd08);
    const float b2 = u * PostShading_F(s, 0xce8) + t * PostShading_F(s, 0xd0c);
    const float b3 = u * PostShading_F(s, 0xcec) + t * PostShading_F(s, 0xd10);
    // x = (1 - t) * s+0xcf0.. + t * s+0xd14..; y pairs s+0xcfc / s+0xd20 and s+0xcf8 / s+0xd1c.
    const float x0 = u * PostShading_F(s, 0xcf0) + t * PostShading_F(s, 0xd14);
    const float x1 = u * PostShading_F(s, 0xcf4) + t * PostShading_F(s, 0xd18);
    const float y0 = u * PostShading_F(s, 0xcfc) + t * PostShading_F(s, 0xd20);
    const float y1 = u * PostShading_F(s, 0xcf8) + t * PostShading_F(s, 0xd1c);

    float d = x1 * 0.5f - y1 * 0.5f;
    if (d == 0.0f)
        d = -0.01f;
    const float kb0 = k * b0;
    const float kb1 = k * b1;
    const float kb2 = k * b2;
    const float kb3 = k * b3;
    const float half = (kb2 - kb1) * 0.5f;
    const float e0 = x0 - x1 == 0.0f ? -100.0f : 1.0f / (x0 - x1);
    const float e1 = y0 - y1 == 0.0f ? 100.0f : 1.0f / (y0 - y1);
    const float p = 1.0f / d;
    const float n = 1.0f / -d;
    const float h = -((x1 + y1) * 0.5f);
    pOut1[0] = e0;
    pOut1[1] = p;
    pOut1[2] = n;
    pOut1[3] = e1;
    pOut2[0] = e0 * -x1;
    pOut2[1] = p * h;
    pOut2[2] = n * h;
    pOut2[3] = e1 * -y1;
    pOut3[0] = kb1 - kb0;
    pOut3[1] = -kb1 - half;
    pOut3[2] = half;
    pOut3[3] = kb3 - kb2;

    if (g_181a770[0x210] == 0 || *(const uint16_t*)(g_181a770 + 0x210) < 0x100)
        return;
    bool flag = g_181a770[0x171] != 0 ? (s[0xe10] ^ 1) != 0 : false;
    if (((const uint8_t*)g_172db10)[0x2d0] != 0)
        flag = g_181a770[0x173] != 0;
    const float s2 = PostShading_F(s, 0xccc);
    float k0 = s2 * b0 * 1.5f * 12.0f;
    float k1 = s2 * b3 * 1.5f * 12.0f;
    // Here the second pair is not swapped: z0 = s+0xcf8 / s+0xd1c, z1 = s+0xcfc / s+0xd20.
    const float z0 = y1;
    const float z1 = y0;
    const float g0 = x0 != x1 ? k0 / (x0 - x1) : 0.0f;
    const float g1 = z0 != z1 ? k1 / (z1 - z0) : 0.0f;
    pOut1[0] = g0;
    pOut1[1] = g1;
    pOut1[2] = 0.0f;
    pOut1[3] = 0.0f;
    pOut2[0] = -x1 * g0;
    pOut2[1] = -z0 * g1;
    pOut2[2] = 0.0f;
    pOut2[3] = 0.0f;
    if (!flag) {
        k1 = 0.0f;
        k0 = 0.0f;
    }
    pOut3[0] = k0;
    pOut3[1] = k1;
    pOut3[2] = 0.0f;
    pOut3[3] = 0.0f;
}

// TU statics of 0xb87790 (.bss 0x1a76cc8..0x1a76cd7 after the shader name tables, .data
// 0x15383f8 = 50); only 0xb87790 references them [V xrefs].  Roles UNRESOLVED.
static float   g_1a76cc8;          // random value refreshed every s+0xdfc calls
static float   g_1a76ccc;          // second random value
static int32_t g_1a76cd0;          // call counter of that refresh
static int32_t g_1a76cd4;          // accumulator stepped by g_15383f8 (mode 4 only)
static int32_t g_15383f8 = 0x32;   // step; its sign flips at the bounds

// Object pointed to by g_1524a70 +0x08 (file-local overlay: only its slot 0 is used here, with
// no argument and a bool result [V 0xb88115..0xb8812a]).  Class UNRESOLVED.
class Unk_1524a70_08
{
public:
    virtual bool vf_00() = 0;
};

// Lerp toward 1 with weight t of two terms and a third: (q^2 / d, -1 / d, r, 0) with
// d = q^2 - p^2, p = (1 - t) + a t, q = (1 - t) + b t, r = (1 - t) + t c.  The division by d
// is unguarded [V 0xb87e81..0xb87edf, 0xb87f62..0xb87fc0].
static inline void PostShading_WriteFalloff(float* pOut, float t, float a, float b, float c)
{
    const float u = 1.0f - t;
    float p = u + a * t;
    float q = u + b * t;
    const float r = u + t * c;
    p = p * p;
    q = q * q;
    const float d = q - p;
    pOut[0] = q / d;
    pOut[1] = -1.0f / d;
    pOut[2] = r;
    pOut[3] = 0.0f;
}

// @func 0x00b87790
// Constant block (0x180 bytes, allocator +0x5e8) of the main post pass; returns its GPU
// address (caller 0xb8c520, right after UpdatePostProcessingCsConst).  pCam is passed but never
// read [V abi: rcx]; flags & 7 goes to word +0x160 and flags != 0 selects s+0xc88.  Terms come
// from the settings s, the settings block g = g_181a770, the screen size of g_179f820 and the
// listen-mode object.  Roles of the terms UNRESOLVED; constants as in the image [V].
void* sub_0b87790(uint8_t* pRender, Unk_GfxContext* pCtx, const uint8_t* pSettings,
                  const Unk_RenderCamera* pCam, uint32_t flags)
{
    (void)pCam;
    const uint8_t* const s = pSettings;
    const uint8_t* const g = g_181a770;
    void* pGpu = NULL;
    float* const c = (float*)sub_0b436b0((void**)(pRender + 0x5e8), 0x180, &pGpu);
    uint32_t* const cw = (uint32_t*)c;

    // Word +0x160: 8 when g_1526120 +0x54 is 0, the frame time is at most 0.1 and g +0x16d is
    // set (else 0), or'ed with flags & 7.  Word +0x164: bit 0 from sub_0ae08a0, bit 1 from the
    // listen mode, both gated by g +0x218.
    const float frameTime = PostShading_F(g_1524a70.field_18, 0x10);
    uint32_t bit8 = PostShading_U32(g_1526120, 0x54) == 0 ? 8 : 0;
    if (frameTime > 0.1f)
        bit8 = 0;
    if (g[0x16d] == 0)
        bit8 = 0;
    cw[0x160 / 4] = bit8 | (flags & 7);
    cw[0x164 / 4] = 0;
    const bool b0 = sub_0ae08a0(g_180cbc0);
    cw[0x164 / 4] |= (uint32_t)((g[0x218] != 0) & b0);
    const bool listen = ((const Unk_ListenMode*)g_178c858)->sub_0a9d5e0(0);
    cw[0x164 / 4] |= listen ? (uint32_t)g[0x218] * 2 : 0;

    // +0x70: (1, 0, 1, 0) when g +0x20e is set, else three terms of g +0x3fc..+0x404 (two
    // through powf with 2.2).
    const bool alt = g[0x20e] != 0;
    float v0, v1, v2;
    if (alt) {
        v0 = 1.0f;
        v1 = 0.0f;
        v2 = 1.0f;
    } else {
        v0 = (100.0f - PostShading_F(g, 0x3fc)) / 200.0f + 0.75f;
        v1 = powf(PostShading_F(g, 0x404) * 0.1f / 100.0f, 2.2f);
        v2 = powf(0.5f * PostShading_F(g, 0x400) / 100.0f + 0.5f, 2.2f);
    }
    c[0x1c] = v0;
    c[0x1d] = v1;
    c[0x1e] = v2;
    c[0x1f] = 0.0f;

    // +0x00..+0x4f: terms of s+0xaf4..+0xb14 (e = 2^s+0xb14).
    const float e = exp2f(PostShading_F(s, 0xb14));
    const float a = PostShading_F(s, 0xafc);
    const float b = PostShading_F(s, 0xb00);
    const float k = PostShading_F(s, 0xb04);
    const float d = PostShading_F(s, 0xb08);
    const float m5 = PostShading_F(s, 0xb0c);
    const float f = PostShading_F(s, 0xb10);
    const float w = alt ? PostShading_F(s, 0xaf8) : 0.98f;
    const float aw = a * w;
    const float num = d * m5 + w * (b * k + aw);
    const float den = d * f + w * (b + aw);
    float m = num / den - m5 / f;
    m = 1e-4f > m ? 1e-4f : m;   // vmaxss with 1e-4 first
    if (!alt && PostShading_F(s, 0xaf8) <= 0.0f)
        m = 1.0f;
    const float invM = 1.0f / m;
    const float ba = b / a;
    const float da = d / a;
    const float kM = k * invM;
    const float m5M = m5 * invM;
    const float e2 = e * e;
    c[0x00] = ba / e;
    c[0x01] = da * f / e2;
    c[0x02] = 0.0f;
    c[0x03] = 0.0f;
    c[0x04] = invM - m5M / f;
    c[0x05] = ba * (kM - invM) / e;
    c[0x06] = da * (m5M - f * invM) / e2;
    c[0x07] = 0.0f;
    c[0x08] = PostShading_U32(s, 0xaf4) == 1 ? 0.0f : 1.0f;
    c[0x09] = 1.0f;
    c[0x0a] = 0.0f;
    c[0x0b] = invM;
    c[0x0c] = ba;
    c[0x0d] = kM;
    c[0x0e] = da;
    c[0x0f] = m5M;
    c[0x10] = f;
    c[0x11] = e;
    c[0x12] = 0.0f;
    c[0x13] = 0.0f;

    c[0x20] = 0.0f;
    c[0x21] = PostShading_F(s, 0xd24);
    c[0x22] = 0.0f;
    c[0x23] = flags != 0 ? PostShading_F(s, 0xc88) : 0.0f;

    // +0x50: s+0xe48, the g_17a1290 +0x19b6 / +0x19b8 size over 4 (1.0 where 0), g +0x24.
    const uint32_t qw = *(const uint16_t*)(g_17a1290 + 0x19b6) >> 2;
    const uint32_t qh = *(const uint16_t*)(g_17a1290 + 0x19b8) >> 2;
    c[0x14] = PostShading_F(s, 0xe48);
    c[0x15] = qw ? (float)(int32_t)qw : 1.0f;
    c[0x16] = qh ? (float)(int32_t)qh : 1.0f;
    c[0x17] = PostShading_F(g, 0x24);
    c[0x18] = 0.0f;
    c[0x19] = PostShading_F(s, 0xbf4);
    c[0x1a] = PostShading_F(s, 0xbf8);
    c[0x1b] = PostShading_F(s, 0xbfc);

    // +0x90 / +0xa0: the scale and bias of sub_0b870b0, inline with the bias written as
    // offset - range * (hi * scale) [V 0xb87ba1..0xb87cd1].
    const float lo0 = PostShading_F(s, 0xc10) + PostShading_F(s, 0xc30);
    const float lo1 = PostShading_F(s, 0xc14) + PostShading_F(s, 0xc34);
    const float lo2 = PostShading_F(s, 0xc18) + PostShading_F(s, 0xc38);
    const float hi0 = PostShading_F(s, 0xc20) + PostShading_F(s, 0xc40);
    const float hi1 = PostShading_F(s, 0xc24) + PostShading_F(s, 0xc44);
    const float hi2 = PostShading_F(s, 0xc28) + PostShading_F(s, 0xc48);
    const float r0 = PostShading_F(s, 0xc50);
    const float r1 = PostShading_F(s, 0xc54);
    const float r2 = PostShading_F(s, 0xc58);
    const float sc0 = lo0 != hi0 ? r0 / (lo0 - hi0) : 0.0f;
    const float sc1 = lo1 != hi1 ? r1 / (lo1 - hi1) : 0.0f;
    const float sc2 = lo2 != hi2 ? r2 / (lo2 - hi2) : 0.0f;
    c[0x24] = sc0 * PostShading_F(s, 0xc70);
    c[0x25] = sc1 * PostShading_F(s, 0xc74);
    c[0x26] = sc2 * PostShading_F(s, 0xc78);
    c[0x27] = PostShading_F(s, 0xd7c);
    c[0x28] = PostShading_F(s, 0xc7c) - r0 * (hi0 * sc0);
    c[0x29] = PostShading_F(s, 0xc80) - r1 * (hi1 * sc1);
    c[0x2a] = PostShading_F(s, 0xc84) - r2 * (hi2 * sc2);
    c[0x2b] = 0.0f;

    // +0xb0 / +0xc0: from s+0xdd4..+0xde8 when s+0xdd0 is set (lanes 0..2 blended toward 1 by
    // t = s+0xdd4, the last two only scaled by t), else from g +0x1a0..+0x1b0.
    const uint32_t useS = PostShading_U32(s, 0xdd0);
    const float g770 = PostShading_F(g, 0x770);
    const float g774 = PostShading_F(g, 0x774);
    float x0, x1, x4, x2, x3;
    if (useS) {
        const float t = PostShading_F(s, 0xdd4);
        const float u = 1.0f - t;
        x0 = u + t * PostShading_F(s, 0xdd8);
        x1 = u + t * PostShading_F(s, 0xddc);
        x4 = u + t * PostShading_F(s, 0xde0);
        x2 = t * PostShading_F(s, 0xde4);
        x3 = t * PostShading_F(s, 0xde8);
    } else {
        x0 = PostShading_F(g, 0x1a0);
        x1 = PostShading_F(g, 0x1a4);
        x4 = PostShading_F(g, 0x1a8);
        x2 = PostShading_F(g, 0x1ac);
        x3 = PostShading_F(g, 0x1b0);
    }
    if (useS == 0 && g[0x19c] == 0) {
        c[0x2c] = 1.0f;
        c[0x2d] = 0.0f;
        c[0x2e] = 1.0f;
        c[0x2f] = 0.0f;
        c[0x30] = 0.0f;
        c[0x31] = 0.0f;
    } else {
        const float p2 = x0 * x0;
        const float q2 = x1 * x1;
        float dd = q2 - p2;
        dd = dd > 0.001f ? dd : 0.001f;   // vmaxss with 0.001 second
        c[0x2c] = q2 / dd;
        c[0x2d] = -1.0f / dd;
        c[0x2e] = x4;
        c[0x2f] = 0.0f;
        c[0x30] = -0.5f - x2;
        c[0x31] = -0.5f - x3;
    }
    c[0x32] = g770;
    c[0x33] = g774;

    // +0xd0..+0x10f: two falloff vectors of g +0x778.. and +0x794.. ((1, 0, 1, 0) and
    // (0, 0, 1, 0) when both their terms are 0), negated g +0x78c / +0x790 with cos / sin of
    // g +0x788 degrees, and -0.5 - g +0x7a4 / +0x7a8.
    const float ang = PostShading_F(g, 0x788) * 0.0174532924f;
    const float cosA = cosf(ang);
    const float sinA = sinf(ang);
    if (PostShading_F(g, 0x77c) == 0.0f && PostShading_F(g, 0x780) == 0.0f) {
        c[0x34] = 1.0f;
        c[0x35] = 0.0f;
        c[0x36] = 1.0f;
        c[0x37] = 0.0f;
    } else {
        PostShading_WriteFalloff(&c[0x34], PostShading_F(g, 0x778), PostShading_F(g, 0x77c),
                                 PostShading_F(g, 0x780), PostShading_F(g, 0x784));
    }
    c[0x38] = -PostShading_F(g, 0x78c);
    c[0x39] = -PostShading_F(g, 0x790);
    c[0x3a] = cosA;
    c[0x3b] = sinA;
    if (PostShading_F(g, 0x798) == 0.0f && PostShading_F(g, 0x79c) == 0.0f) {
        c[0x3c] = 0.0f;
        c[0x3d] = 0.0f;
        c[0x3e] = 1.0f;
        c[0x3f] = 0.0f;
    } else {
        PostShading_WriteFalloff(&c[0x3c], PostShading_F(g, 0x794), PostShading_F(g, 0x798),
                                 PostShading_F(g, 0x79c), PostShading_F(g, 0x7a0));
    }
    c[0x40] = -0.5f - PostShading_F(g, 0x7a4);
    c[0x41] = -0.5f - PostShading_F(g, 0x7a8);
    c[0x42] = 0.0f;
    c[0x43] = 0.0f;

    // +0x110: cos / width and sin / height of g +0x76c turns; +0x120: g +0x75c..+0x768.
    const uint32_t width = g_179f820.field_08;
    const uint32_t height = g_179f820.field_0c;
    const float ang2 = PostShading_F(g, 0x76c) * 6.28318548f;
    const float fw = (float)width;
    const float cosB = cosf(ang2) / fw;
    const float fh = (float)height;
    const float sinB = sinf(ang2) / fh;
    c[0x44] = cosB;
    c[0x45] = sinB;
    c[0x46] = 0.0f;
    c[0x47] = 0.0f;
    c[0x48] = PostShading_F(g, 0x75c);
    c[0x49] = PostShading_F(g, 0x760);
    c[0x4a] = PostShading_F(g, 0x764);
    c[0x4b] = PostShading_F(g, 0x768);

    float on = 0.0f;
    if (PostShading_F(s, 0xb30) > 0.5f) {
        on = 0.0f;
        if (g[0x6e1] == 0)
            on = 1.0f;
    }
    c[0x4c] = on;
    c[0x4d] = 0.96875f;
    c[0x4e] = 0.015625f;
    c[0x4f] = 0.0f;

    // Two random values refreshed every s+0xdfc calls while s+0xdf8 is set (and the frame
    // time +0x60 is not 0, or slot 0 of the g_1524a70 +0x08 object returns true).
    const uint64_t rnd = *(const uint64_t*)(s + 0xdf8);
    if ((uint32_t)rnd != 0) {
        bool run = true;
        if (PostShading_F(g_1524a70.field_18, 0x60) == 0.0f)
            run = (*(Unk_1524a70_08**)((uint8_t*)&g_1524a70 + 0x08))->vf_00();
        if (run) {
            const int32_t n = g_1a76cd0;
            g_1a76cd0 = n + 1;
            if (!(n < (int32_t)(rnd >> 32))) {
                g_1a76cd0 = 0;
                g_1a76cc8 = sub_0c6f700();
                g_1a76ccc = sub_0c6f700();
            }
        }
    }

    float blur = PostShading_F(s, 0xdf0);
    if (((const uint8_t*)&g_1524a70)[0xd8] != 0)
        blur *= 1.5f;
    blur = blur > 0.001f ? blur : 0.001f;   // vmaxss with 0.001 second
    c[0x50] = fw * 0.0078125f / blur;
    c[0x51] = fh * 0.0078125f / blur;
    c[0x52] = g_1a76cc8;
    c[0x53] = g_1a76ccc;
    c[0x54] = PostShading_F(s, 0xdf4);
    c[0x55] = PostShading_F(g_178c858, 0x20);
    c[0x56] = PostShading_U32(s, 0xdec) != 0 ? 1.0f : 0.0f;
    c[0x57] = 1.0f;
    c[0x5a] = 1.0f / fw;
    c[0x5b] = 1.0f / fh;

    const uint32_t mode = g[0x7d2] != 0 ? PostShading_U32(g, 0x7ec) : 0;
    cw[0x170 / 4] = mode;
    cw[0x174 / 4] = PostShading_U32(g, 0x7f4);
    cw[0x178 / 4] = PostShading_U32(s, 0xb28);
    // Mode 4: the accumulator steps by g_15383f8; above 0x1900 it is set to 0xc7f and the step
    // made negative, at or below -0xc81 it is reset to 0 and the step made positive.  The bounds
    // are asymmetric in the image [V 0xb8827f..0xb88320].
    int32_t acc;
    if (mode == 4) {
        const int32_t step = g_15383f8;
        acc = g_1a76cd4 + step;
        g_1a76cd4 = acc;
        if (acc >= 0x1901) {
            g_1a76cd4 = 0xc7f;
            g_15383f8 = -(step < 0 ? -step : step);
            acc = 0xc7f;
        } else if (acc <= -0xc81) {
            g_1a76cd4 = 0;
            g_15383f8 = step < 0 ? -step : step;
            acc = 0;
        }
    } else {
        acc = g_1a76cd4;
    }
    c[0x5f] = (float)acc;
    sub_0b437d0((void**)(pRender + 0x5e8), pCtx, c, 0x180);
    return pGpu;
}

// @func 0x00b88330
// Constant block (0x60 bytes, allocator +0x5f8) from the settings and the camera; returns its
// GPU address.  No callers in the image.  Vectors: (+-1 by settings +0x514, s+0x524, camera
// +0x234, s+0x528), (s+0x518, s+0x51c, s+0x520, camera +0x224), the near / far terms of
// 0xb87220 with 5.0 and s+0x544, (m_000[0][1] / m_080[0][0], m_000[1][1] / m_080[1][1],
// m_000[2][1], m_000[3][1]), s+0x0c times s+0x00..+0x08 with s+0x52c, then g_179f820 +0x60 and
// its reciprocal (no zero test here, unlike 0xb87220) [V].
void* sub_0b88330(uint8_t* pRender, Unk_GfxContext* pCtx, const uint8_t* pSettings,
                  const Unk_RenderCamera* pCam)
{
    void* pGpu = NULL;
    float* const c = (float*)sub_0b436b0((void**)(pRender + 0x5f8), 0x60, &pGpu);
    const float* const m = (const float*)pCam;
    const float invX = PostShading_Rcp(m[0x80 / 4]);
    const float invY = PostShading_Rcp(m[0x94 / 4]);
    const float near = m[0x248 / 4];
    const float far = m[0x24c / 4];
    const float k = PostShading_F(pSettings, 0x0c);
    // The original captures all three products before the first store.
    const float red = k * PostShading_F(pSettings, 0x00);
    const float green = k * PostShading_F(pSettings, 0x04);
    const float blue = k * PostShading_F(pSettings, 0x08);

    c[0] = PostShading_U32(pSettings, 0x514) != 0 ? 1.0f : -1.0f;
    c[1] = PostShading_F(pSettings, 0x524);
    c[2] = m[0x234 / 4];
    c[3] = PostShading_F(pSettings, 0x528);
    c[4] = PostShading_F(pSettings, 0x518);
    c[5] = PostShading_F(pSettings, 0x51c);
    c[6] = PostShading_F(pSettings, 0x520);
    c[7] = m[0x224 / 4];
    const float invNear = 1.0f / near;
    c[8] = 1.0f / far - invNear;
    c[9] = invNear;
    c[10] = 5.0f;
    c[11] = PostShading_F(pSettings, 0x544);
    _mm_storeu_ps(c + 12, _mm_setr_ps(invX * m[0x04 / 4], invY * m[0x14 / 4],
                                     m[0x24 / 4], m[0x34 / 4]));
    c[16] = red;
    c[17] = green;
    c[18] = blue;
    c[19] = PostShading_F(pSettings, 0x52c);
    const uint32_t n = g_179f820.field_60;
    *(uint32_t*)&c[20] = n;
    c[21] = 1.0f / (float)n;
    sub_0b437d0((void**)(pRender + 0x5f8), pCtx, c, 0x60);
    return pGpu;
}

#define POST_SHADING_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/post/post-shading-win.cpp"

// @func 0x00b88550
// Compute-shader constant block (0x80 bytes, allocator +0x5f0) for the display size (the
// g_17a1290 +0x1a6 / +0x1a8 size, 1 where a size is 0); returns its GPU address.  The words
// +0x00..+0x1f and +0x70..+0x77 are written by sub_0b84df0 or not at all [I]; +0x4c, +0x74 and
// +0x7c are never written here.  Asserts that the width is a multiple of 16 and continues.
void* UpdatePostProcessingCsConst(uint8_t* pRender, Unk_GfxContext* pCtx, const uint8_t* pSettings,
                                  const Unk_RenderCamera* pCam)
{
    const Unk_RenderTargetMgr* const pMgr = (const Unk_RenderTargetMgr*)g_17a1290;
    uint32_t w = pMgr->m_colors[4].m_width;
    const uint32_t h0 = pMgr->m_colors[4].m_height;
    // The height is kept as the high word of a 64-bit (w, h) pair [V 0xb8856f..0xb885c1].
    const uint32_t h = h0 ? h0 : 1;
    if (w == 0)
        w = 1;

    void* pGpu = NULL;
    uint8_t* const c = (uint8_t*)sub_0b436b0((void**)(pRender + 0x5f0), 0x80, &pGpu);
    sub_0b84df0(g_1a75af0, c, pSettings, 1);
    *(uint32_t*)(c + 0x60) = PostShading_U32(pSettings, 0xe14);
    float f64 = 0.0f;
    if (g_181a770[0x171] != 0 && pSettings[0xe10] == 0)
        f64 = (float)w / (PostShading_F(pSettings, 0xe18) / 1000.0f);
    *(float*)(c + 0x64) = f64;
    *(float*)(c + 0x68) = PostShading_F(pSettings, 0xe1c) / 1000.0f;
    *(uint32_t*)(c + 0x6c) = PostShading_U32(pSettings, 0xe20);

    const float fw = (float)w;
    const float fh = (float)h;
    const float sw = fw * 0.5f;
    const float sh = fh * 0.5f;
    *(float*)(c + 0x20) = 1.0f / sw;
    *(float*)(c + 0x24) = 1.0f / sh;
    *(float*)(c + 0x28) = 1.0f / (sw * sh);
    RECON_ASSERT((w & 0xf) == 0, "displaySize.m_w % 16 == 0", POST_SHADING_FILE,
                 "UpdatePostProcessingCsConst", 0x4fc);

    const uint8_t* const pFrame = (const uint8_t*)g_1524a70.field_18;
    *(float*)(c + 0x30) = PostShading_F(pFrame, 0x31c) / fw;
    *(float*)(c + 0x34) = PostShading_F(pFrame, 0x320) / fh;
    *(uint32_t*)(c + 0x38) = ((h + 0xf) >> 4) * (w >> 4);
    *(uint32_t*)(c + 0x3c) = w >> 4;
    const float g180 = PostShading_F(g_181a770, 0x180);
    const float range = 1.0f / (PostShading_F(g_181a770, 0x184) - g180);
    *(float*)(c + 0x40) = range;
    *(float*)(c + 0x44) = -(range * g180);
    *(float*)(c + 0x48) = g_181a770[0x17f] != 0 ? 1.0f : 0.0f;
    const float invNear = 1.0f / pCam->m_248;
    *(float*)(c + 0x50) = 1.0f / pCam->m_24c - invNear;
    *(float*)(c + 0x54) = invNear;
    *(uint32_t*)(c + 0x58) = (w + 7) >> 3;
    *(uint32_t*)(c + 0x5c) = ((h + 7) >> 3) * ((w + 7) >> 3);
    *(uint32_t*)(c + 0x78) = h >> 3;
    sub_0b437d0((void**)(pRender + 0x5f0), pCtx, c, 0x80);
    return pGpu;
}

// @func 0x00b88800
// Constant block (0x80 bytes allocated, 0x40 uploaded; allocator +0x600) of tile counts for the
// g_17a1290 +0x1a6 / +0x1a8 size (1 where a size is 0) and depth terms from g_181a770
// +0x120..+0x128; returns its GPU address.  Words +0x18, +0x1c and +0x2c are not written [V].
void* sub_0b88800(uint8_t* pRender, Unk_GfxContext* pCtx)
{
    const Unk_RenderTargetMgr* const pMgr = (const Unk_RenderTargetMgr*)g_17a1290;
    int32_t w = pMgr->m_colors[4].m_width;
    int32_t h = pMgr->m_colors[4].m_height;
    if (w == 0)
        w = 1;
    if (h == 0)
        h = 1;
    const int32_t tx8 = (w + 7) >> 3;
    const int32_t tx128 = (w + 0x7f) >> 7;
    const int32_t tiles8 = ((h + 7) >> 3) * tx8;
    const int32_t tiles64 = ((h + 0x3f) >> 6) * tx128;

    void* pGpu = NULL;
    uint8_t* const c = (uint8_t*)sub_0b436b0((void**)(pRender + 0x600), 0x80, &pGpu);
    *(uint32_t*)(c + 0x00) = tx8;
    *(uint32_t*)(c + 0x04) = tiles8;
    *(uint32_t*)(c + 0x08) = tx128;
    *(uint32_t*)(c + 0x0c) = tiles64;
    *(uint32_t*)(c + 0x10) = (tiles64 + 0x3f) >> 6;
    const int32_t quads = ((w + 3) >> 2) * ((h + 3) >> 2);
    *(uint32_t*)(c + 0x14) = (uint32_t)((float)quads * (PostShading_F(g_181a770, 0x128) / 100.0f));
    *(float*)(c + 0x20) = 1.0f / (float)w;
    *(float*)(c + 0x24) = 1.0f / (float)h;
    *(float*)(c + 0x28) = PostShading_F(g_181a770, 0x128) / 100.0f;
    const float g120 = PostShading_F(g_181a770, 0x120);
    const float range = 1.0f / (PostShading_F(g_181a770, 0x124) - g120);
    *(float*)(c + 0x30) = range;
    *(float*)(c + 0x34) = -(range * PostShading_F(g_181a770, 0x120));
    *(float*)(c + 0x38) = PostShading_F(g_181a770, 0x124) - PostShading_F(g_181a770, 0x120);
    *(uint32_t*)(c + 0x3c) = PostShading_U32(g_181a770, 0x120);
    sub_0b437d0((void**)(pRender + 0x600), pCtx, c, 0x40);
    return pGpu;
}

// Release and free the Unk_PostBuffer held in a slot of g_1a75f30 and clear the slot (the
// release of sub_0b854f0, inline) [V 0xb88b76..0xb88be3, repeated for 21 slots].
static inline void PostShading_DeleteBuffer(uint8_t* pRender, uint32_t offset)
{
    Unk_PostBuffer* const p = *(Unk_PostBuffer**)(pRender + offset);
    if (p) {
        PostBuffer_Release(p);
        delete p;
        *(Unk_PostBuffer**)(pRender + offset) = NULL;
    }
}

// @func 0x00b889a0
// Release the post-shading resources (caller 0xa86e80): free the shader record table at +0x7d0
// (sub_0c81070) and clear it, release the constant buffers +0x508..+0x6e8 through sub_0b43570 in
// the image's order, delete the Unk_PostBuffer objects of 21 slots (+0x6f8..+0x7c8), then
// release the view at +0x7d8 (tail call) [V].  +0x6d0, +0x6d8 and +0x6e0 (the allocators of
// 0xb89a50, 0xb89680 and 0xb8a4f0) are not released here, as in the image [V].
void sub_0b889a0(uint8_t* pRender)
{
    if (*(void**)(pRender + 0x7d0)) {
        sub_0c81070(*(void**)(pRender + 0x7d0));
        *(void**)(pRender + 0x7d0) = NULL;
    }
    sub_0b43570((void**)(pRender + 0x508));
    sub_0b43570((void**)(pRender + 0x518));
    sub_0b43570((void**)(pRender + 0x510));
    sub_0b43570((void**)(pRender + 0x550));
    for (uint32_t off = 0x520; off <= 0x548; off += 8)
        sub_0b43570((void**)(pRender + off));
    for (uint32_t off = 0x558; off <= 0x570; off += 8)
        sub_0b43570((void**)(pRender + off));
    sub_0b43570((void**)(pRender + 0x6b0));
    for (uint32_t off = 0x580; off <= 0x598; off += 8)
        sub_0b43570((void**)(pRender + off));
    sub_0b43570((void**)(pRender + 0x578));
    for (uint32_t off = 0x5a0; off <= 0x618; off += 8)
        sub_0b43570((void**)(pRender + off));
    PostShading_DeleteBuffer(pRender, 0x750);
    for (uint32_t off = 0x620; off <= 0x6a8; off += 8)
        sub_0b43570((void**)(pRender + off));
    for (uint32_t off = 0x6b8; off <= 0x6c8; off += 8)
        sub_0b43570((void**)(pRender + off));
    sub_0b43570((void**)(pRender + 0x6f0));
    sub_0b43570((void**)(pRender + 0x6e8));
    PostShading_DeleteBuffer(pRender, 0x6f8);
    PostShading_DeleteBuffer(pRender, 0x720);
    PostShading_DeleteBuffer(pRender, 0x700);
    PostShading_DeleteBuffer(pRender, 0x708);
    PostShading_DeleteBuffer(pRender, 0x710);
    PostShading_DeleteBuffer(pRender, 0x718);
    PostShading_DeleteBuffer(pRender, 0x770);
    PostShading_DeleteBuffer(pRender, 0x778);
    PostShading_DeleteBuffer(pRender, 0x780);
    PostShading_DeleteBuffer(pRender, 0x788);
    PostShading_DeleteBuffer(pRender, 0x790);
    PostShading_DeleteBuffer(pRender, 0x758);
    PostShading_DeleteBuffer(pRender, 0x760);
    PostShading_DeleteBuffer(pRender, 0x768);
    PostShading_DeleteBuffer(pRender, 0x798);
    PostShading_DeleteBuffer(pRender, 0x7a0);
    PostShading_DeleteBuffer(pRender, 0x7b0);
    PostShading_DeleteBuffer(pRender, 0x7b8);
    PostShading_DeleteBuffer(pRender, 0x7c0);
    PostShading_DeleteBuffer(pRender, 0x7c8);
    sub_0b41620((void**)(pRender + 0x7d8));
}

// @func 0x00b89680
// Constant block (0xb0 bytes, allocator +0x6d8) of the 0xb8a3d0 pass; returns its GPU address.
// S = the view's settings (+0x10), Q = sub_0abb430's floats, camera from sub_0abb180 [V].
void* sub_0b89680(uint8_t* pRender, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView)
{
    const uint8_t* const s = (const uint8_t*)pView->m_10;
    const float* const q = sub_0abb430(pView);
    const Unk_RenderCamera* const pCam = sub_0abb180(pView);
    void* pGpu = NULL;
    float* const c = (float*)sub_0b436b0((void**)(pRender + 0x6d8), 0xb0, &pGpu);
    PostShading_WriteCamera(c, pCam);

    const float s4c8 = PostShading_F(s, 0x4c8);
    c[0x24] = PostShading_F(s, 0x4cc);
    c[0x25] = PostShading_F(s, 0x4fc) * 0.0174532924f;   // degrees to radians
    c[0x26] = -1.0f / s4c8;
    c[0x27] = PostShading_F(s, 0x4c4) / s4c8 + 1.0f;
    const float s50c = PostShading_F(s, 0x50c);
    c[0x28] = s50c * PostShading_F(s, 0x480);
    c[0x29] = s50c * PostShading_F(s, 0x484);
    c[0x2a] = s50c * PostShading_F(s, 0x488);
    c[0x2b] = PostShading_F(s, 0x4a8);
    const float s4d0 = PostShading_F(s, 0x4d0);
    const float s4d4 = PostShading_F(s, 0x4d4);
    const float s4d8 = PostShading_F(s, 0x4d8);
    c[0x1c] = 1.0f / s4d0;
    c[0x1d] = 1.0f / s4d4;
    c[0x1e] = 1.0f / s4d8;
    c[0x1f] = 0.0f;
    c[0x20] = q[3] / s4d0;
    c[0x21] = q[4] / s4d4;
    c[0x22] = q[5] / s4d8;
    c[0x23] = 0.0f;
    // Columns 0..2 of the camera matrix scaled by 1 / s+0x4ac..+0x4b4, with q[0..2] added to w
    // first (read back from the block) [V 0xb898f2..0xb89a2a].
    static const uint32_t kDiv[3] = { 0x4ac, 0x4b0, 0x4b4 };
    for (uint32_t i = 0; i < 3; ++i) {
        const float r = PostShading_Rcp(PostShading_F(s, kDiv[i]));
        const float* const col = &c[4 + i * 4];
        float* const pOut = &c[0x10 + i * 4];
        const float x = col[0], y = col[1], z = col[2], w = col[3];
        pOut[0] = x * r;
        pOut[1] = y * r;
        pOut[2] = z * r;
        pOut[3] = (w + q[i]) * r;
    }
    sub_0b437d0((void**)(pRender + 0x6d8), pCtx, c, 0xb0);
    return pGpu;
}

// Direction from two angles in degrees: (cos a cos b, sin b, sin a cos b, 0); the calls run
// cos b, cos a, sin b, sin a [V 0xb89d1e..0xb89daf].
static inline void PostShading_WriteDir(float* pOut, float degA, float degB)
{
    const float a = 0.0174532924f * degA;
    const float b = 0.0174532924f * degB;
    const float cosB = cosf(b);
    const float x = cosf(a) * cosB;
    const float y = sinf(b);
    const float z = sinf(a) * cosB;
    pOut[0] = x;
    pOut[1] = y;
    pOut[2] = z;
    pOut[3] = 0.0f;
}

// @func 0x00b89a50
// Constant block (0x110 bytes, allocator +0x6d0) of the 0xb8a140 pass; returns its GPU
// address.  Two sets of terms from the settings (+0x480..+0x50c and +0x7e0..+0x870), each with
// a direction from two angles; 1.20112 and pi are image constants [V].
void* sub_0b89a50(uint8_t* pRender, Unk_GfxContext* pCtx, const uint8_t* pSettings,
                  const Unk_RenderCamera* pCam)
{
    const uint8_t* const s = pSettings;
    void* pGpu = NULL;
    float* const c = (float*)sub_0b436b0((void**)(pRender + 0x6d0), 0x110, &pGpu);
    PostShading_WriteCamera(c, pCam);
    c[0x10] = pCam->m_230.m[0];
    c[0x11] = pCam->m_230.m[1];
    c[0x12] = pCam->m_230.m[2];
    c[0x13] = 1.0f;

    const float d494 = PostShading_F(s, 0x494) / 1.2011224031448364f;
    const float s49c = PostShading_F(s, 0x49c);
    c[0x14] = 1.0f / d494;
    c[0x15] = -PostShading_F(s, 0x490) / d494;
    c[0x16] = -1.0f / s49c;
    c[0x17] = PostShading_F(s, 0x498) / s49c + 1.0f;

    const float s4c8 = PostShading_F(s, 0x4c8);
    const float k0 = PostShading_F(s, 0x4fc) * 0.0174532924f;
    c[0x18] = PostShading_F(s, 0x4cc);
    c[0x19] = k0;
    c[0x1a] = -1.0f / s4c8;
    c[0x1b] = PostShading_F(s, 0x4c4) / s4c8 + 1.0f;
    const float s50c = PostShading_F(s, 0x50c);
    c[0x1c] = s50c * PostShading_F(s, 0x480);
    c[0x1d] = s50c * PostShading_F(s, 0x484);
    c[0x1e] = s50c * PostShading_F(s, 0x488);
    c[0x1f] = PostShading_F(s, 0x4a8);
    const float s510 = PostShading_F(s, 0x510);
    c[0x20] = s510 * PostShading_F(s, 0x4f0);
    c[0x21] = s510 * PostShading_F(s, 0x4f4);
    c[0x22] = s510 * PostShading_F(s, 0x4f8);
    c[0x23] = PostShading_Rcp(PostShading_F(s, 0x500) * (3.14159274f - k0));
    PostShading_WriteDir(&c[0x24], PostShading_F(s, 0x504), PostShading_F(s, 0x508));

    const float f = PostShading_F(s, 0x48c) == 1.0f ? PostShading_F(s, 0x4a0) : 0.0f;
    const float fm = f * PostShading_F(s, 0x4e8);
    const float m = fm < 1.0f ? fm : 1.0f;     // vminps with a vector of 1.0
    const float oneMinusM = 1.0f - m;
    c[0x28] = f;
    c[0x29] = 1.0f - f;
    c[0x2a] = m;
    c[0x2b] = oneMinusM;
    // Read back from the block: camera y, then the +0x68 / +0x6c terms.
    float t = c[0x11] * c[0x1a] + c[0x1b];
    t = t > 0.0f ? t : 0.0f;
    float v = 1.0f - (expf(-(t * t)) * m + oneMinusM);
    v = v > 0.0f ? v : 0.0f;
    v = v < 1.0f ? v : 1.0f;
    c[0x2c] = v;
    c[0x2d] = 0.0f;
    c[0x2e] = 0.0f;
    c[0x2f] = 0.0f;

    // UNRESOLVED: lane 1 multiplies -s+0x7f0 by the block's word +0xc0 as it was before this
    // write (the image reads it back before storing lane 0) [V 0xb89edc].
    const float old30 = c[0x30];
    const float d7f4 = PostShading_F(s, 0x7f4) / 1.2011224031448364f;
    const float s7fc = PostShading_F(s, 0x7fc);
    const float s7ec = PostShading_F(s, 0x7ec);
    c[0x30] = 1.0f / d7f4;
    c[0x31] = old30 * -PostShading_F(s, 0x7f0);
    c[0x32] = -1.0f / s7fc;
    c[0x33] = PostShading_F(s, 0x7f8) / s7fc + 1.0f;

    if (1.0f > s7ec || PostShading_U32(g_181a770, 0x348) != 0) {
        c[0x34] = 0.0f;
        c[0x35] = 1.0f;
    } else {
        const float s800 = PostShading_F(s, 0x800);
        c[0x34] = s800;
        c[0x35] = 1.0f - s800;
    }
    const float k1 = PostShading_F(s, 0x85c) * 0.0174532924f;
    c[0x36] = 0.0f;
    c[0x37] = k1;
    const float s86c = PostShading_F(s, 0x86c);
    c[0x38] = s86c * PostShading_F(s, 0x7e0);
    c[0x39] = s86c * PostShading_F(s, 0x7e4);
    c[0x3a] = s86c * PostShading_F(s, 0x7e8);
    c[0x3b] = s7ec;
    const float s870 = PostShading_F(s, 0x870);
    c[0x3c] = s870 * PostShading_F(s, 0x850);
    c[0x3d] = s870 * PostShading_F(s, 0x854);
    c[0x3e] = s870 * PostShading_F(s, 0x858);
    c[0x3f] = PostShading_Rcp(PostShading_F(s, 0x860) * (3.14159274f - k1));
    PostShading_WriteDir(&c[0x40], PostShading_F(s, 0x864), PostShading_F(s, 0x868));
    sub_0b437d0((void**)(pRender + 0x6d0), pCtx, c, 0x110);
    return pGpu;
}

// @func 0x00b8a140
// Full-screen pass: render states, target set 0 with the depth of set 0 or 8, the surfaces of
// sets 151 and 152, three textures, constants from 0xb89a50, technique 0x7f..0x86 chosen by
// settings +0x4a8 (> 1e-4), +0x10ea and +0x10e4 [V].
void sub_0b8a140(uint8_t* pRender, Unk_GfxContext* pCtx, const uint8_t* pSettings,
                 const Unk_RenderCamera* pCam)
{
    Unk_RenderTargetMgr* const pMgr = (Unk_RenderTargetMgr*)g_17a1290;
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[6], NULL, NULL, 0xff);
    sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, false);

    bool b = pSettings[0x10e9] == 0 && !(PostShading_F(pSettings, 0x10d0) > 0.5f);
    if (pSettings[0x10ea] != 0)
        b = true;
    sub_0b30a70(pCtx, pMgr->m_sets[b ? 0 : 8].m_depth->m_surfaces, 0, 1, false);

    for (uint32_t i = 0; i < pMgr->m_sets[151].m_count; ++i) {
        const Unk_RtColorTarget* const t = pMgr->m_sets[151].m_targets[i];
        if (t)
            sub_0b309c0(pCtx, t->m_surfaces, i, 0);
    }
    for (uint32_t i = 0; i < pMgr->m_sets[152].m_count; ++i) {
        const Unk_RtColorTarget* const t = pMgr->m_sets[152].m_targets[i];
        if (t)
            sub_0b309c0(pCtx, t->m_surfaces, i, 0);
    }

    uint32_t depth = 2;
    if (b)
        depth = PostShading_F(pSettings, 0x4ec) > 0.5f ? 0x16 : 1;
    void* textures[3] = { pMgr->m_depths[depth].m_views[0], pMgr->m_colors[162].m_view,
                          pMgr->m_colors[163].m_view };
    SetPsTextures(pCtx, 0, 3, textures);
    void* pCb = sub_0b89a50(pRender, pCtx, pSettings, pCam);
    SetPsConstantBuffers(pCtx, 0, 1, &pCb);

    const bool alt = pSettings[0x10ea] != 0;
    const uint32_t mode = PostShading_U32(pSettings, 0x10e4);
    uint32_t technique;
    if (!(1e-4f >= PostShading_F(pSettings, 0x4a8))) {
        if (alt)
            technique = mode == 0 ? 0x86 : 0x84;
        else
            technique = mode != 0 ? 0x82 : 0x80;
    } else {
        if (alt)
            technique = mode == 0 ? 0x85 : 0x83;
        else
            technique = mode != 0 ? 0x81 : 0x7f;
    }
    sub_0b90ea0(g_1a79368, pCtx, technique, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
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

// @func 0x00b8a4f0
// Constant block (0xe0 bytes, allocator +0x6e0) of the 0xb8a7b0 pass; returns its GPU address.
// The camera part as in 0xb89680; then entry m_780 of the table at +0x420 of sub_0abb420's
// object (0x1fa0 entries; NULL when the index is out of range or there is no table, and then
// dereferenced anyway, as in the image); its matrix at +0xc8 adds columns 0, 1 and 3 when
// present; depth terms from g_181a770 +0x710..+0x720 [V].
void* sub_0b8a4f0(uint8_t* pRender, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView,
                  const Unk_RenderCamera* pCam)
{
    void* pGpu = NULL;
    float* const c = (float*)sub_0b436b0((void**)(pRender + 0x6e0), 0xe0, &pGpu);
    PostShading_WriteCamera(c, pCam);

    const Unk_0a65ea0Obj* const pObj = sub_0abb420(pView);
    const uint32_t index = (uint32_t)pObj->m_780;
    const uint8_t* pEntry = NULL;
    if (index < 0x1fa0) {
        const uint8_t* const* const pTable = *(const uint8_t* const* const*)((const uint8_t*)pObj + 0x420);
        if (pTable)
            pEntry = pTable[index];
    }
    const float* const e = (const float*)pEntry;
    for (uint32_t i = 0; i < 4; ++i) {
        c[0x10 + i] = e[0xf0 / 4 + i];
        c[0x1c + i] = e[0x100 / 4 + i];
    }
    c[0x18] = 0.0f - e[0x20 / 4];
    c[0x19] = 0.0f - e[0x24 / 4];
    c[0x1a] = 0.0f - e[0x28 / 4];
    c[0x1b] = 0.0f;
    const float scale = PostShading_F(pView->m_10, 0x1fc);
    for (uint32_t i = 0; i < 4; ++i) {
        c[0x34 + i] = scale * e[0x10 / 4 + i];
        c[0x14 + i] = e[0x40 / 4 + i];
    }
    const float* const pMat = *(const float* const*)(pEntry + 0xc8);
    if (pMat) {
        for (uint32_t row = 0; row < 4; ++row) {
            c[0x20 + row] = pMat[row * 4 + 0];
            c[0x24 + row] = pMat[row * 4 + 1];
            c[0x28 + row] = pMat[row * 4 + 3];
        }
    }

    const float g720 = PostShading_F(g_181a770, 0x720);
    c[0x30] = g720;
    c[0x31] = 0.0f;
    c[0x32] = 0.0f;
    c[0x33] = 0.0f;
    const float g710 = PostShading_F(g_181a770, 0x710);
    const float g714 = PostShading_F(g_181a770, 0x714);
    c[0x2c] = g720 * g710 * g714 / (g710 - g714);
    c[0x2d] = g720 * g714 / (g714 - g710);
    c[0x2e] = PostShading_F(g_181a770, 0x71c);
    c[0x2f] = PostShading_F(g_181a770, 0x718);
    sub_0b437d0((void**)(pRender + 0x6e0), pCtx, c, 0xe0);
    return pGpu;
}

// @func 0x00b8a7b0
// Full-screen pass (technique 0xa5, target set 0x5c) run when the settings byte +0x1f8 is set
// and sub_0a65ea0 accepts the view's object: render states, depth of set 0x5c, six samplers,
// the surfaces of set 57, six textures (one the view of the gobo texture at +0x7e8, loaded by
// 0xb86960), constants from 0xb8a4f0.
// pCam is the reflection camera of the caller (render-mgr.cpp m_b0) [I].
void sub_0b8a7b0(uint8_t* pRender, Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, void* pCam)
{
    if (((const uint8_t*)pView->m_10)[0x1f8] == 0)
        return;
    if (!sub_0a65ea0(sub_0abb420(pView)))
        return;

    Unk_RenderTargetMgr* const pMgr = (Unk_RenderTargetMgr*)g_17a1290;
    sub_0abd6e0(g_17a1290, pCtx, 0x5c, 0, 0, false);
    sub_0abcb20(pMgr->m_sets[0x5c].m_depth, pCtx, 0, 0);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0abd6e0(g_17a1290, pCtx, 0x5c, 0, 0, false);
    void* samplers[6] = { g_179fb98.m_000[4], g_179fb98.m_000[3], g_179fb98.m_000[5],
                          g_179fb98.m_000[1], g_179fb98.m_000[0], g_179fb98.m_000[6] };
    SetPsSamplers(pCtx, 0, 6, samplers);
    for (uint32_t i = 0; i < pMgr->m_sets[57].m_count; ++i) {
        const Unk_RtColorTarget* const t = pMgr->m_sets[57].m_targets[i];
        if (t)
            sub_0b309c0(pCtx, t->m_surfaces, i, 0);
    }
    void* textures[6] = { pMgr->m_depths[12].m_views[0], pMgr->m_colors[78].m_view, NULL,
                          (*(Unk_LoadedTexture**)(pRender + 0x7e8))->m_view, NULL,
                          pMgr->m_colors[25].m_view };
    SetPsTextures(pCtx, 0, 6, textures);
    void* pCb = sub_0b8a4f0(pRender, pCtx, pView, (const Unk_RenderCamera*)pCam);
    SetPsConstantBuffers(pCtx, 0, 1, &pCb);
    sub_0b90ea0(g_1a79368, pCtx, 0xa5, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x00b8aa00 sym=_GLOBAL__sub_I_post_shading_win.cpp
// Static initialiser (.ctors slot 0x1555500), render-58.  Clears members of the render
// globals g_1a75f30 (+0x508..+0x6ff, +0x720, +0x740, +0x758..+0x76f, +0x790..+0x7a7,
// +0x7b0..+0x7e7, +0x7f8; the gaps are not written) and fills the two shader name tables.
// INFERRED: the original defines those objects with constructors / aggregate initialisers;
// clang emitted the tables as 32-byte copies of a rodata constant (0x1181440, 0x1181940) plus
// two immediate stores for compute-shader entry 0xa0.  The table contents are game data and
// are not reproduced here: the copies read the image's rodata through g_1181440 / g_1181940
// (unk/render.h), so this body cannot run outside the image.  [V]
static struct Unk_PostShadingWinInit
{
    Unk_PostShadingWinInit()
    {
        memset(g_1a75f30 + 0x508, 0, 0x1f8);
        *(uint64_t*)(g_1a75f30 + 0x720) = 0;
        memset(g_1a75f30 + 0x740, 0, 0x10);
        memset(g_1a75f30 + 0x758, 0, 0x18);
        memset(g_1a75f30 + 0x790, 0, 0x18);
        memset(g_1a75f30 + 0x7b0, 0, 0x38);
        *(uint64_t*)(g_1a75f30 + 0x7f8) = 0;
        memcpy(g_1a767c0, g_1181440, sizeof(g_1181440));
        g_1a767c0[0xa0].m_slot = 0xa0;
        g_1a767c0[0xa0].m_nameId = 0xe9aa8e85;
        memcpy(g_1a76ce0, g_1181940, sizeof(g_1181940));
    }
} s_postShadingWinInit;
