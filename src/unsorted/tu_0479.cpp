// Reconstruction of TU 479 (0x494ee0..0x49776b, 14 functions) by play-10.
// No source-path string of its own (the only file string is the inlined corelib list-array.h
// PushBack assert); the TU lies between player/player-script.cpp (TU 478) and
// player/commonactions.cpp (TU 480).  Module: game/player.
//
// Searches over feature edges for the player's edge moves: walking the linked neighbours of an
// edge, keeping a grab point 0.1 away from the end of a chain of edges, picking the best edge out
// of a hit list and placing a frame on it, and filtering hit lists by a capsule.  All names are
// placeholders; roles are INFERRED.  Declarations: unk/game-player.h (section play-10),
// unk/player-jumps.h (sub_0495670, sub_0496b10).
//
// g_15f5110 +0x110 (u32) selects how an edge's direction and rotation are derived: 0 wall normal
// and sub_06ec2c0, 1 sub_06eba50 / sub_06ebae0, 2 ("spider mode" [N GetGrabQuaternionSpiderMode])
// sub_06ebf20 / GetGrabQuaternionSpiderMode.
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/feature.h"
#include "unk/ndphys.h"
#include "unk/corelib-math.h"
#include "unk/msg.h"             // ScopedTempAllocator
#include "unk/game-player.h"
#include "unk/player-jumps.h"

#define LIST_ARRAY_H "../../shared/src\\corelib/containers/list-array.h"
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

typedef Unk_FeatureList<Unk_FeatureEdgeHit> Unk_EdgeHitList;

inline void* operator new(size_t, void* p) noexcept { return p; }

// The original calls 0x6eba20 (declared as the constructor) on existing references to assign them.
static inline void Unk_SetEdge(Unk_FeatureEdgeRef* pRef, const RigidBodyHandle& handle, const Unk_FeatureEdge* pEdge)
{
    new (pRef) Unk_FeatureEdgeRef(handle.ToBody(), pEdge);
}

static inline Unk_Vec4 Unk_Up()    { return Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)); }
static inline Unk_Vec4 Unk_Cos45() { return Unk_Vec4(_mm_set1_ps(0.707f)); }
static inline bool Unk_AllLess(__m128 a, __m128 b) { return UnkV_AllTrue(_mm_cmplt_ps(a, b)); }
static inline float Unk_Len3(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v))); }

static inline Unk_FeatureSeg Unk_MakeSeg(__m128 a, __m128 b)
{
    Unk_FeatureSeg s;
    float* p = (float*)&s;
    _mm_storel_pi((__m64*)p, a);
    _mm_store_ss(p + 2, _mm_movehl_ps(a, a));
    _mm_storel_pi((__m64*)(p + 3), b);
    _mm_store_ss(p + 5, _mm_movehl_ps(b, b));
    return s;
}

// Negated Z axis of a rotation quaternion, as inlined.
static inline __m128 Unk_MinusAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    return _mm_sub_ps(_mm_setzero_ps(), v);
}

// The edge linked to `edge` on `side` (0: field_38, 1: field_3a) when its sub_06ecd90 test
// against the up direction holds, else no edge.  Inlined twice below; name INFERRED.
static inline Unk_FeatureEdgeRef Unk_LinkedEdge(const Unk_FeatureEdgeRef& edge, uint32_t side)
{
    const RigidBody* pBody = edge.m_handle.ToBody();
    const Unk_FeatureEdge* pSrc = edge.m_pSrcEdge;
    const int64_t link = (&pSrc->field_38)[side];
    const Unk_FeatureEdge* pLinked = NULL;
    if (link != 0xffff)
        pLinked = pSrc + (link - pSrc->field_3e);
    const Unk_FeatureEdgeRef linked(pBody, pLinked);
    if (linked.sub_06ecd90(Unk_Up(), Unk_Cos45()))
        return linked;
    return Unk_FeatureEdgeRef(NULL, NULL);
}

// Direction / rotation of an edge by the mode of g_15f5110 +0x110.
static inline Unk_Vec4 Unk_EdgeDir(const Unk_FeatureEdgeRef& edge)
{
    const uint32_t mode = UNK_AT(uint32_t, g_15f5110, 0x110);
    if (mode == 1)
        return edge.sub_06eba50();
    if (mode == 0)
        return edge.GetWallNormal(Unk_Up());
    return edge.sub_06ebf20();
}
static inline Unk_Vec4 Unk_EdgeRot(const Unk_FeatureEdgeRef& edge)
{
    const uint32_t mode = UNK_AT(uint32_t, g_15f5110, 0x110);
    if (mode == 2)
        return edge.GetGrabQuaternionSpiderMode();
    if (mode == 1)
        return edge.sub_06ebae0();
    return edge.sub_06ec2c0();
}

