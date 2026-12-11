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
// 0xb933c0 (create: three raw buffers, box and two spheres) and 0xb93730 (compute pass)
// added by render-26.
// CreateSphere (0xb922e0) added by render-45: rings x segments vertices between two poles
// (the second pole collapses to the origin for caps below 180 degrees), edges, polygons and
// m_0c from the smallest plane distance of the closing triangles (the inlined 0xb921b0).
// Parameter roles (rings, segments, angle in degrees) from the code.  Not reconstructed: none.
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

// The edge {v0, v1} as one word (the image writes the packed dword whole).
static inline Unk_PostEdge UnkP_Edge(uint32_t v0, uint32_t v1)
{
    Unk_PostEdge e = { v0, v1 };
    return e;
}

// Polygon i of CreateSphere: built by sub_0b919d0 into a temporary and copied 7 bytes
// (dword, word, byte), so byte +7 of the array element is never written.  [V] 0xb92a8d
static inline void UnkP_SpherePoly(Unk_PostPolygon* pPolygons, uint32_t i, uint32_t numSides, uint32_t a,
                                   uint32_t b, uint32_t c, uint32_t d, const Unk_PostEdge* pEdges,
                                   const Unk_PostGeoMesh* pMesh)
{
    Unk_PostPolygon tmp;
    sub_0b919d0(&tmp, numSides, a, b, c, d, pEdges, pMesh->m_numEdges);
    __builtin_memcpy(&pPolygons[i], &tmp, 7);
}

