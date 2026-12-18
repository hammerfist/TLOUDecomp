// shared/src/gamelib/gameplay/nav/nav-mesh-util.cpp (TU 886, 0x884f00..0x886b73, 17 functions).
// Reconstruction by o55-nav-3.  Path from the assert strings.
//
// Nav-mesh helpers: XZ areas of triangles, polys and meshes, random points in a triangle or
// a poly, the closest poly over a list of meshes (FindBestNavMeshOldWayWs), action-pack
// searches over a list of polys, and a flood over the polys of a mesh that keeps, per poly,
// the cheapest cost from a start point (a cost functor decides the edge cost).
//
// Polys hold up to four vertices (mesh-local, relative to Unk_NavMesh::m_50); the random
// point code splits a poly into the triangles (v[2i+1], v[2i], v[(2i+2)&2]).  Points built
// from three floats come out as (x, y, z, y) (MakePoint).
//
// Names with image evidence: FindBestNavMeshOldWayWs, FindReachableActionPacksFromPolys-
// AlongSegment (assert function names), m_distToSegment (assert text).  The rest are
// placeholders.
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/memory.h"   // sub_0c6f700
#include "unk/msg.h"      // ScopedTempAllocator
#include "unk/nav.h"

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef uint64_t U64;

#define NAV_MESH_UTIL_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-mesh-util.cpp"
#define NAV_MESH_H ".\\gamelib/gameplay/nav/nav-mesh.h"
#define LIST_ARRAY_H ".\\corelib/containers/list-array.h"

// "Any bind spawner" id; defined here (its rodata sits with this TU's strings), folded to an
// immediate inside this TU and read through memory by nav-mesh-mgr.cpp.
const uint32_t g_1133080 = 0xc84aed14;

// Inlined nav-mesh.h accessor.
static inline Unk_NavPoly* GetPoly(const Unk_NavMesh* pMesh, U32 i)
{
    RECON_ASSERT(i < pMesh->m_numPolys, "i < m_polyCount", NAV_MESH_H, "GetPoly", 0x124);
    return &pMesh->m_pPolys[i];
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

// |v| splatted (x * rsqrt(x), 0 below FLT_MIN).
static inline __m128 Length(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3(v, v));
}

// Q14: Length with the swapped-pair add order, for the call sites whose
// disassembly shows it.
static inline __m128 LengthP(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3P(v, v));
}

// Mesh-local point -> world.
static inline __m128 LocalToWorld(const Unk_NavMesh* pMesh, __m128 p)
{
    return _mm_add_ps(UnkQ_Rotate(pMesh->m_locator.m_rot.m, p), pMesh->m_locator.m_pos.m);
}

// World point -> mesh-local (locator space).
static inline __m128 WorldToLocal(const Unk_NavMesh* pMesh, __m128 p)
{
    return UnkQ_InvRotate(pMesh->m_locator.m_rot.m, _mm_sub_ps(p, pMesh->m_locator.m_pos.m));
}

// XZ area of a poly (shoelace over the vertex ring).
static inline __m128 PolyAreaXz(const Unk_NavPoly* pPoly)
{
    __m128 sum = _mm_setzero_ps();
    const U32 n = pPoly->m_numAdjacent;
    for (U32 i = 1; i <= n; i++) {
        const float* prev = pPoly->m_verts[i - 1];
        const float* cur = pPoly->m_verts[i & 3];
        const __m128 t = UnkV_Splat3(_mm_mul_ps(_mm_set1_ps(prev[0]), _mm_set1_ps(cur[2])));
        sum = _mm_add_ps(sum, _mm_sub_ps(t, _mm_mul_ps(_mm_set1_ps(prev[2]), _mm_set1_ps(cur[0]))));
    }
    return _mm_mul_ps(UnkV_Abs(sum), _mm_set1_ps(0.5f));
}

// @func 0x00884f00
// INFERRED: XZ area of the triangle a, b, c (splatted).
Unk_Vec4 sub_0884f00(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& c)
{
    const __m128 ab = _mm_sub_ps(b.m, a.m);
    const __m128 ac = _mm_sub_ps(c.m, a.m);
    // Q14: the splats are named in the order the original computes them.
    const __m128 abx = UnkV_Splat0(ab);
    const __m128 acz = UnkV_Splat2(ac);
    const __m128 acx = UnkV_Splat0(ac);
    const __m128 abz = UnkV_Splat2(ab);
    const __m128 cross = _mm_sub_ps(_mm_mul_ps(abx, acz), _mm_mul_ps(abz, acx));
    return Unk_Vec4(_mm_mul_ps(UnkV_Abs(cross), _mm_set1_ps(0.5f)));
}

