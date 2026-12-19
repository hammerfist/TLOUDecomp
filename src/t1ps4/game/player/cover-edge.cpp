// t1ps4/src/game/player/cover-edge.cpp (TU 522, 0x50efa0..0x510d73, 22 functions).
// Path: assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/cover-edge.cpp'
// (GetClosestPointOnGround, 0x50f891).
// Reconstruction by o55-gply-2.
//
// What it is: a cover edge (Unk_CoverEdge, unk/game-cover.h), a 0x60-byte value object wrapping
// a reference to one cover record of a feature database (Unk_CoverRef: body handle, cached point,
// record) with the cover normal flattened to the XZ plane.  The accessors return the two end
// points of the cover in world space (vert0 / vert1 of the record, swapped when bit 2 of the
// record flags is set) and directions derived from them; three free functions grade an angle
// (0 / 1 / 2) between a direction and the way to a point or to the hostile NPCs.
//
// Includes ground probes, projection bounds and the score used by cover-edge-spline.cpp.
//
// Names: only GetClosestPointOnGround has image evidence; every class name is a placeholder.
// Cover-record vectors are loaded from three floats with w = y, as in feature-db-ref.cpp
// (Unk_LoadFloat3 there; repeated here as a file-local helper).
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // RigidBodyHandle::ToBody, UnkQ_Rotate
#include "unk/feature.h"       // Unk_FeatureCover, sub_06e2ec0, sub_06ed0b0, Unk_FeatureEdgePoint
#include "unk/game-object.h"   // Character
#include "unk/game-ai.h"       // Unk_NpcManagerAccess, sub_00c9250, sub_0062b50, Unk_HealthIface
#include "unk/game-cover.h"
#include "unk/assert.h"
#include "unk/ndphys.h"

// (x, y, z, y) from three floats; INFERRED source form (see feature-db-ref.cpp).
static inline __m128 Unk_LoadFloat3(Unk_FeatureFloat3 v)
{
    __m128 x = _mm_set1_ps(v.x), y = _mm_set1_ps(v.y), z = _mm_set1_ps(v.z);
    return _mm_unpacklo_ps(_mm_unpacklo_ps(x, z), _mm_unpacklo_ps(y, y));
}

// A record point in world space: rotated by the body locator and translated, or as stored
// when the body is gone.  INFERRED helper (inlined at every use in the image).
static inline __m128 Unk_CoverWorldPoint(const Unk_CoverRef& ref, bool vert0)
{
    if (ref.m_handle.ToBody()) {
        Locator loc = sub_06e2ec0(ref.m_handle.ToBody());
        __m128 p = Unk_LoadFloat3(vert0 ? ref.m_pCover->m_vert0 : ref.m_pCover->m_vert1);
        return _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, p), loc.m_pos.m);
    }
    return Unk_LoadFloat3(vert0 ? ref.m_pCover->m_vert0 : ref.m_pCover->m_vert1);
}

// x and z of v with y cleared (vblendps with zero, mask 2).
static inline __m128 Unk_ClearY(__m128 v)
{
    return _mm_blend_ps(v, _mm_setzero_ps(), 2);
}

// Angle grade: acos of the clamped dot in degrees; 2 above 120, 1 above 60, else 0.
static inline float Unk_AngleGrade(__m128 dir, __m128 d)
{
    float c = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dir, d)));
    c = (c > -1.0f) ? c : -1.0f;
    c = (c < 1.0f) ? c : 1.0f;
    float deg = acosf(c) * 57.29578f;
    return (120.0f < deg) ? 2.0f : ((60.0f < deg) ? 1.0f : 0.0f);
}

// @func 0x0050efa0 sym=_ZN13Unk_CoverEdgeC2Ev
Unk_CoverEdge::Unk_CoverEdge()
{
    m_valid = false;
}