// Bind a frame to the body of an edge if a process owns that body, else to the world.
static inline void Unk_BindToEdge(BoundFrame* pFrame, const Unk_FeatureEdgeRef* pEdge)
{
    const RigidBody* pBody = pEdge->m_handle.ToBody();
    if (pBody != NULL && sub_0a6c2d0(pBody) == NULL)
        pBody = NULL;
    Unk_Binding binding(pBody);
    pFrame->sub_0a7c150(binding);
}

// ListArray::PushBack with this TU's file string.
static inline void Unk_PushBack(Unk_EdgeHitList* pList, const Unk_FeatureEdgeHit& hit)
{
    RECON_ASSERTF(pList->m_size < pList->m_allocSize, "m_size < m_allocSize", LIST_ARRAY_H, "PushBack", 0xc4,
                  "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", pList->m_size, pList->m_allocSize);
    pList->m_pData[pList->m_size] = hit;
    pList->m_size++;
}

// @func 0x00494ee0
// Length of the chain of linked edges that continues pEdge on `side`: while the next edge has flag
// 0x24, is not the start edge and turns by no more than acos 0.35, stopping once the sum reaches
// *pMax.  All lanes hold the length.
Unk_Vec4 sub_0494ee0(const Unk_FeatureEdgeRef* pEdge, uint32_t side, const Unk_Vec4* pMax)
{
    const Unk_FeatureEdgeRef start = *pEdge;
    Unk_Vec4 normal = pEdge->GetWallNormal(Unk_Up());
    Unk_FeatureEdgeRef prev = *pEdge;
    Unk_FeatureEdgeRef edge = Unk_LinkedEdge(*pEdge, side);
    Unk_Vec4 length(_mm_setzero_ps());
    while (edge.m_pSrcEdge != NULL) {
        if (!(edge.GetFlags() & 0x24))
            break;
        if (edge.m_pSrcEdge == start.m_pSrcEdge && edge.m_handle.ToBody() == start.m_handle.ToBody())
            break;
        const Unk_Vec4 next = edge.GetWallNormal(Unk_Up());
        if (Unk_AllLess(UnkV_Dot3(next.m, normal.m), _mm_set1_ps(0.35f)))
            break;
        normal = next;
        const __m128 d = edge.sub_06eb310().m;
        length.m = _mm_add_ps(length.m, UnkV_SafeSqrt(UnkV_Dot3(d, d)));
        if (UnkV_AllTrue(_mm_cmple_ps(pMax->m, length.m)))
            break;
        Unk_SetEdge(&prev, edge.m_handle, edge.m_pSrcEdge);
        const Unk_FeatureEdgeRef linked = Unk_LinkedEdge(prev, side);
        Unk_SetEdge(&edge, linked.m_handle, linked.m_pSrcEdge);
    }
    return length;
}

