// shared/src/gamelib/gameplay/nav/nav-mesh-shared.cpp (TU 901, 0x89b430..0x89df7e, 26 functions).
// Reconstruction by o55-nav-5.  Path from the assert strings ('GetLinkedPoly').
//
// Nav poly / nav mesh queries shared by the game and the path finder: poly centre and
// bounds (mesh-local, parent space, world), the poly on the other side of a link, an XZ
// point-in-quad test, projection of a point onto a poly's plane, the closest point of a
// poly (distance = |dy| + XZ distance), and mesh searches over the poly bit grid at mesh
// +0xa0 (Unk_BitGrid, tu_1394.cpp): the poly under a point, the closest poly, the polys
// within a radius, and an XZ move across the polys that stops at outer or blocked edges.
//
// Spaces: vertices are mesh-local; "parent space" adds Unk_NavMesh::m_50; world space then
// applies the mesh locator (+0x80).  Points built from three floats are (x, y, z, y).
// Poly flags (+0x61): 0x10 blocked (skipped by the searches), 0x20 link poly.
//
// Names with image evidence: GetLinkedPoly (assert function name, 0x89bdc0); the symbols keep
// their placeholders because other TUs already call them by those names.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/msg.h"          // ScopedTempAllocator
#include "unk/nav.h"
#include "unk/ndlib-util.h"   // Unk_BitGrid, sub_0bf1d10, sub_0bf2820
#include "unk/simd-vec.h"

typedef uint8_t  U8;
typedef uint32_t U32;
typedef uint64_t U64;

#define NAV_MESH_SHARED_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-mesh-shared.cpp"
#define NAV_MESH_H ".\\gamelib/gameplay/nav/nav-mesh.h"

static const U32 kNoPoly = 0xffffffff;

// Inlined nav-mesh.h accessors.
static inline Unk_NavPoly* GetPoly(const Unk_NavMesh* pMesh, U32 i)
{
    RECON_ASSERT(i < pMesh->m_numPolys, "i < m_polyCount", NAV_MESH_H, "GetPoly", 0x124);
    return &pMesh->m_pPolys[i];
}
static inline const Unk_NavMesh::Unk_NavMeshLink* GetLink(const Unk_NavMesh* pMesh, U32 i)
{
    RECON_ASSERT(i < pMesh->m_linkCount, "i < m_linkCount", NAV_MESH_H, "GetLink", 0x125);
    return &pMesh->m_links[i];
}

static inline const Unk_BitGrid* PolyGrid(const Unk_NavMesh* pMesh)
{
    return (const Unk_BitGrid*)pMesh->m_polyGrid;
}

// Mesh of a poly through its handle.
static inline Unk_NavMesh* PolyMesh(const Unk_NavPoly* pPoly)
{
    Unk_NavMeshHandle h;
    h.m_id = pPoly->m_meshId;
    return sub_08990d0(&h);
}

static inline float Lane0(__m128 v) { return _mm_cvtss_f32(v); }

// (x, y, z, y): a point from three floats.
static inline __m128 MakePoint(float x, float y, float z)
{
    return _mm_unpacklo_ps(_mm_unpacklo_ps(_mm_set1_ps(x), _mm_set1_ps(z)), _mm_set1_ps(y));
}

static inline __m128 Vertex(const Unk_NavPoly* pPoly, U32 i)
{
    return MakePoint(pPoly->m_verts[i][0], pPoly->m_verts[i][1], pPoly->m_verts[i][2]);
}

// Vertex in parent space.
static inline __m128 VertexPs(const Unk_NavPoly* pPoly, U32 i)
{
    const Unk_NavMesh* pMesh = PolyMesh(pPoly);
    return _mm_add_ps(Vertex(pPoly, i), pMesh->m_50.m);
}

// Vertex in world space.
static inline __m128 VertexWs(const Unk_NavPoly* pPoly, U32 i)
{
    const Unk_NavMesh* pMesh = PolyMesh(pPoly);
    const __m128 p = _mm_add_ps(Vertex(pPoly, i), pMesh->m_50.m);
    return _mm_add_ps(UnkQ_Rotate(pMesh->m_locator.m_rot.m, p), pMesh->m_locator.m_pos.m);
}

