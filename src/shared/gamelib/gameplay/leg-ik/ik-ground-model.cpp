// shared/src/gamelib/gameplay/leg-ik/ik-ground-model.cpp (TU 989, 0x9668f0..0x967c66, 9 functions).
// Reconstruction by o55-gik-1.  Path from the assert strings ('IsFinite(contact)' in CastRayToHull).
//
// The ground model keeps a world->local frame (+0x00) and a 2D hull of ground points in the local
// x/z plane (TU 998, +0x40).  Queries transform a position into the local frame, flatten it (y = 0)
// and cast a horizontal ray against the hull edges; a hit is transformed back to world space with
// an inlined affine inverse (cross-product cofactors, reciprocal with one Newton step).
//
// Names with image evidence: CastRayToHull (assert function string).  Everything else keeps
// placeholders; the types are declared in unk/leg-ik.h.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/leg-ik.h"
#include "unk/game-object.h"
#include "unk/ndphys.h"     // sub_0924c90 (simple-probe.cpp: segment vs plane)
#include "unk/simd-vec.h"

#define IK_GROUND_MODEL_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/leg-ik/ik-ground-model.cpp"

// ---- inlined vector helpers (file-local) ------------------------------------------------------

// Cross product as the image computes it: (a * b.yzx - a.yzx * b).yzx.
static inline __m128 Cross3(__m128 a, __m128 b)
{
    __m128 t = _mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 0x09)), _mm_mul_ps(_mm_permute_ps(a, 0x09), b));
    return _mm_permute_ps(t, 0x09);
}

// p.x * r0 + p.y * r1 + p.z * r2 + r3.
static inline __m128 TransformPoint(const Unk_Mat44& m, __m128 p)
{
    __m128 v = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), m.row[0].m), _mm_mul_ps(UnkV_Splat1(p), m.row[1].m));
    v = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), m.row[2].m), v);
    return _mm_add_ps(v, m.row[3].m);
}

// Inlined at 0x966c20, 0x9676c0 and 0x967931.
static inline Unk_Mat44 InvertGroundFrame(const Unk_Mat44& m)
{
    const __m128 r0 = m.row[0].m, r1 = m.row[1].m, r2 = m.row[2].m;
    const __m128 c01 = Cross3(r0, r1);
    const __m128 c12 = Cross3(r1, r2);
    const __m128 c20 = Cross3(r2, r0);
    const __m128 neg = _mm_sub_ps(_mm_setzero_ps(), m.row[3].m);
    __m128 invDet = UnkV_RecipNR(UnkV_Dot3(r2, c01));
    const __m128 lo = _mm_unpacklo_ps(c12, c20);
    const __m128 hi = _mm_unpackhi_ps(c12, c20);
    __m128 t0 = _mm_shuffle_ps(lo, c01, 0x04);
    __m128 t1 = _mm_shuffle_ps(lo, c01, 0x1e);
    __m128 t2 = _mm_shuffle_ps(hi, c01, 0x24);
    invDet = _mm_blend_ps(invDet, _mm_setzero_ps(), 8);
    __m128 tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(neg), t0), _mm_mul_ps(UnkV_Splat1(neg), t1));
    tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(neg), t2), tr);
    t0 = _mm_mul_ps(t0, invDet);
    t1 = _mm_mul_ps(t1, invDet);
    t2 = _mm_mul_ps(t2, invDet);
    tr = _mm_add_ps(_mm_mul_ps(tr, invDet), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    return {{t0, t1, t2, tr}};
}

static inline __m128 InverseTransformPoint(const Unk_Mat44& m, __m128 p)
{
    return TransformPoint(InvertGroundFrame(m), p);
}

// Lanes x, y, z are finite (w ignored).
static inline bool IsFinite3(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), inf);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, inf)) == 0;
}

// Ray origin for the hull queries: local position with y = 0 and z = 6.
static inline __m128 HullRayStart(__m128 local)
{
    local = _mm_blend_ps(local, _mm_setzero_ps(), 2);
    __m128 t = _mm_shuffle_ps(_mm_setr_ps(0.0f, 0.0f, 6.0f, 0.0f), local, 0xf6);
    return _mm_shuffle_ps(local, t, 0x84);
}