// @func 0x00495300
// Keep a point on pEdge 0.1 away from the ends of the edge chain: the edge's midpoint when the edge
// is degenerate, flagged 0x20 (unless ignoreFlag20) or the whole chain is shorter than 0.2; the
// point itself when the edge fails the up test.
Unk_Vec4 sub_0495300(const Unk_Vec4* pPos, const Unk_FeatureEdgeRef* pEdge, bool ignoreFlag20)
{
    if (pEdge->m_pSrcEdge == NULL || !pEdge->sub_06ecd90(Unk_Up(), Unk_Cos45()))
        return *pPos;
    if (!ignoreFlag20 && sub_044c7a0(pEdge))
        return pEdge->sub_06eb560();

    const Unk_Vec4 margin(_mm_set1_ps(0.1f));
    const Unk_Vec4 vert0 = pEdge->GetVert0();
    const Unk_Vec4 vert1 = pEdge->GetVert1();
    const __m128 d = _mm_sub_ps(vert1.m, vert0.m);
    const __m128 lenSq = UnkV_Dot3(d, d);
    const __m128 invLen = UnkV_RsqrtNR(lenSq);
    const __m128 len = _mm_and_ps(_mm_mul_ps(lenSq, invLen),
                                  _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), lenSq));
    if (Unk_AllLess(len, _mm_set1_ps(0.001f)))
        return pEdge->sub_06eb560();

    const Unk_Vec4 pos = *pPos;
    const Unk_FeatureEdgeRef copy0 = *pEdge;   // passed by value in the original
    const __m128 before = sub_0494ee0(&copy0, 0, &margin).m;
    const Unk_FeatureEdgeRef copy1 = *pEdge;
    const __m128 after  = sub_0494ee0(&copy1, 1, &margin).m;
    const __m128 d0 = _mm_sub_ps(pPos->m, vert0.m);
    const __m128 d1 = _mm_sub_ps(pPos->m, vert1.m);
    const __m128 dist0 = UnkV_SafeSqrt(UnkV_Dot3(d0, d0));
    const __m128 dist1 = UnkV_SafeSqrt(UnkV_Dot3(d1, d1));
    const bool near0 = Unk_AllLess(_mm_add_ps(before, dist0), margin.m);
    const bool near1 = Unk_AllLess(_mm_add_ps(after, dist1), margin.m);
    if ((near0 && near1) ||
        Unk_AllLess(_mm_add_ps(_mm_add_ps(before, after), len), _mm_set1_ps(0.2f)))
        return pEdge->sub_06eb560();
    const __m128 dir = _mm_mul_ps(invLen, d);
    if (near0)
        return Unk_Vec4(_mm_add_ps(vert0.m, _mm_mul_ps(dir, _mm_sub_ps(margin.m, before))));
    if (near1)
        return Unk_Vec4(_mm_sub_ps(vert1.m, _mm_mul_ps(dir, _mm_sub_ps(margin.m, after))));
    return pos;
}

// @func 0x00495670
Locator sub_0495670(Locator loc, const Unk_FeatureEdgeRef* pEdge)
{
    const Unk_Vec4 pos = loc.m_pos;
    loc.m_pos = sub_0495300(&pos, pEdge, false);
    return loc;
}

// @func 0x004956c0
// sub_08dc430 of the edge and a segment, with the edge point then corrected by sub_0495300 (flag
// 0x20 ignored when the tunable g_15f5110 +0x40 exceeds 10): field_00 becomes the corrected
// point's distance from the first vertex over the edge's length, m_dist its distance from the
// segment's point.
void sub_04956c0(Unk_SegSegResult* pOut, const Unk_FeatureEdgeRef* pEdge, const Unk_FeatureSeg* pSeg)
{
    const Unk_Vec4 vert0 = pEdge->GetVert0();
    const Unk_Vec4 vert1 = pEdge->GetVert1();
    const Unk_FeatureSeg seg = Unk_MakeSeg(vert0.m, vert1.m);
    const __m128 d = _mm_sub_ps(vert1.m, vert0.m);
    Unk_SegSegResult res;
    sub_08dc430(&res, &seg, pSeg);
    pOut->field_00 = res.field_00;
    pOut->field_04 = res.field_04;
    pOut->m_dist   = res.m_dist;
    float t = res.field_00;
    t = 1.0f < t ? 1.0f : t;
    t = 0.0f > t ? 0.0f : t;
    const Unk_Vec4 point(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(t), d), vert0.m));
    const float* a = (const float*)&pSeg->m_p0;
    const float* b = (const float*)&pSeg->m_p1;
    const float s = res.field_04;
    const float x = (1.0f - s) * a[0] + s * b[0];
    const float y = (1.0f - s) * a[1] + s * b[1];
    const float z = (1.0f - s) * a[2] + s * b[2];
    const __m128 other = _mm_setr_ps(x, y, z, y);

    const Unk_Vec4 fixed = sub_0495300(&point, pEdge, UNK_AT(float, g_15f5110, 0x40) > 10.0f);
    const __m128 fromVert0 = _mm_sub_ps(fixed.m, vert0.m);
    const __m128 num = UnkV_SafeSqrt(UnkV_Dot3(fromVert0, fromVert0));
    const __m128 den = UnkV_SafeSqrt(UnkV_Dot3(d, d));
    pOut->field_00 = _mm_cvtss_f32(_mm_mul_ss(num, UnkV_RecipNR(den)));
    pOut->m_dist = Unk_Len3(_mm_sub_ps(other, fixed.m));
}

