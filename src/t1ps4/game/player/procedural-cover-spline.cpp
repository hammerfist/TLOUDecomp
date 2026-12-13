// t1ps4/src/game/player/procedural-cover-spline.cpp (TU 509, 0x4e11d0..0x4e3c0e, 20 functions).
// Path: assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/procedural-cover-spline.cpp'
// (CreateSplinesFromCovers, MoveLocatorOnSpline, GetLocatorClosestToPoint, GetRotation,
// GatherLinkedCovers).
// Reconstruction by o55-gply-11.
//
// What it is: the counterpart of cover-edge-spline.cpp (TU 477) for cover records of type
// Unk_CoverApRef (cover-ap-tracker.cpp).  From a list of records it takes the one closest to the
// object, links neighbouring records backwards and forwards (GatherLinkedCovers [N]: facing within
// dot -0.174 and end points closer than 0.2), stores the chain pushed out by half the normal in
// m_covers, and turns it into one Catmull-Rom spline per record and per pair of neighbours
// (CreateSplinesFromCovers [N]).  The queries (closest locator, MoveLocatorOnSpline, relocation)
// are the same code as in TU 477; 0x4e1680, 0x4e2a00, 0x4e34a0, 0x4e34e0, 0x4e35d0, 0x4e3630 and
// 0x4e3800 are byte-identical to their TU 477 twins.
//
// Types: unk/game-cover.h (Unk_ProcCoverSpline, Unk_ProcCoverWrapper); records: unk/game-player.h;
// spline calls: unk/spline.h (catmull-rom.cpp, TU 769, not reconstructed).
//
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"      // sub_0c6e230, sub_0c6e5d0, sub_0cd19b0
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/game-object.h"   // NdLocatableObject
#include "unk/bound-frame.h"   // BoundFrame::GetLocatorWs
#include "unk/process.h"       // sub_0a74940
#include "unk/particle-ngen.h" // sub_0007af0
#include "unk/spline.h"
#include "unk/game-player.h"   // Unk_CoverApRef
#include "unk/game-cover.h"
#include "unk/player-cover-build.h"

#define PROC_COVER_SPLINE_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/procedural-cover-spline.cpp"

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

// ListArray constructor of the temporary lists in 0x4e16a0: no storage for a zero capacity; the
// byte count is computed as a 32-bit int (shl eax,3; cdqe; signed new[] clamp) [V 0x4e17cf].
template <class T>
static inline void Unk_ListInit(Unk_CoverList<T>* pList, uint32_t n)
{
    pList->m_size = 0;
    pList->m_allocSize = n;
    pList->m_pData = NULL;
    if (n)
        pList->m_pData = (T*)new uint8_t[(int32_t)(n * sizeof(T))];
}