// @func 0x0050efd0 sym=_ZN13Unk_CoverEdgeC2ERK12Unk_CoverRef
// The normal comes from the argument (not from the copy) [V 0x50f024: rsi is the argument].
Unk_CoverEdge::Unk_CoverEdge(const Unk_CoverRef& ref)
{
    m_valid = true;
    // Copy the handle fields and geometry, leaving the two padding gaps intact.
    m_ref.m_handle.m_id = ref.m_handle.m_id;
    m_ref.m_handle.m_pBody = ref.m_handle.m_pBody;
    m_ref.m_point = ref.m_point;
    m_ref.m_pCover = ref.m_pCover;
    field_00 = 0;
    __m128 n = Unk_ClearY(sub_00e2590(&ref).m);
    // Q14: swapped-pair add order of the dot product.
    m_normal = UnkV_NormalizeOr(n, UnkV_Dot3P(n, n), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x0050f0b0
Process* Unk_CoverEdge::sub_050f0b0() const
{
    return sub_06ed0b0(m_ref.m_handle);
}

// @func 0x0050f0c0
void Unk_CoverEdge::sub_050f0c0()
{
    m_valid = false;
}

// @func 0x0050f0d0
bool Unk_CoverEdge::sub_050f0d0(const Unk_CoverEdge& other) const
{
    if (m_ref.m_pCover != other.m_ref.m_pCover)
        return false;
    RigidBody* pBody = m_ref.m_handle.ToBody();
    return pBody == other.m_ref.m_handle.ToBody();
}

// @func 0x0050f110
bool Unk_CoverEdge::sub_050f110() const
{
    if (!m_valid)
        return false;
    return sub_04ee1f0(&m_ref);
}

// @func 0x0050f130
// Both end points inlined (sub_050f470 minus sub_050f5f0), y cleared, normalised;
// (0, 0, 1, 0) when the squared length is not above 1e-30.
Unk_Vec4 Unk_CoverEdge::sub_050f130() const
{
    __m128 a = Unk_CoverWorldPoint(m_ref, (m_ref.m_pCover->field_24 & 4) != 0);
    __m128 b = Unk_CoverWorldPoint(m_ref, (m_ref.m_pCover->field_24 & 4) == 0);
    __m128 d = Unk_ClearY(_mm_sub_ps(a, b));
    return UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x0050f470
Unk_Vec4 Unk_CoverEdge::sub_050f470() const
{
    return Unk_CoverWorldPoint(m_ref, (m_ref.m_pCover->field_24 & 4) != 0);
}

// @func 0x0050f5f0
Unk_Vec4 Unk_CoverEdge::sub_050f5f0() const
{
    return Unk_CoverWorldPoint(m_ref, (m_ref.m_pCover->field_24 & 4) == 0);
}

// @func 0x0050f770
Unk_Vec4 Unk_CoverEdge::sub_050f770() const
{
    return sub_00e2590(&m_ref);
}

// @func 0x0050f790
Unk_Vec4 sub_050f790()
{
    return _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x0050f7a0
// cross(normal, (0, 1, 0, 0)) normalised without a zero-length guard.
Unk_Vec4 Unk_CoverEdge::sub_050f7a0() const
{
    __m128 n = sub_00e2590(&m_ref).m;
    __m128 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    // Q14: the second product is computed first, as the original orders it.
    __m128 b = _mm_mul_ps(_mm_permute_ps(n, 9), up);
    __m128 t = _mm_sub_ps(_mm_mul_ps(n, _mm_permute_ps(up, 9)), b);
    __m128 c = _mm_permute_ps(t, 9);
    // Q14: swapped-pair add order of the dot product.
    return _mm_mul_ps(c, UnkV_RsqrtNR(UnkV_Dot3P(c, c)));
}

// @func 0x0050f850
Unk_Vec4 Unk_CoverEdge::sub_050f850(Unk_Vec4 p)
{
    Unk_Vec4 point(p);   // the original passes a copy [V 0x50f85b]
    m_ref.AsEdgePoint()->sub_06ed370(point);
    return m_ref.m_point;
}

// @func 0x00510190
uint8_t Unk_CoverEdge::sub_0510190() const
{
    return field_00;
}

// @func 0x005104c0
uint32_t Unk_CoverEdge::sub_05104c0() const
{
    return m_ref.m_pCover->field_24 & 1;
}

// @func 0x005104d0
bool Unk_CoverEdge::sub_05104d0() const
{
    return (m_ref.m_pCover->field_24 & 2) != 0;
}

// @func 0x00510a00
// No callers.  Grade of the angle between `dir` and the XZ direction from `from` to `to`
// (`dir` itself when the two points coincide).
float sub_0510a00(const Unk_Vec4& from, const Unk_Vec4& to, const Unk_Vec4& dir)
{
    __m128 d = Unk_ClearY(_mm_sub_ps(to.m, from.m));
    d = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), dir.m);
    return Unk_AngleGrade(dir.m, d);
}

// @func 0x00510af0
// Highest grade over the NPCs hostile to faction sub_0062b50(0) whose health controller
// (+0x3e8, slot +0x28) does not report dead, measured from `from` to the NPC's world position.
float sub_0510af0(const Unk_Vec4& from, const Unk_Vec4& dir)
{
    Unk_NpcManagerAccess access;
    float best = 0.0f;
    U32 n = access.m_pMgr->m_numNpc;
    for (U32 i = 0; i != n; i++) {
        Character* pNpc = (Character*)sub_00c9250(access.m_pMgr, i);
        if (!g_1645f10.sub_07ce550(sub_0062b50(0), pNpc->field_178))
            continue;
        if (((Unk_HealthIface*)pNpc->field_3e8)->vf_28())
            continue;
        Locator loc = pNpc->m_boundFrame.GetLocatorWs();
        __m128 d = Unk_ClearY(_mm_sub_ps(loc.m_pos.m, from.m));
        d = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), dir.m);
        float grade = Unk_AngleGrade(dir.m, d);
        best = (best > grade) ? best : grade;
    }
    return best;
}