// Distance from p to the segment c .. c + dir, all lanes.
static inline __m128 Unk_DistToSegment(__m128 p, __m128 c, __m128 dir)
{
    const __m128 d = _mm_sub_ps(_mm_add_ps(c, dir), c);
    const __m128 dd = _mm_max_ps(UnkV_Dot3(d, d), _mm_set1_ps(1.17549435e-38f));
    __m128 u = _mm_mul_ps(UnkV_Dot3(_mm_sub_ps(p, c), d), UnkV_RecipNR(dd));
    u = _mm_max_ps(_mm_min_ps(u, _mm_set1_ps(1.0f)), _mm_setzero_ps());
    const __m128 off = _mm_sub_ps(_mm_add_ps(c, _mm_mul_ps(d, u)), p);
    return UnkV_SafeSqrt(UnkV_Dot3(off, off));
}

// @func 0x00495960
// No callers.  The point of the edge at distance *pRadius of *pCenter (sphere against the edge's
// line, sub_0c75380): the first solution inside the edge, replaced by the second one, if that is
// inside too, when the first lies behind *pDir.  *pDist: its distance to the segment *pCenter ..
// *pCenter + *pDir.  Both outputs stay unwritten when there is no solution.
void sub_0495960(const Unk_Vec4* pCenter, const Unk_FeatureEdgeRef* pEdge, const Unk_Vec4* pDir,
                 const Unk_Vec4* pRadius, Unk_Vec4* pPoint, Unk_Vec4* pDist)
{
    Unk_Vec4 t0(_mm_setzero_ps());
    Unk_Vec4 t1(_mm_setzero_ps());
    const Unk_Vec4 vert0 = pEdge->GetVert0();
    const Unk_Vec4 vert1 = pEdge->GetVert1();
    if (!sub_0c75380(*pCenter, *pRadius, vert0, vert1, &t0, &t1))
        return;
    if (g_15f5110[0xe0]) {   // results unused (compiled-out debug drawing [I])
        pEdge->GetVert0();
        pEdge->sub_06eb310();
        pEdge->GetVert0();
        pEdge->sub_06eb310();
    }
    const float s0 = _mm_cvtss_f32(t0.m);
    if (0.0f > s0 || s0 > 1.0f) {
        const float s1 = _mm_cvtss_f32(t1.m);
        if (0.0f > s1 || s1 > 1.0f)
            return;
        const Unk_Vec4 base = pEdge->GetVert0();
        pPoint->m = _mm_add_ps(_mm_mul_ps(pEdge->sub_06eb310().m, t1.m), base.m);
    } else {
        const Unk_Vec4 base = pEdge->GetVert0();
        pPoint->m = _mm_add_ps(_mm_mul_ps(pEdge->sub_06eb310().m, t0.m), base.m);
        const float along = _mm_cvtss_f32(UnkV_Dot3(_mm_sub_ps(pPoint->m, pCenter->m), pDir->m));
        const float s1 = _mm_cvtss_f32(t1.m);
        if (0.0f > along && s1 >= 0.0f && 1.0f >= s1) {
            const Unk_Vec4 base1 = pEdge->GetVert0();
            pPoint->m = _mm_add_ps(_mm_mul_ps(pEdge->sub_06eb310().m, t1.m), base1.m);
        }
    }
    pDist->m = Unk_DistToSegment(pPoint->m, pCenter->m, pDir->m);
}

// Output record of sub_0495da0.  File-local: no caller is known.
struct Unk_495da0_Out
{
    Unk_FeatureEdgeHit m_hit;       // +0x00 [V]
    uint8_t            pad_30[8];
    float              m_38[3];     // +0x38 [V] point of the edge
    uint32_t           m_44;        // +0x44 [V] 1
};

