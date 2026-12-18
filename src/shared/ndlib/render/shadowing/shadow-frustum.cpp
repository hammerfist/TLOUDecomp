// shared/src/ndlib/render/shadowing/shadow-frustum.cpp (TU 1344, 0xb96650..0xb9a6b8,
// 19 functions; all 19 reconstructed here).  Reconstruction by o55-rnd-2, render-26 and render-46.  Path from the assert
// strings (unique-cpp-path-string).
//
// Convex hull clipping for shadow frusta.  A hull (Unk_ShadowHull) is a list of up to 12
// polygons (Unk_ShadowFace) that index a shared vertex buffer.  CullByGivenClipPlane stores
// each vertex's signed distance to the plane in w, clips every face (sub_0b97c50, which
// creates the crossing vertices and records the cut edge), drops empty faces and closes the
// hull with a cap face rebuilt from the cut edges (sub_0b979f0).  sub_0b97730 fits a plane
// to a polygon (longest edge plus the farthest third vertex); sub_0b98120 / sub_0b98430 test
// and drop faces turned away from the camera (+0x220 direction when +0x270 is set, else the
// +0x230 position) with a 0.01 tolerance.
//
// render-26 added sub_0b98590 (frustum planes from a clipped hull), sub_0b98b60 (clip the
// eight-corner box by a frustum; called by view-frustum.cpp) and sub_0b98fb0 (debug lines,
// no callers).
// render-46 added CutTriangleListByClipPlane (0xb96830; clips an indexed triangle list by the
// w = 0 plane and closes the cut with a centre fan; no direct callers) and sub_0b99860 (the
// orthographic shadow camera around a set of frustum corners, with the per-cascade box cache
// Unk_ShadowSnapCache; callers 0xb9b630 and rain-mgr 0xc0f680).
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/render.h"
#include "unk/startup.h"          // Unk_AllocContext, sub_0c84610
#include "unk/corelib-memory.h"   // operator new[](size, ctx, align)
#include "unk/msg.h"              // sub_0c84640 PrintToActiveMsgOutput
#include "unk/ndlib-util.h"        // sub_09b1f00 (render-frame block)

// @func 0x00b96650 sym=_ZL11sub_0b96650PcmPKcz
// @func 0x00b96710 sym=_ZL11sub_0b96710PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b96650, sub_0b96710)

// Point where the edge P -> Q crosses w = 0: t = P.w / (P.w - Q.w) (one Newton step on
// vrcpps), Q * t + P * (1 - t).  The (1, 1, 1, 1) constant is a guarded function-local
// static (0x1a7b030, guard 0x1a7b040), so the original helper was an inline function used
// only by CutTriangleListByClipPlane [V].  Name INFERRED.
static inline __m128 ShadowFrustum_CrossW(const Unk_Vec4f& p, const Unk_Vec4f& q)
{
    static const Unk_Vec4 s_one(_mm_set1_ps(1.0f));     // 0x1a7b030
    const __m128 vp = UnkR_Load(p);
    const __m128 vq = UnkR_Load(q);
    const __m128 t  = _mm_mul_ps(UnkV_Splat3(vp), UnkV_RecipNR(UnkV_Splat3(_mm_sub_ps(vp, vq))));
    return _mm_add_ps(_mm_mul_ps(vq, t), _mm_mul_ps(vp, _mm_sub_ps(s_one.m, t)));
}