// @func 0x00510d10
// Grade of the hostile NPCs seen from the point of the cover closest to p, against the
// reversed cover normal.
float sub_0510d10(Unk_Vec4 p, Unk_CoverRef ref)
{
    Unk_Vec4 near(p);    // the original passes a copy [V 0x510d19]
    ref.AsEdgePoint()->sub_06ed370(near);
    Unk_Vec4 point = ref.m_point;
    Unk_Vec4 back = _mm_sub_ps(_mm_setzero_ps(), sub_00e2590(&ref).m);
    return sub_0510af0(point, back);
}

static inline float EdgeLength(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3(v, v))[0];
}

static inline bool ValidEdgePoint(__m128 v)
{
    return (_mm_movemask_ps(_mm_cmpeq_ps(v, v)) & 7) == 7;
}

// @func 0x0050f890
Unk_Vec4 GetClosestPointOnGround(Unk_CoverEdge* self, const Unk_Vec4* pos)
{
    const char* file = "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/cover-edge.cpp";
    RECON_ASSERT(ValidEdgePoint(pos->m),
        "position.X() == position.X() && position.Y() == position.Y() && position.Z() == position.Z()",
        file, "GetClosestPointOnGround", 96);
    __m128 end = self->sub_050f470().m;
    __m128 start = self->sub_050f5f0().m;
    __m128 span = end - start, toEnd = end - pos->m;
    float len = EdgeLength(span);
    float t = len > 0 ? 1 - UnkV_Dot3(span, toEnd)[0] * UnkV_RecipNR(_mm_set1_ps(len * len))[0] : 1;
    __m128 horizontal = Unk_ClearY(span);
    __m128 axis = UnkV_NormalizeOr(horizontal, UnkV_Dot3(horizontal, horizontal), _mm_setr_ps(0,0,1,0));
    __m128 closestPoint = (pos->m + Unk_ClearY(toEnd)) - axis * UnkV_Dot3(Unk_ClearY(toEnd), axis);
    __m128 origin = pos->m + self->sub_050f770().m * _mm_set1_ps(.5f);
    origin[1] = end[1] + (start[1] - end[1]) * (1 - t) + 1;

    // Three records initialized, only two submitted at 0x50ff35.
    Unk_SimpleProbe probes[3] = {};
    for (auto& probe : probes)
        probe.m_result.m_t = -1;
    probes[0].m_start = origin;
    probes[0].m_dir = (origin + _mm_setr_ps(0,-2,0,-2)) - origin;
    probes[0].m_radius = .01f;
    probes[1].m_start = origin + _mm_setr_ps(0,-.35f,0,-.35f);
    probes[1].m_dir = self->sub_050f770().m * _mm_set1_ps(-.55f);
    probes[1].m_radius = .2f;
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x10001a;
    sub_0923d00("", 0, "");
    _SimpleProbeBatched(probes, &filter, 2, 0, 7);
    sub_0923d00("", 0, "");
    filter.field_08 = 512;
    self->field_00 = _SimpleProbe(&probes[1].m_start, &probes[1].m_dir, nullptr, &filter,
                                 probes[1].m_radius, false, 0, 0) < 0;
    float hit = probes[0].m_fraction;
    RigidBodyHandle h;
    sub_0a6dec0(&h, hit < 0 ? nullptr : probes[0].m_result.m_hBody.m_pBody);
    self->field_40 = h;
    if (probes[1].m_fraction >= 0) {
        __m128 dir = probes[1].m_dir.m;
        __m128 n = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_setzero_ps());
        closestPoint = probes[1].m_start.m + dir * _mm_set1_ps(probes[1].m_fraction) + n * _mm_set1_ps(.2f);
    }
    closestPoint[1] = hit < 0 ? end[1] + t * (start[1] - end[1])
                              : probes[0].m_start.m[1] + hit * probes[0].m_dir.m[1];
    RECON_ASSERT(ValidEdgePoint(closestPoint),
        "closestPoint.X() == closestPoint.X() && closestPoint.Y() == closestPoint.Y() && closestPoint.Z() == closestPoint.Z()",
        file, "GetClosestPointOnGround", 173);
    return closestPoint;
}