// @func 0x004e11d0
// No callers (CreateSplinesFromCovers inlines it).  Four control points joining record a to
// record b: from a's start (b's end when flip is clear, the other end points when set) a step of
// min(0.6, half the record length) along the record, scaled by a factor that falls from 0.875 to
// -0.6 as the signed angle between the two normals goes from 90 to 270 degrees.  Both end points
// are first offset by normal * 0 (kept as in the image).  The angle is then formatted into a
// local label that nothing reads.
Unk_ProcCoverJoint sub_04e11d0(const Unk_CoverApRef* pA, const Unk_CoverApRef* pB, bool flip)
{
    Unk_ProcCoverJoint result;
    __m128 a0 = pA->field_00.m;
    __m128 a1 = pA->field_10.m;
    __m128 na = pA->field_30.m;
    __m128 pa, qa;
    if (flip) {
        pa = a1;
        qa = a0;
    } else {
        pa = a0;
        qa = a1;
    }
    __m128 da = _mm_sub_ps(a1, a0);
    __m128 offA = _mm_mul_ps(na, _mm_setzero_ps());
    pa = _mm_sub_ps(pa, offA);
    qa = _mm_sub_ps(qa, offA);
    float lenA = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(da, da))) * 0.5f;
    lenA = (0.6f < lenA) ? 0.6f : lenA;

    __m128 b0 = pB->field_00.m;
    __m128 b1 = pB->field_10.m;
    __m128 nb = pB->field_30.m;
    __m128 pb, qb;
    if (flip) {
        pb = b1;
        qb = b0;
    } else {
        pb = b0;
        qb = b1;
    }
    __m128 db = _mm_sub_ps(b1, b0);
    __m128 offB = _mm_mul_ps(nb, _mm_setzero_ps());
    pb = _mm_sub_ps(pb, offB);
    qb = _mm_sub_ps(qb, offB);
    float lenB = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(db, db))) * 0.5f;
    lenB = (0.6f < lenB) ? 0.6f : lenB;

    float c = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(nb, na)));
    c = (c <= 1.0f) ? ((c > -1.0f) ? c : -1.0f) : 1.0f;
    float angle = acosf(c) * 57.2957802f;
    // y of cross(na, nb)
    __m128 cr = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(nb, 9), na), _mm_mul_ps(nb, _mm_permute_ps(na, 9)));
    float cy = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(cr), 1)));
    float signedAngle = (0.0f < cy) ? 360.0f - angle : angle;

    float t = (signedAngle + -90.0f) / 180.0f;
    t = (t > 0.0f) ? t : 0.0f;
    t = (t < 1.0f) ? t : 1.0f;
    float s = (1.0f - t) * 0.875f - t * 0.6f;
    s = (s > -0.6f) ? s : -0.6f;
    s = (s < 0.875f) ? s : 0.875f;
    __m128 vs = _mm_set1_ps(s);

    __m128 dirA = _mm_sub_ps(qa, pa);
    dirA = _mm_mul_ps(UnkV_NormalizeOr(dirA, UnkV_Dot3(dirA, dirA), _mm_setzero_ps()), _mm_set1_ps(lenA));
    result.m_p[0] = _mm_add_ps(pa, dirA);
    result.m_p[1] = _mm_add_ps(pa, _mm_mul_ps(dirA, vs));

    __m128 dirB = _mm_sub_ps(pb, qb);
    dirB = _mm_mul_ps(UnkV_NormalizeOr(dirB, UnkV_Dot3(dirB, dirB), _mm_setzero_ps()), _mm_set1_ps(lenB));
    result.m_p[2] = _mm_add_ps(qb, _mm_mul_ps(dirB, vs));
    result.m_p[3] = _mm_add_ps(qb, dirB);

    char label[0x40];   // UNRESOLVED: buffer size (stack slot rbp-0x48 up to the saved rbx)
    sub_0007af0(label, "Angle: %.2f", (double)signedAngle);
    return result;
}

// @func 0x004e1580
// UNRESOLVED: the Init call also passes r8 = "" (also stored as a stack argument) and r9d = 0,
// which FixedSizeHeap::Init (3 parameters, TU 1474) does not read; omitted here (as in TU 477).
Unk_ProcCoverSpline::Unk_ProcCoverSpline()
{
    m_coverWrapperList.Alloc(0x10);
    m_covers.Alloc(8);
    field_70 = 0;
    field_74 = false;
    m_heap.Init(0x10, 0x378, 0x10);
}

// @func 0x004e1600
// Rebuilds the chain from the records of pCovers around pObj's world position.
void Unk_ProcCoverSpline::sub_04e1600(NdLocatableObject* pObj, const Unk_CoverList<Unk_CoverApRef>* pCovers)
{
    m_covers.m_size = 0;
    m_coverWrapperList.m_size = 0;
    m_heap.sub_0c64c90();
    field_74 = false;
    field_70 = 0;
    Locator loc = pObj->m_boundFrame.GetLocatorWs();
    Unk_Vec4 pos = loc.m_pos;
    sub_04e16a0(pCovers, pos);
    sub_04e1b30();
}