// @func 0x00b96830
// CutTriangleListByClipPlane [N] (assert strings).  Clips the indexed triangle list
// pInIdx[0..numInIdx) against the plane whose signed distance is stored in each vertex's w
// (inside: w >= 0) and appends the result to pOutIdx / *pNumOutIdx.  Triangles with every
// w <= 0 are dropped, triangles fully inside are copied, the others get two new vertices
// (appended at *pNumVerts) on the crossing edges and are re-triangulated into one or two
// triangles.  When new vertices were made (*pNumVerts > numVertsBefore) their average,
// with w = 1 and moved onto pPlane (c - plane * dot3(c, plane)), is added as the cap centre
// and the cap is closed by a fan (centre, first + k + 1, first + k) for k = 0, 2, 4, ...,
// which assumes the new vertices come in edge pairs.  The two capacity asserts (lines 154
// and 155) are only checked on that path [V].  The exact w == 0 case follows the image: a
// vertex counts as outside for the drop test and inside for the rest.  Argument roles [I];
// no direct callers in the image.
void CutTriangleListByClipPlane(Unk_Vec4f* pVerts, uint32_t* pNumVerts, uint16_t* pOutIdx, uint32_t* pNumOutIdx,
                                const uint16_t* pInIdx, uint32_t numInIdx, uint32_t numVertsBefore,
                                uint32_t maxVertexNumber, uint32_t maxIndiceNumber, const Unk_Vec4f* pPlane)
{
    __m128 sum = _mm_setzero_ps();
    for (uint32_t i = 0; i < numInIdx; i += 3) {
        const uint16_t i0 = pInIdx[i];
        const uint16_t i1 = pInIdx[i + 1];
        const uint16_t i2 = pInIdx[i + 2];
        const Unk_Vec4f& a = pVerts[i0];
        const Unk_Vec4f& b = pVerts[i1];
        const Unk_Vec4f& c = pVerts[i2];
        const __m128 zero = _mm_setzero_ps();
        if (UnkV_AllTrue(_mm_cmple_ps(_mm_set1_ps(a.m[3]), zero)) &&
            UnkV_AllTrue(_mm_cmple_ps(_mm_set1_ps(b.m[3]), zero)) &&
            UnkV_AllTrue(_mm_cmple_ps(_mm_set1_ps(c.m[3]), zero)))
            continue;
        const bool inA = UnkV_AllTrue(_mm_cmple_ps(zero, _mm_set1_ps(a.m[3])));
        const bool inB = UnkV_AllTrue(_mm_cmple_ps(zero, _mm_set1_ps(b.m[3])));

        if (inA && inB && UnkV_AllTrue(_mm_cmple_ps(zero, _mm_set1_ps(c.m[3])))) {
            const uint32_t n = *pNumOutIdx;
            pOutIdx[n]     = i0;
            pOutIdx[n + 1] = i1;
            *pNumOutIdx    = n + 3;
            pOutIdx[n + 2] = i2;
            continue;
        }

        const uint32_t v0 = (*pNumVerts)++;
        __m128 p;
        if (!inA && inB) {
            if (UnkV_AllTrue(_mm_cmple_ps(zero, _mm_set1_ps(c.m[3])))) {
                // A outside: (b, c, CA) and (b, CA, BA).
                p = ShadowFrustum_CrossW(c, a);
                UnkR_Store(pVerts[v0], p);
                sum = _mm_add_ps(p, sum);
                const uint32_t v1 = (*pNumVerts)++;
                p = ShadowFrustum_CrossW(b, a);
                UnkR_Store(pVerts[v1], p);
                sum = _mm_add_ps(sum, p);
                const uint32_t n = *pNumOutIdx;
                pOutIdx[n]     = pInIdx[i + 1];
                pOutIdx[n + 1] = pInIdx[i + 2];
                pOutIdx[n + 2] = (uint16_t)v0;
                pOutIdx[n + 3] = pInIdx[i + 1];
                pOutIdx[n + 4] = (uint16_t)v0;
                *pNumOutIdx    = n + 6;
                pOutIdx[n + 5] = (uint16_t)(v0 + 1);
            } else {
                // Only B inside: (b, BC, BA).
                p = ShadowFrustum_CrossW(b, c);
                UnkR_Store(pVerts[v0], p);
                sum = _mm_add_ps(p, sum);
                const uint32_t v1 = (*pNumVerts)++;
                p = ShadowFrustum_CrossW(b, a);
                UnkR_Store(pVerts[v1], p);
                sum = _mm_add_ps(sum, p);
                const uint32_t n = *pNumOutIdx;
                pOutIdx[n]     = pInIdx[i + 1];
                pOutIdx[n + 1] = (uint16_t)v0;
                *pNumOutIdx    = n + 3;
                pOutIdx[n + 2] = (uint16_t)(v0 + 1);
            }
        } else if (!inA) {
            // A and B outside: (CA, CB, c).
            p = ShadowFrustum_CrossW(c, a);
            UnkR_Store(pVerts[v0], p);
            sum = _mm_add_ps(p, sum);
            const uint32_t v1 = (*pNumVerts)++;
            p = ShadowFrustum_CrossW(c, b);
            UnkR_Store(pVerts[v1], p);
            sum = _mm_add_ps(sum, p);
            const uint32_t n = *pNumOutIdx;
            pOutIdx[n]     = (uint16_t)v0;
            pOutIdx[n + 1] = (uint16_t)(v0 + 1);
            *pNumOutIdx    = n + 3;
            pOutIdx[n + 2] = pInIdx[i + 2];
        } else if (inB) {
            // C outside: (a, b, BC) and (a, BC, AC).
            p = ShadowFrustum_CrossW(b, c);
            UnkR_Store(pVerts[v0], p);
            sum = _mm_add_ps(sum, p);
            const uint32_t v1 = (*pNumVerts)++;
            p = ShadowFrustum_CrossW(a, c);
            UnkR_Store(pVerts[v1], p);
            sum = _mm_add_ps(sum, p);
            const uint32_t n = *pNumOutIdx;
            pOutIdx[n]     = pInIdx[i];
            pOutIdx[n + 1] = pInIdx[i + 1];
            pOutIdx[n + 2] = (uint16_t)v0;
            pOutIdx[n + 3] = pInIdx[i];
            pOutIdx[n + 4] = (uint16_t)v0;
            *pNumOutIdx    = n + 6;
            pOutIdx[n + 5] = (uint16_t)(v0 + 1);
        } else {
            p = ShadowFrustum_CrossW(a, b);
            UnkR_Store(pVerts[v0], p);
            sum = _mm_add_ps(sum, p);
            const uint32_t v1 = (*pNumVerts)++;
            if (UnkV_AllTrue(_mm_cmple_ps(zero, _mm_set1_ps(c.m[3])))) {
                // B outside: (a, AB, CB) and (a, CB, c).
                p = ShadowFrustum_CrossW(c, b);
                UnkR_Store(pVerts[v1], p);
                sum = _mm_add_ps(sum, p);
                const uint32_t n = *pNumOutIdx;
                pOutIdx[n]     = pInIdx[i];
                pOutIdx[n + 1] = (uint16_t)v0;
                pOutIdx[n + 2] = (uint16_t)(v0 + 1);
                pOutIdx[n + 3] = pInIdx[i];
                pOutIdx[n + 4] = (uint16_t)(v0 + 1);
                *pNumOutIdx    = n + 6;
                pOutIdx[n + 5] = pInIdx[i + 2];
            } else {
                // Only A inside: (a, AB, AC).
                p = ShadowFrustum_CrossW(a, c);
                UnkR_Store(pVerts[v1], p);
                sum = _mm_add_ps(sum, p);
                const uint32_t n = *pNumOutIdx;
                pOutIdx[n]     = pInIdx[i];
                pOutIdx[n + 1] = (uint16_t)v0;
                *pNumOutIdx    = n + 3;
                pOutIdx[n + 2] = (uint16_t)(v0 + 1);
            }
        }
    }

    const uint32_t center = *pNumVerts;
    if (center > numVertsBefore) {
        const __m128 avg = _mm_blend_ps(_mm_mul_ps(sum, UnkV_RecipNR(_mm_set1_ps((float)(center - numVertsBefore)))),
                                        _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
        UnkR_Store(pVerts[center], avg);
        const __m128 n = UnkR_Load(*pPlane);
        UnkR_Store(pVerts[center], _mm_sub_ps(avg, _mm_mul_ps(n, UnkV_Dot3(avg, n))));
        *pNumVerts = center + 1;
        uint32_t k = 0;
        do {
            const uint32_t o = *pNumOutIdx;
            pOutIdx[o]     = (uint16_t)(*pNumVerts - 1);
            pOutIdx[o + 1] = (uint16_t)(numVertsBefore + k + 1);
            *pNumOutIdx    = o + 3;
            pOutIdx[o + 2] = (uint16_t)(numVertsBefore + k);
            k += 2;
        } while (numVertsBefore + k < *pNumVerts - 1);
        RECON_ASSERT(*pNumVerts <= maxVertexNumber, "outputVertexNumber <= maxVertexNumber",
                     "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/shadowing/shadow-frustum.cpp",
                     "CutTriangleListByClipPlane", 0x9a);
        RECON_ASSERT(*pNumOutIdx <= maxIndiceNumber, "outputIndexNumber <= maxIndiceNumber",
                     "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/shadowing/shadow-frustum.cpp",
                     "CutTriangleListByClipPlane", 0x9b);
    }
}

// @func 0x00b97730
// Plane of a polygon (count indices, pIdx[count] closes it).  First the longest edge
// (i0, i0 + 1), then the vertex farthest from either end; the normal is
// normalize((A - O) x (B - O)) with w = -(O . n).  Stays zero when no edge or third vertex
// is found.
Unk_Vec4u sub_0b97730(uint32_t count, const uint16_t* pIdx, const Unk_Vec4f* pVerts)
{
    Unk_Vec4u plane(_mm_setzero_ps());
    if (count == 0)
        return plane;

    __m128   best = _mm_setzero_ps();
    uint32_t i0   = 0xffffffff;
    __m128   prev = UnkR_Load(pVerts[pIdx[0]]);
    for (uint32_t i = 0; i < count; ++i) {
        const __m128 cur  = UnkR_Load(pVerts[pIdx[i + 1]]);
        const __m128 edge = _mm_sub_ps(cur, prev);
        const __m128 len2 = UnkV_Dot3(edge, edge);
        if (UnkV_AllTrue(_mm_cmplt_ps(best, len2))) {
            best = len2;
            i0   = i;
        }
        prev = cur;
    }
    if (i0 == 0xffffffff)
        return plane;

    const uint32_t i1    = (i0 + 1) % count;
    __m128         best2 = _mm_setzero_ps();
    bool           flag  = true;
    uint32_t       i2    = 0xffffffff;
    for (uint32_t j = 0; j < count; ++j) {
        if (j == i0 || j == i1)
            continue;
        const __m128 p  = UnkR_Load(pVerts[pIdx[j]]);
        const __m128 e0 = _mm_sub_ps(p, UnkR_Load(pVerts[pIdx[i0]]));
        const __m128 e1 = _mm_sub_ps(p, UnkR_Load(pVerts[pIdx[i1]]));
        const __m128 d0 = UnkV_Dot3(e0, e0);
        const __m128 d1 = UnkV_Dot3(e1, e1);
        const __m128 m  = _mm_max_ps(d0, d1);
        if (UnkV_AllTrue(_mm_cmplt_ps(best2, m))) {
            best2 = m;
            i2    = j;
        }
        // Tested for every candidate, not only the farthest one (as in the image).
        if (UnkV_AllTrue(_mm_cmpeq_ps(m, d1)))
            flag = false;
    }

    uint32_t iO, iA, iB;
    if (flag) {
        iO = i0;
        iA = i2;
        iB = i1;
    } else {
        iO = i1;
        iA = i0;
        iB = i2;
    }
    if (iA == 0xffffffff || iO == 0xffffffff || iB == 0xffffffff)
        return plane;

    const __m128 o = UnkR_Load(pVerts[pIdx[iO]]);
    const __m128 a = _mm_sub_ps(UnkR_Load(pVerts[pIdx[iA]]), o);
    const __m128 b = _mm_sub_ps(UnkR_Load(pVerts[pIdx[iB]]), o);
    __m128 n = UnkR_Normalize(UnkR_Cross(a, b));
    n = _mm_blend_ps(n, _mm_setzero_ps(), 8);
    const __m128 d = _mm_sub_ps(_mm_setzero_ps(), UnkV_Dot3(o, n));
    plane = _mm_blend_ps(n, d, 8);
    return plane;
}

// @func 0x00b979d0
// Quad a, b, c, d (closed by a); m_allocateIdx is left as is.
void sub_0b979d0(Unk_ShadowFace* pFace, uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
    pFace->m_count  = 4;
    pFace->m_idx[0] = a;
    pFace->m_idx[1] = b;
    pFace->m_idx[2] = c;
    pFace->m_idx[3] = d;
    pFace->m_idx[4] = a;
}

// @func 0x00b979f0
// Cap face: chains the cut edges starting from edge 0 (each edge used once; at most 12
// indices), drops the last index when there is more than one, and stores the chain so that
// its plane faces along *pPlane (reversed otherwise).  Fewer than 3 indices give an empty face.
void sub_0b979f0(Unk_ShadowFace* pFace, const Unk_Vec4f* pPlane, Unk_ShadowClipCtx* pCtx)
{
    const uint32_t numEdges = pCtx->m_numEdges;
    if (numEdges == 0)
        return;

    uint16_t chain[12];
    chain[0] = pCtx->m_edges[0].m_a;
    chain[1] = pCtx->m_edges[0].m_b;
    pCtx->m_edges[0].m_used = 1;
    uint32_t count = (chain[0] != chain[1]) ? 2 : 1;
    uint16_t cur   = chain[count - 1];
    uint16_t next  = cur;
    while (next != 0xffff) {
        uint32_t j;
        for (j = 0; j < numEdges; ++j) {
            Unk_ShadowEdge& e = pCtx->m_edges[j];
            if (e.m_used == 0) {
                if (e.m_a == cur) {
                    e.m_used = 1;
                    next = e.m_b;
                    break;
                }
                if (e.m_b == cur) {
                    e.m_used = 1;
                    next = e.m_a;
                    break;
                }
            }
        }
        if (j == numEdges)
            break;
        if (count < 12 && next != cur && next != 0xffff) {
            chain[count++] = next;
            cur = next;
        }
    }

    const uint32_t numIdx = count - (count > 1 ? 1 : 0);
    if (numIdx < 3) {
        pFace->m_count = 0;
        return;
    }

    const Unk_Vec4u plane = sub_0b97730(numIdx, chain, pCtx->m_verts);
    if (UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), UnkV_Dot3(plane.Get(), UnkR_Load(*pPlane))))) {
        for (uint32_t i = 0; i < numIdx; ++i)
            pFace->m_idx[i] = chain[i];
    } else {
        uint16_t* pDst = pFace->m_idx;
        for (int32_t i = (int32_t)numIdx - 1; i != -1; --i)
            *pDst++ = chain[i];
    }
    pFace->m_count = (uint16_t)numIdx;
    pFace->m_idx[numIdx] = pFace->m_idx[0];
}