// (e.z, 0, -e.x, 0): XZ perpendicular of an edge (inside is >= 0 for the poly winding).
static inline __m128 PerpXZ(__m128 e)
{
    const __m128 zero = _mm_setzero_ps();
    return _mm_unpackhi_ps(_mm_blend_ps(e, _mm_sub_ps(zero, UnkV_Splat0(e)), 8), zero);
}

// (-e.z, 0, e.x, 0): the opposite perpendicular.
static inline __m128 PerpXZOut(__m128 e)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 t = _mm_castpd_ps(_mm_blend_pd(_mm_castps_pd(_mm_sub_ps(zero, UnkV_Splat2(e))),
                                                _mm_castps_pd(e), 1));
    return _mm_unpackhi_ps(_mm_permute_ps(t, 0x34), zero);
}

// |v.y| + XZ length of v (0 below FLT_MIN).
static inline __m128 YPlusXZLength(__m128 v)
{
    const __m128 sq = _mm_mul_ps(v, v);
    const __m128 dy = _mm_and_ps(UnkV_Splat1(v), _mm_castsi128_ps(_mm_set1_epi32(0x7fffffff)));
    return _mm_add_ps(dy, UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq))));
}

// 65536-bit poly set filled by the grid queries.  INFERRED type.
struct Unk_PolyBitSet
{
    U64 m_words[0x400];
};

// Inlined bit-set iteration: lowest set bit at or after a position; ~0 when none.
static inline U64 LowestBitIndex(U64 word, U64 base)
{
    return (base | 63) - (U64)__builtin_clzll(word & (0 - word));
}
static inline U64 FirstSetBit(const U64* pWords)
{
    for (U32 w = 0; w <= 0x3ff; w++) {
        if (pWords[w])
            return LowestBitIndex(pWords[w], (U64)w << 6);
    }
    return ~(U64)0;
}
static inline U64 NextSetBit(const U64* pWords, U64 i)
{
    const U64 bit = (U64)1 << (i & 63);
    const U64 word = pWords[i >> 6] & ~((bit - 1) | bit);
    if (word)
        return LowestBitIndex(word, i);
    for (U64 w = (i >> 6) + 1; w <= 0x3ff; w++) {
        if (pWords[w])
            return LowestBitIndex(pWords[w], w << 6);
    }
    return ~(U64)0;
}

// @func 0x0089b430
// INFERRED: poly centre (mesh-local): the mean of 3 or 4 vertices.
Unk_Vec4 sub_089b430(const Unk_NavPoly* pPoly)
{
    const __m128 v0 = Vertex(pPoly, 0);
    const __m128 v1 = Vertex(pPoly, 1);
    const __m128 v2 = Vertex(pPoly, 2);
    if (pPoly->m_numAdjacent == 3)
        return _mm_mul_ps(_mm_add_ps(_mm_add_ps(v0, v1), v2), _mm_set1_ps(0.333333343f));
    return _mm_mul_ps(_mm_add_ps(_mm_add_ps(_mm_add_ps(v0, v1), v2), Vertex(pPoly, 3)), _mm_set1_ps(0.25f));
}

// @func 0x0089b4e0
// INFERRED: minimum corner of the 4 vertices (mesh-local).
Unk_Vec4 sub_089b4e0(const Unk_NavPoly* pPoly)
{
    return _mm_min_ps(_mm_min_ps(Vertex(pPoly, 0), Vertex(pPoly, 1)), _mm_min_ps(Vertex(pPoly, 2), Vertex(pPoly, 3)));
}

// @func 0x0089b570
// INFERRED: maximum corner of the 4 vertices (mesh-local).
Unk_Vec4 sub_089b570(const Unk_NavPoly* pPoly)
{
    return _mm_max_ps(_mm_max_ps(Vertex(pPoly, 0), Vertex(pPoly, 1)), _mm_max_ps(Vertex(pPoly, 2), Vertex(pPoly, 3)));
}

// @func 0x0089b600
// INFERRED: minimum corner of the 4 vertices in parent space (mesh looked up per vertex).
Unk_Vec4 sub_089b600(const Unk_NavPoly* pPoly)
{
    const __m128 m01 = _mm_min_ps(VertexPs(pPoly, 0), VertexPs(pPoly, 1));
    const __m128 m23 = _mm_min_ps(VertexPs(pPoly, 2), VertexPs(pPoly, 3));
    return _mm_min_ps(m01, m23);
}

