// shared/src/ndlib/render/post/post-shape-win.cpp (TU 1339, 0xb90220..0xb91726, 17 functions).
// Reconstruction by o55-rnd-6.  Path from the assert file string (0x1182cbc).
//
// The post-processing shape set (Unk_PostShape, one instance at g_1a79368): vertex and index
// buffers of a screen quad (two vertex sets, z = 0 and z = 1), a covering triangle, a box and a
// sphere, created once (0xb90410) and drawn with a technique (vertex / pixel shader pair) from
// the post-shading technique array at g_1a75f30 +0x7d0.  The quad draws take scale and offset
// in [0, 1] screen space and an optional x / y flip, built into a 4x4 vertex constant matrix.
// Layouts in unk/render.h.
//
// Names with image evidence: DrawQuadCore (assert function string, 0x1182d12).
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"     // Unk_AllocContext
#include "unk/simd-vec.h"    // UnkV_Splat*, UnkV_RecipNR, Unk_Mat44
#include "unk/render.h"      // Unk_PostShape, Unk_PostTechnique, g_179fb98
#include "unk/ndlib-fx.h"    // g_1a75f30, sub_0b436b0, sub_0b437d0, sub_0b90ea0, sub_0b90ca0

#define POST_SHAPE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/post/post-shape-win.cpp"

// @func 0x00b90220 sym=_ZL11sub_0b90220PcmPKcz
// @func 0x00b902e0 sym=_ZL11sub_0b902e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b90220, sub_0b902e0)

// @func 0x00b90400
// INFERRED: an out-of-line forwarder (the body is a single `jmp 0xb90410`).
void sub_0b90400(Unk_PostShape* p, Unk_GfxDevice* pDevice)
{
    sub_0b90410(p, pDevice);
}

// @func 0x00b90410
// Create the shape buffers (memory context 0xf for each).
void sub_0b90410(Unk_PostShape* p, Unk_GfxDevice* pDevice)
{
    {
        const float vertices[4 * 5] = {   // position, uv
            0.0f, 0.0f, 0.0f,  0.0f, 0.0f,
            1.0f, 0.0f, 0.0f,  1.0f, 0.0f,
            0.0f, 1.0f, 0.0f,  0.0f, 1.0f,
            1.0f, 1.0f, 0.0f,  1.0f, 1.0f,
        };
        Unk_AllocContext ctx;
        ctx.field_00 = 0xf;
        p->m_00 = sub_0b49220(pDevice, &ctx, vertices, 4, 0x14, 1, 0, 0);
    }
    {
        const uint16_t indices[6] = { 0, 3, 2, 0, 1, 3 };   // 0x1182c14
        Unk_AllocContext ctx;
        ctx.field_00 = 0xf;
        p->m_08 = sub_0b49360(pDevice, &ctx, indices, sizeof(indices), 1, 0, 0x39);
    }
    {
        const float vertices[3 * 5] = {
            0.0f, 0.0f, 0.0f,  0.0f, 0.0f,
            2.0f, 0.0f, 0.0f,  2.0f, 0.0f,
            0.0f, 2.0f, 0.0f,  0.0f, 2.0f,
        };
        Unk_AllocContext ctx;
        ctx.field_00 = 0xf;
        p->m_10 = sub_0b49220(pDevice, &ctx, vertices, 3, 0x14, 1, 0, 0);
    }
    {
        const float vertices[4 * 5] = {   // 0x1182a00, 0x1182aa0
            0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
            1.0f, 0.0f, 1.0f,  1.0f, 0.0f,
            0.0f, 1.0f, 1.0f,  0.0f, 1.0f,
            1.0f, 1.0f, 1.0f,  1.0f, 1.0f,
        };
        Unk_AllocContext ctx;
        ctx.field_00 = 0xf;
        p->m_20 = sub_0b49220(pDevice, &ctx, vertices, 4, 0x14, 1, 0, 0);
    }
    {
        const uint16_t indices[3] = { 0, 1, 2 };   // 0x1182c20
        Unk_AllocContext ctx;
        ctx.field_00 = 0xf;
        p->m_18 = sub_0b49360(pDevice, &ctx, indices, sizeof(indices), 1, 0, 0x39);
    }
    {
        const uint16_t indices[4] = { 0, 1, 3, 2 };
        Unk_AllocContext ctx;
        ctx.field_00 = 0xf;
        p->m_28 = sub_0b49360(pDevice, &ctx, indices, sizeof(indices), 1, 0, 0x39);
    }
    {
        const float vertices[8 * 3] = {   // 0x1182a40: corners of [-1, 1]^3
            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f,  1.0f,
             1.0f, -1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f, -1.0f,
        };
        Unk_AllocContext ctx;
        ctx.field_00 = 0xf;
        p->m_30 = sub_0b49220(pDevice, &ctx, vertices, 8, 0xc, 1, 0, 0);
    }
    {
        const uint16_t indices[36] = {   // 0x1182c30
            3, 2, 1,  3, 1, 0,
            4, 5, 6,  4, 6, 7,
            0, 1, 5,  0, 5, 4,
            1, 2, 6,  1, 6, 5,
            2, 3, 7,  2, 7, 6,
            3, 0, 4,  3, 4, 7,
        };
        Unk_AllocContext ctx;
        ctx.field_00 = 0xf;
        p->m_38 = sub_0b49360(pDevice, &ctx, indices, sizeof(indices), 1, 0, 0x39);
    }
    uint32_t numVertices;   // written by sub_0ac9ff0 inside 0xb907a0
    sub_0b907a0(p, pDevice, &numVertices, &p->m_50);
}