// @func 0x00b97c20
// Appends value unless it repeats the last entry or the list is full.  The first argument is
// never read (INFERRED: an object pointer of the original class).
void sub_0b97c20(const void* pUnused, uint16_t* pList, uint32_t* pCount, uint16_t value,
                 uint32_t capacity)
{
    (void)pUnused;
    const uint32_t n = *pCount;
    // Q14: Reject a duplicate before checking for space in the list.
    if (n && pList[n - 1] == value) return;
    if (*pCount < capacity) {
        pList[(*pCount)++] = value;
    }
}

// @func 0x00b97c50
// Clips a face against the plane whose signed distances are in the vertices' w.  Vertices on
// the plane are kept and recorded as cut points, crossing edges get a new vertex (shared
// through m_splits when the neighbouring face already created it), vertices with positive
// distance are kept.  A cut through two points is appended to the edge list (capacity 0x18).
// pPlane is never read (INFERRED: passed by CullByGivenClipPlane).
void sub_0b97c50(Unk_ShadowFace* pFace, const Unk_Vec4f* pPlane, Unk_ShadowClipCtx* pCtx)
{
    (void)pPlane;
    static const Unk_Vec4 s_zero(_mm_setzero_ps());     // 0x1a7aff0
    static const Unk_Vec4 s_one(_mm_set1_ps(1.0f));     // 0x1a7b010, initialised but never read

    uint16_t newIdx[12];
    uint32_t numNew = 0;
    uint16_t cut[2];
    uint32_t numCut = 0;

    for (uint32_t k = 0; k < pFace->m_count;) {
        const uint32_t   kPrev  = k++;
        Unk_Vec4f* const pVerts = pCtx->m_verts;
        const __m128     zero   = s_zero.m;
        const uint16_t   cur    = pFace->m_idx[k];
        const __m128     dCur   = _mm_set1_ps(pVerts[cur].m[3]);
        if (UnkV_AllTrue(_mm_cmpeq_ps(dCur, zero))) {
            sub_0b97c20(pFace, newIdx, &numNew, cur, 12);
            sub_0b97c20(pFace, cut, &numCut, cur, 2);
            continue;
        }

        const uint16_t prev  = pFace->m_idx[kPrev];
        const __m128   dPrev = _mm_set1_ps(pVerts[prev].m[3]);
        if (UnkV_AllTrue(_mm_cmple_ps(zero, dPrev)) && UnkV_AllTrue(_mm_cmplt_ps(zero, dCur))) {
            sub_0b97c20(pFace, newIdx, &numNew, cur, 12);
        } else if ((UnkV_AllTrue(_mm_cmplt_ps(zero, dPrev)) && UnkV_AllTrue(_mm_cmplt_ps(dCur, zero))) ||
                   (UnkV_AllTrue(_mm_cmplt_ps(dPrev, zero)) && UnkV_AllTrue(_mm_cmplt_ps(zero, dCur)))) {
            const uint32_t numVerts = pCtx->m_numVerts;
            const uint32_t first    = pCtx->m_firstNewVert;
            uint32_t       found    = 0xffffffff;
            for (uint32_t v = first; v < numVerts; ++v) {
                const Unk_ShadowSplit& s = pCtx->m_splits[v - first];
                found = ((s.m_a == prev && s.m_b == cur) || (s.m_b == prev && s.m_a == cur)) ? v : 0xffffffff;
                if (found != 0xffffffff)
                    break;
            }

            if (found != 0xffffffff) {
                sub_0b97c20(pFace, newIdx, &numNew, (uint16_t)found, 12);
                sub_0b97c20(pFace, cut, &numCut, (uint16_t)found, 2);
            } else {
                sub_0b97c20(pFace, newIdx, &numNew, (uint16_t)numVerts, 12);
                sub_0b97c20(pFace, cut, &numCut, (uint16_t)numVerts, 2);
                // Written before the 0x100-vertex limit is tested (as in the image).
                pCtx->m_splits[numVerts - first].m_a = prev;
                pCtx->m_splits[numVerts - first].m_b = pFace->m_idx[k];
                if (numVerts <= 0xff) {
                    pCtx->m_numVerts = numVerts + 1;
                    const __m128 p = UnkR_Load(pVerts[prev]);
                    const __m128 c = UnkR_Load(pVerts[cur]);
                    const __m128 t = _mm_mul_ps(UnkV_Splat3(p), UnkV_RecipNR(UnkV_Splat3(_mm_sub_ps(p, c))));
                    UnkR_Store(pVerts[numVerts], _mm_add_ps(p, _mm_mul_ps(_mm_sub_ps(c, p), t)));
                }
            }

            if (UnkV_AllTrue(_mm_cmplt_ps(zero, _mm_set1_ps(pVerts[cur].m[3]))))
                sub_0b97c20(pFace, newIdx, &numNew, pFace->m_idx[k], 12);
        }
    }

    for (uint32_t i = 0; i < numNew; ++i)
        pFace->m_idx[i] = newIdx[i];
    pFace->m_count = (uint16_t)numNew;
    pFace->m_idx[(uint16_t)numNew] = pFace->m_idx[0];

    if (numCut == 2) {
        const uint32_t e = pCtx->m_numEdges;
        if (e <= 0x17)
            pCtx->m_numEdges = e + 1;
        // Written even when the list is full (as in the image).
        pCtx->m_edges[e].m_a    = cut[0];
        pCtx->m_edges[e].m_b    = cut[1];
        pCtx->m_edges[e].m_used = 0;
    }
}