// @func 0x0089b730
// INFERRED: maximum corner of the 4 vertices in parent space.
Unk_Vec4 sub_089b730(const Unk_NavPoly* pPoly)
{
    const __m128 m01 = _mm_max_ps(VertexPs(pPoly, 0), VertexPs(pPoly, 1));
    const __m128 m23 = _mm_max_ps(VertexPs(pPoly, 2), VertexPs(pPoly, 3));
    return _mm_max_ps(m01, m23);
}

// @func 0x0089b860
// INFERRED: minimum corner of the 4 vertices in world space.
Unk_Vec4 sub_089b860(const Unk_NavPoly* pPoly)
{
    const __m128 m01 = _mm_min_ps(VertexWs(pPoly, 0), VertexWs(pPoly, 1));
    const __m128 m23 = _mm_min_ps(VertexWs(pPoly, 2), VertexWs(pPoly, 3));
    return _mm_min_ps(m01, m23);
}

// @func 0x0089bb10
// INFERRED: maximum corner of the 4 vertices in world space.
Unk_Vec4 sub_089bb10(const Unk_NavPoly* pPoly)
{
    const __m128 m01 = _mm_max_ps(VertexWs(pPoly, 0), VertexWs(pPoly, 1));
    const __m128 m23 = _mm_max_ps(VertexWs(pPoly, 2), VertexWs(pPoly, 3));
    return _mm_max_ps(m01, m23);
}

// @func 0x0089bdc0
// GetLinkedPoly (assert function name): the poly a link poly leads to, NULL when the link is
// not attached.
Unk_NavPoly* sub_089bdc0(const Unk_NavPoly* pPoly)
{
    const Unk_NavMesh* pNavMesh = PolyMesh(pPoly);
    if (pNavMesh) {
        const Unk_NavMesh::Unk_NavMeshLink* pLink = GetLink(pNavMesh, pPoly->m_iLink);
        Unk_NavMeshHandle hOther = pLink->m_hMesh;   // copied to the stack (0x89be41)
        const Unk_NavMesh* pOther = sub_08990d0(&hOther);
        if (!pOther)
            return NULL;
        return GetPoly(pOther, pLink->m_iPoly);
    }
    RECON_ASSERT(pNavMesh, "pNavMesh", NAV_MESH_SHARED_FILE, "GetLinkedPoly", 0x62);
    return NULL;
}

// @func 0x0089bef0
// INFERRED: p is inside the quad in XZ (on the inner side of all four edges, or on them).
bool sub_089bef0(const Unk_NavPoly* pPoly, const Unk_Vec4& p)
{
    const __m128 v0 = Vertex(pPoly, 0);
    const __m128 v1 = Vertex(pPoly, 1);
    const __m128 v2 = Vertex(pPoly, 2);
    const __m128 v3 = Vertex(pPoly, 3);
    const float d0 = Lane0(UnkV_HSum3(_mm_mul_ps(PerpXZ(_mm_sub_ps(v1, v0)), _mm_sub_ps(p.m, v0))));
    const float d1 = Lane0(UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(p.m, v1), PerpXZ(_mm_sub_ps(v2, v1)))));
    const float d2 = Lane0(UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(p.m, v2), PerpXZ(_mm_sub_ps(v3, v2)))));
    const float d3 = Lane0(UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(p.m, v3), PerpXZ(_mm_sub_ps(v0, v3)))));
    return UnkV_AllTrue(_mm_cmple_ps(_mm_setzero_ps(), _mm_setr_ps(d0, d1, d2, d3)));
}

