// wetmask.cpp
//
// TU 1164, 41 functions, 0x00a383d0 .. 0x00a3985a.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/fx/wetmask.cpp
//
// What it is: three small screen-mask classes owned by the fx manager (fxmgr.cpp, TU 1162):
//   * Unk_0a385b0: up to 10 + 2 rectangles drawn (with a (v, v, v, a) pixel-shader constant)
//     into a render-target set of g_17a1290, optionally after clearing it;
//   * Unk_0a38bc0: an "add" list (20) and a "substract" list (10) of typed rectangles drawn
//     into target set index + 0x5d, plus a periodic full-screen fade rectangle;
//   * DameMask: two byte grids (at most 32 x 32) written per cell / rectangle.
// The rectangle drawing goes through the ndgi device context (not reconstructed).
//
// Names with image evidence: DameMask, InitMemory, m_rows, m_cols (assert text in 0xa39400);
// 'v', 'a', 't', "add" / "substract" (debug printf text in 0xa38e10).  Everything else is
// sub_/field_/INFERRED.  Class declarations: src/include/unk/ndlib-fx.h.
//
// Reconstructed by o55-ndfx-1.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/startup.h"        // Unk_AllocContext, sub_0c812c0
#include "unk/simd-vec.h"
#include "unk/ndlib-fx.h"