// @func 0x00b98120
// True when the face's plane points away from the camera: plane . dir >= -0.01 for a
// directional camera (+0x270), else plane . pos + w <= 0.01.
bool sub_0b98120(const Unk_ShadowFace* pFace, const Unk_RenderCamera* pCam, const Unk_Vec4f* pVerts)
{
    const Unk_Vec4u plane = sub_0b97730(pFace->m_count, pFace->m_idx, pVerts);
    // Q14: both dot products use the swapped-pair sum order (UnkV_Dot3P) [V 0xb98176, 0xb981b8].
    __m128 mask;
    if (pCam->m_270) {
        const __m128 dir = _mm_blend_ps(UnkR_Load(pCam->m_220), _mm_setzero_ps(), 8);
        mask = _mm_cmple_ps(_mm_set1_ps(-0.01f), UnkV_Dot3P(dir, plane.Get()));
    } else {
        const __m128 pos  = _mm_blend_ps(UnkR_Load(pCam->m_230), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
        const __m128 d    = UnkV_Dot3P(plane.Get(), pos);
        const __m128 dist = _mm_add_ps(UnkV_Splat3(plane.Get()), d);
        mask = _mm_cmple_ps(dist, _mm_set1_ps(0.01f));
    }
    if (UnkV_AllTrue(mask))
        return true;
    return false;
}

// @func 0x00b981f0
void sub_0b981f0(Unk_ShadowHull* pHull, Unk_ShadowFace* pPool)
{
    pHull->m_numFaces = 0;
    pHull->m_68 = pPool;
}

// @func 0x00b98200
void sub_0b98200(Unk_ShadowHull* pHull, Unk_ShadowFace* pFace, uint16_t allocateIdx)
{
    pFace->m_allocateIdx = allocateIdx;
    pHull->m_pFace[pHull->m_numFaces++] = pFace;
}

// @func 0x00b98220
void CullByGivenClipPlane(Unk_ShadowHull* pHull, const Unk_Vec4f* pPlane, Unk_ShadowClipCtx* pCtx)
{
    const uint32_t numVerts = pCtx->m_numVerts;
    pCtx->m_firstNewVert = numVerts;
    Unk_Vec4f* pVert = pCtx->m_verts;
    for (uint32_t i = numVerts; i != 0; --i, ++pVert) {
        const __m128 v     = UnkR_Load(*pVert);
        const __m128 plane = UnkR_Load(*pPlane);
        const __m128 dist  = _mm_add_ps(UnkV_Splat3(plane), UnkV_Dot3(v, plane));
        UnkR_Store(*pVert, _mm_blend_ps(v, dist, 8));
    }

    pCtx->m_numEdges = 0;
    uint32_t numKept = 0;
    for (uint32_t iFace = 0; iFace < pHull->m_numFaces; ++iFace) {
        sub_0b97c50(pHull->m_pFace[iFace], pPlane, pCtx);
        Unk_ShadowFace* pFace = pHull->m_pFace[iFace];
        if (pFace->m_count != 0) {
            if (numKept < 12 && iFace != numKept)
                pHull->m_pFace[numKept] = pFace;
            ++numKept;
        }
    }
    pHull->m_numFaces = numKept;

    if (pCtx->m_numEdges != 0) {
        uint32_t flag = 0;
        for (uint32_t iFace = 0; iFace < pHull->m_numFaces; ++iFace) {
            RECON_ASSERT((flag & (1 << pHull->m_pFace[iFace]->m_allocateIdx)) == 0,
                         "(flag & (1 << m_pFace[iFace]->m_allocateIdx)) == 0",
                         "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/shadowing/shadow-frustum.cpp",
                         "CullByGivenClipPlane", 0x1c9);
            flag |= 1 << pHull->m_pFace[iFace]->m_allocateIdx;
        }

        uint32_t slot = 0xffffffff;
        for (uint32_t k = 0; k < 12 && slot == 0xffffffff; ++k) {
            if ((flag & (1 << k)) == 0)
                slot = k;
        }
        // UNRESOLVED: no free slot (slot == -1) is not guarded, and with 12 faces the pointer
        // is written to m_pFace[12] (the m_68 word); both kept from the image.
        const uint32_t  n    = pHull->m_numFaces;
        Unk_ShadowFace* pCap = &pHull->m_68[slot];
        pHull->m_pFace[n]    = pCap;
        pCap->m_allocateIdx  = (uint16_t)slot;
        if (n < 12) {
            pHull->m_numFaces = n + 1;
            sub_0b979f0(pCap, pPlane, pCtx);
        }
        const uint32_t last = pHull->m_numFaces - 1;
        if (pHull->m_pFace[last]->m_count == 0)
            pHull->m_numFaces = last;
    }
}

// @func 0x00b98430
// Drops the faces for which sub_0b98120 is true.
void sub_0b98430(Unk_ShadowHull* pHull, const Unk_RenderCamera* pCam, const Unk_Vec4f* pVerts)
{
    uint32_t numKept = 0;
    for (uint32_t i = 0; i < pHull->m_numFaces; ++i) {
        if (!sub_0b98120(pHull->m_pFace[i], pCam, pVerts)) {
            if (i != numKept)
                pHull->m_pFace[numKept] = pHull->m_pFace[i];
            ++numKept;
        }
    }
    pHull->m_numFaces = numKept;
}

// @func 0x00b98550
// Drops degenerate faces (fewer than 3 vertices).
void sub_0b98550(Unk_ShadowHull* pHull)
{
    uint32_t numKept = 0;
    for (uint32_t i = 0; i < pHull->m_numFaces; ++i) {
        Unk_ShadowFace* pFace = pHull->m_pFace[i];
        if (pFace->m_count >= 3) {
            if (i != numKept)
                pHull->m_pFace[numKept] = pFace;
            ++numKept;
        }
    }
    pHull->m_numFaces = numKept;
}

// Plane through edge (a, b) of the hull silhouette, stored with w = 0 first and then with
// w = -(n . b) [V 0xb9889a..0xb988d6].
static inline void ShadowFrustum_AddPlane(Unk_ViewFrustum* pVF, uint32_t* pNumPlanes, __m128 n, __m128 b)
{
    const uint32_t i = *pNumPlanes;
    UnkR_Store(pVF->m_planes[i], _mm_blend_ps(n, _mm_setzero_ps(), 8));
    n = _mm_blend_ps(n, _mm_setzero_ps(), 8);
    const __m128 d = _mm_sub_ps(_mm_setzero_ps(), UnkV_Dot3(n, b));
    UnkR_Store(pVF->m_planes[i], _mm_blend_ps(n, d, 8));
    if (i <= 0x23)
        pVF->m_numPlanes = *pNumPlanes = i + 1;
}

// @func 0x00b98590
// Frustum planes of a clipped hull: keeps plane 0, adds the plane of every face, builds the
// edge list (0xb98a50, inlined here) and adds one plane per unmatched (silhouette) edge: for a
// directional camera (+0x270) the plane contains the edge and the direction +0x220, otherwise
// the edge and the position +0x230.  Planes are written before the 36-plane limit is tested,
// as in the image.  The cross products and normalisations are the inline vector forms [V].
void sub_0b98590(const Unk_ShadowHull* pHull, Unk_ViewFrustum* pVF, const Unk_RenderCamera* pCam,
                 const Unk_Vec4f* pVerts, Unk_ShadowEdgeList* pList)
{
    pVF->m_numPlanes = 1;
    uint32_t numPlanes = 1;
    for (uint32_t i = 0; i < pHull->m_numFaces; ++i) {
        const Unk_ShadowFace* const pFace = pHull->m_pFace[i];
        const Unk_Vec4u plane = sub_0b97730(pFace->m_count, pFace->m_idx, pVerts);
        pVF->m_planes[numPlanes] = *(const Unk_Vec4f*)plane.m;
        numPlanes = pVF->m_numPlanes;
        if (numPlanes <= 0x23)
            pVF->m_numPlanes = ++numPlanes;
    }
    sub_0b98a50(pHull, NULL, pList);

    if (pCam->m_270) {
        for (uint32_t i = 0; i < pList->m_count; ++i) {
            const Unk_ShadowEdge& e = pList->m_edges[i];
            if (e.m_used != 0)
                continue;
            const __m128 dir = _mm_blend_ps(_mm_setzero_ps(), UnkR_Load(pCam->m_220), 7);
            const __m128 a = UnkR_Load(pVerts[e.m_a]);
            const __m128 b = UnkR_Load(pVerts[e.m_b]);
            const __m128 ab = _mm_sub_ps(a, b);
            const __m128 len = UnkV_SafeSqrt(UnkV_Dot3(ab, ab));
            // (b - dir * |ab|) - b, kept in that form [V 0xb98830].
            const __m128 off = _mm_sub_ps(_mm_sub_ps(b, _mm_mul_ps(dir, len)), b);
            const __m128 n = UnkR_Normalize(UnkR_Cross(off, ab));
            ShadowFrustum_AddPlane(pVF, &numPlanes, n, UnkR_Load(pVerts[e.m_b]));
        }
    } else {
        for (uint32_t i = 0; i < pList->m_count; ++i) {
            const Unk_ShadowEdge& e = pList->m_edges[i];
            if (e.m_used != 0)
                continue;
            const __m128 pos = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), UnkR_Load(pCam->m_230), 7);
            const __m128 b = UnkR_Load(pVerts[e.m_b]);
            const __m128 a = UnkR_Load(pVerts[e.m_a]);
            const __m128 n = UnkR_Normalize(UnkR_Cross(_mm_sub_ps(pos, b), _mm_sub_ps(a, b)));
            ShadowFrustum_AddPlane(pVF, &numPlanes, n, UnkR_Load(pVerts[e.m_b]));
        }
    }
}