// @func 0x00b90780
// Write quad (a, b, c, d) as the triangles (a, b, c) and (a, c, d); returns the next slot.
uint16_t* sub_0b90780(uint16_t* p, uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
    p[0] = a;
    p[1] = b;
    p[2] = c;
    p[3] = a;
    p[4] = c;
    p[5] = d;
    return p + 6;
}

// @func 0x00b907a0
// The sphere (10 x 10), built in 16-byte aligned stack memory.
void sub_0b907a0(Unk_PostShape* p, Unk_GfxDevice* pDevice, uint32_t* pNumVertices, uint32_t* pNumIndices)
{
    sub_0ac9ff0(10, 10, pNumVertices, pNumIndices);
    Unk_Vec4f* const pVertices =
        (Unk_Vec4f*)(((uintptr_t)__builtin_alloca(sizeof(Unk_Vec4f) * *pNumVertices + 16) + 15) & ~(uintptr_t)15);
    uint16_t* const pIndices =
        (uint16_t*)(((uintptr_t)__builtin_alloca(sizeof(uint16_t) * *pNumIndices + 16) + 15) & ~(uintptr_t)15);
    sub_0aca010(10, 10, pVertices, pIndices);

    Unk_AllocContext vbCtx;
    vbCtx.field_00 = 0xf;
    p->m_40 = sub_0b49220(pDevice, &vbCtx, pVertices, *pNumVertices, 0x10, 1, 0, 0);
    Unk_AllocContext ibCtx;
    ibCtx.field_00 = 0xf;
    p->m_48 = sub_0b49360(pDevice, &ibCtx, pIndices, *pNumIndices * 2, 1, 0, 0x39);
}

// Row i of a 4x4 product: s.x * r0 + s.y * r1 + s.z * r2 + s.w * r3 (summation order as in
// the image).
static inline __m128 PostShape_MulRow(__m128 s, __m128 r0, __m128 r1, __m128 r2, __m128 r3)
{
    __m128 t = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(s), r0), _mm_mul_ps(UnkV_Splat1(s), r1));
    t = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(s), r2), t);
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat3(s), r3), t);
}