// @func 0x0089c070
// INFERRED: drops p (mesh-local) vertically onto the plane of the poly: the triangle for a
// triangle, else the half of the quad (split along its shorter diagonal) on p's side.
// Writes the point (p.x, plane y, p.z) and the unit plane normal.
void sub_089c070(const Unk_NavPoly* pPoly, Unk_Vec4* pPos, Unk_Vec4* pNormal, const Unk_Vec4& p)
{
    const __m128 zero = _mm_setzero_ps();
    __m128 t0;
    __m128 t1;
    __m128 t2;
    const __m128 v0 = Vertex(pPoly, 0);
    const __m128 v1 = Vertex(pPoly, 1);
    const __m128 v2 = Vertex(pPoly, 2);
    if (pPoly->m_numAdjacent > 3) {
        const __m128 d02 = _mm_sub_ps(v2, v0);
        const __m128 d13 = _mm_sub_ps(Vertex(pPoly, 3), v1);
        const bool split02 = UnkV_AllTrue(_mm_cmple_ps(UnkV_Dot3(d02, d02), UnkV_Dot3(d13, d13)));
        const U32 iA = split02 ? 0 : 1;
        const __m128 a = Vertex(pPoly, iA);
        const __m128 b = Vertex(pPoly, iA | 2);
        const __m128 side = UnkV_Dot3(_mm_sub_ps(p.m, a), PerpXZ(_mm_sub_ps(b, a)));
        if (UnkV_AllTrue(_mm_cmplt_ps(zero, side))) {
            t0 = b;
            t1 = Vertex(pPoly, split02 ? 3 : 0);
            t2 = a;
        } else {
            t0 = a;
            t1 = Vertex(pPoly, iA + 1);
            t2 = b;
        }
    } else {
        t0 = v0;
        t1 = v1;
        t2 = v2;
    }
    const __m128 e1 = _mm_sub_ps(t1, t0);
    const __m128 e2 = _mm_sub_ps(t2, t0);
    __m128 n = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(e1, _mm_permute_ps(e2, 9)), _mm_mul_ps(e2, _mm_permute_ps(e1, 9))), 9);
    n = _mm_mul_ps(n, UnkV_RsqrtNR(UnkV_Dot3(n, n)));
    const __m128 d = UnkV_Dot3(t0, n);
    const __m128 dXZ = UnkV_Dot3(p.m, _mm_blend_ps(n, zero, 0xa));
    const __m128 h = _mm_sub_ps(zero, _mm_add_ps(_mm_sub_ps(zero, d), dXZ));
    const __m128 y = _mm_mul_ps(UnkV_RecipNR(UnkV_Splat1(n)), h);
    *pPos = _mm_shuffle_ps(_mm_shuffle_ps(p.m, y, 0xe8), _mm_shuffle_ps(p.m, y, 0xe8), 0xd8);
    *pNormal = n;
}

// @func 0x0089c360
// INFERRED: sub_089c070 in parent space.
void sub_089c360(const Unk_NavPoly* pPoly, Unk_Vec4* pPos, Unk_Vec4* pNormal, const Unk_Vec4& p)
{
    const __m128 offset = _mm_add_ps(_mm_setzero_ps(), PolyMesh(pPoly)->m_50.m);
    const Unk_Vec4 local = _mm_sub_ps(p.m, offset);
    Unk_Vec4 pos;
    Unk_Vec4 normal;
    sub_089c070(pPoly, &pos, &normal, local);
    *pPos = _mm_add_ps(offset, pos.m);
    *pNormal = normal;
}

// @func 0x0089c3f0
// INFERRED: distance (|dy| + XZ distance, splatted) from p to the poly, and the nearest point.
// Outside some edge: the closest point over the outside edges.  Inside all edges: p dropped
// onto the poly plane (sub_089c070), the distance then being |dy| alone.
Unk_Vec4 sub_089c3f0(const Unk_NavPoly* pPoly, Unk_Vec4* pNearest, const Unk_Vec4& p)
{
    const __m128 zero = _mm_setzero_ps();
    Unk_Vec4 dist = _mm_set1_ps(3.40282347e+38f);
    bool inside = true;
    __m128 nearest = zero;
    const U32 n = pPoly->m_numAdjacent;
    for (U32 i = 0; i < n; i++) {
        const __m128 a = Vertex(pPoly, i);
        const __m128 e = _mm_sub_ps(Vertex(pPoly, (i + 1) & 3), a);
        const __m128 ap = _mm_sub_ps(p.m, a);
        if (!UnkV_AllTrue(_mm_cmplt_ps(zero, UnkV_Dot3(ap, PerpXZOut(e)))))
            continue;
        inside = false;
        const __m128 len2 = _mm_max_ps(UnkV_Dot3(e, e), _mm_set1_ps(1.17549435e-38f));
        __m128 t = _mm_mul_ps(UnkV_Dot3(ap, e), UnkV_RecipNR(len2));
        t = _mm_max_ps(_mm_min_ps(t, _mm_set1_ps(1.0f)), zero);
        const __m128 q = _mm_add_ps(a, _mm_mul_ps(e, t));
        const __m128 d = YPlusXZLength(_mm_sub_ps(q, p.m));
        if (UnkV_AllTrue(_mm_cmplt_ps(d, dist.m))) {
            dist = d;
            nearest = q;
        }
    }
    if (inside) {
        Unk_Vec4 normal;
        sub_089c070(pPoly, pNearest, &normal, p);
        dist = _mm_and_ps(UnkV_Splat1(_mm_sub_ps(pNearest->m, p.m)), _mm_castsi128_ps(_mm_set1_epi32(0x7fffffff)));
    } else {
        *pNearest = nearest;
    }
    return dist;
}

