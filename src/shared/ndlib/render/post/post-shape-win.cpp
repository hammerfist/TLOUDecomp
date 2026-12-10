// Reconstruction of shared/src/ndlib/render/post/post-shape-win.cpp (TU 1339,
// 0xb90220..0xb91725, 17 functions) by render-1.
// Path from the TU's unique __FILE__ string (assert in DrawQuadCore, 0xb90d50).
//
// Shared geometry for post-processing passes (Unk_PostShapes, unk/render.h): a unit quad, a
// full-screen triangle, a quad at z = 1, a cube and a 10 x 10 sphere, created once
// (sub_0b90410), drawn by the quad / sphere / cube draw functions and released by sub_0b916d0.
//
// The vector math of the constant-buffer functions (0xb908c0, 0xb90ab0, 0xb90ea0, 0xb91110) is
// reconstructed by value; the original shuffle sequences are not reproduced.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/render.h"

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/post/post-shape-win.cpp";

// @func 0x00b90220 sym=_ZL11sub_0b90220PcmPKcz
// @func 0x00b902e0 sym=_ZL11sub_0b902e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b90220, sub_0b902e0)

void sub_0b90410(Unk_PostShapes* p, Unk_GfxDevice* pDev);
void sub_0b907a0(Unk_PostShapes* p, Unk_GfxDevice* pDev, uint32_t* pNumVerts, uint32_t* pNumIndices);

// @func 0x00b90400
// Thunk to the creation function (only caller 0xa86c60).
void sub_0b90400(Unk_PostShapes* p, Unk_GfxDevice* pDev)
{
    sub_0b90410(p, pDev);
}

// @func 0x00b90410
// Creates every buffer.  Vertex layout of the 0x14-stride shapes: position xyz, texcoord uv [I].
void sub_0b90410(Unk_PostShapes* p, Unk_GfxDevice* pDev)
{
    uint32_t quadVbUsage = 0xf;
    float quadVerts[20] = {
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
        1.0f, 1.0f, 0.0f, 1.0f, 1.0f,
    };
    p->m_quadVb = sub_0b49220(pDev, &quadVbUsage, quadVerts, 4, 0x14, 1, 0, 0);

    uint32_t quadIbUsage = 0xf;
    uint16_t quadIndices[6] = { 0, 3, 2, 0, 1, 3 };
    p->m_quadIb = sub_0b49360(pDev, &quadIbUsage, quadIndices, 0xc, 1, 0, 0x39);

    uint32_t triangleVbUsage = 0xf;
    float triangleVerts[15] = {
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        2.0f, 0.0f, 0.0f, 2.0f, 0.0f,
        0.0f, 2.0f, 0.0f, 0.0f, 2.0f,
    };
    p->m_triangleVb = sub_0b49220(pDev, &triangleVbUsage, triangleVerts, 3, 0x14, 1, 0, 0);

    uint32_t quad2VbUsage = 0xf;
    float quad2Verts[20] = {
        0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 1.0f, 1.0f, 0.0f,
        0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
        1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    };
    p->m_quad2Vb = sub_0b49220(pDev, &quad2VbUsage, quad2Verts, 4, 0x14, 1, 0, 0);

    uint32_t quad2IbUsage = 0xf;
    uint16_t quad2Indices[3] = { 0, 1, 2 };
    p->m_quad2Ib = sub_0b49360(pDev, &quad2IbUsage, quad2Indices, 6, 1, 0, 0x39);

    uint32_t stripIbUsage = 0xf;
    uint16_t stripIndices[4] = { 0, 1, 3, 2 };
    p->m_stripIb = sub_0b49360(pDev, &stripIbUsage, stripIndices, 8, 1, 0, 0x39);

    uint32_t cubeVbUsage = 0xf;
    float cubeVerts[24] = {
        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f, -1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f, -1.0f,
    };
    p->m_cubeVb = sub_0b49220(pDev, &cubeVbUsage, cubeVerts, 8, 0xc, 1, 0, 0);

    uint32_t cubeIbUsage = 0xf;
    uint16_t cubeIndices[36] = {
        3, 2, 1, 3, 1, 0,
        4, 5, 6, 4, 6, 7,
        0, 1, 5, 0, 5, 4,
        1, 2, 6, 1, 6, 5,
        2, 3, 7, 2, 7, 6,
        3, 0, 4, 3, 4, 7,
    };
    p->m_cubeIb = sub_0b49360(pDev, &cubeIbUsage, cubeIndices, 0x48, 1, 0, 0x39);

    uint32_t numVerts;
    sub_0b907a0(p, pDev, &numVerts, &p->m_sphereNumIndices);
}