// @func 0x009668f0
// Name: CastRayToHull [string-evidence: assert function string].  Casts a horizontal ray (the
// direction with y cleared) against every hull edge (sub_0924c90 with the side vector up x dir as
// the plane normal) and keeps the nearest hit with 0 <= t <= 1.  Without a hit, a start whose x
// lies within [m_470 - 0.2, m_474 + 0.2] is intersected with plane +0x450 (x <= m_474) or +0x460.
Unk_IkGroundHit CastRayToHull(const Unk_IkGroundModel* pModel, const Unk_Vec4& start, const Unk_Vec4& dir)
{
    const __m128 flatDir = _mm_blend_ps(_mm_setzero_ps(), dir.m, 5);
    const Unk_Vec4 side(Cross3(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f), flatDir));
    Unk_IkGroundHit result;
    if (pModel->m_hull.m_numPts != 0) {
        __m128 bestPos = start.m;
        __m128 bestDist = _mm_set1_ps(3.40282347e+38f);
        bool found = false;
        const Unk_Vec4* pEdge = pModel->m_hull.m_pts;
        for (U64 i = 0; i < pModel->m_hull.m_numPts; ++i, ++pEdge) {
            Unk_Vec4 hit;
            Unk_Vec4 t = sub_0924c90(start, side, *pEdge,
                                     pModel->m_hull.m_pts[(U32)(i + 1) % pModel->m_hull.m_numPts], NULL, &hit);
            const float tt = _mm_cvtss_f32(t.m);
            if (tt >= 0.0f && tt <= 1.0f) {
                __m128 d = _mm_sub_ps(hit.m, start.m);
                d = UnkV_SafeSqrt(UnkV_Dot3(d, d));
                if (UnkV_AllTrue(_mm_cmplt_ps(d, bestDist))) {
                    bestDist = d;
                    bestPos = hit.m;
                    found = true;
                }
            }
        }
        if (found) {
            result.m_pos = bestPos;
            result.m_hit = true;
            return result;
        }
    }

    const __m128 p = start.m;
    const float x = _mm_cvtss_f32(p);
    if (pModel->m_470 - 0.2f > x || x > pModel->m_474 + 0.2f) {
        result.m_hit = false;
        return result;
    }
    const Unk_Vec4* pPlane = (x <= pModel->m_474) ? &pModel->m_plane450 : &pModel->m_plane460;
    const __m128 plane = pPlane->m;
    __m128 num = _mm_sub_ps(_mm_sub_ps(_mm_setzero_ps(), UnkV_Splat3(plane)), UnkV_Dot3(p, plane));
    __m128 t = _mm_mul_ps(num, UnkV_RecipNR(UnkV_Dot3(flatDir, plane)));
    if (_mm_cvtss_f32(t) > 0.0f) {
        Unk_Vec4 contact(_mm_add_ps(p, _mm_mul_ps(flatDir, t)));
        RECON_ASSERT(IsFinite3(contact.m), "IsFinite(contact)", IK_GROUND_MODEL_FILE, "CastRayToHull", 0x43);
        result.m_pos = contact;
        result.m_hit = true;
        return result;
    }
    result.m_hit = false;
    return result;
}