// @func 0x00b98a50
// Edge list of a hull: an edge whose reverse is already listed (and not yet matched) marks
// that entry instead of being added.  The second argument is never read.  The new entry is
// written before the capacity test, so with 0x80 entries the write lands one past the end
// (kept from the image).
void sub_0b98a50(const Unk_ShadowHull* pHull, const void* pUnused, Unk_ShadowEdgeList* pList)
{
    (void)pUnused;
    pList->m_count = 0;
    const uint32_t numFaces = pHull->m_numFaces;
    for (uint32_t iFace = 0; iFace < numFaces; ++iFace) {
        const Unk_ShadowFace* pFace = pHull->m_pFace[iFace];
        const uint32_t        n     = pFace->m_count;
        for (uint32_t k = 0; k < n;) {
            const uint16_t a = pFace->m_idx[k++];
            const uint16_t b = pFace->m_idx[k];
            const uint32_t count = pList->m_count;
            uint32_t j;
            for (j = 0; j < count; ++j) {
                Unk_ShadowEdge& e = pList->m_edges[j];
                if (e.m_used == 0 && e.m_b == a && e.m_a == b) {
                    e.m_used = 1;
                    break;
                }
            }
            if (j == count) {
                pList->m_edges[count].m_a    = a;
                pList->m_edges[count].m_b    = b;
                pList->m_edges[count].m_used = 0;
                if (count <= 0x7f)
                    pList->m_count = count + 1;
            }
        }
    }
}

// @func 0x00b98b60
// Clip the box pWork->m_verts[0..7] (six quads) by every plane of the frustum.  With
// `keepPlanes` set only whether something is left is returned.  Otherwise the faces turned
// away from the camera and the degenerate faces are dropped (0xb98430 and 0xb98550, both
// inlined here) and the frustum is rebuilt from the rest (0xb98590); false when nothing is left.
bool sub_0b98b60(Unk_ViewFrustum* pVF, const Unk_RenderCamera* pCam, void* pWork, uint32_t keepPlanes)
{
    Unk_ShadowWork* const w = (Unk_ShadowWork*)pWork;
    w->m_ctx.m_numEdges = 0;
    w->m_ctx.m_verts = w->m_verts;
    w->m_ctx.m_numVerts = 8;
    Unk_ShadowHull hull;
    sub_0b981f0(&hull, w->m_faces);
    sub_0b979d0(&w->m_faces[0], 0, 1, 3, 2);
    sub_0b98200(&hull, &w->m_faces[0], 0);
    sub_0b979d0(&w->m_faces[1], 4, 6, 7, 5);
    sub_0b98200(&hull, &w->m_faces[1], 1);
    sub_0b979d0(&w->m_faces[2], 1, 5, 7, 3);
    sub_0b98200(&hull, &w->m_faces[2], 2);
    sub_0b979d0(&w->m_faces[3], 2, 3, 7, 6);
    sub_0b98200(&hull, &w->m_faces[3], 3);
    sub_0b979d0(&w->m_faces[4], 2, 6, 4, 0);
    sub_0b98200(&hull, &w->m_faces[4], 4);
    sub_0b979d0(&w->m_faces[5], 0, 4, 5, 1);
    sub_0b98200(&hull, &w->m_faces[5], 5);

    for (uint32_t i = 0; i < pVF->m_numPlanes; ++i)
        CullByGivenClipPlane(&hull, &pVF->m_planes[i], &w->m_ctx);
    if ((uint8_t)keepPlanes)
        return hull.m_numFaces != 0;
    if (hull.m_numFaces == 0) {
        hull.m_numFaces = 0;
        return false;
    }
    sub_0b98430(&hull, pCam, w->m_verts);
    sub_0b98550(&hull);
    if (hull.m_numFaces == 0)
        return false;
    sub_0b98590(&hull, pVF, pCam, w->m_verts, (Unk_ShadowEdgeList*)&w->m_ctx);
    return true;
}