// @func 0x00495da0
// No callers.  The edge nearest to the segment *pPos .. + *pDelta among those that face against
// *pFacing (within 45 degrees), carry flag 0x24 and are seen from the player's position.
bool sub_0495da0(Character* pPlayer, void* a2, const Unk_Vec4* pPos, const Unk_Vec4* pDelta,
                 const Unk_Vec4* pFacing, Unk_495da0_Out* pOut, float radius)
{
    bool found = false;
    Unk_FeatureSphere sphere;
    sphere.m_sphere = _mm_blend_ps(pPos->m, _mm_set1_ps(radius), 8);
    sphere.field_10 = _mm_permute_ps(pDelta->m, 0x64);   // w = y
    ScopedTempAllocator tempAllocator("", 0, "");
    Unk_EdgeHitList list;
    list.m_size = 0;
    list.m_allocSize = 0x200;
    list.m_pData = (Unk_FeatureEdgeHit*)operator new[](0x200 * sizeof(Unk_FeatureEdgeHit));
    Unk_Vec4 up = Unk_Up();
    const Unk_Vec4 cosLimit = Unk_Cos45();
    sub_06e4890(&sphere, &list.m_size, a2, &up, &cosLimit, 0.3f);
    const int64_t count = (int32_t)list.m_size;
    float best = 10000.0f;
    for (int64_t i = 0; i < count; i++) {
        const Unk_FeatureEdgeHit* pHit = &list.m_pData[i];
        const Unk_FeatureEdgeRef& edge = pHit->m_ref;
        const Unk_Vec4 normal = edge.GetWallNormal(Unk_Up());
        if (0.707f > 0.0f - _mm_cvtss_f32(UnkV_Dot3(normal.m, pFacing->m)))
            continue;
        if (!(edge.GetFlags() & 0x24))
            continue;
        const Unk_Vec4 d = edge.sub_06eb310();
        const Unk_Vec4 vert0 = edge.GetVert0();
        const Unk_Vec4 vert1 = edge.GetVert1();
        const Unk_FeatureSeg edgeSeg = Unk_MakeSeg(vert0.m, vert1.m);
        const Unk_FeatureSeg seg = Unk_MakeSeg(pPos->m, _mm_add_ps(pPos->m, pDelta->m));
        Unk_SegSegResult res;
        sub_08dc430(&res, &edgeSeg, &seg);
        const Unk_Vec4 base = edge.GetVert0();
        const Unk_Vec4 point(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(res.field_00), d.m), base.m));
        if (found && res.m_dist > best)
            continue;
        const Unk_Vec4 wall = edge.GetWallNormal(Unk_Up());
        if (pPlayer == NULL) {
            found = false;
            break;
        }
        const __m128 target = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(0.4f), wall.m), point.m);
        const Unk_Vec4 from = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
        sub_0923d00("", 0, "");
        const Unk_Vec4 dir(_mm_sub_ps(target, from.m));
        Unk_ProbeFilter28 filter;
        filter.m_layers = 0x1000fa;
        filter.field_08 = 0;
        filter.field_10 = UNK_AT(void*, pPlayer, 0x78);
        filter.field_18 = UNK_AT(uint32_t, pPlayer, 0x8c);
        filter.field_20 = 0;
        if (_SimpleProbe(&from, &dir, NULL, &filter, 0.25f, false, 0, 0.0f) >= 0.0f)
            continue;
        Unk_SetEdge(&pOut->m_hit.m_ref, edge.m_handle, edge.m_pSrcEdge);
        pOut->m_hit.m_point = pHit->m_point;
        _mm_storel_pi((__m64*)pOut->m_38, point.m);
        _mm_store_ss(&pOut->m_38[2], _mm_movehl_ps(point.m, point.m));
        pOut->m_44 = 1;
        found = true;
        best = res.m_dist;
    }
    return found;
}

// @func 0x00496240
// Look for a process-owned edge at the player's current one (sub_0496300 at the edge object's
// frame) and, when there is one, hand sub_044d000 that edge and the frame's locator.
bool sub_0496240(Character* pPlayer)
{
    Unk_FeatureEdgeRef edge = sub_044cfd0(pPlayer);
    const Locator loc = sub_044cfb0(pPlayer)->GetLocatorWs();
    const Locator arg = loc;
    const bool found = sub_0496300(&edge, &arg, UNK_AT(void*, pPlayer, 0x1e08));
    if (found) {
        const Unk_FeatureEdgeRef edgeArg = edge;
        const Locator locArg = loc;
        sub_044d000(pPlayer, edgeArg, locArg);
    }
    return found;
}