// @func 0x00884f50
// INFERRED: XZ area of a poly (splatted).
Unk_Vec4 sub_0884f50(const Unk_NavPoly* pPoly)
{
    return Unk_Vec4(PolyAreaXz(pPoly));
}

// @func 0x00884fd0
// INFERRED: XZ area of a mesh (sum over its polys).
Unk_Vec4 sub_0884fd0(const Unk_NavMesh* pMesh)
{
    Unk_Vec4 total(_mm_setzero_ps());
    const U32 n = pMesh->m_numPolys;
    for (U32 i = 0; i < n; i++)
        total.m = _mm_add_ps(total.m, PolyAreaXz(&pMesh->m_pPolys[i]));
    return total;
}

// @func 0x008850a0
// INFERRED: random point of the triangle a, b, c (weights scaled to sum 1 when above 1).
Unk_Vec4 sub_08850a0(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& c)
{
    __m128 u = _mm_set1_ps(sub_0c6f700());
    __m128 v = _mm_set1_ps(sub_0c6f700());
    const __m128 s = _mm_add_ps(u, v);
    if (Lane0(s) > 1.0f) {
        const __m128 inv = UnkV_RecipNR(s);
        u = _mm_mul_ps(u, inv);
        v = _mm_mul_ps(v, inv);
    }
    const __m128 p = _mm_add_ps(_mm_mul_ps(u, _mm_sub_ps(b.m, a.m)), _mm_mul_ps(v, _mm_sub_ps(c.m, a.m)));
    return Unk_Vec4(_mm_add_ps(a.m, p));
}

// @func 0x00885150
// INFERRED: random point of a poly in world space, area weighted over its triangles (zero
// when the draw finds no triangle).
Unk_Vec4 sub_0885150(const Unk_NavPoly* pPoly)
{
    Unk_Vec4 result(_mm_setzero_ps());
    const U32 numTris = pPoly->m_numAdjacent >> 1;
    if (numTris == 1) {
        Unk_NavMeshHandle hMesh;
        hMesh.m_id = pPoly->m_meshId;
        const Unk_NavMesh* pMesh = sub_08990d0(&hMesh);
        const Unk_Vec4 a(Vertex(pPoly, 0));
        const Unk_Vec4 b(Vertex(pPoly, 1));
        const Unk_Vec4 c(Vertex(pPoly, 2));
        const Unk_Vec4 p = sub_08850a0(a, b, c);
        result.m = LocalToWorld(pMesh, _mm_add_ps(p.m, pMesh->m_50.m));
    } else {
        __m128 cumArea[2];   // UNRESOLVED: two slots in the frame, numTris is not bounded
        for (U32 i = 0; i < numTris; i++) {
            const Unk_Vec4 a(Vertex(pPoly, 2 * i + 1));
            const Unk_Vec4 b(Vertex(pPoly, 2 * i));
            const Unk_Vec4 c(Vertex(pPoly, (2 * i + 2) & 2));
            cumArea[i] = sub_0884f00(a, b, c).m;
            cumArea[i] = _mm_add_ps(i == 0 ? _mm_setzero_ps() : cumArea[i - 1], cumArea[i]);
        }
        const float total = Lane0(cumArea[numTris - 1]);
        const __m128 pick = _mm_set1_ps(sub_0c6f700() * total + 0.0f);
        for (U32 i = 0; i < numTris; i++) {
            if (UnkV_AllTrue(_mm_cmple_ps(pick, cumArea[i]))) {
                const Unk_Vec4 a(Vertex(pPoly, 2 * i + 1));
                const Unk_Vec4 b(Vertex(pPoly, 2 * i));
                const Unk_Vec4 c(Vertex(pPoly, (2 * i + 2) & 2));
                Unk_NavMeshHandle hMesh;
                hMesh.m_id = pPoly->m_meshId;
                const Unk_NavMesh* pMesh = sub_08990d0(&hMesh);
                const Unk_Vec4 p = sub_08850a0(a, b, c);
                result.m = LocalToWorld(pMesh, _mm_add_ps(p.m, pMesh->m_50.m));
                break;
            }
        }
    }
    return result;
}

