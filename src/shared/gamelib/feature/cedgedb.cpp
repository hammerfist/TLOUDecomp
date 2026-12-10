// cedgedb.cpp
//
// TU 709, 27 functions, 0x006e2e60 .. 0x006e72a0.
// Original path (assert file string of CloneFrom):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/feature/cedgedb.cpp
//
// What it is: the game-side edge / cover / corner database front end: the shared fixed rigid
// body, the world locator of the body an edge moves with (sub_06e2ec0, used by every edge
// reference accessor of feature-db-ref.cpp), nearest-point helpers, the rigid-body handle list
// used by the region queries (CloneFrom [N]), and the queries themselves.
//
// Only part of the TU is reconstructed (8 of 27 functions, see the report of o55-gfeat-1): the
// region / sphere / capsule gatherers 0x6e3050, 0x6e3350, 0x6e3530, 0x6e39c0, 0x6e3d60,
// 0x6e4270, 0x6e4580, 0x6e4890, 0x6e4d30, 0x6e6740, 0x6e6e20, the probe helpers 0x6e50f0,
// 0x6e5260, 0x6e5490, 0x6e5600, 0x6e5780 and the feature-db-ref.h users 0x6e59c0, 0x6e61a0,
// 0x6e6510 are not (large, many unreconstructed physics / level callees).
//
// Reconstructed by o55-gfeat-1.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // RigidBody, RigidBodyHandle, sub_0a6dec0, Locator
#include "unk/mat33.h"            // Unk_Vec3
#include "unk/startup.h"          // Unk_AllocContext
#include "unk/corelib-memory.h"   // sub_0c81190
#include "unk/game-object.h"      // sub_09040f0
#include "unk/ndphys.h"           // sub_0a6c290, GetGameLocatorWs, InitFixed, sub_0937810, sub_0937970
#include "unk/feature.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/feature/cedgedb.cpp";

void*   g_161f5c8;
uint8_t g_161f5d0;

// (x, y, z, y) from a float triple, as in feature-db.cpp / feature-db-ref.cpp.  INFERRED form.
static inline __m128 Unk_LoadFloat3(const Unk_Vec3& v)
{
    __m128 x = _mm_set1_ps(v.x), y = _mm_set1_ps(v.y), z = _mm_set1_ps(v.z);
    return _mm_unpacklo_ps(_mm_unpacklo_ps(x, z), _mm_unpacklo_ps(y, y));
}

// Parameter of the point of segment a-b nearest p, measured in the x/z plane (y lanes zeroed),
// clamped to [0, 1]; 1 when the segment has (almost) no x/z extent.
static inline __m128 Unk_XzParam(__m128 a, __m128 b, __m128 p)
{
    const __m128 zero = _mm_setzero_ps();
    __m128 d = _mm_blend_ps(_mm_sub_ps(b, a), zero, 0xa);
    __m128 len2 = UnkV_Dot3(d, d);
    if (UnkV_AllTrue(_mm_cmplt_ps(len2, _mm_set1_ps(1e-7f))))
        return _mm_set1_ps(1.0f);
    __m128 rel = _mm_blend_ps(_mm_sub_ps(p, a), zero, 0xa);
    __m128 t = _mm_mul_ps(UnkV_Dot3(d, rel), UnkV_RecipNR(len2));
    return _mm_min_ps(_mm_max_ps(t, zero), _mm_set1_ps(1.0f));
}

// @func 0x006e2e60
// Creates the shared fixed rigid body once (allocation context 0x39, 0x120 bytes).
void sub_06e2e60()
{
    if (g_161f5d0)
        return;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x39;
    void* pBody = sub_0c81190(0x120, &ctx);
    sub_09040f0(pBody);
    g_161f5c8 = pBody;
    InitFixed((RigidBody*)pBody, NULL, NULL, NULL);
    g_161f5d0 = 1;
}