// @func 0x00b922e0
// CreateSphere [N]: a sphere (or a cap of it) of 'rings' rings of 'segments' vertices
// between the pole (0, 1, 0) and the pole vertex 1, which is (0, -1, 0) for a full
// sphere (angle >= 180) and (0, 0, 0) for a cap, whose rings then span 'angle' degrees
// (a cone-like cap).  Vertex (ring i, segment j) = (sin(t) sin(p), cos(p), cos(t) sin(p))
// with p = i * step, t = j * 2pi / segments.  Edges: pole to first ring, between rings,
// last ring to vertex 1, around each ring; polygons: top triangle fan, quads between
// rings, bottom fan.  m_0c = 1.01 / d, d the smallest |plane distance from the origin|
// of the closing polygons' triangles (for a cap: 2 * (1.01 / d - 1) + 1, without the
// bottom fan).  The three arrays are stack allocations handed to sub_0b91e30.
// (rings = a, segments = b, angle = f of the shared declaration; callers pass 10, 20.)
void CreateSphere(Unk_PostGeoMesh* pMesh, void* pDesc, uint32_t rings, uint32_t segments, float angle)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x36;
    PushAllocator(&ctx, "", 0, "");

    float step;
    if (180.0f > angle)
        step = angle / 180.0f * 3.14159250f / (float)rings;
    else
        step = 3.14159250f / (float)(rings + 1);

    pMesh->m_numVertex = rings * segments + 2;
    pMesh->m_numEdges = (rings + rings + 1) * segments;
    pMesh->m_numPolygons = (rings + 1) * segments;
    // Stack arrays (sizes rounded to 16 bytes, aligned to 16).  [V] 0xb92387..0xb9243d
    float* const vertices = (float*)(((uintptr_t)__builtin_alloca(
        ((uint64_t)(rings * segments + 2) * 12 + 0x1f) & ~(uint64_t)0xf) + 15) & ~(uintptr_t)15);
    Unk_PostEdge* const edges = (Unk_PostEdge*)(((uintptr_t)__builtin_alloca(
        ((uint64_t)((rings + rings + 1) * segments) * 4 + 0x1f) & ~(uint64_t)0xf) + 15) & ~(uintptr_t)15);
    Unk_PostPolygon* const polygons = (Unk_PostPolygon*)(((uintptr_t)__builtin_alloca(
        ((uint64_t)((rings + 1) * segments) * 8 + 0x1f) & ~(uint64_t)0xf) + 15) & ~(uintptr_t)15);

    vertices[0] = 0.0f;
    vertices[1] = 1.0f;
    vertices[2] = 0.0f;
    vertices[3] = 0.0f;
    vertices[4] = !(angle < 180.0f) ? -1.0f : 0.0f;
    vertices[5] = 0.0f;
    uint32_t vertexIdx = 2;
    for (uint32_t i = 1; i <= rings; ++i) {
        const float p = (float)i * step;
        const float sinP = _FSin(p, 0);
        const float cosP = _FSin(p, 1);
        for (uint32_t j = 0; j < segments; ++j) {
            const float t = (float)j * (6.28318501f / (float)segments);
            vertices[vertexIdx * 3 + 0] = _FSin(t, 0) * sinP;
            vertices[vertexIdx * 3 + 1] = cosP;
            vertices[vertexIdx * 3 + 2] = _FSin(t, 1) * sinP;
            ++vertexIdx;
        }
    }
    RECON_ASSERT(vertexIdx == pMesh->m_numVertex && pMesh->m_numVertex < 1024,
                 "vertexIdx == m_numVertex && m_numVertex < 1024", POST_GEOMETRY_FILE, "CreateSphere", 0xa4);

    // (Unsigned counts: rings == 0 or segments == 0 make the 'n - 1' loops run ~2^32
    // times, as in the image.)
    uint32_t edgeIndex = 0;
    for (uint32_t j = 0; j < segments; ++j)
        edges[edgeIndex++] = UnkP_Edge(0, 2 + j);
    uint32_t base = 2;
    for (uint32_t i = 0; i < rings - 1; ++i) {
        for (uint32_t j = 0; j < segments; ++j)
            edges[edgeIndex++] = UnkP_Edge(base + j, base + segments + j);
        base += segments;
    }
    for (uint32_t j = 0; j < segments; ++j)
        edges[edgeIndex++] = UnkP_Edge(base + j, 1);
    for (uint32_t i = 0; i < rings; ++i) {
        const uint32_t start = 2 + i * segments;
        for (uint32_t j = 0; j < segments - 1; ++j)
            edges[edgeIndex++] = UnkP_Edge(start + j, start + j + 1);
        edges[edgeIndex++] = UnkP_Edge(start + segments - 1, start);
    }
    RECON_ASSERT(edgeIndex == pMesh->m_numEdges && pMesh->m_numEdges < 1024,
                 "edgeIndex == m_numEdges && m_numEdges < 1024", POST_GEOMETRY_FILE, "CreateSphere", 0xcc);

    // Top fan, then the closing triangle; d tracks the smallest plane distance.
    uint32_t polygonIndex = 0;
    for (uint32_t j = 0; j < segments - 1; ++j)
        UnkP_SpherePoly(polygons, polygonIndex++, 3, 0, j + 2, j + 3, 0, edges, pMesh);
    UnkP_SpherePoly(polygons, polygonIndex++, 3, 0, segments + 1, 2, 0, edges, pMesh);
    float d = sub_0b921b0(vertices, 0, segments + 1, 2);

    // Quads between rings; the closing quad's two triangles update d.
    uint32_t a = 2;
    for (uint32_t i = 0; i < rings - 1; ++i) {
        for (uint32_t j = 0; j < segments - 1; ++j)
            UnkP_SpherePoly(polygons, polygonIndex++, 4, a + j, a + segments + j, a + segments + j + 1, a + j + 1,
                            edges, pMesh);
        const uint32_t aEnd = a + segments - 1;
        const uint32_t bEnd = aEnd + segments;
        UnkP_SpherePoly(polygons, polygonIndex++, 4, aEnd, bEnd, bEnd + 1 - segments, aEnd + 1 - segments, edges,
                        pMesh);
        const float d1 = sub_0b921b0(vertices, aEnd, bEnd, bEnd + 1 - segments);
        d = d < d1 ? d : d1;
        const float d2 = sub_0b921b0(vertices, aEnd, bEnd + 1 - segments, aEnd + 1 - segments);
        d = d < d2 ? d : d2;
        a += segments;
    }

    // Bottom fan to vertex 1.
    for (uint32_t j = 0; j < segments - 1; ++j)
        UnkP_SpherePoly(polygons, polygonIndex++, 3, a + j, 1, a + j + 1, 0, edges, pMesh);
    const uint32_t lastEnd = a + segments - 1;
    UnkP_SpherePoly(polygons, polygonIndex++, 3, lastEnd, 1, lastEnd + 1 - segments, 0, edges, pMesh);

    if (180.0f > angle) {
        pMesh->m_0c = (1.01f / d + -1.0f) * 2.0f + 1.0f;   // (x + x in the image)
    } else {
        const float d3 = sub_0b921b0(vertices, lastEnd, 1, lastEnd + 1 - segments);
        pMesh->m_0c = 1.01f / (d < d3 ? d : d3);
    }
    RECON_ASSERT(polygonIndex == pMesh->m_numPolygons && pMesh->m_numPolygons < 1024,
                 "polygonIndex == m_numPolygons && m_numPolygons < 1024", POST_GEOMETRY_FILE, "CreateSphere", 0xfd);
    sub_0b91e30(pMesh, pDesc, vertices, edges, polygons);
    PopAllocator();
}