// @func 0x008855f0
// Name: DB 'FindBestNavMeshOldWayWs' [string-evidence: assert function name].
// INFERRED: closest nav poly over a list of meshes: score 64 * XZ distance^2 + Y distance^2,
// +1 for polys with flag 0x20 for which sub_089bdc0 answers non-NULL.
void FindBestNavMeshOldWayWs(const Unk_NavMeshArray* pArray, Unk_FindNavMeshParams* pParams)
{
    if (!pParams) {
        RECON_ASSERT_FAIL("pParams", NAV_MESH_UTIL_FILE, "FindBestNavMeshOldWayWs", "", 0x9c);
        return;
    }
    const float radius = pParams->m_radius;
    if (radius < 0.0f)
        return;
    const float height = pParams->m_yThreshold;

    Unk_NavMeshProbe probe;
    probe.m_radius = radius;
    Unk_NavMesh* pBestMesh = NULL;
    Unk_NavPoly* pBestPoly = NULL;
    __m128 bestPosWs = _mm_setzero_ps();
    const Unk_Vec4 posWs = pParams->m_pos;

    if (pArray->m_size != 0) {
        const __m128 expand = _mm_set1_ps(radius > height ? radius : height);
        const __m128 radiusSqr = _mm_set1_ps(radius * radius + 0.001f);
        const __m128 heightLim = _mm_set1_ps(fabsf(height) + 0.001f);
        __m128 bestScore = _mm_set1_ps(3.40282347e+38f);
        for (U64 i = 0; i < pArray->m_size; i++) {
            Unk_NavMesh* pMesh = pArray->m_pData[i];
            const U32 bindSpawnerId = pParams->m_bindSpawnerId;
            if (bindSpawnerId != g_1133080 && pMesh->m_bindSpawnerId != bindSpawnerId)
                continue;
            if (pMesh->m_disabled)
                continue;
            if (!sub_089c910(pMesh, posWs, Unk_Vec4(expand)))
                continue;
            const __m128 local = WorldToLocal(pMesh, posWs.m);
            probe.m_pos = local;
            sub_089da70(pMesh, &probe);
            if (!probe.m_pPoly)
                continue;
            const __m128 d = _mm_sub_ps(probe.m_nearest.m, local);
            const __m128 sq = _mm_mul_ps(d, d);
            const __m128 xzSqr = _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq));
            if (!UnkV_AllTrue(_mm_cmple_ps(xzSqr, radiusSqr)))
                continue;
            const __m128 dy = UnkV_Abs(UnkV_Splat1(d));
            if (!UnkV_AllTrue(_mm_cmple_ps(dy, heightLim)))
                continue;
            __m128 score = _mm_add_ps(_mm_mul_ps(xzSqr, _mm_set1_ps(64.0f)), _mm_mul_ps(dy, dy));
            if ((probe.m_pPoly->m_flags61 & 0x20) && sub_089bdc0(probe.m_pPoly))
                score = _mm_add_ps(score, _mm_set1_ps(1.0f));
            if (!UnkV_AllTrue(_mm_cmplt_ps(score, bestScore)))
                continue;
            bestScore = score;
            pBestMesh = pMesh;
            pBestPoly = probe.m_pPoly;
            bestPosWs = LocalToWorld(pMesh, probe.m_nearest.m);
        }
    }
    pParams->m_pMesh = pBestMesh;
    pParams->m_pPoly = pBestPoly;
    pParams->m_nearestPos = bestPosWs;
}

// @func 0x008859a0
// INFERRED: out-of-line alias of FindBestNavMeshOldWayWs (tail jump).
void sub_08859a0(const Unk_NavMeshArray* pArray, Unk_FindNavMeshParams* pParams)
{
    FindBestNavMeshOldWayWs(pArray, pParams);
}