// @func 0x00496300
// The nearest edge within 0.05 of the locator that belongs to a process and whose wall normal points
// along the locator's horizontal -Z.  *pOut stays unchanged when there is none.
bool sub_0496300(Unk_FeatureEdgeRef* pOut, const Locator* pLoc, void* a3)
{
    bool found = false;
    const Unk_Vec4 sphere(_mm_blend_ps(pLoc->m_pos.m, _mm_set1_ps(0.25f), 8));
    const __m128 rot = pLoc->m_rot.m;
    ScopedTempAllocator tempAllocator("", 0, "");
    Unk_EdgeHitList list;
    list.m_size = 0;
    list.m_allocSize = 0x200;
    list.m_pData = (Unk_FeatureEdgeHit*)operator new[](0x200 * sizeof(Unk_FeatureEdgeHit));
    Unk_Vec4 up = Unk_Up();
    const Unk_Vec4 cosLimit = Unk_Cos45();
    sub_06e4d30(&sphere, &list.m_size, a3, &up, &cosLimit, 0.3f);
    const int32_t count = (int32_t)list.m_size;
    if (count > 0) {
        __m128 back = _mm_mul_ps(Unk_MinusAxisZ(rot), _mm_setr_ps(1.0f, 0.0f, 1.0f, 0.0f));
        back = _mm_mul_ps(back, UnkV_RsqrtNR(UnkV_Dot3(back, back)));
        __m128 best = _mm_set1_ps(10000.0f);
        for (int32_t i = 0; i < count; i++) {
            Unk_FeatureEdgeHit* pHit = &list.m_pData[i];
            if (pHit->m_ref.sub_06ecd70() == NULL)
                continue;
            const Unk_Vec4 normal = pHit->m_ref.GetWallNormal(Unk_Up());
            if (!Unk_AllLess(_mm_setzero_ps(), UnkV_Dot3(back, normal.m)))
                continue;
            sub_06e3260(pHit, Unk_Vec4(_mm_permute_ps(pLoc->m_pos.m, 0x64)));   // w = y
            const __m128 d = _mm_sub_ps(pHit->m_point.m, pLoc->m_pos.m);
            const __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
            if (!(0.05f > _mm_cvtss_f32(dist)) || !Unk_AllLess(dist, best))
                continue;
            best = dist;
            Unk_SetEdge(pOut, pHit->m_ref.m_handle, pHit->m_ref.m_pSrcEdge);
            found = true;
        }
    }
    return found;
}

// @func 0x00496650
// The edge (flag 0x24) nearest to *pPos within radius whose direction does not point along *pDir
// (when given); *pFrame is placed on it and bound to its body.  Several values are computed and
// not used [V]; kept.
bool sub_0496650(void* a1, const Unk_Vec4* pPos, BoundFrame* pFrame, Unk_FeatureEdgeHit* pOut,
                 const Unk_Vec4* pDir, void* a6, float radius)
{
    ScopedTempAllocator tempAllocator("", 0, "");
    Unk_EdgeHitList list;
    list.m_size = 0;
    list.m_allocSize = 0x80;
    list.m_pData = (Unk_FeatureEdgeHit*)operator new[](0x80 * sizeof(Unk_FeatureEdgeHit));
    const Unk_Vec4 center = *pPos;
    sub_0924dc0(&center, &list.m_size, a1, a6, radius, 0.5f);
    const uint32_t count = list.m_size;
    uint32_t bestIndex = count;
    float best = 3.4028234663852886e+38f;
    for (uint32_t i = 0; i != count; i++) {
        const Unk_FeatureEdgeHit* pHit = &list.m_pData[i];
        const Unk_FeatureEdgeRef& edge = pHit->m_ref;
        if (!(edge.GetFlags() & 0x24))
            continue;
        const __m128 d = _mm_sub_ps(pHit->m_point.m, center.m);
        const float distSq = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d)));
        if (!(best > distSq))
            continue;
        Unk_EdgeDir(edge);
        Unk_EdgeRot(edge);
        edge.GetWallNormal(Unk_Up());
        edge.GetTopNormal();
        if (pDir != NULL && Unk_AllLess(_mm_setzero_ps(), UnkV_Dot3(Unk_EdgeDir(edge).m, pDir->m)))
            continue;
        bestIndex = i;
        best = distSq;
    }
    if (bestIndex >= count)
        return false;

    const Unk_FeatureEdgeHit* pHit = &list.m_pData[bestIndex];
    Unk_SetEdge(&pOut->m_ref, pHit->m_ref.m_handle, pHit->m_ref.m_pSrcEdge);
    pOut->m_point = pHit->m_point;
    pFrame->sub_0a7c000(sub_0495300(&pOut->m_point, &pOut->m_ref, false));
    pFrame->sub_0a7c0a0(Unk_EdgeRot(pOut->m_ref));
    Unk_BindToEdge(pFrame, &pOut->m_ref);
    pFrame->GetLocatorWs();   // result unused
    return true;
}

