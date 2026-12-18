// t1ps4/src/game/player/cover-edge-spline.cpp (TU 477, 0x48fb30..0x4926a6, 20 functions).
// Path: assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/cover-edge-spline.cpp'
// (CreateSplinesFromCovers, MoveLocatorOnSpline, GetLocatorClosestToPoint, GetRotation).
// Reconstruction by o55-gply-2.
//
// What it is: a chain of cover edges (cover-edge.cpp) collected from a start edge by repeated
// cover queries around the chain ends (sub_0490390), then turned into one Catmull-Rom spline per
// edge and per pair of neighbouring edges (CreateSplinesFromCovers, m_coverWrapperList [N]).
// Queries: closest spline locator to a point, moving a locator along the chain by an arc length
// (MoveLocatorOnSpline [N], recursive over neighbouring wrappers, wrapping when the chain is
// closed), the arc distance between two locators, and relocation.
//
// Types: unk/game-cover.h (Unk_CoverEdgeSpline, Unk_CoverWrapper, Unk_SplineLocator); spline
// calls: unk/spline.h (catmull-rom.cpp, TU 769, not reconstructed).
//
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"      // sub_0c6e230, sub_0c6e5d0, sub_0cd19b0
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/game-object.h"   // NdLocatableObject
#include "unk/ndphys.h"        // sub_0924e50
#include "unk/process.h"       // sub_0a74940
#include "unk/spline.h"
#include "unk/game-cover.h"
#include "unk/player-cover-build.h"
#include <math.h>

#define COVER_EDGE_SPLINE_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/cover-edge-spline.cpp"

static const float kFltMax = 3.40282347e+38f;