// @func 0x00b90780
// Writes the two triangles (a, b, c) and (a, c, d) of a quad and returns the next slot; no callers.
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
// Sphere buffers: counts from sub_0ac9ff0, geometry built in stack arrays by sub_0aca010.
void sub_0b907a0(Unk_PostShapes* p, Unk_GfxDevice* pDev, uint32_t* pNumVerts, uint32_t* pNumIndices)
{
    sub_0ac9ff0(10, 10, pNumVerts, pNumIndices);
    // Stack arrays: alloca of the size plus 16, aligned up to 16 [V 0xb907d7..0xb90828].
    // INFERRED: the original spelling (an aligned-alloca macro).
    __m128* verts = (__m128*)(((uintptr_t)__builtin_alloca(*pNumVerts * sizeof(__m128) + 16) + 15) &
                              ~(uintptr_t)15);
    uint16_t* indices = (uint16_t*)(((uintptr_t)__builtin_alloca(*pNumIndices * sizeof(uint16_t) + 16) + 15) &
                                    ~(uintptr_t)15);
    sub_0aca010(10, 10, verts, indices);

    uint32_t vbUsage = 0xf;
    p->m_sphereVb = sub_0b49220(pDev, &vbUsage, verts, *pNumVerts, 0x10, 1, 0, 0);
    uint32_t ibUsage = 0xf;
    p->m_sphereIb = sub_0b49360(pDev, &ibUsage, indices, *pNumIndices * 2, 1, 0, 0x39);
}

// Quad vertex constants (0x60 bytes), inlined into sub_0b908c0 / sub_0b90ea0 / sub_0b91110:
// rows 0..3 the product S * T of
//   S = diag(flipX ? -1 : 1, flipY ? -1 : 1, 1, 1) and
//   T = rows (2 sx, 0, 0, 2 ox - 1), (0, -2 sy, 0, 1 - 2 oy), (0, 0, 1, 0), (0, 0, 0, 1)
// (the unit quad scaled by (sx, sy) and offset by (ox, oy) in normalised coordinates, mapped to
// clip space), then the constants (2, -2, -1, 1) and (0.5, -0.5, 1, 1) [V 0xb9091f..0xb90a85].
// The product is computed in full (the 0 * x terms included); the compiler folded the constant
// rows.  Parameter names INFERRED.
static inline void FillQuadConstants(__m128* pOut, bool flipX, bool flipY, float sx, float sy,
                                     float ox, float oy)
{
    __m128 s[4];
    s[0] = _mm_setr_ps(flipX ? -1.0f : 1.0f, 0.0f, 0.0f, 0.0f);
    s[1] = flipY ? _mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f) : _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    s[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    s[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);

    __m128 t0 = _mm_setr_ps(sx + sx, 0.0f, 0.0f, (ox + ox) + -1.0f);
    __m128 t1 = _mm_setr_ps(0.0f, sy * -2.0f, 0.0f, 1.0f - (oy + oy));
    __m128 t2 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    __m128 t3 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);

    for (int i = 0; i < 4; i++) {
        __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(s[i]), t0), _mm_mul_ps(UnkV_Splat1(s[i]), t1));
        r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(s[i]), t2), r);
        pOut[i] = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(s[i]), t3), r);
    }
    pOut[4] = _mm_setr_ps(2.0f, -2.0f, -1.0f, 1.0f);
    pOut[5] = _mm_setr_ps(0.5f, -0.5f, 1.0f, 1.0f);
}