// @func 0x0089c660
// INFERRED: sub_089c3f0 in parent space (inlined).
Unk_Vec4 sub_089c660(const Unk_NavPoly* pPoly, Unk_Vec4* pNearest, const Unk_Vec4& p)
{
    const __m128 offset = _mm_add_ps(_mm_setzero_ps(), PolyMesh(pPoly)->m_50.m);
    const Unk_Vec4 local = _mm_sub_ps(p.m, offset);
    Unk_Vec4 nearest;
    const Unk_Vec4 dist = sub_089c3f0(pPoly, &nearest, local);
    *pNearest = _mm_add_ps(nearest.m, offset);
    return dist;
}

// @func 0x0089c910
// INFERRED: world point inside the mesh box grown by `expand` (x, y and z).
bool sub_089c910(const Unk_NavMesh* pMesh, const Unk_Vec4& posWs, const Unk_Vec4& expand)
{
    const __m128 local = UnkQ_InvRotate(pMesh->m_locator.m_rot.m, _mm_sub_ps(posWs.m, pMesh->m_locator.m_pos.m));
    const __m128 d = UnkV_Abs(_mm_sub_ps(local, pMesh->m_50.m));
    return (_mm_movemask_ps(_mm_cmple_ps(d, _mm_add_ps(pMesh->m_60.m, expand.m))) & 7) == 7;
}

// @func 0x0089c9a0
// INFERRED: the poly under a mesh-local point: among the grid cell's polys without flag 0x10
// that contain the point in XZ, the one with the smallest vertical gap to the point's height
// (0 inside the poly's y range), if below yThreshold.
Unk_NavPoly* sub_089c9a0(const Unk_NavMesh* pMesh, const Unk_Vec4* pPosLs, float yThreshold)
{
    ScopedTempAllocator alloc("", 0, "");
    Unk_PolyBitSet* pSet = new Unk_PolyBitSet;
    memset(pSet, 0, sizeof(*pSet));
    sub_0bf1d10(PolyGrid(pMesh), (U8*)pSet->m_words, *pPosLs);
    __m128 best = _mm_set1_ps(yThreshold);
    const U32 numPolys = pMesh->m_numPolys;
    Unk_NavPoly* pBest = NULL;
    for (U32 i = (U32)FirstSetBit(pSet->m_words); i < numPolys; i = (U32)NextSetBit(pSet->m_words, i)) {
        Unk_NavPoly* pPoly = &pMesh->m_pPolys[i];
        if (pPoly->m_flags61 & 0x10)
            continue;
        if (!sub_089bef0(pPoly, *pPosLs))
            continue;
        const __m128 zero = _mm_setzero_ps();
        const __m128 below = _mm_max_ps(zero, UnkV_Splat1(_mm_sub_ps(sub_089b4e0(pPoly).m, pPosLs->m)));
        const __m128 above = _mm_max_ps(zero, UnkV_Splat1(_mm_sub_ps(pPosLs->m, sub_089b570(pPoly).m)));
        const __m128 gap = _mm_max_ps(above, below);
        if (UnkV_AllTrue(_mm_cmplt_ps(gap, best))) {
            best = gap;
            pBest = pPoly;
        }
    }
    return pBest;
}