// @func 0x006e2ec0
// World locator of the body an edge moves with: the game locator when sub_0a6c290 gives a body
// (kind 1), else the body's own locator.
Locator sub_06e2ec0(const RigidBody* pBody)
{
    Locator loc;
    if (RigidBody* pGame = sub_0a6c290((RigidBody*)pBody))
        GetGameLocatorWs(pGame, &loc, 0);
    else
        loc = pBody->m_loc;
    return loc;
}

// @func 0x006e2f10
// Point of segment a-b nearest p with the parameter from the x/z plane (Unk_XzParam):
// a (1 - t) + b t.  No callers in the image.
Unk_Vec3 sub_06e2f10(const Unk_Vec3& a, const Unk_Vec3& b, const Unk_Vec3& p)
{
    __m128 t = Unk_XzParam(Unk_LoadFloat3(a), Unk_LoadFloat3(b), _mm_setr_ps(p.x, p.y, p.z, p.y));
    float ft = t[0];
    float s = 1.0f - ft;
    Unk_Vec3 r;
    r.x = a.x * s + ft * b.x;
    r.y = a.y * s + ft * b.y;
    r.z = s * a.z + ft * b.z;
    return r;
}

// @func 0x006e3260
// m_point = GetVert0 + t (GetVert1 - GetVert0), t the x/z parameter of p (Unk_XzParam).
void sub_06e3260(Unk_FeatureEdgeHit* self, const Unk_Vec4& p)
{
    Unk_Vec4 v0 = self->m_ref.GetVert0();
    Unk_Vec4 v1 = self->m_ref.GetVert1();
    __m128 d = _mm_sub_ps(v1.m, v0.m);
    __m128 t = Unk_XzParam(v0.m, v1.m, p.m);
    self->m_point.m = _mm_add_ps(v0.m, _mm_mul_ps(t, d));
}

// @func 0x006e3960
// m_maxSize = maxSize; m_pHandles = new RigidBodyHandle[maxSize] (zeroed by the constructor).
void sub_06e3960(Unk_FeatureBodyList* self, int32_t maxSize)
{
    self->m_maxSize = maxSize;
    self->m_pHandles = new RigidBodyHandle[maxSize];
}

// @func 0x006e4170
void sub_06e4170(Unk_FeatureBodyList* self, const RigidBody* pBody)
{
    RigidBodyHandle* pHandles = self->m_pHandles;
    if (pHandles == NULL || self->m_size >= self->m_maxSize)
        return;
    int32_t i = self->m_size++;
    RigidBodyHandle h;
    sub_0a6dec0(&h, pBody);
    pHandles[i].m_id = h.m_id;
    pHandles[i].m_pBody = h.m_pBody;
}

// @func 0x006e41c0
// Copies another list of the same capacity; nothing is copied when the capacities differ (after
// the assert), but the count and flag are cleared first.
void Unk_FeatureBodyList::CloneFrom(const Unk_FeatureBodyList* pRhs)
{
    m_size = 0;
    field_28 = 0;
    RECON_ASSERT(m_maxSize == pRhs->m_maxSize, "m_maxSize == pRhs->m_maxSize", s_file, "CloneFrom", 0x10e);
    if (m_maxSize != pRhs->m_maxSize)
        return;
    for (uint32_t i = 0; i < (uint32_t)pRhs->m_size; ++i) {
        m_pHandles[i].m_id = pRhs->m_pHandles[i].m_id;
        m_pHandles[i].m_pBody = pRhs->m_pHandles[i].m_pBody;
    }
    m_size = pRhs->m_size;
    field_28 = pRhs->field_28;
    field_10 = pRhs->field_10;
}

// @func 0x006e5960
// Probe i of the job: (hit ? hit fraction * 10 : 10) * f + 0.15.
float sub_06e5960(Unk_CastJob* job, int32_t i, float f)
{
    float r;
    if (sub_0937810(job, i, 0))
        r = sub_0937970(job, i, 0).m[0] * 10.0f;
    else
        r = 10.0f;
    return r * f + 0.15f;
}