// @func 0x00b908c0
// Fills and binds the quad constants (vertex slot 0); no direct callers.
void sub_0b908c0(Unk_GfxContext* pCtx, bool flipX, bool flipY, float sx, float sy, float ox, float oy)
{
    void* alloc = *(void* const*)(g_1a75f30 + 0x508);
    void* gpu = NULL;
    __m128* pConst = (__m128*)sub_0b436b0(&alloc, 0x60, &gpu);
    FillQuadConstants(pConst, flipX, flipY, sx, sy, ox, oy);
    sub_0b437d0(&alloc, pCtx, pConst, 0x60);
    SetVsConstantBuffers(pCtx, 0, 1, &gpu);
}

// @func 0x00b90ab0
// Vertex constants slot 1: three vectors (A.i / p[0x80], B.i / p[0x94], C.i, D.i) for i = x, y, z,
// where A..D are the 16-byte rows at +0x00..+0x30 of the parameter block; the divisions are
// rcp + one Newton step (UnkV_RecipNR).  No direct callers.
// INFERRED: the parameter block type (only these offsets are read).
// The shuffles of the original (blend / permute / unpackhi) are not reproduced; the values are.
void sub_0b90ab0(Unk_GfxContext* pCtx, const float* pParams)
{
    void* alloc = *(void* const*)(g_1a75f30 + 0x518);
    __m128* pConst = (__m128*)sub_0b436b0(&alloc, 0x30, NULL);

    __m128 recipA = UnkV_RecipNR(_mm_set1_ps(pParams[0x80 / 4]));
    __m128 recipB = UnkV_RecipNR(_mm_set1_ps(pParams[0x94 / 4]));
    for (int i = 0; i < 3; i++) {
        __m128 a = _mm_mul_ps(_mm_set1_ps(pParams[0x00 / 4 + i]), recipA);
        __m128 b = _mm_mul_ps(_mm_set1_ps(pParams[0x10 / 4 + i]), recipB);
        __m128 cd = _mm_setr_ps(pParams[0x20 / 4 + i], pParams[0x30 / 4 + i], 0.0f, 0.0f);
        pConst[i] = _mm_movelh_ps(_mm_unpacklo_ps(a, b), cd);
    }

    sub_0b437d0(&alloc, pCtx, pConst, 0x30);
    SetVsConstantBuffers(pCtx, 1, 1, &alloc);
}

// @func 0x00b90c10
// Unit quad as a 4-index strip (primitive 8) without binding shaders.
void sub_0b90c10(const Unk_PostShapes* p, Unk_GfxContext* pCtx)
{
    void* vb = p->m_quadVb;
    void* ib = p->m_stripIb;
    sub_0b2f490(pCtx, g_179fb98.m_1d0[0], 0, vb, 0x14, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, ib, 0x39, 0);
    sub_0b2f710(pCtx, 8);
    sub_0b32920(pCtx, 0);
    sub_0b301c0(pCtx, 4, 0, 0);
}

// @func 0x00b90ca0
// Quad strip with a technique's shaders; 'atFarPlane' selects the z = 1 quad [I role].
// 'unused' is not read [V].
void sub_0b90ca0(const Unk_PostShapes* p, Unk_GfxContext* pCtx, const Unk_PostTechnique* pTech,
                 bool unused, bool atFarPlane)
{
    (void)unused;
    void* vb = atFarPlane ? p->m_quad2Vb : p->m_quadVb;
    void* ib = p->m_stripIb;
    sub_0b2f490(pCtx, g_179fb98.m_1d0[0], 0, vb, 0x14, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, ib, 0x39, 0);
    sub_0b2f710(pCtx, 8);
    sub_0b32920(pCtx, 0);
    sub_0b4c540(pCtx, pTech->m_vs);
    sub_0b4c580(pCtx, pTech->m_ps);
    sub_0b301c0(pCtx, 4, 0, 0);
}