// @func 0x0089cd20
// INFERRED: closest poly to the probe point (mesh-local) among the grid polys around it
// (radius m_radius); polys with flag 0x10 only when field_14 is set.
void sub_089cd20(const Unk_NavMesh* pMesh, Unk_NavMeshProbe* pProbe)
{
    const Unk_Vec4 pos = pProbe->m_pos;
    ScopedTempAllocator alloc("", 0, "");
    Unk_PolyBitSet* pSet = new Unk_PolyBitSet;
    const float radius = pProbe->m_radius;
    memset(pSet, 0, sizeof(*pSet));
    sub_0bf2820(PolyGrid(pMesh), (U8*)pSet->m_words, pos, radius);
    const U32 numPolys = pMesh->m_numPolys;
    Unk_NavPoly* pBest = NULL;
    __m128 best = _mm_set1_ps(3.40282347e+38f);
    __m128 bestPos = _mm_setzero_ps();
    for (U32 i = (U32)FirstSetBit(pSet->m_words); i < numPolys; i = (U32)NextSetBit(pSet->m_words, i)) {
        Unk_NavPoly* pPoly = &pMesh->m_pPolys[i];
        if ((pPoly->m_flags61 & 0x10) && !pProbe->field_14)
            continue;
        Unk_Vec4 nearest;
        const Unk_Vec4 dist = sub_089c3f0(pPoly, &nearest, pos);
        if (UnkV_AllTrue(_mm_cmplt_ps(dist.m, best))) {
            best = dist.m;
            bestPos = nearest.m;
            pBest = pPoly;
        }
    }
    pProbe->m_pPoly = pBest;
    pProbe->m_dist = Lane0(best);
    pProbe->m_nearest = bestPos;
}

// @func 0x0089d1b0
// INFERRED: moves from m_start by m_move (XZ) across the polys: each step clips the move at
// the first edge of the current poly it crosses; through an edge with a neighbour (not flag
// 0x10) it continues toward the target, otherwise it stops there (m_hit, m_normal).
void sub_089d1b0(const Unk_NavMesh* pMesh, Unk_NavMeshMove* pMove)
{
    const Unk_NavPoly* pPoly = pMove->m_pStartPoly;
    Unk_Vec4 pos = pMove->m_start;
    if (!pPoly)
        pPoly = sub_089c9a0(pMesh, &pos, 2.0f);
    const __m128 zero = _mm_setzero_ps();
    if (!pPoly) {
        pMove->m_end = pMove->m_start;
        pMove->m_normal = zero;
        pMove->m_hit = 0;
        pMove->m_pPoly = NULL;
        return;
    }
    __m128 move = _mm_blend_ps(zero, pMove->m_move.m, 5);
    const Unk_Vec4 target = _mm_add_ps(pos.m, move);
    while (pPoly->m_numAdjacent != 0) {
        const U32 n = pPoly->m_numAdjacent;
        __m128 edgeNormal = _mm_set_ss(1.0f);
        U32 iEdge = kNoPoly;
        for (U64 i = 0; i < n; i++) {
            const __m128 a = Vertex(pPoly, (U32)i);
            __m128 nrm = PerpXZ(_mm_sub_ps(a, Vertex(pPoly, (U32)(i + 1) & 3)));
            nrm = _mm_mul_ps(nrm, UnkV_RsqrtNR(UnkV_Dot3(nrm, nrm)));
            const __m128 along = UnkV_HSum3(_mm_mul_ps(move, nrm));
            if (!(Lane0(along) > 0.0f))
                continue;
            const __m128 alongS = UnkV_Splat0(along);
            const __m128 s = UnkV_Dot3(nrm, _mm_sub_ps(a, pos.m));
            if (UnkV_AllTrue(_mm_cmplt_ps(s, alongS)) && !UnkV_AllTrue(_mm_cmplt_ps(s, zero))) {
                edgeNormal = nrm;
                iEdge = (U32)i;
                move = _mm_mul_ps(move, _mm_max_ps(zero, _mm_mul_ps(s, UnkV_RecipNR(alongS))));
            }
        }
        if (iEdge == kNoPoly)
            break;
        const U32 iAdj = pPoly->m_adjacent[iEdge];
        const bool blocked = iAdj == kNoPoly || (GetPoly(pMesh, iAdj)->m_flags61 & 0x10);
        pos = _mm_add_ps(move, pos.m);
        if (blocked) {
            pMove->m_end = pos;
            pMove->m_normal = _mm_sub_ps(zero, edgeNormal);
            pMove->m_hit = 1;
            pMove->m_pPoly = pPoly;
            return;
        }
        pPoly = GetPoly(pMesh, iAdj);
        move = _mm_sub_ps(target.m, pos.m);
    }
    pMove->m_end = target;
    pMove->m_normal = zero;
    pMove->m_hit = 0;
    pMove->m_pPoly = pPoly;
}