// @func 0x00496a40
// No callers.  Collect the edges within radius of the locator and pick one with sub_0496b10, which
// gets the radius as its distance limit (compared with a squared distance there; kept).
bool sub_0496a40(void* a1, const Locator* pLoc, BoundFrame* pFrame, Unk_FeatureEdgeRef* pOut, float radius,
                 float angle)
{
    ScopedTempAllocator tempAllocator("", 0, "");
    Unk_EdgeHitList list;
    list.m_size = 0;
    list.m_allocSize = 0x20;
    list.m_pData = (Unk_FeatureEdgeHit*)operator new[](0x20 * sizeof(Unk_FeatureEdgeHit));
    const Unk_Vec4 center = pLoc->m_pos;
    Unk_Vec4 up = Unk_Up();
    sub_0924dc0(&center, &list.m_size, a1, &up, radius, 0.5f);
    return sub_0496b10(&list, *pLoc, pFrame, pOut, radius, angle);
}

// Common body of the next two: the edge whose corrected point is nearest (squared distance below
// maxDistSq) among those whose wall normal lies within `cosAngle` of the locator's -Z; the first
// variant takes only edges with flag 0x20.  *pFrame gets the point, the rotation facing the wall and
// the edge's body.  pEdge is an Unk_FeatureEdgeHit (the point at +0x20 is written [V]).
static inline bool Unk_PickEdge(void* pEdges, const Locator& loc, BoundFrame* pFrame, Unk_FeatureEdgeRef* pEdge,
                                float maxDistSq, float angle, bool onlyFlag20)
{
    const Unk_EdgeHitList* pList = (const Unk_EdgeHitList*)pEdges;
    Unk_FeatureEdgeHit* pOut = (Unk_FeatureEdgeHit*)pEdge;
    const uint32_t count = pList->m_size;
    const __m128 center = loc.m_pos.m;
    const __m128 back = Unk_MinusAxisZ(loc.m_rot.m);
    const __m128 cosLimit = _mm_set1_ps(cosf(angle));
    Unk_Vec4 bestPos(_mm_setzero_ps());
    __m128 best = _mm_set1_ps(maxDistSq);
    uint32_t bestIndex = count;
    for (uint32_t i = 0; i != count; i++) {
        const Unk_FeatureEdgeHit* pHit = &pList->m_pData[i];
        if (onlyFlag20 && !sub_044c7a0(&pHit->m_ref))
            continue;
        const Unk_Vec4 normal = pHit->m_ref.GetWallNormal(Unk_Up());
        if (Unk_AllLess(UnkV_Dot3(back, normal.m), cosLimit))
            continue;
        Unk_Vec4 point = pHit->m_point;
        point = sub_0495300(&point, &pHit->m_ref, false);
        const __m128 d = _mm_sub_ps(point.m, center);
        const __m128 distSq = UnkV_Dot3(d, d);
        if (!Unk_AllLess(distSq, best))
            continue;
        bestPos = point;
        best = distSq;
        bestIndex = i;
    }
    if (bestIndex >= count)
        return false;

    const Unk_FeatureEdgeHit* pHit = &pList->m_pData[bestIndex];
    Unk_SetEdge(&pOut->m_ref, pHit->m_ref.m_handle, pHit->m_ref.m_pSrcEdge);
    pOut->m_point = pHit->m_point;
    pFrame->sub_0a7c000(bestPos);
    const Unk_Vec4 wall = pOut->m_ref.GetWallNormal(Unk_Up());
    const Unk_Vec4 toWall(_mm_sub_ps(_mm_setzero_ps(), wall.m));
    pFrame->sub_0a7c0a0(sub_0c6e230(toWall, Unk_Up(), true));
    Unk_BindToEdge(pFrame, &pOut->m_ref);
    return true;
}

// @func 0x00496b10
// f0: limit of the squared distance, f1: angle in degrees.
bool sub_0496b10(void* pEdges, const Locator& loc, BoundFrame* pFrame, Unk_FeatureEdgeRef* pEdge, float f0, float f1)
{
    return Unk_PickEdge(pEdges, loc, pFrame, pEdge, f0, f1 * 0.01745329238474369f, true);
}

// @func 0x00496e60
// No callers.  As above for any edge, within 45 degrees.
bool sub_0496e60(void* pEdges, const Locator& loc, BoundFrame* pFrame, Unk_FeatureEdgeRef* pEdge, float maxDistSq)
{
    return Unk_PickEdge(pEdges, loc, pFrame, pEdge, maxDistSq, 0.7853981852531433f, false);
}