// @func 0x00b90d50
// DrawQuadCore (assert text): as sub_0b90ca0 with technique 'index' of the post-shading array.
// 'fullScreen' (passed by sub_0b90ea0 / sub_0b91110) is not read [V].
void DrawQuadCore(const Unk_PostShapes* p, Unk_GfxContext* pCtx, uint32_t index, bool fullScreen,
                  bool atFarPlane)
{
    (void)fullScreen;
    const Unk_PostTechnique* techniques = *(const Unk_PostTechnique* const*)(g_1a75f30 + 0x7d0);
    const Unk_PostTechnique* pTech = techniques ? &techniques[index] : NULL;
    RECON_ASSERTF(pTech, "pTech", s_file, "DrawQuadCore", 0xfa,
                  "Could not find technique %d in post-shading technique array!", index);

    void* vb = atFarPlane ? p->m_quad2Vb : p->m_quadVb;
    void* ib = p->m_stripIb;
    sub_0b2f490(pCtx, g_179fb98.m_1d0[0], 0, vb, 0x14, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, ib, 0x39, 0);
    sub_0b2f710(pCtx, 8);
    sub_0b32920(pCtx, 0);
    sub_0b4c540(pCtx, pTech->m_vs);
    sub_0b4c580(pCtx, pTech->m_ps);
    sub_0b301c0(pCtx, 4, 0, 0);
}

// Sphere as an indexed triangle list (primitive 5) with a technique's shaders.  Inlined into
// sub_0b91380 and sub_0b91430 [V 0xb914c7..0xb91547].
static inline void DrawSphere(const Unk_PostShapes* p, Unk_GfxContext* pCtx, const Unk_PostTechnique* pTech)
{
    sub_0b2f490(pCtx, g_179fb98.m_1d0[11], 0, p->m_sphereVb, 0x10, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, p->m_sphereIb, 0x39, 0);
    sub_0b2f710(pCtx, 5);
    sub_0b32920(pCtx, 0);
    sub_0b4c540(pCtx, pTech->m_vs);
    sub_0b4c580(pCtx, pTech->m_ps);
    sub_0b301c0(pCtx, p->m_sphereNumIndices, 0, 0);
}

// @func 0x00b90ea0
// Quad with technique 'index' (45 callers): binds the quad constants, then DrawQuadCore with
// the full-screen flag (scale 1, offset 0; exact float compares) and the z = 0 quad.
void sub_0b90ea0(const Unk_PostShapes* p, Unk_GfxContext* pCtx, uint32_t index, bool flipX,
                 bool flipY, float sx, float sy, float ox, float oy)
{
    void* alloc = *(void* const*)(g_1a75f30 + 0x508);
    void* gpu = NULL;
    __m128* pConst = (__m128*)sub_0b436b0(&alloc, 0x60, &gpu);
    FillQuadConstants(pConst, flipX, flipY, sx, sy, ox, oy);
    sub_0b437d0(&alloc, pCtx, pConst, 0x60);
    SetVsConstantBuffers(pCtx, 0, 1, &gpu);
    DrawQuadCore(p, pCtx, index, sx == 1.0f && sy == 1.0f && ox == 0.0f && oy == 0.0f, false);
}

