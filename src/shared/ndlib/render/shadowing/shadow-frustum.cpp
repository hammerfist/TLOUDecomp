// shared/src/ndlib/render/shadowing/shadow-frustum.cpp (TU 1344, 0xb96650..0xb9a6b8,
// 19 functions; 14 reconstructed here).  Reconstruction by o55-rnd-2.  Path from the assert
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
// Not reconstructed in this batch (claims released, too large for a faithful pass now):
// CutTriangleListByClipPlane (0xb96830, 3838 bytes), sub_0b98590 (1210), sub_0b98b60 (1100,
// declared above in unk/render.h for view-frustum.cpp), sub_0b98fb0 (2211), sub_0b99860 (3672).
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/render.h"

// @func 0x00b96650 sym=_ZL11sub_0b96650PcmPKcz
// @func 0x00b96710 sym=_ZL11sub_0b96710PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b96650, sub_0b96710)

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
    if (n != 0 && pList[n - 1] == value)
        return;
    if (n < capacity) {
        *pCount = n + 1;
        pList[n] = value;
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
    __m128 mask;
    if (pCam->m_270) {
        const __m128 dir = _mm_blend_ps(UnkR_Load(pCam->m_220), _mm_setzero_ps(), 8);
        mask = _mm_cmple_ps(_mm_set1_ps(-0.01f), UnkV_Dot3(dir, plane.Get()));
    } else {
        const __m128 pos  = _mm_blend_ps(UnkR_Load(pCam->m_230), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
        const __m128 dist = _mm_add_ps(UnkV_Splat3(plane.Get()), UnkV_Dot3(plane.Get(), pos));
        mask = _mm_cmple_ps(dist, _mm_set1_ps(0.01f));
    }
    return UnkV_AllTrue(mask);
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