// Colour word of a four-float colour (+0x04 to bits 0..7, +0x08 to 8..15, +0x0c to 16..23,
// +0x00 to 24..31; each component truncated to an integer, its low byte times 255)
// [V 0xb98ff2..0xb9903c].
static inline uint32_t ShadowFrustum_PackColor(const float* pColor)
{
    const uint32_t r = (uint8_t)(int32_t)pColor[1];
    const uint32_t g = (uint8_t)(int32_t)pColor[2];
    const uint32_t b = (uint8_t)(int32_t)pColor[3];
    const uint32_t a = (uint32_t)(int32_t)pColor[0];
    return (a * 0xff000000u) | (r * 0xff) | (g * 0xff00) | (b * 0xff0000);
}

static inline void ShadowFrustum_Line(Unk_DebugLineVertex* pOut, float x0, float y0, float x1, float y1,
                                      const float* pColor)
{
    const uint32_t color = ShadowFrustum_PackColor(pColor);
    pOut[0].m_x = x0;
    pOut[0].m_y = y0;
    pOut[0].m_color = color;
    pOut[1].m_x = x1;
    pOut[1].m_y = y1;
    pOut[1].m_color = color;
}

// @func 0x00b98fb0
// Debug lines (16 lines, 0x180 bytes, memory context 0x17, alignment 16): the [-1, 1] square in
// colour g_153d9f0 and the twelve edges of the box pCorners[0..7] in colour g_153d9d0, each
// corner transformed by pM2 (affine) and then by pM (full 4x4) with x and y kept (no divide).
// With g_1526120 byte +0x69 set the transformed camera position and the corners are printed on
// channel 2.  No callers in the image.  Returns the line buffer [V].
Unk_DebugLineVertex* sub_0b98fb0(const Unk_RenderCamera* pCam, const Unk_Mat44* pM, const Unk_Mat44* pM2,
                                 const Unk_Vec4f* pCorners)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x17;
    Unk_DebugLineVertex* const v = (Unk_DebugLineVertex*)operator new[](0x180, &ctx, 0x10);
    ShadowFrustum_Line(&v[0], -1.0f, -1.0f, -1.0f, 1.0f, g_153d9f0);
    ShadowFrustum_Line(&v[2], -1.0f, 1.0f, 1.0f, 1.0f, g_153d9f0);
    ShadowFrustum_Line(&v[4], 1.0f, 1.0f, 1.0f, -1.0f, g_153d9f0);
    ShadowFrustum_Line(&v[6], 1.0f, -1.0f, -1.0f, -1.0f, g_153d9f0);

    if (g_1526120[0x69]) {
        const __m128 p = UnkR_Load(pCam->m_230);
        const __m128 c = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), pM->row[2].m),
                                               _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), pM->row[0].m),
                                                          _mm_mul_ps(UnkV_Splat1(p), pM->row[1].m))),
                                    pM->row[3].m);
        sub_0c84610(2);
        sub_0c84640("center: %8.5f, %8.5f, %8.5f\n", (double)c[0], (double)c[1], (double)c[2]);
    }

    float xy[8][2];
    for (int64_t i = 0; i < 8; ++i) {
        const __m128 a = UnkR_Load(pCorners[i]);
        const __m128 p = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(a), pM2->row[2].m),
                                               _mm_add_ps(_mm_mul_ps(UnkV_Splat0(a), pM2->row[0].m),
                                                          _mm_mul_ps(UnkV_Splat1(a), pM2->row[1].m))),
                                    pM2->row[3].m);
        const __m128 q = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(p), pM->row[3].m),
                                    _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), pM->row[2].m),
                                               _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), pM->row[0].m),
                                                          _mm_mul_ps(UnkV_Splat1(p), pM->row[1].m))));
        xy[i][0] = q[0];
        xy[i][1] = q[1];
        if (g_1526120[0x69]) {
            sub_0c84610(2);
            sub_0c84640("%lld: %8.5f, %8.5f, %8.5f\n", (long long)i, (double)q[0], (double)q[1], (double)q[2]);
        }
    }

    static const uint8_t kEdges[12][2] = {
        { 0, 1 }, { 1, 3 }, { 3, 2 }, { 2, 0 }, { 0, 4 }, { 1, 5 },
        { 2, 6 }, { 3, 7 }, { 4, 5 }, { 5, 7 }, { 7, 6 }, { 6, 4 },
    };
    for (uint32_t i = 0; i < 12; ++i) {
        const float* const p0 = xy[kEdges[i][0]];
        const float* const p1 = xy[kEdges[i][1]];
        ShadowFrustum_Line(&v[8 + i * 2], p0[0], p0[1], p1[0], p1[1], g_153d9d0);
    }
    return v;
}

// ---- render-46: sub_0b99860 (orthographic shadow camera) ----

// p.x * r0 + p.y * r1 + p.z * r2 + r3 in the image's order ((x r0 + y r1) + z r2, then r3)
// [V 0xb99966..0xb999a8].
static inline __m128 ShadowFrustum_XformPoint(__m128 p, __m128 r0, __m128 r1, __m128 r2, __m128 r3)
{
    const __m128 t = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), r0), _mm_mul_ps(UnkV_Splat1(p), r1));
    return _mm_add_ps(r3, _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), r2), t));
}

// Row v times the matrix (m0..m3): ((x m0 + y m1) + z m2) + w m3 [V 0xb99f7d..0xb9a01b].
static inline __m128 ShadowFrustum_RowTimes(__m128 v, __m128 m0, __m128 m1, __m128 m2, __m128 m3)
{
    const __m128 t = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), m0), _mm_mul_ps(UnkV_Splat1(v), m1));
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat3(v), m3), _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), m2), t));
}

// a * yzx(b) - yzx(a) * b, then yzx; w not cleared (unlike UnkR_Cross) [V 0xb99dc8..0xb99e2a].
static inline __m128 ShadowFrustum_Cross(__m128 a, __m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), b)), 9);
}