// In-range pointer relocation (src/AGENTS.md idiom).
template <class T>
static inline void Unk_RelocPtr(T*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

static inline bool Unk_IsFinite(float f)
{
    union { float f; uint32_t u; } v;
    v.f = f;
    return (v.u & 0x7f800000) != 0x7f800000;
}

// @func 0x00490070
// UNRESOLVED: the Init call also passes r8 = "" (also stored as a stack argument) and r9d = 0,
// which FixedSizeHeap::Init (3 parameters, TU 1474) does not read; omitted here.
Unk_CoverEdgeSpline::Unk_CoverEdgeSpline()
{
    m_coverWrapperList.Alloc(0x10);
    m_edges.Alloc(8);
    field_70 = 0;
    field_74 = false;
    m_heap.Init(0x10, 0x378, 0x10);
}

// @func 0x004900f0
// No callers in the image.  Collects the chain backwards from `start` into a temporary list,
// copies it reversed into m_edges, then extends forwards.  The forward extension runs twice
// when the backward pass did not close the chain (once inside the temp-allocator scope while
// field_74 is still false, once after it); kept as in the image.
void Unk_CoverEdgeSpline::sub_04900f0(NdLocatableObject* pObj, const Unk_CoverEdge& start)
{
    m_edges.m_size = 0;
    m_coverWrapperList.m_size = 0;
    m_heap.sub_0c64c90();
    field_74 = false;
    if (!start.sub_050f110())
        return;

    field_70 = 0;
    {
        ScopedTempAllocator temp("", 0, "");
        Unk_CoverList<Unk_CoverEdge> back;
        back.Alloc(4);
        back.PushBack(start);
        bool closed = sub_0490390(pObj, &back, false, false);
        for (int32_t i = (int32_t)back.m_size - 1; i >= 0; i--)
            m_edges.PushBack(back.m_pData[i]);
        field_70 = m_edges.m_size - 1;
        if (closed)
            field_74 = true;
        else if (!field_74)
            field_74 = sub_0490390(pObj, &m_edges, true, false);
    }
    field_74 = sub_0490390(pObj, &m_edges, true, false);
    sub_04909c0();
}

// @func 0x00490370
void Unk_CoverEdgeSpline::sub_0490370()
{
    m_edges.m_size = 0;
    m_coverWrapperList.m_size = 0;
    m_heap.sub_0c64c90();
}

// @func 0x00490390
// Appends to *pList, while its last edge is valid and there is room, the best-scoring cover
// found within 2.0 of the last edge's start (forward) or end point; true when the best cover
// is the first edge of the list (the chain is closed).  pObj +0x1e08 is passed to the cover
// query (UNRESOLVED: what it is).  The debug branch only formats a label and evaluates the
// candidate's end points (the drawing calls are not in the image).
bool Unk_CoverEdgeSpline::sub_0490390(NdLocatableObject* pObj, Unk_CoverList<Unk_CoverEdge>* pList,
                                      bool forward, bool debug)
{
    bool closed = false;
    while (pList->m_pData[pList->m_size - 1].sub_050f110()) {
        if (pList->m_size >= pList->m_allocSize)
            break;
        const Unk_CoverEdge* pLast = &pList->m_pData[pList->m_size - 1];

        bool more;
        {
            ScopedTempAllocator temp("", 0, "");
            Unk_CoverList<Unk_CoverRef> covers;
            covers.Alloc(0x200);
            Unk_Vec4 p = forward ? pLast->sub_050f5f0() : pLast->sub_050f470();
            int32_t numCovers = (int32_t)sub_0924e50(&p, &covers.m_size,
                                                      *(void**)((uint8_t*)pObj + 0x1e08), 2.0f);
            Unk_CoverEdge best;
            if (numCovers <= 0) {
                more = false;
            } else {
                float bestScore = kFltMax;
                for (int32_t i = 0; i < numCovers; i++) {
                    Unk_CoverEdge edge(covers.m_pData[i]);
                    if (edge.sub_050f0d0(*pLast))
                        continue;
                    float f = pObj->vf_1a0();
                    Unk_Vec4 a, b;
                    if (forward) {
                        a = pLast->sub_050f5f0();
                        b = pLast->sub_050f470();
                    } else {
                        a = pLast->sub_050f470();
                        b = pLast->sub_050f5f0();
                    }
                    float score = sub_05104e0(&edge, &a, &b, pLast, debug, f);
                    if (debug) {
                        char label[0x20];   // UNRESOLVED: buffer size (stack slot 0x160..0x140)
                        label[0] = 'X';
                        label[1] = 0;
                        if (kFltMax > score)
                            sprintf(label, "%s: %f", label, (double)score);
                        edge.sub_050f5f0();
                        edge.sub_050f470();
                        edge.sub_050f470();
                    }
                    if (bestScore > score) {
                        bestScore = score;
                        best = edge;
                    }
                }
                if (kFltMax > bestScore) {
                    const Unk_CoverEdge& first = pList->m_pData[0];
                    if (first.m_ref.m_pCover == best.m_ref.m_pCover &&
                        first.m_ref.m_handle.ToBody() == best.m_ref.m_handle.ToBody()) {
                        closed = true;
                        more = false;
                    } else {
                        pList->PushBack(best);
                        more = true;
                    }
                } else {
                    more = false;
                }
            }
        }
        if (!more)
            break;
    }
    return closed;
}

// @func 0x004914b0
bool Unk_CoverEdgeSpline::sub_04914b0(const Unk_CoverRef& ref) const
{
    if (m_edges.m_size == 0)
        return false;
    // Q14: end written size-first; the original reloads the size before the data pointer.
    for (const Unk_CoverEdge* p = m_edges.m_pData; p != m_edges.m_size + m_edges.m_pData; p++) {
        if (p->m_ref.m_pCover == ref.m_pCover && p->m_ref.m_handle.ToBody() == ref.m_handle.ToBody())
            return true;
    }
    return false;
}

// @func 0x00491530
// Sum of the straight lengths (start to end) of the edges, accumulated as a splatted vector.
float Unk_CoverEdgeSpline::sub_0491530() const
{
    __m128 sum = _mm_setzero_ps();
    if (m_edges.m_size != 0) {
        for (const Unk_CoverEdge* p = m_edges.m_pData; p != m_edges.m_pData + m_edges.m_size; p++) {
            Unk_Vec4 a = p->sub_050f470();
            Unk_Vec4 b = p->sub_050f5f0();
            __m128 d = _mm_sub_ps(b.m, a.m);
            // Q14: swapped-pair add order of the dot product.
            sum = _mm_add_ps(sum, UnkV_SafeSqrt(UnkV_Dot3P(d, d)));
        }
    }
    return _mm_cvtss_f32(sum);
}

// @func 0x00491640
void Unk_CoverEdgeSpline::sub_0491640()
{
}

// @func 0x00491650
// Closest locator over the wrappers accepted by pFilter (all when NULL).  The result is left
// uninitialised when no wrapper is accepted (as in the image).
Unk_SplineLocator Unk_CoverEdgeSpline::sub_0491650(const Unk_Vec4& p, Unk_CoverPairFilter* pFilter) const
{
    Unk_SplineLocator result;
    if (m_coverWrapperList.m_size == 0)
        return result;
    __m128 best = _mm_set1_ps(kFltMax);
    for (const Unk_CoverWrapper* w = m_coverWrapperList.m_pData;
         w != m_coverWrapperList.m_pData + m_coverWrapperList.m_size; w++) {
        if (pFilter && !pFilter->vf_00(w->m_pEdge0, w->m_pEdge1))
            continue;
        Unk_SplineLocator loc = w->sub_0491890(p);
        __m128 d = _mm_sub_ps(p.m, loc.m_pos.m);
        __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
        if (UnkV_AllTrue(_mm_cmplt_ps(dist, best))) {
            result = loc;
            result.m_segmentIndex = (int32_t)(w - m_coverWrapperList.m_pData);
            best = dist;
        }
    }
    return result;
}

// @func 0x00491890
// GetLocatorClosestToPoint [N assert function name].  m_segmentIndex is not written.
Unk_SplineLocator Unk_CoverWrapper::sub_0491890(const Unk_Vec4& p) const
{
    Unk_SplineLocator result;
    bool single = m_pEdge0 == m_pEdge1;
    float arc = sub_07892e0(m_pSpline, &p, single ? -1 : 1, single ? -1 : 2);
    int32_t firstSegment = m_pEdge0 != m_pEdge1;
    Unk_CatmullRomParam param = sub_0787200(m_pSpline, &firstSegment, arc);
    Unk_Vec4 pos = sub_0786340(m_pSpline, param.m_segment, param.m_t);
    result.m_tt = sub_04924e0(arc);
    RECON_ASSERT(Unk_IsFinite(result.m_tt), "IsFinite(result.m_tt)", COVER_EDGE_SPLINE_FILE,
                 "GetLocatorClosestToPoint", 0x1e1);
    Unk_Vec4 rot = GetRotation(result.m_tt);
    result.m_pos = pos;
    result.m_rot = rot;
    return result;
}

// @func 0x00491b20
Unk_SplineLocator Unk_CoverEdgeSpline::MoveLocatorOnSpline(const Unk_SplineLocator& splineLocator,
                                                           float dist, Unk_CoverEdgeFilter* pFilter) const
{
    RECON_ASSERT(splineLocator.m_segmentIndex >= 0 &&
                     (uint32_t)splineLocator.m_segmentIndex < m_coverWrapperList.m_size,
                 "splineLocator.m_segmentIndex >= 0 && splineLocator.m_segmentIndex < m_coverWrapperList.Size()",
                 COVER_EDGE_SPLINE_FILE, "MoveLocatorOnSpline", 0x119);
    float remaining = dist;
    Unk_SplineLocator loc = splineLocator;
    Unk_SplineLocator moved =
        m_coverWrapperList.m_pData[(uint32_t)loc.m_segmentIndex].sub_0491d80(loc, dist, &remaining);
    loc = moved;

    if (_mm_cvtss_f32(UnkV_Abs(_mm_set_ss(remaining))) > 0.001f) {
        if (remaining > 0.0f) {
            int32_t next = moved.m_segmentIndex + 1;
            if (field_74)
                next = (uint32_t)next % m_coverWrapperList.m_size;
            if (next >= 0 && (uint32_t)next < m_coverWrapperList.m_size &&
                (!pFilter || pFilter->vf_00(m_coverWrapperList.m_pData[next].m_pEdge1))) {
                loc.m_segmentIndex = next;
                loc.m_tt = 0.0f;
                return MoveLocatorOnSpline(loc, remaining, pFilter);
            }
        } else if (0.0f > remaining) {
            int32_t prev;
            if (field_74) {
                int32_t size = (int32_t)m_coverWrapperList.m_size;
                prev = moved.m_segmentIndex - 1;
                while (prev < 0)
                    prev += size;
                prev = prev % size;
            } else {
                prev = moved.m_segmentIndex - 1;
            }
            if (prev >= 0 && (uint32_t)prev < m_coverWrapperList.m_size &&
                (!pFilter || pFilter->vf_00(m_coverWrapperList.m_pData[prev].m_pEdge0))) {
                loc.m_segmentIndex = prev;
                loc.m_tt = 1.0f;
                return MoveLocatorOnSpline(loc, remaining, pFilter);
            }
        }
    }
    return moved;
}

// @func 0x00491d80
// Moves loc by dist along this wrapper, clamped to its used arc range; *pRemaining receives
// the part of dist that did not fit.
Unk_SplineLocator Unk_CoverWrapper::sub_0491d80(const Unk_SplineLocator& loc, float dist,
                                                float* pRemaining) const
{
    float arc = sub_0492480(loc.m_tt);
    float target = arc + dist;
    float clamped;
    if (m_pEdge0 != m_pEdge1) {
        float lo = sub_0787470(m_pSpline, 1);
        float hi = sub_0787470(m_pSpline, 2);
        float t = (target > lo) ? target : lo;
        clamped = (t < hi) ? t : hi;
    } else {
        float total = sub_0785ea0(m_pSpline);
        float t = (target > 0.0f) ? target : 0.0f;
        clamped = (t < total) ? t : total;
    }
    *pRemaining = dist - (clamped - arc);

    Unk_SplineLocator result = loc;
    result.m_tt = sub_04924e0(clamped);
    int32_t firstSegment = m_pEdge0 != m_pEdge1;
    Unk_CatmullRomParam param = sub_0787200(m_pSpline, &firstSegment, clamped);
    Unk_Vec4 pos = sub_0786340(m_pSpline, param.m_segment, param.m_t);
    Unk_Vec4 rot = GetRotation(result.m_tt);
    result.m_pos = pos;
    result.m_rot = rot;
    return result;
}

// @func 0x00492100
// UNRESOLVED (original bug?): the index is accepted up to and including the list size.
void Unk_CoverEdgeSpline::sub_0492100(const Unk_SplineLocator& loc, const Unk_CoverEdge** ppEdge0,
                                      const Unk_CoverEdge** ppEdge1) const
{
    *ppEdge1 = NULL;
    *ppEdge0 = NULL;
    int32_t i = loc.m_segmentIndex;
    if (i >= 0 && (uint32_t)i <= m_coverWrapperList.m_size) {
        // Q14: Fetch the wrapper once for both output edges.
        const auto& entry = m_coverWrapperList.m_pData[(uint32_t)i];
        *ppEdge0 = entry.m_pEdge0;
        *ppEdge1 = entry.m_pEdge1;
    }
}

// @func 0x00492140
void Unk_CoverEdgeSpline::sub_0492140(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    for (Unk_CoverWrapper* w = m_coverWrapperList.m_pData;
         w != m_coverWrapperList.m_pData + m_coverWrapperList.m_size; w++)
        w->sub_0492230(delta, lo, hi);
    Unk_RelocPtr(m_coverWrapperList.m_pData, delta, lo, hi);
    sub_0a74940((Unk_PtrPair_1210*)&m_heap, delta, lo, hi);
    Unk_RelocPtr(m_edges.m_pData, delta, lo, hi);
}

// @func 0x00492230
void Unk_CoverWrapper::sub_0492230(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    sub_078b9e0(&m_pSpline, delta, lo, hi);
    Unk_RelocPtr(m_pEdge0, delta, lo, hi);
    Unk_RelocPtr(m_pEdge1, delta, lo, hi);
}

// @func 0x00492290
// Arc length from one locator to the other along the wrappers.  UNRESOLVED (original bug?):
// after the swap the walk starts at the locator with the higher segment index and runs while
// below the lower one, so the loop body never runs for locators on different wrappers.
float Unk_CoverEdgeSpline::sub_0492290(const Unk_SplineLocator& a, const Unk_SplineLocator& b) const
{
    const Unk_SplineLocator* pFrom = &b;
    const Unk_SplineLocator* pTo = &a;
    if (a.m_segmentIndex > b.m_segmentIndex) {
        pFrom = &a;
        pTo = &b;
    }
    float sum = 0.0f;
    float tt = pFrom->m_tt;
    int32_t i = pFrom->m_segmentIndex;
    for (; i < pTo->m_segmentIndex; i++) {
        const Unk_CoverWrapper& w = m_coverWrapperList.m_pData[(uint32_t)i];
        sum += w.sub_0492480(1.0f) - w.sub_0492480(tt);
        tt = 0.0f;
    }
    const Unk_CoverWrapper& w = m_coverWrapperList.m_pData[(uint32_t)i];
    return (w.sub_0492480(pTo->m_tt) - w.sub_0492480(tt)) + sum;
}

// @func 0x00492480
float Unk_CoverWrapper::sub_0492480(float tt) const
{
    if (m_pEdge0 != m_pEdge1) {
        float a = sub_0785ff0(m_pSpline, 1) * tt;
        return sub_0785ff0(m_pSpline, 0) + a;
    }
    return sub_0785ea0(m_pSpline) * tt;
}

// @func 0x004924e0
float Unk_CoverWrapper::sub_04924e0(float arc) const
{
    if (m_pEdge0 != m_pEdge1) {
        float x = arc - sub_0785ff0(m_pSpline, 0);
        return x / sub_0785ff0(m_pSpline, 1);
    }
    if (sub_0785ea0(m_pSpline) > 0.0f)
        return arc / sub_0785ea0(m_pSpline);
    return 0.0f;
}

// @func 0x00492550
// Rotation at tt: the quaternions facing the reversed start and end normals (up (0,1,0,0)),
// blended by sub_0cd19b0 and renormalised.
Unk_Vec4 Unk_CoverWrapper::GetRotation(float tt) const
{
    Unk_Vec4 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    Unk_Vec4 d0 = _mm_sub_ps(_mm_setzero_ps(), field_10.m);
    Unk_Vec4 q0 = sub_0c6e230(d0, up, true);
    Unk_Vec4 d1 = _mm_sub_ps(_mm_setzero_ps(), field_20.m);
    Unk_Vec4 q1 = sub_0c6e230(d1, up, true);
    Unk_Vec4 t = _mm_set1_ps(tt);
    __m128 q = sub_0cd19b0(q0, q1, t).m;
    Unk_Vec4 result = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
    RECON_ASSERT(sub_0c6e5d0(result), "IsNormal(result)", COVER_EDGE_SPLINE_FILE, "GetRotation", 0x202);
    return result;
}

// @func 0x0048fb30
Unk_ProcCoverJoint sub_048fb30(const Unk_CoverEdge* a, const Unk_CoverEdge* b, bool flip)
{
    auto inset = [](const Unk_CoverEdge* e) {
        __m128 end = e->sub_050f470().m;
        return CoverInset(e->sub_050f5f0().m - end, .45f);
    };
    auto endpoints = [flip](const Unk_CoverEdge* e, __m128& p, __m128& q) {
        p = flip ? e->sub_050f5f0().m : e->sub_050f470().m;
        q = flip ? e->sub_050f470().m : e->sub_050f5f0().m;
        p += e->sub_050f770().m * _mm_set1_ps(.4f);
        q += e->sub_050f770().m * _mm_set1_ps(.4f);
    };
    __m128 pa, qa, pb, qb;
    endpoints(a, pa, qa);
    float lenA = inset(a);
    endpoints(b, pb, qb);
    float lenB = inset(b);
    __m128 na = a->sub_050f770().m;
    __m128 nb = b->sub_050f770().m;
    float c = UnkV_Dot3(na, nb)[0];
    c = c <= 1 ? (c > -1 ? c : -1) : 1;
    float angle = acosf(c) * 57.2957802f;
    na = a->sub_050f770().m;
    nb = b->sub_050f770().m;
    if (na[2] * nb[0] - na[0] * nb[2] < 0) angle = 360 - angle;
    float scale;
    if (angle < 90) {
        scale = .85f * (angle > 0 ? angle / 90 : 0);
    } else {
        float t = (angle - 90) / 180;
        t = t < 1 ? t : 1;
        scale = (1 - t) * .85f - t * .45f;
    }
    __m128 da = CoverStep(qa - pa, lenA);
    __m128 db = CoverStep(pb - qb, lenB);
    __m128 weight = _mm_set1_ps(scale);
    Unk_ProcCoverJoint joint = {{pa + da, pa + da * weight, qb + db * weight, qb + db}};
    return joint;
}

// @func 0x004909c0
void Unk_CoverEdgeSpline::sub_04909c0()
{
    auto ends = [](const Unk_CoverEdge* e, const Unk_Vec4* first, const Unk_Vec4* last,
                   Unk_CoverList<Unk_Vec4>& points) {
        __m128 end = e->sub_050f470().m;
        float len = CoverInset(e->sub_050f5f0().m - end, .45f);
        __m128 start = e->sub_050f5f0().m;
        __m128 step = CoverStep(start - e->sub_050f470().m, len);
        if (first) points.PushBack(*first);
        else {
            __m128 p = e->sub_050f470().m + step;
            points.PushBack(p + e->sub_050f770().m * _mm_set1_ps(.4f));
        }
        if (last) points.PushBack(*last);
        else {
            __m128 p = e->sub_050f5f0().m - step;
            points.PushBack(p + e->sub_050f770().m * _mm_set1_ps(.4f));
        }
    };
    BuildCoverChain(m_heap, m_edges, m_coverWrapperList, field_74, sub_048fb30, ends,
        [](const Unk_CoverEdge* e) { return e->sub_050f770(); }, COVER_EDGE_SPLINE_FILE, 366);
}
