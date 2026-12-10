// shared/src/ndlib/render/post/post-geometry.cpp (TU 1340, 0xb91730..0xb93cee, 12 functions).
// Reconstruction by o55-rnd-5.  Path from the assert file string (0xb9197b).
//
// Simple meshes (a unit box and spheres) described as vertices, edges and polygons that
// reference edges, plus a list of geometry items (mesh + transform) that are drawn with one
// indirect draw each.  Layouts in unk/render.h (Unk_PostGeometry and friends).
//
// Names with image evidence: FindEdge, CreateSphere, AddGeometry (assert function strings);
// m_numVertex / m_numEdges / m_numPolygons / m_vertexOffset / m_indiceOffset / m_numItems and
// the kMax* constants (assert text).
//
// Reconstructed: the helper pair, FindEdge, 0xb919d0, 0xb91fa0, AddGeometry, 0xb93b70; 0xb91e30
// added by o55-rnd-6 once the post-shading-win.cpp buffer class (Unk_PostBuffer) was declared;
// 0xb921b0 (plane distance, no callers) added by render-1 when merging.
// Left out (see the report): CreateSphere (4310 bytes),
// 0xb933c0 (CreateRawBuffer of buffers.cpp's file-local class), 0xb93730 (render pass).
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>
#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/corelib-memory.h"   // operator new[](size_t, const Unk_AllocContext*)
#include "unk/render.h"           // Unk_PostGeometry, Unk_GfxContext, g_179fb98
#include "unk/ndlib-fx.h"         // g_1a75f30, sub_0b436b0, sub_0b437d0

#define POST_GEOMETRY_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/post/post-geometry.cpp"

// @func 0x00b91730 sym=_ZL11sub_0b91730PcmPKcz
// @func 0x00b917f0 sym=_ZL11sub_0b917f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b91730, sub_0b917f0)

// @func 0x00b91910
// Edge reference of (v0, v1): edge index, bit 11 set when the edge is stored as (v1, v0).
// The +1 / -1 direction value is INFERRED from the `== -1` test of a sign-extended bit.
uint32_t FindEdge(uint32_t v0, uint32_t v1, const Unk_PostEdge* pEdges, uint32_t numEdges)
{
    uint32_t index = 0;
    bool reversed = false;
    bool bFound = false;
    for (uint32_t i = 0; i < numEdges; ++i) {
        const uint32_t a = pEdges[i].m_v0;
        const uint32_t b = pEdges[i].m_v1;
        int dir = 0;
        if (a == v0 && b == v1)
            dir = 1;
        else if (b == v0 && a == v1)
            dir = -1;
        if (dir != 0) {
            index = i;
            reversed = dir == -1;
            bFound = true;
            break;
        }
    }
    RECON_ASSERT(bFound, "bFound", POST_GEOMETRY_FILE, "FindEdge", 0x28);
    return index | ((uint32_t)reversed << 11);
}

// @func 0x00b919d0
// Polygon (a, b, c[, d]) as edge references; a triangle closes with (c, a).
void sub_0b919d0(Unk_PostPolygon* pPoly, uint32_t numSides, uint32_t a, uint32_t b, uint32_t c, uint32_t d,
                 const Unk_PostEdge* pEdges, uint32_t numEdges)
{
    pPoly->m_numSides = numSides;
    pPoly->m_e0 = FindEdge(a, b, pEdges, numEdges);
    pPoly->m_e1 = FindEdge(b, c, pEdges, numEdges);
    pPoly->m_e2 = FindEdge(c, numSides == 3 ? a : d, pEdges, numEdges);
    if (numSides == 4)
        pPoly->m_e3 = FindEdge(d, a, pEdges, numEdges);
}