// Vertex constants of a quad draw (0x60 bytes, slot 0): flip * (uv -> clip transform), then
// two constant vectors.  Inline in 0xb908c0, 0xb90ea0 and 0xb91110 (each with its own copy of
// the constants).
static inline void PostShape_SetQuadConstants(Unk_GfxContext* pCtx, uint8_t flipX, uint8_t flipY,
                                              float sx, float sy, float ox, float oy)
{
    void* pAlloc = *(void**)(g_1a75f30 + 0x508);
    void* pGpu = NULL;
    __m128* const pConst = (__m128*)sub_0b436b0(&pAlloc, 0x60, &pGpu);

    const __m128 f0 = _mm_setr_ps(flipX ? -1.0f : 1.0f, 0.0f, 0.0f, 0.0f);
    const __m128 f1 = flipY ? _mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f) : _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    const __m128 f2 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    const __m128 f3 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);

    const __m128 m0 = _mm_setr_ps(sx + sx, 0.0f, 0.0f, (ox + ox) + -1.0f);
    const __m128 m1 = _mm_setr_ps(0.0f, sy * -2.0f, 0.0f, 1.0f - (oy + oy));
    const __m128 m2 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    const __m128 m3 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);

    _mm_storeu_ps((float*)&pConst[0], PostShape_MulRow(f0, m0, m1, m2, m3));
    _mm_storeu_ps((float*)&pConst[1], PostShape_MulRow(f1, m0, m1, m2, m3));
    _mm_storeu_ps((float*)&pConst[2], PostShape_MulRow(f2, m0, m1, m2, m3));
    _mm_storeu_ps((float*)&pConst[3], PostShape_MulRow(f3, m0, m1, m2, m3));
    _mm_storeu_ps((float*)&pConst[4], _mm_setr_ps(2.0f, -2.0f, -1.0f, 1.0f));
    _mm_storeu_ps((float*)&pConst[5], _mm_setr_ps(0.5f, -0.5f, 1.0f, 1.0f));
    sub_0b437d0(&pAlloc, pCtx, pConst, 0x60);
    SetVsConstantBuffers(pCtx, 0, 1, &pGpu);
}

// @func 0x00b908c0
// Quad vertex constants only (no callers in the image).
void sub_0b908c0(Unk_GfxContext* pCtx, uint8_t flipX, uint8_t flipY, float sx, float sy, float ox, float oy)
{
    PostShape_SetQuadConstants(pCtx, flipX, flipY, sx, sy, ox, oy);
}

// @func 0x00b90ab0
// Vertex constants slot 1 (0x30 bytes): rows 0..2 of the transpose of the 4x4 matrix at pView,
// whose row 0 is divided by the float at +0x80 and row 1 by the float at +0x94 (reciprocal
// with one Newton step).  The constant buffer is the allocator word itself (rdx = NULL).
// pView's type is UNRESOLVED (no callers in the image).
void sub_0b90ab0(Unk_GfxContext* pCtx, const void* pView)
{
    const float* const f = (const float*)pView;
    void* pAlloc = *(void**)(g_1a75f30 + 0x518);
    __m128* const pConst = (__m128*)sub_0b436b0(&pAlloc, 0x30, NULL);

    const __m128 a = UnkV_RecipNR(_mm_set1_ps(f[0x80 / 4]));
    const __m128 b = UnkV_RecipNR(_mm_set1_ps(f[0x94 / 4]));
    const __m128 r0 = _mm_mul_ps(_mm_loadu_ps(f + 0), a);
    const __m128 r1 = _mm_mul_ps(_mm_loadu_ps(f + 4), b);
    const __m128 r2 = _mm_loadu_ps(f + 8);
    const __m128 r3 = _mm_loadu_ps(f + 12);
    const __m128 t0 = _mm_unpacklo_ps(r0, r1);
    const __m128 t1 = _mm_unpackhi_ps(r0, r1);
    const __m128 t2 = _mm_unpacklo_ps(r2, r3);
    const __m128 t3 = _mm_unpackhi_ps(r2, r3);
    _mm_storeu_ps((float*)&pConst[0], _mm_movelh_ps(t0, t2));
    _mm_storeu_ps((float*)&pConst[1], _mm_movehl_ps(t2, t0));
    _mm_storeu_ps((float*)&pConst[2], _mm_movelh_ps(t1, t3));
    sub_0b437d0(&pAlloc, pCtx, pConst, 0x30);
    SetVsConstantBuffers(pCtx, 1, 1, &pAlloc);
}

// @func 0x00b90c10
// Quad (z = 0) with the shaders already bound.
void sub_0b90c10(Unk_PostShape* p, Unk_GfxContext* pCtx)
{
    void* const pVertices = p->m_00;
    void* const pIndices = p->m_28;
    sub_0b2f490(pCtx, g_179fb98.m_1d0[0], 0, pVertices, 0x14, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, pIndices, 0x39, 0);
    sub_0b2f710(pCtx, 8);
    sub_0b32920(pCtx, 0);
    sub_0b301c0(pCtx, 4, 0, 0);
}