// @func 0x008859b0
// INFERRED: enabled action packs of the listed polys whose type is in the mask and whose
// position lies within the radius of the search point (at most maxCount).
U32 sub_08859b0(Unk_ActionPack** pOut, U32 maxCount, NavPolyHandle* pPolys, U32 numPolys,
                const Unk_ApSearchParams& params)
{
    const Unk_NavMesh* pMesh = sub_08990d0(&params.m_hMesh);
    if (!pMesh)
        return 0;
    const Unk_Vec4 offset(_mm_set1_ps(params.m_offsetY));
    const U32 typeMask = params.m_typeMask;
    U32 count = 0;
    if (numPolys == 0)
        return count;
    const __m128 radiusSqr = _mm_mul_ps(_mm_set1_ps(params.m_radius), _mm_set1_ps(params.m_radius));
    const __m128 posWs = LocalToWorld(pMesh, params.m_pos.m);
    for (U64 i = 0; i < numPolys; i++) {
        const Unk_NavPoly* pPoly = sub_08991d0(&pPolys[i]);
        for (Unk_ActionPack* pAp = pPoly->m_pRegisteredAps; pAp; pAp = pAp->m_pNextRegistered) {
            if (pAp->m_disabled)
                continue;
            if (!((typeMask >> pAp->m_type) & 1))
                continue;
            const Unk_Vec4 apPos = sub_0878610(pAp, offset);
            const __m128 d = _mm_sub_ps(apPos.m, posWs);
            if (!UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, d), radiusSqr)))
                continue;
            if (count >= maxCount)
                return maxCount;
            pOut[count++] = pAp;
        }
    }
    return count;
}

// @func 0x00885b70
// Name: DB 'FindReachableActionPacksFromPolysAlongSegment' [string-evidence: assert function
// name].  INFERRED: enabled action packs of the listed polys whose type is in the mask and
// whose position lies within m_distToSegment of the segment start-end; packs nearest to an
// end point can be excluded.
U32 FindReachableActionPacksFromPolysAlongSegment(Unk_ActionPack** pOut, U32 maxCount, NavPolyHandle* pPolys,
                                                  U32 numPolys, const Unk_ApSegmentParams& params)
{
    RECON_ASSERT(params.m_distToSegment > 0.f, "params.m_distToSegment > 0.f", NAV_MESH_UTIL_FILE,
                 "FindReachableActionPacksFromPolysAlongSegment", 0x13d);
    const Unk_Vec4 offset(_mm_set1_ps(params.m_offsetY));
    const U32 typeMask = params.m_typeMask;
    U32 count = 0;
    for (U64 i = 0; i < numPolys; i++) {
        const Unk_NavPoly* pPoly = sub_08991d0(&pPolys[i]);
        for (Unk_ActionPack* pAp = pPoly->m_pRegisteredAps; pAp; pAp = pAp->m_pNextRegistered) {
            if (pAp->m_disabled)
                continue;
            if (!((typeMask >> pAp->m_type) & 1))
                continue;
            const Unk_Vec4 apPos = sub_0878610(pAp, offset);
            const __m128 a = params.m_start.m;
            const __m128 b = params.m_end.m;
            const __m128 ab = _mm_sub_ps(b, a);
            const __m128 ap = _mm_sub_ps(apPos.m, a);
            bool beforeStart = false;
            bool afterEnd = false;
            __m128 dist;
            if (0.0f >= Lane0(UnkV_HSum3(_mm_mul_ps(ab, ap)))) {
                beforeStart = true;
                dist = Length(ap);
            } else {
                const __m128 bp = _mm_sub_ps(apPos.m, b);
                if (0.0f >= Lane0(UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(a, b), bp)))) {
                    afterEnd = true;
                    dist = Length(bp);
                } else {
                    const __m128 dir = UnkV_NormalizeOr(ab, UnkV_Dot3(ab, ab), _mm_setzero_ps());
                    dist = Length(_mm_sub_ps(ap, _mm_mul_ps(dir, UnkV_Dot3(ap, dir))));
                }
            }
            if (!(params.m_distToSegment > Lane0(dist)))
                continue;
            if (beforeStart && params.m_skipBeforeStart)
                continue;
            if (afterEnd && params.m_skipAfterEnd)
                continue;
            if (count >= maxCount)
                return maxCount;
            pOut[count++] = pAp;
        }
    }
    return count;
}

// @func 0x008862e0
// UNRESOLVED: empty function (signature unknown).
void sub_08862e0() {}

// @func 0x008862f0
// UNRESOLVED: empty function (signature unknown).
void sub_08862f0() {}