static const char kFile[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/fx/wetmask.cpp";

// Render-target set i of g_17a1290 (0x50 bytes from +0x4850) [V].
struct Unk_FxTarget
{
    U8    pad_00[8];
    void* m_pTexture;   // +0x08 [V 0xa38bba]
    U8    pad_10[0x10];
    void* m_pSurface;   // +0x20 [V 0xa3868f]
};
struct Unk_FxTargetSet
{
    U32           m_count;        // +0x00 [V]
    U32           pad_04;
    Unk_FxTarget* m_targets[9];   // +0x08 [V]
};
static inline Unk_FxTargetSet& Unk_GetTargetSet(U32 i)
{
    return ((Unk_FxTargetSet*)(g_17a1290 + 0x4850))[i];
}

static inline void*& Unk_RenderGlobal(U32 offset) { return *(void**)(g_1a75f30 + offset); }
static inline float  Unk_FrameTime()              { return *(const float*)(g_172e520 + 8); }

// @func 0x00a383d0 sym=_ZL11sub_0a383d0PcmPKcz
// @func 0x00a38490 sym=_ZL11sub_0a38490PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a383d0, sub_0a38490)

// @func 0x00a385b0
void Unk_0a385b0::sub_0a385b0()
{
    field_00 = 1;
    field_01 = 1;
    field_04 = 0xffffffff;
    field_0c = -1;
    field_10 = 0;
    field_14 = 0;
    field_18 = false;
}

// @func 0x00a385e0
void Unk_0a385b0::sub_0a385e0(I32 a, U32 target)
{
    field_0c = a;
    field_04 = target;
    field_10 = 0;
    field_14 = 0;
    field_18 = false;
}

// @func 0x00a38600
void Unk_0a385b0::sub_0a38600()
{
    field_10 = 0;
    field_14 = 0;
    field_18 = false;
}

// @func 0x00a38620
void Unk_0a385b0::sub_0a38620()
{
    field_04 = 0xffffffff;
}

// @func 0x00a38630
bool Unk_0a385b0::sub_0a38630() const
{
    return field_10 > 0 || field_14 > 0;
}

// @func 0x00a38640
// Bind every target of the set (slot i) through sub_0b309c0.
void Unk_0a385b0::sub_0a38640(Unk_GfxContext* pCtx)
{
    Unk_FxTargetSet& set = Unk_GetTargetSet(field_04);
    for (U32 i = 0; i < set.m_count; i++) {
        if (set.m_targets[i])
            sub_0b309c0(pCtx, set.m_targets[i]->m_pSurface, i, 0);
    }
}

// @func 0x00a386c0
// Render: bind the target set; clear it when requested; unbind the 12 pixel-shader
// textures; vertex constant (1, 1, 0, 0); draw both lists; reset.
void Unk_0a385b0::sub_0a386c0(Unk_GfxContext* pCtx)
{
    if (field_10 == 0 && field_14 == 0 && !field_18)
        return;
    const U32 target = field_04;
    sub_0abd6e0(g_17a1290, pCtx, target, NULL, NULL, NULL);
    if (field_18) {
        const __m128 color = _mm_setzero_ps();
        Unk_FxTargetSet& set = Unk_GetTargetSet(target);
        for (U32 i = 0; i < set.m_count; i++)
            ClearRenderSurface(pCtx, set.m_targets[i]->m_pSurface, &color, 0, i);
    }
    void* textures[12] = {};
    SetPsTextures(pCtx, 0, 12, textures);
    void* pAlloc = Unk_RenderGlobal(0x550);
    if (!pAlloc)
        return;
    void* pGpu = NULL;
    __m128* pConst = (__m128*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
    _mm_storeu_ps((float*)pConst, _mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f));
    sub_0b437d0(&pAlloc, pCtx, pConst, 0x10);
    void* cb = pGpu;
    SetVsConstantBuffers(pCtx, 2, 1, &cb);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    if (field_10 > 0)
        sub_0a389c0(pCtx, field_1c, field_10, false);
    if (field_14 > 0)
        sub_0a389c0(pCtx, field_134, field_14, true);
    field_10 = 0;
    field_14 = 0;
    field_18 = false;
}

// Draw the rectangles: blend state (from the cache when `blend`), then per rectangle a
// (v, v, v, a) pixel-shader constant and a quad of size (x1 - x0, y1 - y0) at (x0, y0).
// Inlined into 0xa386c0 for the first list; out of line as 0xa389c0.
// UNRESOLVED: 0xa389c0 never reads rdi and its caller does not set it, so `this` may not
// be a parameter in the original.
// @func 0x00a389c0
void Unk_0a385b0::sub_0a389c0(Unk_GfxContext* pCtx, const Unk_FxRect* pRects, I32 count, bool blend)
{
    void* pBlend;
    if (blend)
        pBlend = RequestBlendState(g_1a51360, false, true, 4, 1, 4, 0, 1, 0, -1);
    else
        pBlend = g_179fb98.m_130[0];
    sub_0b4b840(pCtx, pBlend, 0, 0, 0xff);
    for (I32 i = 0; i < count; i++) {
        const Unk_FxRect& r = pRects[i];
        void* pAlloc = Unk_RenderGlobal(0x568);
        void* pGpu = NULL;
        __m128* pConst = (__m128*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
        _mm_storeu_ps((float*)pConst, _mm_setr_ps(r.m_v, r.m_v, r.m_v, r.m_a));
        sub_0b437d0(&pAlloc, pCtx, pConst, 0x10);
        void* cb = pGpu;
        SetPsConstantBuffers(pCtx, 2, 1, &cb);
        sub_0b90ea0(g_1a79368, pCtx, 0x10, 0, 0, r.field_08 - r.field_04, r.field_10 - r.field_0c,
                    r.field_04, r.field_0c);
    }
}

// @func 0x00a38b40
// Append a rectangle to the second list (v, a) or the first list (a, a).
void Unk_0a385b0::sub_0a38b40(bool second, float x0, float y0, float x1, float y1, float v, float a)
{
    Unk_FxRect* r;
    if (second) {
        if (field_14 > 1)
            return;
        r = &field_134[field_14++];
    } else {
        if (field_10 > 9)
            return;
        r = &field_1c[field_10++];
        v = a;
    }
    r->m_v = v;
    r->m_a = a;
    r->field_04 = x0;
    r->field_08 = x1;
    r->field_0c = y0;
    r->field_10 = y1;
}

// @func 0x00a38ba0
void* Unk_0a385b0::sub_0a38ba0() const
{
    return Unk_GetTargetSet(field_04).m_targets[0]->m_pTexture;
}

// @func 0x00a38bc0
void Unk_0a38bc0::sub_0a38bc0()
{
    field_00 = 1;
    field_01 = 1;
    field_10 = 0.15f;
    field_14 = 0.07f;
    field_1c = true;
    m_numAdd = 0;
    m_numSub = 0;
}

// @func 0x00a38bf0
void Unk_0a38bc0::sub_0a38bf0(U32 index)
{
    field_08 = index;
    m_numAdd = 0;
    m_numSub = 0;
}

// @func 0x00a38c10
void Unk_0a38bc0::sub_0a38c10()
{
    m_numAdd = 0;
    m_numSub = 0;
}

// @func 0x00a38c20
void Unk_0a38bc0::sub_0a38c20()
{
}

// @func 0x00a38c30
void Unk_0a38bc0::sub_0a38c30()
{
    field_0c = 0.0f;
    field_10 = 0.1f;
    field_14 = 0.07f;
    field_1d = 0;
    field_1e = 0;
    m_numSub = 0;
    m_numAdd = 0;
    sub_0a38c80(0.0f);
}

// Append a full-screen (0, 0) - (1, 1) rectangle of type `type` to the add list.
static inline void Unk_AddFullRect(Unk_0a38bc0* p, I32 type, float v, float a)
{
    if (p->m_numAdd > 19)
        return;
    Unk_FxRect& r = p->m_add[p->m_numAdd++];
    r.m_type = type;
    r.m_v = v;
    r.m_a = a;
    r.field_04 = 0.0f;
    r.field_08 = 1.0f;
    r.field_0c = 0.0f;
    r.field_10 = 1.0f;
}

// @func 0x00a38c80
void Unk_0a38bc0::sub_0a38c80(float v)
{
    Unk_AddFullRect(this, 0, v, 1.0f);
}

// @func 0x00a38cc0
// When enabled, every field_10 seconds append a full-screen "substract" rectangle (type 2,
// v 1, a 1/253); return whether any rectangle is pending.
bool Unk_0a38bc0::sub_0a38cc0()
{
    if (!field_00 || !field_01)
        return false;
    if (!field_1c)
        return false;
    const float now = Unk_FrameTime();
    if (!(now - field_0c < field_10)) {
        field_0c = now;
        if (m_numSub <= 9) {
            Unk_FxRect& r = m_sub[m_numSub++];
            r.m_type = 2;
            r.m_v = 1.0f;
            r.m_a = 1.0f / 253.0f;   // 0x3b81848e [V]
            r.field_04 = 0.0f;
            r.field_08 = 1.0f;
            r.field_0c = 0.0f;
            r.field_10 = 1.0f;
        }
    }
    return m_numAdd > 0 || m_numSub > 0;
}

// @func 0x00a38d60
// Append to the substract list (type 2) or the add list (type 0, or type 1 with v = a).
void Unk_0a38bc0::sub_0a38d60(bool sub, bool type1, float x0, float y0, float x1, float y1, float v, float a)
{
    Unk_FxRect* r;
    I32 type;
    if (sub) {
        if (m_numSub > 9)
            return;
        // Q14: the counter is bumped after the type/value are chosen, matching the
        // image's order (index multiply before the increment).
        r = &m_sub[m_numSub];
        type = 2;
        m_numSub++;
    } else {
        if (m_numAdd > 19)
            return;
        v = type1 ? a : v;
        r = &m_add[m_numAdd];
        type = type1;
        m_numAdd++;
    }
    r->m_type = type;
    r->m_v = v;
    r->m_a = a;
    r->field_04 = x0;
    r->field_08 = x1;
    r->field_0c = y0;
    r->field_10 = y1;
}

// @func 0x00a38de0
bool Unk_0a38bc0::sub_0a38de0()
{
    return true;
}

// @func 0x00a38df0
void Unk_0a38bc0::sub_0a38df0(bool)
{
}

// @func 0x00a38e00
void Unk_0a38bc0::sub_0a38e00(float, float, float)
{
}

// @func 0x00a38e10
// Draw the substract list, then the add list (each printed first when the debug flag
// g_172e520 +0x9a is set and this is mask 0), then empty both.
void Unk_0a38bc0::sub_0a38e10(Unk_GfxContext* pCtx)
{
    if (m_numSub > 0) {
        if (g_172e520[0x9a] && field_08 == 0) {
            printf("[%d] substract: %d\n", field_08, m_numSub);
            for (I32 i = 0; i < m_numSub; i++) {
                const Unk_FxRect& r = m_sub[i];
                printf("   %d t:%d  v: %f a: %f (%f, %f) (%f, %f)\n", i, r.m_type, (double)r.m_v,
                       (double)r.m_a, (double)r.field_04, (double)r.field_0c, (double)r.field_08,
                       (double)r.field_10);
            }
        }
        sub_0a38fa0(pCtx, m_sub, m_numSub, false);
    }
    if (m_numAdd > 0) {
        if (g_172e520[0x9a] && field_08 == 0) {
            printf("[%d]       add: %d\n", field_08, m_numAdd);
            for (I32 i = 0; i < m_numAdd; i++) {
                const Unk_FxRect& r = m_add[i];
                printf("   %d t:%d  v: %f a: %f (%f, %f) (%f, %f)\n", i, r.m_type, (double)r.m_v,
                       (double)r.m_a, (double)r.field_04, (double)r.field_0c, (double)r.field_08,
                       (double)r.field_10);
            }
        }
        sub_0a38fa0(pCtx, m_add, m_numAdd, false);
    }
    m_numAdd = 0;
    m_numSub = 0;
}

// @func 0x00a38fa0
// Unbind the pixel-shader textures, bind target set field_08 + 0x5d, vertex constant
// (1, 1, 0, 0); per rectangle a blend state by type (0, 1, else cached), the (v, v, v, a)
// constant (from the same allocator) and the quad.  The last parameter is never read [V].
void Unk_0a38bc0::sub_0a38fa0(Unk_GfxContext* pCtx, const Unk_FxRect* pRects, I32 count, bool unused)
{
    (void)unused;
    void* textures[12] = {};
    SetPsTextures(pCtx, 0, 12, textures);
    sub_0abd6e0(g_17a1290, pCtx, field_08 + 0x5d, NULL, NULL, NULL);
    void* pAlloc = Unk_RenderGlobal(0x550);
    if (!pAlloc)
        return;
    void* pGpu = NULL;
    __m128* pConst = (__m128*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
    _mm_storeu_ps((float*)pConst, _mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f));
    sub_0b437d0(&pAlloc, pCtx, pConst, 0x10);
    void* cb = pGpu;
    SetVsConstantBuffers(pCtx, 2, 1, &cb);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    for (I32 i = 0; i < count; i++) {
        const Unk_FxRect& r = pRects[i];
        void* pBlend;
        switch (r.m_type) {
        case 0:
            pBlend = g_179fb98.m_130[0];
            break;
        case 1:
            pBlend = g_179fb98.m_130[3];
            break;
        default:
            pBlend = RequestBlendState(g_1a51360, false, true, 4, 1, 4, 0, 1, 0, -1);
            break;
        }
        sub_0b4b840(pCtx, pBlend, 0, 0, 0xff);
        pGpu = NULL;
        pConst = (__m128*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
        _mm_storeu_ps((float*)pConst, _mm_setr_ps(r.m_v, r.m_v, r.m_v, r.m_a));
        sub_0b437d0(&pAlloc, pCtx, pConst, 0x10);
        cb = pGpu;
        SetPsConstantBuffers(pCtx, 2, 1, &cb);
        sub_0b90ea0(g_1a79368, pCtx, 0x10, 0, 0, r.field_08 - r.field_04, r.field_10 - r.field_0c,
                    r.field_04, r.field_0c);
    }
}

// @func 0x00a39230
// Bind every target of set field_08 + 0x5d (slot i) through sub_0b309c0.
void Unk_0a38bc0::sub_0a39230(Unk_GfxContext* pCtx)
{
    Unk_FxTargetSet& set = Unk_GetTargetSet(field_08 + 0x5d);
    for (U32 i = 0; i < set.m_count; i++) {
        if (set.m_targets[i])
            sub_0b309c0(pCtx, set.m_targets[i]->m_pSurface, i, 0);
    }
}

// @func 0x00a392b0
// Signature widened by render-42 to the caller's (fxmgr.cpp 0xa35ae3): the bools and the last
// float are not read.
void Unk_0a38bc0::sub_0a392b0(bool, bool, float x0, float y0, float x1, float y1, float a, float)
{
    if (m_numAdd > 19)
        return;
    Unk_FxRect& r = m_add[m_numAdd++];
    r.m_type = 0;
    r.m_v = 1.0f;
    r.m_a = a;
    r.field_04 = x0;
    r.field_08 = x1;
    r.field_0c = y0;
    r.field_10 = y1;
}

// @func 0x00a39300
void Unk_0a38bc0::sub_0a39300(float v)
{
    Unk_AddFullRect(this, 1, v, v);
}

// @func 0x00a39340
void Unk_0a38bc0::sub_0a39340(float a)
{
    Unk_AddFullRect(this, 0, 0.0f, a);
}

// @func 0x00a39380
// sub_0a39300(v), at most once per field_14 seconds.
void Unk_0a38bc0::sub_0a39380(float v)
{
    const float now = Unk_FrameTime();
    field_18 = now;
    if (now - field_20 > field_14) {
        field_20 = now;
        Unk_AddFullRect(this, 1, v, v);
    }
}

// @func 0x00a393e0
void* Unk_0a38bc0::sub_0a393e0() const
{
    return *(void**)(g_17a1290 + (U64)(field_08 + 0x4f) * 0x58 + 8);
}

// @func 0x00a39400
// Name: InitMemory [string-evidence: assert function name; class from the assert message].
void DameMask::InitMemory(U16 cols, U16 rows)
{
    m_rows = rows;
    m_cols = cols;
    field_06 = rows * cols;
    RECON_ASSERTF(m_rows <= 32 && m_cols <= 32, "m_rows <= 32 && m_cols <= 32", kFile, "InitMemory", 0x1f8,
                  "DameMask::Init too many rows/cols");
    Unk_AllocContext ctx0 = { 6 };
    field_28 = (U8*)sub_0c812c0(field_06, &ctx0, 0x80);
    Unk_AllocContext ctx1 = { 6 };
    field_30 = (U8*)sub_0c812c0(field_06, &ctx1, 0x80);
    memset(field_28, 0, field_06);
    memset(field_30, 0, field_06);
}

// @func 0x00a394f0
// One cell = v * 255, in the grid selected by g_172e520 +0xa0.
void DameMask::sub_0a394f0(U32 x, U32 y, float v)
{
    // Q14: value before index; the order of these two independent locals sets the register choice.
    const U8 value = (I32)(v * 255.0f);
    const U32 i = m_cols * y + x;
    if (*(const U32*)(g_172e520 + 0xa0))
        field_30[i] = value;
    else
        field_28[i] = value;
}

// @func 0x00a39530
// Fill the cells of a rectangle in both grids with v * 255.  Coordinates are converted
// through a 64-bit truncation (vcvttss2si r64) and used as U32 [V].  The x range is scaled by
// m_rows - 1 at the start and m_cols - 1 at the end (same for y), as compiled.
// UNRESOLVED: both arms of the g_172e520 +0xa0 test are identical in the image.
void DameMask::sub_0a39530(float x0, float y0, float x1, float y1, float v)
{
    const U8 value = (I32)(v * 255.0f);
    const float rows = (float)(m_rows - 1);
    const U32 c0 = (U32)(I64)(rows * x0);
    const U32 r0 = (U32)(I64)(rows * y0);
    const float cols = (float)(m_cols - 1);
    const U32 c1 = (U32)(I64)(cols * x1);
    const U32 r1 = (U32)(I64)(cols * y1);
    if (*(const U32*)(g_172e520 + 0xa0)) {
        for (U32 r = r0; r <= r1; r++) {
            for (U32 c = c0; c <= c1; c++) {
                field_28[m_cols * r + c] = value;
                field_30[m_cols * r + c] = value;
            }
        }
    } else {
        for (U32 r = r0; r <= r1; r++) {
            for (U32 c = c0; c <= c1; c++) {
                field_28[m_cols * r + c] = value;
                field_30[m_cols * r + c] = value;
            }
        }
    }
}

// @func 0x00a39640
U8 sub_0a39640(U8 a, U8 b)
{
    // Q14: the truncated sum is formed first and replaced on overflow; the
    // early-return form compiles to a cmov instead of the image's branch.
    U8 r = a + b;
    if ((U32)a + (U32)b > 0xff)
        r = 0xff;
    return r;
}

// @func 0x00a39660
// Add v / 255 (saturating) to the cells of a rectangle (scaled as in 0xa39530).
// Original bug kept: the second grid gets the updated first-grid cell plus the delta,
// not its own cell plus the delta.
void DameMask::sub_0a39660(float x0, float y0, float x1, float y1, float v)
{
    const float rows = (float)(m_rows - 1);
    const U32 r0 = (U32)(I64)(rows * y0);
    const float cols = (float)(m_cols - 1);
    const U32 r1 = (U32)(I64)(cols * y1);
    const U32 c0 = (U32)(I64)(rows * x0);
    const U32 c1 = (U32)(I64)(cols * x1);
    for (U32 r = r0; r <= r1; r++) {
        for (U32 c = c0; c <= c1; c++) {
            const U32 i = m_cols * r + c;
            const U8 delta = (I32)(v / 255.0f);
            field_28[i] = sub_0a39640(field_28[i], delta);
            field_30[i] = sub_0a39640(field_28[i], delta);
        }
    }
}

// @func 0x00a39760
// Fill both grids with v / 255.
void DameMask::sub_0a39760(float v)
{
    const I32 value = (I32)(v / 255.0f);
    memset(field_28, value, field_06);
    memset(field_30, value, field_06);
}

// @func 0x00a397a0
void DameMask::sub_0a397a0()
{
    if (field_10)
        sub_0afa960(field_10, 1);
    if (field_18)
        sub_0afa960(field_18, 1);
}

// @func 0x00a397e0
void Unk_0a385b0::sub_0a397e0(I32 a, U32 target)
{
    field_0c = a;
    field_04 = target;
    field_10 = 0;
    field_14 = 0;
    field_18 = false;
    field_16c = 0;
}

// @func 0x00a39810
void Unk_0a385b0::sub_0a39810()
{
    field_18 = true;
}

// @func 0x00a39820
// Full-screen rectangle with v = a = 1 - v in the first list.
void Unk_0a385b0::sub_0a39820(float v)
{
    if (field_10 > 9)
        return;
    Unk_FxRect& r = field_1c[field_10++];
    r.m_v = 1.0f - v;
    r.m_a = 1.0f - v;
    r.field_04 = 0.0f;
    r.field_08 = 1.0f;
    r.field_0c = 0.0f;
    r.field_10 = 1.0f;
}