// Inverse of the rigid transform with rows l0, l1, l2 and translation pos: rows of the adjugate
// (cofactor columns gathered by unpck / shufps) times 1 / det, the translation row
// -(pos.x R0 + pos.y R1 + pos.z R2) / det plus (0, 0, 0, 1) [V 0xb99dc8..0xb99f18].
static inline void ShadowFrustum_InvertRigid(__m128 l0, __m128 l1, __m128 l2, __m128 pos, __m128* pOut)
{
    const __m128 c01 = ShadowFrustum_Cross(l0, l1);
    const __m128 c12 = ShadowFrustum_Cross(l1, l2);
    const __m128 c20 = ShadowFrustum_Cross(l2, l0);
    const __m128 negPos = _mm_sub_ps(_mm_setzero_ps(), pos);
    const __m128 inv = _mm_blend_ps(UnkV_RecipNR(UnkV_Dot3(l2, c01)), _mm_setzero_ps(), 8);
    const __m128 lo = _mm_unpacklo_ps(c12, c20);
    const __m128 hi = _mm_unpackhi_ps(c12, c20);
    const __m128 a0 = _mm_shuffle_ps(lo, c01, 0x04);
    const __m128 a1 = _mm_shuffle_ps(lo, c01, 0x1e);
    const __m128 a2 = _mm_shuffle_ps(hi, c01, 0x24);
    const __m128 t = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(negPos), a2),
                                _mm_add_ps(_mm_mul_ps(UnkV_Splat0(negPos), a0),
                                           _mm_mul_ps(UnkV_Splat1(negPos), a1)));
    pOut[0] = _mm_mul_ps(a0, inv);
    pOut[1] = _mm_mul_ps(a1, inv);
    pOut[2] = _mm_mul_ps(a2, inv);
    pOut[3] = _mm_add_ps(_mm_mul_ps(t, inv), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// All of x, y, z of a < b [V vcmpltps / vmovmskps & 7].
static inline bool ShadowFrustum_AllLess3(__m128 a, __m128 b)
{
    return (_mm_movemask_ps(_mm_cmplt_ps(a, b)) & 7) == 7;
}

// @func 0x00b99860
// Orthographic shadow camera around a set of frustum corners (callers 0xb9b630, rain-mgr
// 0xc0f680).  The eight corners (computed from pSrcCam between nearDist and farDist unless
// `cornersReady`, merged with pCam2's corners when given) are taken into light space by pView;
// their box (min z lowered by zPad) gives the half extents and centre.  With a cache and
// g_181a770 +0x151 the box is kept while the new box fits inside the cached one, otherwise
// grown by 1.2 (0.6 x extent); without +0x151 the cache keeps the half extents within
// [0.8, 0.98] of the new ones (else 1.2 x) and snaps the centre to whole texels of the
// width x height target, unless `snap` asks to reuse the cached values.  g_181a770 +0x3a4
// clear makes the box square.  The camera gets: m_000 = pLight rows with the light-space
// centre as position, m_040 its inverse, m_080 an orthographic projection (x mirrored, z
// column from pDepth when given), m_0c0 = m_040 x m_080, m_1c0 the same relative to the
// render-frame camera position, and the corners are transformed by m_0c0 in place.  Always
// returns true.  m_276 is cleared whenever the cached box changes.  Roles [I]; the
// computation is as in the image [V].  xmm2 and the 11th argument are never read [V abi].
bool sub_0b99860(Unk_RenderCamera* pOut, const Unk_RenderCamera* pSrcCam, uint32_t width, uint32_t height,
                 bool snap, bool cornersReady, float nearDist, float farDist, float unused2, float zPad,
                 const Unk_Mat44* pLight, const Unk_Mat44* pView, const Unk_Vec4f* pDepth, Unk_Vec4f* pCorners,
                 void* pUnused11, Unk_ShadowSnapCache* pCache, const Unk_RenderCamera* pCam2)
{
    (void)unused2;
    (void)pUnused11;
    pOut->m_248 = nearDist;
    pOut->m_24c = farDist;
    pOut->m_276 = 1;
    if (!cornersReady)
        sub_0addb40(pCorners, pSrcCam, nearDist, farDist);
    if (pCam2) {
        Unk_Vec4f other[8];
        sub_0addb40(other, pCam2, nearDist, farDist);
        sub_0aded00(pCorners, other);
    }

    // Light-space box of the corners.
    const __m128 v0 = pView->row[0].m, v1 = pView->row[1].m, v2 = pView->row[2].m, v3 = pView->row[3].m;
    __m128 c[8];
    for (uint32_t i = 0; i < 8; ++i)
        c[i] = ShadowFrustum_XformPoint(UnkR_Load(pCorners[i]), v0, v1, v2, v3);
    __m128 mx = _mm_max_ps(c[0], c[1]);
    __m128 mn = _mm_min_ps(c[0], c[1]);
    for (uint32_t i = 2; i < 8; ++i) {
        mx = _mm_max_ps(mx, c[i]);
        mn = _mm_min_ps(mn, c[i]);
    }
    mn = _mm_blend_ps(mn, _mm_sub_ps(UnkV_Splat2(mn), _mm_set1_ps(zPad)), 4);
    __m128 sum = _mm_add_ps(mx, mn);
    __m128 ext = _mm_sub_ps(mx, mn);
    const __m128 half = UnkV_RecipNR(_mm_set1_ps(2.0f));
    const bool square = *(const uint32_t*)(g_181a770 + 0x3a4) == 0;
    __m128 halfW = _mm_mul_ps(UnkV_Splat0(ext), half);
    __m128 halfH = _mm_mul_ps(UnkV_Splat1(ext), half);
    if (square)
        halfW = halfH = _mm_max_ps(halfW, halfH);
    __m128 center = _mm_mul_ps(sum, _mm_set1_ps(0.5f));
    __m128 halfD;

    if (pCache && g_181a770[0x151]) {
        const __m128 margin = _mm_mul_ps(ext, _mm_set1_ps(0.52f));
        __m128 bmin = UnkR_Load(pCache->m_20);
        __m128 bmax;
        bool keep = false;
        if (ShadowFrustum_AllLess3(bmin, _mm_sub_ps(center, margin))) {
            bmax = UnkR_Load(pCache->m_30);
            keep = ShadowFrustum_AllLess3(_mm_add_ps(center, margin), bmax);
        }
        if (!keep) {
            const __m128 grow = _mm_mul_ps(ext, _mm_set1_ps(0.6f));
            bmax = _mm_add_ps(center, grow);
            bmin = _mm_sub_ps(center, grow);
            UnkR_Store(pCache->m_30, bmax);
            UnkR_Store(pCache->m_20, bmin);
            pOut->m_276 = 0;
        }
        sum = _mm_add_ps(bmax, bmin);
        ext = _mm_sub_ps(bmax, bmin);
        halfW = _mm_mul_ps(half, UnkV_Splat0(ext));
        halfH = _mm_mul_ps(half, UnkV_Splat1(ext));
        if (square)
            halfW = halfH = _mm_max_ps(halfW, halfH);
        center = _mm_mul_ps(sum, _mm_set1_ps(0.5f));
        halfD = _mm_mul_ps(half, UnkV_Splat2(ext));
    } else {
        halfD = _mm_mul_ps(UnkV_Splat2(ext), half);
        if (pCache) {
            if (snap) {
                halfW = _mm_set_ss(pCache->m_40);
                halfH = _mm_set_ss(pCache->m_44);
                halfD = _mm_set_ss(pCache->m_48);
                center = UnkR_Load(pCache->m_00);
            } else {
                pCache->m_4c = 1.0f;
                pCache->m_50 = 1.0f;
                const __m128 d = _mm_sub_ps(center, UnkR_Load(pCache->m_10));
                const float dist2 = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d)));
                float w = _mm_cvtss_f32(halfW);
                float h = _mm_cvtss_f32(halfH);
                float keptW = pCache->m_54;
                float keptH = pCache->m_58;
                if (dist2 > 10000.0f || 0.0f > keptW || 0.0f > keptH ||
                    pCache->m_5c != width || pCache->m_60 != height) {
                    // Reset the cache [V 0xb99ce5].
                    pCache->m_54 = w;
                    pCache->m_58 = h;
                    UnkR_Store(pCache->m_10, center);
                    pCache->m_4c = (w + w) / (float)width;
                    pCache->m_50 = (h + h) / (float)height;
                    pCache->m_5c = width;
                    pCache->m_60 = height;
                    pOut->m_276 = 0;
                } else {
                    // Keep the half extents within [0.8, 0.98] of the new ones, else grow to
                    // 1.2 x; snap the centre to whole texels [V 0xb99cba, 0xb9a579..0xb9a6b3].
                    if (w > keptW * 0.98f) {
                        keptW = w * 1.2f;
                        pCache->m_54 = keptW;
                        pOut->m_276 = 0;
                    } else if (keptW * 0.8f > w) {
                        keptW = w;
                        pCache->m_54 = w;
                        pOut->m_276 = 0;
                    }
                    const float texelX = (keptW + keptW) / (float)width;
                    pCache->m_4c = texelX;
                    if (h > keptH * 0.98f) {
                        keptH = h * 1.2f;
                        pCache->m_58 = keptH;
                        pOut->m_276 = 0;
                    } else if (keptH * 0.8f > h) {
                        keptH = h;
                        pCache->m_58 = h;
                        pOut->m_276 = 0;
                    }
                    const float texelY = (keptH + keptH) / (float)height;
                    float dv[4];
                    _mm_storeu_ps(dv, d);
                    const int32_t ix = (int32_t)(dv[0] * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(texelX))));
                    pCache->m_50 = texelY;
                    const int32_t iy = (int32_t)(dv[1] * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(texelY))));
                    const __m128 snapped = UnkR_Load(pCache->m_10);
                    const __m128 nx = _mm_add_ps(UnkV_Splat0(snapped), _mm_set1_ps(texelX * (float)ix));
                    const __m128 ny = _mm_add_ps(UnkV_Splat1(snapped), _mm_set1_ps(texelY * (float)iy));
                    center = _mm_blend_ps(_mm_blend_ps(center, nx, 1), ny, 2);
                    UnkR_Store(pCache->m_10, center);
                    w = keptW;
                    h = keptH;
                }
                halfW = _mm_set_ss(w);
                halfH = _mm_set_ss(h);
                pCache->m_40 = w;
                pCache->m_44 = h;
                pCache->m_48 = _mm_cvtss_f32(halfD);
                UnkR_Store(pCache->m_00, center);
            }
        }
    }

    const float w = _mm_cvtss_f32(halfW);
    const float h = _mm_cvtss_f32(halfH);
    const float d = _mm_cvtss_f32(halfD);
    const float aspect = h / w;
    pOut->m_270 = 1;
    pOut->m_240 = aspect;

    // Camera matrices.
    const __m128 l0 = pLight->row[0].m, l1 = pLight->row[1].m, l2 = pLight->row[2].m;
    const __m128 c0 = _mm_blend_ps(center, _mm_setzero_ps(), 8);
    const __m128 pos = ShadowFrustum_RowTimes(c0, l0, l1, l2, pLight->row[3].m);
    UnkR_Store(pOut->m_230, pos);
    const __m128 pos1 = _mm_blend_ps(pos, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    __m128 inv[4];
    ShadowFrustum_InvertRigid(l0, l1, l2, pos1, inv);

    const float sx = 1.0f / w;
    const float sy = sx / aspect;
    float sz = 1.0f;
    float tz = 0.0f;
    if (d > -d) {
        sz = 1.0f / (d + d);
        tz = 0.5f - (d * sz + sz * -d) * 0.5f;
    }
    __m128 p0 = _mm_setr_ps(-sx, 0.0f, 0.0f, 0.0f);
    __m128 p1 = _mm_setr_ps(0.0f, sy, 0.0f, 0.0f);
    __m128 p2 = _mm_setr_ps(0.0f, 0.0f, sz, 0.0f);
    __m128 p3 = _mm_setr_ps(0.0f, 0.0f, tz, 1.0f);
    if (pDepth) {
        const __m128 z = UnkR_Load(*pDepth);
        p0 = _mm_insert_ps(p0, z, 0x20);
        p1 = _mm_insert_ps(p1, z, 0x60);
        p2 = _mm_blend_ps(p2, z, 4);
        p3 = _mm_insert_ps(p3, z, 0xe0);
    }
    pOut->m_040.row[0] = inv[0];
    pOut->m_040.row[1] = inv[1];
    pOut->m_040.row[2] = inv[2];
    pOut->m_040.row[3] = inv[3];
    pOut->m_000.row[0] = l0;
    pOut->m_000.row[1] = l1;
    pOut->m_000.row[2] = l2;
    pOut->m_000.row[3] = pos1;
    pOut->m_080.row[0] = p0;
    pOut->m_080.row[1] = p1;
    pOut->m_080.row[2] = p2;
    pOut->m_080.row[3] = p3;
    for (uint32_t i = 0; i < 4; ++i)
        pOut->m_0c0.row[i] = ShadowFrustum_RowTimes(inv[i], p0, p1, p2, p3);

    // The same view relative to the render-frame camera's position (+0xd8 of sub_09b1f00()).
    __m128 origin = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    if (sub_09b1f00() && *(void* const*)(sub_09b1f00() + 0xd8)) {
        const Unk_RenderCamera* const pFrameCam = *(const Unk_RenderCamera* const*)(sub_09b1f00() + 0xd8);
        origin = _mm_blend_ps(UnkR_Load(pFrameCam->m_230), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    }
    const __m128 one = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    const __m128 rel = _mm_blend_ps(_mm_sub_ps(_mm_blend_ps(one, UnkR_Load(pOut->m_230), 7), origin), one, 8);
    __m128 inv2[4];
    ShadowFrustum_InvertRigid(pLight->row[0].m, pLight->row[1].m, pLight->row[2].m, rel, inv2);
    // +0x1c0..+0x1ff lies in Unk_RenderCamera::pad_100 [V 0xb9a2c0..0xb9a356].
    Unk_Vec4f* const pRelViewProj = (Unk_Vec4f*)((uint8_t*)pOut + 0x1c0);
    for (uint32_t i = 0; i < 4; ++i)
        UnkR_Store(pRelViewProj[i], ShadowFrustum_RowTimes(inv2[i], p0, p1, p2, p3));

    // Corners into the shadow clip space, in place.
    const __m128 m0 = pOut->m_0c0.row[0].m, m1 = pOut->m_0c0.row[1].m, m2 = pOut->m_0c0.row[2].m,
                 m3 = pOut->m_0c0.row[3].m;
    for (uint32_t i = 0; i < 8; ++i)
        UnkR_Store(pCorners[i], ShadowFrustum_XformPoint(UnkR_Load(pCorners[i]), m0, m1, m2, m3));

    if (g_1526120[0x69]) {
        sub_0c84610(2);
        sub_0c84640("NearDist : %6.2f, FarDist : %6.2f \n", (double)pOut->m_248, (double)pOut->m_24c);
    }
    pOut->m_274 = 1;
    return true;
}