// @func 0x00966c20
void sub_0966c20(Unk_IkGroundModel* model, const Unk_Vec4& start, const Unk_Vec4& end,
                 const Unk_Vec4& previous)
{
    // Cast twenty spheres down along the proposed step at a common starting height.
    alignas(16) U8 storage[0xd0];
    auto* job = reinterpret_cast<Unk_CastJob*>(storage);
    sub_0936f00(job);
    sub_0936fc0(job, 20, 1, 2, 7, nullptr, 0);
    Unk_CastProbe90 probes[20] = {};
    for (int i = 0; i < 20; ++i) {
        auto& p = probes[i];
        p.field_30 = -1.f;
        p.field_40.m = p.field_50.m = p.field_60.m = p.field_70.m = _mm_setzero_ps();
        p.m_start.m = start.m + (end.m - start.m) * _mm_set1_ps((float(i) / 19.f));
        p.m_start.m[1] = previous.m[1] + 2.5f;
        p.m_dir.m = _mm_setr_ps(0.f, -5.f, 0.f, -5.f);
        p.m_radius = 0.05f;
    }
    sub_0929d40("", 0, "");
    Unk_ProbeFilter28 filter = {0x10001a};
    sub_092a4f0(job, probes, 20, &filter, 0, 1);
    sub_092a5c0(job, probes, 20);

    const __m128 up = _mm_setr_ps(0, 1, 0, 0);
    const __m128 zero = _mm_setzero_ps();
    auto flat = _mm_blend_ps(end.m - start.m, zero, 10);
    auto forward = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_setr_ps(0, 0, 1, 0));
    auto side = _mm_blend_ps(Cross3(up, forward), zero, 8);
    Unk_Mat44 frame = {{forward, side, up, _mm_blend_ps(start.m, _mm_set1_ps(1), 8)}};
    model->m_worldToLocal = InvertGroundFrame(frame);

    bool firstHit = probes[0].field_30 >= 0.f;
    if (firstHit) {
        auto delta = probes[0].field_40.m - previous.m;
        auto d2 = delta * delta;
        float run = UnkV_SafeSqrt(UnkV_Splat0(d2) + UnkV_Splat2(d2))[0];
        float slope = __builtin_atan2f(delta[1], run) * 57.29578f;
        if (slope > 45.f || slope < -45.f) {
            model->m_valid = false;
            sub_0927c10(job);
            return;
        }
    }

    // Stop at the first discontinuity. A missing endpoint uses the previous foot height.
    int last = 19;
    __m128 finish = end.m;
    for (int i = 0; i < 19; ++i) {
        if (probes[i + 1].field_30 >= 0.f && probes[i].field_30 >= 0.f) {
            float rise = probes[i + 1].field_40.m[1] - probes[i].field_40.m[1];
            if (rise > 0.3f || rise < -0.5f) {
                last = i;
                finish = probes[i].field_40.m;
                break;
            }
        }
    }
    bool lastHit = probes[last].field_30 >= 0.f;
    finish[1] = lastHit ? probes[last].field_40.m[1] : previous.m[1];
    auto lastNormal = lastHit ? probes[last].field_50.m : up;
    auto begin = start.m;
    begin[1] = firstHit ? probes[0].field_40.m[1] : previous.m[1];
    auto firstNormal = firstHit ? probes[0].field_50.m : up;

    // Keep intermediate contacts that protrude above the straight line between endpoints.
    auto step = finish - begin;
    auto normal = Cross3(Cross3(step, up), step);
    normal = UnkV_NormalizeOr(normal, UnkV_Dot3(normal, normal), up);
    Unk_Vec4 points[20];
    U32 count = 0;
    auto push = [&](const __m128 p) {
        RECON_ASSERTF(count < 20, "m_size < m_allocSize", ".\\corelib/containers/list-array.h", "PushBack", 0xc4,
                      "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", count, 20u);
        points[count++].m = p;
    };
    auto firstPoint = TransformPoint(model->m_worldToLocal, begin);
    push(firstPoint);
    for (int i = last - 1; i > 0; --i) {
        auto hit = probes[i].field_40.m;
        if (UnkV_Dot3(normal, hit - begin)[0] > 0.005f)
            push(TransformPoint(model->m_worldToLocal, hit));
    }
    auto lastPoint = TransformPoint(model->m_worldToLocal, finish);
    push(lastPoint);
    Unk_Vec4 param = _mm_set1_ps(0.25f);
    sub_0973b00(&model->m_hull, points, count, &param);

    auto plane = [&](const __m128 p, const __m128 n) {
        const auto* row = model->m_worldToLocal.row;
        auto local = row[0].m * _mm_set1_ps(n[0]) + row[1].m * _mm_set1_ps(n[1]) + row[2].m * _mm_set1_ps(n[2]);
        return _mm_blend_ps(local, zero - UnkV_Dot3(p, local), 8);
    };
    model->m_470 = firstPoint[0];
    model->m_plane450.m = plane(firstPoint, firstNormal);
    model->m_plane460.m = plane(lastPoint, lastNormal);
    model->m_474 = lastPoint[0];
    model->m_valid = true;
    sub_0927c10(job);
}