// @func 0x00b91110
// As sub_0b90ea0 with the z = 1 quad.
void sub_0b91110(const Unk_PostShapes* p, Unk_GfxContext* pCtx, uint32_t index, bool flipX,
                 bool flipY, float sx, float sy, float ox, float oy)
{
    void* alloc = *(void* const*)(g_1a75f30 + 0x508);
    void* gpu = NULL;
    __m128* pConst = (__m128*)sub_0b436b0(&alloc, 0x60, &gpu);
    FillQuadConstants(pConst, flipX, flipY, sx, sy, ox, oy);
    sub_0b437d0(&alloc, pCtx, pConst, 0x60);
    SetVsConstantBuffers(pCtx, 0, 1, &gpu);
    DrawQuadCore(p, pCtx, index, sx == 1.0f && sy == 1.0f && ox == 0.0f && oy == 0.0f, true);
}

// @func 0x00b91380
void sub_0b91380(const Unk_PostShapes* p, Unk_GfxContext* pCtx, const Unk_PostTechnique* pTech)
{
    DrawSphere(p, pCtx, pTech);
}

// Transposes the four rows (unpack lo/hi of the row pairs, then of the halves) [V 0xb91464].
static inline Unk_Mat44 Transpose(const Unk_Mat44& m)
{
    __m128 t0 = _mm_unpacklo_ps(m.row[0].m, m.row[1].m);
    __m128 t1 = _mm_unpackhi_ps(m.row[0].m, m.row[1].m);
    __m128 t2 = _mm_unpacklo_ps(m.row[2].m, m.row[3].m);
    __m128 t3 = _mm_unpackhi_ps(m.row[2].m, m.row[3].m);
    Unk_Mat44 r;
    r.row[0] = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(t0), _mm_castps_pd(t2)));
    r.row[1] = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(t0), _mm_castps_pd(t2)));
    r.row[2] = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(t1), _mm_castps_pd(t3)));
    r.row[3] = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(t1), _mm_castps_pd(t3)));
    return r;
}

// @func 0x00b91430
// Sphere with the transposed matrix as vertex constants and a caller-supplied pixel constant
// buffer.
void sub_0b91430(const Unk_PostShapes* p, Unk_GfxContext* pCtx, const Unk_PostTechnique* pTech,
                 const Unk_Mat44* pMat, void* pPsConstants)
{
    void* vsConstants = sub_0ba4cf0(pCtx, Transpose(*pMat));
    SetVsConstantBuffers(pCtx, 0, 1, &vsConstants);
    SetPsConstantBuffers(pCtx, 0, 1, &pPsConstants);
    DrawSphere(p, pCtx, pTech);
}

// @func 0x00b91560
// Cube (36 indices) with the transposed matrix as vertex constants and one vector as pixel
// constants; the technique's third word enables sub_0b32920(ctx, 1) for the draw.
void sub_0b91560(const Unk_PostShapes* p, Unk_GfxContext* pCtx, const Unk_PostTechnique* pTech,
                 const Unk_Mat44* pMat, const Unk_Vec4* pColor)
{
    void* vsConstants = sub_0ba4cf0(pCtx, Transpose(*pMat));
    SetVsConstantBuffers(pCtx, 0, 1, &vsConstants);
    void* psConstants = sub_0ba4eb0(pCtx, *pColor);
    SetPsConstantBuffers(pCtx, 0, 1, &psConstants);

    sub_0b2f490(pCtx, g_179fb98.m_1d0[6], 0, p->m_cubeVb, 0xc, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, p->m_cubeIb, 0x39, 0);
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
// Releases the buffers.  Original behaviour kept: the sphere buffers (+0x40, +0x48) are not
// released [V: the last call is for +0x38].
void sub_0b916d0(Unk_PostShapes* p)
{
    sub_0b43570(&p->m_quadVb);
    sub_0b43570(&p->m_quadIb);
    sub_0b43570(&p->m_triangleVb);
    sub_0b43570(&p->m_quad2Ib);
    sub_0b43570(&p->m_stripIb);
    sub_0b43570(&p->m_quad2Vb);
    sub_0b43570(&p->m_cubeVb);
    sub_0b43570(&p->m_cubeIb);
}