// @func 0x00b91e30
// The mesh's vertex (12 bytes each), edge (4 bytes) and polygon (8 bytes) buffers, each a new
// Unk_PostBuffer filled from the given arrays (memory context 0xd, flags 0x88).
void sub_0b91e30(Unk_PostGeoMesh* pMesh, void* pDesc, const float* pVertices, const Unk_PostEdge* pEdges,
                 const Unk_PostPolygon* pPolygons)
{
    Unk_GfxDevice* const pDevice = (Unk_GfxDevice*)pDesc;

    Unk_PostBuffer* const pVb = new Unk_PostBuffer;
    sub_0b852b0(pVb, 2, false);
    pMesh->m_10 = pVb;
    Unk_AllocContext vbCtx;
    vbCtx.field_00 = 0xd;
    sub_0b85680(pVb, pDevice, &vbCtx, pMesh->m_numVertex * 12, 0, 0x88, 0, pVertices);

    Unk_PostBuffer* const pEb = new Unk_PostBuffer;
    sub_0b852b0(pEb, 2, false);
    pMesh->m_18 = pEb;
    Unk_AllocContext ebCtx;
    ebCtx.field_00 = 0xd;
    sub_0b85680(pEb, pDevice, &ebCtx, pMesh->m_numEdges * 4, 0, 0x88, 0, pEdges);

    Unk_PostBuffer* const pPb = new Unk_PostBuffer;
    sub_0b852b0(pPb, 2, false);
    pMesh->m_20 = pPb;
    Unk_AllocContext pbCtx;
    pbCtx.field_00 = 0xd;
    sub_0b85680(pPb, pDevice, &pbCtx, pMesh->m_numPolygons * 8, 0, 0x88, 0, pPolygons);
}

// @func 0x00b91fa0
// The box mesh: 8 corners of [-1, 1]^3, 12 edges, 6 quads.
void sub_0b91fa0(Unk_PostGeoMesh* pMesh, void* pDesc)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x36;
    PushAllocator(&ctx, "", 0, "");

    pMesh->m_numVertex = 8;
    pMesh->m_numEdges = 12;
    pMesh->m_numPolygons = 6;
    pMesh->m_0c = 1.0f;

    const float vertices[8 * 3] = {      // 0x1182d80
        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f, -1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f, -1.0f,
    };
    const Unk_PostEdge edges[12] = {     // 0x1182de0 and immediates
        { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 },
        { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 },
        { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 },
    };
    Unk_PostPolygon polygons[6];
    sub_0b919d0(&polygons[0], 4, 3, 2, 1, 0, edges, 12);
    sub_0b919d0(&polygons[1], 4, 4, 5, 6, 7, edges, 12);
    sub_0b919d0(&polygons[2], 4, 0, 1, 5, 4, edges, 12);
    sub_0b919d0(&polygons[3], 4, 1, 2, 6, 5, edges, 12);
    sub_0b919d0(&polygons[4], 4, 2, 3, 7, 6, edges, 12);
    sub_0b919d0(&polygons[5], 4, 3, 0, 4, 7, edges, 12);
    sub_0b91e30(pMesh, pDesc, vertices, edges, polygons);
    PopAllocator();
}

// @func 0x00b921b0
// Distance from the origin of the plane through vertices i0, i1, i2 of a packed float3 array:
// |dot(n, v0)| with n the normalised cross product (v1 - v0) x (v2 - v0); n is not normalised
// when its length is at most 2^-63 (constant 0x1182e24).  No references (dead code).
float sub_0b921b0(const float* pVerts, int32_t i0, int32_t i1, int32_t i2)
{
    const float* p0 = pVerts + (int64_t)i0 * 3;
    const float* p1 = pVerts + (int64_t)i1 * 3;
    const float* p2 = pVerts + (int64_t)i2 * 3;
    float e1x = p1[0] - p0[0], e1y = p1[1] - p0[1], e1z = p1[2] - p0[2];
    float e2x = p2[0] - p0[0], e2y = p2[1] - p0[1], e2z = p2[2] - p0[2];
    float nx = e1y * e2z - e1z * e2y;
    float ny = e1z * e2x - e1x * e2z;
    float nz = e1x * e2y - e1y * e2x;
    float len = sqrtf(nz * nz + (nx * nx + ny * ny));
    float inv = (1.0842022e-19f >= len) ? 1.0f : 1.0f / len;
    __m128 n = _mm_setr_ps(nx * inv, ny * inv, nz * inv, 0.0f);
    __m128 p = _mm_setr_ps(p0[0], p0[1], p0[2], 0.0f);
    return _mm_cvtss_f32(UnkV_Abs(UnkV_HSum3(_mm_mul_ps(p, n))));
}