// @func 0x004e1680
void Unk_ProcCoverSpline::sub_04e1680()
{
    m_covers.m_size = 0;
    m_coverWrapperList.m_size = 0;
    m_heap.sub_0c64c90();
}

// @func 0x004e16a0
// Starts at the record whose +0x20 point is closest to pos, gathers backwards into a temporary
// list of half the capacity, copies it reversed, extends forwards unless the chain closed, then
// stores each record pushed out by half its normal (Unk_CoverApRef constructor, no process).
void Unk_ProcCoverSpline::sub_04e16a0(const Unk_CoverList<Unk_CoverApRef>* pCovers, const Unk_Vec4& pos)
{
    ScopedTempAllocator temp("", 0, "");
    uint32_t capacity = m_covers.m_allocSize;
    const Unk_CoverApRef* pEnd = pCovers->m_pData + pCovers->m_size;
    const Unk_CoverApRef* pStart = pEnd;
    __m128 best = _mm_set1_ps(kFltMax);
    for (const Unk_CoverApRef* p = pCovers->m_pData; p != pEnd; p++) {
        __m128 d = _mm_sub_ps(p->field_20.m, pos.m);
        __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
        if (UnkV_AllTrue(_mm_cmplt_ps(dist, best))) {
            pStart = p;
            best = dist;
        }
    }
    if (pStart == pEnd)
        return;

    Unk_CoverList<const Unk_CoverApRef*> back;
    Unk_ListInit(&back, capacity >> 1);
    Unk_CoverList<const Unk_CoverApRef*> chain;
    Unk_ListInit(&chain, capacity);
    back.PushBack(pStart);
    field_74 = GatherLinkedCovers(&back, pCovers, false);
    for (int32_t i = (int32_t)back.m_size - 1; i >= 0; i--)
        chain.PushBack(back.m_pData[(uint32_t)i]);
    field_70 = chain.m_size - 1;
    if (!field_74)
        field_74 = GatherLinkedCovers(&chain, pCovers, true);

    for (const Unk_CoverApRef** pp = chain.m_pData; pp != chain.m_pData + chain.m_size; pp++) {
        const Unk_CoverApRef* c = *pp;
        __m128 off = _mm_mul_ps(c->field_30.m, _mm_set1_ps(0.5f));
        Unk_Vec4 p0 = _mm_add_ps(off, c->field_00.m);
        Unk_Vec4 p1 = _mm_add_ps(off, c->field_10.m);
        Unk_Vec4 n = c->field_30;
        Unk_CoverApRef ref(p0, p1, n, pos, NULL);
        m_covers.PushBack(ref);
    }
}

// @func 0x004e2930
// Sum of the straight lengths (+0x00 to +0x10) of the stored records, as a splatted vector.
float Unk_ProcCoverSpline::sub_04e2930() const
{
    __m128 sum = _mm_setzero_ps();
    if (m_covers.m_size != 0) {
        for (const Unk_CoverApRef* p = m_covers.m_pData; p != m_covers.m_pData + m_covers.m_size; p++) {
            __m128 d = _mm_sub_ps(p->field_10.m, p->field_00.m);
            sum = _mm_add_ps(sum, UnkV_SafeSqrt(UnkV_Dot3(d, d)));
        }
    }
    return _mm_cvtss_f32(sum);
}

// @func 0x004e29e0
void Unk_ProcCoverSpline::sub_04e29e0()
{
}

// @func 0x004e29f0
// INFERRED: return type (the body is `xor eax, eax`).
bool Unk_ProcCoverSpline::sub_04e29f0()
{
    return false;
}