// @func 0x00b933c0
// Create the set (caller render-mgr.cpp 0xa86c60 with g_1a793c0): the three output buffers
// (Unk_RwBuffer at +0x80 / +0xa0 / +0xc0, format 0xd), the box (mesh 2) and two spheres
// (meshes 0 and 1), then clear the item list and counters (memory context 0x36) [V].
void sub_0b933c0(uint8_t* p, Unk_GfxDevice* pDevice)
{
    Unk_PostGeometry* const pGeo = (Unk_PostGeometry*)p;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x36;
    PushAllocator(&ctx, "", 0, "");

    ((Unk_RwBuffer*)&pGeo->m_80)->CreateRawBuffer(pDevice, Unk_GpuFormat(0xd), 0xc0000, 0, 0x89, 0, 0);
    ((Unk_RwBuffer*)&pGeo->m_a0)->CreateRawBuffer(pDevice, Unk_GpuFormat(0xd), 0xc0000, 0, 0x8a, 0, 0);
    ((Unk_RwBuffer*)&pGeo->m_c0)->CreateRawBuffer(pDevice, Unk_GpuFormat(0xd), 0x8000, 0, 0x88, 1, 0);
    sub_0b91fa0(&pGeo->m_meshes[2], pDevice);
    CreateSphere(&pGeo->m_meshes[0], pDevice, 10, 20, 180.0f);
    CreateSphere(&pGeo->m_meshes[1], pDevice, 10, 20, 45.0f);
    pGeo->m_e0 = NULL;
    pGeo->m_numItems = 0;
    pGeo->m_vertexOffset = 0;
    pGeo->m_indiceOffset = 0;
    PopAllocator();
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

// @func 0x00b93730
// Compute pass over the item list: binds the three output buffers' RW views, the compute shader
// g_1a75f30 +0x180, and per item a 0x60-byte constant block (mesh counts, whether parameters
// exist, the item's output offsets, the angle m_5c converted to radians in double precision,
// columns 0..2 of the transform, the camera's near plane), the 0x80-byte parameter block (left
// as allocated when the item has none), the mesh's three buffer views; one 1x1x1 dispatch that
// writes its label to the item's m_68.  Unbinds everything at the end [V].
void sub_0b93730(Unk_PostGeometry* pGeo, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView)
{
    const Unk_RenderCamera* const pCam = sub_0abb180(pView);
    const Unk_Vec4f dir = pCam->m_220;
    const Unk_Vec4f pos = pCam->m_230;
    const float near = pCam->m_248;
    sub_0b30860(pCtx);

    void* noViews[3] = { NULL, NULL, NULL };
    void* noUavs[3] = { NULL, NULL, NULL };
    void* uavs[3] = { NULL, NULL, NULL };
    uavs[0] = (&pGeo->m_80)[2];   // Unk_RwBuffer::m_rwView of the three buffers (+0x90 / +0xb0 / +0xd0)
    uavs[1] = (&pGeo->m_a0)[2];
    uavs[2] = (&pGeo->m_c0)[2];
    sub_0b32230(pCtx, 0, 3, uavs);
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x180));

    Unk_PostGeoItem* pItem = pGeo->m_e0;
    if (pItem) {
        // Near plane: the view direction with w = -(dir . pos) - (near + 0.01).
        Unk_Vec4f plane = dir;
        plane.m[3] = -(dir.m[2] * pos.m[2] + (dir.m[0] * pos.m[0] + dir.m[1] * pos.m[1])) - (near + 0.01f);
        do {
            const Unk_PostGeoMesh& mesh = pGeo->m_meshes[pItem->m_08];

            void* pAlloc = *(void**)(g_1a75f30 + 0x6b8);
            void* pGpu = NULL;
            uint32_t* const c = (uint32_t*)sub_0b436b0(&pAlloc, 0x60, &pGpu);
            c[0] = mesh.m_numVertex;
            c[1] = mesh.m_numEdges;
            c[2] = mesh.m_numPolygons;
            c[3] = pItem->m_60 != NULL;
            c[4] = pItem->m_50;
            c[5] = pItem->m_54;
            c[6] = pItem->m_58 << 5;
            *(float*)&c[7] = (float)((double)(pItem->m_5c / 180.0f) * 3.141592653589793);
            const float* const m = (const float*)&pItem->m_10;
            float* const f = (float*)c;
            for (uint32_t col = 0; col < 3; ++col)
                for (uint32_t row = 0; row < 4; ++row)
                    f[8 + col * 4 + row] = m[row * 4 + col];
            f[0x14] = plane.m[0];
            f[0x15] = plane.m[1];
            f[0x16] = plane.m[2];
            f[0x17] = plane.m[3];
            void* pAlloc2 = *(void**)(g_1a75f30 + 0x6b8);
            sub_0b437d0(&pAlloc2, pCtx, c, 0x60);
            void* views[3] = { NULL, NULL, NULL };
            sub_0b31df0(pCtx, 0, 1, &pGpu);

            void* pAlloc3 = *(void**)(g_1a75f30 + 0x6c0);
            void* pGpu2 = NULL;
            Unk_PostGeoParams* const pParams = (Unk_PostGeoParams*)sub_0b436b0(&pAlloc3, 0x80, &pGpu2);
            if (pItem->m_60)
                *pParams = *pItem->m_60;
            void* pAlloc4 = *(void**)(g_1a75f30 + 0x6c0);
            sub_0b437d0(&pAlloc4, pCtx, pParams, 0x80);
            sub_0b31df0(pCtx, 1, 1, &pGpu2);

            views[0] = ((Unk_PostBuffer*)mesh.m_10)->m_18;
            views[1] = ((Unk_PostBuffer*)mesh.m_18)->m_18;
            views[2] = ((Unk_PostBuffer*)mesh.m_20)->m_18;
            sub_0b32210(pCtx, 0, 3, views);
            sub_0b30340(pCtx, 1, 1, 1, &pItem->m_68);
            pItem = pItem->m_00;
        } while (pItem);
    }
    sub_0b32210(pCtx, 0, 3, noViews);
    sub_0b32230(pCtx, 0, 3, noUavs);
    sub_0b30870(pCtx);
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