// @func 0x0089d550
// INFERRED: sub_089d1b0 in parent space (m_start is restored afterwards).
void sub_089d550(const Unk_NavMesh* pMesh, Unk_NavMeshMove* pMove)
{
    const Unk_Vec4 start = pMove->m_start;
    pMove->m_start = _mm_sub_ps(start.m, pMesh->m_50.m);
    sub_089d1b0(pMesh, pMove);
    pMove->m_start = start;
    pMove->m_end = _mm_add_ps(pMove->m_end.m, pMesh->m_50.m);
}

// @func 0x0089d5a0
// INFERRED: sub_089d1b0 that also reports the blocking edge (index and vertices) and does not
// skip edges the point is already beyond.
void sub_089d5a0(const Unk_NavMesh* pMesh, Unk_NavMeshMoveEx* pMove)
{
    const Unk_NavPoly* pPoly = pMove->m_pStartPoly;
    Unk_Vec4 pos = pMove->m_start;
    if (!pPoly)
        pPoly = sub_089c9a0(pMesh, &pos, 2.0f);
    const __m128 zero = _mm_setzero_ps();
    if (!pPoly) {
        pMove->m_end = pMove->m_start;
        pMove->m_normal = zero;
        pMove->m_hit = 0;
        pMove->m_iEdge = -1;
        pMove->m_pPoly = NULL;
        return;
    }
    __m128 move = _mm_blend_ps(zero, pMove->m_move.m, 5);
    const Unk_Vec4 target = _mm_add_ps(pos.m, move);
    while (pPoly->m_numAdjacent != 0) {
        const U32 n = pPoly->m_numAdjacent;
        __m128 edgeNormal = _mm_set_ss(1.0f);
        U32 iEdge = kNoPoly;
        for (U64 i = 0; i < n; i++) {
            const __m128 a = Vertex(pPoly, (U32)i);
            __m128 nrm = PerpXZ(_mm_sub_ps(a, Vertex(pPoly, (U32)(i + 1) & 3)));
            nrm = _mm_mul_ps(nrm, UnkV_RsqrtNR(UnkV_Dot3(nrm, nrm)));
            const __m128 along = UnkV_HSum3(_mm_mul_ps(move, nrm));
            if (!(Lane0(along) > 0.0f))
                continue;
            const __m128 alongS = UnkV_Splat0(along);
            const __m128 s = UnkV_Dot3(nrm, _mm_sub_ps(a, pos.m));
            if (UnkV_AllTrue(_mm_cmplt_ps(s, alongS))) {
                edgeNormal = nrm;
                iEdge = (U32)i;
                move = _mm_mul_ps(move, _mm_max_ps(zero, _mm_mul_ps(s, UnkV_RecipNR(alongS))));
            }
        }
        if (iEdge == kNoPoly)
            break;
        const U32 iAdj = pPoly->m_adjacent[iEdge];
        const bool blocked = iAdj == kNoPoly || (GetPoly(pMesh, iAdj)->m_flags61 & 0x10);
        pos = _mm_add_ps(move, pos.m);
        if (blocked) {
            pMove->m_end = pos;
            pMove->m_normal = _mm_sub_ps(zero, edgeNormal);
            pMove->m_hit = 1;
            pMove->m_iEdge = (int32_t)iEdge;
            pMove->m_edge0 = Vertex(pPoly, iEdge);
            pMove->m_edge1 = Vertex(pPoly, (iEdge + 1) & 3);
            pMove->m_pPoly = pPoly;
            return;
        }
        pPoly = GetPoly(pMesh, iAdj);
        move = _mm_sub_ps(target.m, pos.m);
    }
    pMove->m_end = target;
    pMove->m_normal = zero;
    pMove->m_hit = 0;
    pMove->m_iEdge = -1;
    pMove->m_pPoly = pPoly;
}