// @func 0x004971a0
// No callers.  Append the edges closer to the capsule's segment than its radius to *pOut, until that
// is full; returns the number appended.
int sub_04971a0(const void* pEdges, void* pOut, const Unk_FeatureSphere* pCapsule)
{
    const Unk_EdgeHitList* pList = (const Unk_EdgeHitList*)pEdges;
    Unk_EdgeHitList* pResult = (Unk_EdgeHitList*)pOut;
    const __m128 center = pCapsule->m_sphere;
    const float radius = _mm_cvtss_f32(UnkV_Splat3(center));
    const Unk_FeatureSeg seg = Unk_MakeSeg(center, _mm_add_ps(center, pCapsule->field_10));
    const int64_t count = (int32_t)pList->m_size;
    int added = 0;
    for (int64_t i = 0; i < count; i++) {
        const Unk_FeatureEdgeHit& hit = pList->m_pData[i];
        const Unk_Vec4 vert0 = hit.m_ref.GetVert0();
        const Unk_Vec4 vert1 = hit.m_ref.GetVert1();
        const Unk_FeatureSeg edgeSeg = Unk_MakeSeg(vert0.m, vert1.m);
        Unk_SegSegResult res;
        sub_08dc430(&res, &seg, &edgeSeg);
        if (!(radius > res.m_dist))
            continue;
        if (pResult->m_size == pResult->m_allocSize)
            break;
        Unk_PushBack(pResult, hit);
        added++;
    }
    return added;
}

// @func 0x00497390
// As above for edges with flag 0x24 whose direction has at least *pMinDot along *pDir; an edge of a
// process is taken only when the process answers event 0x9f72cde2 with true or not at all (the
// answer is kept while consecutive edges belong to the same process).
int sub_0497390(const void* pEdges, void* pOut, const Unk_FeatureSphere* pCapsule, const Unk_Vec4* pDir,
                const Unk_Vec4* pMinDot)
{
    const Unk_EdgeHitList* pList = (const Unk_EdgeHitList*)pEdges;
    Unk_EdgeHitList* pResult = (Unk_EdgeHitList*)pOut;
    const __m128 center = pCapsule->m_sphere;
    const float radius = _mm_cvtss_f32(UnkV_Splat3(center));
    const Unk_FeatureSeg seg = Unk_MakeSeg(center, _mm_add_ps(center, pCapsule->field_10));
    const int64_t count = (int32_t)pList->m_size;
    Process* pLastOwner = NULL;
    bool accepted = true;
    int added = 0;
    for (int64_t i = 0; i < count; i++) {
        const Unk_FeatureEdgeHit& hit = pList->m_pData[i];
        if (!(hit.m_ref.GetFlags() & 0x24))
            continue;
        const Unk_Vec4 vert0 = hit.m_ref.GetVert0();
        const Unk_Vec4 vert1 = hit.m_ref.GetVert1();
        const Unk_FeatureSeg edgeSeg = Unk_MakeSeg(vert0.m, vert1.m);
        Unk_SegSegResult res;
        sub_08dc430(&res, &seg, &edgeSeg);
        if (!(radius > res.m_dist))
            continue;
        const Unk_Vec4 dir = Unk_EdgeDir(hit.m_ref);
        if (Unk_AllLess(UnkV_Dot3(pDir->m, dir.m), pMinDot->m))
            continue;
        Process* pOwner = hit.m_ref.sub_06ecd70();
        if (pOwner != pLastOwner && pOwner != NULL) {
            Unk_BoxedValue p0, p1, p2, p3, ret;
            p0.m_value = 0; p0.m_type = 0;
            p1.m_value = 0; p1.m_type = 0;
            p2.m_value = 0; p2.m_type = 0;
            p3.m_value = 0; p3.m_type = 0;
            sub_0a71ca0(&ret, NULL, 0, 0x9f72cde2, UNK_AT(Unk_ProcessHandleRec*, pOwner, 0x78),
                        UNK_AT(U32, pOwner, 0x8c), &p0, &p1, &p2, &p3);
            accepted = *(const U8*)&ret.m_value != 0 || ret.m_type == 0;
            pLastOwner = pOwner;
        }
        if (pOwner != NULL && !accepted)
            continue;
        if (pResult->m_size == pResult->m_allocSize)
            break;
        Unk_PushBack(pResult, hit);
        added++;
    }
    return added;
}