// Open list of the poly flood ('ListArray' of node pointers).
struct Unk_PolyNodeList
{
    U32                m_size;        // +0x00 [N 'm_size']
    U32                m_allocSize;   // +0x04 [N 'm_allocSize']
    Unk_PolyDistNode** m_pData;       // +0x08
};

// @func 0x00886300
// INFERRED: removes and returns the cheapest node of the open list (last moved into its slot).
Unk_PolyDistNode* sub_0886300(Unk_PolyNodeList* pList)
{
    Unk_PolyDistNode** data = pList->m_pData;
    Unk_PolyDistNode* pBest = data[0];
    const U32 size = pList->m_size;
    if (size) {
        U32 iBest = 0;
        for (U64 j = 1; j < size; j++) {
            if (UnkV_AllTrue(_mm_cmplt_ps(data[j]->m_cost.m, pBest->m_cost.m))) {
                iBest = (U32)j;
                pBest = data[j];
            }
        }
        if (size)
            data[iBest] = data[size - 1];
    }
    pList->m_size = size - 1;
    return pBest;
}

// @func 0x00886370
// INFERRED: relaxes the open neighbours of a settled node through the cost functor.
void sub_0886370(Unk_PolyDistNode* pNodes, Unk_PolyDistNode* pFrom, const Unk_NavMesh* pMesh,
                 const Unk_PolyCostFn* pCostFn)
{
    if (!pNodes || !pFrom)
        return;
    const U32 iPoly = pFrom->m_iPoly;
    if (iPoly >= pMesh->m_numPolys)
        return;
    const Unk_NavPoly* pPoly = &pMesh->m_pPolys[iPoly];
    const U32 n = pPoly->m_numAdjacent;
    for (U32 k = 0; k < n; k++) {
        const U32 iAdj = pPoly->m_adjacent[k];
        if (iAdj == 0xffffffff)
            continue;
        Unk_PolyDistNode* pTo = &pNodes[iAdj];
        if (pTo->m_closed)
            continue;
        const Unk_Vec4 cost = pCostFn->Cost(pFrom->m_cost, pFrom, pTo);
        if (UnkV_AllTrue(_mm_cmplt_ps(cost.m, pTo->m_cost.m))) {
            pTo->m_pParent = pFrom;
            pTo->m_cost = cost;
        }
    }
}

static inline void PushBack(Unk_PolyNodeList* pList, Unk_PolyDistNode* pNode)
{
    RECON_ASSERTF(pList->m_size < pList->m_allocSize, "m_size < m_allocSize", LIST_ARRAY_H, "PushBack", 0xc4,
                  "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", pList->m_size, pList->m_allocSize);
    pList->m_pData[pList->m_size++] = pNode;
}