// @func 0x00b90ca0
// Quad with a technique; `alt` selects the z = 1 vertices.  `unused` is never read [V].
void sub_0b90ca0(void* pQuad, Unk_GfxContext* pCtx, void* pPass, U32 unused, U8 alt)
{
    Unk_PostShape* const p = (Unk_PostShape*)pQuad;
    const Unk_PostTechnique* const pTech = (const Unk_PostTechnique*)pPass;
    (void)unused;
    void* const pVertices = alt ? p->m_20 : p->m_00;
    void* const pIndices = p->m_28;
    sub_0b2f490(pCtx, g_179fb98.m_1d0[0], 0, pVertices, 0x14, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, pIndices, 0x39, 0);
    sub_0b2f710(pCtx, 8);
    sub_0b32920(pCtx, 0);
    sub_0b4c540(pCtx, pTech->m_vs);
    sub_0b4c580(pCtx, pTech->m_ps);
    sub_0b301c0(pCtx, 4, 0, 0);
}

// @func 0x00b90d50
// Quad with technique `technique` of the post-shading technique array.  The callers pass
// "full screen" in `unused`, which is never read [V]; `alt` selects the z = 1 vertices.
void DrawQuadCore(void* pShape, Unk_GfxContext* pCtx, uint32_t technique, uint8_t unused, uint8_t alt)
{
    Unk_PostShape* const p = (Unk_PostShape*)pShape;
    (void)unused;
    Unk_PostTechnique* const pTechs = *(Unk_PostTechnique**)(g_1a75f30 + 0x7d0);
    const Unk_PostTechnique* const pTech = pTechs ? &pTechs[technique] : NULL;
    RECON_ASSERTF(pTech, "pTech", POST_SHAPE_FILE, "DrawQuadCore", 0xfa,
                  "Could not find technique %d in post-shading technique array!", technique);
    void* const pVertices = alt ? p->m_20 : p->m_00;
    void* const pIndices = p->m_28;
    sub_0b2f490(pCtx, g_179fb98.m_1d0[0], 0, pVertices, 0x14, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, pIndices, 0x39, 0);
    sub_0b2f710(pCtx, 8);
    sub_0b32920(pCtx, 0);
    sub_0b4c540(pCtx, pTech->m_vs);
    sub_0b4c580(pCtx, pTech->m_ps);
    sub_0b301c0(pCtx, 4, 0, 0);
}

// @func 0x00b90ea0
// Quad draw with technique `a`: vertex constants for scale (x0, y0) and offset (x1, y1), then
// DrawQuadCore with the z = 0 vertices.
void sub_0b90ea0(void* pQuad, Unk_GfxContext* pCtx, uint32_t a, U8 b, U8 c,
                 float x0, float y0, float x1, float y1)
{
    PostShape_SetQuadConstants(pCtx, b, c, x0, y0, x1, y1);
    DrawQuadCore(pQuad, pCtx, a, x0 == 1.0f && y0 == 1.0f && x1 == 0.0f && y1 == 0.0f, 0);
}

// @func 0x00b91110
// As 0xb90ea0 with the z = 1 vertices.
void sub_0b91110(void* pShape, Unk_GfxContext* pCtx, uint32_t technique, uint8_t flipX, uint8_t flipY,
                 float sx, float sy, float ox, float oy)
{
    PostShape_SetQuadConstants(pCtx, flipX, flipY, sx, sy, ox, oy);
    DrawQuadCore(pShape, pCtx, technique, sx == 1.0f && sy == 1.0f && ox == 0.0f && oy == 0.0f, 1);
}

// @func 0x00b91380
// Sphere with a technique.
void sub_0b91380(Unk_PostShape* p, Unk_GfxContext* pCtx, const Unk_PostTechnique* pTech)
{
    sub_0b2f490(pCtx, g_179fb98.m_1d0[11], 0, p->m_40, 0x10, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, p->m_48, 0x39, 0);
    sub_0b2f710(pCtx, 5);
    sub_0b32920(pCtx, 0);
    sub_0b4c540(pCtx, pTech->m_vs);
    sub_0b4c580(pCtx, pTech->m_ps);
    sub_0b301c0(pCtx, p->m_50, 0, 0);
}