// @func 0x00b93500
Unk_PostGeoItem* AddGeometry(Unk_PostGeometry* pGeo, uint32_t meshIndex, const Unk_Mat44* pMat,
                             const Unk_PostGeoParams* pParams, float f)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x34;
    PushAllocator(&ctx, "", 0, "");

    Unk_PostGeoItem* const pItem = new Unk_PostGeoItem;
    pItem->m_08 = meshIndex;
    pItem->m_10 = *pMat;
    pItem->m_50 = pGeo->m_vertexOffset;
    pItem->m_54 = pGeo->m_indiceOffset;
    pItem->m_5c = f;
    pItem->m_58 = pGeo->m_numItems;
    pItem->m_68 = NULL;
    pItem->m_00 = pGeo->m_e0;
    if (pParams) {
        Unk_AllocContext paramCtx;
        paramCtx.field_00 = 0x32;
        pItem->m_60 = new (&paramCtx) Unk_PostGeoParams[1];   // INFERRED element type
        *pItem->m_60 = *pParams;
    } else {
        pItem->m_60 = NULL;
    }

    pGeo->m_numItems++;
    pGeo->m_vertexOffset += pGeo->m_meshes[meshIndex].m_numVertex * 2;
    pGeo->m_indiceOffset += pGeo->m_meshes[meshIndex].m_numPolygons * 12;
    RECON_ASSERT(pGeo->m_vertexOffset <= kMaxNumVertexOutput, "m_vertexOffset <= kMaxNumVertexOutput",
                 POST_GEOMETRY_FILE, "AddGeometry", 0x12e);
    RECON_ASSERT(pGeo->m_indiceOffset <= kMaxNumTriangleOutput * 3, "m_indiceOffset <= kMaxNumTriangleOutput * 3",
                 POST_GEOMETRY_FILE, "AddGeometry", 0x12f);
    RECON_ASSERT(pGeo->m_numItems <= kMaxNumGeometryOutput, "m_numItems <= kMaxNumGeometryOutput",
                 POST_GEOMETRY_FILE, "AddGeometry", 0x130);
    pGeo->m_e0 = pItem;
    PopAllocator();
    return pItem;
}

// @func 0x00b93b70
// Draw one item: transposed matrix g_1a75f30 +0x800 as vertex constants, the output vertex
// and index ranges written for this item, indirect draw from its argument slot (32 bytes).
void sub_0b93b70(Unk_PostGeometry* pGeo, Unk_GfxContext* pCtx, const Unk_PostGeoItem* pItem)
{
    if (!pItem)
        return;

    void* pAlloc = *(void**)(g_1a75f30 + 0x5c8);
    void* pGpu = NULL;
    float* const pConst = (float*)sub_0b436b0(&pAlloc, 0x40, &pGpu);
    const float* const pSrc = (const float*)(g_1a75f30 + 0x800);   // 4x4 matrix, rows [I]
    const __m128 r0 = _mm_loadu_ps(pSrc + 0);
    const __m128 r1 = _mm_loadu_ps(pSrc + 4);
    const __m128 r2 = _mm_loadu_ps(pSrc + 8);
    const __m128 r3 = _mm_loadu_ps(pSrc + 12);
    const __m128d t0 = _mm_castps_pd(_mm_unpacklo_ps(r0, r1));
    const __m128d t1 = _mm_castps_pd(_mm_unpackhi_ps(r0, r1));
    const __m128d t2 = _mm_castps_pd(_mm_unpacklo_ps(r2, r3));
    const __m128d t3 = _mm_castps_pd(_mm_unpackhi_ps(r2, r3));
    _mm_storeu_pd((double*)(pConst + 0), _mm_unpacklo_pd(t0, t2));    // transpose
    _mm_storeu_pd((double*)(pConst + 4), _mm_unpackhi_pd(t0, t2));
    _mm_storeu_pd((double*)(pConst + 8), _mm_unpacklo_pd(t1, t3));
    _mm_storeu_pd((double*)(pConst + 12), _mm_unpackhi_pd(t1, t3));
    sub_0b437d0(&pAlloc, pCtx, pConst, 0x40);

    sub_0b30710(pCtx, pItem->m_68);
    SetVsConstantBuffers(pCtx, 0, 1, &pGpu);
    sub_0b2f490(pCtx, g_179fb98.m_1d0[6], 0, pGeo->m_80, 0xc, 0, pItem->m_50 * 12,
                pGeo->m_meshes[pItem->m_08].m_numVertex * 2);
    sub_0b2f670(pCtx, pGeo->m_a0, 0x2a, pItem->m_54 * 4);
    sub_0b2f710(pCtx, 5);
    sub_0b32920(pCtx, 0);
    sub_0b302b0(pCtx, pGeo->m_c0, pItem->m_58 << 5);
}