// @func 0x00886450
// INFERRED: flood over the polys of a mesh from the poly under posWs: every reached poly
// gets its cheapest cost (pCostFn, default: straight distances between poly centres) and
// its parent.  Returns the start poly index, -1 on bad arguments or no start poly.
U32 sub_0886450(const Unk_NavMesh* pMesh, const Unk_Vec4& posWs, Unk_PolyDistNode* pNodes, U32 maxNodes,
                const Unk_PolyCostFn* pCostFn)
{
    if (!pMesh || !pNodes)
        return 0xffffffff;
    const U32 numPolys = pMesh->m_numPolys;
    if (numPolys > maxNodes)
        return 0xffffffff;

    const Unk_Vec4 startLs(_mm_sub_ps(WorldToLocal(pMesh, posWs.m), pMesh->m_50.m));
    const Unk_NavPoly* pStartPoly = sub_089c9a0(pMesh, &startLs, 2.0f);
    if (!pStartPoly)
        return 0xffffffff;

    Unk_PolyCostFn defaultCostFn;
    const Unk_PolyCostFn* pFn = pCostFn ? pCostFn : &defaultCostFn;
    const U32 iStart = pStartPoly->m_iPoly;

    for (U32 i = 0; i < numPolys; i++) {
        pNodes[i] = Unk_PolyDistNode();
        pNodes[i].m_pos = sub_089b430(GetPoly(pMesh, i));
        pNodes[i].m_iPoly = i;
    }

    Unk_PolyDistNode* pStart = &pNodes[iStart];
    pStart->m_pos.m = _mm_sub_ps(WorldToLocal(pMesh, posWs.m), pMesh->m_50.m);

    ScopedTempAllocator scopedAlloc("", 0, "");
    Unk_PolyNodeList open;
    open.m_size = 0;
    open.m_allocSize = numPolys;
    open.m_pData = numPolys ? new Unk_PolyDistNode*[numPolys] : NULL;

    const Unk_Vec4 startCost = pFn->Cost(Unk_Vec4(_mm_setzero_ps()), pStart, pStart);
    pStart->m_cost.m = _mm_set1_ps(Lane0(startCost.m));
    pStart->m_pParent = NULL;
    pStart->m_queued = 1;
    PushBack(&open, pStart);

    while (open.m_size != 0) {
        Unk_PolyDistNode* pNode = sub_0886300(&open);
        pNode->m_closed = 1;
        if (Unk_PolyDistNode* pParent = pNode->m_pParent) {
            for (U32 k = 0; k < 4; k++) {
                if (!pParent->m_pChildren[k]) {
                    pParent->m_pChildren[k] = pNode;
                    break;
                }
            }
        }
        sub_0886370(pNodes, pNode, pMesh, pFn);

        const Unk_NavPoly* pPoly = GetPoly(pMesh, (U32)(pNode - pNodes));
        const U32 n = pPoly->m_numAdjacent;
        for (U32 k = 0; k < n; k++) {
            const U32 iAdj = pPoly->m_adjacent[k];
            if (iAdj == 0xffffffff)
                continue;
            Unk_PolyDistNode* pAdj = &pNodes[iAdj];
            if (pAdj->m_queued)
                continue;
            pAdj->m_queued = 1;
            PushBack(&open, pAdj);
        }
    }
    return iStart;
}

// @func 0x00886b00
// INFERRED: default edge cost: cost + distance between the node positions.
Unk_Vec4 Unk_PolyCostFn::Cost(Unk_Vec4 cost, const Unk_PolyDistNode* pFrom, const Unk_PolyDistNode* pTo) const
{
    return Unk_Vec4(_mm_add_ps(LengthP(_mm_sub_ps(pTo->m_pos.m, pFrom->m_pos.m)), cost.m));
}

// Reconstruction by player8.
#include "unk/player-tu0886-extra.h"

// @func 0x000885ef0
U32 sub_0885ef0(Unk_ActionPack** out, U32 capacity, const Unk_ApSearchParams* params)
{
    auto* mesh = sub_08990d0(&params->m_hMesh);
    if (!mesh) return 0;
    Unk_NavId ids[256]{};
    Unk_Vec4 positions[256];
    Unk_ReachablePolysParams query{};
    query.field_00 = params->m_pos;
    query.m_radius = params->m_radius;
    query.m_yThreshold = params->m_yThreshold;
    query.field_18 = 1000;
    Unk_NavMeshHandle handle;
    sub_08990b0(&handle,mesh);
    query.field_20[0] = handle.m_id;
    query.field_20[1] = params->field_28;
    query.field_30 = params->field_30;
    query.field_34 = params->field_34;
    query.field_38 = params->field_38;
    query.field_3c = params->field_3c;
    query.field_40 = params->field_40&1;
    query.field_44 = 0xffbbbbbb;
    auto* polys = reinterpret_cast<NavPolyHandle*>(ids);
    U32 count = sub_088dd00(polys,positions,256,&query);
    return sub_08859b0(out,capacity,polys,count,*params);
}

// @func 0x0008861d0
U32 sub_08861d0(Unk_ActionPack** out, U32 capacity, const Unk_NavCharacter* character, float radius, float height)
{
    auto* control = sub_08693c0(character);
    if (!control) return 0;
    Unk_ApSearchParams params{};
    params.m_pos = Unk_NavCharPos110(character);
    params.m_radius = radius;
    params.m_yThreshold = height;
    params.field_18 = 1000;
    sub_08990b0(&params.m_hMesh,sub_08990d0(&control->m_hMesh));
    params.field_34 = control->field_2c;
    params.field_38 = control->field_30;
    params.field_3c = 1u<<(control->field_34&31);
    params.field_44 = 0xffbbbbbb;
    params.m_typeMask = 1;
    params.m_offsetY = control->field_24;
    return sub_0885ef0(out,capacity,&params);
}