// Transpose of a 4x4 matrix (rows), as stored by 0xb91430 and 0xb91560.
static inline void PostShape_Transpose(Unk_Mat44* pOut, const Unk_Mat44* pIn)
{
    const float* const f = (const float*)pIn;
    const __m128 r0 = _mm_loadu_ps(f + 0);
    const __m128 r1 = _mm_loadu_ps(f + 4);
    const __m128 r2 = _mm_loadu_ps(f + 8);
    const __m128 r3 = _mm_loadu_ps(f + 12);
    const __m128d t0 = _mm_castps_pd(_mm_unpacklo_ps(r0, r1));
    const __m128d t1 = _mm_castps_pd(_mm_unpackhi_ps(r0, r1));
    const __m128d t2 = _mm_castps_pd(_mm_unpacklo_ps(r2, r3));
    const __m128d t3 = _mm_castps_pd(_mm_unpackhi_ps(r2, r3));
    double* const d = (double*)pOut;
    _mm_storeu_pd(d + 0, _mm_unpacklo_pd(t0, t2));
    _mm_storeu_pd(d + 2, _mm_unpackhi_pd(t0, t2));
    _mm_storeu_pd(d + 4, _mm_unpacklo_pd(t1, t3));
    _mm_storeu_pd(d + 6, _mm_unpackhi_pd(t1, t3));
}

// @func 0x00b91430
// Sphere with the transposed matrix as vertex constants and pPsConstants bound as pixel
// constants.
void sub_0b91430(Unk_PostShape* p, Unk_GfxContext* pCtx, const Unk_PostTechnique* pTech,
                 const Unk_Mat44* pMat, void* pPsConstants)
{
    Unk_Mat44 m;
    PostShape_Transpose(&m, pMat);
    void* pVs = sub_0ba4cf0(pCtx, &m);
    SetVsConstantBuffers(pCtx, 0, 1, &pVs);
    SetPsConstantBuffers(pCtx, 0, 1, &pPsConstants);
    sub_0b2f490(pCtx, g_179fb98.m_1d0[11], 0, p->m_40, 0x10, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, p->m_48, 0x39, 0);
    sub_0b2f710(pCtx, 5);
    sub_0b32920(pCtx, 0);
    sub_0b4c540(pCtx, pTech->m_vs);
    sub_0b4c580(pCtx, pTech->m_ps);
    sub_0b301c0(pCtx, p->m_50, 0, 0);
}

// @func 0x00b91560
// Box (36 indices) with the transposed matrix as vertex constants and one vector as pixel
// constants; the technique's third word turns on sub_0b32920(ctx, 1) for the draw.
void sub_0b91560(Unk_PostShape* p, Unk_GfxContext* pCtx, const Unk_PostTechnique* pTech,
                 const Unk_Mat44* pMat, const Unk_Vec4f* pPsData)
{
    Unk_Mat44 m;
    PostShape_Transpose(&m, pMat);
    void* pVs = sub_0ba4cf0(pCtx, &m);
    SetVsConstantBuffers(pCtx, 0, 1, &pVs);
    Unk_Vec4f v = *pPsData;
    void* pPs = sub_0ba4eb0(pCtx, &v);
    SetPsConstantBuffers(pCtx, 0, 1, &pPs);
    sub_0b2f490(pCtx, g_179fb98.m_1d0[6], 0, p->m_30, 0xc, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, p->m_38, 0x39, 0);
    sub_0b2f710(pCtx, 5);
    if (pTech->m_10)
        sub_0b32920(pCtx, 1);
    sub_0b4c540(pCtx, pTech->m_vs);
    sub_0b4c580(pCtx, pTech->m_ps);
    sub_0b301c0(pCtx, 0x24, 0, 0);
    sub_0b32740(pCtx, NULL);
    sub_0b32920(pCtx, 0);
}

// @func 0x00b916d0
// Release the buffers m_00..m_38 (m_28 before m_20 as in the image).  The sphere buffers
// (m_40, m_48) are not released here [V].
void sub_0b916d0(Unk_PostShape* p)
{
    sub_0b43570(&p->m_00);
    sub_0b43570(&p->m_08);
    sub_0b43570(&p->m_10);
    sub_0b43570(&p->m_18);
    sub_0b43570(&p->m_28);
    sub_0b43570(&p->m_20);
    sub_0b43570(&p->m_30);
    sub_0b43570(&p->m_38);
}