// @func 0x0089d9d0
// INFERRED: sub_089d5a0 in parent space.
void sub_089d9d0(const Unk_NavMesh* pMesh, Unk_NavMeshMoveEx* pMove)
{
    const Unk_Vec4 start = pMove->m_start;
    pMove->m_start = _mm_sub_ps(start.m, pMesh->m_50.m);
    sub_089d5a0(pMesh, pMove);
    pMove->m_start = start;
    pMove->m_end = _mm_add_ps(pMove->m_end.m, pMesh->m_50.m);
    pMove->m_edge0 = _mm_add_ps(pMove->m_edge0.m, pMesh->m_50.m);
    pMove->m_edge1 = _mm_add_ps(pMove->m_edge1.m, pMesh->m_50.m);
}

// @func 0x0089da40
// INFERRED: sub_089c9a0 with a parent-space point.
Unk_NavPoly* sub_089da40(const Unk_NavMesh* pMesh, const Unk_Vec4* pPos, float yThreshold)
{
    const Unk_Vec4 local = _mm_sub_ps(pPos->m, pMesh->m_50.m);
    return sub_089c9a0(pMesh, &local, yThreshold);
}

// @func 0x0089da70
// INFERRED: sub_089cd20 with a parent-space probe point; the nearest point comes back in
// parent space when a poly is found.
void sub_089da70(const Unk_NavMesh* pMesh, Unk_NavMeshProbe* pProbe)
{
    const Unk_Vec4 pos = pProbe->m_pos;
    pProbe->m_pos = _mm_sub_ps(pos.m, pMesh->m_50.m);
    sub_089cd20(pMesh, pProbe);
    pProbe->m_pos = pos;
    if (pProbe->m_pPoly)
        pProbe->m_nearest = _mm_add_ps(pProbe->m_nearest.m, pMesh->m_50.m);
}

// @func 0x0089dad0
// INFERRED: m_50 = point(m_70) + offset.
void sub_089dad0(Unk_NavMesh* pMesh, const Unk_Vec4& offset)
{
    pMesh->m_50 = _mm_add_ps(MakePoint(pMesh->m_70[0], pMesh->m_70[1], pMesh->m_70[2]), offset.m);
}

// @func 0x0089db00
// INFERRED: collects (up to maxOut) the grid polys around pos whose nearest point lies within
// `radius` of pos in XZ; returns the count.
U32 sub_089db00(const Unk_NavMesh* pMesh, Unk_NavPoly** pOut, U32 maxOut, const Unk_Vec4& pos, const Unk_Vec4& radius)
{
    Unk_PolyBitSet set;
    const float r = Lane0(radius.m);
    memset(&set, 0, sizeof(set));
    sub_0bf2820(PolyGrid(pMesh), (U8*)set.m_words, pos, r);
    const __m128 radiusSqr = _mm_mul_ps(radius.m, radius.m);
    const U32 numPolys = pMesh->m_numPolys;
    U32 count = 0;
    for (U32 i = (U32)FirstSetBit(set.m_words); i < numPolys; i = (U32)NextSetBit(set.m_words, i)) {
        Unk_NavPoly* pPoly = &pMesh->m_pPolys[i];
        Unk_Vec4 nearest;
        sub_089c3f0(pPoly, &nearest, pos);
        const __m128 d = _mm_sub_ps(nearest.m, pos.m);
        const __m128 sq = _mm_mul_ps(d, d);
        if (UnkV_AllTrue(_mm_cmplt_ps(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)), radiusSqr))) {
            if (count >= maxOut)
                break;
            pOut[count++] = pPoly;
        }
    }
    return count;
}

// @func 0x0089df60
// m_id != 0: the mesh is registered.
bool sub_089df60(const Unk_NavMesh* pMesh)
{
    U64 bits;
    memcpy(&bits, &pMesh->m_id, sizeof(bits));
    return bits != 0;
}

// @func 0x0089df70
// INFERRED (no callers): offset of the end of the poly grid's bits from the mesh, i.e. the
// size of the mesh data blob.
U32 sub_089df70(const Unk_NavMesh* pMesh)
{
    const Unk_BitGrid* pGrid = PolyGrid(pMesh);
    return (U32)((pGrid->bits + pGrid->bufferSize) - (const U8*)pMesh);
}