// @func 0x00967620
// Ground point under `pos`: cast from local (x, 0, 6) along -z against the hull and return the
// contact in world space.  On a miss the position is the cast's (unset) position.
Unk_IkGroundHit sub_0967620(const Unk_IkGroundModel* pModel, const Unk_Vec4& pos)
{
    Unk_IkGroundHit result;
    if (!pModel->m_valid) {
        result.m_hit = false;
        return result;
    }
    const Unk_Vec4 rayStart(HullRayStart(TransformPoint(pModel->m_worldToLocal, pos.m)));
    const Unk_Vec4 rayDir(_mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f));
    Unk_IkGroundHit hit = CastRayToHull(pModel, rayStart, rayDir);
    if (hit.m_hit) {
        result.m_pos = InverseTransformPoint(pModel->m_worldToLocal, hit.m_pos.m);
        result.m_hit = true;
    } else {
        result.m_pos = hit.m_pos;
        result.m_hit = false;
    }
    return result;
}

// @func 0x00967810
bool sub_0967810(const Unk_IkGroundModel* pModel)
{
    return pModel->m_valid;
}

// @func 0x00967820
void sub_0967820(Unk_IkGroundModel* pModel)
{
    sub_0973ad0(&pModel->m_hull);
    pModel->m_valid = false;
}

// @func 0x00967840
// Empty; no callers or table references.  INFERRED: signature unknown.
void sub_0967840()
{
}

// @func 0x00967850
// Empty; no callers or table references.  INFERRED: signature unknown.
void sub_0967850()
{
}

// @func 0x00967860
// Adds `pos` (local, y = 0) to the hull and rebuilds it, unless the model is valid and the hull
// already has ground under `pos` whose world y is not below pos.y.
void sub_0967860(Unk_IkGroundModel* pModel, const Unk_Vec4& pos)
{
    if (pModel->m_valid) {
        const Unk_Vec4 rayStart(HullRayStart(TransformPoint(pModel->m_worldToLocal, pos.m)));
        const Unk_Vec4 rayDir(_mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f));
        Unk_IkGroundHit hit = CastRayToHull(pModel, rayStart, rayDir);
        if (hit.m_hit) {
            __m128 world = InverseTransformPoint(pModel->m_worldToLocal, hit.m_pos.m);
            if (!UnkV_AllTrue(_mm_cmplt_ps(UnkV_Splat1(world), _mm_set1_ps(pos.m[1]))))
                return;
        }
    }
    Unk_Vec4 pts[32];
    const U32 n = pModel->m_hull.m_numPts;
    memcpy(pts, pModel->m_hull.m_pts, (size_t)n * sizeof(Unk_Vec4));
    pts[n] = _mm_blend_ps(TransformPoint(pModel->m_worldToLocal, pos.m), _mm_setzero_ps(), 2);
    const Unk_Vec4 param(_mm_set1_ps(0.25f));
    sub_0973b00(&pModel->m_hull, pts, n + 1, &param);
}

// @func 0x00967b60
// The hull point nearest to `pos` in the local frame (returned in local space).  `pos` itself when
// the model is not valid.  The loop body runs once even for an empty hull (do/while as compiled,
// reading through a null pointer then).
Unk_Vec4 sub_0967b60(const Unk_IkGroundModel* pModel, const Unk_Vec4& pos)
{
    __m128 result = pos.m;
    if (pModel->m_valid) {
        const __m128 local = TransformPoint(pModel->m_worldToLocal, result);
        const U32 n = pModel->m_hull.m_numPts;
        __m128 best = _mm_set1_ps(3.40282347e+38f);
        U64 i = 0;
        const Unk_Vec4* pBest = NULL;
        const Unk_Vec4* p = pModel->m_hull.m_pts;
        do {
            __m128 d = _mm_sub_ps(p->m, local);
            d = UnkV_SafeSqrt(UnkV_Dot3P(d, d)); // Q14: swapped-pair add order
            const bool closer = UnkV_AllTrue(_mm_cmplt_ps(d, best));
            if (closer) {
                best = d;
                pBest = p;
            }
            ++i;
            ++p;
        } while (i < n);
        result = pBest->m;
    }
    return Unk_Vec4(result);
}