// @func 0x004e2a00
// Closest locator over the wrappers accepted by pFilter (all when NULL).  The result is left
// uninitialised when no wrapper is accepted (as in the image).
Unk_SplineLocator Unk_ProcCoverSpline::sub_04e2a00(const Unk_Vec4& p, Unk_ProcCoverPairFilter* pFilter) const
{
    Unk_SplineLocator result;
    if (m_coverWrapperList.m_size == 0)
        return result;
    __m128 best = _mm_set1_ps(kFltMax);
    for (const Unk_ProcCoverWrapper* w = m_coverWrapperList.m_pData;
         w != m_coverWrapperList.m_pData + m_coverWrapperList.m_size; w++) {
        if (pFilter && !pFilter->vf_00(w->m_pEdge0, w->m_pEdge1))
            continue;
        Unk_SplineLocator loc = w->sub_04e2c40(p);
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

// @func 0x004e2c40
// GetLocatorClosestToPoint [N assert function name].  m_segmentIndex is not written.
Unk_SplineLocator Unk_ProcCoverWrapper::sub_04e2c40(const Unk_Vec4& p) const
{
    Unk_SplineLocator result;
    bool single = m_pEdge0 == m_pEdge1;
    float arc = sub_07892e0(m_pSpline, &p, single ? -1 : 1, single ? -1 : 2);
    int32_t firstSegment = m_pEdge0 != m_pEdge1;
    Unk_CatmullRomParam param = sub_0787200(m_pSpline, &firstSegment, arc);
    Unk_Vec4 pos = sub_0786340(m_pSpline, param.m_segment, param.m_t);
    result.m_tt = sub_04e3630(arc);
    RECON_ASSERT(Unk_IsFinite(result.m_tt), "IsFinite(result.m_tt)", PROC_COVER_SPLINE_FILE,
                 "GetLocatorClosestToPoint", 0x186);
    Unk_Vec4 rot = GetRotation(result.m_tt);
    result.m_pos = pos;
    result.m_rot = rot;
    return result;
}

// @func 0x004e2ed0
// Unlike TU 477, a closed chain steps back with an unsigned modulo (segment 0 goes to
// 0xffffffff % size, not to the last wrapper); kept as in the image.
Unk_SplineLocator Unk_ProcCoverSpline::MoveLocatorOnSpline(const Unk_SplineLocator& splineLocator,
                                                           float dist, Unk_ProcCoverFilter* pFilter) const
{
    RECON_ASSERT(splineLocator.m_segmentIndex >= 0 &&
                     (uint32_t)splineLocator.m_segmentIndex < m_coverWrapperList.m_size,
                 "splineLocator.m_segmentIndex >= 0 && splineLocator.m_segmentIndex < m_coverWrapperList.Size()",
                 PROC_COVER_SPLINE_FILE, "MoveLocatorOnSpline", 0xea);
    float remaining = dist;
    Unk_SplineLocator loc = splineLocator;
    Unk_SplineLocator moved =
        m_coverWrapperList.m_pData[(uint32_t)loc.m_segmentIndex].sub_04e3120(loc, dist, &remaining);
    loc = moved;

    if (_mm_cvtss_f32(UnkV_Abs(_mm_set_ss(remaining))) > 0.001f) {
        if (remaining > 0.0f) {
            int32_t next = moved.m_segmentIndex + 1;
            if (field_74)
                next = (uint32_t)next % m_coverWrapperList.m_size;
            if (next >= 0 && (uint32_t)next < m_coverWrapperList.m_size &&
                (!pFilter || pFilter->vf_00(m_coverWrapperList.m_pData[(uint32_t)next].m_pEdge1))) {
                loc.m_segmentIndex = next;
                loc.m_tt = 0.0f;
                return MoveLocatorOnSpline(loc, remaining, pFilter);
            }
        } else if (0.0f > remaining) {
            int32_t prev = moved.m_segmentIndex - 1;
            if (field_74)
                prev = (uint32_t)prev % m_coverWrapperList.m_size;
            if (prev >= 0 && (uint32_t)prev < m_coverWrapperList.m_size &&
                (!pFilter || pFilter->vf_00(m_coverWrapperList.m_pData[(uint32_t)prev].m_pEdge0))) {
                loc.m_segmentIndex = prev;
                loc.m_tt = 1.0f;
                return MoveLocatorOnSpline(loc, remaining, pFilter);
            }
        }
    }
    return moved;
}

// @func 0x004e3120
// Moves loc by dist along this wrapper, clamped to its used arc range; *pRemaining receives
// the part of dist that did not fit.
Unk_SplineLocator Unk_ProcCoverWrapper::sub_04e3120(const Unk_SplineLocator& loc, float dist,
                                                    float* pRemaining) const
{
    float arc = sub_04e3800(loc.m_tt);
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
    result.m_tt = sub_04e3630(clamped);
    int32_t firstSegment = m_pEdge0 != m_pEdge1;
    Unk_CatmullRomParam param = sub_0787200(m_pSpline, &firstSegment, clamped);
    Unk_Vec4 pos = sub_0786340(m_pSpline, param.m_segment, param.m_t);
    Unk_Vec4 rot = GetRotation(result.m_tt);
    result.m_pos = pos;
    result.m_rot = rot;
    return result;
}

// @func 0x004e34a0
// UNRESOLVED (original bug?): the index is accepted up to and including the list size (as in
// TU 477).
void Unk_ProcCoverSpline::sub_04e34a0(const Unk_SplineLocator& loc, const Unk_CoverApRef** pp0,
                                      const Unk_CoverApRef** pp1) const
{
    *pp1 = NULL;
    *pp0 = NULL;
    int32_t i = loc.m_segmentIndex;
    if (i >= 0 && (uint32_t)i <= m_coverWrapperList.m_size) {
        const Unk_ProcCoverWrapper& w = m_coverWrapperList.m_pData[(uint32_t)i];
        *pp0 = w.m_pEdge0;
        *pp1 = w.m_pEdge1;
    }
}

// @func 0x004e34e0
void Unk_ProcCoverSpline::sub_04e34e0(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    for (Unk_ProcCoverWrapper* w = m_coverWrapperList.m_pData;
         w != m_coverWrapperList.m_pData + m_coverWrapperList.m_size; w++)
        w->sub_04e35d0(delta, lo, hi);
    Unk_RelocPtr(m_coverWrapperList.m_pData, delta, lo, hi);
    sub_0a74940((Unk_PtrPair_1210*)&m_heap, delta, lo, hi);
    Unk_RelocPtr(m_covers.m_pData, delta, lo, hi);
}

// @func 0x004e35d0
void Unk_ProcCoverWrapper::sub_04e35d0(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    sub_078b9e0(&m_pSpline, delta, lo, hi);
    Unk_RelocPtr(m_pEdge0, delta, lo, hi);
    Unk_RelocPtr(m_pEdge1, delta, lo, hi);
}

// @func 0x004e3630
float Unk_ProcCoverWrapper::sub_04e3630(float arc) const
{
    if (m_pEdge0 != m_pEdge1) {
        float x = arc - sub_0785ff0(m_pSpline, 0);
        return x / sub_0785ff0(m_pSpline, 1);
    }
    if (sub_0785ea0(m_pSpline) > 0.0f)
        return arc / sub_0785ea0(m_pSpline);
    return 0.0f;
}

// @func 0x004e36a0
// Rotation at tt: the quaternions facing the reversed start and end normals (up (0,1,0,0)),
// blended by sub_0cd19b0 and renormalised.
Unk_Vec4 Unk_ProcCoverWrapper::GetRotation(float tt) const
{
    Unk_Vec4 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    Unk_Vec4 d0 = _mm_sub_ps(_mm_setzero_ps(), field_10.m);
    Unk_Vec4 q0 = sub_0c6e230(d0, up, true);
    Unk_Vec4 d1 = _mm_sub_ps(_mm_setzero_ps(), field_20.m);
    Unk_Vec4 q1 = sub_0c6e230(d1, up, true);
    Unk_Vec4 t = _mm_set1_ps(tt);
    __m128 q = sub_0cd19b0(q0, q1, t).m;
    Unk_Vec4 result = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
    RECON_ASSERT(sub_0c6e5d0(result), "IsNormal(result)", PROC_COVER_SPLINE_FILE, "GetRotation", 0x1a7);
    return result;
}

// @func 0x004e3800
float Unk_ProcCoverWrapper::sub_04e3800(float tt) const
{
    if (m_pEdge0 != m_pEdge1) {
        float a = sub_0785ff0(m_pSpline, 1) * tt;
        return sub_0785ff0(m_pSpline, 0) + a;
    }
    return sub_0785ea0(m_pSpline) * tt;
}

// @func 0x004e3860
// GatherLinkedCovers [N assert].  Extends *pLinked from its last record until it is full: the
// closest other record of pCovers whose normal is within dot -0.174 of the last one's and whose
// near end point (start when forward, end otherwise) lies within 0.2 of the last record's far
// end.  Returns true when that record is already in the list (the chain closes), false when no
// record qualifies or the list is full.
bool Unk_ProcCoverSpline::GatherLinkedCovers(Unk_CoverList<const Unk_CoverApRef*>* pLinked,
                                             const Unk_CoverList<Unk_CoverApRef>* pCovers, bool forward)
{
    RECON_ASSERT(pLinked->m_size != 0, "!linkedCovers.IsEmpty()", PROC_COVER_SPLINE_FILE,
                 "GatherLinkedCovers", 0x1d3);
    while (pLinked->m_size != pLinked->m_allocSize) {
        const Unk_CoverApRef* pLast = pLinked->m_pData[pLinked->m_size - 1];
        const Unk_CoverApRef* pEnd = pCovers->m_pData + pCovers->m_size;
        const Unk_CoverApRef* pBest = pEnd;
        __m128 best = _mm_set1_ps(kFltMax);
        for (const Unk_CoverApRef* p = pCovers->m_pData; p != pEnd; p++) {
            if (p == pLast)
                continue;
            if (!UnkV_AllTrue(_mm_cmple_ps(_mm_set1_ps(-0.174f), UnkV_Dot3(pLast->field_30.m, p->field_30.m))))
                continue;
            __m128 d = forward ? _mm_sub_ps(p->field_00.m, pLast->field_10.m)
                               : _mm_sub_ps(p->field_10.m, pLast->field_00.m);
            __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
            if (0.2f > _mm_cvtss_f32(dist) && UnkV_AllTrue(_mm_cmplt_ps(dist, best))) {
                pBest = p;
                best = dist;
            }
        }
        if (pBest == pEnd)
            break;
        for (const Unk_CoverApRef** pp = pLinked->m_pData; pp != pLinked->m_pData + pLinked->m_size; pp++) {
            if (*pp == pBest)
                return true;
        }
        pLinked->PushBack(pBest);
    }
    return false;
}

// @func 0x004e1b30
void Unk_ProcCoverSpline::sub_04e1b30()
{
    auto ends = [](const Unk_CoverApRef* e, const Unk_Vec4* first, const Unk_Vec4* last,
                   Unk_CoverList<Unk_Vec4>& points) {
        __m128 span = e->field_10.m - e->field_00.m;
        __m128 step = CoverStep(span, CoverInset(span, .6f));
        points.PushBack(first ? first->m : e->field_00.m + step);
        points.PushBack(last ? last->m : e->field_10.m - step);
    };
    BuildCoverChain(m_heap, m_covers, m_coverWrapperList, field_74, sub_04e11d0, ends,
        [](const Unk_CoverApRef* e) { return e->field_30; }, PROC_COVER_SPLINE_FILE, 319);
}