// @func 0x005101a0
bool sub_05101a0(const Unk_CoverEdge* edge, const Unk_Vec4* pos)
{
    __m128 end = edge->sub_050f470().m;
    __m128 span = edge->sub_050f5f0().m - end;
    float t = UnkV_Dot3(span, pos->m - end)[0];
    return t >= 0 && UnkV_Dot3(span, span)[0] + .01f > t;
}

// @func 0x005104e0
float sub_05104e0(const Unk_CoverEdge* self, const Unk_Vec4* pA, const Unk_Vec4* pB,
                  const Unk_CoverEdge* pPrev, bool debug, float f)
{
    // sub_050f850 refreshes the cached point even through the const scoring interface.
    __m128 closest = const_cast<Unk_CoverEdge*>(self)->sub_050f850(*pA).m;
    __m128 d = pA->m - closest;
    float dist = EdgeLength(d);
    auto inspect = [&]() { self->sub_050f470(); self->sub_050f5f0(); };
    if (dist > EdgeLength(pB->m - closest)) {
        if (debug) inspect();
        return __FLT_MAX__;
    }
    if (__builtin_fabsf(d[1]) > f * .6f) return __FLT_MAX__;
    float xz = EdgeLength(Unk_ClearY(d));
    if (xz > f * .3f) {
        if (debug) inspect();
        return __FLT_MAX__;
    }
    __m128 prev = pPrev->sub_050f770().m;
    float dot = UnkV_Dot3(prev, self->sub_050f770().m)[0];
    if (dot < -.7f) {
        if (debug) inspect();
        return __FLT_MAX__;
    }
    inspect();
    if (xz > f * .5f && double(dot) < .8) return __FLT_MAX__;
    if (debug) inspect();
    return dist;
}
